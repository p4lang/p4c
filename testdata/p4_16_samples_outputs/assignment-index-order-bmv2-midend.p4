#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header H {
    bit<8> value;
}

header Result {
    bit<8> parser_value;
    bit<8> field_value;
    bit<8> other_field_value;
    bit<8> expression_value;
    bit<8> slice_value;
    bit<8> header_value;
    bit<8> nested_value;
    bit<8> table_value;
    bit<8> other_table_value;
    bit<8> table_index;
    bit<8> compound_value;
    bit<8> compound_index;
}

struct Headers {
    H[2]   stack;
    Result result;
}

struct Meta {
    bit<8> input_key;
}

parser P(packet_in packet, out Headers h, inout Meta m, inout standard_metadata_t sm) {
    state start {
        packet.extract<H>(h.stack[0]);
        packet.extract<H>(h.stack[1]);
        m.input_key = h.stack[1].value;
        h.stack[8w0].value = 8w0xa0;
        h.result.setValid();
        h.result.parser_value = 8w0xa0;
        transition accept;
    }
}

control I(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    bit<8> hsiVar;
    @name("I.index") bit<8> index_12;
    @name("I.tmp_7") bool tmp_7;
    @name("I.tmp_8") bit<8> tmp_8;
    @name("I.retval_0") H retval_6;
    @name("I.advance") action advance_1() {
        index_12 = 8w1;
    }
    @name("I.t") table t_0 {
        key = {
            m.input_key: exact @name("m.input_key");
        }
        actions = {
            advance_1();
        }
        const entries = {
                        8w0x20 : advance_1();
        }
        const default_action = advance_1();
    }
    @hidden action assignmentindexorderbmv2l70() {
        h.stack[8w0].value = 8w0xa1;
    }
    @hidden action assignmentindexorderbmv2l70_0() {
        h.stack[8w1].value = 8w0xa1;
    }
    @hidden action assignmentindexorderbmv2l69() {
        index_12 = m.input_key & 8w1;
        hsiVar = m.input_key & 8w1;
    }
    @hidden action assignmentindexorderbmv2l95() {
        tmp_7 = true;
    }
    @hidden action assignmentindexorderbmv2l95_0() {
        tmp_7 = false;
    }
    @hidden action assignmentindexorderbmv2l35() {
        h.result.field_value = h.stack[0].value;
        h.result.other_field_value = h.stack[1].value;
        index_12 = 8w0;
        h.stack[8w1].value = 8w0xa2;
        h.result.expression_value = 8w0xa2;
        index_12 = 8w0;
        h.stack[8w0].value = 8w0x10;
        h.stack[8w0].value[3:0] = 4w0xb;
        h.result.slice_value = h.stack[0].value;
        index_12 = 8w0;
        retval_6.setValid();
        retval_6.value = 8w0xa3;
        h.stack[8w0] = retval_6;
        h.result.header_value = h.stack[0].value;
        h.stack[0].value = 8w1;
        h.stack[1].value = 8w0;
        index_12 = 8w0;
        h.stack[8w1].value = 8w0xa4;
        h.result.nested_value = 8w0xa4;
        h.stack[0].value = 8w0;
        index_12 = 8w0;
    }
    @hidden action assignmentindexorderbmv2l95_1() {
        tmp_8 = 8w0xa5;
    }
    @hidden action assignmentindexorderbmv2l95_2() {
        tmp_8 = 8w0xa6;
    }
    @hidden action assignmentindexorderbmv2l95_3() {
        h.stack[8w0].value = tmp_8;
        h.result.table_value = tmp_8;
        h.result.other_table_value = 8w0xa4;
        h.result.table_index = index_12;
        index_12 = 8w0;
        index_12 = 8w1;
        index_12 = 8w2;
        h.stack[8w0].value = tmp_8 + 8w1;
        h.result.compound_value = tmp_8 + 8w1;
        h.result.compound_index = 8w2;
        sm.egress_spec = 9w0;
    }
    @hidden table tbl_assignmentindexorderbmv2l69 {
        actions = {
            assignmentindexorderbmv2l69();
        }
        const default_action = assignmentindexorderbmv2l69();
    }
    @hidden table tbl_assignmentindexorderbmv2l70 {
        actions = {
            assignmentindexorderbmv2l70();
        }
        const default_action = assignmentindexorderbmv2l70();
    }
    @hidden table tbl_assignmentindexorderbmv2l70_0 {
        actions = {
            assignmentindexorderbmv2l70_0();
        }
        const default_action = assignmentindexorderbmv2l70_0();
    }
    @hidden table tbl_assignmentindexorderbmv2l35 {
        actions = {
            assignmentindexorderbmv2l35();
        }
        const default_action = assignmentindexorderbmv2l35();
    }
    @hidden table tbl_assignmentindexorderbmv2l95 {
        actions = {
            assignmentindexorderbmv2l95();
        }
        const default_action = assignmentindexorderbmv2l95();
    }
    @hidden table tbl_assignmentindexorderbmv2l95_0 {
        actions = {
            assignmentindexorderbmv2l95_0();
        }
        const default_action = assignmentindexorderbmv2l95_0();
    }
    @hidden table tbl_assignmentindexorderbmv2l95_1 {
        actions = {
            assignmentindexorderbmv2l95_1();
        }
        const default_action = assignmentindexorderbmv2l95_1();
    }
    @hidden table tbl_assignmentindexorderbmv2l95_2 {
        actions = {
            assignmentindexorderbmv2l95_2();
        }
        const default_action = assignmentindexorderbmv2l95_2();
    }
    @hidden table tbl_assignmentindexorderbmv2l95_3 {
        actions = {
            assignmentindexorderbmv2l95_3();
        }
        const default_action = assignmentindexorderbmv2l95_3();
    }
    apply {
        tbl_assignmentindexorderbmv2l69.apply();
        if (hsiVar == 8w0) {
            tbl_assignmentindexorderbmv2l70.apply();
        } else if (hsiVar == 8w1) {
            tbl_assignmentindexorderbmv2l70_0.apply();
        }
        tbl_assignmentindexorderbmv2l35.apply();
        if (t_0.apply().hit) {
            tbl_assignmentindexorderbmv2l95.apply();
        } else {
            tbl_assignmentindexorderbmv2l95_0.apply();
        }
        if (tmp_7) {
            tbl_assignmentindexorderbmv2l95_1.apply();
        } else {
            tbl_assignmentindexorderbmv2l95_2.apply();
        }
        tbl_assignmentindexorderbmv2l95_3.apply();
    }
}

control E(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
    }
}

control V(inout Headers h, inout Meta m) {
    apply {
    }
}

control U(inout Headers h, inout Meta m) {
    apply {
    }
}

control D(packet_out packet, in Headers h) {
    apply {
        packet.emit<Result>(h.result);
    }
}

V1Switch<Headers, Meta>(P(), V(), I(), E(), U(), D()) main;
