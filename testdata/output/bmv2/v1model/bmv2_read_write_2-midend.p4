#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header myhdr_t {
    bit<8> reg_idx_to_update;
    bit<8> value_to_add;
    bit<8> debug_last_reg_value_written;
}

header my_x {
    bit<8> x;
    bit<8> y;
    bit<8> z;
    bit<8> u;
    bit<8> u2;
}

struct Headers {
    myhdr_t myhdr;
    my_x    myx;
}

struct Meta {
}

struct S {
    bit<32> f;
    bit<32> g;
}

parser p(packet_in b, out Headers h, inout Meta m, inout standard_metadata_t sm) {
    state start {
        b.extract<myhdr_t>(h.myhdr);
        b.extract<my_x>(h.myx);
        transition accept;
    }
}

register<bit<8>>(32w256) r1;
control ingress(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    @hidden action bmv2_read_write_2l56() {
        r1.read(h.myx.z, 32w3);
        h.myx.u2 = h.myx.z;
    }
    @hidden action bmv2_read_write_2l51() {
        h.myx.y = 8w2;
        h.myx.u = 8w3;
        r1.write(32w2, 8w4);
        r1.read(h.myx.x, 32w2);
    }
    @hidden table tbl_bmv2_read_write_2l51 {
        actions = {
            bmv2_read_write_2l51();
        }
        const default_action = bmv2_read_write_2l51();
    }
    @hidden table tbl_bmv2_read_write_2l56 {
        actions = {
            bmv2_read_write_2l56();
        }
        const default_action = bmv2_read_write_2l56();
    }
    apply {
        tbl_bmv2_read_write_2l51.apply();
        if (h.myx.x == 8w4) {
            tbl_bmv2_read_write_2l56.apply();
        }
    }
}

control egress(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
    }
}

control deparser(packet_out b, in Headers h) {
    apply {
        b.emit<myhdr_t>(h.myhdr);
        b.emit<my_x>(h.myx);
    }
}

control vrfy(inout Headers h, inout Meta m) {
    apply {
    }
}

control update(inout Headers h, inout Meta m) {
    apply {
    }
}

V1Switch<Headers, Meta>(p(), vrfy(), ingress(), egress(), update(), deparser()) main;
