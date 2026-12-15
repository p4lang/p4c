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
    @name("MainControlImpl.dcounter") DirectCounter<bit<32>>(PNA_CounterType_t.PACKETS_AND_BYTES) dcounter_0;
    @name("MainControlImpl.forward") action forward(@name("port") bit<32> port) {
        dcounter_0.count();
        send_to_port(port);
    }
    @name("MainControlImpl.mark_miss") action mark_miss() {
        hdr.ethernet.etherType = 16w0xffff;
    }
    @name("MainControlImpl.counted") table counted_0 {
        key = {
            hdr.ethernet.dst: exact @name("hdr.ethernet.dst");
        }
        actions = {
            forward();
            @defaultonly mark_miss();
        }
        default_action = mark_miss();
        pna_direct_counter = dcounter_0;
    }
    @hidden action directcounter60() {
        send_to_port(32w1);
    }
    @hidden table tbl_directcounter60 {
        actions = {
            directcounter60();
        }
        const default_action = directcounter60();
    }
    apply {
        tbl_directcounter60.apply();
        counted_0.apply();
    }
}

control MainDeparserImpl(packet_out packet, inout headers_t hdr, in metadata_t meta, in pna_main_output_metadata_t ostd) {
    @hidden action directcounter70() {
        packet.emit<ethernet_t>(hdr.ethernet);
    }
    @hidden table tbl_directcounter70 {
        actions = {
            directcounter70();
        }
        const default_action = directcounter70();
    }
    apply {
        tbl_directcounter70.apply();
    }
}

PNA_NIC<headers_t, metadata_t>(MainParserImpl(), MainControlImpl(), MainDeparserImpl()) main;
