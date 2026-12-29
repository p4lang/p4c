#include <core.p4>

struct pair_t {
    @deprecated("Please use 'second' instead.")
    bit<8> first;
    bit<8> second;
}

header hdr_t {
    bit<8> f;
}

struct stack_t {
    @deprecated("Please use 'newer' instead.")
    hdr_t[2] old;
    hdr_t[2] newer;
}

control C(inout stack_t s);
control cc(inout stack_t s) {
    @hidden action deprecatedfield29() {
        s.old[0].f = 8w1;
    }
    @hidden table tbl_deprecatedfield29 {
        actions = {
            deprecatedfield29();
        }
        const default_action = deprecatedfield29();
    }
    apply {
        tbl_deprecatedfield29.apply();
    }
}

parser P(packet_in pkt, out stack_t s);
package top(P p, C c);
parser parse(packet_in pkt, out stack_t s) {
    state start {
        pkt.extract<hdr_t>(s.old.next);
        transition accept;
    }
}

top(parse(), cc()) main;
