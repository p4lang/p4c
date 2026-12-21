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
program reads when the condition does not hold.  Mutated control blocks must each
be rejected, so the check is not satisfied by shape alone.  It compiles to BPF
only: no BPF load, no VM and no network interface touched.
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


def execute(argv, directory, tag, expect_success=True):
    result = subprocess.run([str(x) for x in argv], capture_output=True, text=True)
    (directory / (tag + ".stdout")).write_text(result.stdout)
    (directory / (tag + ".stderr")).write_text(result.stderr)
    if expect_success and result.returncode:
        raise AssertionError(f"{tag}: exit {result.returncode}: {result.stderr}")
    return result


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
    return problems


def conditional_mutations(code):
    """Edits the conditional check must reject."""
    flat = normalise(code)
    rows = []
    if "if (hdr->ipv4.ttl!=0) { /* construct key */" in flat:
        rows.append(
            (
                "the create no longer guarded by its condition",
                flat.replace(
                    "if (hdr->ipv4.ttl!=0) { /* construct key */", "/* construct key */", 1
                ),
            )
        )
    if "else { user_meta->create_status = P4TC_ADD_ENTRY_NOT_DONE; }" in flat:
        rows.append(
            (
                "a create the condition refused reported as done",
                flat.replace(
                    "else { user_meta->create_status = P4TC_ADD_ENTRY_NOT_DONE; }",
                    "else { user_meta->create_status = P4TC_ADD_ENTRY_SUCCESS; }",
                    1,
                ),
            )
        )
    return [row for row in rows if row[1] != flat]


def statement_problems(code):
    """A program that ignores the result keeps the plain statement form."""
    problems = []
    if len(STATEMENT_CREATE.findall(code)) != 1:
        problems.append("the statement form does not emit exactly one create")
    if STATUS_VARIABLE.search(code):
        problems.append("a create whose result is ignored still captures it")
    return problems


def mutations(code):
    """Edits that must each be rejected, so the check is not vacuous."""
    rows = []
    status = STATUS.search(normalise(code))
    create = CREATE.search(normalise(code))
    if status is not None:
        rows.append(
            (
                "the create result no longer reaches the program",
                normalise(code).replace(STATUS.search(normalise(code)).group(0), "", 1),
            )
        )
    if create is not None:
        rows.append(
            (
                "the kfunc's result written as a value, not compared",
                normalise(code).replace(
                    "int p4tc_create_status = bpf_p4tc_entry_create_on_miss",
                    "int p4tc_create_status = 0 || bpf_p4tc_entry_create_on_miss",
                    1,
                ),
            )
        )
    if status is not None:
        rows.append(
            (
                "a full table reported as an existing key",
                normalise(code).replace("P4TC_ADD_ENTRY_NO_SPACE", "P4TC_ADD_ENTRY_EXISTS", 1),
            )
        )
    if "bpf_p4tc_entry_create_on_miss" in code:
        rows.append(
            (
                "the create call dropped, which is what an assignment used to do",
                normalise(code).replace(
                    "int p4tc_create_status = bpf_p4tc_entry_create_on_miss(skb, "
                    "update_params, sizeof(*update_params), &key, sizeof(key));",
                    "",
                    1,
                ),
            )
        )
    return rows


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

    def reject(rows, problems_of, given_header, tag):
        """Compile each mutant whose text still passes, and collect the verdicts."""
        rejected = []
        for index, (label, edited) in enumerate(rows):
            row = {"mutation": label, "rejected": False, "reason": ""}
            found = problems_of(edited, given_header)
            if not found:
                mutant = output / (tag + "mutant%d" % index)
                mutant.mkdir(exist_ok=True)
                (mutant / "case_parser.h").write_text(given_header)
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
        return rejected

    rejected = reject(mutations(code), check, header, "")
    rejected += reject(
        conditional_mutations(conditional_code),
        conditional_problems,
        conditional_header,
        "conditional-",
    )

    record = {
        "status": (
            "pass"
            if not problems and rejected and all(row["rejected"] for row in rejected)
            else "fail"
        ),
        "scope": SCOPE,
        "statement_sample": STATEMENT_SAMPLE,
        "frame_bytes": frame,
        "frame_limit": FRAME_LIMIT,
        "conditional_frame_bytes": conditional_frame,
        "problems": problems,
        "mutations": rejected,
    }
    (output / "result.json").write_text(json.dumps(record, indent=2) + "\n")
    print(json.dumps(record, indent=2))
    return 0 if record["status"] == "pass" else 1


if __name__ == "__main__":
    raise SystemExit(main())
