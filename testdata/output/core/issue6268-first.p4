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
    apply {
        for (bit<8> i in 8w1 .. limit(hdrs.head.x)) {
            hdrs.head.upper = hdrs.head.upper + i;
        }
        for (bit<8> i in limit(hdrs.head.x) .. 8w200) {
            hdrs.head.lower = hdrs.head.lower + i;
        }
        for (bit<8> i in next(hdrs.head.x) .. next(hdrs.head.x)) {
            hdrs.head.both = hdrs.head.both + next(hdrs.head.x);
        }
        for (bit<8> i in hdrs.head.x .. next(hdrs.head.x)) {
            hdrs.head.saved = hdrs.head.saved + i;
        }
        for (bit<8> i in 8w1 .. limit(hdrs.head.x)) {
            for (bit<8> j in i .. limit(i)) {
                hdrs.head.nested = hdrs.head.nested + j;
            }
        }
    }
}

top<headers_t>(c()) main;
