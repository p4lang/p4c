const bit<32> two = 32w2;
const bit<6> twofour = (bit<6>)(bit<0>)(int<32>)two;
control C(inout bit<6> b);
package P(C c);
control CImpl(inout bit<6> b) {
    apply {
        b = twofour;
    }
}

P(CImpl()) main;
