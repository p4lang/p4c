/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 * SPDX-License-Identifier: Apache-2.0
 */
#include <core.p4>

control C(in bit<8> k, out bit<8> tag) {
    action setTag() { tag = 117; }
    action overwrite() { tag = 202; }
    action other() { }
    table t {
        key = { k : exact; }
        actions = { other; setTag; }
        default_action = other();
    }
    apply {
        overwrite();
        switch (t.apply().action_run) {
            setTag: { overwrite(); }
        }
    }
}

control Pipe(in bit<8> k, out bit<8> tag);
package Top(Pipe c);
Top(C()) main;
