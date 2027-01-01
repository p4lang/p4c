#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Mojatatu Networks
#
# SPDX-License-Identifier: Apache-2.0
"""Hand a data-plane create's result back to the program.

PNA declares ``AddEntryErrorStatus_t add_entry(...)``, so a program may read
whether its create happened.  The tc backend used to emit the create as a bare
statement, and an assignment from it silently disappeared: the call resolves to
an ExternFunction, not an ExternMethod, and the assignment path dropped the right
hand side without a word.  A program that read the status created nothing at all
and still compiled and loaded.

The backend now emits the kfunc's result into the left hand side, mapping the
kernel's answer onto the target's status values: 0 is a created entry, -EEXIST a
key that is already there, -ENOSPC a full table and anything else a create that
did not happen.  This compiles a program that stores and tests that status and
checks the emitted shape plus the stack frame Clang reports, that a program which
ignores the result still gets a plain statement, and that ``add_entry_if`` is the
same create behind its condition, with ``ADD_ENTRY_NOT_DONE`` as the value the
program reads when the condition does not hold.  It compiles to BPF only: no
BPF load, no VM and no network interface touched.
"""

import argparse
import json
import platform
import re
import shutil
import tempfile
from pathlib import Path

from tc_common import ROOT, bpf_frame, execute

SAMPLES = ROOT / "testdata/tc/compiler"

STATEMENT_SAMPLE = "add_entry_1_example"
FRAME_LIMIT = 512
SCOPE = (
    "emitted control block and parser header of a compiled program, with Clang's "
    "reported stack frame; compile and text only, no BPF load and no packet executed"
)

FIXTURE = """\
#include <core.p4>
#include <tc/pna.p4>

typedef bit<48> EthernetAddress;

header ethernet_t {
    EthernetAddress dstAddr;
    @tc_type("macaddr") EthernetAddress srcAddr;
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
    @tc_type("ipv4") bit<32> srcAddr;
    @tc_type("ipv4") bit<32> dstAddr;
}

struct main_metadata_t {
    AddEntryErrorStatus_t create_status;
}

struct headers_t {
    ethernet_t ethernet;
    ipv4_t     ipv4;
}

const ExpireTimeProfileId_t EXPIRE_TIME_PROFILE_NOW = (ExpireTimeProfileId_t) 2;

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
    action send_nh(@tc_type("macaddr") bit<48> dmac, bit<48> smac) {
        hdr.ethernet.srcAddr = smac;
        hdr.ethernet.dstAddr = dmac;
    }

    action next_hop() {
        user_meta.create_status = add_entry(action_name = "send_nh",
                action_params = {hdr.ethernet.dstAddr, hdr.ethernet.srcAddr},
                expire_time_profile_id = EXPIRE_TIME_PROFILE_NOW);
        if (user_meta.create_status == ADD_ENTRY_NO_SPACE) {
            drop_packet();
        }
    }

    action dflt_route_drop() {
        drop_packet();
    }

    @tc_acl("CRUS:CRXP") table ipv4_tbl_1 {
        key = {
            hdr.ipv4.dstAddr : exact @tc_type("ipv4");
            istd.input_port : exact;
        }
        actions = {
            next_hop;
            send_nh;
            dflt_route_drop;
        }
        default_action = next_hop;
        add_on_miss = true;
    }

    apply {
        if (hdr.ipv4.isValid()) {
            ipv4_tbl_1.apply();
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

ADD_ENTRY_IF_FIXTURE = FIXTURE.replace(
    FIXTURE[
        FIXTURE.index("    action next_hop() {") : FIXTURE.index("    action dflt_route_drop()")
    ],
    """\
    action next_hop() {
        user_meta.create_status = add_entry_if(hdr.ipv4.ttl != 0, "send_nh",
                {hdr.ethernet.dstAddr, hdr.ethernet.srcAddr},
                EXPIRE_TIME_PROFILE_NOW);
    }

""",
)

NAMED_FIXTURE = FIXTURE.replace(
    "struct main_metadata_t {",
    "struct named_args_t {\n    bit<48> dmac;\n    bit<48> smac;\n}\n\nstruct main_metadata_t {",
).replace(
    FIXTURE[
        FIXTURE.index("    action next_hop() {") : FIXTURE.index("    action dflt_route_drop()")
    ],
    """\
    action next_hop() {
        user_meta.create_status = add_entry_if(hdr.ipv4.ttl != 0, "send_nh",
                (named_args_t){smac = hdr.ethernet.srcAddr, dmac = hdr.ethernet.dstAddr},
                EXPIRE_TIME_PROFILE_NOW);
    }

""",
)

BAD_TYPE_FIXTURE = FIXTURE.replace(
    FIXTURE[
        FIXTURE.index("    action next_hop() {") : FIXTURE.index("    action dflt_route_drop()")
    ],
    """\
    action next_hop() {
        user_meta.create_status = add_entry("send_nh",
                {hdr.ethernet.etherType, hdr.ethernet.srcAddr},
                EXPIRE_TIME_PROFILE_NOW);
    }

""",
)

TUPLE_REORDER_FIXTURE = (
    FIXTURE.replace(
        "struct main_metadata_t {",
        "struct tuple_args_t {\n    bit<8> f0;\n    bit<8> f1;\n}\n\nstruct main_metadata_t {",
    )
    .replace(
        "    action dflt_route_drop() {",
        """\
    action send_bits(bit<8> f0, bit<8> f1) {
        hdr.ethernet.etherType = ((bit<16>)f0 << 8) | (bit<16>)f1;
    }

    action dflt_route_drop() {""",
    )
    .replace(
        "            send_nh;\n            dflt_route_drop;",
        "            send_nh;\n            send_bits;\n            dflt_route_drop;",
    )
    .replace(
        FIXTURE[
            FIXTURE.index("    action next_hop() {") : FIXTURE.index("    action dflt_route_drop()")
        ],
        """\
    action next_hop() {
        user_meta.create_status = add_entry("send_bits",
                (tuple_args_t){f1 = 8w1, f0 = 8w2},
                EXPIRE_TIME_PROFILE_NOW);
    }

""",
    )
)

WRONG_NAME_FIXTURE = FIXTURE.replace(
    "struct main_metadata_t {",
    "struct wrong_args_t {\n    bit<48> first;\n    bit<48> second;\n}\n\nstruct main_metadata_t {",
).replace(
    FIXTURE[
        FIXTURE.index("    action next_hop() {") : FIXTURE.index("    action dflt_route_drop()")
    ],
    """\
    action next_hop() {
        user_meta.create_status = add_entry("send_nh",
                (wrong_args_t){first = hdr.ethernet.dstAddr, second = hdr.ethernet.srcAddr},
                EXPIRE_TIME_PROFILE_NOW);
    }

""",
)

ADD_MAC_STORES = (
    "storePrimitive64((u8 *)&update_act_bpf_val->u.MainControlImpl_send_nh.dmac, 48, "
    "(bpf_cpu_to_be64((u64)(getPrimitive64((u8 *)hdr->ethernet.dstAddr, 48)) << 16)));",
    "storePrimitive64((u8 *)&update_act_bpf_val->u.MainControlImpl_send_nh.smac, 48, "
    "(ntohll((u64)(getPrimitive64((u8 *)hdr->ethernet.srcAddr, 48)) << 16)));",
)
NAMED_MAC_STORES = ADD_MAC_STORES
# The hit action reads the learned value back out of the entry with the same
# encoding conversions in reverse.
HIT_MAC_STORES = (
    "storePrimitive64((u8 *)&hdr->ethernet.srcAddr, 48, "
    "(bpf_cpu_to_be64((u64)(getPrimitive64((u8 *)"
    "value->u.MainControlImpl_send_nh.smac, 48)) << 16)));",
    "storePrimitive64((u8 *)&hdr->ethernet.dstAddr, 48, "
    "(ntohll((u64)(getPrimitive64((u8 *)"
    "value->u.MainControlImpl_send_nh.dmac, 48)) << 16)));",
)

MEMBER = re.compile(r"struct p4tc_table_entry_create_bpf_params__local\s+p4tc_create_params;")
CREATE = re.compile(
    r"int p4tc_create_status = bpf_p4tc_entry_create_on_miss\(skb, update_params, "
    r"sizeof\(\*update_params\), &key, sizeof\(key\)\);"
)
STATUS = re.compile(
    r"user_meta->create_status = p4tc_create_status == 0 \? P4TC_ADD_ENTRY_SUCCESS "
    r": p4tc_create_status == -EEXIST \? P4TC_ADD_ENTRY_EXISTS "
    r": p4tc_create_status == -ENOSPC \? P4TC_ADD_ENTRY_NO_SPACE "
    r": P4TC_ADD_ENTRY_NOT_DONE;"
)
STATEMENT_CREATE = re.compile(
    r"bpf_p4tc_entry_create_on_miss\(skb, update_params, sizeof\(\*update_params\), "
    r"&key, sizeof\(key\)\);"
)
STATUS_VARIABLE = re.compile(r"p4tc_create_status")
STATUS_FIELD = re.compile(r"^\s*u8 create_status;", re.MULTILINE)
IF_CREATE = re.compile(
    r"if \(hdr->ipv4\.ttl!=0\) \{ /\* construct key \*/ .*?"
    r"int p4tc_create_status = bpf_p4tc_entry_create_on_miss\(skb, update_params, "
    r"sizeof\(\*update_params\), &key, sizeof\(key\)\); .*?"
    r"user_meta->create_status = p4tc_create_status == 0 \? P4TC_ADD_ENTRY_SUCCESS "
    r".*?: P4TC_ADD_ENTRY_NOT_DONE; \} "
    r"else \{ user_meta->create_status = P4TC_ADD_ENTRY_NOT_DONE; \}"
)


def normalise(code):
    """Fold the emitted continuation lines into one statement per line."""
    joined = re.sub(r"\n\s+: ", " : ", code)
    return re.sub(r"\n\s+", " ", joined)


def check(code, header):
    """Return the problems in an emitted control block and parser header."""
    problems = []
    flat = normalise(code)
    if not MEMBER.search(header):
        problems.append("hdr_md does not carry the create parameter block")
    if not STATUS_FIELD.search(header):
        problems.append("the status field is not a byte wide field")
    if not CREATE.search(flat):
        problems.append("the create result is not captured")
    if not STATUS.search(flat):
        problems.append("the status is not mapped from the kfunc's result")
    if "bpf_p4tc_entry_create_on_miss" not in code:
        problems.append("the control block creates no entry")
    for store in ADD_MAC_STORES:
        if store not in code:
            problems.append("the learned MAC store is not byte-ordered: %s" % store)
    for store in HIT_MAC_STORES:
        if store not in code:
            problems.append("the hit action copy is not byte-ordered: %s" % store)
    return problems


def conditional_problems(code, header):
    """The conditional create is the plain one behind its condition."""
    problems = []
    flat = normalise(code)
    if not MEMBER.search(header):
        problems.append("hdr_md does not carry the create parameter block")
    if len(re.findall(r"bpf_p4tc_entry_create_on_miss", flat)) != 1:
        problems.append(
            "the conditional create emits %d creates, expected 1"
            % len(re.findall(r"bpf_p4tc_entry_create_on_miss", flat))
        )
    if not IF_CREATE.search(flat):
        problems.append(
            "the create is not guarded by its condition with "
            "ADD_ENTRY_NOT_DONE as the other branch"
        )
    for store in ADD_MAC_STORES:
        if store not in code:
            problems.append("the conditional learned MAC store is not byte-ordered: %s" % store)
    for store in HIT_MAC_STORES:
        if store not in code:
            problems.append("the conditional hit action copy is not byte-ordered: %s" % store)
    return problems


def statement_problems(code):
    """A program that ignores the result keeps the plain statement form."""
    problems = []
    if len(STATEMENT_CREATE.findall(code)) != 1:
        problems.append("the statement form does not emit exactly one create")
    if STATUS_VARIABLE.search(code):
        problems.append("a create whose result is ignored still captures it")
    return problems


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", required=True, type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    if platform.system() != "Linux" or platform.machine() != "x86_64":
        return 77
    output = args.output or Path(tempfile.mkdtemp(prefix="p4tc-add-entry-status-"))
    output.mkdir(parents=True, exist_ok=True)

    (output / "case.p4").write_text(FIXTURE)
    execute(
        [args.compiler.resolve(), "-I", ROOT / "p4include", output / "case.p4", "-o", output],
        output,
        "p4",
    )
    code = (output / "case_control_blocks.c").read_text()
    header = (output / "case_parser.h").read_text()
    problems = check(code, header)
    frame = bpf_frame(output / "case_control_blocks.c", output, "entry")
    if frame is None:
        problems.append("the control block has no tc_ingress_func")
    elif frame > FRAME_LIMIT:
        problems.append("the entry function uses a %d-byte frame, limit %d" % (frame, FRAME_LIMIT))

    # A create whose result nobody reads must stay a plain statement, unchanged.
    shutil.copy2(SAMPLES / (STATEMENT_SAMPLE + ".p4"), output / "plain.p4")
    execute(
        [args.compiler.resolve(), "-I", ROOT / "p4include", output / "plain.p4", "-o", output],
        output,
        "p4-plain",
    )
    plain_code = (output / "plain_control_blocks.c").read_text()
    problems += statement_problems(plain_code)
    plain_frame = bpf_frame(output / "plain_control_blocks.c", output, "plain")
    if plain_frame is None:
        problems.append("the plain control block has no tc_ingress_func")
    elif plain_frame > FRAME_LIMIT:
        problems.append("the plain entry function uses a %d-byte frame" % plain_frame)

    # add_entry_if is the same create behind its condition.
    (output / "conditional.p4").write_text(ADD_ENTRY_IF_FIXTURE)
    execute(
        [
            args.compiler.resolve(),
            "-I",
            ROOT / "p4include",
            output / "conditional.p4",
            "-o",
            output,
        ],
        output,
        "p4-conditional",
    )
    conditional_code = (output / "conditional_control_blocks.c").read_text()
    conditional_header = (output / "conditional_parser.h").read_text()
    problems += conditional_problems(conditional_code, conditional_header)
    conditional_frame = bpf_frame(output / "conditional_control_blocks.c", output, "conditional")
    if conditional_frame is None:
        problems.append("the conditional control block has no tc_ingress_func")
    elif conditional_frame > FRAME_LIMIT:
        problems.append("the conditional entry function uses a %d-byte frame" % conditional_frame)

    # A named literal selects each value by its source name, even when the
    # front end renamed the action parameters and the literal reordered them.
    (output / "named.p4").write_text(NAMED_FIXTURE)
    execute(
        [args.compiler.resolve(), "-I", ROOT / "p4include", output / "named.p4", "-o", output],
        output,
        "p4-named",
    )
    named_code = (output / "named_control_blocks.c").read_text()
    for store in NAMED_MAC_STORES:
        if store not in named_code:
            problems.append("named argument was not bound by name: %s" % store)
    named_frame = bpf_frame(output / "named_control_blocks.c", output, "named")
    if named_frame is None:
        problems.append("the named control block has no tc_ingress_func")
    elif named_frame > FRAME_LIMIT:
        problems.append("the named entry function uses a %d-byte frame" % named_frame)

    # A named tuple type that happens to spell its fields f0, f1 is not a
    # positional list: the initializer selects each value by its name.
    (output / "tuple.p4").write_text(TUPLE_REORDER_FIXTURE)
    execute(
        [args.compiler.resolve(), "-I", ROOT / "p4include", output / "tuple.p4", "-o", output],
        output,
        "p4-tuple",
    )
    tuple_code = (output / "tuple_control_blocks.c").read_text()
    for expected_store in (
        "update_act_bpf_val->u.MainControlImpl_send_bits.f0 = 2;",
        "update_act_bpf_val->u.MainControlImpl_send_bits.f1 = 1;",
    ):
        if expected_store not in tuple_code:
            problems.append("named tuple argument was not bound by name: %s" % expected_store)
    tuple_frame = bpf_frame(output / "tuple_control_blocks.c", output, "tuple")
    if tuple_frame is None:
        problems.append("the tuple control block has no tc_ingress_func")
    elif tuple_frame > FRAME_LIMIT:
        problems.append("the tuple entry function uses a %d-byte frame" % tuple_frame)

    rejects = []
    for tag, fixture, expected in (
        (
            "bad-type",
            BAD_TYPE_FIXTURE,
            "action_params value for parameter dmac of action send_nh has type bit<16>, "
            "but the parameter has type bit<48>",
        ),
        (
            "wrong-name",
            WRONG_NAME_FIXTURE,
            "the action parameters of add_entry() must match the parameters of send_nh",
        ),
    ):
        case_dir = output / ("reject-" + tag)
        case_dir.mkdir(exist_ok=True)
        (case_dir / "case.p4").write_text(fixture)
        result = execute(
            [
                args.compiler.resolve(),
                "-I",
                ROOT / "p4include",
                case_dir / "case.p4",
                "-o",
                case_dir,
            ],
            case_dir,
            "p4-" + tag,
            expect_success=False,
        )
        refused = result.returncode != 0 and expected in result.stderr
        rejects.append(
            {
                "case": tag,
                "refused": refused,
                "expected": expected,
                "diagnostic": result.stderr.strip().splitlines()[:1],
            }
        )
        if not refused:
            problems.append("%s: %r was not refused with the expected diagnostic" % (tag, fixture))

    record = {
        "status": (
            "pass"
            if not problems and rejects and all(row["refused"] for row in rejects)
            else "fail"
        ),
        "scope": SCOPE,
        "statement_sample": STATEMENT_SAMPLE,
        "frame_bytes": frame,
        "frame_limit": FRAME_LIMIT,
        "conditional_frame_bytes": conditional_frame,
        "named_frame_bytes": named_frame,
        "tuple_frame_bytes": tuple_frame,
        "rejects": rejects,
        "problems": problems,
    }
    (output / "result.json").write_text(json.dumps(record, indent=2) + "\n")
    print(json.dumps(record, indent=2))
    return 0 if record["status"] == "pass" else 1


if __name__ == "__main__":
    raise SystemExit(main())
