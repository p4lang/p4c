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
    bit<16> crc;
}

parser Parser(packet_in pkt, out headers_t hdr, inout metadata_t meta, in pna_main_parser_input_metadata_t istd) {
    @name("Parser.ck") Checksum<bit<16>>(PNA_HashAlgorithm_t.CRC16) ck_0;
    state start {
        pkt.extract<ethernet_t>(hdr.ethernet);
        transition select(hdr.ethernet.kind) {
            16w0x88b5: parse_crc;
            default: reject;
        }
    }
    state parse_crc {
        pkt.extract<tail_t>(hdr.tail);
        ck_0.clear();
        ck_0.update<bit<16>>(hdr.ethernet.kind);
        meta.crc = ck_0.get();
        transition accept;
    }
}

control Ingress(inout headers_t hdr, inout metadata_t meta, in pna_main_input_metadata_t istd, inout pna_main_output_metadata_t ostd) {
    @hidden action tccodegenoutlinechecksumcrc40() {
        drop_packet();
    }
    @hidden action tccodegenoutlinechecksumcrc41() {
        send_to_port(32w1);
    }
    @hidden table tbl_tccodegenoutlinechecksumcrc40 {
        actions = {
            tccodegenoutlinechecksumcrc40();
        }
        const default_action = tccodegenoutlinechecksumcrc40();
    }
    @hidden table tbl_tccodegenoutlinechecksumcrc41 {
        actions = {
            tccodegenoutlinechecksumcrc41();
        }
        const default_action = tccodegenoutlinechecksumcrc41();
    }
    apply {
        if (istd.parser_error != error.NoError) {
            tbl_tccodegenoutlinechecksumcrc40.apply();
        } else {
            tbl_tccodegenoutlinechecksumcrc41.apply();
        }
    }
}

control Deparser(packet_out pkt, inout headers_t hdr, in metadata_t meta, in pna_main_output_metadata_t ostd) {
    @hidden action tccodegenoutlinechecksumcrc47() {
        pkt.emit<ethernet_t>(hdr.ethernet);
        pkt.emit<tail_t>(hdr.tail);
    }
    @hidden table tbl_tccodegenoutlinechecksumcrc47 {
        actions = {
            tccodegenoutlinechecksumcrc47();
        }
        const default_action = tccodegenoutlinechecksumcrc47();
    }
    apply {
        tbl_tccodegenoutlinechecksumcrc47.apply();
    }
}

PNA_NIC<headers_t, metadata_t>(Parser(), Ingress(), Deparser()) main;
