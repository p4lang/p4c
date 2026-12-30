#include <core.p4>

error {
    BadTag
}

parser Parse(packet_in packet, out bit<8> tag) {
    state start {
        tag = packet.lookahead<bit<8>>();
        verify(tag == 1, error.BadTag);
        transition accept;
    }
}

parser P(packet_in packet, out bit<8> tag);
package Switch(P p);
Switch(Parse()) main;
