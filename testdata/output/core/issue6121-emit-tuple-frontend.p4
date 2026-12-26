#include <core.p4>

header H {
    bit<8> value;
}

control Deparser(packet_out packet, in H hdr1, in H hdr2) {
    @name("Deparser.pair") tuple<H, H> pair_0;
    apply {
        pair_0 = { hdr1, hdr2 };
        packet.emit<tuple<H, H>>(pair_0);
    }
}

control D(packet_out packet, in H hdr1, in H hdr2);
package Test(D deparser);
Test(Deparser()) main;
