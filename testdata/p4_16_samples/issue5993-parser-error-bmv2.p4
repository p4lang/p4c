// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>
#include <bmv2/psa.p4>

error { BadChecksum }

header test_t {
    bit<16> checksum;
    bit<16> data;
}
struct headers_t { test_t test; }
struct metadata_t { }
struct empty_t { }

parser IngressParserImpl(packet_in packet,
                         out headers_t hdr,
                         inout metadata_t meta,
                         in psa_ingress_parser_input_metadata_t istd,
                         in empty_t resubmit_meta,
                         in empty_t recirculate_meta) {
    InternetChecksum() ck;
    state start {
        packet.extract(hdr.test);
        ck.clear();
        ck.add({hdr.test.data});
        verify(ck.get() == hdr.test.checksum, error.BadChecksum);
        transition accept;
    }
}

control IngressImpl(inout headers_t hdr,
                    inout metadata_t meta,
                    in psa_ingress_input_metadata_t istd,
                    inout psa_ingress_output_metadata_t ostd) {
    action mark(bit<16> value) { hdr.test.data = value; }
    table errors {
        key = { istd.parser_error: exact; }
        actions = { mark; }
        const default_action = mark(0xcccc);
        const entries = {
            error.NoError: mark(0xbbbb);
            error.BadChecksum: mark(0xaaaa);
        }
    }
    apply {
        errors.apply();
        send_to_port(ostd, (PortId_t) 1);
    }
}

control IngressDeparserImpl(packet_out packet,
                            out empty_t clone_i2e_meta,
                            out empty_t resubmit_meta,
                            out empty_t normal_meta,
                            inout headers_t hdr,
                            in metadata_t meta,
                            in psa_ingress_output_metadata_t istd) {
    apply { packet.emit(hdr.test); }
}

parser EgressParserImpl(packet_in packet,
                        out headers_t hdr,
                        inout metadata_t meta,
                        in psa_egress_parser_input_metadata_t istd,
                        in empty_t normal_meta,
                        in empty_t clone_i2e_meta,
                        in empty_t clone_e2e_meta) {
    state start {
        packet.extract(hdr.test);
        transition accept;
    }
}

control EgressImpl(inout headers_t hdr,
                   inout metadata_t meta,
                   in psa_egress_input_metadata_t istd,
                   inout psa_egress_output_metadata_t ostd) {
    apply { }
}

control EgressDeparserImpl(packet_out packet,
                           out empty_t clone_e2e_meta,
                           out empty_t recirculate_meta,
                           inout headers_t hdr,
                           in metadata_t meta,
                           in psa_egress_output_metadata_t istd,
                           in psa_egress_deparser_input_metadata_t edstd) {
    apply { packet.emit(hdr.test); }
}

IngressPipeline(IngressParserImpl(), IngressImpl(), IngressDeparserImpl()) ingress;
EgressPipeline(EgressParserImpl(), EgressImpl(), EgressDeparserImpl()) egress;
PSA_Switch(ingress, PacketReplicationEngine(), egress, BufferingQueueingEngine()) main;
