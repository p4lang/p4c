#include <core.p4>
#include <bmv2/psa.p4>

struct EMPTY {
}

header ethernet_t {
    bit<48> dstAddr;
    bit<48> srcAddr;
    bit<16> etherType;
}

struct headers_t {
    ethernet_t ethernet;
}

struct metadata_t {
    bit<48> dst;
    bit<48> src;
}

parser MyIP(packet_in buffer, out headers_t hdr, inout metadata_t meta, in psa_ingress_parser_input_metadata_t c, in EMPTY d, in EMPTY e) {
    state start {
        buffer.extract<ethernet_t>(hdr.ethernet);
        transition accept;
    }
}

parser MyEP(packet_in buffer, out EMPTY a, inout EMPTY b, in psa_egress_parser_input_metadata_t c, in EMPTY d, in EMPTY e, in EMPTY f) {
    state start {
        transition accept;
    }
}

control MyIC(inout headers_t hdr, inout metadata_t meta, in psa_ingress_input_metadata_t c, inout psa_ingress_output_metadata_t d) {
    @name("MyIC.rewrite") action rewrite() {
        if (hdr.ethernet.etherType == 16w0x800) {
            meta.dst = hdr.ethernet.dstAddr + 48w1;
            hdr.ethernet.dstAddr = hdr.ethernet.dstAddr + 48w1;
            meta.src = hdr.ethernet.srcAddr + 48w2;
            hdr.ethernet.srcAddr = hdr.ethernet.srcAddr + 48w2;
        }
    }
    @name("MyIC.tbl") table tbl_0 {
        key = {
            hdr.ethernet.etherType: exact @name("hdr.ethernet.etherType");
        }
        actions = {
            rewrite();
        }
        const default_action = rewrite();
        const entries = {
                        16w0x800 : rewrite();
        }
    }
    @hidden action psapredicationdependencyset77() {
        d.drop = false;
        d.egress_port = 32w1;
    }
    @hidden table tbl_psapredicationdependencyset77 {
        actions = {
            psapredicationdependencyset77();
        }
        const default_action = psapredicationdependencyset77();
    }
    apply {
        tbl_0.apply();
        tbl_psapredicationdependencyset77.apply();
    }
}

control MyEC(inout EMPTY a, inout EMPTY b, in psa_egress_input_metadata_t c, inout psa_egress_output_metadata_t d) {
    apply {
    }
}

control MyID(packet_out buffer, out EMPTY a, out EMPTY b, out EMPTY c, inout headers_t hdr, in metadata_t meta, in psa_ingress_output_metadata_t f) {
    @hidden action psapredicationdependencyset99() {
        buffer.emit<ethernet_t>(hdr.ethernet);
    }
    @hidden table tbl_psapredicationdependencyset99 {
        actions = {
            psapredicationdependencyset99();
        }
        const default_action = psapredicationdependencyset99();
    }
    apply {
        tbl_psapredicationdependencyset99.apply();
    }
}

control MyED(packet_out buffer, out EMPTY a, out EMPTY b, inout EMPTY c, in EMPTY d, in psa_egress_output_metadata_t e, in psa_egress_deparser_input_metadata_t f) {
    apply {
    }
}

IngressPipeline<headers_t, metadata_t, EMPTY, EMPTY, EMPTY, EMPTY>(MyIP(), MyIC(), MyID()) ip;
EgressPipeline<EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY>(MyEP(), MyEC(), MyED()) ep;
PSA_Switch<headers_t, metadata_t, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY>(ip, PacketReplicationEngine(), ep, BufferingQueueingEngine()) main;
