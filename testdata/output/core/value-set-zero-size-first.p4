#include <core.p4>

header H {
    bit<8> f;
}

parser p(packet_in pk, out H h) {
    value_set<bit<8>>(0) vs;
    state start {
        pk.extract<H>(h);
        transition select(h.f) {
            vs: accept;
            default: reject;
        }
    }
}

parser P(packet_in pk, out H h);
package top(P p);
top(p()) main;
