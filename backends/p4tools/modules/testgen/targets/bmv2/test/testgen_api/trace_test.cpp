// SPDX-FileCopyrightText: 2027 Abhishek Agarwal
//
// SPDX-License-Identifier: Apache-2.0

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "test/gtest/helpers.h"

#include "backends/p4tools/modules/testgen/options.h"
#include "backends/p4tools/modules/testgen/targets/bmv2/test/gtest_utils.h"
#include "backends/p4tools/modules/testgen/targets/bmv2/test_backend/protobuf_ir.h"
#include "backends/p4tools/modules/testgen/testgen.h"

namespace P4::P4Tools::Test {

using namespace P4::literals;

class P4TestgenTraceTest : public P4TestgenBmv2Test {};

TEST_F(P4TestgenTraceTest, ShowsTheHashOfTheExpectedPacket) {
    auto &testgenOptions = P4Testgen::TestgenOptions::get();
    testgenOptions.target = "bmv2"_cs;
    testgenOptions.arch = "v1model"_cs;
    auto projectRoot = P4CTestEnvironment::getProjectRoot();
    testgenOptions.preprocessor_options = "-I" + (projectRoot / "p4include").string();
    testgenOptions.file = (projectRoot / "testdata/bmv2/v1model/bmv2_hash_2.p4").string();
    testgenOptions.testBackend = "PROTOBUF_IR"_cs;
    testgenOptions.testBaseName = "dummy"_cs;
    testgenOptions.seed = 1;
    testgenOptions.maxTests = 1;
    // The packet holds exactly the two headers of the program.
    testgenOptions.minPktSize = 144;
    testgenOptions.maxPktSize = 144;

    auto testList = P4Testgen::Testgen::generateTests(testgenOptions);
    ASSERT_TRUE(testList.has_value());
    ASSERT_EQ(testList->size(), 1);
    const auto *protobufIrTest =
        testList->front()->checkedTo<P4Tools::P4Testgen::Bmv2::ProtobufIrTest>();
    // The program writes the hash 0x4444 to the field a, which is 17476.
    EXPECT_THAT(protobufIrTest->getFormattedTest(), testing::HasSubstr("a:17476;"));
    EXPECT_THAT(protobufIrTest->getFormattedTest(),
                testing::HasSubstr(R"(\xBB\xBB\x00\x00\x44\x44")"));
}

}  // namespace P4::P4Tools::Test
