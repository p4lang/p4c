extern void f(in bit<32> data={ true, false });
control C();
package P(C c);
control MyC() {
    apply {
    }
}

P(MyC()) main;
