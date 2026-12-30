// SPDX-FileCopyrightText: 2024 Intel Corporation
//
// SPDX-License-Identifier: Apache-2.0

#include <absl/strings/substitute.h>
#include <gtest/gtest.h>

#include <optional>

#include "frontends/p4/frontend.h"
#include "frontends/p4/strengthReduction.h"
#include "frontends/p4/toP4/toP4.h"
#include "helpers.h"
#include "ir/dump.h"
#include "ir/ir.h"
#include "lib/sourceCodeBuilder.h"

using namespace P4;

namespace P4::Test {

namespace {

std::optional<FrontendTestCase> createStrengthReductionTestCase(
    const std::string &ingressSource, P4::FrontEndPolicy *policy = nullptr) {
    std::string source = P4_SOURCE(P4Headers::V1MODEL, R"(
header H
{
   bit<32> f1;
   bit<32> f2;
   bit<32> f3;
   bit<16> f4;
}

struct Headers { H h; }
struct Metadata { }

parser parse(packet_in packet, out Headers headers, inout Metadata meta,
         inout standard_metadata_t sm) {
    state start {
        packet.extract(headers.h);
        transition accept;
    }
}

control verifyChecksum(inout Headers headers, inout Metadata meta) { apply { } }
control ingress(inout Headers headers, inout Metadata meta,
                inout standard_metadata_t sm) {
    apply {
$0
    }
}

control egress(inout Headers headers, inout Metadata meta,
                inout standard_metadata_t sm) { apply { } }

control computeChecksum(inout Headers headers, inout Metadata meta) { apply { } }

control deparse(packet_out packet, in Headers headers) {
    apply { packet.emit(headers.h); }
}

V1Switch(parse(), verifyChecksum(), ingress(), egress(),
    computeChecksum(), deparse()) main;
    )");

    return FrontendTestCase::create(absl::Substitute(source, ingressSource),
                                    CompilerOptions::FrontendVersion::P4_16, policy);
}

}  // namespace

class StrengthReductionTest : public P4CTest {};

struct GTestStrengthReductionPolicy : public P4::FrontEndPolicy {
    P4::StrengthReductionPolicy *getStrengthReductionPolicy() const override { return policy_; }

    GTestStrengthReductionPolicy(bool enableSubConstToAddTransform = true,
                                 bool enableCastToSliceTransform = false,
                                 bool enablePlusSliceToShiftTransform = false) {
        policy_ = new P4::StrengthReductionPolicy(enableSubConstToAddTransform,
                                                  enableCastToSliceTransform,
                                                  enablePlusSliceToShiftTransform);
    }

 private:
    P4::StrengthReductionPolicy *policy_;
};

TEST_F(StrengthReductionTest, Default) {
    auto test = createStrengthReductionTestCase(P4_SOURCE(R"(headers.h.f1 = headers.h.f1 - 1;)"));

    Util::SourceCodeBuilder builder;
    ToP4 top4(builder, false);
    test->program->apply(top4);

    std::string program_string = builder.toString();
    std::string value1 = "headers.h.f1 = headers.h.f1 + 32w4294967295";
    std::string value2 = "headers.h.f1 = headers.h.f1 - 32w1";
    EXPECT_FALSE(program_string.find(value1) == std::string::npos);
    EXPECT_TRUE(program_string.find(value2) == std::string::npos);
}

TEST_F(StrengthReductionTest, DisableSubConstToAddConst) {
    GTestStrengthReductionPolicy policy(false, false);
    auto test =
        createStrengthReductionTestCase(P4_SOURCE(R"(headers.h.f1 = headers.h.f1 - 1;)"), &policy);

    Util::SourceCodeBuilder builder;
    ToP4 top4(builder, false);
    test->program->apply(top4);

    std::string program_string = builder.toString();
    std::string value1 = "headers.h.f1 = headers.h.f1 + 32w4294967295";
    std::string value2 = "headers.h.f1 = headers.h.f1 - 32w1";
    EXPECT_TRUE(program_string.find(value1) == std::string::npos);
    EXPECT_FALSE(program_string.find(value2) == std::string::npos);
}

TEST_F(StrengthReductionTest, DefaultDisableNarrowingCastToSliceTransform) {
    auto test =
        createStrengthReductionTestCase(P4_SOURCE(R"(headers.h.f4 = (bit<16>)headers.h.f1;)"));

    Util::SourceCodeBuilder builder;
    ToP4 top4(builder, false);
    test->program->apply(top4);

    std::string program_string = builder.toString();
    std::string value1 = "headers.h.f4 = (bit<16>)headers.h.f1";
    std::string value2 = "headers.h.f4 = headers.h.f1[15:0]";
    EXPECT_FALSE(program_string.find(value1) == std::string::npos);
    EXPECT_TRUE(program_string.find(value2) == std::string::npos);
}

TEST_F(StrengthReductionTest, EnableNarrowingCastToSliceTransform) {
    GTestStrengthReductionPolicy policy(true, true);
    auto test = createStrengthReductionTestCase(
        P4_SOURCE(R"(headers.h.f4 = (bit<16>)headers.h.f1;)"), &policy);

    Util::SourceCodeBuilder builder;
    ToP4 top4(builder, false);
    test->program->apply(top4);

    std::string program_string = builder.toString();
    std::string value1 = "headers.h.f4 = (bit<16>)headers.h.f1";
    std::string value2 = "headers.h.f4 = headers.h.f1[15:0]";
    EXPECT_TRUE(program_string.find(value1) == std::string::npos);
    EXPECT_FALSE(program_string.find(value2) == std::string::npos);
}

TEST_F(StrengthReductionTest, DefaultDisablePlusSliceToShiftTransform) {
    auto test = createStrengthReductionTestCase(
        P4_SOURCE(R"(headers.h.f4 = headers.h.f1[headers.h.f2+:16];)"));

    Util::SourceCodeBuilder builder;
    ToP4 top4(builder, false);
    test->program->apply(top4);

    std::string program_string = builder.toString();
    EXPECT_NE(program_string.find("headers.h.f1[headers.h.f2+:16]"), std::string::npos);
    EXPECT_EQ(program_string.find("(headers.h.f1 >> headers.h.f2)[15:0]"), std::string::npos);
}

TEST_F(StrengthReductionTest, EnablePlusSliceToShiftTransform) {
    GTestStrengthReductionPolicy policy(true, false, true);
    auto test = createStrengthReductionTestCase(
        P4_SOURCE(R"(headers.h.f4 = headers.h.f1[headers.h.f2+:16];)"), &policy);

    Util::SourceCodeBuilder builder;
    ToP4 top4(builder, false);
    test->program->apply(top4);

    std::string program_string = builder.toString();
    EXPECT_EQ(program_string.find("headers.h.f1[headers.h.f2+:16]"), std::string::npos);
    EXPECT_NE(program_string.find("(headers.h.f1 >> headers.h.f2)[15:0]"), std::string::npos);
}

TEST_F(StrengthReductionTest, PreservePlusSliceToShiftTransformOnWrite) {
    GTestStrengthReductionPolicy policy(true, false, true);
    auto test = createStrengthReductionTestCase(
        P4_SOURCE(R"(headers.h.f1[headers.h.f2+:16] = headers.h.f4;)"), &policy);

    Util::SourceCodeBuilder builder;
    ToP4 top4(builder, false);
    test->program->apply(top4);

    std::string program_string = builder.toString();
    EXPECT_NE(program_string.find("headers.h.f1[headers.h.f2+:16] = headers.h.f4"),
              std::string::npos);
}

TEST_F(StrengthReductionTest, EnablePlusSliceToShiftTransformOnSignedSource) {
    GTestStrengthReductionPolicy policy(true, false, true);
    auto test = createStrengthReductionTestCase(P4_SOURCE(R"(
            int<32> signedValue = -1;
            headers.h.f4 = signedValue[headers.h.f2+:16];
        )"),
                                                &policy);

    Util::SourceCodeBuilder builder;
    ToP4 top4(builder, false);
    test->program->apply(top4);

    std::string program_string = builder.toString();
    EXPECT_EQ(program_string.find("[headers.h.f2+:16]"), std::string::npos);
    EXPECT_EQ(program_string.find("(bit<32>)signedValue"), std::string::npos);
    EXPECT_NE(program_string.find(" >> headers.h.f2)[15:0]"), std::string::npos);
}

TEST_F(StrengthReductionTest, PlusSliceOfShrMismatchedWidths) {
    auto test = createStrengthReductionTestCase(P4_SOURCE(R"(
        bit<4> idx = (bit<4>)headers.h.f2;
        bit<8> sh = (bit<8>)headers.h.f3;
        headers.h.f4 = (headers.h.f1 >> sh)[idx+:16];
    )"));
    ASSERT_TRUE(test.has_value());

    Util::SourceCodeBuilder builder;
    ToP4 top4(builder, false);
    test->program->apply(top4);

    std::string program_string = builder.toString();
    EXPECT_NE(program_string.find("bit<9>"), std::string::npos);
}

TEST_F(StrengthReductionTest, PlusSliceOfShrSameWidthWidensToPreventOverflow) {
    auto test = createStrengthReductionTestCase(P4_SOURCE(R"(
        bit<8> idx = (bit<8>)headers.h.f2;
        bit<8> sh = (bit<8>)headers.h.f3;
        headers.h.f4 = (headers.h.f1 >> sh)[idx+:16];
    )"));
    ASSERT_TRUE(test.has_value());

    Util::SourceCodeBuilder builder;
    ToP4 top4(builder, false);
    test->program->apply(top4);

    std::string program_string = builder.toString();
    EXPECT_NE(program_string.find("bit<9>"), std::string::npos);
}

TEST_F(StrengthReductionTest, PlusSliceOfShrByZero) {
    auto test = createStrengthReductionTestCase(P4_SOURCE(R"(
        bit<4> idx = (bit<4>)headers.h.f2;
        headers.h.f4 = (headers.h.f1 >> 8w0)[idx+:16];
    )"));
    ASSERT_TRUE(test.has_value());

    Util::SourceCodeBuilder builder;
    ToP4 top4(builder, false);
    test->program->apply(top4);

    std::string program_string = builder.toString();
    EXPECT_EQ(program_string.find(">>"), std::string::npos);
    EXPECT_NE(program_string.find("+:16]"), std::string::npos);
}

TEST_F(StrengthReductionTest, PlusSliceOfShrAtMaximumSupportedWidth) {
    auto test = createStrengthReductionTestCase(P4_SOURCE(R"(
        bit<2048> idx = (bit<2048>)headers.h.f2;
        bit<2048> sh = (bit<2048>)headers.h.f3;
        headers.h.f4 = (headers.h.f1 >> sh)[idx+:16];
    )"));
    ASSERT_TRUE(test.has_value());

    Util::SourceCodeBuilder builder;
    ToP4 top4(builder, false);
    test->program->apply(top4);

    std::string program_string = builder.toString();
    EXPECT_EQ(program_string.find("bit<2049>"), std::string::npos);
    EXPECT_NE(program_string.find(">>"), std::string::npos);
}

}  // namespace P4::Test
