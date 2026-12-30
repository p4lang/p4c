#include <core.p4>

error {
    BadHeaderType
}
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header h1_t {
    bit<8> hdr_type;
    bit<8> op1;
    bit<8> op2;
    bit<8> op3;
    bit<8> h2_valid_bits;
    bit<8> next_hdr_type;
}

header h2_t {
    bit<8> hdr_type;
    bit<8> f1;
    bit<8> f2;
    bit<8> next_hdr_type;
}

header h3_t {
    bit<8> hdr_type;
    bit<8> data;
}

struct headers {
    h1_t    h1;
    h2_t[5] h2;
    h3_t    h3;
}

struct metadata {
}

parser parserI(packet_in pkt, out headers hdr, inout metadata meta, inout standard_metadata_t stdmeta) {
    state start {
        pkt.extract<h1_t>(hdr.h1);
        verify(hdr.h1.hdr_type == 8w1, error.BadHeaderType);
        transition select(hdr.h1.next_hdr_type) {
            8w2: parse_h2;
            8w3: parse_h3;
            default: accept;
        }
    }
    state parse_h2 {
        pkt.extract<h2_t>(hdr.h2.next);
        verify(hdr.h2.last.hdr_type == 8w2, error.BadHeaderType);
        transition select(hdr.h2.last.next_hdr_type) {
            8w2: parse_h2;
            8w3: parse_h3;
            default: accept;
        }
    }
    state parse_h3 {
        pkt.extract<h3_t>(hdr.h3);
        verify(hdr.h3.hdr_type == 8w3, error.BadHeaderType);
        transition accept;
    }
}

control cIngress(inout headers hdr, inout metadata meta, inout standard_metadata_t stdmeta) {
    h2_t[5] hdr_0_h2;
    @hidden action headerstackops85() {
        hdr_0_h2.push_front(1);
    }
    @hidden action headerstackops87() {
        hdr_0_h2.push_front(2);
    }
    @hidden action headerstackops89() {
        hdr_0_h2.push_front(3);
    }
    @hidden action headerstackops91() {
        hdr_0_h2.push_front(4);
    }
    @hidden action headerstackops93() {
        hdr_0_h2.push_front(5);
    }
    @hidden action headerstackops95() {
        hdr_0_h2.push_front(6);
    }
    @hidden action headerstackops100() {
        hdr_0_h2.pop_front(1);
    }
    @hidden action headerstackops102() {
        hdr_0_h2.pop_front(2);
    }
    @hidden action headerstackops104() {
        hdr_0_h2.pop_front(3);
    }
    @hidden action headerstackops106() {
        hdr_0_h2.pop_front(4);
    }
    @hidden action headerstackops108() {
        hdr_0_h2.pop_front(5);
    }
    @hidden action headerstackops110() {
        hdr_0_h2.pop_front(6);
    }
    @hidden action headerstackops115() {
        hdr_0_h2[0].setValid();
        hdr_0_h2[0].hdr_type = 8w2;
        hdr_0_h2[0].f1 = 8w0xa0;
        hdr_0_h2[0].f2 = 8w0xa;
        hdr_0_h2[0].next_hdr_type = 8w9;
    }
    @hidden action headerstackops121() {
        hdr_0_h2[1].setValid();
        hdr_0_h2[1].hdr_type = 8w2;
        hdr_0_h2[1].f1 = 8w0xa1;
        hdr_0_h2[1].f2 = 8w0x1a;
        hdr_0_h2[1].next_hdr_type = 8w9;
    }
    @hidden action headerstackops127() {
        hdr_0_h2[2].setValid();
        hdr_0_h2[2].hdr_type = 8w2;
        hdr_0_h2[2].f1 = 8w0xa2;
        hdr_0_h2[2].f2 = 8w0x2a;
        hdr_0_h2[2].next_hdr_type = 8w9;
    }
    @hidden action headerstackops133() {
        hdr_0_h2[3].setValid();
        hdr_0_h2[3].hdr_type = 8w2;
        hdr_0_h2[3].f1 = 8w0xa3;
        hdr_0_h2[3].f2 = 8w0x3a;
        hdr_0_h2[3].next_hdr_type = 8w9;
    }
    @hidden action headerstackops139() {
        hdr_0_h2[4].setValid();
        hdr_0_h2[4].hdr_type = 8w2;
        hdr_0_h2[4].f1 = 8w0xa4;
        hdr_0_h2[4].f2 = 8w0x4a;
        hdr_0_h2[4].next_hdr_type = 8w9;
    }
    @hidden action headerstackops148() {
        hdr_0_h2[0].setInvalid();
    }
    @hidden action headerstackops150() {
        hdr_0_h2[1].setInvalid();
    }
    @hidden action headerstackops152() {
        hdr_0_h2[2].setInvalid();
    }
    @hidden action headerstackops154() {
        hdr_0_h2[3].setInvalid();
    }
    @hidden action headerstackops156() {
        hdr_0_h2[4].setInvalid();
    }
    @hidden action headerstackops168() {
        hdr_0_h2[0] = hdr.h2[0];
        hdr_0_h2[1] = hdr.h2[1];
        hdr_0_h2[2] = hdr.h2[2];
        hdr_0_h2[3] = hdr.h2[3];
        hdr_0_h2[4] = hdr.h2[4];
    }
    @hidden action headerstackops85_0() {
        hdr_0_h2.push_front(1);
    }
    @hidden action headerstackops87_0() {
        hdr_0_h2.push_front(2);
    }
    @hidden action headerstackops89_0() {
        hdr_0_h2.push_front(3);
    }
    @hidden action headerstackops91_0() {
        hdr_0_h2.push_front(4);
    }
    @hidden action headerstackops93_0() {
        hdr_0_h2.push_front(5);
    }
    @hidden action headerstackops95_0() {
        hdr_0_h2.push_front(6);
    }
    @hidden action headerstackops100_0() {
        hdr_0_h2.pop_front(1);
    }
    @hidden action headerstackops102_0() {
        hdr_0_h2.pop_front(2);
    }
    @hidden action headerstackops104_0() {
        hdr_0_h2.pop_front(3);
    }
    @hidden action headerstackops106_0() {
        hdr_0_h2.pop_front(4);
    }
    @hidden action headerstackops108_0() {
        hdr_0_h2.pop_front(5);
    }
    @hidden action headerstackops110_0() {
        hdr_0_h2.pop_front(6);
    }
    @hidden action headerstackops115_0() {
        hdr_0_h2[0].setValid();
        hdr_0_h2[0].hdr_type = 8w2;
        hdr_0_h2[0].f1 = 8w0xa0;
        hdr_0_h2[0].f2 = 8w0xa;
        hdr_0_h2[0].next_hdr_type = 8w9;
    }
    @hidden action headerstackops121_0() {
        hdr_0_h2[1].setValid();
        hdr_0_h2[1].hdr_type = 8w2;
        hdr_0_h2[1].f1 = 8w0xa1;
        hdr_0_h2[1].f2 = 8w0x1a;
        hdr_0_h2[1].next_hdr_type = 8w9;
    }
    @hidden action headerstackops127_0() {
        hdr_0_h2[2].setValid();
        hdr_0_h2[2].hdr_type = 8w2;
        hdr_0_h2[2].f1 = 8w0xa2;
        hdr_0_h2[2].f2 = 8w0x2a;
        hdr_0_h2[2].next_hdr_type = 8w9;
    }
    @hidden action headerstackops133_0() {
        hdr_0_h2[3].setValid();
        hdr_0_h2[3].hdr_type = 8w2;
        hdr_0_h2[3].f1 = 8w0xa3;
        hdr_0_h2[3].f2 = 8w0x3a;
        hdr_0_h2[3].next_hdr_type = 8w9;
    }
    @hidden action headerstackops139_0() {
        hdr_0_h2[4].setValid();
        hdr_0_h2[4].hdr_type = 8w2;
        hdr_0_h2[4].f1 = 8w0xa4;
        hdr_0_h2[4].f2 = 8w0x4a;
        hdr_0_h2[4].next_hdr_type = 8w9;
    }
    @hidden action headerstackops148_0() {
        hdr_0_h2[0].setInvalid();
    }
    @hidden action headerstackops150_0() {
        hdr_0_h2[1].setInvalid();
    }
    @hidden action headerstackops152_0() {
        hdr_0_h2[2].setInvalid();
    }
    @hidden action headerstackops154_0() {
        hdr_0_h2[3].setInvalid();
    }
    @hidden action headerstackops156_0() {
        hdr_0_h2[4].setInvalid();
    }
    @hidden action headerstackops168_0() {
        hdr.h2[0] = hdr_0_h2[0];
        hdr.h2[1] = hdr_0_h2[1];
        hdr.h2[2] = hdr_0_h2[2];
        hdr.h2[3] = hdr_0_h2[3];
        hdr.h2[4] = hdr_0_h2[4];
    }
    @hidden action headerstackops85_1() {
        hdr_0_h2.push_front(1);
    }
    @hidden action headerstackops87_1() {
        hdr_0_h2.push_front(2);
    }
    @hidden action headerstackops89_1() {
        hdr_0_h2.push_front(3);
    }
    @hidden action headerstackops91_1() {
        hdr_0_h2.push_front(4);
    }
    @hidden action headerstackops93_1() {
        hdr_0_h2.push_front(5);
    }
    @hidden action headerstackops95_1() {
        hdr_0_h2.push_front(6);
    }
    @hidden action headerstackops100_1() {
        hdr_0_h2.pop_front(1);
    }
    @hidden action headerstackops102_1() {
        hdr_0_h2.pop_front(2);
    }
    @hidden action headerstackops104_1() {
        hdr_0_h2.pop_front(3);
    }
    @hidden action headerstackops106_1() {
        hdr_0_h2.pop_front(4);
    }
    @hidden action headerstackops108_1() {
        hdr_0_h2.pop_front(5);
    }
    @hidden action headerstackops110_1() {
        hdr_0_h2.pop_front(6);
    }
    @hidden action headerstackops115_1() {
        hdr_0_h2[0].setValid();
        hdr_0_h2[0].hdr_type = 8w2;
        hdr_0_h2[0].f1 = 8w0xa0;
        hdr_0_h2[0].f2 = 8w0xa;
        hdr_0_h2[0].next_hdr_type = 8w9;
    }
    @hidden action headerstackops121_1() {
        hdr_0_h2[1].setValid();
        hdr_0_h2[1].hdr_type = 8w2;
        hdr_0_h2[1].f1 = 8w0xa1;
        hdr_0_h2[1].f2 = 8w0x1a;
        hdr_0_h2[1].next_hdr_type = 8w9;
    }
    @hidden action headerstackops127_1() {
        hdr_0_h2[2].setValid();
        hdr_0_h2[2].hdr_type = 8w2;
        hdr_0_h2[2].f1 = 8w0xa2;
        hdr_0_h2[2].f2 = 8w0x2a;
        hdr_0_h2[2].next_hdr_type = 8w9;
    }
    @hidden action headerstackops133_1() {
        hdr_0_h2[3].setValid();
        hdr_0_h2[3].hdr_type = 8w2;
        hdr_0_h2[3].f1 = 8w0xa3;
        hdr_0_h2[3].f2 = 8w0x3a;
        hdr_0_h2[3].next_hdr_type = 8w9;
    }
    @hidden action headerstackops139_1() {
        hdr_0_h2[4].setValid();
        hdr_0_h2[4].hdr_type = 8w2;
        hdr_0_h2[4].f1 = 8w0xa4;
        hdr_0_h2[4].f2 = 8w0x4a;
        hdr_0_h2[4].next_hdr_type = 8w9;
    }
    @hidden action headerstackops148_1() {
        hdr_0_h2[0].setInvalid();
    }
    @hidden action headerstackops150_1() {
        hdr_0_h2[1].setInvalid();
    }
    @hidden action headerstackops152_1() {
        hdr_0_h2[2].setInvalid();
    }
    @hidden action headerstackops154_1() {
        hdr_0_h2[3].setInvalid();
    }
    @hidden action headerstackops156_1() {
        hdr_0_h2[4].setInvalid();
    }
    @hidden action headerstackops169() {
        hdr.h2[0] = hdr_0_h2[0];
        hdr.h2[1] = hdr_0_h2[1];
        hdr.h2[2] = hdr_0_h2[2];
        hdr.h2[3] = hdr_0_h2[3];
        hdr.h2[4] = hdr_0_h2[4];
    }
    @hidden action headerstackops177() {
        hdr.h1.h2_valid_bits[0:0] = 1w1;
    }
    @hidden action headerstackops170() {
        hdr.h2[0] = hdr_0_h2[0];
        hdr.h2[1] = hdr_0_h2[1];
        hdr.h2[2] = hdr_0_h2[2];
        hdr.h2[3] = hdr_0_h2[3];
        hdr.h2[4] = hdr_0_h2[4];
        hdr.h1.h2_valid_bits = 8w0;
    }
    @hidden action headerstackops180() {
        hdr.h1.h2_valid_bits[1:1] = 1w1;
    }
    @hidden action headerstackops183() {
        hdr.h1.h2_valid_bits[2:2] = 1w1;
    }
    @hidden action headerstackops186() {
        hdr.h1.h2_valid_bits[3:3] = 1w1;
    }
    @hidden action headerstackops189() {
        hdr.h1.h2_valid_bits[4:4] = 1w1;
    }
    @hidden table tbl_headerstackops168 {
        actions = {
            headerstackops168();
        }
        const default_action = headerstackops168();
    }
    @hidden table tbl_headerstackops85 {
        actions = {
            headerstackops85();
        }
        const default_action = headerstackops85();
    }
    @hidden table tbl_headerstackops87 {
        actions = {
            headerstackops87();
        }
        const default_action = headerstackops87();
    }
    @hidden table tbl_headerstackops89 {
        actions = {
            headerstackops89();
        }
        const default_action = headerstackops89();
    }
    @hidden table tbl_headerstackops91 {
        actions = {
            headerstackops91();
        }
        const default_action = headerstackops91();
    }
    @hidden table tbl_headerstackops93 {
        actions = {
            headerstackops93();
        }
        const default_action = headerstackops93();
    }
    @hidden table tbl_headerstackops95 {
        actions = {
            headerstackops95();
        }
        const default_action = headerstackops95();
    }
    @hidden table tbl_headerstackops100 {
        actions = {
            headerstackops100();
        }
        const default_action = headerstackops100();
    }
    @hidden table tbl_headerstackops102 {
        actions = {
            headerstackops102();
        }
        const default_action = headerstackops102();
    }
    @hidden table tbl_headerstackops104 {
        actions = {
            headerstackops104();
        }
        const default_action = headerstackops104();
    }
    @hidden table tbl_headerstackops106 {
        actions = {
            headerstackops106();
        }
        const default_action = headerstackops106();
    }
    @hidden table tbl_headerstackops108 {
        actions = {
            headerstackops108();
        }
        const default_action = headerstackops108();
    }
    @hidden table tbl_headerstackops110 {
        actions = {
            headerstackops110();
        }
        const default_action = headerstackops110();
    }
    @hidden table tbl_headerstackops115 {
        actions = {
            headerstackops115();
        }
        const default_action = headerstackops115();
    }
    @hidden table tbl_headerstackops121 {
        actions = {
            headerstackops121();
        }
        const default_action = headerstackops121();
    }
    @hidden table tbl_headerstackops127 {
        actions = {
            headerstackops127();
        }
        const default_action = headerstackops127();
    }
    @hidden table tbl_headerstackops133 {
        actions = {
            headerstackops133();
        }
        const default_action = headerstackops133();
    }
    @hidden table tbl_headerstackops139 {
        actions = {
            headerstackops139();
        }
        const default_action = headerstackops139();
    }
    @hidden table tbl_headerstackops148 {
        actions = {
            headerstackops148();
        }
        const default_action = headerstackops148();
    }
    @hidden table tbl_headerstackops150 {
        actions = {
            headerstackops150();
        }
        const default_action = headerstackops150();
    }
    @hidden table tbl_headerstackops152 {
        actions = {
            headerstackops152();
        }
        const default_action = headerstackops152();
    }
    @hidden table tbl_headerstackops154 {
        actions = {
            headerstackops154();
        }
        const default_action = headerstackops154();
    }
    @hidden table tbl_headerstackops156 {
        actions = {
            headerstackops156();
        }
        const default_action = headerstackops156();
    }
    @hidden table tbl_headerstackops168_0 {
        actions = {
            headerstackops168_0();
        }
        const default_action = headerstackops168_0();
    }
    @hidden table tbl_headerstackops85_0 {
        actions = {
            headerstackops85_0();
        }
        const default_action = headerstackops85_0();
    }
    @hidden table tbl_headerstackops87_0 {
        actions = {
            headerstackops87_0();
        }
        const default_action = headerstackops87_0();
    }
    @hidden table tbl_headerstackops89_0 {
        actions = {
            headerstackops89_0();
        }
        const default_action = headerstackops89_0();
    }
    @hidden table tbl_headerstackops91_0 {
        actions = {
            headerstackops91_0();
        }
        const default_action = headerstackops91_0();
    }
    @hidden table tbl_headerstackops93_0 {
        actions = {
            headerstackops93_0();
        }
        const default_action = headerstackops93_0();
    }
    @hidden table tbl_headerstackops95_0 {
        actions = {
            headerstackops95_0();
        }
        const default_action = headerstackops95_0();
    }
    @hidden table tbl_headerstackops100_0 {
        actions = {
            headerstackops100_0();
        }
        const default_action = headerstackops100_0();
    }
    @hidden table tbl_headerstackops102_0 {
        actions = {
            headerstackops102_0();
        }
        const default_action = headerstackops102_0();
    }
    @hidden table tbl_headerstackops104_0 {
        actions = {
            headerstackops104_0();
        }
        const default_action = headerstackops104_0();
    }
    @hidden table tbl_headerstackops106_0 {
        actions = {
            headerstackops106_0();
        }
        const default_action = headerstackops106_0();
    }
    @hidden table tbl_headerstackops108_0 {
        actions = {
            headerstackops108_0();
        }
        const default_action = headerstackops108_0();
    }
    @hidden table tbl_headerstackops110_0 {
        actions = {
            headerstackops110_0();
        }
        const default_action = headerstackops110_0();
    }
    @hidden table tbl_headerstackops115_0 {
        actions = {
            headerstackops115_0();
        }
        const default_action = headerstackops115_0();
    }
    @hidden table tbl_headerstackops121_0 {
        actions = {
            headerstackops121_0();
        }
        const default_action = headerstackops121_0();
    }
    @hidden table tbl_headerstackops127_0 {
        actions = {
            headerstackops127_0();
        }
        const default_action = headerstackops127_0();
    }
    @hidden table tbl_headerstackops133_0 {
        actions = {
            headerstackops133_0();
        }
        const default_action = headerstackops133_0();
    }
    @hidden table tbl_headerstackops139_0 {
        actions = {
            headerstackops139_0();
        }
        const default_action = headerstackops139_0();
    }
    @hidden table tbl_headerstackops148_0 {
        actions = {
            headerstackops148_0();
        }
        const default_action = headerstackops148_0();
    }
    @hidden table tbl_headerstackops150_0 {
        actions = {
            headerstackops150_0();
        }
        const default_action = headerstackops150_0();
    }
    @hidden table tbl_headerstackops152_0 {
        actions = {
            headerstackops152_0();
        }
        const default_action = headerstackops152_0();
    }
    @hidden table tbl_headerstackops154_0 {
        actions = {
            headerstackops154_0();
        }
        const default_action = headerstackops154_0();
    }
    @hidden table tbl_headerstackops156_0 {
        actions = {
            headerstackops156_0();
        }
        const default_action = headerstackops156_0();
    }
    @hidden table tbl_headerstackops169 {
        actions = {
            headerstackops169();
        }
        const default_action = headerstackops169();
    }
    @hidden table tbl_headerstackops85_1 {
        actions = {
            headerstackops85_1();
        }
        const default_action = headerstackops85_1();
    }
    @hidden table tbl_headerstackops87_1 {
        actions = {
            headerstackops87_1();
        }
        const default_action = headerstackops87_1();
    }
    @hidden table tbl_headerstackops89_1 {
        actions = {
            headerstackops89_1();
        }
        const default_action = headerstackops89_1();
    }
    @hidden table tbl_headerstackops91_1 {
        actions = {
            headerstackops91_1();
        }
        const default_action = headerstackops91_1();
    }
    @hidden table tbl_headerstackops93_1 {
        actions = {
            headerstackops93_1();
        }
        const default_action = headerstackops93_1();
    }
    @hidden table tbl_headerstackops95_1 {
        actions = {
            headerstackops95_1();
        }
        const default_action = headerstackops95_1();
    }
    @hidden table tbl_headerstackops100_1 {
        actions = {
            headerstackops100_1();
        }
        const default_action = headerstackops100_1();
    }
    @hidden table tbl_headerstackops102_1 {
        actions = {
            headerstackops102_1();
        }
        const default_action = headerstackops102_1();
    }
    @hidden table tbl_headerstackops104_1 {
        actions = {
            headerstackops104_1();
        }
        const default_action = headerstackops104_1();
    }
    @hidden table tbl_headerstackops106_1 {
        actions = {
            headerstackops106_1();
        }
        const default_action = headerstackops106_1();
    }
    @hidden table tbl_headerstackops108_1 {
        actions = {
            headerstackops108_1();
        }
        const default_action = headerstackops108_1();
    }
    @hidden table tbl_headerstackops110_1 {
        actions = {
            headerstackops110_1();
        }
        const default_action = headerstackops110_1();
    }
    @hidden table tbl_headerstackops115_1 {
        actions = {
            headerstackops115_1();
        }
        const default_action = headerstackops115_1();
    }
    @hidden table tbl_headerstackops121_1 {
        actions = {
            headerstackops121_1();
        }
        const default_action = headerstackops121_1();
    }
    @hidden table tbl_headerstackops127_1 {
        actions = {
            headerstackops127_1();
        }
        const default_action = headerstackops127_1();
    }
    @hidden table tbl_headerstackops133_1 {
        actions = {
            headerstackops133_1();
        }
        const default_action = headerstackops133_1();
    }
    @hidden table tbl_headerstackops139_1 {
        actions = {
            headerstackops139_1();
        }
        const default_action = headerstackops139_1();
    }
    @hidden table tbl_headerstackops148_1 {
        actions = {
            headerstackops148_1();
        }
        const default_action = headerstackops148_1();
    }
    @hidden table tbl_headerstackops150_1 {
        actions = {
            headerstackops150_1();
        }
        const default_action = headerstackops150_1();
    }
    @hidden table tbl_headerstackops152_1 {
        actions = {
            headerstackops152_1();
        }
        const default_action = headerstackops152_1();
    }
    @hidden table tbl_headerstackops154_1 {
        actions = {
            headerstackops154_1();
        }
        const default_action = headerstackops154_1();
    }
    @hidden table tbl_headerstackops156_1 {
        actions = {
            headerstackops156_1();
        }
        const default_action = headerstackops156_1();
    }
    @hidden table tbl_headerstackops170 {
        actions = {
            headerstackops170();
        }
        const default_action = headerstackops170();
    }
    @hidden table tbl_headerstackops177 {
        actions = {
            headerstackops177();
        }
        const default_action = headerstackops177();
    }
    @hidden table tbl_headerstackops180 {
        actions = {
            headerstackops180();
        }
        const default_action = headerstackops180();
    }
    @hidden table tbl_headerstackops183 {
        actions = {
            headerstackops183();
        }
        const default_action = headerstackops183();
    }
    @hidden table tbl_headerstackops186 {
        actions = {
            headerstackops186();
        }
        const default_action = headerstackops186();
    }
    @hidden table tbl_headerstackops189 {
        actions = {
            headerstackops189();
        }
        const default_action = headerstackops189();
    }
    apply {
        tbl_headerstackops168.apply();
        if (hdr.h1.op1 == 8w0x0) {
            ;
        } else if (hdr.h1.op1[7:4] == 4w1) {
            if (hdr.h1.op1[3:0] == 4w1) {
                tbl_headerstackops85.apply();
            } else if (hdr.h1.op1[3:0] == 4w2) {
                tbl_headerstackops87.apply();
            } else if (hdr.h1.op1[3:0] == 4w3) {
                tbl_headerstackops89.apply();
            } else if (hdr.h1.op1[3:0] == 4w4) {
                tbl_headerstackops91.apply();
            } else if (hdr.h1.op1[3:0] == 4w5) {
                tbl_headerstackops93.apply();
            } else if (hdr.h1.op1[3:0] == 4w6) {
                tbl_headerstackops95.apply();
            }
        } else if (hdr.h1.op1[7:4] == 4w2) {
            if (hdr.h1.op1[3:0] == 4w1) {
                tbl_headerstackops100.apply();
            } else if (hdr.h1.op1[3:0] == 4w2) {
                tbl_headerstackops102.apply();
            } else if (hdr.h1.op1[3:0] == 4w3) {
                tbl_headerstackops104.apply();
            } else if (hdr.h1.op1[3:0] == 4w4) {
                tbl_headerstackops106.apply();
            } else if (hdr.h1.op1[3:0] == 4w5) {
                tbl_headerstackops108.apply();
            } else if (hdr.h1.op1[3:0] == 4w6) {
                tbl_headerstackops110.apply();
            }
        } else if (hdr.h1.op1[7:4] == 4w3) {
            if (hdr.h1.op1[3:0] == 4w0) {
                tbl_headerstackops115.apply();
            } else if (hdr.h1.op1[3:0] == 4w1) {
                tbl_headerstackops121.apply();
            } else if (hdr.h1.op1[3:0] == 4w2) {
                tbl_headerstackops127.apply();
            } else if (hdr.h1.op1[3:0] == 4w3) {
                tbl_headerstackops133.apply();
            } else if (hdr.h1.op1[3:0] == 4w4) {
                tbl_headerstackops139.apply();
            }
        } else if (hdr.h1.op1[7:4] == 4w4) {
            if (hdr.h1.op1[3:0] == 4w0) {
                tbl_headerstackops148.apply();
            } else if (hdr.h1.op1[3:0] == 4w1) {
                tbl_headerstackops150.apply();
            } else if (hdr.h1.op1[3:0] == 4w2) {
                tbl_headerstackops152.apply();
            } else if (hdr.h1.op1[3:0] == 4w3) {
                tbl_headerstackops154.apply();
            } else if (hdr.h1.op1[3:0] == 4w4) {
                tbl_headerstackops156.apply();
            }
        }
        tbl_headerstackops168_0.apply();
        if (hdr.h1.op2 == 8w0x0) {
            ;
        } else if (hdr.h1.op2[7:4] == 4w1) {
            if (hdr.h1.op2[3:0] == 4w1) {
                tbl_headerstackops85_0.apply();
            } else if (hdr.h1.op2[3:0] == 4w2) {
                tbl_headerstackops87_0.apply();
            } else if (hdr.h1.op2[3:0] == 4w3) {
                tbl_headerstackops89_0.apply();
            } else if (hdr.h1.op2[3:0] == 4w4) {
                tbl_headerstackops91_0.apply();
            } else if (hdr.h1.op2[3:0] == 4w5) {
                tbl_headerstackops93_0.apply();
            } else if (hdr.h1.op2[3:0] == 4w6) {
                tbl_headerstackops95_0.apply();
            }
        } else if (hdr.h1.op2[7:4] == 4w2) {
            if (hdr.h1.op2[3:0] == 4w1) {
                tbl_headerstackops100_0.apply();
            } else if (hdr.h1.op2[3:0] == 4w2) {
                tbl_headerstackops102_0.apply();
            } else if (hdr.h1.op2[3:0] == 4w3) {
                tbl_headerstackops104_0.apply();
            } else if (hdr.h1.op2[3:0] == 4w4) {
                tbl_headerstackops106_0.apply();
            } else if (hdr.h1.op2[3:0] == 4w5) {
                tbl_headerstackops108_0.apply();
            } else if (hdr.h1.op2[3:0] == 4w6) {
                tbl_headerstackops110_0.apply();
            }
        } else if (hdr.h1.op2[7:4] == 4w3) {
            if (hdr.h1.op2[3:0] == 4w0) {
                tbl_headerstackops115_0.apply();
            } else if (hdr.h1.op2[3:0] == 4w1) {
                tbl_headerstackops121_0.apply();
            } else if (hdr.h1.op2[3:0] == 4w2) {
                tbl_headerstackops127_0.apply();
            } else if (hdr.h1.op2[3:0] == 4w3) {
                tbl_headerstackops133_0.apply();
            } else if (hdr.h1.op2[3:0] == 4w4) {
                tbl_headerstackops139_0.apply();
            }
        } else if (hdr.h1.op2[7:4] == 4w4) {
            if (hdr.h1.op2[3:0] == 4w0) {
                tbl_headerstackops148_0.apply();
            } else if (hdr.h1.op2[3:0] == 4w1) {
                tbl_headerstackops150_0.apply();
            } else if (hdr.h1.op2[3:0] == 4w2) {
                tbl_headerstackops152_0.apply();
            } else if (hdr.h1.op2[3:0] == 4w3) {
                tbl_headerstackops154_0.apply();
            } else if (hdr.h1.op2[3:0] == 4w4) {
                tbl_headerstackops156_0.apply();
            }
        }
        tbl_headerstackops169.apply();
        if (hdr.h1.op3 == 8w0x0) {
            ;
        } else if (hdr.h1.op3[7:4] == 4w1) {
            if (hdr.h1.op3[3:0] == 4w1) {
                tbl_headerstackops85_1.apply();
            } else if (hdr.h1.op3[3:0] == 4w2) {
                tbl_headerstackops87_1.apply();
            } else if (hdr.h1.op3[3:0] == 4w3) {
                tbl_headerstackops89_1.apply();
            } else if (hdr.h1.op3[3:0] == 4w4) {
                tbl_headerstackops91_1.apply();
            } else if (hdr.h1.op3[3:0] == 4w5) {
                tbl_headerstackops93_1.apply();
            } else if (hdr.h1.op3[3:0] == 4w6) {
                tbl_headerstackops95_1.apply();
            }
        } else if (hdr.h1.op3[7:4] == 4w2) {
            if (hdr.h1.op3[3:0] == 4w1) {
                tbl_headerstackops100_1.apply();
            } else if (hdr.h1.op3[3:0] == 4w2) {
                tbl_headerstackops102_1.apply();
            } else if (hdr.h1.op3[3:0] == 4w3) {
                tbl_headerstackops104_1.apply();
            } else if (hdr.h1.op3[3:0] == 4w4) {
                tbl_headerstackops106_1.apply();
            } else if (hdr.h1.op3[3:0] == 4w5) {
                tbl_headerstackops108_1.apply();
            } else if (hdr.h1.op3[3:0] == 4w6) {
                tbl_headerstackops110_1.apply();
            }
        } else if (hdr.h1.op3[7:4] == 4w3) {
            if (hdr.h1.op3[3:0] == 4w0) {
                tbl_headerstackops115_1.apply();
            } else if (hdr.h1.op3[3:0] == 4w1) {
                tbl_headerstackops121_1.apply();
            } else if (hdr.h1.op3[3:0] == 4w2) {
                tbl_headerstackops127_1.apply();
            } else if (hdr.h1.op3[3:0] == 4w3) {
                tbl_headerstackops133_1.apply();
            } else if (hdr.h1.op3[3:0] == 4w4) {
                tbl_headerstackops139_1.apply();
            }
        } else if (hdr.h1.op3[7:4] == 4w4) {
            if (hdr.h1.op3[3:0] == 4w0) {
                tbl_headerstackops148_1.apply();
            } else if (hdr.h1.op3[3:0] == 4w1) {
                tbl_headerstackops150_1.apply();
            } else if (hdr.h1.op3[3:0] == 4w2) {
                tbl_headerstackops152_1.apply();
            } else if (hdr.h1.op3[3:0] == 4w3) {
                tbl_headerstackops154_1.apply();
            } else if (hdr.h1.op3[3:0] == 4w4) {
                tbl_headerstackops156_1.apply();
            }
        }
        tbl_headerstackops170.apply();
        if (hdr.h2[0].isValid()) {
            tbl_headerstackops177.apply();
        }
        if (hdr.h2[1].isValid()) {
            tbl_headerstackops180.apply();
        }
        if (hdr.h2[2].isValid()) {
            tbl_headerstackops183.apply();
        }
        if (hdr.h2[3].isValid()) {
            tbl_headerstackops186.apply();
        }
        if (hdr.h2[4].isValid()) {
            tbl_headerstackops189.apply();
        }
    }
}

control cEgress(inout headers hdr, inout metadata meta, inout standard_metadata_t stdmeta) {
    apply {
    }
}

control vc(inout headers hdr, inout metadata meta) {
    apply {
    }
}

control uc(inout headers hdr, inout metadata meta) {
    apply {
    }
}

control DeparserI(packet_out packet, in headers hdr) {
    apply {
        packet.emit<h1_t>(hdr.h1);
        packet.emit<h2_t>(hdr.h2[0]);
        packet.emit<h2_t>(hdr.h2[1]);
        packet.emit<h2_t>(hdr.h2[2]);
        packet.emit<h2_t>(hdr.h2[3]);
        packet.emit<h2_t>(hdr.h2[4]);
        packet.emit<h3_t>(hdr.h3);
    }
}

V1Switch<headers, metadata>(parserI(), vc(), cIngress(), cEgress(), uc(), DeparserI()) main;
