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
    @name("MainControlImpl.packets") Counter<bit<32>, bit<8>>(32w4, PNA_CounterType_t.PACKETS) packets_0;
    @name("MainControlImpl.bytes") Counter<bit<32>, bit<8>>(32w4, PNA_CounterType_t.BYTES) bytes_0;
    @name("MainControlImpl.both") Counter<bit<32>, bit<8>>(32w4, PNA_CounterType_t.PACKETS_AND_BYTES) both_0;
    @name("MainControlImpl.count_and_forward") action count_and_forward(@name("port") bit<32> port) {
        packets_0.count(hdr.ethernet.dst[7:0]);
        send_to_port(port);
    }
    @name("MainControlImpl.forwarding") table forwarding_0 {
        key = {
            hdr.ethernet.dst: exact @name("hdr.ethernet.dst");
        }
        actions = {
            count_and_forward();
        }
        default_action = count_and_forward(32w1);
    }
    @hidden action counter56() {
        bytes_0.count(hdr.ethernet.dst[7:0]);
        both_0.count(hdr.ethernet.dst[7:0]);
    }
    @hidden table tbl_counter56 {
        actions = {
            counter56();
        }
        const default_action = counter56();
    }
    apply {
        forwarding_0.apply();
        tbl_counter56.apply();
    }
}

control MainDeparserImpl(packet_out packet, inout headers_t hdr, in metadata_t meta, in pna_main_output_metadata_t ostd) {
    @hidden action counter66() {
        packet.emit<ethernet_t>(hdr.ethernet);
    }
    @hidden table tbl_counter66 {
        actions = {
            counter66();
        }
        const default_action = counter66();
    }
    apply {
        tbl_counter66.apply();
    }
}

PNA_NIC<headers_t, metadata_t>(MainParserImpl(), MainControlImpl(), MainDeparserImpl()) main;
