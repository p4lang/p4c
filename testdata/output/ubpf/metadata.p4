#include <core.p4>
#include <ubpf_model.p4>

@ethernetaddress typedef bit<48> EthernetAddress;
header Ethernet_h {
    EthernetAddress dstAddr;
    EthernetAddress srcAddr;
    bit<16>         etherType;
}

header Wide_h {
    bit<3>  prefix;
    bit<72> a;
    bit<68> b;
    bit<1>  tail;
    bit<2>  c;
    bit<32> d;
    bit<63> e;
    bit<7>  f;
}

header Unaligned_h {
    bit<1>  a;
    bit<9>  b;
    bit<4>  c;
    bit<3>  d;
    bit<12> e;
    bit<8>  f;
    bit<6>  g;
    bit<12> h;
    bit<10> i;
    bit<7>  j;
    bit<3>  k;
    bit<33> l;
    bit<20> m;
}

struct Headers_t {
    Ethernet_h  ethernet;
    Wide_h      wide;
    Unaligned_h unaligned;
}

struct metadata {
    bit<16> etherType;
}

parser prs(packet_in p, out Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    state start {
        p.extract(headers.ethernet);
        transition select(headers.ethernet.etherType) {
            0x88b5: parse_unaligned;
            default: accept;
        }
    }
    state parse_unaligned {
        p.extract(headers.wide);
        p.extract(headers.unaligned);
        transition accept;
    }
}

control pipe(inout Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    action fill_metadata() {
        meta.etherType = headers.ethernet.etherType;
    }
    table tbl {
        key = {
            headers.ethernet.etherType: exact;
        }
        actions = {
            fill_metadata;
            NoAction;
        }
    }
    action change_etherType() {
        headers.ethernet.etherType = 0x86dd;
    }
    table meta_based_tbl {
        key = {
            meta.etherType: exact;
        }
        actions = {
            change_etherType;
            NoAction;
        }
    }
    apply {
        if (headers.unaligned.isValid()) {
            headers.unaligned.d = (bit<3>)headers.unaligned.f;
            if (headers.wide.e == 0x7fffffffffffffff) {
                headers.wide.f = 0;
            }
        } else {
            tbl.apply();
            meta_based_tbl.apply();
        }
    }
}

control DeparserImpl(packet_out packet, in Headers_t headers) {
    apply {
        packet.emit(headers.ethernet);
        packet.emit(headers.unaligned);
        packet.emit(headers.wide);
    }
}

ubpf(prs(), pipe(), DeparserImpl()) main;
