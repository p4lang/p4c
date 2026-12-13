#include <core.p4>
#include <tc/pna.p4>

header ethernet_t {
    bit<48> dst;
    bit<48> src;
    bit<16> etherType;
}

struct headers_t {
    ethernet_t ethernet;
}

struct metadata_t {
    bit<32> a;
    bit<64> b;
}

struct local_digest_t {
    bit<32> a;
    bit<64> b;
}

parser Parser(packet_in packet, out headers_t hdr, inout metadata_t user_meta, in pna_main_parser_input_metadata_t istd) {
    state start {
        packet.extract<ethernet_t>(hdr.ethernet);
        transition accept;
    }
}

control Ingress(inout headers_t hdr, inout metadata_t user_meta, in pna_main_input_metadata_t istd, inout pna_main_output_metadata_t ostd) {
    apply {
        user_meta.a = 32w0x11223344;
        user_meta.b = 64w0x5566778899aabbcc;
        send_to_port(istd.input_port);
    }
}

control Deparser(packet_out packet, inout headers_t hdr, in metadata_t user_meta, in pna_main_output_metadata_t ostd) {
    @name("Deparser.local_digest") local_digest_t local_digest_0;
    @name("Deparser.digest_inst") Digest<metadata_t>() digest_inst_0;
    @name("Deparser.local_inst") Digest<local_digest_t>() local_inst_0;
    apply {
        local_digest_0.a = user_meta.a;
        local_digest_0.b = user_meta.b;
        digest_inst_0.pack(user_meta);
        local_inst_0.pack(local_digest_0);
        packet.emit<ethernet_t>(hdr.ethernet);
    }
}

PNA_NIC<headers_t, metadata_t>(Parser(), Ingress(), Deparser()) main;
