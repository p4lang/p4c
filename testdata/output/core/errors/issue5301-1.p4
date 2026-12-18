typedef int<8> I8;
control C(inout bit<6> b, inout int<31> i);
package P(C c);
control CImpl(inout bit<6> b, inout int<31> i) {
    apply {
        i = (int<31>)32w2;
        b = (bit<6>)(I8)5;
        b = (bit<6>)(8s1 + 8s2);
        b = (bit<6>)32w2;
        b = (bit<6>)(int<6>)32s2;
    }
}

P(CImpl()) main;
