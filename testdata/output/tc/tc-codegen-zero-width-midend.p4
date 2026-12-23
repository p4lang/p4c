#include <core.p4>
#include <tc/pna.p4>

header ethernet_t {
    bit<48> dst;
    bit<48> src;
    bit<16> kind;
}

header zero_t {
    bit<0> a;
    bit<8> b;
    bit<1> c;
    bit<0> d;
    bit<7> e;
    bit<0> f;
}

struct headers_t {
    ethernet_t ethernet;
    zero_t     zero;
}

struct metadata_t {
    bit<8> unused;
}

parser Parser(packet_in pkt, out headers_t hdr, inout metadata_t meta, in pna_main_parser_input_metadata_t istd) {
    state start {
        pkt.extract<ethernet_t>(hdr.ethernet);
        pkt.extract<zero_t>(hdr.zero);
        transition accept;
    }
}

control Ingress(inout headers_t hdr, inout metadata_t meta, in pna_main_input_metadata_t istd, inout pna_main_output_metadata_t ostd) {
    @hidden action tccodegenzerowidth26() {
        send_to_port(32w1);
    }
    @hidden table tbl_tccodegenzerowidth26 {
        actions = {
            tccodegenzerowidth26();
        }
        const default_action = tccodegenzerowidth26();
    }
    apply {
        tbl_tccodegenzerowidth26.apply();
    }
}

control Deparser(packet_out pkt, inout headers_t hdr, in metadata_t meta, in pna_main_output_metadata_t ostd) {
    @hidden action tccodegenzerowidth31() {
        pkt.emit<ethernet_t>(hdr.ethernet);
        pkt.emit<zero_t>(hdr.zero);
    }
    @hidden table tbl_tccodegenzerowidth31 {
        actions = {
            tccodegenzerowidth31();
        }
        const default_action = tccodegenzerowidth31();
    }
    apply {
        tbl_tccodegenzerowidth31.apply();
    }
}

PNA_NIC<headers_t, metadata_t>(Parser(), Ingress(), Deparser()) main;
