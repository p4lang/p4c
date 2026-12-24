header H {
    bit<32> x;
}

void __compound(inout H[4] hs, inout bit<32> i) {
    hs[i].x = hs[i].x + 32w1;
}
void __expression(inout H[4] hs, inout bit<32> i) {
    hs[i + 32w1].x = 32w1;
    i = 32w0;
    hs[i + 32w1].x = 32w2;
}
