#include <core.p4>
#include <ubpf_model.p4>

header fields_t {
    bit<48> f48;
    bit<64> f64;
}

struct Headers_t {
    fields_t fields;
}

struct metadata {
}

parser prs(packet_in p, out Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    state start {
        p.extract<fields_t>(headers.fields);
        transition accept;
    }
}

control pipe(inout Headers_t headers, inout metadata meta, inout standard_metadata std_meta) {
    @hidden action widefieldslice33() {
        headers.fields.f48[31:24] = 8w0xab;
        headers.fields.f64[31:0] = 32w0xcdcdcdcd;
    }
    @hidden table tbl_widefieldslice33 {
        actions = {
            widefieldslice33();
        }
        const default_action = widefieldslice33();
    }
    apply {
        tbl_widefieldslice33.apply();
    }
}

control dprs(packet_out packet, in Headers_t headers) {
    @hidden action widefieldslice40() {
        packet.emit<fields_t>(headers.fields);
    }
    @hidden table tbl_widefieldslice40 {
        actions = {
            widefieldslice40();
        }
        const default_action = widefieldslice40();
    }
    apply {
        tbl_widefieldslice40.apply();
    }
}

ubpf<Headers_t, metadata>(prs(), pipe(), dprs()) main;
