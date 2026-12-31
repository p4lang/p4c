extern bit<8> readByte(inout bit<8> x);
typedef tuple<bit<8>, tuple<bit<8>, bit<8>>> Key;
parser P(inout bit<8> x, in Key expected) {
    @name("P.tmp") bit<8> tmp;
    @name("P.tmp_0") tuple<bit<8>, bit<8>> tmp_0;
    @name("P.tmp_1") bit<8> tmp_1;
    @name("P.tmp_2") bit<8> tmp_2;
    @name("P.tmp_3") bit<8> tmp_3;
    state start {
        tmp = x;
        tmp_2 = readByte(x);
        tmp_1 = tmp_2;
        tmp_3 = x;
        tmp_0 = { tmp_1, tmp_3 };
        transition select(tmp, tmp_0) {
            (8w0, { 8w1, 8w2 }): matched;
            (8w3, default): accept;
            (8w5, expected[1]): matched;
            expected: matched;
            default: reject;
        }
    }
    state matched {
        x = 8w4;
        transition accept;
    }
}

parser Proto(inout bit<8> x, in Key expected);
package Top(Proto p);
Top(P()) main;
