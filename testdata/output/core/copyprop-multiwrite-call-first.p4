#include <core.p4>

struct Fields {
    bit<8> a;
    bit<8> ab;
    bit<8> b;
}

control Evaluate(inout Fields fields) {
    action rewrite() {
        fields.a = fields.a ^ 8w7;
        fields.b = fields.b + 8w1;
    }
    table choose {
        key = {
            fields.a: exact @name("fields.a");
        }
        actions = {
            rewrite();
            NoAction();
        }
        default_action = NoAction();
    }
    apply {
        bit<8> fromA = fields.a + 8w3;
        bit<8> fromAB = fields.ab + 8w5;
        bit<8> fromB = fields.b + 8w9;
        choose.apply();
        fields.a = fields.a ^ fromA;
        fields.ab = fields.b ^ fromAB;
        fields.b = fields.b ^ fromB;
    }
}

control Pipeline(inout Fields fields);
package Example(Pipeline pipeline);
Example(Evaluate()) main;
