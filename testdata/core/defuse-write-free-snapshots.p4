// SPDX-FileCopyrightText: 2026 The P4 Language Consortium
// SPDX-License-Identifier: Apache-2.0

#include <core.p4>

control Evaluate(in bool condition, in bit<8> input, out bit<8> result) {
    bit<8> selected;
    action assign(out bit<8> dest, in bit<8> value) {
        dest = value;
    }
    action increment() {
        selected = selected + 1;
    }
    table choose {
        key = {
            input : exact;
        }
        actions = {
            increment;
            NoAction;
        }
        default_action = NoAction();
    }
    apply {
        if (condition) {
            assign(selected, input);
        } else {
            selected = 0;
        }
        if (choose.apply().hit) {
            result = selected;
        } else {
            result = selected ^ input;
        }
    }
}

control Pipeline(in bool condition, in bit<8> input, out bit<8> result);
package Example(Pipeline pipeline);
Example(Evaluate()) main;
