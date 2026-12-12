#include <core.p4>

bit<4> f(in bit<8> x) {
    return x[6+:4];
}
