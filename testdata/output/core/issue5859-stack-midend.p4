#include <core.p4>

header H {
    bit<8> x;
}

struct headers_t {
    H    r;
    H[1] s;
}

parser P<T>(packet_in pkt, out T hdr);
control D<T>(packet_out pkt, in T hdr);
package top<T>(P<T> p, D<T> d);
parser ParserImpl(packet_in pkt, out headers_t hdr) {
    state start {
        pkt.extract<H>(hdr.r);
        hdr.s[0] = hdr.r;
        transition select(hdr.r.x) {
            8w0: read_last;
            8w1: set_next;
            8w2: slice_next;
            default: select_last;
        }
    }
    state read_last {
        hdr.r.x = 8w1;
        hdr.r.x = hdr.s.last.x;
        transition accept;
    }
    state set_next {
        pkt.extract<H>(hdr.s.next);
        hdr.r.x = 8w2;
        hdr.s.next.setValid();
        hdr.r.x = 8w4;
        transition accept;
    }
    state slice_next {
        pkt.extract<H>(hdr.s.next);
        hdr.r.x[3:0] = 4w1;
        hdr.s.next.x[3:0] = 4w2;
        hdr.r.x = 8w3;
        transition accept;
    }
    state select_last {
        hdr.r.x = 8w5;
        transition select(hdr.s.last.x) {
            8w0: last_zero;
            default: last_other;
        }
    }
    state last_zero {
        hdr.r.x = 8w6;
        transition accept;
    }
    state last_other {
        hdr.r.x = 8w7;
        transition accept;
    }
}

control deparser(packet_out pkt, in headers_t hdr) {
    @hidden action issue5859stack82() {
        pkt.emit<H>(hdr.r);
        pkt.emit<H>(hdr.s[0]);
    }
    @hidden table tbl_issue5859stack82 {
        actions = {
            issue5859stack82();
        }
        const default_action = issue5859stack82();
    }
    apply {
        tbl_issue5859stack82.apply();
    }
}

top<headers_t>(ParserImpl(), deparser()) main;
