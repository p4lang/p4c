// SPDX-FileCopyrightText: 2024 The P4 Language Consortium
//
// SPDX-License-Identifier: Apache-2.0

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "test/gtest/helpers.h"

#include "backends/p4tools/modules/testgen/options.h"
#include "backends/p4tools/modules/testgen/targets/bmv2/test/gtest_utils.h"
#include "backends/p4tools/modules/testgen/targets/bmv2/test_backend/protobuf.h"
#include "backends/p4tools/modules/testgen/targets/bmv2/test_backend/protobuf_ir.h"
#include "backends/p4tools/modules/testgen/testgen.h"

namespace P4::P4Tools::Test {

using namespace P4::literals;

class P4TestgenLibrary : public P4TestgenBmv2Test {};

TEST_F(P4TestgenLibrary, GeneratesCorrectProtobufIrTest) {
    std::stringstream streamTest;
    streamTest << R"p4(
header ethernet_t {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> ether_type;
}

struct Headers {
  ethernet_t eth_hdr;
}

struct Metadata {  }
parser parse(packet_in pkt, out Headers hdr, inout Metadata m, inout standard_metadata_t sm) {
  state start {
      pkt.extract(hdr.eth_hdr);
      transition accept;
  }
}
control ingress(inout Headers hdr, inout Metadata meta, inout standard_metadata_t sm) {
  apply {
      if (hdr.eth_hdr.dst_addr == 0xDEADDEADDEAD && hdr.eth_hdr.src_addr == 0xBEEFBEEFBEEF && hdr.eth_hdr.ether_type == 0xF00D) {
          mark_to_drop(sm);
      }
  }
}
control egress(inout Headers hdr, inout Metadata meta, inout standard_metadata_t sm) {
  apply {}
}
control deparse(packet_out pkt, in Headers hdr) {
  apply {
    pkt.emit(hdr.eth_hdr);
  }
}
control verifyChecksum(inout Headers hdr, inout Metadata meta) {
  apply {}
}
control computeChecksum(inout Headers hdr, inout Metadata meta) {
  apply {}
}
V1Switch(parse(), verifyChecksum(), ingress(), egress(), computeChecksum(), deparse()) main;
)p4";

    auto source = P4_SOURCE(P4Headers::V1MODEL, streamTest.str().c_str());
    auto &testgenOptions = P4Testgen::TestgenOptions::get();
    testgenOptions.target = "bmv2"_cs;
    testgenOptions.arch = "v1model"_cs;
    testgenOptions.testBackend = "PROTOBUF_IR"_cs;
    testgenOptions.testBaseName = "dummy"_cs;
    // Create a bespoke packet for the Ethernet extract call.
    testgenOptions.minPktSize = 112;
    testgenOptions.maxPktSize = 112;
    // Only generate one test.
    testgenOptions.maxTests = 1;

    {
        auto testListOpt = P4Testgen::Testgen::generateTests(source, testgenOptions);

        ASSERT_TRUE(testListOpt.has_value());
        const auto &testList = testListOpt.value();
        ASSERT_EQ(testList.size(), 1);
        const auto *protobufIrTest =
            testList[0]->checkedTo<P4Tools::P4Testgen::Bmv2::ProtobufIrTest>();
        EXPECT_THAT(protobufIrTest->getFormattedTest(), ::testing::HasSubstr(R"(input_packet)"));
    }
    /// Now try running again with the test back end set to Protobuf. The result should be the same.
    testgenOptions.testBackend = "PROTOBUF"_cs;

    auto testListOpt = P4Testgen::Testgen::generateTests(source, testgenOptions);

    ASSERT_TRUE(testListOpt.has_value());
    const auto &testList = testListOpt.value();
    ASSERT_EQ(testList.size(), 1);
    const auto *protobufTest = testList[0]->checkedTo<P4Tools::P4Testgen::Bmv2::ProtobufTest>();
    EXPECT_THAT(protobufTest->getFormattedTest(), ::testing::HasSubstr(R"(input_packet)"));
}

TEST_F(P4TestgenLibrary, SymbolicStackValidityOnlyBranchesOnOutcome) {
    auto &options = P4Testgen::TestgenOptions::get();
    options.target = "bmv2"_cs;
    options.arch = "v1model"_cs;
    options.testBackend = "PROTOBUF_IR"_cs;
    options.testBaseName = "issue6192"_cs;
    const auto root = P4CTestEnvironment::getProjectRoot();
    options.preprocessor_options = "-I" + (root / "p4include").string();
    options.file =
        (root / "testdata/bmv2/v1model/assert_assume_tests/issue6192-symbolic.p4").string();
    // A third test would mean that an indexed access forked unnecessarily.
    options.maxTests = 3;

    auto tests = P4Testgen::Testgen::generateTests(options);
    ASSERT_TRUE(tests.has_value());
    ASSERT_EQ(tests->size(), 2U);
    unsigned forwarded = 0;
    for (const auto &test : *tests) {
        const auto *irTest = test->checkedTo<P4Testgen::Bmv2::ProtobufIrTest>();
        if (irTest->getFormattedTest().find("expected_output_packet") != std::string::npos) {
            ++forwarded;
        }
    }
    EXPECT_EQ(forwarded, 1U);
}

}  // namespace P4::P4Tools::Test
