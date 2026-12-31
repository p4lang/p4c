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
    bit<8> push_invalid;
    bit<8> pop_unknown;
    bit<8> pop_vacated;
    bit<8> pop_valid;
    bit<8> pop_invalid;
}

struct Headers {
    Result r;
    H[4]   a;
    H[4]   b;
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
    @name("I.tmp_5") bit<8> tmp_5;
    @name("I.tmp_6") bit<8> tmp_6;
    @hidden action headerstackmoveunknownvalidity32() {
        h.a[0].setValid();
    }
    @hidden action headerstackmoveunknownvalidity39() {
        tmp = 8w1;
    }
    @hidden action headerstackmoveunknownvalidity39_0() {
        tmp = 8w2;
    }
    @hidden action headerstackmoveunknownvalidity33() {
        h.a[1].setValid();
        h.a[1].x = 8w7;
        h.a[3].setValid();
        h.a[3].x = 8w9;
        h.a.push_front(1);
    }
    @hidden action headerstackmoveunknownvalidity40() {
        tmp_0 = 8w1;
    }
    @hidden action headerstackmoveunknownvalidity40_0() {
        tmp_0 = 8w2;
    }
    @hidden action headerstackmoveunknownvalidity39_1() {
        h.r.push_vacated = tmp;
    }
    @hidden action headerstackmoveunknownvalidity41() {
        tmp_1 = h.a[2].x;
    }
    @hidden action headerstackmoveunknownvalidity41_0() {
        tmp_1 = 8w2;
    }
    @hidden action headerstackmoveunknownvalidity40_1() {
        h.r.push_unknown = tmp_0;
    }
    @hidden action headerstackmoveunknownvalidity42() {
        tmp_2 = 8w1;
    }
    @hidden action headerstackmoveunknownvalidity42_0() {
        tmp_2 = 8w2;
    }
    @hidden action headerstackmoveunknownvalidity41_1() {
        h.r.push_valid = tmp_1;
    }
    @hidden action headerstackmoveunknownvalidity44() {
        h.b[3].setValid();
    }
    @hidden action headerstackmoveunknownvalidity42_1() {
        h.r.push_invalid = tmp_2;
    }
    @hidden action headerstackmoveunknownvalidity51() {
        tmp_3 = 8w1;
    }
    @hidden action headerstackmoveunknownvalidity51_0() {
        tmp_3 = 8w2;
    }
    @hidden action headerstackmoveunknownvalidity45() {
        h.b[2].setValid();
        h.b[2].x = 8w7;
        h.b[0].setValid();
        h.b[0].x = 8w9;
        h.b.pop_front(1);
    }
    @hidden action headerstackmoveunknownvalidity52() {
        tmp_4 = h.b[1].x;
    }
    @hidden action headerstackmoveunknownvalidity52_0() {
        tmp_4 = 8w2;
    }
    @hidden action headerstackmoveunknownvalidity51_1() {
        h.r.pop_invalid = tmp_3;
    }
    @hidden action headerstackmoveunknownvalidity53() {
        tmp_5 = 8w1;
    }
    @hidden action headerstackmoveunknownvalidity53_0() {
        tmp_5 = 8w2;
    }
    @hidden action headerstackmoveunknownvalidity52_1() {
        h.r.pop_valid = tmp_4;
    }
    @hidden action headerstackmoveunknownvalidity54() {
        tmp_6 = 8w1;
    }
    @hidden action headerstackmoveunknownvalidity54_0() {
        tmp_6 = 8w2;
    }
    @hidden action headerstackmoveunknownvalidity53_1() {
        h.r.pop_unknown = tmp_5;
    }
    @hidden action headerstackmoveunknownvalidity54_1() {
        h.r.pop_vacated = tmp_6;
        sm.egress_spec = 9w0;
    }
    @hidden table tbl_headerstackmoveunknownvalidity32 {
        actions = {
            headerstackmoveunknownvalidity32();
        }
        const default_action = headerstackmoveunknownvalidity32();
    }
    @hidden table tbl_headerstackmoveunknownvalidity33 {
        actions = {
            headerstackmoveunknownvalidity33();
        }
        const default_action = headerstackmoveunknownvalidity33();
    }
    @hidden table tbl_headerstackmoveunknownvalidity39 {
        actions = {
            headerstackmoveunknownvalidity39();
        }
        const default_action = headerstackmoveunknownvalidity39();
    }
    @hidden table tbl_headerstackmoveunknownvalidity39_0 {
        actions = {
            headerstackmoveunknownvalidity39_0();
        }
        const default_action = headerstackmoveunknownvalidity39_0();
    }
    @hidden table tbl_headerstackmoveunknownvalidity39_1 {
        actions = {
            headerstackmoveunknownvalidity39_1();
        }
        const default_action = headerstackmoveunknownvalidity39_1();
    }
    @hidden table tbl_headerstackmoveunknownvalidity40 {
        actions = {
            headerstackmoveunknownvalidity40();
        }
        const default_action = headerstackmoveunknownvalidity40();
    }
    @hidden table tbl_headerstackmoveunknownvalidity40_0 {
        actions = {
            headerstackmoveunknownvalidity40_0();
        }
        const default_action = headerstackmoveunknownvalidity40_0();
    }
    @hidden table tbl_headerstackmoveunknownvalidity40_1 {
        actions = {
            headerstackmoveunknownvalidity40_1();
        }
        const default_action = headerstackmoveunknownvalidity40_1();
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
    @hidden table tbl_headerstackmoveunknownvalidity44 {
        actions = {
            headerstackmoveunknownvalidity44();
        }
        const default_action = headerstackmoveunknownvalidity44();
    }
    @hidden table tbl_headerstackmoveunknownvalidity45 {
        actions = {
            headerstackmoveunknownvalidity45();
        }
        const default_action = headerstackmoveunknownvalidity45();
    }
    @hidden table tbl_headerstackmoveunknownvalidity51 {
        actions = {
            headerstackmoveunknownvalidity51();
        }
        const default_action = headerstackmoveunknownvalidity51();
    }
    @hidden table tbl_headerstackmoveunknownvalidity51_0 {
        actions = {
            headerstackmoveunknownvalidity51_0();
        }
        const default_action = headerstackmoveunknownvalidity51_0();
    }
    @hidden table tbl_headerstackmoveunknownvalidity51_1 {
        actions = {
            headerstackmoveunknownvalidity51_1();
        }
        const default_action = headerstackmoveunknownvalidity51_1();
    }
    @hidden table tbl_headerstackmoveunknownvalidity52 {
        actions = {
            headerstackmoveunknownvalidity52();
        }
        const default_action = headerstackmoveunknownvalidity52();
    }
    @hidden table tbl_headerstackmoveunknownvalidity52_0 {
        actions = {
            headerstackmoveunknownvalidity52_0();
        }
        const default_action = headerstackmoveunknownvalidity52_0();
    }
    @hidden table tbl_headerstackmoveunknownvalidity52_1 {
        actions = {
            headerstackmoveunknownvalidity52_1();
        }
        const default_action = headerstackmoveunknownvalidity52_1();
    }
    @hidden table tbl_headerstackmoveunknownvalidity53 {
        actions = {
            headerstackmoveunknownvalidity53();
        }
        const default_action = headerstackmoveunknownvalidity53();
    }
    @hidden table tbl_headerstackmoveunknownvalidity53_0 {
        actions = {
            headerstackmoveunknownvalidity53_0();
        }
        const default_action = headerstackmoveunknownvalidity53_0();
    }
    @hidden table tbl_headerstackmoveunknownvalidity53_1 {
        actions = {
            headerstackmoveunknownvalidity53_1();
        }
        const default_action = headerstackmoveunknownvalidity53_1();
    }
    @hidden table tbl_headerstackmoveunknownvalidity54 {
        actions = {
            headerstackmoveunknownvalidity54();
        }
        const default_action = headerstackmoveunknownvalidity54();
    }
    @hidden table tbl_headerstackmoveunknownvalidity54_0 {
        actions = {
            headerstackmoveunknownvalidity54_0();
        }
        const default_action = headerstackmoveunknownvalidity54_0();
    }
    @hidden table tbl_headerstackmoveunknownvalidity54_1 {
        actions = {
            headerstackmoveunknownvalidity54_1();
        }
        const default_action = headerstackmoveunknownvalidity54_1();
    }
    apply {
        if (h.a[0].x == 8w0) {
            tbl_headerstackmoveunknownvalidity32.apply();
        }
        tbl_headerstackmoveunknownvalidity33.apply();
        if (h.a[0].isValid()) {
            tbl_headerstackmoveunknownvalidity39.apply();
        } else {
            tbl_headerstackmoveunknownvalidity39_0.apply();
        }
        tbl_headerstackmoveunknownvalidity39_1.apply();
        if (h.a[1].isValid()) {
            tbl_headerstackmoveunknownvalidity40.apply();
        } else {
            tbl_headerstackmoveunknownvalidity40_0.apply();
        }
        tbl_headerstackmoveunknownvalidity40_1.apply();
        if (h.a[2].isValid()) {
            tbl_headerstackmoveunknownvalidity41.apply();
        } else {
            tbl_headerstackmoveunknownvalidity41_0.apply();
        }
        tbl_headerstackmoveunknownvalidity41_1.apply();
        if (h.a[3].isValid()) {
            tbl_headerstackmoveunknownvalidity42.apply();
        } else {
            tbl_headerstackmoveunknownvalidity42_0.apply();
        }
        tbl_headerstackmoveunknownvalidity42_1.apply();
        if (h.b[3].x != 8w0) {
            tbl_headerstackmoveunknownvalidity44.apply();
        }
        tbl_headerstackmoveunknownvalidity45.apply();
        if (h.b[0].isValid()) {
            tbl_headerstackmoveunknownvalidity51.apply();
        } else {
            tbl_headerstackmoveunknownvalidity51_0.apply();
        }
        tbl_headerstackmoveunknownvalidity51_1.apply();
        if (h.b[1].isValid()) {
            tbl_headerstackmoveunknownvalidity52.apply();
        } else {
            tbl_headerstackmoveunknownvalidity52_0.apply();
        }
        tbl_headerstackmoveunknownvalidity52_1.apply();
        if (h.b[2].isValid()) {
            tbl_headerstackmoveunknownvalidity53.apply();
        } else {
            tbl_headerstackmoveunknownvalidity53_0.apply();
        }
        tbl_headerstackmoveunknownvalidity53_1.apply();
        if (h.b[3].isValid()) {
            tbl_headerstackmoveunknownvalidity54.apply();
        } else {
            tbl_headerstackmoveunknownvalidity54_0.apply();
        }
        tbl_headerstackmoveunknownvalidity54_1.apply();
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
