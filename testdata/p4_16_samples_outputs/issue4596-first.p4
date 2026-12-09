#include <core.p4>

header ethernet_t {
    bit<48> dstAddr;
    bit<48> srcAddr;
}

bit<32> fun(in ethernet_t var) {
    return 32w0;
}
control ingress() {
    table tb1 {
        actions = {
            @defaultonly NoAction();
        }
        default_action = NoAction();
    }
    table tb2 {
        actions = {
            @defaultonly NoAction();
        }
        default_action = NoAction();
    }
    table tb {
        key = {
            fun((ethernet_t){dstAddr = (tb1.apply().hit ? 48w0 : 48w1),srcAddr = (tb2.apply().hit ? 48w0 : 48w1)}): exact @name("abc");
        }
        actions = {
            @defaultonly NoAction();
        }
        default_action = NoAction();
    }
    apply {
        tb.apply();
    }
}

control C();
package P(C c);
P(ingress()) main;
