#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Mojatatu Networks
#
# SPDX-License-Identifier: Apache-2.0
"""Keep a data-plane expiry update's parameter block off the program's stack.

``set_entry_expire_time`` hands a 292-byte
``p4tc_table_entry_create_bpf_params__local`` to ``bpf_p4tc_entry_update``.
Held in a local object, that block alone left no room for the rest of a real
pipeline in the 512-byte BPF stack, so a program that also maintains counters
could not be compiled at all.  The backend therefore keeps the block in the
per-CPU header metadata (``struct hdr_md``) that the program already owns for
the packet, clears the action value there, fills the filter routing fields and
passes the pointer to the kfunc.

This compiles the supplied ``set_entry_timer_example`` sample, whose two
tables re-arm an entry from their hit action, and checks the emitted shape plus
the stack frame Clang reports for the entry function.  A sample that names no
expire time must not grow its metadata.  Mutated control blocks and headers
must each be rejected, so the check is not satisfied by the shape alone.  It
compiles to BPF only: no BPF load, no VM and no network interface.
"""

import argparse
import json
import platform
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
SAMPLES = ROOT / "testdata/tc/compiler"

EXPIRE_SAMPLE = "set_entry_timer_example"
PLAIN_SAMPLE = "drop_packet_example"
FRAME_LIMIT = 512
SCOPE = (
    "emitted control block and parser header of the supplied samples, with "
    "Clang's reported stack frame; compile and text only, no BPF load and no "
    "packet executed"
)

MEMBER = re.compile(r"struct p4tc_table_entry_create_bpf_params__local\s+p4tc_create_params;")
POINTER = re.compile(
    r"struct p4tc_table_entry_create_bpf_params__local \*update_params = "
    r"&hdrMd->p4tc_create_params;"
)
LOCAL_OBJECT = re.compile(
    r"struct p4tc_table_entry_create_bpf_params__local\s+update_params\s*[=;]"
)
CLEAR = re.compile(
    r"__builtin_memset\(&update_params->act_bpf, 0, sizeof\(update_params->act_bpf\)\);"
)
UPDATE_CALL = re.compile(
    r"bpf_p4tc_entry_update\(skb, update_params, sizeof\(\*update_params\), "
    r"&key, sizeof\(key\)\);"
)
ANY_POINTER = re.compile(
    r"struct p4tc_table_entry_create_bpf_params__local \*update_params = [^;]*;"
)
ROUTING = ("pipeid", "handle", "classid", "chain", "proto", "prio")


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


def check(code, header):
    """Return the problems in an emitted control block and parser header."""
    problems = []
    if not MEMBER.search(header):
        problems.append("hdr_md does not carry the update parameter block")
    if LOCAL_OBJECT.search(code):
        problems.append("an update parameter block is a local object")
    sites = code.count("bpf_p4tc_entry_update")
    if not sites:
        problems.append("the control block updates no entry")
    pointers = POINTER.findall(code)
    calls = UPDATE_CALL.findall(code)
    if len(pointers) != sites:
        problems.append("%d update site(s) but %d point into hdr_md" % (sites, len(pointers)))
    if len(calls) != sites:
        problems.append("%d update site(s) but %d pass the per-CPU block" % (sites, len(calls)))
    for match in ANY_POINTER.finditer(code):
        if not POINTER.match(match.group(0)):
            problems.append("an update site reads %r" % match.group(0))
    if sites and len(CLEAR.findall(code)) != sites:
        problems.append(
            "the action value is cleared at %d of %d update site(s)"
            % (len(CLEAR.findall(code)), sites)
        )
    for field in ROUTING:
        found = len(
            re.findall(r"update_params->%s = p4tc_filter_fields\.%s;" % (field, field), code)
        )
        if found != sites:
            problems.append(
                "the %s routing field is filled at %d of %d update site(s)" % (field, found, sites)
            )
    return problems


def mutations(code, header):
    """Edits that must each be rejected, so the check is not vacuous."""
    rows = []
    if POINTER.search(code):
        rows.append(
            (
                "the update block back on the program stack",
                code.replace(
                    "&hdrMd->p4tc_create_params",
                    "&(struct p4tc_table_entry_create_bpf_params__local){}",
                    1,
                ),
                header,
            )
        )
    if CLEAR.search(code):
        rows.append(
            (
                "the action value left as the previous packet left it",
                code.replace(CLEAR.search(code).group(0) + "\n", "", 1),
                header,
            )
        )
    if MEMBER.search(header):
        rows.append(
            (
                "the header metadata member removed",
                code,
                header.replace(MEMBER.search(header).group(0) + "\n", "", 1),
            )
        )
    for field in ROUTING:
        pattern = re.compile(r"update_params->%s = p4tc_filter_fields\.%s;\n" % (field, field))
        if pattern.search(code):
            rows.append(
                (
                    "the %s routing field left stale" % field,
                    code.replace(pattern.search(code).group(0), "", 1),
                    header,
                )
            )
    if "sizeof(*update_params), &key" in code:
        rows.append(
            (
                "the kfunc handed the block instead of its size",
                code.replace("sizeof(*update_params), &key", "sizeof(update_params), &key", 1),
                header,
            )
        )
    return [row for row in rows if row[1] != code or row[2] != header]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", required=True, type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    if platform.system() != "Linux" or platform.machine() != "x86_64":
        return 77
    output = args.output or Path(tempfile.mkdtemp(prefix="p4tc-expire-time-params-"))
    output.mkdir(parents=True, exist_ok=True)

    shutil.copy2(SAMPLES / (EXPIRE_SAMPLE + ".p4"), output / "case.p4")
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

    # A program that names no expire time must keep its metadata unchanged.
    shutil.copy2(SAMPLES / (PLAIN_SAMPLE + ".p4"), output / "plain.p4")
    execute(
        [args.compiler.resolve(), "-I", ROOT / "p4include", output / "plain.p4", "-o", output],
        output,
        "p4-plain",
    )
    if MEMBER.search((output / "plain_parser.h").read_text()):
        problems.append("a program without set_entry_expire_time carries the update block")
    plain_frame = bpf_frame(output / "plain_control_blocks.c", output, "plain")
    if plain_frame is None:
        problems.append("the plain control block has no tc_ingress_func")
    elif plain_frame > FRAME_LIMIT:
        problems.append("the plain entry function uses a %d-byte frame" % plain_frame)

    rejected = []
    for index, (label, edited, edited_header) in enumerate(mutations(code, header)):
        found = check(edited, edited_header)
        row = {"mutation": label, "rejected": False, "reason": ""}
        mutant = output / ("mutant%d" % index)
        mutant.mkdir(exist_ok=True)
        (mutant / "case_parser.h").write_text(edited_header)
        control = mutant / "case_control_blocks.c"
        control.write_text(edited)
        try:
            mutant_frame = bpf_frame(control, mutant, "entry")
        except AssertionError:
            row["frame_bytes"] = "over the limit: Clang rejects the frame"
        else:
            row["frame_bytes"] = mutant_frame
            if mutant_frame is not None and mutant_frame > FRAME_LIMIT:
                found.append("the entry function uses a %d-byte frame" % mutant_frame)
        row["rejected"] = bool(found)
        row["reason"] = "; ".join(found)
        rejected.append(row)

    record = {
        "status": (
            "pass"
            if not problems and rejected and all(row["rejected"] for row in rejected)
            else "fail"
        ),
        "scope": SCOPE,
        "sample": EXPIRE_SAMPLE,
        "plain_sample": PLAIN_SAMPLE,
        "sites": code.count("bpf_p4tc_entry_update"),
        "frame_bytes": frame,
        "frame_limit": FRAME_LIMIT,
        "problems": problems,
        "mutations": rejected,
    }
    (output / "result.json").write_text(json.dumps(record, indent=2) + "\n")
    print(json.dumps(record, indent=2))
    return 0 if record["status"] == "pass" else 1


if __name__ == "__main__":
    raise SystemExit(main())
