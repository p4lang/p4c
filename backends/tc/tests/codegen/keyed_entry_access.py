#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Mojatatu Networks
#
# SPDX-License-Identifier: Apache-2.0
"""Lower PNA's keyed entry operations: read_entry_by_key and the keyed expiry
writes.

Every other data-plane entry operation PNA defines acts on the entry the packet
matched, or on the key that just missed.  The three externs exercised here name
a *different* entry by key: ``read_entry_by_key`` reports one entry's action
parameters without running the action, and ``set_entry_expire_time_by_key`` /
``_if`` move one entry's expiry profile.  Before this lowering the front end
accepted all three and the backend emitted nothing, so a program that read a
peer entry silently acted on an uninitialised value.

Each case compiles a small program and checks the emitted control block: that the
read uses the lookup that does not count as a use of the entry it finds, that the
key is built from the caller's struct with the table's own byte order, that each
status the externs define is reachable, and that a write maps the target's
refusals onto it.  Mutations of each emitted block must be rejected, so the
checks are not vacuous.

Compilation of four programs that the structural match must refuse closes the
other direction: a key the compiler accepts must describe an entry the program
can actually name.
"""

import argparse
import json
import platform
import re
import sys
import tempfile
from pathlib import Path

from tc_common import ROOT, bpf_frame, execute

FRAME_LIMIT = 512
SCOPE = (
    "emitted control block and parser header of compiled programs, with Clang's "
    "reported stack frame; compile and text only, no BPF load and no packet executed"
)

FIXTURE = """\
#include <core.p4>
#include <tc/pna.p4>
#include <tc/pna_ext_keyed_entry.p4>

header ethernet_t {
    bit<48> dstAddr;
    bit<48> srcAddr;
    bit<16> etherType;
}

header ipv4_t {
    bit<4>  version;
    bit<4>  ihl;
    bit<8>  diffserv;
    bit<16> totalLen;
    bit<16> identification;
    bit<3>  flags;
    bit<13> fragOffset;
    bit<8>  ttl;
    bit<8>  protocol;
    bit<16> hdrChecksum;
    bit<32> srcAddr;
    bit<32> dstAddr;
}

struct headers_t {
    ethernet_t ethernet;
    ipv4_t     ipv4;
}

/* A value a table key can be built from.  The members mirror the table's key
 * fields by name, type and order; the first one is deliberately unannotated,
 * so the caller's value is held host-order and the key needs the table's own
 * network-order encoding. */
struct peer_key_t {
    bit<32> dstAddr;
    bit<32> srcAddr;
}

struct peer_args_t {
    bit<8> role;
}

/* The same shape with an encoding the action declares: the stored value is
 * network-order, and a caller member that is unannotated holds host-order, so
 * the two crossings the read and the write each make are visible in the code. */
struct peer_net_args_t {
    bit<32> addr;
}

/* The same crossing where the value is held as a byte array rather than a
 * machine scalar: bit<48> is u8[6], so an encoding change reverses the six
 * bytes instead of swapping a register value. */
struct peer_mac_args_t {
    bit<48> dmac;
}

struct peer_pair_args_t {
    bit<48>  dmac;
    PortId_t port;
}

%(extra)s
struct main_metadata_t {
    bit<8> stage;
    peer_args_t peer;
%(metadata)s
}

const ExpireTimeProfileId_t PROFILE_CLOSE = (ExpireTimeProfileId_t) 2;

parser MainParserImpl(
    packet_in pkt,
    out   headers_t hdr,
    inout main_metadata_t main_meta,
    in    pna_main_parser_input_metadata_t istd)
{
    state start {
        pkt.extract(hdr.ethernet);
        transition select(hdr.ethernet.etherType) {
            0x0800  : parse_ipv4;
            default : accept;
        }
    }
    state parse_ipv4 {
        pkt.extract(hdr.ipv4);
        transition accept;
    }
}

control MainControlImpl(
    inout headers_t hdr,
    inout main_metadata_t user_meta,
    in    pna_main_input_metadata_t istd,
    inout pna_main_output_metadata_t ostd)
{
    action peer(bit<8> role) {
        user_meta.stage = role;
    }

    action peer_net(@tc_type("ipv4") bit<32> addr) {
        user_meta.stage = (bit<8>)addr;
    }

    action peer_mac(@tc_type("macaddr") bit<48> dmac) {
        user_meta.stage = (bit<8>)dmac;
    }

    action peer_pair(@tc_type("macaddr") bit<48> dmac, @tc_type("dev") PortId_t port) {
        hdr.ethernet.srcAddr = dmac;
    }

    action probe() {
%(body)s
    }

    action dflt_route_drop() {
        drop_packet();
    }

    @tc_acl("CRUS:CRUXP") table ipv4_tbl {
        key = {
            hdr.ipv4.dstAddr : exact @tc_type("ipv4");
            hdr.ipv4.srcAddr : exact;
        }
        actions = {
            peer;
            peer_net;
            peer_mac;
            peer_pair;
            probe;
            dflt_route_drop;
%(actions_extra)s
        }
        default_action = dflt_route_drop;
        pna_idle_timeout = PNA_IdleTimeout_t.NOTIFY_CONTROL;
    }

    apply {
%(apply_extra)s
        if (hdr.ipv4.isValid()) {
            ipv4_tbl.apply();
        }
    }
}

control MainDeparserImpl(
    packet_out pkt,
    inout headers_t hdr,
    in main_metadata_t user_meta,
    in pna_main_output_metadata_t ostd)
{
    apply {
        pkt.emit(hdr.ethernet);
        pkt.emit(hdr.ipv4);
    }
}

PNA_NIC(
    MainParserImpl(),
    MainControlImpl(),
    MainDeparserImpl()
    ) main;
"""

NO_TOUCH_CALL = re.compile(
    r"bpf_p4tc_tbl_read_no_touch\(skb, &p4tc_keyed_read_params, "
    r"sizeof\(p4tc_keyed_read_params\), &p4tc_keyed_read_key, "
    r"sizeof\(p4tc_keyed_read_key\)\)"
)
TOUCHING_CALL = re.compile(r"bpf_p4tc_tbl_read\(skb,")
UPDATE_CALL = re.compile(
    r"bpf_p4tc_entry_update\(skb, update_params, sizeof\(\*update_params\), "
    r"&p4tc_keyed_\w+_key, sizeof\(p4tc_keyed_\w+_key\)\)"
)
# A write that named the matched entry instead of the caller's key would move the
# age of the wrong entry, which is the whole difference from set_entry_expire_time.
MATCHED_KEY_UPDATE = re.compile(
    r"bpf_p4tc_entry_update\(skb, update_params, sizeof\(\*update_params\), &key, "
    r"sizeof\(key\)\)"
)
MEMBER = re.compile(r"struct p4tc_table_entry_create_bpf_params__local\s+p4tc_create_params;")

# The read reports all three outcomes, and the two failure ones apart.
READ_STATUSES = re.compile(
    r"= P4TC_READ_ENTRY_NOT_FOUND;.*?"
    r"if \(p4tc_keyed_read_value->action == "
    r"MAINCONTROLIMPL_IPV4_TBL_ACT_MAINCONTROLIMPL_PEER\) \{\s*"
    r"(?P<success>[^}]*)\}\s*else \{\s*"
    r"[^=]*= P4TC_READ_ENTRY_ACTION_MISMATCH;",
    re.DOTALL,
)
READ_PARAMS = re.compile(
    r"user_meta->peer\.role = " r"p4tc_keyed_read_value->u\.MainControlImpl_peer\.role;"
)
# The key's first field takes the table's network-order encoding, because the
# caller's member holds a plain value.
KEY_SWAP = re.compile(r"p4tc_keyed_read_key\.field0 = bpf_htonl\(user_meta->k\.dstAddr\);")
KEY_PLAIN = re.compile(r"p4tc_keyed_read_key\.field1 = user_meta->k\.srcAddr;")
KEY_UPDATE_SWAP = re.compile(r"p4tc_keyed_\w+_key\.field0 = bpf_htonl\(user_meta->k\.dstAddr\);")

WRITE_STATUSES = re.compile(
    r"int p4tc_keyed_status = " + UPDATE_CALL.pattern + r";\s*"
    r"\w+ = p4tc_keyed_status == 0 \? P4TC_SET_ENTRY_EXPIRE_SUCCESS\s*"
    r": p4tc_keyed_status == -ENOENT \? P4TC_SET_ENTRY_EXPIRE_NOT_FOUND\s*"
    r": p4tc_keyed_status == -EINVAL \? P4TC_SET_ENTRY_EXPIRE_NOT_DYNAMIC\s*"
    r": p4tc_keyed_status == -EPERM \? P4TC_SET_ENTRY_EXPIRE_NOT_PERMITTED\s*"
    r": P4TC_SET_ENTRY_EXPIRE_ERROR;"
)

# The parameter write names the action it stores, so the update cannot degrade
# into an ageing-only one, and it stores the caller's parameter values.
WRITE_ENTRY_PARAMS = re.compile(
    r"update_act_bpf_val->u\.MainControlImpl_peer\.role = " r"user_meta->peer\.role;"
)
WRITE_ENTRY_ACTION = re.compile(
    r"update_act_bpf_val->action = " r"MAINCONTROLIMPL_IPV4_TBL_ACT_MAINCONTROLIMPL_PEER;"
)
WRITE_ENTRY_PROFILE = re.compile(r"update_params->profile_id = user_meta->profile;")
WRITE_ENTRY_STATUSES = re.compile(
    r"int p4tc_keyed_status = " + UPDATE_CALL.pattern + r";\s*"
    r"\w+ = p4tc_keyed_status == 0 \? P4TC_WRITE_ENTRY_SUCCESS\s*"
    r": p4tc_keyed_status == -ENOENT \? P4TC_WRITE_ENTRY_NOT_FOUND\s*"
    r": p4tc_keyed_status == -EPERM \? P4TC_WRITE_ENTRY_NOT_PERMITTED\s*"
    r": p4tc_keyed_status == -ENOSPC \? P4TC_WRITE_ENTRY_NO_INSTANCE"
)

CONDITIONAL_WRITE = re.compile(
    r"if \(hdr->ipv4\.protocol==6\) \{.*?"
    r"int p4tc_keyed_status = .*?"
    r"\}\s*else \{\s*\w+ = P4TC_SET_ENTRY_EXPIRE_SKIPPED;",
    re.DOTALL,
)

# The key member the positive cases call through.
DEFAULT_KEY = "    peer_key_t k;\n"

WRITE_METADATA = DEFAULT_KEY + "    ExpireTimeProfileId_t profile;\n"

# A parameter the action declares network-order, read into an unannotated
# caller member: the value crosses from the stored encoding to the caller's.
NET_PARAM_READ = re.compile(
    r"user_meta->net_args\.addr = "
    r"bpf_ntohl\(p4tc_keyed_read_value->u\.MainControlImpl_peer_net\.addr\);"
)
# The same parameter written from an unannotated caller member: the value
# crosses the other way, so the call is the mirror of the read.
NET_PARAM_WRITE = re.compile(
    r"update_act_bpf_val->u\.MainControlImpl_peer_net\.addr = "
    r"bpf_htonl\(user_meta->net_args\.addr\);"
)
# The same two crossings for a value held as a byte array: the copy runs through
# getPrimitive/storePrimitive, and the swap acts on the loaded value shifted into
# the significant end of its 64-bit register, which reverses the stored bytes.
MAC_PARAM_READ = re.compile(
    r"storePrimitive64\(\(u8 \*\)&user_meta->mac_args\.dmac, 48, "
    r"ntohll\(getPrimitive64\(\(u8 \*\)"
    r"p4tc_keyed_read_value->u\.MainControlImpl_peer_mac\.dmac, 48\) << 16\)\);"
)
MAC_PARAM_WRITE = re.compile(
    r"storePrimitive64\(\(u8 \*\)&update_act_bpf_val->u\.MainControlImpl_peer_mac\.dmac, 48, "
    r"bpf_htonll\(getPrimitive64\(\(u8 \*\)user_meta->mac_args\.dmac, 48\)\) >> 16\);"
)
MAC_PAIR_WRITE = re.compile(
    r"storePrimitive64\(\(u8 \*\)&update_act_bpf_val->u\.MainControlImpl_peer_pair\.dmac, 48, "
    r"bpf_htonll\(getPrimitive64\(\(u8 \*\)user_meta->mac_args\.dmac, 48\)\) >> 16\);"
)
MAC_PARAM_WRITE_LITERAL = re.compile(
    r"storePrimitive64\(\(u8 \*\)&update_act_bpf_val->u\.MainControlImpl_peer_mac\.dmac, 48, "
    r"bpf_htonll\(0x112233445566\) >> 16\);"
)
KEY_LITERAL_SWAP = re.compile(r"p4tc_keyed_read_key\.field0 = bpf_htonl\(hdr->ipv4\.srcAddr\);")
KEY_LITERAL_PLAIN = re.compile(r"p4tc_keyed_read_key\.field1 = hdr->ipv4\.dstAddr;")
LITERAL_POINTER = re.compile(r"getPrimitive(?:32|64)\(\(u8 \*\)0x")
NET_METADATA = DEFAULT_KEY + "    peer_net_args_t net_args;\n"
MAC_METADATA = DEFAULT_KEY + "    peer_mac_args_t mac_args;\n"

# The same shape checks, with the other action's identifier: the status split and
# the named action are what these pin, so they are spelled out per action rather
# than loosened to match any action.
PEER_ACT = "MAINCONTROLIMPL_IPV4_TBL_ACT_MAINCONTROLIMPL_PEER"
PEER_NET_ACT = "MAINCONTROLIMPL_IPV4_TBL_ACT_MAINCONTROLIMPL_PEER_NET"
READ_STATUSES_NET = re.compile(
    READ_STATUSES.pattern.replace(PEER_ACT, PEER_NET_ACT), READ_STATUSES.flags
)
WRITE_ENTRY_ACTION_NET = re.compile(
    WRITE_ENTRY_ACTION.pattern.replace(PEER_ACT, PEER_NET_ACT), WRITE_ENTRY_ACTION.flags
)
PEER_MAC_ACT = "MAINCONTROLIMPL_IPV4_TBL_ACT_MAINCONTROLIMPL_PEER_MAC"
READ_STATUSES_MAC = re.compile(
    READ_STATUSES.pattern.replace(PEER_ACT, PEER_MAC_ACT), READ_STATUSES.flags
)
WRITE_ENTRY_ACTION_MAC = re.compile(
    WRITE_ENTRY_ACTION.pattern.replace(PEER_ACT, PEER_MAC_ACT), WRITE_ENTRY_ACTION.flags
)

CASES = {
    "read": {
        "body": """\
        user_meta.k.dstAddr = hdr.ipv4.srcAddr;
        user_meta.k.srcAddr = hdr.ipv4.dstAddr;
        ReadEntryStatus_t status = read_entry_by_key(user_meta.k, "peer", user_meta.peer);
        user_meta.stage = (bit<8>)status;""",
        "expects": [NO_TOUCH_CALL, READ_STATUSES, READ_PARAMS, KEY_SWAP, KEY_PLAIN],
        "forbids": [UPDATE_CALL, MATCHED_KEY_UPDATE],
        "touching": 1,
        "reads": 1,
        "updates": 0,
        "member": False,
        "metadata": DEFAULT_KEY,
        "apply_extra": "",
    },
    "write": {
        "body": """\
        user_meta.k.dstAddr = hdr.ipv4.srcAddr;
        user_meta.k.srcAddr = hdr.ipv4.dstAddr;
        SetEntryExpireStatus_t status =
            set_entry_expire_time_by_key(user_meta.k, PROFILE_CLOSE);
        user_meta.stage = (bit<8>)status;""",
        "expects": [UPDATE_CALL, KEY_UPDATE_SWAP, WRITE_STATUSES],
        "forbids": [NO_TOUCH_CALL, MATCHED_KEY_UPDATE],
        "touching": 1,
        "reads": 0,
        "updates": 1,
        "member": True,
        "metadata": DEFAULT_KEY,
        "apply_extra": "",
    },
    "write-if": {
        "body": """\
        user_meta.k.dstAddr = hdr.ipv4.srcAddr;
        user_meta.k.srcAddr = hdr.ipv4.dstAddr;
        SetEntryExpireStatus_t status =
            set_entry_expire_time_if_by_key(hdr.ipv4.protocol == 6, user_meta.k, PROFILE_CLOSE);
        user_meta.stage = (bit<8>)status;""",
        "expects": [CONDITIONAL_WRITE, KEY_UPDATE_SWAP],
        "forbids": [MATCHED_KEY_UPDATE],
        "touching": 1,
        "reads": 0,
        "updates": 1,
        "member": True,
        "metadata": DEFAULT_KEY,
        "apply_extra": "",
    },
    # The parameter write: the caller's values stored under the named action, the
    # action named, and the profile taken from the operand.
    "write-entry": {
        "body": """\
        user_meta.k.dstAddr = hdr.ipv4.srcAddr;
        user_meta.k.srcAddr = hdr.ipv4.dstAddr;
        WriteEntryStatus_t status =
            write_entry_by_key(user_meta.k, "peer", user_meta.peer, user_meta.profile);
        user_meta.stage = (bit<8>)status;""",
        "expects": [
            UPDATE_CALL,
            KEY_UPDATE_SWAP,
            WRITE_ENTRY_PARAMS,
            WRITE_ENTRY_ACTION,
            WRITE_ENTRY_PROFILE,
            WRITE_ENTRY_STATUSES,
        ],
        "forbids": [NO_TOUCH_CALL, MATCHED_KEY_UPDATE],
        "touching": 1,
        "reads": 0,
        "updates": 1,
        "member": True,
        "metadata": WRITE_METADATA,
        "apply_extra": "",
    },
    # A parameter whose action declares network-order, read into an unannotated
    # member: without the conversion the caller would hold a byte-swapped value.
    "read-network": {
        "body": """\
        user_meta.k.dstAddr = hdr.ipv4.srcAddr;
        user_meta.k.srcAddr = hdr.ipv4.dstAddr;
        ReadEntryStatus_t status =
            read_entry_by_key(user_meta.k, "peer_net", user_meta.net_args);
        user_meta.stage = (bit<8>)status;""",
        "expects": [NO_TOUCH_CALL, READ_STATUSES_NET, NET_PARAM_READ, KEY_SWAP, KEY_PLAIN],
        "forbids": [UPDATE_CALL, MATCHED_KEY_UPDATE],
        "touching": 1,
        "reads": 1,
        "updates": 0,
        "member": False,
        "metadata": NET_METADATA,
        "apply_extra": "",
    },
    # The mirror: the same parameter written from an unannotated member crosses
    # back into the stored encoding.
    "write-entry-network": {
        "body": """\
        user_meta.k.dstAddr = hdr.ipv4.srcAddr;
        user_meta.k.srcAddr = hdr.ipv4.dstAddr;
        WriteEntryStatus_t status = write_entry_by_key(
            user_meta.k, "peer_net", user_meta.net_args, user_meta.profile);
        user_meta.stage = (bit<8>)status;""",
        "expects": [
            UPDATE_CALL,
            KEY_UPDATE_SWAP,
            NET_PARAM_WRITE,
            WRITE_ENTRY_ACTION_NET,
            WRITE_ENTRY_PROFILE,
            WRITE_ENTRY_STATUSES,
        ],
        "forbids": [NO_TOUCH_CALL, MATCHED_KEY_UPDATE],
        "touching": 1,
        "reads": 0,
        "updates": 1,
        "member": True,
        "metadata": NET_METADATA + "    ExpireTimeProfileId_t profile;\n",
        "apply_extra": "",
    },
    # The same crossing where the value is a byte array: the read reverses the
    # six stored bytes into the caller's host-order member.
    "read-entry-mac": {
        "body": """\
        user_meta.k.dstAddr = hdr.ipv4.srcAddr;
        user_meta.k.srcAddr = hdr.ipv4.dstAddr;
        ReadEntryStatus_t status =
            read_entry_by_key(user_meta.k, "peer_mac", user_meta.mac_args);
        user_meta.stage = (bit<8>)status;""",
        "expects": [NO_TOUCH_CALL, READ_STATUSES_MAC, MAC_PARAM_READ, KEY_SWAP, KEY_PLAIN],
        "forbids": [UPDATE_CALL, MATCHED_KEY_UPDATE],
        "touching": 1,
        "reads": 1,
        "updates": 0,
        "member": False,
        "metadata": MAC_METADATA,
        "apply_extra": "",
    },
    # The mirror: the caller's host-order bytes reversed back into the stored
    # network-order encoding on the write.
    "write-entry-mac": {
        "body": """\
        user_meta.k.dstAddr = hdr.ipv4.srcAddr;
        user_meta.k.srcAddr = hdr.ipv4.dstAddr;
        WriteEntryStatus_t status = write_entry_by_key(
            user_meta.k, "peer_mac", user_meta.mac_args, user_meta.profile);
        user_meta.stage = (bit<8>)status;""",
        "expects": [
            UPDATE_CALL,
            KEY_UPDATE_SWAP,
            MAC_PARAM_WRITE,
            WRITE_ENTRY_PROFILE,
            WRITE_ENTRY_STATUSES,
        ],
        "forbids": [NO_TOUCH_CALL, MATCHED_KEY_UPDATE],
        "touching": 1,
        "reads": 0,
        "updates": 1,
        "member": True,
        "metadata": MAC_METADATA + "    ExpireTimeProfileId_t profile;\n",
        "apply_extra": "",
    },
    # A local key struct becomes a struct literal after copy propagation: the
    # key still takes the values its field names select.
    "read-struct-literal-key": {
        "body": """\
        peer_key_t local_key = {srcAddr = hdr.ipv4.dstAddr, dstAddr = hdr.ipv4.srcAddr};
        ReadEntryStatus_t status = read_entry_by_key(local_key, "peer", user_meta.peer);
        user_meta.stage = (bit<8>)status;""",
        "expects": [
            NO_TOUCH_CALL,
            READ_STATUSES,
            READ_PARAMS,
            KEY_LITERAL_SWAP,
            KEY_LITERAL_PLAIN,
        ],
        "forbids": [UPDATE_CALL, MATCHED_KEY_UPDATE],
        "touching": 1,
        "reads": 1,
        "updates": 0,
        "member": False,
        "metadata": DEFAULT_KEY,
        "apply_extra": "",
    },
    # A literal value for a byte-array parameter is a scalar value, not the
    # address of storage.
    "write-entry-mac-literal": {
        "body": """\
        WriteEntryStatus_t status = write_entry_by_key(
            user_meta.k, "peer_mac", (peer_mac_args_t){dmac = 48w0x112233445566},
            user_meta.profile);
        user_meta.stage = (bit<8>)status;""",
        "expects": [
            UPDATE_CALL,
            KEY_UPDATE_SWAP,
            MAC_PARAM_WRITE_LITERAL,
            WRITE_ENTRY_PROFILE,
            WRITE_ENTRY_STATUSES,
        ],
        "forbids": [NO_TOUCH_CALL, MATCHED_KEY_UPDATE, LITERAL_POINTER],
        "touching": 1,
        "reads": 0,
        "updates": 1,
        "member": True,
        "metadata": WRITE_METADATA,
        "apply_extra": "",
    },
    # The values come from a reordered literal: the copy takes the value the
    # field names, not the one at the field's position.
    "write-entry-mac-reordered": {
        "body": """\
        user_meta.k.dstAddr = hdr.ipv4.srcAddr;
        {
            peer_pair_args_t tv = {port = (PortId_t) 1, dmac = user_meta.mac_args.dmac};
            WriteEntryStatus_t ws2 =
                write_entry_by_key(user_meta.k, "peer_pair", tv, user_meta.profile);
            user_meta.stage = (bit<8>)ws2;
        }""",
        "expects": [
            UPDATE_CALL,
            KEY_UPDATE_SWAP,
            MAC_PAIR_WRITE,
            WRITE_ENTRY_PROFILE,
            WRITE_ENTRY_STATUSES,
        ],
        "forbids": [NO_TOUCH_CALL, MATCHED_KEY_UPDATE],
        "touching": 1,
        "reads": 0,
        "updates": 1,
        "member": True,
        "metadata": MAC_METADATA + "    ExpireTimeProfileId_t profile;\n",
        "apply_extra": "",
    },
}

# Programs the structural match must refuse: a key or parameter struct that
# cannot name the entry the program means is a compile-time error, not a
# silently different entry at run time.
REJECTS = {
    "key-member-renamed": {
        "body": """\
        user_meta.k.dst = hdr.ipv4.srcAddr;
        user_meta.k.srcAddr = hdr.ipv4.dstAddr;
        ReadEntryStatus_t status = read_entry_by_key(user_meta.k, "peer", user_meta.peer);
        user_meta.stage = (bit<8>)status;""",
        "metadata": "    renamed_key_t k;\n",
        "extra": """\
struct renamed_key_t {
    bit<32> dst;
    bit<32> srcAddr;
}
""",
        "apply_extra": "",
        "expected": "must be named dstAddr",
    },
    "key-member-wrong-type": {
        "body": """\
        user_meta.k.dstAddr = 0;
        user_meta.k.srcAddr = hdr.ipv4.dstAddr;
        ReadEntryStatus_t status = read_entry_by_key(user_meta.k, "peer", user_meta.peer);
        user_meta.stage = (bit<8>)status;""",
        "metadata": "    bad_key_t k;\n",
        "extra": """\
struct bad_key_t {
    bit<8> dstAddr;
    bit<32> srcAddr;
}
""",
        "apply_extra": "",
        "expected": "has type",
    },
    "params-member-renamed": {
        "body": """\
        user_meta.k.dstAddr = hdr.ipv4.srcAddr;
        user_meta.k.srcAddr = hdr.ipv4.dstAddr;
        ReadEntryStatus_t status = read_entry_by_key(user_meta.k, "peer", user_meta.bad_args);
        user_meta.stage = (bit<8>)status;""",
        "metadata": "    peer_key_t k;\n    bad_args_t bad_args;\n",
        "extra": """\
struct bad_args_t {
    bit<8> wrong;
}
""",
        "apply_extra": "",
        "expected": "must match the parameters of peer",
    },
    "encoding-contradiction": {
        "body": """\
        user_meta.k.dstAddr = hdr.ipv4.srcAddr;
        user_meta.k.srcAddr = hdr.ipv4.dstAddr;
        ReadEntryStatus_t status = read_entry_by_key(user_meta.k, "peer", user_meta.peer);
        user_meta.stage = (bit<8>)status;""",
        "metadata": "    encoded_key_t k;\n",
        "extra": """\
struct encoded_key_t {
    @tc_type("dev") bit<32> dstAddr;
    bit<32> srcAddr;
}
""",
        "apply_extra": "",
        "expected": "declares an encoding",
    },
    "write-params-member-renamed": {
        "body": """\
        user_meta.k.dstAddr = hdr.ipv4.srcAddr;
        user_meta.k.srcAddr = hdr.ipv4.dstAddr;
        WriteEntryStatus_t status =
            write_entry_by_key(user_meta.k, "peer", user_meta.bad_args, PROFILE_CLOSE);
        user_meta.stage = (bit<8>)status;""",
        "metadata": "    peer_key_t k;\n    bad_args_t bad_args;\n",
        "extra": """\
struct bad_args_t {
    bit<8> wrong;
}
""",
        "apply_extra": "",
        "expected": "must match the parameters of peer",
    },
    "read-params-encoding-contradiction": {
        "body": """\
        user_meta.k.dstAddr = hdr.ipv4.srcAddr;
        user_meta.k.srcAddr = hdr.ipv4.dstAddr;
        ReadEntryStatus_t status =
            read_entry_by_key(user_meta.k, "peer_net", user_meta.bad_net_args);
        user_meta.stage = (bit<8>)status;""",
        "metadata": "    peer_key_t k;\n    bad_net_args_t bad_net_args;\n",
        "extra": """\
struct bad_net_args_t {
    @tc_type("dev") bit<32> addr;
}
""",
        "apply_extra": "",
        "expected": "must hold the encoding that parameter",
    },
    "write-params-encoding-contradiction": {
        "body": """\
        user_meta.k.dstAddr = hdr.ipv4.srcAddr;
        user_meta.k.srcAddr = hdr.ipv4.dstAddr;
        WriteEntryStatus_t status = write_entry_by_key(
            user_meta.k, "peer_net", user_meta.bad_net_args, PROFILE_CLOSE);
        user_meta.stage = (bit<8>)status;""",
        "metadata": "    peer_key_t k;\n    bad_net_args_t bad_net_args;\n",
        "extra": """\
struct bad_net_args_t {
    @tc_type("dev") bit<32> addr;
}
""",
        "apply_extra": "",
        "expected": "must hold the encoding that parameter",
    },
    # The call sits in the control's apply, where no table anchors the key and
    # the action name it gives.  Such a program has no entry to name, so it must
    # not compile.
    "outside-table-action": {
        "body": """\
        user_meta.stage = 0;""",
        "metadata": DEFAULT_KEY,
        "extra": "",
        "apply_extra": """\
        user_meta.k.dstAddr = hdr.ipv4.srcAddr;
        user_meta.k.srcAddr = hdr.ipv4.dstAddr;
        ReadEntryStatus_t status = read_entry_by_key(user_meta.k, "peer", user_meta.peer);
""",
        "expected": "must be called from an action of the table",
    },
    "write-noaction": {
        "body": """\
        user_meta.k.dstAddr = hdr.ipv4.srcAddr;
        user_meta.k.srcAddr = hdr.ipv4.dstAddr;
        WriteEntryStatus_t status = write_entry_by_key(
            user_meta.k, "NoAction", (no_args_t){}, user_meta.profile);
        user_meta.stage = (bit<8>)status;""",
        "metadata": WRITE_METADATA,
        "extra": "struct no_args_t {}\n",
        "apply_extra": "",
        "actions_extra": "            NoAction;\n",
        "expected": "write_entry_by_key() cannot write the NoAction action",
    },
}


def compile_program(compiler, directory, text, tag="p4"):
    (directory / "case.p4").write_text(text)
    return execute(
        [compiler.resolve(), "-I", ROOT / "p4include", directory / "case.p4", "-o", directory],
        directory,
        tag,
        expect_success=False,
    )


def check(case, code, header):
    """Return the problems of one case's emitted control block and header."""
    spec = CASES[case]
    problems = []
    for pattern in spec["expects"]:
        if not pattern.search(code):
            problems.append(
                "%s: the emitted shape does not match %r" % (case, pattern.pattern[:48])
            )
    for pattern in spec["forbids"]:
        if pattern.search(code):
            problems.append("%s: the emitted block contains %r" % (case, pattern.pattern[:48]))
    reads = len(NO_TOUCH_CALL.findall(code))
    if reads != spec["reads"]:
        problems.append("%s: %d keyed read(s) emitted, expected %d" % (case, reads, spec["reads"]))
    touching = len(TOUCHING_CALL.findall(code))
    if touching != spec["touching"]:
        problems.append(
            "%s: %d entry-touching read(s) emitted, expected %d"
            % (case, touching, spec["touching"])
        )
    updates = len(UPDATE_CALL.findall(code))
    if updates != spec["updates"]:
        problems.append(
            "%s: %d keyed update(s) emitted, expected %d" % (case, updates, spec["updates"])
        )
    if spec["member"] and not MEMBER.search(header):
        problems.append("%s: hdr_md does not carry the update parameter block" % case)
    if not spec["member"] and MEMBER.search(header):
        problems.append("%s: hdr_md carries a block nothing updates" % case)
    return problems


def mutations(case, code):
    """Edits that must each be rejected, so the check is not vacuous."""
    rows = []
    if case == "read":
        rows.append(
            (
                "the read now counts as a use of the entry it finds",
                code.replace("bpf_p4tc_tbl_read_no_touch(", "bpf_p4tc_tbl_read(", 1),
            )
        )
        rows.append(
            (
                "an entry with another action reported as absent",
                code.replace(
                    "= P4TC_READ_ENTRY_ACTION_MISMATCH;", "= P4TC_READ_ENTRY_NOT_FOUND;", 1
                ),
            )
        )
        rows.append(
            (
                "the action parameters never written to the caller",
                code.replace(
                    "user_meta->peer.role = " "p4tc_keyed_read_value->u.MainControlImpl_peer.role;",
                    "",
                    1,
                ),
            )
        )
        rows.append(
            (
                "the key left in host order",
                code.replace(
                    "p4tc_keyed_read_key.field0 = bpf_htonl(user_meta->k.dstAddr);",
                    "p4tc_keyed_read_key.field0 = user_meta->k.dstAddr;",
                    1,
                ),
            )
        )
    if case == "read-network":
        rows.append(
            (
                "the stored value handed over in its own encoding",
                code.replace(
                    "bpf_ntohl(p4tc_keyed_read_value->u.MainControlImpl_peer_net.addr)",
                    "p4tc_keyed_read_value->u.MainControlImpl_peer_net.addr",
                    1,
                ),
            )
        )
    if case == "write-entry-network":
        rows.append(
            (
                "the caller's value stored without crossing to the parameter's encoding",
                code.replace("bpf_htonl(user_meta->net_args.addr)", "user_meta->net_args.addr", 1),
            )
        )
        rows.append(
            (
                "the key left in host order",
                code.replace(
                    "p4tc_keyed_write_key.field0 = bpf_htonl(user_meta->k.dstAddr);",
                    "p4tc_keyed_write_key.field0 = user_meta->k.dstAddr;",
                    1,
                ),
            )
        )
    if case == "read-entry-mac":
        rows.append(
            (
                "the stored bytes handed over in their own encoding",
                code.replace(
                    "ntohll(getPrimitive64((u8 *)"
                    "p4tc_keyed_read_value->u.MainControlImpl_peer_mac.dmac, 48) << 16)",
                    "getPrimitive64((u8 *)"
                    "p4tc_keyed_read_value->u.MainControlImpl_peer_mac.dmac, 48)",
                    1,
                ),
            )
        )
    if case == "write-entry-mac":
        rows.append(
            (
                "the caller's bytes stored without crossing to the parameter's encoding",
                code.replace(
                    "bpf_htonll(getPrimitive64((u8 *)user_meta->mac_args.dmac, 48)) >> 16",
                    "getPrimitive64((u8 *)user_meta->mac_args.dmac, 48)",
                    1,
                ),
            )
        )
    if case == "write-entry":
        rows.append(
            (
                "the action never named, so the update only re-ages",
                code.replace(
                    "update_act_bpf_val->action = "
                    "MAINCONTROLIMPL_IPV4_TBL_ACT_MAINCONTROLIMPL_PEER;",
                    "",
                    1,
                ),
            )
        )
        rows.append(
            (
                "the caller's parameters never stored",
                code.replace(
                    "update_act_bpf_val->u.MainControlImpl_peer.role = " "user_meta->peer.role;",
                    "",
                    1,
                ),
            )
        )
        rows.append(
            (
                "the profile operand ignored",
                code.replace(
                    "update_params->profile_id = user_meta->profile;",
                    "update_params->profile_id = 0;",
                    1,
                ),
            )
        )
        rows.append(
            (
                "an absent entry reported as a successful write",
                code.replace(
                    "p4tc_keyed_status == -ENOENT ? P4TC_WRITE_ENTRY_NOT_FOUND",
                    "p4tc_keyed_status == -ENOENT ? P4TC_WRITE_ENTRY_SUCCESS",
                    1,
                ),
            )
        )
        rows.append(
            (
                "an exhausted action pool reported as an absent entry",
                code.replace(
                    "p4tc_keyed_status == -ENOSPC ? P4TC_WRITE_ENTRY_NO_INSTANCE",
                    "p4tc_keyed_status == -ENOSPC ? P4TC_WRITE_ENTRY_NOT_FOUND",
                    1,
                ),
            )
        )
        rows.append(
            (
                "the key left in host order",
                code.replace(
                    "p4tc_keyed_write_key.field0 = bpf_htonl(user_meta->k.dstAddr);",
                    "p4tc_keyed_write_key.field0 = user_meta->k.dstAddr;",
                    1,
                ),
            )
        )
        rows.append(
            (
                "the read now counts as a use of the entry it finds",
                code.replace("bpf_p4tc_tbl_read_no_touch(", "bpf_p4tc_tbl_read(", 1),
            )
        )
        rows.append(
            (
                "an entry with another action reported as absent",
                code.replace(
                    "= P4TC_READ_ENTRY_ACTION_MISMATCH;", "= P4TC_READ_ENTRY_NOT_FOUND;", 1
                ),
            )
        )
        rows.append(
            (
                "the action parameters never written to the caller",
                code.replace(
                    "user_meta->peer.role = " "p4tc_keyed_read_value->u.MainControlImpl_peer.role;",
                    "",
                    1,
                ),
            )
        )
        rows.append(
            (
                "the key left in host order",
                code.replace(
                    "p4tc_keyed_read_key.field0 = bpf_htonl(user_meta->k.dstAddr);",
                    "p4tc_keyed_read_key.field0 = user_meta->k.dstAddr;",
                    1,
                ),
            )
        )
    if case == "write":
        rows.append(
            (
                "the key replaced by the matched entry's",
                code.replace(
                    "&p4tc_keyed_update_key, sizeof(p4tc_keyed_update_key))",
                    "&key, sizeof(key))",
                    1,
                ),
            )
        )
        rows.append(
            (
                "an absent entry reported as a successful write",
                code.replace(
                    "p4tc_keyed_status == -ENOENT ? P4TC_SET_ENTRY_EXPIRE_NOT_FOUND",
                    "p4tc_keyed_status == -ENOENT ? P4TC_SET_ENTRY_EXPIRE_SUCCESS",
                    1,
                ),
            )
        )
        rows.append(
            (
                "a write that cannot age reported as success",
                code.replace(
                    "p4tc_keyed_status == -EINVAL ? P4TC_SET_ENTRY_EXPIRE_NOT_DYNAMIC",
                    "p4tc_keyed_status == -EINVAL ? P4TC_SET_ENTRY_EXPIRE_SUCCESS",
                    1,
                ),
            )
        )
    if case == "read-struct-literal-key":
        rows.append(
            (
                "the struct literal key takes a value from another field",
                code.replace(
                    "p4tc_keyed_read_key.field0 = bpf_htonl(hdr->ipv4.srcAddr);",
                    "p4tc_keyed_read_key.field0 = bpf_htonl(hdr->ipv4.dstAddr);",
                    1,
                ),
            )
        )
    if case == "write-entry-mac-literal":
        rows.append(
            (
                "the literal byte array value is used as a pointer",
                code.replace(
                    "bpf_htonll(0x112233445566) >> 16",
                    "getPrimitive64((u8 *)0x112233445566, 48)",
                    1,
                ),
            )
        )
    if case == "write-if":
        rows.append(
            (
                "a skipped conditional write indistinguishable from a success",
                code.replace(
                    "user_meta.stage = P4TC_SET_ENTRY_EXPIRE_SKIPPED;",
                    "user_meta.stage = P4TC_SET_ENTRY_EXPIRE_SUCCESS;",
                    1,
                ),
            )
        )
        rows.append(
            (
                "the update no longer guarded by the condition",
                code.replace("if (hdr->ipv4.protocol==6) {\n", "", 1),
            )
        )
    return [row for row in rows if row[1] != code]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", required=True, type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    if platform.system() != "Linux" or platform.machine() != "x86_64":
        return 77
    output = args.output or Path(tempfile.mkdtemp(prefix="p4tc-keyed-entry-access-"))
    output.mkdir(parents=True, exist_ok=True)

    problems = []
    results = []
    for case, spec in CASES.items():
        case_dir = output / case
        case_dir.mkdir(exist_ok=True)
        text = FIXTURE % {
            "body": spec["body"],
            "metadata": spec["metadata"],
            "extra": "",
            "apply_extra": spec["apply_extra"],
            "actions_extra": spec.get("actions_extra", ""),
        }
        result = compile_program(args.compiler, case_dir, text)
        if result.returncode:
            problems.append(
                "%s: the program does not compile: %s"
                % (case, result.stderr.strip().splitlines()[-1:])
            )
            continue
        code = (case_dir / "case_control_blocks.c").read_text()
        header = (case_dir / "case_parser.h").read_text()
        case_problems = check(case, code, header)

        frame = bpf_frame(case_dir / "case_control_blocks.c", case_dir, "entry")
        if frame is None:
            case_problems.append("%s: the control block has no tc_ingress_func" % case)
        elif frame > FRAME_LIMIT:
            case_problems.append(
                "%s: the entry function uses a %d-byte frame, limit %d" % (case, frame, FRAME_LIMIT)
            )

        rejected = []
        for index, (label, edited) in enumerate(mutations(case, code)):
            row = {"case": case, "mutation": label, "rejected": False, "reason": ""}
            found = check(case, edited, header)
            if not found:
                mutant = case_dir / ("mutant%d" % index)
                mutant.mkdir(exist_ok=True)
                (mutant / "case_parser.h").write_text(header)
                control = mutant / "case_control_blocks.c"
                control.write_text(edited)
                try:
                    mutant_frame = bpf_frame(control, mutant, "entry")
                except AssertionError as error:
                    found = ["the mutant does not compile: %s" % error]
                else:
                    if mutant_frame is not None and mutant_frame > FRAME_LIMIT:
                        found = ["the entry function uses a %d-byte frame" % mutant_frame]
            row["rejected"] = bool(found)
            row["reason"] = "; ".join(found)
            rejected.append(row)

        problems += case_problems
        results.append(
            {
                "case": case,
                "frame_bytes": frame,
                "frame_limit": FRAME_LIMIT,
                "reads": len(NO_TOUCH_CALL.findall(code)),
                "updates": len(UPDATE_CALL.findall(code)),
                "problems": case_problems,
                "mutations": rejected,
            }
        )

    rejects = []
    for name, spec in REJECTS.items():
        case_dir = output / ("reject-" + name)
        case_dir.mkdir(exist_ok=True)
        text = FIXTURE % {
            "body": spec["body"],
            "metadata": spec["metadata"],
            "extra": spec["extra"],
            "apply_extra": spec["apply_extra"],
            "actions_extra": spec.get("actions_extra", ""),
        }
        result = compile_program(args.compiler, case_dir, text, "p4-reject-" + name)
        expected = spec["expected"]
        refused = result.returncode != 0 and expected in result.stderr
        rejects.append(
            {
                "case": name,
                "refused": refused,
                "expected": expected,
                "diagnostic": result.stderr.strip().splitlines()[:1],
            }
        )
        if not refused:
            problems.append(
                "%s: the compiler accepted a program it must refuse (%s)" % (name, expected)
            )

    record = {
        "status": (
            "pass"
            if not problems
            and all(row["rejected"] for result in results for row in result["mutations"])
            and all(row["refused"] for row in rejects)
            else "fail"
        ),
        "scope": SCOPE,
        "cases": results,
        "rejects": rejects,
        "problems": problems,
    }
    (output / "result.json").write_text(json.dumps(record, indent=2) + "\n")
    print(json.dumps(record, indent=2))
    return 0 if record["status"] == "pass" else 1


if __name__ == "__main__":
    sys.exit(main())
