#include <core.p4>

@command_line("--loopsUnroll") header H {
    bit<8> value;
}

parser Parse(packet_in pkt, out H[3] hs, out bit<8> saved) {
    state start {
        pkt.extract<H>(hs[0]);
        saved = hs.next.value;
        hs.next.setInvalid();
        pkt.extract<H>(hs.next);
        hs.next.setValid();
        hs.next = (H){value = saved};
        saved = hs.next.value + (bit<8>)hs.lastIndex;
        transition accept;
    }
}

parser P(packet_in pkt, out H[3] hs, out bit<8> saved);
package Top(P p);
Top(Parse()) main;
