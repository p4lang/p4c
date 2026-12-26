#include <core.p4>

void __() {
}
struct S<T> {
    T val;
}

struct S_bit8 {
    bit<8> val;
}

extern Helper {
    Helper();
    abstract bit<8> compute(in bit<8> v);
}

control C(inout bit<8> out8) {
    @name("C.tmp_2") bit<8> tmp_0;
    @name("C.tmp_3") bit<8> tmp_1;
    @name("C.tmp_4") bit<8> tmp_2;
    @name("C.tmp_5") bit<8> tmp_3;
    @name("C.b") bit<1> b_0;
    @name("C.tmp_14") bit<8> tmp_4;
    @name("C.tmp_15") bit<8> tmp_5;
    @name("C.tmp_16") bit<8> tmp_6;
    @name("C.tmp_17") bit<8> tmp_7;
    @name("C.tmp_18") bit<1> tmp_8;
    @name("C.tmp_19") bit<8> tmp_9;
    @name("C.tmp_20") bit<8> tmp_10;
    @name("C.tmp_21") bit<8> tmp_11;
    @name("C.tmp_22") bit<8> tmp_12;
    @name("C.tmp_23") bit<8> tmp_13;
    @name("C.tmp_24") bit<8> tmp_14;
    @name("C.tmp_25") bit<8> tmp_15;
    @name("C.tmp_26") bit<8> tmp_16;
    @name("C.tmp_27") bit<8> tmp_17;
    @name("C.tmp_28") bit<8> tmp_18;
    @name("C.tmp_29") bit<8> tmp_19;
    @name("C.tmp_30") bit<8> tmp_20;
    @name("C.tmp_31") bit<8> tmp_21;
    @name("C.tmp_32") bit<8> tmp_22;
    @name("C.tmp_33") bit<8> tmp_23;
    @name("C.x") bit<8> x_26;
    @name("C.x_11") bit<8> x_27;
    @name("C.retval_7") bit<8> retval_1;
    @name("C.inlinedRetval_9") bit<8> inlinedRetval_25;
    @name("C.x_12") bit<8> x_28;
    @name("C.retval_6") bit<8> retval_2;
    @name("C.inlinedRetval_10") bit<8> inlinedRetval_26;
    @name("C.x") bit<8> x_31;
    @name("C.x_15") bit<8> x_32;
    @name("C.retval_11") bit<8> retval_5;
    @name("C.inlinedRetval_13") bit<8> inlinedRetval_29;
    @name("C.x_16") bit<8> x_33;
    @name("C.retval_10") bit<8> retval_6;
    @name("C.inlinedRetval_14") bit<8> inlinedRetval_30;
    @name("C.x_17") bit<1> x_34;
    @name("C.retval_13") bit<1> retval_7;
    @name("C.inlinedRetval_15") bit<1> inlinedRetval_31;
    @name("C.x_18") bit<1> x_35;
    @name("C.retval_12") bit<1> retval_8;
    @name("C.inlinedRetval_16") bit<1> inlinedRetval_32;
    @name("C.x_19") bit<8> x_36;
    @name("C.retval_16") bit<8> retval_9;
    @name("C.inlinedRetval_17") bit<8> inlinedRetval_33;
    @name("C.x_20") bit<8> x_37;
    @name("C.retval_15") bit<8> retval_10;
    @name("C.inlinedRetval_18") bit<8> inlinedRetval_34;
    @name("C.x_21") bit<8> x_38;
    @name("C.retval_14") bit<8> retval_11;
    @name("C.inlinedRetval_19") bit<8> inlinedRetval_35;
    @name("C.x_22") bit<8> x_39;
    @name("C.retval_17") bit<8> retval_12;
    @name("C.inlinedRetval_20") bit<8> inlinedRetval_36;
    @name("C.x_23") bit<8> x_40;
    @name("C.retval_3") bit<8> retval_13;
    @name("C.tmp_0") bit<8> tmp_26;
    @name("C.tmp_1") bit<8> tmp_27;
    @name("C.x_4") bit<8> x_41;
    @name("C.retval_2") bit<8> retval_14;
    @name("C.inlinedRetval_1") bit<8> inlinedRetval_37;
    @name("C.x_5") bit<8> x_42;
    @name("C.retval_1") bit<8> retval_15;
    @name("C.inlinedRetval_2") bit<8> inlinedRetval_38;
    @name("C.inlinedRetval_21") bit<8> inlinedRetval_39;
    @name("C.x_24") bit<8> x_43;
    @name("C.retval_22") bit<8> retval_16;
    @name("C.tmp_7") bit<1> tmp_28;
    @name("C.tmp_8") bit<8> tmp_29;
    @name("C.tmp_9") bit<8> tmp_30;
    @name("C.tmp_10") bit<8> tmp_31;
    @name("C.tmp_11") bit<8> tmp_32;
    @name("C.b") bit<1> b_1;
    @name("C.s") S_bit8 s;
    @name("C.x_7") bit<1> x_44;
    @name("C.retval_5") bit<1> retval_17;
    @name("C.inlinedRetval_4") bit<1> inlinedRetval_40;
    @name("C.x_8") bit<1> x_45;
    @name("C.retval_4") bit<1> retval_18;
    @name("C.inlinedRetval_5") bit<1> inlinedRetval_41;
    @name("C.x_9") bit<8> x_46;
    @name("C.retval_18") bit<8> retval_19;
    @name("C.inlinedRetval_6") bit<8> inlinedRetval_42;
    @name("C.s_0") S_bit8 s_2;
    @name("C.retval_20") bit<8> retval_20;
    @name("C.tmp_6") S_bit8 tmp_33;
    @name("C.x_6") S_bit8 x_47;
    @name("C.retval_19") S_bit8 retval_21;
    @name("C.inlinedRetval_3") S_bit8 inlinedRetval_43;
    @name("C.inlinedRetval_7") bit<8> inlinedRetval_44;
    @name("C.x_10") bit<8> x_48;
    @name("C.retval_21") bit<8> retval_22;
    @name("C.inlinedRetval_8") bit<8> inlinedRetval_45;
    @name("C.inlinedRetval_22") bit<8> inlinedRetval_46;
    @name(".top_act") action top_act_0() {
        x_26 = out8;
        tmp_0 = x_26;
        x_27 = 8w1;
        retval_1 = x_27;
        inlinedRetval_25 = retval_1;
        tmp_1 = inlinedRetval_25;
        x_28 = tmp_1;
        retval_2 = x_28;
        inlinedRetval_26 = retval_2;
        tmp_2 = inlinedRetval_26;
        tmp_3 = tmp_0 + tmp_2;
        x_26 = tmp_3;
        out8 = x_26;
    }
    @name("C.h") Helper() h_0 = {
        bit<8> compute(in bit<8> v) {
            @name("C.tmp_12") bit<8> tmp_24;
            @name("C.tmp_13") bit<8> tmp_25;
            @name("C.x_13") bit<8> x_29;
            @name("C.hasReturned_9") bool hasReturned_3;
            @name("C.retval_9") bit<8> retval_3;
            @name("C.inlinedRetval_11") bit<8> inlinedRetval_27;
            @name("C.x_14") bit<8> x_30;
            @name("C.hasReturned_8") bool hasReturned_4;
            @name("C.retval_8") bit<8> retval_4;
            @name("C.inlinedRetval_12") bit<8> inlinedRetval_28;
            x_29 = v;
            retval_3 = x_29;
            inlinedRetval_27 = retval_3;
            tmp_24 = inlinedRetval_27;
            x_30 = tmp_24;
            retval_4 = x_30;
            inlinedRetval_28 = retval_4;
            tmp_25 = inlinedRetval_28;
            return tmp_25;
        }
    };
    @name("C.local_act") action local_act() {
        x_31 = out8;
        tmp_4 = x_31;
        x_32 = 8w1;
        retval_5 = x_32;
        inlinedRetval_29 = retval_5;
        tmp_5 = inlinedRetval_29;
        x_33 = tmp_5;
        retval_6 = x_33;
        inlinedRetval_30 = retval_6;
        tmp_6 = inlinedRetval_30;
        tmp_7 = tmp_4 + tmp_6;
        x_31 = tmp_7;
        out8 = x_31;
    }
    apply {
        x_34 = 1w0;
        retval_7 = x_34;
        inlinedRetval_31 = retval_7;
        tmp_8 = inlinedRetval_31;
        x_35 = tmp_8;
        retval_8 = x_35;
        inlinedRetval_32 = retval_8;
        b_0 = inlinedRetval_32;
        out8 = out8 + (bit<8>)b_0;
        tmp_9 = out8;
        x_36 = 8w1;
        retval_9 = x_36;
        inlinedRetval_33 = retval_9;
        tmp_10 = inlinedRetval_33;
        x_37 = tmp_10;
        retval_10 = x_37;
        inlinedRetval_34 = retval_10;
        tmp_11 = inlinedRetval_34;
        x_38 = tmp_11;
        retval_11 = x_38;
        inlinedRetval_35 = retval_11;
        tmp_12 = inlinedRetval_35;
        tmp_13 = tmp_9 + tmp_12;
        out8 = tmp_13;
        tmp_14 = out8;
        x_39 = 8w2;
        retval_12 = x_39;
        inlinedRetval_36 = retval_12;
        tmp_15 = inlinedRetval_36;
        x_40 = tmp_15;
        x_41 = x_40;
        retval_14 = x_41;
        inlinedRetval_37 = retval_14;
        tmp_26 = inlinedRetval_37;
        x_42 = tmp_26;
        retval_15 = x_42;
        inlinedRetval_38 = retval_15;
        tmp_27 = inlinedRetval_38;
        retval_13 = tmp_27;
        inlinedRetval_39 = retval_13;
        tmp_16 = inlinedRetval_39;
        tmp_17 = tmp_14 + tmp_16;
        out8 = tmp_17;
        tmp_18 = out8;
        x_43 = 8w3;
        x_44 = 1w0;
        retval_17 = x_44;
        inlinedRetval_40 = retval_17;
        tmp_28 = inlinedRetval_40;
        x_45 = tmp_28;
        retval_18 = x_45;
        inlinedRetval_41 = retval_18;
        b_1 = inlinedRetval_41;
        x_46 = x_43;
        retval_19 = x_46;
        inlinedRetval_42 = retval_19;
        tmp_30 = inlinedRetval_42;
        tmp_29 = tmp_30;
        s = (S_bit8){val = tmp_29};
        if (b_1 == 1w0) {
            s_2 = s;
            x_47 = s_2;
            retval_21 = x_47;
            inlinedRetval_43 = retval_21;
            tmp_33 = inlinedRetval_43;
            retval_20 = tmp_33.val;
            inlinedRetval_44 = retval_20;
            tmp_31 = inlinedRetval_44;
            retval_16 = tmp_31;
        } else {
            x_48 = x_43;
            retval_22 = x_48;
            inlinedRetval_45 = retval_22;
            tmp_32 = inlinedRetval_45;
            retval_16 = tmp_32;
        }
        inlinedRetval_46 = retval_16;
        tmp_19 = inlinedRetval_46;
        tmp_20 = tmp_18 + tmp_19;
        out8 = tmp_20;
        top_act_0();
        local_act();
        tmp_21 = out8;
        tmp_22 = h_0.compute(8w4);
        tmp_23 = tmp_21 + tmp_22;
        out8 = tmp_23;
    }
}

control Proto(inout bit<8> out8);
package Top(Proto p);
Top(C()) main;
