#include <core.p4>

header H {
    bit<8> value;
}

control Deparser(packet_out packet, in H a, in H b, in H c) {
    @hidden action emitexplicitnestedtuple13() {
        packet.emit<H>(a);
        packet.emit<H>(b);
        packet.emit<H>(c);
    }
    @hidden table tbl_emitexplicitnestedtuple13 {
        actions = {
            emitexplicitnestedtuple13();
        }
        const default_action = emitexplicitnestedtuple13();
    }
    apply {
        tbl_emitexplicitnestedtuple13.apply();
    }
}

control D(packet_out packet, in H a, in H b, in H c);
package Switch(D d);
Switch(Deparser()) main;
