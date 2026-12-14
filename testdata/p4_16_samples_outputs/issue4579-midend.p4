#include <core.p4>

@noSideEffects bit<8> f(in bit<8> x) {
    return x;
}
control c(inout bit<8> y) {
    bit<8> switch_0_key;
    @hidden action switch_0_case() {
    }
    @hidden action switch_0_case_0() {
    }
    @hidden table switch_0_table {
        key = {
            switch_0_key: exact;
        }
        actions = {
            switch_0_case();
            switch_0_case_0();
        }
        const default_action = switch_0_case_0();
        const entries = {
                        const 8w0 : switch_0_case();
        }
    }
    @hidden action issue4579l16() {
        y = 8w0;
    }
    @hidden action issue4579l19() {
        y = 8w1;
    }
    @hidden action issue4579l14() {
        switch_0_key = f(8w1);
    }
    @hidden table tbl_issue4579l14 {
        actions = {
            issue4579l14();
        }
        const default_action = issue4579l14();
    }
    @hidden table tbl_issue4579l16 {
        actions = {
            issue4579l16();
        }
        const default_action = issue4579l16();
    }
    @hidden table tbl_issue4579l19 {
        actions = {
            issue4579l19();
        }
        const default_action = issue4579l19();
    }
    apply {
        tbl_issue4579l14.apply();
        switch (switch_0_table.apply().action_run) {
            switch_0_case: {
                tbl_issue4579l16.apply();
            }
            switch_0_case_0: {
                tbl_issue4579l19.apply();
            }
        }
    }
}

control C(inout bit<8> y);
package top(C c);
top(c()) main;
