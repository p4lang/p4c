#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Mojatatu Networks
#
# SPDX-License-Identifier: Apache-2.0
"""Say so when an expire-time update cannot take effect on its table.

The target moves the expiry of an entry only in an exact-match table: the data
plane refuses the update for a table whose key has a ternary, lpm, range or
optional field.  The plain PNA calls (``set_entry_expire_time``,
``set_entry_expire_time_if`` and ``update_expire_info``) are ``void`` and their
result is discarded, so before this a program that re-armed an entry on a
ternary table compiled without a word and did nothing at run time.

The backend now warns where such a call is lowered for a non-exact table, naming
the table and the match kinds of its key.  The table's own match type decides,
so a range or optional key is covered too; the two kinds are named the way the
program declared them.  The call is still emitted, because the
warning covers a table binding and not the program: the same action may also be
bound to an exact table, where the update does take effect.  The keyed form is
not warned about, because it hands the target's answer back to the program,
which is the way it tells the caller that the table does not take the update.
It is refused at compile time for a non-exact table: the keyed operations name
one entry, which only an exact-match table has.

Each case compiles a small program and checks the diagnostic and the emitted
control block.  Mutated stderr and mutated control blocks must each be
rejected, so the check is not satisfied by the shape alone.  This compiles to
BPF only: no BPF load, no VM and no network interface touched.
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
TABLE = "ipv4_tbl"
SCOPE = (
    "compiler diagnostics and the emitted control block of compiled programs, "
    "with Clang's reported stack frame; compile and text only, no BPF load and "
    "no packet executed"
)

FIXTURE = """\
#include <core.p4>
#include <tc/pna.p4>
#include <tc/pna_ext_keyed_entry.p4>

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

/* The caller's copy of the key the by-key form names.  Its members mirror the
 * table's key fields by name, type and order. */
struct peer_key_t {
    bit<32> dstAddr;
}

struct main_metadata_t {
    bit<8> stage;
    peer_key_t k;
}

struct headers_t {
    ethernet_t ethernet;
    ipv4_t     ipv4;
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
    action hit() {
%(body)s
    }

    action dflt_route_drop() {
        drop_packet();
    }

    @tc_acl("CRUS:CRXP") table ipv4_tbl {
        key = {
            hdr.ipv4.dstAddr : %(key)s @tc_type("ipv4");
%(extra_key)s        }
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

UPDATE_CALL = re.compile(
    r"bpf_p4tc_entry_update\(skb, update_params, sizeof\(\*update_params\), "
    r"&key, sizeof\(key\)\);"
)
POINTER = re.compile(
    r"struct p4tc_table_entry_create_bpf_params__local \*update_params = "
    r"&hdrMd->p4tc_create_params;"
)
KEYED_CALL = re.compile(
    r"int p4tc_keyed_status = bpf_p4tc_entry_update\(skb, update_params, "
    r"sizeof\(\*update_params\), &p4tc_keyed_\w+_key, sizeof\(p4tc_keyed_\w+_key\)\);"
)
KEYED_STATUS = re.compile(
    r"= p4tc_keyed_status == 0 \? P4TC_SET_ENTRY_EXPIRE_SUCCESS\s*"
    r": p4tc_keyed_status == -ENOENT \? P4TC_SET_ENTRY_EXPIRE_NOT_FOUND\s*"
    r": p4tc_keyed_status == -EINVAL \? P4TC_SET_ENTRY_EXPIRE_NOT_DYNAMIC\s*"
    r": p4tc_keyed_status == -EPERM \? P4TC_SET_ENTRY_EXPIRE_NOT_PERMITTED\s*"
    r": P4TC_SET_ENTRY_EXPIRE_ERROR;"
)
# The exact wording of the diagnostic, so a different warning cannot satisfy it.
REFUSAL = re.compile(
    r"\[--Wwarn=unsupported\] warning: (?P<extern>\w+): the target moves the "
    r"expiry of an entry only in a table whose key is exact-match; table "
    + TABLE
    + r" is keyed by (?P<key>[\w ]+?), so this call does nothing"
)

BY_KEY_BODY = """\
        user_meta.k.dstAddr = hdr.ipv4.srcAddr;
        SetEntryExpireStatus_t status =
            set_entry_expire_time_by_key(user_meta.k, PROFILE_CLOSE);
        user_meta.stage = (bit<8>)status;"""

CASES = {
    "exact": {
        "key": "exact",
        "body": "        set_entry_expire_time(PROFILE_CLOSE);",
        "warning": None,
        "updates": 1,
    },
    "ternary": {
        "key": "ternary",
        "body": "        set_entry_expire_time(PROFILE_CLOSE);",
        "warning": ("set_entry_expire_time", "ternary"),
        "updates": 1,
    },
    "lpm": {
        "key": "lpm",
        "body": "        set_entry_expire_time(PROFILE_CLOSE);",
        "warning": ("set_entry_expire_time", "lpm"),
        "updates": 1,
    },
    # The two match kinds the kernel folds into its ternary bucket, which the
    # generic table helpers do not know by name.
    "range": {
        "key": "range",
        "body": "        set_entry_expire_time(PROFILE_CLOSE);",
        "warning": ("set_entry_expire_time", "range"),
        "updates": 1,
    },
    "optional": {
        "key": "optional",
        "body": "        set_entry_expire_time(PROFILE_CLOSE);",
        "warning": ("set_entry_expire_time", "optional"),
        "updates": 1,
    },
    # Two non-exact kinds: the warning names both, so neither is left for the
    # reader to infer from the table.
    "mixed": {
        "key": "ternary",
        "extra_key": '            hdr.ipv4.srcAddr : range @tc_type("ipv4");\n',
        "body": "        set_entry_expire_time(PROFILE_CLOSE);",
        "warning": ("set_entry_expire_time", "ternary and range"),
        "updates": 1,
    },
    "conditional": {
        "key": "ternary",
        "body": "        set_entry_expire_time_if(hdr.ipv4.protocol == 6, " "PROFILE_CLOSE);",
        "warning": ("set_entry_expire_time_if", "ternary"),
        "updates": 1,
    },
    "expanded": {
        "key": "ternary",
        "body": "        update_expire_info(true, hdr.ipv4.ttl != 0, PROFILE_CLOSE);",
        "warning": ("update_expire_info", "ternary"),
        "updates": 1,
    },
    "bykey": {
        "key": "ternary",
        "body": BY_KEY_BODY,
        "warning": None,
        "updates": 0,
        "refused": True,
    },
}


def execute(argv, directory, tag):
    result = subprocess.run([str(x) for x in argv], capture_output=True, text=True)
    (directory / (tag + ".stdout")).write_text(result.stdout)
    (directory / (tag + ".stderr")).write_text(result.stderr)
    if result.returncode:
        raise AssertionError("%s: exit %d: %s" % (tag, result.returncode, result.stderr))
    return result.stdout, result.stderr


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


def check(case, code, errors):
    """Return the problems of one case's diagnostics and emitted control block."""
    spec = CASES[case]
    problems = []
    found = REFUSAL.findall(errors)
    if spec["warning"] is None:
        if found:
            problems.append("%s: warned about a call that takes effect: %r" % (case, found[0]))
    elif not found:
        problems.append("%s: the refusal is not reported" % case)
    else:
        extern, key = spec["warning"]
        if (extern, key) not in found:
            problems.append("%s: reported %r, expected (%r, %r)" % (case, found[0], extern, key))
    if "does nothing" in errors and spec["warning"] is None:
        problems.append("%s: a refusal-shaped line reached the diagnostics" % case)

    if len(UPDATE_CALL.findall(code)) != spec["updates"]:
        problems.append(
            "%s: %d matched-entry update(s) emitted, expected %d"
            % (case, len(UPDATE_CALL.findall(code)), spec["updates"])
        )
    if spec["updates"] and len(POINTER.findall(code)) != spec["updates"]:
        problems.append(
            "%s: %d update site(s) point into hdr_md, expected %d"
            % (case, len(POINTER.findall(code)), spec["updates"])
        )
    return problems


def mutations(case, code, errors):
    """Edits that must each be rejected, so the check is not vacuous."""
    spec = CASES[case]
    rows = []
    if spec["updates"]:
        rows.append(
            (
                "the update dropped from the emitted program",
                UPDATE_CALL.sub("(void)0;", code, count=1),
                errors,
            )
        )
    else:
        rows.append(
            (
                "the keyed call's answer reported without reading it",
                code.replace(
                    "= p4tc_keyed_status == 0 ? P4TC_SET_ENTRY_EXPIRE_SUCCESS",
                    "= P4TC_SET_ENTRY_EXPIRE_SUCCESS",
                    1,
                ),
                errors,
            )
        )
    if case == "ternary":
        rows.append(
            (
                "the update emitted without its parameter block",
                POINTER.sub(
                    "struct p4tc_table_entry_create_bpf_params__local " "*update_params = 0;",
                    code,
                    count=1,
                ),
                errors,
            )
        )
    if spec["warning"] is None:
        fabricated = (
            "case.p4(1): [--Wwarn=unsupported] warning: set_entry_expire_time: "
            "the target moves the expiry of an entry only in a table whose key "
            "is exact-match; table " + TABLE + " is keyed by lpm, so this call "
            "does nothing\n"
        )
        rows.append(
            (
                "a refusal warning invented for a table that takes the update",
                code,
                errors + fabricated,
            )
        )
    else:
        rows.append(("the refusal no longer reported", code, REFUSAL.sub("", errors, count=1)))
        rows.append(
            (
                "the refused table left unnamed",
                code,
                errors.replace("table " + TABLE, "table other_tbl"),
            )
        )
        kind = spec["warning"][1]
        other = "ternary" if kind != "ternary" else "lpm"
        rows.append(
            (
                "the key kind named as another",
                code,
                errors.replace("is keyed by " + kind, "is keyed by " + other),
            )
        )
    return [row for row in rows if row[1] != code or row[2] != errors]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", required=True, type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    if platform.system() != "Linux" or platform.machine() != "x86_64":
        return 77
    output = args.output or Path(tempfile.mkdtemp(prefix="p4tc-expire-time-non-exact-"))
    output.mkdir(parents=True, exist_ok=True)

    problems = []
    results = []
    for case, spec in CASES.items():
        case_dir = output / case
        case_dir.mkdir(exist_ok=True)
        source = FIXTURE % {
            "body": spec["body"],
            "key": spec["key"],
            "extra_key": spec.get("extra_key", ""),
        }
        (case_dir / "case.p4").write_text(source)
        if spec.get("refused"):
            result = subprocess.run(
                [
                    str(args.compiler.resolve()),
                    "-I",
                    str(ROOT / "p4include"),
                    str(case_dir / "case.p4"),
                    "-o",
                    str(case_dir),
                ],
                capture_output=True,
                text=True,
            )
            case_problems = []
            if result.returncode == 0:
                case_problems.append("%s: a keyed call on a non-exact table was accepted" % case)
            elif "exact-match tables only" not in result.stderr:
                case_problems.append("%s: the refusal does not say exact-match only" % case)
            problems += case_problems
            results.append(
                {
                    "case": case,
                    "refused": result.returncode != 0,
                    "problems": case_problems,
                    "mutations": [],
                }
            )
            continue
        _, errors = execute(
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
        case_problems = check(case, code, errors)

        frame = bpf_frame(case_dir / "case_control_blocks.c", case_dir, "entry")
        if frame is None:
            case_problems.append("%s: the control block has no tc_ingress_func" % case)
        elif frame > FRAME_LIMIT:
            case_problems.append(
                "%s: the entry function uses a %d-byte frame, limit %d" % (case, frame, FRAME_LIMIT)
            )

        rejected = []
        for index, (label, edited, edited_errors) in enumerate(mutations(case, code, errors)):
            row = {"case": case, "mutation": label, "rejected": False, "reason": ""}
            found = check(case, edited, edited_errors)
            if not found:
                mutant = case_dir / ("mutant%d" % index)
                mutant.mkdir(exist_ok=True)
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
                "key": spec["key"],
                "frame_bytes": frame,
                "frame_limit": FRAME_LIMIT,
                "updates": len(UPDATE_CALL.findall(code)),
                "warnings": REFUSAL.findall(errors),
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
