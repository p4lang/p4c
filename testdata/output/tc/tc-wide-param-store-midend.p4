#include <core.p4>
#include <tc/pna.p4>

header ethernet_t {
    bit<32>  key;
    bit<128> wide_a;
    bit<128> wide_b;
}

struct headers_t {
    ethernet_t ethernet;
}

struct metadata_t {
    bit<8> stage;
}

parser Parser(packet_in pkt, out headers_t hdr, inout metadata_t meta, in pna_main_parser_input_metadata_t istd) {
    state start {
        pkt.extract<ethernet_t>(hdr.ethernet);
        transition accept;
    }
}

struct tuple_0 {
    bit<128> f0;
    bit<128> f1;
}

control Ingress(inout headers_t hdr, inout metadata_t meta, in pna_main_input_metadata_t istd, inout pna_main_output_metadata_t ostd) {
    @name("Ingress.restore") action restore(@name("wide_a") bit<128> wide_a_1, @name("wide_b") bit<128> wide_b_1) {
        hdr.ethernet.wide_a = wide_a_1;
        hdr.ethernet.wide_b = wide_b_1;
        send_to_port(istd.input_port);
    }
    @name("Ingress.learn") action learn() {
        add_entry<tuple_0>("restore", (tuple_0){f0 = hdr.ethernet.wide_a,f1 = hdr.ethernet.wide_b}, 8w2);
    }
    @name("Ingress.saved") table saved_0 {
        key = {
            hdr.ethernet.key: exact @name("key");
        }
        actions = {
            @tableonly restore();
            @defaultonly learn();
        }
        const default_action = learn();
        size = 8;
        add_on_miss = true;
    }
    apply {
        saved_0.apply();
    }
}

control Deparser(packet_out pkt, inout headers_t hdr, in metadata_t meta, in pna_main_output_metadata_t ostd) {
    @hidden action tcwideparamstore55() {
        pkt.emit<ethernet_t>(hdr.ethernet);
    }
    @hidden table tbl_tcwideparamstore55 {
        actions = {
            tcwideparamstore55();
        }
        const default_action = tcwideparamstore55();
    }
    apply {
        tbl_tcwideparamstore55.apply();
    }
}

PNA_NIC<headers_t, metadata_t>(Parser(), Ingress(), Deparser()) main;
