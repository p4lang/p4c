#include <core.p4>

@command_line("--loopsUnroll") header h1 {
    bit<8> a;
}

header h2 {
    bit<16> b;
}

struct headers_t {
    h1 hus0_x;
    h2 hus0_y;
    h1 hus1_x;
    h2 hus1_y;
    h1 hus2_x;
    h2 hus2_y;
    h1 hus3_x;
    h2 hus3_y;
}

control C(inout headers_t hdrs);
package top(C c);
control c(inout headers_t hdrs) {
    @hidden action issue5706_header_union_stack24() {
        h1 tmp;
        h2 tmp_0;
        h1 tmp_1;
        h2 tmp_2;
        h1 tmp_3;
        h2 tmp_4;
        h1 tmp_5;
        h2 tmp_6;
        h1 tmp_7;
        h2 tmp_8;
        tmp = hdrs.hus2_x;
        tmp_0 = hdrs.hus2_y;
        hdrs.hus3_x.setInvalid();
        hdrs.hus3_y.setInvalid();
        if (tmp.isValid()) {
            hdrs.hus3_x = tmp;
        }
        if (tmp_0.isValid()) {
            hdrs.hus3_y = tmp_0;
        }
        tmp_1 = hdrs.hus1_x;
        tmp_2 = hdrs.hus1_y;
        hdrs.hus2_x.setInvalid();
        hdrs.hus2_y.setInvalid();
        if (tmp_1.isValid()) {
            hdrs.hus2_x = tmp_1;
        }
        if (tmp_2.isValid()) {
            hdrs.hus2_y = tmp_2;
        }
        tmp_3 = hdrs.hus0_x;
        tmp_4 = hdrs.hus0_y;
        hdrs.hus1_x.setInvalid();
        hdrs.hus1_y.setInvalid();
        if (tmp_3.isValid()) {
            hdrs.hus1_x = tmp_3;
        }
        if (tmp_4.isValid()) {
            hdrs.hus1_y = tmp_4;
        }
        hdrs.hus0_x.setInvalid();
        hdrs.hus0_y.setInvalid();
        tmp_5 = hdrs.hus2_x;
        tmp_6 = hdrs.hus2_y;
        hdrs.hus0_x.setInvalid();
        hdrs.hus0_y.setInvalid();
        if (tmp_5.isValid()) {
            hdrs.hus0_x = tmp_5;
        }
        if (tmp_6.isValid()) {
            hdrs.hus0_y = tmp_6;
        }
        tmp_7 = hdrs.hus3_x;
        tmp_8 = hdrs.hus3_y;
        hdrs.hus1_x.setInvalid();
        hdrs.hus1_y.setInvalid();
        if (tmp_7.isValid()) {
            hdrs.hus1_x = tmp_7;
        }
        if (tmp_8.isValid()) {
            hdrs.hus1_y = tmp_8;
        }
        hdrs.hus2_x.setInvalid();
        hdrs.hus2_y.setInvalid();
        hdrs.hus3_x.setInvalid();
        hdrs.hus3_y.setInvalid();
    }
    @hidden table tbl_issue5706_header_union_stack24 {
        actions = {
            issue5706_header_union_stack24();
        }
        const default_action = issue5706_header_union_stack24();
    }
    apply {
        tbl_issue5706_header_union_stack24.apply();
    }
}

top(c()) main;
