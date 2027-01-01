#include <core.p4>
#include <dpdk/psa.p4>

struct EMPTY {
}

header ethernet_t {
    bit<48> dstAddr;
    bit<48> srcAddr;
    bit<16> etherType;
    int<8>  code;
}

struct headers_t {
    ethernet_t ethernet;
}

parser MyIP(packet_in buffer, out headers_t hdr, inout EMPTY b, in psa_ingress_parser_input_metadata_t c, in EMPTY d, in EMPTY e) {
    state start {
        buffer.extract<ethernet_t>(hdr.ethernet);
        transition select(hdr.ethernet.code) {
            -8s4 &&& -8s2: range_hit;
            -8s2 &&& -8s1: range_hit;
            -8s1: exact_hit;
            8s2 &&& -8s2: mask_hit;
            default: accept;
        }
    }
    state range_hit {
        hdr.ethernet.code = 8s1;
        transition accept;
    }
    state exact_hit {
        hdr.ethernet.code = 8s2;
        transition accept;
    }
    state mask_hit {
        hdr.ethernet.code = 8s3;
        transition accept;
    }
}

parser MyEP(packet_in buffer, out EMPTY a, inout EMPTY b, in psa_egress_parser_input_metadata_t c, in EMPTY d, in EMPTY e, in EMPTY f) {
    state start {
        transition accept;
    }
}

control MyIC(inout headers_t hdr, inout EMPTY b, in psa_ingress_input_metadata_t c, inout psa_ingress_output_metadata_t d) {
    @hidden action signedparserrange60() {
        hdr.ethernet.etherType = 16w0xff;
        d.drop = false;
        d.egress_port = 32w1;
    }
    @hidden table tbl_signedparserrange60 {
        actions = {
            signedparserrange60();
        }
        const default_action = signedparserrange60();
    }
    apply {
        tbl_signedparserrange60.apply();
    }
}

control MyEC(inout EMPTY a, inout EMPTY b, in psa_egress_input_metadata_t c, inout psa_egress_output_metadata_t d) {
    apply {
    }
}

control MyID(packet_out buffer, out EMPTY a, out EMPTY b, out EMPTY c, inout headers_t hdr, in EMPTY e, in psa_ingress_output_metadata_t f) {
    @hidden action signedparserrange73() {
        buffer.emit<ethernet_t>(hdr.ethernet);
    }
    @hidden table tbl_signedparserrange73 {
        actions = {
            signedparserrange73();
        }
        const default_action = signedparserrange73();
    }
    apply {
        tbl_signedparserrange73.apply();
    }
}

control MyED(packet_out buffer, out EMPTY a, out EMPTY b, inout EMPTY c, in EMPTY d, in psa_egress_output_metadata_t e, in psa_egress_deparser_input_metadata_t f) {
    apply {
    }
}

IngressPipeline<headers_t, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY>(MyIP(), MyIC(), MyID()) pipe;
EgressPipeline<EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY>(MyEP(), MyEC(), MyED()) ep;
PSA_Switch<headers_t, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY>(pipe, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
