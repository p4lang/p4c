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

control Ingress(inout Headers hdr, in xdp_input skb, out xdp_output omd) {
    bool xoutdrop = false;
    action SetTTL_action() {
        hdr.ipv4.ttl = 8w4;
        xoutdrop = false;
    }
    action Fallback_action() {
        xoutdrop = skb.input_port == 32w0;
    }
    action Drop_action() {
        xoutdrop = true;
    }
    table dstmactable {
        key = {
            hdr.ipv4.dstAddr: exact @name("hdr.ipv4.dstAddr");
        }
        actions = {
            SetTTL_action();
            Fallback_action();
            Drop_action();
        }
        default_action = SetTTL_action();
        implementation = hash_table(32w64);
    }
    apply {
        dstmactable.apply();
        omd.output_port = 32w0;
        omd.output_action = (xoutdrop ? xdp_action.XDP_DROP : xdp_action.XDP_PASS);
    }
}

control Deparser(in Headers hdrs, packet_out packet) {
    apply {
        packet.emit<Ethernet>(hdrs.ethernet);
        packet.emit<IPv4>(hdrs.ipv4);
    }
}

xdp<Headers>(Parser(), Ingress(), Deparser()) main;
