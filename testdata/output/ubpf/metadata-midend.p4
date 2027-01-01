#include <core.p4>
#include <ubpf_model.p4>

header Ethernet_h {
    bit<48> dstAddr;
    bit<48> srcAddr;
    bit<16> etherType;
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
        p.extract<Ethernet_h>(headers.ethernet);
        transition select(headers.ethernet.etherType) {
            16w0x88b5: parse_unaligned;
            default: accept;
        }
    }
    state parse_unaligned {
        p.extract<Wide_h>(headers.wide);
        p.extract<Unaligned_h>(headers.unaligned);
        transition accept;
    }
}

control pipe(inout Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @noWarn("unused") @name(".NoAction") action NoAction_2() {
    }
    @name("pipe.fill_metadata") action fill_metadata() {
        meta.etherType = headers.ethernet.etherType;
    }
    @name("pipe.tbl") table tbl_0 {
        key = {
            headers.ethernet.etherType: exact @name("headers.ethernet.etherType");
        }
        actions = {
            fill_metadata();
            NoAction_1();
        }
        default_action = NoAction_1();
    }
    @name("pipe.change_etherType") action change_etherType() {
        headers.ethernet.etherType = 16w0x86dd;
    }
    @name("pipe.meta_based_tbl") table meta_based_tbl_0 {
        key = {
            meta.etherType: exact @name("meta.etherType");
        }
        actions = {
            change_etherType();
            NoAction_2();
        }
        default_action = NoAction_2();
    }
    @hidden action metadata118() {
        headers.wide.f = 7w0;
    }
    @hidden action metadata115() {
        headers.unaligned.d = (bit<3>)headers.unaligned.f;
    }
    @hidden table tbl_metadata115 {
        actions = {
            metadata115();
        }
        const default_action = metadata115();
    }
    @hidden table tbl_metadata118 {
        actions = {
            metadata118();
        }
        const default_action = metadata118();
    }
    apply {
        if (headers.unaligned.isValid()) {
            tbl_metadata115.apply();
            if (headers.wide.e == 63w0x7fffffffffffffff) {
                tbl_metadata118.apply();
            }
        } else {
            tbl_0.apply();
            meta_based_tbl_0.apply();
        }
    }
}

control DeparserImpl(packet_out packet, in Headers_t headers) {
    @hidden action metadata131() {
        packet.emit<Ethernet_h>(headers.ethernet);
        packet.emit<Unaligned_h>(headers.unaligned);
        packet.emit<Wide_h>(headers.wide);
    }
    @hidden table tbl_metadata131 {
        actions = {
            metadata131();
        }
        const default_action = metadata131();
    }
    apply {
        tbl_metadata131.apply();
    }
}

ubpf<Headers_t, metadata>(prs(), pipe(), DeparserImpl()) main;
