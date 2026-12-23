#include <core.p4>

bit<8> f(in bool x, in bool y) {
    return 8w0;
}
control C() {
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
    action a(in bit<8> v) {
    }
    table tb {
        actions = {
            a(f(tb1.apply().hit, tb2.apply().hit));
            @defaultonly NoAction();
        }
        default_action = NoAction();
    }
    apply {
        tb.apply();
    }
}

control CT();
package P(CT c);
P(C()) main;
