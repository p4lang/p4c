#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header elem {
    bit<1>  bos;
    bit<31> value;
}

struct metadata {
    elem temp;
}

struct headers {
    elem[2] stack;
}

parser MyParser(packet_in packet, out headers hdr, inout metadata meta, inout standard_metadata_t standard_metadata) {
    @name("MyParser.tmp") bit<8> tmp;
    @name("MyParser.tmp_0") bit<8> tmp_0;
    state start {
        tmp_0 = packet.lookahead<bit<8>>();
        tmp = tmp_0;
        transition select(tmp) {
            8w0: copy_last;
            8w1: extract_first;
            default: extract_last;
        }
    }
    state extract_first {
        packet.extract<elem>(hdr.stack.next);
        transition extract_last;
    }
    state extract_last {
        packet.extract<elem>(hdr.stack.next);
        verify(hdr.stack.last.isValid(), error.NoMatch);
        transition copy_last;
    }
    state copy_last {
        meta.temp = hdr.stack.last;
        transition accept;
    }
}

control MyVerifyChecksum(inout headers hdr, inout metadata meta) {
    apply {
    }
}

control MyIngress(inout headers hdr, inout metadata meta, inout standard_metadata_t standard_metadata) {
    apply {
        if (standard_metadata.parser_error == error.NoError) {
            standard_metadata.egress_spec = (bit<9>)meta.temp.bos;
        } else if (standard_metadata.parser_error == error.StackOutOfBounds) {
            standard_metadata.egress_spec = 9w2;
        } else {
            mark_to_drop(standard_metadata);
        }
    }
}

control MyEgress(inout headers hdr, inout metadata meta, inout standard_metadata_t standard_metadata) {
    apply {
    }
}

control MyComputeChecksum(inout headers hdr, inout metadata meta) {
    apply {
    }
}

control MyDeparser(packet_out packet, in headers hdr) {
    apply {
        packet.emit<elem[2]>(hdr.stack);
    }
}

V1Switch<headers, metadata>(MyParser(), MyVerifyChecksum(), MyIngress(), MyEgress(), MyComputeChecksum(), MyDeparser()) main;
