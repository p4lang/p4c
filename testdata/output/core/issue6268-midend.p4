#include <core.p4>

control generic<M>(inout M m);
package top<M>(generic<M> c);
extern bit<8> limit(in bit<8> x);
extern bit<8> next(inout bit<8> x);
header t1 {
    bit<8> x;
    bit<8> upper;
    bit<8> lower;
    bit<8> both;
    bit<8> saved;
    bit<8> nested;
}

struct headers_t {
    t1 head;
}

control c(inout headers_t hdrs) {
    @name("c.i") bit<8> i_0;
    @name("c.i") bit<8> i_1;
    @name("c.i") bit<8> i_2;
    @name("c.i") bit<8> i_3;
    @name("c.i") bit<8> i_4;
    @name("c.j") bit<8> j_0;
    @name("c.tmp_0") bit<8> tmp_0;
    @name("c.tmp_1") bit<8> tmp_1;
    @name("c.tmp_3") bit<8> tmp_3;
    @name("c.tmp_4") bit<8> tmp_4;
    @name("c.tmp_6") bit<8> tmp_6;
    @name("c.tmp_8") bit<8> tmp_8;
    @name("c.tmp_9") bit<8> tmp_9;
    @name("c.tmp_11") bit<8> tmp_11;
    @name("c.tmp_13") bit<8> tmp_13;
    @hidden action issue6268l33() {
        hdrs.head.upper = hdrs.head.upper + i_0;
    }
    @hidden action issue6268l32() {
        tmp_0 = limit(hdrs.head.x);
    }
    @hidden action issue6268l37() {
        hdrs.head.lower = hdrs.head.lower + i_1;
    }
    @hidden action issue6268l36() {
        tmp_1 = limit(hdrs.head.x);
    }
    @hidden action issue6268l41() {
        tmp_6 = next(hdrs.head.x);
        hdrs.head.both = hdrs.head.both + tmp_6;
    }
    @hidden action issue6268l40() {
        tmp_3 = next(hdrs.head.x);
        tmp_4 = next(hdrs.head.x);
    }
    @hidden action issue6268l45() {
        hdrs.head.saved = hdrs.head.saved + i_3;
    }
    @hidden action issue6268l44() {
        tmp_8 = hdrs.head.x;
        tmp_9 = next(hdrs.head.x);
    }
    @hidden action issue6268l50() {
        hdrs.head.nested = hdrs.head.nested + j_0;
    }
    @hidden action issue6268l49() {
        tmp_13 = limit(i_4);
    }
    @hidden action issue6268l48() {
        tmp_11 = limit(hdrs.head.x);
    }
    @hidden table tbl_issue6268l32 {
        actions = {
            issue6268l32();
        }
        const default_action = issue6268l32();
    }
    @hidden table tbl_issue6268l33 {
        actions = {
            issue6268l33();
        }
        const default_action = issue6268l33();
    }
    @hidden table tbl_issue6268l36 {
        actions = {
            issue6268l36();
        }
        const default_action = issue6268l36();
    }
    @hidden table tbl_issue6268l37 {
        actions = {
            issue6268l37();
        }
        const default_action = issue6268l37();
    }
    @hidden table tbl_issue6268l40 {
        actions = {
            issue6268l40();
        }
        const default_action = issue6268l40();
    }
    @hidden table tbl_issue6268l41 {
        actions = {
            issue6268l41();
        }
        const default_action = issue6268l41();
    }
    @hidden table tbl_issue6268l44 {
        actions = {
            issue6268l44();
        }
        const default_action = issue6268l44();
    }
    @hidden table tbl_issue6268l45 {
        actions = {
            issue6268l45();
        }
        const default_action = issue6268l45();
    }
    @hidden table tbl_issue6268l48 {
        actions = {
            issue6268l48();
        }
        const default_action = issue6268l48();
    }
    @hidden table tbl_issue6268l49 {
        actions = {
            issue6268l49();
        }
        const default_action = issue6268l49();
    }
    @hidden table tbl_issue6268l50 {
        actions = {
            issue6268l50();
        }
        const default_action = issue6268l50();
    }
    apply {
        tbl_issue6268l32.apply();
        for (@name("c.i") bit<8> i_0 in 8w1 .. tmp_0) {
            tbl_issue6268l33.apply();
        }
        tbl_issue6268l36.apply();
        for (@name("c.i") bit<8> i_1 in tmp_1 .. 8w200) {
            tbl_issue6268l37.apply();
        }
        tbl_issue6268l40.apply();
        for (@name("c.i") bit<8> i_2 in tmp_3 .. tmp_4) {
            tbl_issue6268l41.apply();
        }
        tbl_issue6268l44.apply();
        for (@name("c.i") bit<8> i_3 in tmp_8 .. tmp_9) {
            tbl_issue6268l45.apply();
        }
        tbl_issue6268l48.apply();
        for (@name("c.i") bit<8> i_4 in 8w1 .. tmp_11) {
            tbl_issue6268l49.apply();
            for (@name("c.j") bit<8> j_0 in i_4 .. tmp_13) {
                tbl_issue6268l50.apply();
            }
        }
    }
}

top<headers_t>(c()) main;
