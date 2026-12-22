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
            default: noMatch_0;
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
    state noMatch_0 {
        verify(false, error.NoMatch);
        transition reject;
    }
}

control Ingress(inout headers_t hdr, inout metadata_t meta, in pna_main_input_metadata_t istd, inout pna_main_output_metadata_t ostd) {
    @hidden action tccodegenoutlinenomatchstate53() {
        drop_packet();
    }
    @hidden action tccodegenoutlinenomatchstate54() {
        drop_packet();
    }
    @hidden action tccodegenoutlinenomatchstate55() {
        send_to_port(32w1);
    }
    @hidden table tbl_tccodegenoutlinenomatchstate53 {
        actions = {
            tccodegenoutlinenomatchstate53();
        }
        const default_action = tccodegenoutlinenomatchstate53();
    }
    @hidden table tbl_tccodegenoutlinenomatchstate54 {
        actions = {
            tccodegenoutlinenomatchstate54();
        }
        const default_action = tccodegenoutlinenomatchstate54();
    }
    @hidden table tbl_tccodegenoutlinenomatchstate55 {
        actions = {
            tccodegenoutlinenomatchstate55();
        }
        const default_action = tccodegenoutlinenomatchstate55();
    }
    apply {
        if (istd.parser_error != error.NoError) {
            tbl_tccodegenoutlinenomatchstate53.apply();
        } else if (meta.seen == 32w0) {
            tbl_tccodegenoutlinenomatchstate54.apply();
        } else {
            tbl_tccodegenoutlinenomatchstate55.apply();
        }
    }
}

control Deparser(packet_out pkt, inout headers_t hdr, in metadata_t meta, in pna_main_output_metadata_t ostd) {
    @hidden action tccodegenoutlinenomatchstate61() {
        pkt.emit<ethernet_t>(hdr.ethernet);
        pkt.emit<tail_t>(hdr.tail);
    }
    @hidden table tbl_tccodegenoutlinenomatchstate61 {
        actions = {
            tccodegenoutlinenomatchstate61();
        }
        const default_action = tccodegenoutlinenomatchstate61();
    }
    apply {
        tbl_tccodegenoutlinenomatchstate61.apply();
    }
}

PNA_NIC<headers_t, metadata_t>(Parser(), Ingress(), Deparser()) main;
