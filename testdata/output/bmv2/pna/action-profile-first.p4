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

control MainControlImpl(inout headers_t hdr, inout metadata_t meta, in pna_main_input_metadata_t istd, inout pna_main_output_metadata_t ostd) {
    ActionProfile(32w128) ap;
    ActionSelector(PNA_HashAlgorithm_t.CRC32, 32w128, 32w16) as;
    action set_src(bit<48> src) {
        hdr.ethernet.src = src;
    }
    action set_type(bit<16> etherType) {
        hdr.ethernet.etherType = etherType;
    }
    table profile_table {
        key = {
            hdr.ethernet.dst: exact @name("hdr.ethernet.dst");
        }
        actions = {
            set_src();
            NoAction();
        }
        pna_implementation = ap;
        default_action = NoAction();
    }
    table selector_table {
        key = {
            hdr.ethernet.dst: exact @name("hdr.ethernet.dst");
            hdr.ethernet.src: selector @name("hdr.ethernet.src");
        }
        actions = {
            set_type();
            NoAction();
        }
        pna_implementation = as;
        default_action = NoAction();
    }
    table inline_selector_table {
        key = {
            hdr.ethernet.dst: exact @name("hdr.ethernet.dst");
            hdr.ethernet.src: selector @name("hdr.ethernet.src");
        }
        actions = {
            set_type();
            NoAction();
        }
        @name("inline_sel") pna_implementation = ActionSelector(PNA_HashAlgorithm_t.CRC32, 32w128, 32w16);
        default_action = NoAction();
    }
    apply {
        send_to_port((PortId_t)32w1);
        profile_table.apply();
        selector_table.apply();
        inline_selector_table.apply();
    }
}

control MainDeparserImpl(packet_out packet, inout headers_t hdr, in metadata_t meta, in pna_main_output_metadata_t ostd) {
    apply {
        packet.emit<ethernet_t>(hdr.ethernet);
    }
}

PNA_NIC<headers_t, metadata_t>(MainParserImpl(), MainControlImpl(), MainDeparserImpl()) main;
