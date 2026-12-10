#include <core.p4>
#define V1MODEL_VERSION 20180101
#include <v1model.p4>

header preamble_t {
    bit<336> data;
}

header prot_common_t {
    bit<4>  version;
    bit<6>  dstType;
    bit<6>  srcType;
    bit<16> totalLen;
    bit<8>  hdrLen;
    bit<8>  curri;
    bit<8>  currh;
    bit<8>  nextHdr;
}

header prot_addr_common_t {
    bit<128> data;
}

header prot_host_addr_ipv4_t {
    bit<32> addr;
}

header prot_host_addr_padding_t {
    varbit<32> padding;
}

header prot_i_t {
    bit<7>  data;
    bit<1>  upDirection;
    bit<48> data2;
    bit<8>  segLen;
}

header prot_h_t {
    bit<64> data;
}

struct currenti_t {
    bit<1> upDirection;
}

struct metadata {
    bit<8> _headerLen0;
    bit<8> _hLeft1;
    bit<9> _addrLen2;
    bit<8> _currPos3;
    bit<1> _currenti_upDirection4;
}

struct headers {
    preamble_t               preamble;
    prot_common_t            prot_common;
    prot_addr_common_t       prot_addr_common;
    prot_host_addr_ipv4_t    prot_host_addr_dst_ipv4;
    prot_host_addr_ipv4_t    prot_host_addr_src_ipv4;
    prot_host_addr_padding_t prot_host_addr_padding;
    prot_i_t                 prot_inf_0;
    prot_h_t[10]             prot_h_0;
    prot_i_t                 prot_inf_1;
}

parser PROTParser(packet_in packet, out headers hdr, inout metadata meta, inout standard_metadata_t standard_metadata) {
    @name("PROTParser.inf_0") prot_i_t inf_0;
    currenti_t meta_0_currenti;
    state stateOutOfBound {
        verify(false, error.StackOutOfBounds);
        transition reject;
    }
    state noMatch {
        verify(false, error.NoMatch);
        transition reject;
    }
    state parse_prot_1 {
        transition select(meta._headerLen0 - meta._currPos3) {
            8w0: accept;
            default: parse_prot_inf_1;
        }
    }
    state parse_prot_h_0 {
        packet.extract<prot_h_t>(hdr.prot_h_0[32w0]);
        meta._hLeft1 = meta._hLeft1 + 8w255;
        meta._currPos3 = meta._currPos3 + 8w1;
        transition parse_prot_h_0_pre1;
    }
    state parse_prot_h {
        packet.extract<prot_h_t>(hdr.prot_h_0[32w1]);
        meta._hLeft1 = meta._hLeft1 + 8w255;
        meta._currPos3 = meta._currPos3 + 8w1;
        transition parse_prot_h_0_pre2;
    }
    state parse_prot_h_1 {
        packet.extract<prot_h_t>(hdr.prot_h_0[32w2]);
        meta._hLeft1 = meta._hLeft1 + 8w255;
        meta._currPos3 = meta._currPos3 + 8w1;
        transition parse_prot_h_0_pre3;
    }
    state parse_prot_h_2 {
        packet.extract<prot_h_t>(hdr.prot_h_0[32w3]);
        meta._hLeft1 = meta._hLeft1 + 8w255;
        meta._currPos3 = meta._currPos3 + 8w1;
        transition parse_prot_h_0_pre4;
    }
    state parse_prot_h_3 {
        packet.extract<prot_h_t>(hdr.prot_h_0[32w4]);
        meta._hLeft1 = meta._hLeft1 + 8w255;
        meta._currPos3 = meta._currPos3 + 8w1;
        transition parse_prot_h_0_pre5;
    }
    state parse_prot_h_4 {
        packet.extract<prot_h_t>(hdr.prot_h_0[32w5]);
        meta._hLeft1 = meta._hLeft1 + 8w255;
        meta._currPos3 = meta._currPos3 + 8w1;
        transition parse_prot_h_0_pre6;
    }
    state parse_prot_h_5 {
        packet.extract<prot_h_t>(hdr.prot_h_0[32w6]);
        meta._hLeft1 = meta._hLeft1 + 8w255;
        meta._currPos3 = meta._currPos3 + 8w1;
        transition parse_prot_h_0_pre7;
    }
    state parse_prot_h_6 {
        packet.extract<prot_h_t>(hdr.prot_h_0[32w7]);
        meta._hLeft1 = meta._hLeft1 + 8w255;
        meta._currPos3 = meta._currPos3 + 8w1;
        transition parse_prot_h_0_pre8;
    }
    state parse_prot_h_7 {
        packet.extract<prot_h_t>(hdr.prot_h_0[32w8]);
        meta._hLeft1 = meta._hLeft1 + 8w255;
        meta._currPos3 = meta._currPos3 + 8w1;
        transition parse_prot_h_0_pre9;
    }
    state parse_prot_h_8 {
        packet.extract<prot_h_t>(hdr.prot_h_0[32w9]);
        meta._hLeft1 = meta._hLeft1 + 8w255;
        meta._currPos3 = meta._currPos3 + 8w1;
        transition parse_prot_h_0_pre10;
    }
    state parse_prot_h_9 {
        transition stateOutOfBound;
    }
    state parse_prot_h_0_pre {
        transition select(meta._hLeft1) {
            8w0: parse_prot_1;
            default: parse_prot_h_0;
        }
    }
    state parse_prot_h_0_pre1 {
        transition select(meta._hLeft1) {
            8w0: parse_prot_1;
            default: parse_prot_h;
        }
    }
    state parse_prot_h_0_pre2 {
        transition select(meta._hLeft1) {
            8w0: parse_prot_1;
            default: parse_prot_h_1;
        }
    }
    state parse_prot_h_0_pre3 {
        transition select(meta._hLeft1) {
            8w0: parse_prot_1;
            default: parse_prot_h_2;
        }
    }
    state parse_prot_h_0_pre4 {
        transition select(meta._hLeft1) {
            8w0: parse_prot_1;
            default: parse_prot_h_3;
        }
    }
    state parse_prot_h_0_pre5 {
        transition select(meta._hLeft1) {
            8w0: parse_prot_1;
            default: parse_prot_h_4;
        }
    }
    state parse_prot_h_0_pre6 {
        transition select(meta._hLeft1) {
            8w0: parse_prot_1;
            default: parse_prot_h_5;
        }
    }
    state parse_prot_h_0_pre7 {
        transition select(meta._hLeft1) {
            8w0: parse_prot_1;
            default: parse_prot_h_6;
        }
    }
    state parse_prot_h_0_pre8 {
        transition select(meta._hLeft1) {
            8w0: parse_prot_1;
            default: parse_prot_h_7;
        }
    }
    state parse_prot_h_0_pre9 {
        transition select(meta._hLeft1) {
            8w0: parse_prot_1;
            default: parse_prot_h_8;
        }
    }
    state parse_prot_h_0_pre10 {
        transition select(meta._hLeft1) {
            8w0: parse_prot_1;
            default: parse_prot_h_9;
        }
    }
    state parse_prot_host_addr_src_ipv4 {
        packet.extract<prot_host_addr_ipv4_t>(hdr.prot_host_addr_src_ipv4);
        meta._addrLen2 = meta._addrLen2 + 9w32;
        packet.extract<prot_host_addr_padding_t>(hdr.prot_host_addr_padding, (bit<32>)(9w64 - (meta._addrLen2 & 9w63) & 9w63));
        meta._addrLen2 = meta._addrLen2 + (9w64 - (meta._addrLen2 & 9w63) & 9w63);
        meta._currPos3 = (bit<8>)((meta._addrLen2 >> 6) + 9w3);
        inf_0.setInvalid();
        meta_0_currenti.upDirection = meta._currenti_upDirection4;
        packet.extract<prot_i_t>(inf_0);
        meta_0_currenti.upDirection = meta._currenti_upDirection4 + (bit<1>)(hdr.prot_common.curri == (bit<8>)((meta._addrLen2 >> 6) + 9w3)) * inf_0.upDirection;
        hdr.prot_inf_0 = inf_0;
        meta._hLeft1 = inf_0.segLen;
        meta._currPos3 = (bit<8>)((meta._addrLen2 >> 6) + 9w3) + 8w1;
        meta._currenti_upDirection4 = meta._currenti_upDirection4 + (bit<1>)(hdr.prot_common.curri == (bit<8>)((meta._addrLen2 >> 6) + 9w3)) * inf_0.upDirection;
        transition parse_prot_h_0_pre;
    }
    state parse_prot_inf_1 {
        inf_0.setInvalid();
        meta_0_currenti.upDirection = meta._currenti_upDirection4;
        packet.extract<prot_i_t>(inf_0);
        meta_0_currenti.upDirection = meta._currenti_upDirection4 + (bit<1>)(hdr.prot_common.curri == meta._currPos3) * inf_0.upDirection;
        hdr.prot_inf_1 = inf_0;
        meta._hLeft1 = inf_0.segLen;
        meta._currPos3 = meta._currPos3 + 8w1;
        meta._currenti_upDirection4 = meta_0_currenti.upDirection;
        transition accept;
    }
    state start {
        packet.extract<preamble_t>(hdr.preamble);
        packet.extract<prot_common_t>(hdr.prot_common);
        packet.extract<prot_addr_common_t>(hdr.prot_addr_common);
        meta._headerLen0 = hdr.prot_common.hdrLen;
        packet.extract<prot_host_addr_ipv4_t>(hdr.prot_host_addr_dst_ipv4);
        meta._addrLen2 = 9w32;
        transition select(hdr.prot_common.srcType) {
            6w0x1: parse_prot_host_addr_src_ipv4;
            default: noMatch;
        }
    }
}

control PROTVerifyChecksum(inout headers hdr, inout metadata meta) {
    apply {
    }
}

control PROTIngress(inout headers hdr, inout metadata meta, inout standard_metadata_t standard_metadata) {
    @hidden action issue1879bmv2l212() {
        mark_to_drop(standard_metadata);
    }
    @hidden table tbl_issue1879bmv2l212 {
        actions = {
            issue1879bmv2l212();
        }
        const default_action = issue1879bmv2l212();
    }
    apply {
        if (meta._currenti_upDirection4 == 1w0) {
            tbl_issue1879bmv2l212.apply();
        }
    }
}

control PROTEgress(inout headers hdr, inout metadata meta, inout standard_metadata_t standard_metadata) {
    apply {
    }
}

control PROTComputeChecksum(inout headers hdr, inout metadata meta) {
    apply {
    }
}

control PROTDeparser(packet_out packet, in headers hdr) {
    apply {
        packet.emit<preamble_t>(hdr.preamble);
        packet.emit<prot_common_t>(hdr.prot_common);
        packet.emit<prot_addr_common_t>(hdr.prot_addr_common);
        packet.emit<prot_host_addr_ipv4_t>(hdr.prot_host_addr_dst_ipv4);
        packet.emit<prot_host_addr_ipv4_t>(hdr.prot_host_addr_src_ipv4);
        packet.emit<prot_host_addr_padding_t>(hdr.prot_host_addr_padding);
        packet.emit<prot_i_t>(hdr.prot_inf_0);
        packet.emit<prot_h_t>(hdr.prot_h_0[0]);
        packet.emit<prot_h_t>(hdr.prot_h_0[1]);
        packet.emit<prot_h_t>(hdr.prot_h_0[2]);
        packet.emit<prot_h_t>(hdr.prot_h_0[3]);
        packet.emit<prot_h_t>(hdr.prot_h_0[4]);
        packet.emit<prot_h_t>(hdr.prot_h_0[5]);
        packet.emit<prot_h_t>(hdr.prot_h_0[6]);
        packet.emit<prot_h_t>(hdr.prot_h_0[7]);
        packet.emit<prot_h_t>(hdr.prot_h_0[8]);
        packet.emit<prot_h_t>(hdr.prot_h_0[9]);
        packet.emit<prot_i_t>(hdr.prot_inf_1);
    }
}

V1Switch<headers, metadata>(PROTParser(), PROTVerifyChecksum(), PROTIngress(), PROTEgress(), PROTComputeChecksum(), PROTDeparser()) main;
