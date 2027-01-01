#include <core.p4>

control Evaluate(in bool condition, in bit<8> input, out bit<8> result) {
    @name("Evaluate.selected") bit<8> selected_0;
    @name("Evaluate.dest") bit<8> dest_0;
    @name("Evaluate.value") bit<8> value_0;
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @name("Evaluate.assign") action assign() {
        value_0 = input;
        dest_0 = value_0;
        selected_0 = dest_0;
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
    apply {
        if (condition) {
            assign();
        } else {
            selected_0 = 8w0;
        }
        if (choose_0.apply().hit) {
            result = selected_0;
        } else {
            result = selected_0 ^ input;
        }
    }
}

control Pipeline(in bool condition, in bit<8> input, out bit<8> result);
package Example(Pipeline pipeline);
Example(Evaluate()) main;
