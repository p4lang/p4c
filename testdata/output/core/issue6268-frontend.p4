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
    @name("c.tmp") bit<8> tmp;
    @name("c.tmp_0") bit<8> tmp_0;
    @name("c.tmp_1") bit<8> tmp_1;
    @name("c.tmp_2") bit<8> tmp_2;
    @name("c.tmp_3") bit<8> tmp_3;
    @name("c.tmp_4") bit<8> tmp_4;
    @name("c.tmp_5") bit<8> tmp_5;
    @name("c.tmp_6") bit<8> tmp_6;
    @name("c.tmp_7") bit<8> tmp_7;
    @name("c.tmp_8") bit<8> tmp_8;
    @name("c.tmp_9") bit<8> tmp_9;
    @name("c.tmp_10") bit<8> tmp_10;
    @name("c.tmp_11") bit<8> tmp_11;
    @name("c.tmp_12") bit<8> tmp_12;
    @name("c.tmp_13") bit<8> tmp_13;
    apply {
        tmp = 8w1;
        tmp_0 = limit(hdrs.head.x);
        for (@name("c.i") bit<8> i_0 in tmp .. tmp_0) {
            hdrs.head.upper = hdrs.head.upper + i_0;
        }
        tmp_1 = limit(hdrs.head.x);
        for (@name("c.i") bit<8> i_1 in tmp_1 .. 8w200) {
            hdrs.head.lower = hdrs.head.lower + i_1;
        }
        tmp_3 = next(hdrs.head.x);
        tmp_2 = tmp_3;
        tmp_4 = next(hdrs.head.x);
        for (@name("c.i") bit<8> i_2 in tmp_2 .. tmp_4) {
            tmp_5 = hdrs.head.both;
            tmp_6 = next(hdrs.head.x);
            tmp_7 = tmp_5 + tmp_6;
            hdrs.head.both = tmp_7;
        }
        tmp_8 = hdrs.head.x;
        tmp_9 = next(hdrs.head.x);
        for (@name("c.i") bit<8> i_3 in tmp_8 .. tmp_9) {
            hdrs.head.saved = hdrs.head.saved + i_3;
        }
        tmp_10 = 8w1;
        tmp_11 = limit(hdrs.head.x);
        for (@name("c.i") bit<8> i_4 in tmp_10 .. tmp_11) {
            tmp_12 = i_4;
            tmp_13 = limit(i_4);
            for (@name("c.j") bit<8> j_0 in tmp_12 .. tmp_13) {
                hdrs.head.nested = hdrs.head.nested + j_0;
            }
        }
    }
}

top<headers_t>(c()) main;
