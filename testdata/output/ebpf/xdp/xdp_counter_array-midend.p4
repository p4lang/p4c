#include <core.p4>
#include <ebpf_model.p4>
#include <xdp_model.p4>

header Ethernet {
    bit<48> source;
    bit<48> destination;
    bit<16> protocol;
}

header IPv4 {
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

struct Headers {
    Ethernet ethernet;
    IPv4     ipv4;
}

parser Parser(packet_in packet, out Headers hd) {
    state start {
        packet.extract<Ethernet>(hd.ethernet);
        transition select(hd.ethernet.protocol) {
            16w0x800: parse_ipv4;
            default: accept;
        }
    }
    state parse_ipv4 {
        packet.extract<IPv4>(hd.ipv4);
        transition select(hd.ipv4.protocol) {
            default: accept;
        }
    }
}

control Ingress(inout Headers hd, in xdp_input xin, out xdp_output xout) {
    @name("Ingress.xoutdrop") bool xoutdrop_0;
    @name("Ingress.tmp") xdp_action tmp;
    @name("Ingress.counters") CounterArray(32w10, true) counters_0;
    @name("Ingress.SetTTL_action") action SetTTL_action() {
        hd.ipv4.ttl = 8w4;
        xoutdrop_0 = false;
    }
    @name("Ingress.Fallback_action") action Fallback_action() {
        xoutdrop_0 = false;
    }
    @name("Ingress.Drop_action") action Drop_action() {
        xoutdrop_0 = true;
    }
    @name("Ingress.dstmactable") table dstmactable_0 {
        key = {
            hd.ipv4.dstAddr: exact @name("hd.ipv4.dstAddr");
        }
        actions = {
            SetTTL_action();
            Fallback_action();
            Drop_action();
        }
        default_action = SetTTL_action();
        implementation = hash_table(32w64);
    }
    @hidden action xdp_counter_array88() {
        counters_0.increment(hd.ipv4.dstAddr);
    }
    @hidden action xdp_counter_array92() {
        tmp = xdp_action.XDP_DROP;
    }
    @hidden action xdp_counter_array92_0() {
        tmp = xdp_action.XDP_PASS;
    }
    @hidden action xdp_counter_array91() {
        xout.output_port = 32w0;
    }
    @hidden action xdp_counter_array92_1() {
        xout.output_action = tmp;
    }
    @hidden table tbl_xdp_counter_array88 {
        actions = {
            xdp_counter_array88();
        }
        const default_action = xdp_counter_array88();
    }
    @hidden table tbl_xdp_counter_array91 {
        actions = {
            xdp_counter_array91();
        }
        const default_action = xdp_counter_array91();
    }
    @hidden table tbl_xdp_counter_array92 {
        actions = {
            xdp_counter_array92();
        }
        const default_action = xdp_counter_array92();
    }
    @hidden table tbl_xdp_counter_array92_0 {
        actions = {
            xdp_counter_array92_0();
        }
        const default_action = xdp_counter_array92_0();
    }
    @hidden table tbl_xdp_counter_array92_1 {
        actions = {
            xdp_counter_array92_1();
        }
        const default_action = xdp_counter_array92_1();
    }
    apply {
        if (hd.ipv4.isValid()) {
            tbl_xdp_counter_array88.apply();
        }
        dstmactable_0.apply();
        tbl_xdp_counter_array91.apply();
        if (xoutdrop_0) {
            tbl_xdp_counter_array92.apply();
        } else {
            tbl_xdp_counter_array92_0.apply();
        }
        tbl_xdp_counter_array92_1.apply();
    }
}

control Deparser(in Headers hdrs, packet_out packet) {
    @hidden action xdp_counter_array98() {
        packet.emit<Ethernet>(hdrs.ethernet);
        packet.emit<IPv4>(hdrs.ipv4);
    }
    @hidden table tbl_xdp_counter_array98 {
        actions = {
            xdp_counter_array98();
        }
        const default_action = xdp_counter_array98();
    }
    apply {
        tbl_xdp_counter_array98.apply();
    }
}

xdp<Headers>(Parser(), Ingress(), Deparser()) main;
