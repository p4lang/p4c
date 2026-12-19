#include <core.p4>
#include <ebpf_model.p4>

header Key_t {
    bit<128> value;
}

struct Headers_t {
    Key_t key;
}

parser ParserImpl(packet_in p, out Headers_t hdr) {
    state start {
        p.extract<Key_t>(hdr.key);
        transition select(hdr.key.value) {
            128w0xabcd0000000000000000000000000000 &&& 128w0xffff0000000000000000000000000000: accept;
            default: reject;
        }
    }
}

control Filter(inout Headers_t hdr, out bool pass) {
    @hidden action wide_masked_select32() {
        pass = true;
    }
    @hidden table tbl_wide_masked_select32 {
        actions = {
            wide_masked_select32();
        }
        const default_action = wide_masked_select32();
    }
    apply {
        tbl_wide_masked_select32.apply();
    }
}

ebpfFilter<Headers_t>(ParserImpl(), Filter()) main;
