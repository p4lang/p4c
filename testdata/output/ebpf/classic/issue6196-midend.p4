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
    @name("pipe.named_ok") bool named_ok_0;
    @name("pipe.positional_ok") bool positional_ok_0;
    @noWarn("unused") @name(".NoAction") action NoAction_1() {
    }
    @noWarn("unused") @name(".NoAction") action NoAction_2() {
    }
    @name("pipe.check_named") action check_named(@name("x") bit<16> x, @name("y") bit<16> y) {
        named_ok_0 = x == 16w8 && y == 16w1;
    }
    @name("pipe.check_positional") action check_positional(@name("x") bit<16> x_2, @name("y") bit<16> y_2) {
        positional_ok_0 = x_2 == 16w8 && y_2 == 16w1;
    }
    @name("pipe.tbl_named") table tbl_named_0 {
        key = {
            headers.ethernet.protocol: exact @name("headers.ethernet.protocol");
        }
        actions = {
            check_named();
            NoAction_1();
        }
        default_action = check_named(y = 16w1, x = 16w8);
        const entries = {
                        16w0x800 : check_named(y = 16w1, x = 16w8);
        }
        implementation = hash_table(32w64);
    }
    @name("pipe.tbl_positional") table tbl_positional_0 {
        key = {
            headers.ethernet.protocol: exact @name("headers.ethernet.protocol");
        }
        actions = {
            check_positional();
            NoAction_2();
        }
        default_action = check_positional(16w8, 16w1);
        const entries = {
                        16w0x800 : check_positional(16w8, 16w1);
        }
        implementation = hash_table(32w64);
    }
    @hidden action issue6196l28() {
        named_ok_0 = false;
        positional_ok_0 = false;
    }
    @hidden action issue6196l62() {
        pass = named_ok_0 && positional_ok_0;
    }
    @hidden table tbl_issue6196l28 {
        actions = {
            issue6196l28();
        }
        const default_action = issue6196l28();
    }
    @hidden table tbl_issue6196l62 {
        actions = {
            issue6196l62();
        }
        const default_action = issue6196l62();
    }
    apply {
        tbl_issue6196l28.apply();
        tbl_named_0.apply();
        tbl_positional_0.apply();
        tbl_issue6196l62.apply();
    }
}

ebpfFilter<Headers_t>(prs(), pipe()) main;
