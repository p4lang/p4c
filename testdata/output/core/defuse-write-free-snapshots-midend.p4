#include <core.p4>

control Evaluate(in bool condition, in bit<8> input, out bit<8> result) {
    @name("Evaluate.selected") bit<8> selected_0;
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @name("Evaluate.assign") action assign() {
        selected_0 = input;
    }
    @name("Evaluate.increment") action increment() {
        selected_0 = selected_0 + 8w1;
    }
    @name("Evaluate.choose") table choose_0 {
        key = {
            input: exact @name("input");
        }
        actions = {
            increment();
            NoAction_1();
        }
        default_action = NoAction_1();
    }
    @hidden action defusewritefreesnapshots28() {
        selected_0 = 8w0;
    }
    @hidden action defusewritefreesnapshots31() {
        result = selected_0;
    }
    @hidden action defusewritefreesnapshots33() {
        result = selected_0 ^ input;
    }
    @hidden table tbl_assign {
        actions = {
            assign();
        }
        const default_action = assign();
    }
    @hidden table tbl_defusewritefreesnapshots28 {
        actions = {
            defusewritefreesnapshots28();
        }
        const default_action = defusewritefreesnapshots28();
    }
    @hidden table tbl_defusewritefreesnapshots31 {
        actions = {
            defusewritefreesnapshots31();
        }
        const default_action = defusewritefreesnapshots31();
    }
    @hidden table tbl_defusewritefreesnapshots33 {
        actions = {
            defusewritefreesnapshots33();
        }
        const default_action = defusewritefreesnapshots33();
    }
    apply {
        if (condition) {
            tbl_assign.apply();
        } else {
            tbl_defusewritefreesnapshots28.apply();
        }
        if (choose_0.apply().hit) {
            tbl_defusewritefreesnapshots31.apply();
        } else {
            tbl_defusewritefreesnapshots33.apply();
        }
    }
}

control Pipeline(in bool condition, in bit<8> input, out bit<8> result);
package Example(Pipeline pipeline);
Example(Evaluate()) main;
