#include <core.p4>

control C(inout bit<8> x);
package P(C c);
control CImpl_0(inout bit<8> x) {
    @hidden action strengthreductionintmod21() {
        x = 8w1;
        x = 8w2;
    }
    @hidden table tbl_strengthreductionintmod21 {
        actions = {
            strengthreductionintmod21();
        }
        const default_action = strengthreductionintmod21();
    }
    apply {
        tbl_strengthreductionintmod21.apply();
    }
}

P(CImpl_0()) main;
