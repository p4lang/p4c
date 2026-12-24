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
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @noWarn("unused") @name(".NoAction") action NoAction_2() {
    }
    @noWarn("unused") @name(".NoAction") action NoAction_3() {
    }
    @name("MainControlImpl.ap") ActionProfile(32w128) ap_0;
    @name("MainControlImpl.as") ActionSelector(PNA_HashAlgorithm_t.CRC32, 32w128, 32w16) as_0;
    @name("MainControlImpl.set_src") action set_src(@name("src") bit<48> src_1) {
        hdr.ethernet.src = src_1;
    }
    @name("MainControlImpl.set_type") action set_type(@name("etherType") bit<16> etherType_1) {
        hdr.ethernet.etherType = etherType_1;
    }
    @name("MainControlImpl.set_type") action set_type_1(@name("etherType") bit<16> etherType_2) {
        hdr.ethernet.etherType = etherType_2;
    }
    @name("MainControlImpl.profile_table") table profile_table_0 {
        key = {
            hdr.ethernet.dst: exact @name("hdr.ethernet.dst");
        }
        actions = {
            set_src();
            NoAction_1();
        }
        pna_implementation = ap_0;
        default_action = NoAction_1();
    }
    @name("MainControlImpl.selector_table") table selector_table_0 {
        key = {
            hdr.ethernet.dst: exact @name("hdr.ethernet.dst");
            hdr.ethernet.src: selector @name("hdr.ethernet.src");
        }
        actions = {
            set_type();
            NoAction_2();
        }
        pna_implementation = as_0;
        default_action = NoAction_2();
    }
    @name("MainControlImpl.inline_selector_table") table inline_selector_table_0 {
        key = {
            hdr.ethernet.dst: exact @name("hdr.ethernet.dst");
            hdr.ethernet.src: selector @name("hdr.ethernet.src");
        }
        actions = {
            set_type_1();
            NoAction_3();
        }
        @name("inline_sel") pna_implementation = ActionSelector(PNA_HashAlgorithm_t.CRC32, 32w128, 32w16);
        default_action = NoAction_3();
    }
    @hidden action actionprofile76() {
        send_to_port(32w1);
    }
    @hidden table tbl_actionprofile76 {
        actions = {
            actionprofile76();
        }
        const default_action = actionprofile76();
    }
    apply {
        tbl_actionprofile76.apply();
        profile_table_0.apply();
        selector_table_0.apply();
        inline_selector_table_0.apply();
    }
}

control MainDeparserImpl(packet_out packet, inout headers_t hdr, in metadata_t meta, in pna_main_output_metadata_t ostd) {
    @hidden action actionprofile88() {
        packet.emit<ethernet_t>(hdr.ethernet);
    }
    @hidden table tbl_actionprofile88 {
        actions = {
            actionprofile88();
        }
        const default_action = actionprofile88();
    }
    apply {
        tbl_actionprofile88.apply();
    }
}

PNA_NIC<headers_t, metadata_t>(MainParserImpl(), MainControlImpl(), MainDeparserImpl()) main;
