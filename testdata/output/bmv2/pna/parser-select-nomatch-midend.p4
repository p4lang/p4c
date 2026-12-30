#include <core.p4>
#include <bmv2/pna.p4>

header ByteHeader {
    bit<8> kind;
}

struct PacketHeaders {
    ByteHeader byte;
}

struct Scratch {
}

parser MainParser(packet_in packet, out PacketHeaders hdr, inout Scratch meta, in pna_main_parser_input_metadata_t istd) {
    state start {
        packet.extract<ByteHeader>(hdr.byte);
        transition select(hdr.byte.kind) {
            8w1: accept;
            default: noMatch;
        }
    }
    state noMatch {
        verify(false, error.NoMatch);
        transition reject;
    }
}

control MainControl(inout PacketHeaders hdr, inout Scratch meta, in pna_main_input_metadata_t istd, inout pna_main_output_metadata_t ostd) {
    @hidden action parserselectnomatch29() {
        send_to_port(32w1);
    }
    @hidden action parserselectnomatch31() {
        send_to_port(32w2);
    }
    @hidden table tbl_parserselectnomatch29 {
        actions = {
            parserselectnomatch29();
        }
        const default_action = parserselectnomatch29();
    }
    @hidden table tbl_parserselectnomatch31 {
        actions = {
            parserselectnomatch31();
        }
        const default_action = parserselectnomatch31();
    }
    apply {
        if (istd.parser_error == error.NoMatch) {
            tbl_parserselectnomatch29.apply();
        } else {
            tbl_parserselectnomatch31.apply();
        }
    }
}

control MainDeparser(packet_out packet, inout PacketHeaders hdr, in Scratch meta, in pna_main_output_metadata_t ostd) {
    @hidden action parserselectnomatch38() {
        packet.emit<ByteHeader>(hdr.byte);
    }
    @hidden table tbl_parserselectnomatch38 {
        actions = {
            parserselectnomatch38();
        }
        const default_action = parserselectnomatch38();
    }
    apply {
        tbl_parserselectnomatch38.apply();
    }
}

PNA_NIC<PacketHeaders, Scratch>(MainParser(), MainControl(), MainDeparser()) main;
