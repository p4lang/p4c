#include <core.p4>

error {
    KindTwo,
    KindThree
}
#include <bmv2/pna.p4>

header TestHeader {
    bit<8> kind;
}

struct Headers {
    TestHeader test;
}

struct Metadata {
}

parser MainParserImpl(packet_in packet, out Headers hdr, inout Metadata meta, in pna_main_parser_input_metadata_t istd) {
    state start {
        packet.extract<TestHeader>(hdr.test);
        verify(hdr.test.kind != 8w2, error.KindTwo);
        verify(hdr.test.kind != 8w3, error.KindThree);
        transition accept;
    }
}

control MainControlImpl(inout Headers hdr, inout Metadata meta, in pna_main_input_metadata_t istd, inout pna_main_output_metadata_t ostd) {
    @hidden action parserusererrors31() {
        send_to_port(32w2);
    }
    @hidden action parserusererrors33() {
        send_to_port(32w3);
    }
    @hidden action parserusererrors35() {
        send_to_port(32w1);
    }
    @hidden table tbl_parserusererrors31 {
        actions = {
            parserusererrors31();
        }
        const default_action = parserusererrors31();
    }
    @hidden table tbl_parserusererrors33 {
        actions = {
            parserusererrors33();
        }
        const default_action = parserusererrors33();
    }
    @hidden table tbl_parserusererrors35 {
        actions = {
            parserusererrors35();
        }
        const default_action = parserusererrors35();
    }
    apply {
        if (istd.parser_error == error.KindTwo) {
            tbl_parserusererrors31.apply();
        } else if (istd.parser_error == error.KindThree) {
            tbl_parserusererrors33.apply();
        } else {
            tbl_parserusererrors35.apply();
        }
    }
}

control MainDeparserImpl(packet_out packet, inout Headers hdr, in Metadata meta, in pna_main_output_metadata_t ostd) {
    @hidden action parserusererrors42() {
        packet.emit<TestHeader>(hdr.test);
    }
    @hidden table tbl_parserusererrors42 {
        actions = {
            parserusererrors42();
        }
        const default_action = parserusererrors42();
    }
    apply {
        tbl_parserusererrors42.apply();
    }
}

PNA_NIC<Headers, Metadata>(MainParserImpl(), MainControlImpl(), MainDeparserImpl()) main;
