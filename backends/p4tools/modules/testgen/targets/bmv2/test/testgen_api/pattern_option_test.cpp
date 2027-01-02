// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
//
// SPDX-License-Identifier: Apache-2.0

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "test/gtest/helpers.h"

#include "backends/p4tools/modules/testgen/options.h"
#include "backends/p4tools/modules/testgen/targets/bmv2/test/gtest_utils.h"
#include "backends/p4tools/modules/testgen/targets/bmv2/test_backend/protobuf_ir.h"
#include "backends/p4tools/modules/testgen/testgen.h"

namespace P4::P4Tools::Test {

using namespace P4::literals;

using testing::AllOf;
using testing::AnyOf;
using testing::Contains;
using testing::Each;
using testing::HasSubstr;
using testing::Not;
using testing::SizeIs;

class P4TestgenPatternOptionTest : public P4TestgenBmv2Test {
 protected:
    /// Generates tests with @param pattern for a program, which has @param ingress as its ingress
    /// control. Returns the formatted tests.
    static std::vector<std::string> generateTests(const std::string &ingress,
                                                  const std::string &pattern) {
        const std::string program = R"p4(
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
)p4" + ingress + R"p4(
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
        auto source = P4_SOURCE(P4Headers::V1MODEL, program.c_str());
        auto &testgenOptions = P4Testgen::TestgenOptions::get();
        testgenOptions.target = "bmv2"_cs;
        testgenOptions.arch = "v1model"_cs;
        testgenOptions.testBackend = "PROTOBUF_IR"_cs;
        testgenOptions.testBaseName = "dummy"_cs;
        testgenOptions.seed = 1;
        testgenOptions.maxTests = 0;
        // Create a bespoke packet for the Ethernet extract call.
        testgenOptions.minPktSize = 112;
        testgenOptions.maxPktSize = 112;
        testgenOptions.pattern = pattern;

        std::vector<std::string> tests;
        auto testListOpt = P4Testgen::Testgen::generateTests(source, testgenOptions);
        if (testListOpt.has_value()) {
            for (const auto *test : testListOpt.value()) {
                tests.push_back(
                    test->checkedTo<P4Testgen::Bmv2::ProtobufIrTest>()->getFormattedTest());
            }
        }
        return tests;
    }
};

/// Both an entry and the default action of the table can execute the same action.
constexpr const char *SHARED_ACTION = R"p4(
control ingress(inout Headers hdr, inout Metadata meta, inout standard_metadata_t sm) {
  action set_type(bit<16> type) {
      hdr.eth_hdr.ether_type = type;
  }
  table forward {
      key = { hdr.eth_hdr.dst_addr : exact; }
      actions = { set_type; }
      const default_action = set_type(0xAAAA);
  }
  apply {
      if (hdr.eth_hdr.src_addr == 0) {
          exit;
      }
      forward.apply();
  }
}
)p4";

/// Two independent tables.
constexpr const char *TWO_TABLES = R"p4(
control ingress(inout Headers hdr, inout Metadata meta, inout standard_metadata_t sm) {
  action set_type(bit<16> type) {
      hdr.eth_hdr.ether_type = type;
  }
  table first {
      key = { hdr.eth_hdr.dst_addr : exact; }
      actions = { set_type; @defaultonly NoAction; }
      const default_action = NoAction;
  }
  table second {
      key = { hdr.eth_hdr.src_addr : exact; }
      actions = { set_type; @defaultonly NoAction; }
      const default_action = NoAction;
  }
  apply {
      first.apply();
      second.apply();
  }
}
)p4";

/// The traces of a test, in which the table hits an entry or executes its default action.
std::string hit(const std::string &table) { return "[Table Branch: " + table + " |"; }
std::string miss(const std::string &table) {
    return "[Table Branch: " + table + " Choosing default action";
}

TEST_F(P4TestgenPatternOptionTest, TableApplication) {
    // Applying the table is enough, it can either hit or miss.
    EXPECT_THAT(generateTests(SHARED_ACTION, "ingress.forward"),
                AllOf(SizeIs(2), Contains(HasSubstr(hit("ingress.forward"))),
                      Contains(HasSubstr(miss("ingress.forward")))));
}

TEST_F(P4TestgenPatternOptionTest, TableHit) {
    // The default action executes the same action as the entry, but it is not a hit.
    for (const auto *pattern : {"ingress.forward(hit)", " ingress.forward( hit ) "}) {
        EXPECT_THAT(generateTests(SHARED_ACTION, pattern),
                    AllOf(SizeIs(1), Each(HasSubstr(hit("ingress.forward")))));
    }
}

TEST_F(P4TestgenPatternOptionTest, ForbiddenTableHit) {
    // Either the table misses or the program exits before it applies the table.
    EXPECT_THAT(generateTests(SHARED_ACTION, "!ingress.forward(hit)"),
                AllOf(SizeIs(2), Each(Not(HasSubstr(hit("ingress.forward"))))));
}

TEST_F(P4TestgenPatternOptionTest, CombinedTableHits) {
    const auto hitFirst = HasSubstr(hit("ingress.first"));
    const auto hitSecond = HasSubstr(hit("ingress.second"));

    EXPECT_THAT(generateTests(TWO_TABLES, "ingress.first(hit);ingress.second(hit)"),
                AllOf(SizeIs(1), Each(AllOf(hitFirst, hitSecond))));
    EXPECT_THAT(generateTests(TWO_TABLES, "ingress.first(hit)+ingress.second(hit)"),
                AllOf(SizeIs(3), Each(AnyOf(hitFirst, hitSecond))));
    // The second table may still miss.
    EXPECT_THAT(generateTests(TWO_TABLES, "ingress.first(hit);ingress.second"),
                AllOf(SizeIs(2), Each(hitFirst), Contains(hitSecond), Contains(Not(hitSecond))));
    // The tables are applied in the opposite order.
    EXPECT_THAT(generateTests(TWO_TABLES, "ingress.second(hit);ingress.first(hit)"), SizeIs(0));
}

}  // namespace P4::P4Tools::Test
