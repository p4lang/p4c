#include <core.p4>
#include <bmv2/psa.p4>

header ethernet_t {
    bit<48> dstAddr;
    bit<48> srcAddr;
    bit<16> etherType;
}

header ipv4_t {
    bit<4>  version;
    bit<4>  ihl;
    bit<8>  diffserv;
    bit<16> totalLen;
    bit<16> identification;
    bit<3>  flags;
    bit<13> fragOffset;
    bit<8>  ttl;
    bit<8>  protocol;
    bit<16> hdrChecksum;
    bit<32> srcAddr;
    bit<32> dstAddr;
}

header ipv6_t {
    bit<4>   version;
    bit<8>   trafficClass;
    bit<20>  flowLabel;
    bit<16>  payloadLen;
    bit<8>   nextHdr;
    bit<8>   hopLimit;
    bit<128> srcAddr;
    bit<128> dstAddr;
}

header mpls_t {
    bit<20> label;
    bit<3>  tc;
    bit<1>  stack;
    bit<8>  ttl;
}

struct empty_metadata_t {
}

struct fwd_metadata_t {
}

struct metadata {
}

struct headers {
    ethernet_t ethernet;
    ipv4_t     ipv4;
    ipv6_t     ipv6;
    mpls_t     mpls;
}

parser IngressParserImpl(packet_in pkt, out headers hdr, inout metadata user_meta, in psa_ingress_parser_input_metadata_t istd, in empty_metadata_t resubmit_meta, in empty_metadata_t recirculate_meta) {
    state start {
        pkt.extract<ethernet_t>(hdr.ethernet);
        transition select(hdr.ethernet.etherType) {
            16w0x800: parse_ipv4;
            16w0x8847: parse_mpls;
            default: accept;
        }
    }
    state parse_ipv4 {
        pkt.extract<ipv4_t>(hdr.ipv4);
        transition accept;
    }
    state parse_mpls {
        pkt.extract<mpls_t>(hdr.mpls);
        transition accept;
    }
}

control ingress(inout headers hdr, inout metadata user_meta, in psa_ingress_input_metadata_t istd, inout psa_ingress_output_metadata_t ostd) {
    @name("ingress.tmp") bit<16> tmp;
    @noWarn("unused") @name(".send_to_port") action send_to_port_0() {
        ostd.drop = false;
        ostd.multicast_group = 32w0;
        ostd.egress_port = (bit<32>)hdr.ethernet.dstAddr;
    }
    @hidden action psaparsererrortest78() {
        tmp = 16w1;
    }
    @hidden action psaparsererrortest80() {
        tmp = 16w2;
    }
    @hidden action psaparsererrortest82() {
        tmp = 16w3;
    }
    @hidden action psaparsererrortest84() {
        tmp = 16w4;
    }
    @hidden action psaparsererrortest86() {
        tmp = 16w5;
    }
    @hidden action psaparsererrortest88() {
        tmp = 16w6;
    }
    @hidden action psaparsererrortest90() {
        tmp = 16w7;
    }
    @hidden action psaparsererrortest76() {
        tmp = 16w8;
    }
    @hidden action psaparsererrortest139() {
        hdr.ethernet.dstAddr[47:32] = tmp;
        hdr.ethernet.dstAddr[31:0] = (bit<32>)(bit<64>)istd.ingress_timestamp;
    }
    @hidden table tbl_send_to_port {
        actions = {
            send_to_port_0();
        }
        const default_action = send_to_port_0();
    }
    @hidden table tbl_psaparsererrortest76 {
        actions = {
            psaparsererrortest76();
        }
        const default_action = psaparsererrortest76();
    }
    @hidden table tbl_psaparsererrortest78 {
        actions = {
            psaparsererrortest78();
        }
        const default_action = psaparsererrortest78();
    }
    @hidden table tbl_psaparsererrortest80 {
        actions = {
            psaparsererrortest80();
        }
        const default_action = psaparsererrortest80();
    }
    @hidden table tbl_psaparsererrortest82 {
        actions = {
            psaparsererrortest82();
        }
        const default_action = psaparsererrortest82();
    }
    @hidden table tbl_psaparsererrortest84 {
        actions = {
            psaparsererrortest84();
        }
        const default_action = psaparsererrortest84();
    }
    @hidden table tbl_psaparsererrortest86 {
        actions = {
            psaparsererrortest86();
        }
        const default_action = psaparsererrortest86();
    }
    @hidden table tbl_psaparsererrortest88 {
        actions = {
            psaparsererrortest88();
        }
        const default_action = psaparsererrortest88();
    }
    @hidden table tbl_psaparsererrortest90 {
        actions = {
            psaparsererrortest90();
        }
        const default_action = psaparsererrortest90();
    }
    @hidden table tbl_psaparsererrortest139 {
        actions = {
            psaparsererrortest139();
        }
        const default_action = psaparsererrortest139();
    }
    apply {
        tbl_send_to_port.apply();
        tbl_psaparsererrortest76.apply();
        if (istd.parser_error == error.NoError) {
            tbl_psaparsererrortest78.apply();
        } else if (istd.parser_error == error.PacketTooShort) {
            tbl_psaparsererrortest80.apply();
        } else if (istd.parser_error == error.NoMatch) {
            tbl_psaparsererrortest82.apply();
        } else if (istd.parser_error == error.StackOutOfBounds) {
            tbl_psaparsererrortest84.apply();
        } else if (istd.parser_error == error.HeaderTooShort) {
            tbl_psaparsererrortest86.apply();
        } else if (istd.parser_error == error.ParserTimeout) {
            tbl_psaparsererrortest88.apply();
        } else if (istd.parser_error == error.ParserInvalidArgument) {
            tbl_psaparsererrortest90.apply();
        }
        tbl_psaparsererrortest139.apply();
    }
}

parser EgressParserImpl(packet_in pkt, out headers hdr, inout metadata user_meta, in psa_egress_parser_input_metadata_t istd, in empty_metadata_t normal_meta, in empty_metadata_t clone_i2e_meta, in empty_metadata_t clone_e2e_meta) {
    state start {
        pkt.extract<ethernet_t>(hdr.ethernet);
        transition select(hdr.ethernet.etherType) {
            16w0x86dd: parse_ipv6;
            16w0x8847: parse_mpls;
            default: accept;
        }
    }
    state parse_ipv6 {
        pkt.extract<ipv6_t>(hdr.ipv6);
        transition accept;
    }
    state parse_mpls {
        pkt.extract<mpls_t>(hdr.mpls);
        transition accept;
    }
}

control egress(inout headers hdr, inout metadata user_meta, in psa_egress_input_metadata_t istd, inout psa_egress_output_metadata_t ostd) {
    @name("egress.tmp_0") bit<16> tmp_0;
    @hidden action psaparsererrortest78_0() {
        tmp_0 = 16w1;
    }
    @hidden action psaparsererrortest80_0() {
        tmp_0 = 16w2;
    }
    @hidden action psaparsererrortest82_0() {
        tmp_0 = 16w3;
    }
    @hidden action psaparsererrortest84_0() {
        tmp_0 = 16w4;
    }
    @hidden action psaparsererrortest86_0() {
        tmp_0 = 16w5;
    }
    @hidden action psaparsererrortest88_0() {
        tmp_0 = 16w6;
    }
    @hidden action psaparsererrortest90_0() {
        tmp_0 = 16w7;
    }
    @hidden action psaparsererrortest76_0() {
        tmp_0 = 16w8;
    }
    @hidden action psaparsererrortest183() {
        hdr.ethernet.srcAddr[47:32] = tmp_0;
        hdr.ethernet.srcAddr[31:0] = (bit<32>)(bit<64>)istd.egress_timestamp;
    }
    @hidden table tbl_psaparsererrortest76_0 {
        actions = {
            psaparsererrortest76_0();
        }
        const default_action = psaparsererrortest76_0();
    }
    @hidden table tbl_psaparsererrortest78_0 {
        actions = {
            psaparsererrortest78_0();
        }
        const default_action = psaparsererrortest78_0();
    }
    @hidden table tbl_psaparsererrortest80_0 {
        actions = {
            psaparsererrortest80_0();
        }
        const default_action = psaparsererrortest80_0();
    }
    @hidden table tbl_psaparsererrortest82_0 {
        actions = {
            psaparsererrortest82_0();
        }
        const default_action = psaparsererrortest82_0();
    }
    @hidden table tbl_psaparsererrortest84_0 {
        actions = {
            psaparsererrortest84_0();
        }
        const default_action = psaparsererrortest84_0();
    }
    @hidden table tbl_psaparsererrortest86_0 {
        actions = {
            psaparsererrortest86_0();
        }
        const default_action = psaparsererrortest86_0();
    }
    @hidden table tbl_psaparsererrortest88_0 {
        actions = {
            psaparsererrortest88_0();
        }
        const default_action = psaparsererrortest88_0();
    }
    @hidden table tbl_psaparsererrortest90_0 {
        actions = {
            psaparsererrortest90_0();
        }
        const default_action = psaparsererrortest90_0();
    }
    @hidden table tbl_psaparsererrortest183 {
        actions = {
            psaparsererrortest183();
        }
        const default_action = psaparsererrortest183();
    }
    apply {
        tbl_psaparsererrortest76_0.apply();
        if (istd.parser_error == error.NoError) {
            tbl_psaparsererrortest78_0.apply();
        } else if (istd.parser_error == error.PacketTooShort) {
            tbl_psaparsererrortest80_0.apply();
        } else if (istd.parser_error == error.NoMatch) {
            tbl_psaparsererrortest82_0.apply();
        } else if (istd.parser_error == error.StackOutOfBounds) {
            tbl_psaparsererrortest84_0.apply();
        } else if (istd.parser_error == error.HeaderTooShort) {
            tbl_psaparsererrortest86_0.apply();
        } else if (istd.parser_error == error.ParserTimeout) {
            tbl_psaparsererrortest88_0.apply();
        } else if (istd.parser_error == error.ParserInvalidArgument) {
            tbl_psaparsererrortest90_0.apply();
        }
        tbl_psaparsererrortest183.apply();
    }
}

control IngressDeparserImpl(packet_out pkt, out empty_metadata_t clone_i2e_meta, out empty_metadata_t resubmit_meta, out empty_metadata_t normal_meta, inout headers hdr, in metadata meta, in psa_ingress_output_metadata_t istd) {
    @hidden action psaparsererrortest197() {
        pkt.emit<ethernet_t>(hdr.ethernet);
        pkt.emit<ipv4_t>(hdr.ipv4);
        pkt.emit<mpls_t>(hdr.mpls);
    }
    @hidden table tbl_psaparsererrortest197 {
        actions = {
            psaparsererrortest197();
        }
        const default_action = psaparsererrortest197();
    }
    apply {
        tbl_psaparsererrortest197.apply();
    }
}

control EgressDeparserImpl(packet_out pkt, out empty_metadata_t clone_e2e_meta, out empty_metadata_t recirculate_meta, inout headers hdr, in metadata meta, in psa_egress_output_metadata_t istd, in psa_egress_deparser_input_metadata_t edstd) {
    @hidden action psaparsererrortest212() {
        pkt.emit<ethernet_t>(hdr.ethernet);
        pkt.emit<ipv6_t>(hdr.ipv6);
        pkt.emit<mpls_t>(hdr.mpls);
    }
    @hidden table tbl_psaparsererrortest212 {
        actions = {
            psaparsererrortest212();
        }
        const default_action = psaparsererrortest212();
    }
    apply {
        tbl_psaparsererrortest212.apply();
    }
}

IngressPipeline<headers, metadata, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(IngressParserImpl(), ingress(), IngressDeparserImpl()) ip;
EgressPipeline<headers, metadata, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(EgressParserImpl(), egress(), EgressDeparserImpl()) ep;
PSA_Switch<headers, metadata, headers, metadata, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t, empty_metadata_t>(ip, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
