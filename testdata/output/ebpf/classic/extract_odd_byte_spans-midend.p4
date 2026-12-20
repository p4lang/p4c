#include <core.p4>
#include <ebpf_model.p4>

header Ethernet {
    bit<48> dstAddr;
    bit<48> srcAddr;
    bit<16> etherType;
}

header Span3 {
    bit<2>  pad;
    bit<16> value;
    bit<6>  tail;
}

header Span5 {
    bit<4>  pad;
    bit<32> value;
    bit<4>  tail;
}

header Span6 {
    bit<4>  pad;
    bit<40> value;
    bit<4>  tail;
}

header Span7 {
    bit<4>  pad;
    bit<48> value;
    bit<4>  tail;
}

struct Headers_t {
    Ethernet ethernet;
    Span6    s6;
    Span7    s7;
    Span5    s5;
    Span3    s3;
}

parser prs(packet_in p, out Headers_t headers) {
    state start {
        p.extract<Ethernet>(headers.ethernet);
        p.extract<Span6>(headers.s6);
        p.extract<Span7>(headers.s7);
        p.extract<Span5>(headers.s5);
        p.extract<Span3>(headers.s3);
        transition accept;
    }
}

control pipe(inout Headers_t headers, out bool pass) {
    @hidden action extract_odd_byte_spans69() {
        pass = headers.s3.value == 16w0x1234 && headers.s5.value == 32w0x12345678 && headers.s6.value == 40w0x123456789a && headers.s7.value == 48w0x123456789abc;
    }
    @hidden table tbl_extract_odd_byte_spans69 {
        actions = {
            extract_odd_byte_spans69();
        }
        const default_action = extract_odd_byte_spans69();
    }
    apply {
        tbl_extract_odd_byte_spans69.apply();
    }
}

ebpfFilter<Headers_t>(prs(), pipe()) main;
