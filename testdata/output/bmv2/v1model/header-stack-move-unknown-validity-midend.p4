#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header H {
    bit<8> x;
}

header Result {
    bit<8> push_unknown;
    bit<8> push_vacated;
    bit<8> push_valid;
    bit<8> pop_unknown;
    bit<8> pop_vacated;
    bit<8> pop_valid;
}

struct Headers {
    Result r;
    H[3]   a;
    H[3]   b;
}

struct Meta {
}

parser P(packet_in p, out Headers h, inout Meta m, inout standard_metadata_t sm) {
    state start {
        p.extract<Result>(h.r);
        transition accept;
    }
}

control I(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    @name("I.tmp") bit<8> tmp;
    @name("I.tmp_0") bit<8> tmp_0;
    @name("I.tmp_1") bit<8> tmp_1;
    @name("I.tmp_2") bit<8> tmp_2;
    @name("I.tmp_3") bit<8> tmp_3;
    @name("I.tmp_4") bit<8> tmp_4;
    @hidden action headerstackmoveunknownvalidity29() {
        h.a[0].setValid();
    }
    @hidden action headerstackmoveunknownvalidity33() {
        tmp = 8w1;
    }
    @hidden action headerstackmoveunknownvalidity33_0() {
        tmp = 8w2;
    }
    @hidden action headerstackmoveunknownvalidity30() {
        h.a[1].setValid();
        h.a[1].x = 8w7;
        h.a.push_front(1);
    }
    @hidden action headerstackmoveunknownvalidity34() {
        tmp_0 = 8w1;
    }
    @hidden action headerstackmoveunknownvalidity34_0() {
        tmp_0 = 8w2;
    }
    @hidden action headerstackmoveunknownvalidity33_1() {
        h.r.push_vacated = tmp;
    }
    @hidden action headerstackmoveunknownvalidity35() {
        tmp_1 = h.a[2].x;
    }
    @hidden action headerstackmoveunknownvalidity35_0() {
        tmp_1 = 8w2;
    }
    @hidden action headerstackmoveunknownvalidity34_1() {
        h.r.push_unknown = tmp_0;
    }
    @hidden action headerstackmoveunknownvalidity37() {
        h.b[2].setValid();
    }
    @hidden action headerstackmoveunknownvalidity35_1() {
        h.r.push_valid = tmp_1;
    }
    @hidden action headerstackmoveunknownvalidity41() {
        tmp_2 = h.b[0].x;
    }
    @hidden action headerstackmoveunknownvalidity41_0() {
        tmp_2 = 8w2;
    }
    @hidden action headerstackmoveunknownvalidity38() {
        h.b[1].setValid();
        h.b[1].x = 8w7;
        h.b.pop_front(1);
    }
    @hidden action headerstackmoveunknownvalidity42() {
        tmp_3 = 8w1;
    }
    @hidden action headerstackmoveunknownvalidity42_0() {
        tmp_3 = 8w2;
    }
    @hidden action headerstackmoveunknownvalidity41_1() {
        h.r.pop_valid = tmp_2;
    }
    @hidden action headerstackmoveunknownvalidity43() {
        tmp_4 = 8w1;
    }
    @hidden action headerstackmoveunknownvalidity43_0() {
        tmp_4 = 8w2;
    }
    @hidden action headerstackmoveunknownvalidity42_1() {
        h.r.pop_unknown = tmp_3;
    }
    @hidden action headerstackmoveunknownvalidity43_1() {
        h.r.pop_vacated = tmp_4;
        sm.egress_spec = 9w0;
    }
    @hidden table tbl_headerstackmoveunknownvalidity29 {
        actions = {
            headerstackmoveunknownvalidity29();
        }
        const default_action = headerstackmoveunknownvalidity29();
    }
    @hidden table tbl_headerstackmoveunknownvalidity30 {
        actions = {
            headerstackmoveunknownvalidity30();
        }
        const default_action = headerstackmoveunknownvalidity30();
    }
    @hidden table tbl_headerstackmoveunknownvalidity33 {
        actions = {
            headerstackmoveunknownvalidity33();
        }
        const default_action = headerstackmoveunknownvalidity33();
    }
    @hidden table tbl_headerstackmoveunknownvalidity33_0 {
        actions = {
            headerstackmoveunknownvalidity33_0();
        }
        const default_action = headerstackmoveunknownvalidity33_0();
    }
    @hidden table tbl_headerstackmoveunknownvalidity33_1 {
        actions = {
            headerstackmoveunknownvalidity33_1();
        }
        const default_action = headerstackmoveunknownvalidity33_1();
    }
    @hidden table tbl_headerstackmoveunknownvalidity34 {
        actions = {
            headerstackmoveunknownvalidity34();
        }
        const default_action = headerstackmoveunknownvalidity34();
    }
    @hidden table tbl_headerstackmoveunknownvalidity34_0 {
        actions = {
            headerstackmoveunknownvalidity34_0();
        }
        const default_action = headerstackmoveunknownvalidity34_0();
    }
    @hidden table tbl_headerstackmoveunknownvalidity34_1 {
        actions = {
            headerstackmoveunknownvalidity34_1();
        }
        const default_action = headerstackmoveunknownvalidity34_1();
    }
    @hidden table tbl_headerstackmoveunknownvalidity35 {
        actions = {
            headerstackmoveunknownvalidity35();
        }
        const default_action = headerstackmoveunknownvalidity35();
    }
    @hidden table tbl_headerstackmoveunknownvalidity35_0 {
        actions = {
            headerstackmoveunknownvalidity35_0();
        }
        const default_action = headerstackmoveunknownvalidity35_0();
    }
    @hidden table tbl_headerstackmoveunknownvalidity35_1 {
        actions = {
            headerstackmoveunknownvalidity35_1();
        }
        const default_action = headerstackmoveunknownvalidity35_1();
    }
    @hidden table tbl_headerstackmoveunknownvalidity37 {
        actions = {
            headerstackmoveunknownvalidity37();
        }
        const default_action = headerstackmoveunknownvalidity37();
    }
    @hidden table tbl_headerstackmoveunknownvalidity38 {
        actions = {
            headerstackmoveunknownvalidity38();
        }
        const default_action = headerstackmoveunknownvalidity38();
    }
    @hidden table tbl_headerstackmoveunknownvalidity41 {
        actions = {
            headerstackmoveunknownvalidity41();
        }
        const default_action = headerstackmoveunknownvalidity41();
    }
    @hidden table tbl_headerstackmoveunknownvalidity41_0 {
        actions = {
            headerstackmoveunknownvalidity41_0();
        }
        const default_action = headerstackmoveunknownvalidity41_0();
    }
    @hidden table tbl_headerstackmoveunknownvalidity41_1 {
        actions = {
            headerstackmoveunknownvalidity41_1();
        }
        const default_action = headerstackmoveunknownvalidity41_1();
    }
    @hidden table tbl_headerstackmoveunknownvalidity42 {
        actions = {
            headerstackmoveunknownvalidity42();
        }
        const default_action = headerstackmoveunknownvalidity42();
    }
    @hidden table tbl_headerstackmoveunknownvalidity42_0 {
        actions = {
            headerstackmoveunknownvalidity42_0();
        }
        const default_action = headerstackmoveunknownvalidity42_0();
    }
    @hidden table tbl_headerstackmoveunknownvalidity42_1 {
        actions = {
            headerstackmoveunknownvalidity42_1();
        }
        const default_action = headerstackmoveunknownvalidity42_1();
    }
    @hidden table tbl_headerstackmoveunknownvalidity43 {
        actions = {
            headerstackmoveunknownvalidity43();
        }
        const default_action = headerstackmoveunknownvalidity43();
    }
    @hidden table tbl_headerstackmoveunknownvalidity43_0 {
        actions = {
            headerstackmoveunknownvalidity43_0();
        }
        const default_action = headerstackmoveunknownvalidity43_0();
    }
    @hidden table tbl_headerstackmoveunknownvalidity43_1 {
        actions = {
            headerstackmoveunknownvalidity43_1();
        }
        const default_action = headerstackmoveunknownvalidity43_1();
    }
    apply {
        if (h.a[0].x == 8w0) {
            tbl_headerstackmoveunknownvalidity29.apply();
        }
        tbl_headerstackmoveunknownvalidity30.apply();
        if (h.a[0].isValid()) {
            tbl_headerstackmoveunknownvalidity33.apply();
        } else {
            tbl_headerstackmoveunknownvalidity33_0.apply();
        }
        tbl_headerstackmoveunknownvalidity33_1.apply();
        if (h.a[1].isValid()) {
            tbl_headerstackmoveunknownvalidity34.apply();
        } else {
            tbl_headerstackmoveunknownvalidity34_0.apply();
        }
        tbl_headerstackmoveunknownvalidity34_1.apply();
        if (h.a[2].isValid()) {
            tbl_headerstackmoveunknownvalidity35.apply();
        } else {
            tbl_headerstackmoveunknownvalidity35_0.apply();
        }
        tbl_headerstackmoveunknownvalidity35_1.apply();
        if (h.b[2].x == 8w0) {
            tbl_headerstackmoveunknownvalidity37.apply();
        }
        tbl_headerstackmoveunknownvalidity38.apply();
        if (h.b[0].isValid()) {
            tbl_headerstackmoveunknownvalidity41.apply();
        } else {
            tbl_headerstackmoveunknownvalidity41_0.apply();
        }
        tbl_headerstackmoveunknownvalidity41_1.apply();
        if (h.b[1].isValid()) {
            tbl_headerstackmoveunknownvalidity42.apply();
        } else {
            tbl_headerstackmoveunknownvalidity42_0.apply();
        }
        tbl_headerstackmoveunknownvalidity42_1.apply();
        if (h.b[2].isValid()) {
            tbl_headerstackmoveunknownvalidity43.apply();
        } else {
            tbl_headerstackmoveunknownvalidity43_0.apply();
        }
        tbl_headerstackmoveunknownvalidity43_1.apply();
    }
}

control E(inout Headers h, inout Meta m, inout standard_metadata_t sm) {
    apply {
    }
}

control V(inout Headers h, inout Meta m) {
    apply {
    }
}

control U(inout Headers h, inout Meta m) {
    apply {
    }
}

control D(packet_out p, in Headers h) {
    apply {
        p.emit<Result>(h.r);
    }
}

V1Switch<Headers, Meta>(P(), V(), I(), E(), U(), D()) main;
