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

bit<8> update(inout bit<8> index, in bit<8> value) {
    index = 8w1;
    return value;
}
H replace(inout bit<8> index) {
    index = 8w1;
    return (H){value = 8w0xa3};
}
bit<8> next_index(inout bit<8> index) {
    bit<8> previous = index;
    index = index + 8w1;
    return previous;
}
parser P(packet_in packet, out Headers h, inout Meta m, inout standard_metadata_t sm) {
    bit<8> index;
    state start {
        packet.extract<H>(h.stack[0]);
        packet.extract<H>(h.stack[1]);
        m.input_key = h.stack[1].value;
        index = 8w0;
        h.stack[index].value = update(index, 8w0xa0);
        h.result.setValid();
        h.result.parser_value = h.stack[0].value;
        transition accept;
    }
}

control I(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    bit<8> index;
    action advance() {
        index = 8w1;
    }
    table t {
        key = {
            m.input_key: exact @name("m.input_key");
        }
        actions = {
            advance();
        }
        const entries = {
                        8w0x20 : advance();
        }
        const default_action = advance();
    }
    apply {
        index = m.input_key & 8w1;
        h.stack[index].value = update(index, 8w0xa1);
        h.result.field_value = h.stack[0].value;
        h.result.other_field_value = h.stack[1].value;
        index = 8w0;
        h.stack[index ^ 8w1].value = update(index, 8w0xa2);
        h.result.expression_value = h.stack[1].value;
        index = 8w0;
        h.stack[index].value = 8w0x10;
        h.stack[index].value[3:0] = update(index, 8w0xb)[3:0];
        h.result.slice_value = h.stack[0].value;
        index = 8w0;
        h.stack[index] = replace(index);
        h.result.header_value = h.stack[0].value;
        h.stack[0].value = 8w1;
        h.stack[1].value = 8w0;
        index = 8w0;
        h.stack[h.stack[index].value].value = update(index, 8w0xa4);
        h.result.nested_value = h.stack[1].value;
        h.stack[0].value = 8w0;
        index = 8w0;
        h.stack[index].value = (t.apply().hit ? 8w0xa5 : 8w0xa6);
        h.result.table_value = h.stack[0].value;
        h.result.other_table_value = h.stack[1].value;
        h.result.table_index = index;
        index = 8w0;
        h.stack[next_index(index)].value += next_index(index);
        h.result.compound_value = h.stack[0].value;
        h.result.compound_index = index;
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
