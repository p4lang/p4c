#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header data_t {
    bit<32> _f10;
    bit<32> _f21;
    bit<16> _h12;
    bit<16> _h23;
    bit<8>  _arr_04;
    bit<8>  _arr_15;
    bit<8>  _arr_26;
    bit<8>  _arr_37;
    bit<8>  _arr_48;
    bit<8>  _arr_59;
    bit<8>  _arr_610;
    bit<8>  _arr_711;
    bit<8>  _arr_812;
    bit<8>  _arr_913;
    bit<8>  _arr_1014;
    bit<8>  _arr_1115;
    bit<8>  _arr_1216;
    bit<8>  _arr_1317;
    bit<8>  _arr_1418;
    bit<8>  _arr_1519;
}

struct metadata {
}

struct headers {
    data_t data;
}

parser p(packet_in b, out headers hdr, inout metadata meta, inout standard_metadata_t stdmeta) {
    state start {
        b.extract<data_t>(hdr.data);
        transition accept;
    }
}

control ingress(inout headers hdr, inout metadata meta, inout standard_metadata_t stdmeta) {
    @hidden action array2l38() {
        hdr.data._arr_04 = hdr.data._f10[7:0];
        hdr.data._arr_15 = hdr.data._f10[15:8];
        hdr.data._arr_26 = hdr.data._f10[23:16];
        hdr.data._arr_37 = hdr.data._f10[31:24];
        hdr.data._arr_48 = hdr.data._f21[7:0];
        hdr.data._arr_59 = hdr.data._f21[15:8];
        hdr.data._arr_610 = hdr.data._f21[23:16];
        hdr.data._arr_711 = hdr.data._f21[31:24];
    }
    @hidden table tbl_array2l38 {
        actions = {
            array2l38();
        }
        const default_action = array2l38();
    }
    apply {
        tbl_array2l38.apply();
    }
}

control egress(inout headers hdr, inout metadata meta, inout standard_metadata_t stdmeta) {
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

control deparser(packet_out packet, in headers hdr) {
    apply {
        packet.emit<data_t>(hdr.data);
    }
}

V1Switch<headers, metadata>(p(), vc(), ingress(), egress(), uc(), deparser()) main;
