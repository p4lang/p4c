#include <core.p4>
#include <ubpf_model.p4>

header ethernet_t {
    bit<48> dstAddr;
    bit<48> srcAddr;
    bit<16> etherType;
}

struct Headers_t {
    ethernet_t ethernet;
}

struct metadata {
}

parser prs(packet_in p, out Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    state start {
        p.extract<ethernet_t>(headers.ethernet);
        transition accept;
    }
}

control pipe(inout Headers_t hdr, inout metadata meta, inout standard_metadata std_meta) {
    @name("pipe.set_dst") action set_dst(@name("dst") bit<48> dst) {
        hdr.ethernet.srcAddr = hdr.ethernet.dstAddr;
        hdr.ethernet.dstAddr = dst;
    }
    @name("pipe.tbl") table tbl_0 {
        actions = {
            set_dst();
        }
        default_action = set_dst(48w0xa0b0c0d0e0f);
    }
    apply {
        tbl_0.apply();
    }
}

control dprs(packet_out packet, in Headers_t headers) {
    @hidden action headers_param_name48() {
        packet.emit<ethernet_t>(headers.ethernet);
    }
    @hidden table tbl_headers_param_name48 {
        actions = {
            headers_param_name48();
        }
        const default_action = headers_param_name48();
    }
    apply {
        tbl_headers_param_name48.apply();
    }
}

ubpf<Headers_t, metadata>(prs(), pipe(), dprs()) main;
