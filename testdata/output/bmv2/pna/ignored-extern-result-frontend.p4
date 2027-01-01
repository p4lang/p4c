#include <core.p4>
#include <bmv2/pna.p4>

header ethernet_t {
    bit<48> dst;
    bit<48> src;
    bit<16> etherType;
}

struct metadata_t {
}

struct headers_t {
    ethernet_t ethernet;
}

parser MainParserImpl(packet_in pkt, out headers_t hdr, inout metadata_t user_meta, in pna_main_parser_input_metadata_t istd) {
    state start {
        pkt.extract<ethernet_t>(hdr.ethernet);
        transition accept;
    }
}

control MainControlImpl(inout headers_t hdr, inout metadata_t user_meta, in pna_main_input_metadata_t istd, inout pna_main_output_metadata_t ostd) {
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @name("MainControlImpl.dmeter") DirectMeter(PNA_MeterType_t.PACKETS) dmeter_0;
    @name("MainControlImpl.hash0") Hash<bit<16>>(PNA_HashAlgorithm_t.CRC16) hash0_0;
    @name("MainControlImpl.set_src") action set_src(@name("src") bit<48> src_1) {
        dmeter_0.execute();
        hdr.ethernet.src = src_1;
    }
    @name("MainControlImpl.metered") table metered_0 {
        key = {
            hdr.ethernet.dst: exact @name("hdr.ethernet.dst");
        }
        actions = {
            set_src();
            NoAction_1();
        }
        pna_direct_meter = dmeter_0;
        default_action = NoAction_1();
    }
    apply {
        send_to_port((PortId_t)32w1);
        hash0_0.get_hash<tuple<bit<48>>>({ hdr.ethernet.dst });
        metered_0.apply();
    }
}

control MainDeparserImpl(packet_out pkt, inout headers_t hdr, in metadata_t user_meta, in pna_main_output_metadata_t ostd) {
    apply {
        pkt.emit<ethernet_t>(hdr.ethernet);
    }
}

PNA_NIC<headers_t, metadata_t>(MainParserImpl(), MainControlImpl(), MainDeparserImpl()) main;
