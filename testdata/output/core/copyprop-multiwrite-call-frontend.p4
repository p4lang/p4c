#include <core.p4>

struct Fields {
    bit<8> a;
    bit<8> ab;
    bit<8> b;
}

control Evaluate(inout Fields fields) {
    @name("Evaluate.fromA") bit<8> fromA_0;
    @name("Evaluate.fromAB") bit<8> fromAB_0;
    @name("Evaluate.fromB") bit<8> fromB_0;
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @name("Evaluate.rewrite") action rewrite() {
        fields.a = fields.a ^ 8w7;
        fields.b = fields.b + 8w1;
    }
    @name("Evaluate.choose") table choose_0 {
        key = {
            fields.a: exact @name("fields.a");
        }
        actions = {
            rewrite();
            NoAction_1();
        }
        default_action = NoAction_1();
    }
    apply {
        fromA_0 = fields.a + 8w3;
        fromAB_0 = fields.ab + 8w5;
        fromB_0 = fields.b + 8w9;
        choose_0.apply();
        fields.a = fields.a ^ fromA_0;
        fields.ab = fields.b ^ fromAB_0;
        fields.b = fields.b ^ fromB_0;
    }
}

control Pipeline(inout Fields fields);
package Example(Pipeline pipeline);
Example(Evaluate()) main;
