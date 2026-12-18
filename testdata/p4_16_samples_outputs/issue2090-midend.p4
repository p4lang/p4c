#include <core.p4>

header Mpls_h {
    bit<20> label;
    bit<3>  tc;
    bit<1>  bos;
    bit<8>  ttl;
}

header Tcp_option_end_h {
    bit<8> kind;
}

header Tcp_option_nop_h {
    bit<8> kind;
}

header Tcp_option_ss_h {
    bit<8>  kind;
    bit<32> maxSegmentSize;
}

header Tcp_option_s_h {
    bit<8>  kind;
    bit<24> scale;
}

header Tcp_option_sack_h {
    bit<8>      kind;
    bit<8>      length;
    varbit<256> sack;
}

header_union Tcp_option_h {
    Tcp_option_end_h  end;
    Tcp_option_nop_h  nop;
    Tcp_option_ss_h   ss;
    Tcp_option_s_h    s;
    Tcp_option_sack_h sack;
}

struct Tcp_option_sack_top {
    int<8> kind;
    bit<8> length;
    bool   f;
    bit<7> padding;
}

parser Tcp_option_parser(packet_in b, out Tcp_option_h[10] vec) {
    @name("Tcp_option_parser.tmp_0") bit<8> tmp_0;
    bit<24> tmp_5;
    state stateOutOfBound {
        verify(false, error.StackOutOfBounds);
        transition reject;
    }
    state noMatch {
        verify(false, error.NoMatch);
        transition reject;
    }
    state parse_tcp_option_end {
        b.extract<Tcp_option_end_h>(vec[32w0].end);
        transition accept;
    }
    state parse_tcp_option_end1 {
        b.extract<Tcp_option_end_h>(vec[32w1].end);
        transition accept;
    }
    state parse_tcp_option_end2 {
        b.extract<Tcp_option_end_h>(vec[32w2].end);
        transition accept;
    }
    state parse_tcp_option_end3 {
        b.extract<Tcp_option_end_h>(vec[32w3].end);
        transition accept;
    }
    state parse_tcp_option_end4 {
        b.extract<Tcp_option_end_h>(vec[32w4].end);
        transition accept;
    }
    state parse_tcp_option_end5 {
        b.extract<Tcp_option_end_h>(vec[32w5].end);
        transition accept;
    }
    state parse_tcp_option_end6 {
        b.extract<Tcp_option_end_h>(vec[32w6].end);
        transition accept;
    }
    state parse_tcp_option_end7 {
        b.extract<Tcp_option_end_h>(vec[32w7].end);
        transition accept;
    }
    state parse_tcp_option_end8 {
        b.extract<Tcp_option_end_h>(vec[32w8].end);
        transition accept;
    }
    state parse_tcp_option_end9 {
        b.extract<Tcp_option_end_h>(vec[32w9].end);
        transition accept;
    }
    state parse_tcp_option_end10 {
        transition stateOutOfBound;
    }
    state parse_tcp_option_nop {
        b.extract<Tcp_option_nop_h>(vec[32w0].nop);
        transition start1;
    }
    state parse_tcp_option_nop1 {
        b.extract<Tcp_option_nop_h>(vec[32w1].nop);
        transition start2;
    }
    state parse_tcp_option_nop2 {
        b.extract<Tcp_option_nop_h>(vec[32w2].nop);
        transition start3;
    }
    state parse_tcp_option_nop3 {
        b.extract<Tcp_option_nop_h>(vec[32w3].nop);
        transition start4;
    }
    state parse_tcp_option_nop4 {
        b.extract<Tcp_option_nop_h>(vec[32w4].nop);
        transition start5;
    }
    state parse_tcp_option_nop5 {
        b.extract<Tcp_option_nop_h>(vec[32w5].nop);
        transition start6;
    }
    state parse_tcp_option_nop6 {
        b.extract<Tcp_option_nop_h>(vec[32w6].nop);
        transition start7;
    }
    state parse_tcp_option_nop7 {
        b.extract<Tcp_option_nop_h>(vec[32w7].nop);
        transition start8;
    }
    state parse_tcp_option_nop8 {
        b.extract<Tcp_option_nop_h>(vec[32w8].nop);
        transition start9;
    }
    state parse_tcp_option_nop9 {
        b.extract<Tcp_option_nop_h>(vec[32w9].nop);
        transition start10;
    }
    state parse_tcp_option_nop10 {
        transition stateOutOfBound;
    }
    state parse_tcp_option_s {
        b.extract<Tcp_option_s_h>(vec[32w0].s);
        transition start1;
    }
    state parse_tcp_option_s1 {
        b.extract<Tcp_option_s_h>(vec[32w1].s);
        transition start2;
    }
    state parse_tcp_option_s2 {
        b.extract<Tcp_option_s_h>(vec[32w2].s);
        transition start3;
    }
    state parse_tcp_option_s3 {
        b.extract<Tcp_option_s_h>(vec[32w3].s);
        transition start4;
    }
    state parse_tcp_option_s4 {
        b.extract<Tcp_option_s_h>(vec[32w4].s);
        transition start5;
    }
    state parse_tcp_option_s5 {
        b.extract<Tcp_option_s_h>(vec[32w5].s);
        transition start6;
    }
    state parse_tcp_option_s6 {
        b.extract<Tcp_option_s_h>(vec[32w6].s);
        transition start7;
    }
    state parse_tcp_option_s7 {
        b.extract<Tcp_option_s_h>(vec[32w7].s);
        transition start8;
    }
    state parse_tcp_option_s8 {
        b.extract<Tcp_option_s_h>(vec[32w8].s);
        transition start9;
    }
    state parse_tcp_option_s9 {
        b.extract<Tcp_option_s_h>(vec[32w9].s);
        transition start10;
    }
    state parse_tcp_option_s10 {
        transition stateOutOfBound;
    }
    state parse_tcp_option_sack {
        tmp_5 = b.lookahead<bit<24>>();
        b.extract<Tcp_option_sack_h>(vec[32w0].sack, (bit<32>)((tmp_5[15:8] << 3) + 8w240));
        transition start1;
    }
    state parse_tcp_option_sack1 {
        tmp_5 = b.lookahead<bit<24>>();
        b.extract<Tcp_option_sack_h>(vec[32w1].sack, (bit<32>)((tmp_5[15:8] << 3) + 8w240));
        transition start2;
    }
    state parse_tcp_option_sack2 {
        tmp_5 = b.lookahead<bit<24>>();
        b.extract<Tcp_option_sack_h>(vec[32w2].sack, (bit<32>)((tmp_5[15:8] << 3) + 8w240));
        transition start3;
    }
    state parse_tcp_option_sack3 {
        tmp_5 = b.lookahead<bit<24>>();
        b.extract<Tcp_option_sack_h>(vec[32w3].sack, (bit<32>)((tmp_5[15:8] << 3) + 8w240));
        transition start4;
    }
    state parse_tcp_option_sack4 {
        tmp_5 = b.lookahead<bit<24>>();
        b.extract<Tcp_option_sack_h>(vec[32w4].sack, (bit<32>)((tmp_5[15:8] << 3) + 8w240));
        transition start5;
    }
    state parse_tcp_option_sack5 {
        tmp_5 = b.lookahead<bit<24>>();
        b.extract<Tcp_option_sack_h>(vec[32w5].sack, (bit<32>)((tmp_5[15:8] << 3) + 8w240));
        transition start6;
    }
    state parse_tcp_option_sack6 {
        tmp_5 = b.lookahead<bit<24>>();
        b.extract<Tcp_option_sack_h>(vec[32w6].sack, (bit<32>)((tmp_5[15:8] << 3) + 8w240));
        transition start7;
    }
    state parse_tcp_option_sack7 {
        tmp_5 = b.lookahead<bit<24>>();
        b.extract<Tcp_option_sack_h>(vec[32w7].sack, (bit<32>)((tmp_5[15:8] << 3) + 8w240));
        transition start8;
    }
    state parse_tcp_option_sack8 {
        tmp_5 = b.lookahead<bit<24>>();
        b.extract<Tcp_option_sack_h>(vec[32w8].sack, (bit<32>)((tmp_5[15:8] << 3) + 8w240));
        transition start9;
    }
    state parse_tcp_option_sack9 {
        tmp_5 = b.lookahead<bit<24>>();
        b.extract<Tcp_option_sack_h>(vec[32w9].sack, (bit<32>)((tmp_5[15:8] << 3) + 8w240));
        transition start10;
    }
    state parse_tcp_option_sack10 {
        tmp_5 = b.lookahead<bit<24>>();
        transition stateOutOfBound;
    }
    state parse_tcp_option_ss {
        b.extract<Tcp_option_ss_h>(vec[32w0].ss);
        transition start1;
    }
    state parse_tcp_option_ss1 {
        b.extract<Tcp_option_ss_h>(vec[32w1].ss);
        transition start2;
    }
    state parse_tcp_option_ss2 {
        b.extract<Tcp_option_ss_h>(vec[32w2].ss);
        transition start3;
    }
    state parse_tcp_option_ss3 {
        b.extract<Tcp_option_ss_h>(vec[32w3].ss);
        transition start4;
    }
    state parse_tcp_option_ss4 {
        b.extract<Tcp_option_ss_h>(vec[32w4].ss);
        transition start5;
    }
    state parse_tcp_option_ss5 {
        b.extract<Tcp_option_ss_h>(vec[32w5].ss);
        transition start6;
    }
    state parse_tcp_option_ss6 {
        b.extract<Tcp_option_ss_h>(vec[32w6].ss);
        transition start7;
    }
    state parse_tcp_option_ss7 {
        b.extract<Tcp_option_ss_h>(vec[32w7].ss);
        transition start8;
    }
    state parse_tcp_option_ss8 {
        b.extract<Tcp_option_ss_h>(vec[32w8].ss);
        transition start9;
    }
    state parse_tcp_option_ss9 {
        b.extract<Tcp_option_ss_h>(vec[32w9].ss);
        transition start10;
    }
    state parse_tcp_option_ss10 {
        transition stateOutOfBound;
    }
    state start {
        tmp_0 = b.lookahead<bit<8>>();
        transition select(tmp_0) {
            8w0x0: parse_tcp_option_end;
            8w0x1: parse_tcp_option_nop;
            8w0x2: parse_tcp_option_ss;
            8w0x3: parse_tcp_option_s;
            8w0x5: parse_tcp_option_sack;
            default: noMatch;
        }
    }
    state start1 {
        tmp_0 = b.lookahead<bit<8>>();
        transition select(tmp_0) {
            8w0x0: parse_tcp_option_end1;
            8w0x1: parse_tcp_option_nop1;
            8w0x2: parse_tcp_option_ss1;
            8w0x3: parse_tcp_option_s1;
            8w0x5: parse_tcp_option_sack1;
            default: noMatch;
        }
    }
    state start2 {
        tmp_0 = b.lookahead<bit<8>>();
        transition select(tmp_0) {
            8w0x0: parse_tcp_option_end2;
            8w0x1: parse_tcp_option_nop2;
            8w0x2: parse_tcp_option_ss2;
            8w0x3: parse_tcp_option_s2;
            8w0x5: parse_tcp_option_sack2;
            default: noMatch;
        }
    }
    state start3 {
        tmp_0 = b.lookahead<bit<8>>();
        transition select(tmp_0) {
            8w0x0: parse_tcp_option_end3;
            8w0x1: parse_tcp_option_nop3;
            8w0x2: parse_tcp_option_ss3;
            8w0x3: parse_tcp_option_s3;
            8w0x5: parse_tcp_option_sack3;
            default: noMatch;
        }
    }
    state start4 {
        tmp_0 = b.lookahead<bit<8>>();
        transition select(tmp_0) {
            8w0x0: parse_tcp_option_end4;
            8w0x1: parse_tcp_option_nop4;
            8w0x2: parse_tcp_option_ss4;
            8w0x3: parse_tcp_option_s4;
            8w0x5: parse_tcp_option_sack4;
            default: noMatch;
        }
    }
    state start5 {
        tmp_0 = b.lookahead<bit<8>>();
        transition select(tmp_0) {
            8w0x0: parse_tcp_option_end5;
            8w0x1: parse_tcp_option_nop5;
            8w0x2: parse_tcp_option_ss5;
            8w0x3: parse_tcp_option_s5;
            8w0x5: parse_tcp_option_sack5;
            default: noMatch;
        }
    }
    state start6 {
        tmp_0 = b.lookahead<bit<8>>();
        transition select(tmp_0) {
            8w0x0: parse_tcp_option_end6;
            8w0x1: parse_tcp_option_nop6;
            8w0x2: parse_tcp_option_ss6;
            8w0x3: parse_tcp_option_s6;
            8w0x5: parse_tcp_option_sack6;
            default: noMatch;
        }
    }
    state start7 {
        tmp_0 = b.lookahead<bit<8>>();
        transition select(tmp_0) {
            8w0x0: parse_tcp_option_end7;
            8w0x1: parse_tcp_option_nop7;
            8w0x2: parse_tcp_option_ss7;
            8w0x3: parse_tcp_option_s7;
            8w0x5: parse_tcp_option_sack7;
            default: noMatch;
        }
    }
    state start8 {
        tmp_0 = b.lookahead<bit<8>>();
        transition select(tmp_0) {
            8w0x0: parse_tcp_option_end8;
            8w0x1: parse_tcp_option_nop8;
            8w0x2: parse_tcp_option_ss8;
            8w0x3: parse_tcp_option_s8;
            8w0x5: parse_tcp_option_sack8;
            default: noMatch;
        }
    }
    state start9 {
        tmp_0 = b.lookahead<bit<8>>();
        transition select(tmp_0) {
            8w0x0: parse_tcp_option_end9;
            8w0x1: parse_tcp_option_nop9;
            8w0x2: parse_tcp_option_ss9;
            8w0x3: parse_tcp_option_s9;
            8w0x5: parse_tcp_option_sack9;
            default: noMatch;
        }
    }
    state start10 {
        tmp_0 = b.lookahead<bit<8>>();
        transition select(tmp_0) {
            8w0x0: parse_tcp_option_end10;
            8w0x1: parse_tcp_option_nop10;
            8w0x2: parse_tcp_option_ss10;
            8w0x3: parse_tcp_option_s10;
            8w0x5: parse_tcp_option_sack10;
            default: noMatch;
        }
    }
}

parser pr<H>(packet_in b, out H h);
package top<H>(pr<H> p);
top<Tcp_option_h[10]>(Tcp_option_parser()) main;
