#include <core.p4>
#include <ebpf_model.p4>

header Ethernet {
    bit<48> destination;
    bit<48> source;
    bit<16> protocol;
}

struct Headers_t {
    Ethernet ethernet;
}

parser prs(packet_in p, out Headers_t headers) {
    state start {
        p.extract<Ethernet>(headers.ethernet);
        transition accept;
    }
}

control pipe(inout Headers_t headers, out bool pass) {
    bool named_ok = false;
    bool positional_ok = false;
    action check_named(bit<16> x, bit<16> y) {
        named_ok = x == 16w8 && y == 16w1;
    }
    action check_positional(bit<16> x, bit<16> y) {
        positional_ok = x == 16w8 && y == 16w1;
    }
    table tbl_named {
        key = {
            headers.ethernet.protocol: exact @name("headers.ethernet.protocol");
        }
        actions = {
            check_named();
            NoAction();
        }
        default_action = check_named(y = 16w1, x = 16w8);
        const entries = {
                        16w0x800 : check_named(y = 16w1, x = 16w8);
        }
        implementation = hash_table(32w64);
    }
    table tbl_positional {
        key = {
            headers.ethernet.protocol: exact @name("headers.ethernet.protocol");
        }
        actions = {
            check_positional();
            NoAction();
        }
        default_action = check_positional(16w8, 16w1);
        const entries = {
                        16w0x800 : check_positional(16w8, 16w1);
        }
        implementation = hash_table(32w64);
    }
    apply {
        tbl_named.apply();
        tbl_positional.apply();
        pass = named_ok && positional_ok;
    }
}

ebpfFilter<Headers_t>(prs(), pipe()) main;
