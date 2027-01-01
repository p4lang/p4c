extern bit<8> readByte(inout bit<8> x);
struct tuple_0 {
    bit<8> f0;
    bit<8> f1;
}

struct tuple_1 {
    bit<8>  f0;
    tuple_0 f1;
}

struct tuple_2 {
    bit<8> f0;
    bit<8> f1;
}

parser P(inout bit<8> x, in tuple_1 expected) {
    @name("P.tmp") bit<8> tmp;
    @name("P.tmp_2") bit<8> tmp_2;
    state start {
        tmp = x;
        tmp_2 = readByte(x);
        transition select(tmp, tmp_2, x) {
            (8w0, 8w1, 8w2): matched;
            (8w3, default, default): accept;
            (8w5, expected.f1.f0, expected.f1.f1): matched;
            (expected.f0, expected.f1.f0, expected.f1.f1): matched;
            default: reject;
        }
    }
    state matched {
        x = 8w4;
        transition accept;
    }
}

parser Proto(inout bit<8> x, in tuple_1 expected);
package Top(Proto p);
Top(P()) main;
