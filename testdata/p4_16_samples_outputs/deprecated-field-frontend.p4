#include <core.p4>

struct pair_t {
    @deprecated("use second")
    bit<8> first;
    bit<8> second;
}

control C();
control cc() {
    apply {
    }
}

package top(C c);
top(cc()) main;
