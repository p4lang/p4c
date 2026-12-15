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
    @name("MainControlImpl.color") PNA_MeterColor_t color_0;
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @name("MainControlImpl.dmeter") DirectMeter(PNA_MeterType_t.PACKETS) dmeter_0;
    @name("MainControlImpl.color_it") action color_it() {
        color_0 = dmeter_0.execute();
        if (color_0 == PNA_MeterColor_t.GREEN) {
            hdr.ethernet.etherType = 16w1;
        } else if (color_0 == PNA_MeterColor_t.YELLOW) {
            hdr.ethernet.etherType = 16w2;
        } else if (color_0 == PNA_MeterColor_t.RED) {
            hdr.ethernet.etherType = 16w3;
        }
    }
    @name("MainControlImpl.metered") table metered_0 {
        key = {
            hdr.ethernet.dst: exact @name("hdr.ethernet.dst");
        }
        actions = {
            color_it();
            NoAction_1();
        }
        pna_direct_meter = dmeter_0;
        default_action = NoAction_1();
    }
    @hidden action directmetercolorpnabmv2l61() {
        send_to_port(32w1);
    }
    @hidden table tbl_directmetercolorpnabmv2l61 {
        actions = {
            directmetercolorpnabmv2l61();
        }
        const default_action = directmetercolorpnabmv2l61();
    }
    apply {
        tbl_directmetercolorpnabmv2l61.apply();
        metered_0.apply();
    }
}

control MainDeparserImpl(packet_out packet, inout headers_t hdr, in metadata_t meta, in pna_main_output_metadata_t ostd) {
    @hidden action directmetercolorpnabmv2l71() {
        packet.emit<ethernet_t>(hdr.ethernet);
    }
    @hidden table tbl_directmetercolorpnabmv2l71 {
        actions = {
            directmetercolorpnabmv2l71();
        }
        const default_action = directmetercolorpnabmv2l71();
    }
    apply {
        tbl_directmetercolorpnabmv2l71.apply();
    }
}

PNA_NIC<headers_t, metadata_t>(MainParserImpl(), MainControlImpl(), MainDeparserImpl()) main;
