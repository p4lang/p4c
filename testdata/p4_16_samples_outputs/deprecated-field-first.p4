#include <core.p4>

struct pair_t {
    @deprecated("use second")
    bit<8> first;
    bit<8> second;
}

control C();
control cc() {
    pair_t p;
    apply {
        p = (pair_t){first = 8w0,second = 8w0};
        p.second = p.first;
    }
}

package top(C c);
top(cc()) main;
