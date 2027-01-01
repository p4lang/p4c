#include <core.p4>

@command_line("--loopsUnroll") header h_t {
    bit<8> f;
}

struct headers {
    h_t[2] stack;
    h_t    h;
}

parser p(packet_in packet, out headers hdr) {
    @name("p.tmp_0") bit<8> tmp_0;
    state stateOutOfBound {
        verify(false, error.StackOutOfBounds);
        transition reject;
    }
    state empty {
        transition stateOutOfBound;
    }
    state filled {
        packet.extract<h_t>(hdr.stack[32w0]);
        hdr.h.f = hdr.stack[32w0].f;
        transition accept;
    }
    state start {
        tmp_0 = packet.lookahead<bit<8>>();
        transition select(tmp_0) {
            8w0: empty;
            default: filled;
        }
    }
}

parser P(packet_in packet, out headers hdr);
package top(P p);
top(p()) main;
