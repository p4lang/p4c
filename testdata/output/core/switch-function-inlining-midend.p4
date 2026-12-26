#include <core.p4>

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
    @hidden action switchfunctioninlining16() {
        y = 8w0;
    }
    @hidden action switchfunctioninlining19() {
        y = 8w1;
    }
    @hidden action switchfunctioninlining14() {
        switch_0_key = 8w1;
    }
    @hidden table tbl_switchfunctioninlining14 {
        actions = {
            switchfunctioninlining14();
        }
        const default_action = switchfunctioninlining14();
    }
    @hidden table tbl_switchfunctioninlining16 {
        actions = {
            switchfunctioninlining16();
        }
        const default_action = switchfunctioninlining16();
    }
    @hidden table tbl_switchfunctioninlining19 {
        actions = {
            switchfunctioninlining19();
        }
        const default_action = switchfunctioninlining19();
    }
    apply {
        tbl_switchfunctioninlining14.apply();
        switch (switch_0_table.apply().action_run) {
            switch_0_case: {
                tbl_switchfunctioninlining16.apply();
            }
            switch_0_case_0: {
                tbl_switchfunctioninlining19.apply();
            }
        }
    }
}

control C(inout bit<8> y);
package top(C c);
top(c()) main;
