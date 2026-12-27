#include <core.p4>

struct Fields {
    bit<8> a;
    bit<8> ab;
    bit<8> b;
}

control Evaluate(inout Fields fields) {
    @name("Evaluate.fromA") bit<8> fromA_0;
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
    @hidden action copypropmultiwritecall28() {
        fromA_0 = fields.a + 8w3;
        fromB_0 = fields.b + 8w9;
    }
    @hidden action copypropmultiwritecall32() {
        fields.a = fields.a ^ fromA_0;
        fields.ab = fields.b ^ fields.ab + 8w5;
        fields.b = fields.b ^ fromB_0;
    }
    @hidden table tbl_copypropmultiwritecall28 {
        actions = {
            copypropmultiwritecall28();
        }
        const default_action = copypropmultiwritecall28();
    }
    @hidden table tbl_copypropmultiwritecall32 {
        actions = {
            copypropmultiwritecall32();
        }
        const default_action = copypropmultiwritecall32();
    }
    apply {
        tbl_copypropmultiwritecall28.apply();
        choose_0.apply();
        tbl_copypropmultiwritecall32.apply();
    }
}

control Pipeline(inout Fields fields);
package Example(Pipeline pipeline);
Example(Evaluate()) main;
