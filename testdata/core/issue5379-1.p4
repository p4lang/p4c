/*
 * SPDX-FileCopyrightText: 2026 Satyam Mishra
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// Side effects in the arguments of table actions must be evaluated in order,
// and only when the expression which contains them is evaluated.

header H {
    bit<8> a;
}

extern bit<8> ext(inout bit<8> z);

bit<8> inc(inout bit<8> z) {
    z = z + 1;
    return z;
}

control C(inout bit<8> x, inout bit<8> y, inout H[2] h);

control c(inout bit<8> x, inout bit<8> y, inout H[2] h) {
    action set(in bit<8> v) {
        y = v;
    }
    action unused(in bit<8> v) {}
    action add(inout bit<8> v) {
        v = v + 1;
    }

    // The first call is the left operand.
    table order {
        actions = {
            set(inc(x) - inc(x));
        }
        default_action = set(inc(x) - inc(x));
    }
    // inc is only called when x is 1.
    table conditional {
        actions = {
            set(x == 1 ? inc(x) : y);
        }
        default_action = set(x == 1 ? inc(x) : y);
    }
    table conditional_unused {
        actions = {
            unused(x == 1 ? ext(x) : 8w0);
        }
        default_action = unused(x == 1 ? ext(x) : 8w0);
    }
    table nested {
        actions = {
            unused(ext(x) + x);
        }
        default_action = unused(ext(x) + x);
    }
    table index {
        actions = {
            add(h[ext(x) - ext(x)].a);
        }
        default_action = add(h[ext(x) - ext(x)].a);
    }

    apply {
        order.apply();
        conditional.apply();
        conditional_unused.apply();
        nested.apply();
        index.apply();
    }
}

package P(C c);

P(c()) main;
