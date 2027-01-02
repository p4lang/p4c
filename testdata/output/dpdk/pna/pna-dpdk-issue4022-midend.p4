#include <core.p4>
#include <dpdk/pna.p4>

header eth_h {
    bit<48> dst_addr;
    bit<48> src_addr;
    bit<16> ether_type;
}

struct header_t {
    eth_h eth;
}

struct metadata_t {
}

parser MainParser(packet_in pkt, out header_t hdr, inout metadata_t meta, in pna_main_parser_input_metadata_t istd) {
    state start {
        pkt.extract<eth_h>(hdr.eth);
        transition accept;
    }
}

control PreControl(in header_t hdr, inout metadata_t meta, in pna_pre_input_metadata_t istd, inout pna_pre_output_metadata_t ostd) {
    apply {
    }
}

control MainControl(inout header_t hdr, inout metadata_t meta, in pna_main_input_metadata_t istd, inout pna_main_output_metadata_t ostd) {
    @name("MainControl.forward") action forward(@name("port") bit<32> port) {
        send_to_port(port);
    }
    @name("MainControl.drop") action drop() {
        drop_packet();
    }
    @name("MainControl.forwarding") table forwarding_0 {
        key = {
            hdr.eth.dst_addr: exact @name("hdr.eth.dst_addr");
        }
        actions = {
            forward();
            drop();
        }
        const default_action = drop();
        const entries = {
                        48w0x20000000000 : forward(32w0);
                        48w0x20000000001 : forward(32w1);
        }
    }
    apply {
        forwarding_0.apply();
    }
}

control MainDeparser(packet_out pkt, in header_t hdr, in metadata_t meta, in pna_main_output_metadata_t ostd) {
    @hidden action pnadpdkissue4022l66() {
        pkt.emit<eth_h>(hdr.eth);
    }
    @hidden table tbl_pnadpdkissue4022l66 {
        actions = {
            pnadpdkissue4022l66();
        }
        const default_action = pnadpdkissue4022l66();
    }
    apply {
        tbl_pnadpdkissue4022l66.apply();
    }
}

PNA_NIC<header_t, metadata_t, header_t, metadata_t>(MainParser(), PreControl(), MainControl(), MainDeparser()) main;
