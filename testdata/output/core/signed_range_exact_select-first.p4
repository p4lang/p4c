#include <core.p4>

header h_t {
    int<32> data;
}

parser p0(packet_in p, out h_t h) {
    value_set<int<32>>(4) values;
    state start {
        p.extract<h_t>(h);
        transition select(h.data) {
            32s5 .. 32s9: accept;
            -32s4 &&& -32s4: accept;
            -32s1: accept;
            values: accept;
            default: reject;
        }
    }
}

parser proto(packet_in p, out h_t h);
package top(proto _p);
top(p0()) main;
