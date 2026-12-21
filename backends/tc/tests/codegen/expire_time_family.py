#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Mojatatu Networks
#
# SPDX-License-Identifier: Apache-2.0
"""Lower the rest of PNA's expire-time family, not only the plain call.

``pna.p4`` declares four entry-lifecycle calls beside ``add_entry``:
``set_entry_expire_time``, ``set_entry_expire_time_if``, ``update_expire_info``
and ``restart_expire_timer``.  The tc backend used to lower only the first one;
the other three were accepted by the front end and then emitted nothing, so a
program that asked for a conditional or combined expiry update silently did
nothing at all.

``set_entry_expire_time_if(condition, profile)`` now emits the plain call behind
``if (condition)``; ``update_expire_info(a, b, c)`` emits the expansion the
standard spells out, ``if (a) { if (b) <set c> else <restart> }``; and
``restart_expire_timer()`` emits nothing, because a table hit already writes the
entry's last-hit clock on this target and the removal timer is measured from it
(the target-dependent behaviour the PNA comment describes).  The call is kept as
a note so the emitted program still says the program asked for it.

Each case compiles a small program and checks the emitted control block, both
the shape Clang reports for the entry function and that a following statement
keeps its terminator, so a lowering cannot swallow the line after it.  Mutated
control blocks must each be rejected.  This compiles to BPF only: no BPF load,
no VM and no network interface touched.  The restart case also proves a program
that only restarts does not grow the header metadata with the update block.
"""

import argparse
import json
import platform
import re
import subprocess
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
    bit<8> stage;
}

struct headers_t {
    ethernet_t ethernet;
    ipv4_t     ipv4;
}

const ExpireTimeProfileId_t PROFILE_IDLE  = (ExpireTimeProfileId_t) 1;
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
    action hit() {
%(body)s
    }

    action dflt_route_drop() {
        drop_packet();
    }

    @tc_acl("CRUS:CRXP") table ipv4_tbl {
        key = {
            hdr.ipv4.dstAddr : exact @tc_type("ipv4");
            istd.input_port : exact;
        }
        actions = {
            hit;
            dflt_route_drop;
        }
        default_action = dflt_route_drop;
    }

    apply {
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

MEMBER = re.compile(r"struct p4tc_table_entry_create_bpf_params__local\s+p4tc_create_params;")
POINTER = re.compile(
    r"struct p4tc_table_entry_create_bpf_params__local \*update_params = "
    r"&hdrMd->p4tc_create_params;"
)
LOCAL_OBJECT = re.compile(
    r"struct p4tc_table_entry_create_bpf_params__local\s+update_params\s*[=;]"
)
UPDATE_CALL = re.compile(
    r"bpf_p4tc_entry_update\(skb, update_params, sizeof\(\*update_params\), "
    r"&key, sizeof\(key\)\);"
)
CREATE_CALL = re.compile(r"bpf_p4tc_entry_create\b")

# The guarded update of set_entry_expire_time_if.
CONDITIONAL = re.compile(
    r"if \(hdr->ipv4\.protocol==6\) \{\s*/\* construct key \*/.*?"
    r"update_params->profile_id = 2;\s*bpf_p4tc_entry_update\(skb, update_params, "
    r"sizeof\(\*update_params\), &key, sizeof\(key\)\);\s*\}",
    re.DOTALL,
)

# The standard expansion of update_expire_info, restart branch included.
EXPANDED = re.compile(
    r"if \(true\) \{\s*if \(hdr->ipv4\.ttl!=0\) \{\s*/\* construct key \*/.*?"
    r"update_params->profile_id = 1;\s*bpf_p4tc_entry_update\(skb, update_params, "
    r"sizeof\(\*update_params\), &key, sizeof\(key\)\);\s*\} else \{\s*"
    r"/\* restart_expire_timer",
    re.DOTALL,
)

RESTART_NOTE = re.compile(
    r"/\* restart_expire_timer\(\)" r"[^/]*/\s*\n\s*/\* [^/]*last-hit clock[^/]*\*/"
)
NEXT_STATEMENT = re.compile(r"user_meta->stage = 7;")

CASES = {
    "conditional": {
        "body": "set_entry_expire_time_if(hdr.ipv4.protocol == 6, PROFILE_CLOSE);",
        "expects": [CONDITIONAL],
        "updates": 1,
        "member": True,
    },
    "expanded": {
        "body": "update_expire_info(true, hdr.ipv4.ttl != 0, PROFILE_IDLE);",
        "expects": [EXPANDED],
        "updates": 1,
        "member": True,
    },
    "restart": {
        "body": "restart_expire_timer();\n        user_meta.stage = 7;",
        "expects": [RESTART_NOTE, NEXT_STATEMENT],
        "updates": 0,
        "member": False,
    },
}


def execute(argv, directory, tag):
    result = subprocess.run([str(x) for x in argv], capture_output=True, text=True)
    (directory / (tag + ".stdout")).write_text(result.stdout)
    (directory / (tag + ".stderr")).write_text(result.stderr)
    if result.returncode:
        raise AssertionError(f"{tag}: exit {result.returncode}: {result.stderr}")
    return result.stdout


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
    execute(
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
    for line in obj.with_suffix(".su").read_text().splitlines():
        parts = line.split("\t")
        if len(parts) >= 2 and parts[0].endswith(":tc_ingress_func"):
            return int(parts[1])
    return None


def check(case, code, header):
    """Return the problems of one case's emitted control block and header."""
    spec = CASES[case]
    problems = []
    if len(UPDATE_CALL.findall(code)) != spec["updates"]:
        problems.append(
            "%s: %d expiry updates emitted, expected %d"
            % (case, len(UPDATE_CALL.findall(code)), spec["updates"])
        )
    if CREATE_CALL.search(code):
        problems.append("%s: an expiry call created an entry" % case)
    for pattern in spec["expects"]:
        if not pattern.search(code):
            problems.append(
                "%s: the emitted shape does not match %r" % (case, pattern.pattern[:40])
            )
    if LOCAL_OBJECT.search(code):
        problems.append("%s: an update parameter block is a local object" % case)
    if spec["updates"] and len(POINTER.findall(code)) != spec["updates"]:
        problems.append(
            "%s: %d update site(s) point into hdr_md, expected %d"
            % (case, len(POINTER.findall(code)), spec["updates"])
        )
    if spec["member"] and not MEMBER.search(header):
        problems.append("%s: hdr_md does not carry the update parameter block" % case)
    if not spec["member"] and MEMBER.search(header):
        problems.append("%s: hdr_md carries a block nothing updates" % case)
    return problems


def mutations(case, code):
    """Edits that must each be rejected, so the check is not vacuous."""
    rows = []
    if case == "conditional":
        rows.append(
            (
                "the update no longer guarded by the condition",
                code.replace("if (hdr->ipv4.protocol==6) {\n", "", 1),
            )
        )
        rows.append(
            (
                "the profile the condition asked for left unused",
                code.replace("update_params->profile_id = 2;", "update_params->profile_id = 0;", 1),
            )
        )
    if case == "expanded":
        rows.append(
            (
                "the inner condition dropped, ageing the entry regardless",
                code.replace("if (hdr->ipv4.ttl!=0) {\n", "", 1),
            )
        )
        rows.append(
            (
                "the restart branch dropped from the expansion",
                re.sub(r"\} else \{\s*/\* restart_expire_timer[^}]*\}", "}", code, count=1),
            )
        )
    if case == "restart":
        rows.append(
            (
                "the restart line swallowing the next statement",
                code.replace("user_meta->stage = 7;", "user_meta->stage = 7", 1),
            )
        )
        rows.append(
            (
                "an update invented for a restart-only program",
                code.replace(
                    "/* restart_expire_timer() */",
                    "/* restart_expire_timer() */\n"
                    "bpf_p4tc_entry_update(skb, update_params, "
                    "sizeof(*update_params), &key, sizeof(key));",
                    1,
                ),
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
    output = args.output or Path(tempfile.mkdtemp(prefix="p4tc-expire-time-family-"))
    output.mkdir(parents=True, exist_ok=True)

    problems = []
    results = []
    for case, spec in CASES.items():
        case_dir = output / case
        case_dir.mkdir(exist_ok=True)
        (case_dir / "case.p4").write_text(FIXTURE % {"body": "        " + spec["body"]})
        execute(
            [
                args.compiler.resolve(),
                "-I",
                ROOT / "p4include",
                case_dir / "case.p4",
                "-o",
                case_dir,
            ],
            case_dir,
            "p4",
        )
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
                "update_sites": len(UPDATE_CALL.findall(code)),
                "problems": case_problems,
                "mutations": rejected,
            }
        )

    record = {
        "status": (
            "pass"
            if not problems
            and all(row["rejected"] for result in results for row in result["mutations"])
            else "fail"
        ),
        "scope": SCOPE,
        "cases": results,
        "problems": problems,
    }
    (output / "result.json").write_text(json.dumps(record, indent=2) + "\n")
    print(json.dumps(record, indent=2))
    return 0 if record["status"] == "pass" else 1


if __name__ == "__main__":
    raise SystemExit(main())
