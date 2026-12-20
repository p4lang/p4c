#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header h_t {
    bit<128> f;
}

struct headers_t {
    h_t h;
}

struct metadata_t {
}

parser p(packet_in packet, out headers_t hdr, inout metadata_t meta, inout standard_metadata_t std_meta) {
    state start {
        packet.extract<h_t>(hdr.h);
        transition accept;
    }
}

control verifyChecksum(inout headers_t hdr, inout metadata_t meta) {
    apply {
    }
}

control ingress(inout headers_t hdr, inout metadata_t meta, inout standard_metadata_t std_meta) {
    @name("ingress.a_hit") action a_hit() {
        std_meta.egress_spec = 9w1;
    }
    @name("ingress.a_miss") action a_miss() {
        std_meta.egress_spec = 9w2;
    }
    @name("ingress.t") table t_0 {
        key = {
            hdr.h.f: lpm @name("hdr.h.f");
        }
        actions = {
            a_hit();
            a_miss();
        }
        const entries = {
                        128w0x20000000000000000000000000000000 &&& 128w0xe0000000000000000000000000000000 : a_hit();
        }
        const default_action = a_miss();
    }
    apply {
        t_0.apply();
    }
}

control egress(inout headers_t hdr, inout metadata_t meta, inout standard_metadata_t std_meta) {
    apply {
    }
}

control updateChecksum(inout headers_t hdr, inout metadata_t meta) {
    apply {
    }
}

control deparser(packet_out packet, in headers_t hdr) {
    apply {
        packet.emit<h_t>(hdr.h);
    }
}

V1Switch<headers_t, metadata_t>(p(), verifyChecksum(), ingress(), egress(), updateChecksum(), deparser()) main;
