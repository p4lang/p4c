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
    @noWarn("unused") @name(".NoAction") action NoAction_4() {
    }
    @name("MainControlImpl.forward") action forward(@name("port") bit<32> port) {
        send_to_port(port);
    }
    @name("MainControlImpl.forward") action forward_1(@name("port") bit<32> port_1) {
        send_to_port(port_1);
    }
    @name("MainControlImpl.forward") action forward_2(@name("port") bit<32> port_2) {
        send_to_port(port_2);
    }
    @name("MainControlImpl.forward") action forward_3(@name("port") bit<32> port_3) {
        send_to_port(port_3);
    }
    @name("MainControlImpl.tbl_idle_timeout") table tbl_idle_timeout_0 {
        key = {
            hdr.ethernet.dst: exact @name("hdr.ethernet.dst");
        }
        actions = {
            forward();
            NoAction_1();
        }
        pna_idle_timeout = PNA_IdleTimeout_t.NOTIFY_CONTROL;
        default_action = NoAction_1();
    }
    @name("MainControlImpl.tbl_no_idle_timeout") table tbl_no_idle_timeout_0 {
        key = {
            hdr.ethernet.src: exact @name("hdr.ethernet.src");
        }
        actions = {
            forward_1();
            NoAction_2();
        }
        pna_idle_timeout = PNA_IdleTimeout_t.NO_TIMEOUT;
        default_action = NoAction_2();
    }
    @name("MainControlImpl.tbl_no_idle_timeout_prop") table tbl_no_idle_timeout_prop_0 {
        key = {
            hdr.ethernet.etherType: exact @name("hdr.ethernet.etherType");
        }
        actions = {
            forward_2();
            NoAction_3();
        }
        default_action = NoAction_3();
    }
    @name("MainControlImpl.tbl_v1model_property") table tbl_v1model_property_0 {
        key = {
            hdr.ethernet.dst: exact @name("hdr.ethernet.dst");
        }
        actions = {
            forward_3();
            NoAction_4();
        }
        support_timeout = true;
        default_action = NoAction_4();
    }
    @hidden action idletimeout68() {
        send_to_port(32w1);
    }
    @hidden table tbl_idletimeout68 {
        actions = {
            idletimeout68();
        }
        const default_action = idletimeout68();
    }
    apply {
        tbl_idletimeout68.apply();
        tbl_idle_timeout_0.apply();
        tbl_no_idle_timeout_0.apply();
        tbl_no_idle_timeout_prop_0.apply();
        tbl_v1model_property_0.apply();
    }
}

control MainDeparserImpl(packet_out packet, inout headers_t hdr, in metadata_t meta, in pna_main_output_metadata_t ostd) {
    @hidden action idletimeout81() {
        packet.emit<ethernet_t>(hdr.ethernet);
    }
    @hidden table tbl_idletimeout81 {
        actions = {
            idletimeout81();
        }
        const default_action = idletimeout81();
    }
    apply {
        tbl_idletimeout81.apply();
    }
}

PNA_NIC<headers_t, metadata_t>(MainParserImpl(), MainControlImpl(), MainDeparserImpl()) main;
