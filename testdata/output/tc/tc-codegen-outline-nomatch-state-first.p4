#include <core.p4>
#include <tc/pna.p4>

header ethernet_t {
    bit<48> dst;
    bit<48> src;
    bit<16> kind;
}

header tail_t {
    bit<8> value;
}

struct headers_t {
    ethernet_t ethernet;
    tail_t     tail;
}

struct metadata_t {
    bit<32> seen;
}

parser Parser(packet_in pkt, out headers_t hdr, inout metadata_t meta, in pna_main_parser_input_metadata_t istd) {
    state start {
        pkt.extract<ethernet_t>(hdr.ethernet);
        transition select(hdr.ethernet.kind) {
            16w0x88b5: walk;
            default: reject;
        }
    }
    state walk {
        meta.seen = (bit<32>)hdr.ethernet.kind;
        transition select(hdr.ethernet.kind) {
            16w0x88b6: noMatch;
            16w0x88b7: finish;
        }
    }
    state noMatch {
        pkt.extract<tail_t>(hdr.tail);
        transition finish;
    }
    state finish {
        meta.seen = meta.seen + 32w1;
        transition select(hdr.tail.value) {
            8w0x5a: accept;
            default: reject;
        }
    }
}

control Ingress(inout headers_t hdr, inout metadata_t meta, in pna_main_input_metadata_t istd, inout pna_main_output_metadata_t ostd) {
    apply {
        if (istd.parser_error != error.NoError) {
            drop_packet();
            return;
        }
        if (meta.seen == 32w0) {
            drop_packet();
            return;
        }
        send_to_port((PortId_t)32w1);
    }
}

control Deparser(packet_out pkt, inout headers_t hdr, in metadata_t meta, in pna_main_output_metadata_t ostd) {
    apply {
        pkt.emit<ethernet_t>(hdr.ethernet);
        pkt.emit<tail_t>(hdr.tail);
    }
}

PNA_NIC<headers_t, metadata_t>(Parser(), Ingress(), Deparser()) main;
