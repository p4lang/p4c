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

parser Parser(packet_in pkt, out headers_t noMatch, inout metadata_t meta, in pna_main_parser_input_metadata_t istd) {
    state start {
        pkt.extract<ethernet_t>(noMatch.ethernet);
        transition select(noMatch.ethernet.kind) {
            16w0x88b5: walk;
            default: reject;
        }
    }
    state walk {
        meta.seen = (bit<32>)noMatch.ethernet.kind;
        pkt.extract<tail_t>(noMatch.tail);
        transition accept;
    }
}

control Ingress(inout headers_t noMatch, inout metadata_t meta, in pna_main_input_metadata_t istd, inout pna_main_output_metadata_t ostd) {
    @hidden action tccodegenoutlinenomatchparam37() {
        drop_packet();
    }
    @hidden action tccodegenoutlinenomatchparam38() {
        send_to_port(32w1);
    }
    @hidden table tbl_tccodegenoutlinenomatchparam37 {
        actions = {
            tccodegenoutlinenomatchparam37();
        }
        const default_action = tccodegenoutlinenomatchparam37();
    }
    @hidden table tbl_tccodegenoutlinenomatchparam38 {
        actions = {
            tccodegenoutlinenomatchparam38();
        }
        const default_action = tccodegenoutlinenomatchparam38();
    }
    apply {
        if (istd.parser_error != error.NoError) {
            tbl_tccodegenoutlinenomatchparam37.apply();
        } else {
            tbl_tccodegenoutlinenomatchparam38.apply();
        }
    }
}

control Deparser(packet_out pkt, inout headers_t noMatch, in metadata_t meta, in pna_main_output_metadata_t ostd) {
    @hidden action tccodegenoutlinenomatchparam44() {
        pkt.emit<ethernet_t>(noMatch.ethernet);
        pkt.emit<tail_t>(noMatch.tail);
    }
    @hidden table tbl_tccodegenoutlinenomatchparam44 {
        actions = {
            tccodegenoutlinenomatchparam44();
        }
        const default_action = tccodegenoutlinenomatchparam44();
    }
    apply {
        tbl_tccodegenoutlinenomatchparam44.apply();
    }
}

PNA_NIC<headers_t, metadata_t>(Parser(), Ingress(), Deparser()) main;
