header H {
    bit<32> x;
}

void __compound(inout H[4] hs, inout bit<32> i) {
    if (i == 32w0) {
        hs[32w0].x = hs[32w0].x + 32w1;
    } else if (i == 32w1) {
        hs[32w1].x = hs[32w1].x + 32w1;
    } else if (i == 32w2) {
        hs[32w2].x = hs[32w2].x + 32w1;
    } else if (i == 32w3) {
        hs[32w3].x = hs[32w3].x + 32w1;
    }
}
void __expression(inout H[4] hs, inout bit<32> i) {
    bit<32> hsiVar;
    hsiVar = i + 32w1;
    if (hsiVar == 32w0) {
        hs[32w0].x = 32w1;
    } else if (hsiVar == 32w1) {
        hs[32w1].x = 32w1;
    } else if (hsiVar == 32w2) {
        hs[32w2].x = 32w1;
    } else if (hsiVar == 32w3) {
        hs[32w3].x = 32w1;
    }
    i = 32w0;
    hs[32w1].x = 32w2;
}
