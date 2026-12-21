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
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]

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

    action probe() {
%(body)s
    }

    action dflt_route_drop() {
        drop_packet();
    }

    @tc_acl("CRUS:CRXP") table ipv4_tbl {
        key = {
            hdr.ipv4.dstAddr : exact @tc_type("ipv4");
            hdr.ipv4.srcAddr : exact;
        }
        actions = {
            peer;
            peer_net;
            peer_mac;
            probe;
            dflt_route_drop;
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

CONDITIONAL_WRITE = re.compile(
    r"if \(hdr->ipv4\.protocol==6\) \{.*?"
    r"int p4tc_keyed_status = .*?"
    r"\}\s*else \{\s*\w+ = P4TC_SET_ENTRY_EXPIRE_SKIPPED;",
    re.DOTALL,
)

# The key member the positive cases call through.
DEFAULT_KEY = "    peer_key_t k;\n"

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
}


def execute(argv, directory, tag):
    result = subprocess.run([str(x) for x in argv], capture_output=True, text=True)
    (directory / (tag + ".stdout")).write_text(result.stdout)
    (directory / (tag + ".stderr")).write_text(result.stderr)
    return result


def compile_program(compiler, directory, text, tag="p4"):
    (directory / "case.p4").write_text(text)
    return execute(
        [compiler.resolve(), "-I", ROOT / "p4include", directory / "case.p4", "-o", directory],
        directory,
        tag,
    )


def includes(directory):
    found = [
        "-I" + str(directory),
        "-I" + str(ROOT / "backends/tc/runtime/include"),
        "-I" + str(ROOT / "backends/ebpf/runtime"),
    ]
    if Path("/usr/include/x86_64-linux-gnu").is_dir():
        found.append("-I/usr/include/x86_64-linux-gnu")
    return found


def bpf_frame(control_c, directory, tag):
    """Compile one control block to a BPF object; return the entry frame size."""
    obj = directory / (tag + ".bpf.o")
    result = execute(
        [
            "clang-19",
            "-O2",
            "-g",
            "--target=bpfel",
            "-mcpu=v3",
            "-D__KERNEL__",
            *includes(directory),
            "-fstack-usage",
            "-c",
            control_c,
            "-o",
            obj,
        ],
        directory,
        tag,
    )
    if result.returncode:
        raise AssertionError(f"{tag}: {result.returncode}: {result.stderr}")
    for line in obj.with_suffix(".su").read_text().splitlines():
        parts = line.split("\t")
        if len(parts) >= 2 and parts[0].endswith(":tc_ingress_func"):
            return int(parts[1])
    return None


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
