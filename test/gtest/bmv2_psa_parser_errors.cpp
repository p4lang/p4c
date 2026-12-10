// SPDX-FileCopyrightText: 2026 Abhishek Agarwal
//
// SPDX-License-Identifier: Apache-2.0

#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <string_view>

#include "backends/bmv2/common/JsonObjects.h"
#include "backends/bmv2/common/options.h"
#include "backends/bmv2/psa_switch/midend.h"
#include "backends/bmv2/psa_switch/options.h"
#include "backends/bmv2/psa_switch/psaSwitch.h"
#include "helpers.h"
#include "lib/json.h"

namespace P4::Test {

namespace {

using namespace P4::literals;
using Util::JsonArray;
using Util::JsonObject;
using Util::JsonValue;

std::optional<int> verifyErrorCode(const BMV2::JsonObjects &json) {
    for (const auto *parser : *json.parsers) {
        for (const auto *state : *parser->to<JsonObject>()->getAs<JsonArray>("parse_states"_cs)) {
            for (const auto *op : *state->to<JsonObject>()->getAs<JsonArray>("parser_ops"_cs)) {
                const auto *primitive = op->to<JsonObject>();
                if (primitive->getAs<JsonValue>("op"_cs)->getString() != "verify") continue;
                const auto *error =
                    primitive->getAs<JsonArray>("parameters"_cs)->at(1)->to<JsonObject>();
                const auto value = error->getAs<JsonValue>("value"_cs)->getString();
                return std::stoi(value.string(), nullptr, 16);
            }
        }
    }
    return std::nullopt;
}

std::optional<int> errorTableCode(const BMV2::JsonObjects &json, std::string_view name) {
    for (const auto *entry : *json.errors) {
        const auto *pair = entry->to<JsonArray>();
        if (pair->at(0)->to<JsonValue>()->getString() == name) {
            return pair->at(1)->to<JsonValue>()->getInt();
        }
    }
    return std::nullopt;
}

}  // namespace

class Bmv2PsaParserErrors : public P4CTest {};

TEST_F(Bmv2PsaParserErrors, UserErrorUsedByVerifyIsInErrorTable) {
    auto test = FrontendTestCase::create(P4_SOURCE(P4Headers::PSA, R"(
        header TestHeader { bit<8> kind; }
        struct Headers { TestHeader test; }
        struct Metadata { }

        error { UnexpectedKind }

        parser IngressParse(packet_in packet, out Headers hdr, inout Metadata meta,
                            in psa_ingress_parser_input_metadata_t istd,
                            in Metadata resubmit_meta, in Metadata recirculate_meta) {
            state start {
                packet.extract(hdr.test);
                verify(hdr.test.kind == 8w1, error.UnexpectedKind);
                transition accept;
            }
        }

        control IngressImpl(inout Headers hdr, inout Metadata meta,
                            in psa_ingress_input_metadata_t istd,
                            inout psa_ingress_output_metadata_t ostd) {
            apply {
                if (istd.parser_error == error.UnexpectedKind) {
                    ingress_drop(ostd);
                } else {
                    send_to_port(ostd, (PortId_t) 2);
                }
            }
        }

        control IngressDeparse(packet_out packet,
                               out Metadata clone_i2e_meta, out Metadata resubmit_meta,
                               out Metadata normal_meta, inout Headers hdr, in Metadata meta,
                               in psa_ingress_output_metadata_t istd) {
            apply { packet.emit(hdr.test); }
        }

        parser EgressParse(packet_in packet, out Headers hdr, inout Metadata meta,
                           in psa_egress_parser_input_metadata_t istd,
                           in Metadata normal_meta, in Metadata clone_i2e_meta,
                           in Metadata clone_e2e_meta) {
            state start {
                packet.extract(hdr.test);
                transition accept;
            }
        }

        control EgressImpl(inout Headers hdr, inout Metadata meta,
                           in psa_egress_input_metadata_t istd,
                           inout psa_egress_output_metadata_t ostd) {
            apply { }
        }

        control EgressDeparse(packet_out packet,
                              out Metadata clone_e2e_meta, out Metadata recirculate_meta,
                              inout Headers hdr, in Metadata meta,
                              in psa_egress_output_metadata_t istd,
                              in psa_egress_deparser_input_metadata_t edstd) {
            apply { packet.emit(hdr.test); }
        }

        IngressPipeline(IngressParse(), IngressImpl(), IngressDeparse()) ip;
        EgressPipeline(EgressParse(), EgressImpl(), EgressDeparse()) ep;
        PSA_Switch(ip, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
    )"));
    ASSERT_TRUE(test);

    BMV2::PsaSwitchContext context;
    AutoCompileContext contextGuard(&context);
    auto &options = context.options();
    options.langVersion = CompilerOptions::FrontendVersion::P4_16;
    BMV2::PsaSwitchMidEnd midEnd(options);
    const auto *program = test->program;
    const auto *toplevel = midEnd.process(program);
    ASSERT_NE(toplevel, nullptr);

    BMV2::PsaSwitchBackend backend(options, &midEnd.refMap, &midEnd.typeMap, &midEnd.enumMap);
    BMV2::BMV2Context backendContext(context);
    AutoCompileContext backendContextGuard(&backendContext);
    backend.convert(toplevel);
    ASSERT_EQ(::P4::errorCount(), 0u);

    const auto verifyCode = verifyErrorCode(*backend.json);
    ASSERT_TRUE(verifyCode) << "no verify() in the parser JSON";
    const auto tableCode = errorTableCode(*backend.json, "UnexpectedKind");
    ASSERT_TRUE(tableCode) << "UnexpectedKind is missing from the JSON error table";
    EXPECT_EQ(*tableCode, *verifyCode);
}

}  // namespace P4::Test
