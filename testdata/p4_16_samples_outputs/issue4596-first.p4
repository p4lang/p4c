#include <core.p4>

struct eth_t {
    bit<48> dstAddr;
    bit<48> srcAddr;
}

bit<32> fun(in eth_t var) {
    return 32w0;
}
control ingress() {
    action a() {
    }
    table tb1 {
        actions = {
            a();
            @defaultonly NoAction();
        }
        default_action = NoAction();
    }
    table tb2 {
        actions = {
            a();
            @defaultonly NoAction();
        }
        default_action = NoAction();
    }
    table tb {
        key = {
            fun((eth_t){dstAddr = (tb1.apply().hit ? 48w0 : 48w1),srcAddr = (tb2.apply().hit ? 48w0 : 48w1)}): exact @name("abc");
        }
        actions = {
            a();
            @defaultonly NoAction();
        }
        default_action = NoAction();
    }
    apply {
        tb.apply();
    }
}

control Ingress();
package top(Ingress ig);
top(ingress()) main;
