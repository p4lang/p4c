/*
 * SPDX-FileCopyrightText: 2026 Mojatatu Networks
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Simple bidirectional IPv4/TCP flow tracker for PNA/TC.
 *
 * Supports only IPv4 TCP without IPv4 options, TCP options or fragments.
 * The flow table is keyed by a canonical (direction-independent) tuple, so
 * the SYN and the returning SYN-ACK reach the same entry.  The entry's action
 * parameters carry the TCP state and the direction that created the entry:
 * a SYN miss learns the entry as ONE_DIRECTION_SEEN, then the reverse SYN-ACK
 * updates it to ESTABLISHED in place using the keyed entry operations.
 */

#include <core.p4>
#include <tc/pna.p4>
#include <tc/pna_ext_keyed_entry.p4>

// Default P4TC timer profiles: 0=30s, 1=60s, 2=90s, 3=120s.
const ExpireTimeProfileId_t PROFILE_TCP_NEW = (ExpireTimeProfileId_t)1;
const ExpireTimeProfileId_t PROFILE_TCP_ESTABLISHED = (ExpireTimeProfileId_t)2;

const bit<8> TCP_SYN = 8w0x02;
const bit<8> TCP_SYN_ACK = 8w0x12;

const bit<8> STATE_NONE = 8w0;
const bit<8> STATE_ONE_DIRECTION_SEEN = 8w1;
const bit<8> STATE_ESTABLISHED = 8w2;

header ethernet_t {
    bit<48> dstAddr;
    bit<48> srcAddr;
    bit<16> etherType;
}

header ipv4_t {
    bit<4> version;
    bit<4> ihl;
    bit<8> diffserv;
    bit<16> totalLen;
    bit<16> identification;
    bit<3> flags;
    bit<13> fragOffset;
    bit<8> ttl;
    bit<8> protocol;
    bit<16> hdrChecksum;
    bit<32> srcAddr;
    bit<32> dstAddr;
}

header tcp_t {
    bit<16> srcPort;
    bit<16> dstPort;
    bit<32> seqNo;
    bit<32> ackNo;
    bit<4> dataOffset;
    bit<4> reserved;
    bit<8> flags;
    bit<16> window;
    bit<16> checksum;
    bit<16> urgentPtr;
}

struct headers_t {
    ethernet_t ethernet;
    ipv4_t ipv4;
    tcp_t tcp;
}

struct flow_key_t {
    bit<32> srcAddr;
    bit<32> dstAddr;
    bit<16> srcPort;
    bit<16> dstPort;
}

struct track_params_t {
    bit<8> state;
    bit<8> direction;
}

struct metadata_t {
    flow_key_t flow;
    bit<8> direction;
    bit<8> state;
    bit<8> add_status;
    bit<8> read_status;
    bit<8> write_status;
    bit<8> expire_status;
}

parser Parser(
    packet_in pkt,
    out headers_t hdr,
    inout metadata_t meta,
    in pna_main_parser_input_metadata_t istd)
{
    state start {
        pkt.extract(hdr.ethernet);
        transition select(hdr.ethernet.etherType) {
            16w0x0800: parse_ipv4;
            default: reject;
        }
    }

    state parse_ipv4 {
        pkt.extract(hdr.ipv4);
        verify(hdr.ipv4.version == 4w4, error.NoMatch);
        verify(hdr.ipv4.ihl == 4w5, error.NoMatch);
        verify(hdr.ipv4.protocol == 8w6, error.NoMatch);
        verify(hdr.ipv4.fragOffset == 13w0, error.NoMatch);
        verify((hdr.ipv4.flags & 3w1) == 3w0, error.NoMatch);
        transition parse_tcp;
    }

    state parse_tcp {
        pkt.extract(hdr.tcp);
        verify(hdr.tcp.dataOffset == 4w5, error.NoMatch);
        transition accept;
    }
}

control Ingress(
    inout headers_t hdr,
    inout metadata_t meta,
    in pna_main_input_metadata_t istd,
    inout pna_main_output_metadata_t ostd)
{
    action track(bit<8> state, bit<8> direction) {
        meta.state = state;
        if (state == STATE_ONE_DIRECTION_SEEN &&
            direction != meta.direction &&
            hdr.tcp.flags == TCP_SYN_ACK) {
            track_params_t params = {state = 8w0, direction = 8w0};
            ReadEntryStatus_t rs = read_entry_by_key(meta.flow, "track", params);
            meta.read_status = (bit<8>)rs;
            if (rs == READ_ENTRY_SUCCESS) {
                params.state = STATE_ESTABLISHED;
                WriteEntryStatus_t ws = write_entry_by_key(
                    meta.flow, "track", params, PROFILE_TCP_ESTABLISHED);
                meta.write_status = (bit<8>)ws;
                if (ws == WRITE_ENTRY_SUCCESS) {
                    SetEntryExpireStatus_t es =
                        set_entry_expire_time_by_key(meta.flow, PROFILE_TCP_ESTABLISHED);
                    meta.expire_status = (bit<8>)es;
                    meta.state = STATE_ESTABLISHED;
                }
            }
        }
    }

    action default_act() {
        meta.state = STATE_NONE;
        meta.add_status = (bit<8>)ADD_ENTRY_NOT_DONE;
        if (hdr.tcp.flags == TCP_SYN) {
            meta.add_status = (bit<8>)add_entry(
                action_name = "track",
                action_params = (track_params_t){
                    state = STATE_ONE_DIRECTION_SEEN,
                    direction = meta.direction
                },
                expire_time_profile_id = PROFILE_TCP_NEW);
            meta.state = STATE_ONE_DIRECTION_SEEN;
        }
    }

    @tc_acl("CRUS:CRUXP")
    table flow_tbl {
        key = {
            meta.flow.srcAddr : exact;
            meta.flow.dstAddr : exact;
            meta.flow.srcPort : exact;
            meta.flow.dstPort : exact;
        }
        actions = {
            track;
            default_act;
        }
        default_action = default_act();
        size = 1024;
        add_on_miss = true;
    }

    apply {
        if (istd.parser_error != error.NoError ||
            !hdr.ipv4.isValid() || !hdr.tcp.isValid()) {
            drop_packet();
            return;
        }

        // Canonicalize the bidirectional flow tuple.
        bit<32> srcAddr = hdr.ipv4.srcAddr;
        bit<32> dstAddr = hdr.ipv4.dstAddr;
        bit<16> srcPort = hdr.tcp.srcPort;
        bit<16> dstPort = hdr.tcp.dstPort;
        if (srcAddr < dstAddr || (srcAddr == dstAddr && srcPort < dstPort)) {
            meta.flow.srcAddr = srcAddr;
            meta.flow.dstAddr = dstAddr;
            meta.flow.srcPort = srcPort;
            meta.flow.dstPort = dstPort;
            meta.direction = 8w0;
        } else {
            meta.flow.srcAddr = dstAddr;
            meta.flow.dstAddr = srcAddr;
            meta.flow.srcPort = dstPort;
            meta.flow.dstPort = srcPort;
            meta.direction = 8w1;
        }

        flow_tbl.apply();
        hdr.ipv4.diffserv = meta.state;
        send_to_port(istd.input_port);
    }
}

control Deparser(
    packet_out pkt,
    inout headers_t hdr,
    in metadata_t meta,
    in pna_main_output_metadata_t ostd)
{
    apply {
        pkt.emit(hdr.ethernet);
        pkt.emit(hdr.ipv4);
        pkt.emit(hdr.tcp);
    }
}

PNA_NIC(Parser(), Ingress(), Deparser()) main;
