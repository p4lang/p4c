#include <core.p4>

header H {
    bit<8> value;
}

struct tuple_0 {
    H f0;
    H f1;
}

control Deparser(packet_out packet, in H hdr1, in H hdr2) {
    @hidden action issue6121emittuple15() {
        packet.emit<H>(hdr1);
        packet.emit<H>(hdr2);
    }
    @hidden table tbl_issue6121emittuple15 {
        actions = {
            issue6121emittuple15();
        }
        const default_action = issue6121emittuple15();
    }
    apply {
        tbl_issue6121emittuple15.apply();
    }
}

control D(packet_out packet, in H hdr1, in H hdr2);
package Test(D deparser);
Test(Deparser()) main;
