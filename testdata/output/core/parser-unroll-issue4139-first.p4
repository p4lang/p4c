#include <core.p4>

@command_line("--loopsUnroll") header h_t {
    bit<8> f;
}

struct headers {
    h_t[2] stack;
    h_t    h;
}

parser p(packet_in packet, out headers hdr) {
    state start {
        transition select(packet.lookahead<bit<8>>()) {
            8w0: empty;
            default: filled;
        }
    }
    state filled {
        packet.extract<h_t>(hdr.stack.next);
        hdr.h.f = hdr.stack.last.f;
        transition accept;
    }
    state empty {
        hdr.h.f = hdr.stack.last.f;
        packet.extract<h_t>(hdr.stack.next);
        transition accept;
    }
}

parser P(packet_in packet, out headers hdr);
package top(P p);
top(p()) main;
