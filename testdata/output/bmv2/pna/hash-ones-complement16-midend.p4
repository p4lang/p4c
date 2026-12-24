#include <core.p4>
#include <bmv2/pna.p4>

header ethernet_t {
    bit<48> dst;
    bit<48> src;
    bit<16> etherType;
}

struct headers_t {
    ethernet_t ethernet;
}

struct metadata_t {
}

parser MainParserImpl(packet_in packet, out headers_t hdr, inout metadata_t meta, in pna_main_parser_input_metadata_t istd) {
    state start {
        packet.extract<ethernet_t>(hdr.ethernet);
        transition accept;
    }
}

struct tuple_0 {
    bit<48> f0;
    bit<48> f1;
}

control MainControlImpl(inout headers_t hdr, inout metadata_t meta, in pna_main_input_metadata_t istd, inout pna_main_output_metadata_t ostd) {
    @name("MainControlImpl.h") Hash<bit<16>>(PNA_HashAlgorithm_t.ONES_COMPLEMENT16) h_0;
    @hidden action hashonescomplement16l42() {
        hdr.ethernet.etherType = h_0.get_hash<tuple_0>((tuple_0){f0 = hdr.ethernet.dst,f1 = hdr.ethernet.src});
        send_to_port(32w1);
    }
    @hidden table tbl_hashonescomplement16l42 {
        actions = {
            hashonescomplement16l42();
        }
        const default_action = hashonescomplement16l42();
    }
    apply {
        tbl_hashonescomplement16l42.apply();
    }
}

control MainDeparserImpl(packet_out packet, inout headers_t hdr, in metadata_t meta, in pna_main_output_metadata_t ostd) {
    @hidden action hashonescomplement16l52() {
        packet.emit<ethernet_t>(hdr.ethernet);
    }
    @hidden table tbl_hashonescomplement16l52 {
        actions = {
            hashonescomplement16l52();
        }
        const default_action = hashonescomplement16l52();
    }
    apply {
        tbl_hashonescomplement16l52.apply();
    }
}

PNA_NIC<headers_t, metadata_t>(MainParserImpl(), MainControlImpl(), MainDeparserImpl()) main;
