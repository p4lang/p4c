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
    @name("P.index") bit<8> index_10;
    @name("P.tmp") bit<8> tmp;
    @name("P.value_0") bit<8> value_5;
    @name("P.retval") bit<8> retval;
    @name("P.inlinedRetval") bit<8> inlinedRetval_7;
    state start {
        packet.extract<H>(h.stack[0]);
        packet.extract<H>(h.stack[1]);
        m.input_key = h.stack[1].value;
        index_10 = 8w0;
        tmp = index_10;
        value_5 = 8w0xa0;
        retval = value_5;
        inlinedRetval_7 = retval;
        h.stack[tmp].value = inlinedRetval_7;
        h.result.setValid();
        h.result.parser_value = h.stack[0].value;
        transition accept;
    }
}

control I(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    @name("I.index") bit<8> index_12;
    @name("I.tmp_0") bit<8> tmp_0;
    @name("I.tmp_1") bit<8> tmp_1;
    @name("I.tmp_2") bit<8> tmp_2;
    @name("I.tmp_3") bit<8> tmp_3;
    @name("I.tmp_4") bit<8> tmp_4;
    @name("I.tmp_5") bit<8> tmp_5;
    @name("I.tmp_6") bit<8> tmp_6;
    @name("I.tmp_7") bool tmp_7;
    @name("I.tmp_8") bit<8> tmp_8;
    @name("I.tmp_9") bit<8> tmp_9;
    @name("I.tmp_10") bit<8> tmp_10;
    @name("I.value_1") bit<8> value_6;
    @name("I.retval") bit<8> retval_0;
    @name("I.inlinedRetval_0") bit<8> inlinedRetval_8;
    @name("I.value_2") bit<8> value_7;
    @name("I.retval") bit<8> retval_1;
    @name("I.inlinedRetval_1") bit<8> inlinedRetval_9;
    @name("I.value_3") bit<8> value_8;
    @name("I.retval") bit<8> retval_5;
    @name("I.inlinedRetval_2") bit<8> inlinedRetval_10;
    @name("I.retval_0") H retval_6;
    @name("I.inlinedRetval_3") H inlinedRetval_11;
    @name("I.value_4") bit<8> value_9;
    @name("I.retval") bit<8> retval_7;
    @name("I.inlinedRetval_4") bit<8> inlinedRetval_12;
    @name("I.index_8") bit<8> index_18;
    @name("I.retval_1") bit<8> retval_8;
    @name("I.previous") bit<8> previous_0;
    @name("I.inlinedRetval_5") bit<8> inlinedRetval_13;
    @name("I.index_9") bit<8> index_19;
    @name("I.retval_1") bit<8> retval_9;
    @name("I.previous") bit<8> previous_1;
    @name("I.inlinedRetval_6") bit<8> inlinedRetval_14;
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
    apply {
        index_12 = m.input_key & 8w1;
        tmp_0 = index_12;
        value_6 = 8w0xa1;
        retval_0 = value_6;
        inlinedRetval_8 = retval_0;
        h.stack[tmp_0].value = inlinedRetval_8;
        h.result.field_value = h.stack[0].value;
        h.result.other_field_value = h.stack[1].value;
        index_12 = 8w0;
        tmp_1 = index_12 ^ 8w1;
        value_7 = 8w0xa2;
        retval_1 = value_7;
        inlinedRetval_9 = retval_1;
        h.stack[tmp_1].value = inlinedRetval_9;
        h.result.expression_value = h.stack[1].value;
        index_12 = 8w0;
        h.stack[index_12].value = 8w0x10;
        tmp_2 = index_12;
        value_8 = 8w0xb;
        retval_5 = value_8;
        inlinedRetval_10 = retval_5;
        tmp_3 = inlinedRetval_10;
        h.stack[tmp_2].value[3:0] = tmp_3[3:0];
        h.result.slice_value = h.stack[0].value;
        index_12 = 8w0;
        tmp_4 = index_12;
        retval_6.setValid();
        retval_6 = (H){value = 8w0xa3};
        inlinedRetval_11 = retval_6;
        h.stack[tmp_4] = inlinedRetval_11;
        h.result.header_value = h.stack[0].value;
        h.stack[0].value = 8w1;
        h.stack[1].value = 8w0;
        index_12 = 8w0;
        tmp_5 = h.stack[index_12].value;
        value_9 = 8w0xa4;
        retval_7 = value_9;
        inlinedRetval_12 = retval_7;
        h.stack[tmp_5].value = inlinedRetval_12;
        h.result.nested_value = h.stack[1].value;
        h.stack[0].value = 8w0;
        index_12 = 8w0;
        tmp_6 = index_12;
        tmp_7 = t_0.apply().hit;
        if (tmp_7) {
            tmp_8 = 8w0xa5;
        } else {
            tmp_8 = 8w0xa6;
        }
        h.stack[tmp_6].value = tmp_8;
        h.result.table_value = h.stack[0].value;
        h.result.other_table_value = h.stack[1].value;
        h.result.table_index = index_12;
        index_12 = 8w0;
        index_18 = index_12;
        previous_0 = index_18;
        index_18 = index_18 + 8w1;
        retval_8 = previous_0;
        index_12 = index_18;
        inlinedRetval_13 = retval_8;
        tmp_9 = inlinedRetval_13;
        tmp_10 = tmp_9;
        index_19 = index_12;
        previous_1 = index_19;
        index_19 = index_19 + 8w1;
        retval_9 = previous_1;
        index_12 = index_19;
        inlinedRetval_14 = retval_9;
        h.stack[tmp_10].value = h.stack[tmp_10].value + inlinedRetval_14;
        h.result.compound_value = h.stack[0].value;
        h.result.compound_index = index_12;
        sm.egress_spec = 9w0;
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
