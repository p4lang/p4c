// SPDX-FileCopyrightText: 2024 The P4 Language Consortium
//
// SPDX-License-Identifier: Apache-2.0

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>
#include <vector>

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

TEST_F(P4TestgenLibrary, SecondPassPacketMetadata) {
    auto source = P4_SOURCE(P4Headers::V1MODEL, R"p4(
header probe_t {
    bit<8> length;
    bit<8> ingress_type;
    bit<8> egress_type;
    bit<8> path;
}
header tag_t { bit<32> value; }
struct Headers { probe_t probe; tag_t tag; }
struct Metadata { @field_list(0) bool second_pass; }

parser parse(packet_in pkt, out Headers hdr, inout Metadata meta, inout standard_metadata_t sm) {
    state start {
        pkt.extract(hdr.probe);
        transition accept;
    }
}
control ingress(inout Headers hdr, inout Metadata meta, inout standard_metadata_t sm) {
    apply {
        if (!meta.second_pass) {
            // Only recirculation sees the extra four bytes on the next pass.
            hdr.tag.setValid();
            hdr.tag.value = 0;
            if (hdr.probe.path == 0) {
                meta.second_pass = true;
                resubmit_preserving_field_list(0);
            }
        } else {
            hdr.probe.length = (bit<8>)sm.packet_length;
            hdr.probe.ingress_type = (bit<8>)sm.instance_type;
            // Force both possible input lengths to be explored on each path.
            if (sm.packet_length == 64 || sm.packet_length == 68) {
                sm.egress_spec = 1;
            } else {
                sm.egress_spec = 2;
            }
        }
    }
}
control egress(inout Headers hdr, inout Metadata meta, inout standard_metadata_t sm) {
    apply {
        if (!meta.second_pass) {
            meta.second_pass = true;
            recirculate_preserving_field_list(0);
        }
        hdr.probe.egress_type = (bit<8>)sm.instance_type;
    }
}
control deparse(packet_out pkt, in Headers hdr) {
    apply { pkt.emit(hdr); }
}
control verifyChecksum(inout Headers hdr, inout Metadata meta) { apply {} }
control computeChecksum(inout Headers hdr, inout Metadata meta) { apply {} }
V1Switch(parse(), verifyChecksum(), ingress(), egress(), computeChecksum(), deparse()) main;
)p4");

    auto &options = P4Testgen::TestgenOptions::get();
    options.target = "bmv2"_cs;
    options.arch = "v1model"_cs;
    options.testBackend = "PROTOBUF"_cs;
    options.testBaseName = "second_pass"_cs;
    options.minPktSize = 64 * 8;
    options.maxPktSize = 65 * 8;
    options.maxTests = 0;

    auto tests = P4Testgen::Testgen::generateTests(source, options);
    ASSERT_TRUE(tests.has_value());
    std::vector<std::string> outputs;
    for (const auto *test : *tests) {
        outputs.push_back(test->checkedTo<P4Testgen::Bmv2::ProtobufTest>()->getFormattedTest());
    }

    // The first three output bytes hold length, ingress type and egress type.
    const auto packet = [](const char *prefix) {
        return ::testing::HasSubstr(std::string("expected_output_packet {\n  packet: \"") + prefix);
    };
    ASSERT_EQ(outputs.size(), 4u);
    // Resubmit keeps the original length.
    EXPECT_THAT(outputs, ::testing::Contains(packet(R"(\x40\x06\x00)")));
    EXPECT_THAT(outputs, ::testing::Contains(packet(R"(\x41\x06\x00)")));
    // Recirculation includes the four-byte tag.
    EXPECT_THAT(outputs, ::testing::Contains(packet(R"(\x44\x04\x00)")));
    EXPECT_THAT(outputs, ::testing::Contains(packet(R"(\x45\x04\x00)")));
}
}  // namespace P4::P4Tools::Test
