#include <core.p4>
#include <tc/pna.p4>

header ethernet_t {
    bit<48> dst;
    bit<48> src;
    bit<16> kind;
}

header wide_t {
    bit<1>  a;
    bit<64> b;
    bit<7>  c;
    bit<7>  d;
    bit<64> e;
    bit<1>  f;
    bit<7>  g;
    bit<58> h;
    bit<7>  i;
    bit<4>  j;
    bit<62> k;
    bit<6>  l;
}

header copy_t {
    bit<64> b;
    bit<64> e;
    bit<64> h;
    bit<64> k;
}

struct headers_t {
    ethernet_t ethernet;
    wide_t     wide;
    copy_t     copy;
}

struct metadata_t {
    bit<8> unused;
}

parser Parser(packet_in pkt, out headers_t hdr, inout metadata_t meta, in pna_main_parser_input_metadata_t istd) {
    state start {
        pkt.extract<ethernet_t>(hdr.ethernet);
        transition select(hdr.ethernet.kind) {
            16w0x88b5: parse_wide;
            default: reject;
        }
    }
    state parse_wide {
        pkt.extract<wide_t>(hdr.wide);
        pkt.extract<copy_t>(hdr.copy);
        transition accept;
    }
}

control Ingress(inout headers_t hdr, inout metadata_t meta, in pna_main_input_metadata_t istd, inout pna_main_output_metadata_t ostd) {
    @hidden action tccodegenunalignedwide41() {
        hdr.copy.b = hdr.wide.b;
        hdr.copy.e = hdr.wide.e;
        hdr.copy.h = (bit<64>)hdr.wide.h;
        hdr.copy.k = (bit<64>)hdr.wide.k;
        send_to_port(32w1);
    }
    @hidden table tbl_tccodegenunalignedwide41 {
        actions = {
            tccodegenunalignedwide41();
        }
        const default_action = tccodegenunalignedwide41();
    }
    apply {
        tbl_tccodegenunalignedwide41.apply();
    }
}

control Deparser(packet_out pkt, inout headers_t hdr, in metadata_t meta, in pna_main_output_metadata_t ostd) {
    @hidden action tccodegenunalignedwide51() {
        pkt.emit<ethernet_t>(hdr.ethernet);
        pkt.emit<wide_t>(hdr.wide);
        pkt.emit<copy_t>(hdr.copy);
    }
    @hidden table tbl_tccodegenunalignedwide51 {
        actions = {
            tccodegenunalignedwide51();
        }
        const default_action = tccodegenunalignedwide51();
    }
    apply {
        tbl_tccodegenunalignedwide51.apply();
    }
}

PNA_NIC<headers_t, metadata_t>(Parser(), Ingress(), Deparser()) main;
