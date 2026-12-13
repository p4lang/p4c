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
    PNA_MeterColor_t color;
}

parser MainParserImpl(packet_in packet, out headers_t hdr, inout metadata_t meta, in pna_main_parser_input_metadata_t istd) {
    state start {
        packet.extract<ethernet_t>(hdr.ethernet);
        transition accept;
    }
}

control MainControlImpl(inout headers_t hdr, inout metadata_t meta, in pna_main_input_metadata_t istd, inout pna_main_output_metadata_t ostd) {
    @name("MainControlImpl.meter") DirectMeter(PNA_MeterType_t.PACKETS) meter_0;
    @name("MainControlImpl.meter_and_forward") action meter_and_forward() {
        meta.color = meter_0.execute();
        send_to_port(32w1);
    }
    @name("MainControlImpl.forwarding") table forwarding_0 {
        key = {
            hdr.ethernet.dst: exact @name("hdr.ethernet.dst");
        }
        actions = {
            meter_and_forward();
        }
        default_action = meter_and_forward();
        pna_direct_meter = meter_0;
    }
    apply {
        forwarding_0.apply();
    }
}

control MainDeparserImpl(packet_out packet, inout headers_t hdr, in metadata_t meta, in pna_main_output_metadata_t ostd) {
    @hidden action issue5993directmeterpnabmv2l62() {
        packet.emit<ethernet_t>(hdr.ethernet);
    }
    @hidden table tbl_issue5993directmeterpnabmv2l62 {
        actions = {
            issue5993directmeterpnabmv2l62();
        }
        const default_action = issue5993directmeterpnabmv2l62();
    }
    apply {
        tbl_issue5993directmeterpnabmv2l62.apply();
    }
}

PNA_NIC<headers_t, metadata_t>(MainParserImpl(), MainControlImpl(), MainDeparserImpl()) main;
