#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Mojatatu Networks
#
# SPDX-License-Identifier: Apache-2.0
"""A rejected add_entry() must end the compilation, not the compiler.

The samples under ``testdata/tc/compiler/errors`` are expected to fail, but that
alone proves little: a compiler that crashes on them fails too.  These checks
compile three ways of misusing add_entry() and require the exit a diagnostic
deserves (status 1, no signal), naming the one message each case is about.  The
cases come from the error samples, so the samples and these assertions cannot
drift apart: a call outside an action, a parameter literal with more members
than the named action has parameters, and a variable of struct type where only
a struct literal is accepted.
"""

import argparse
import json
import platform
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
SAMPLES = ROOT / "testdata" / "tc" / "compiler" / "errors"

SCOPE = (
    "the exit status and diagnostic of compiling three misuses of add_entry(); "
    "compile only, no BPF load and no packet executed"
)

CASES = {
    "add_entry_statement_errors": "add_entry extern can only be used in an action",
    "add_entry_extra_params_errors": (
        "Action params in add_entry should be same as no of action parameters"
    ),
    "add_entry_params_var_errors": "must be written as a struct literal",
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", required=True, type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    if platform.system() != "Linux" or platform.machine() != "x86_64":
        return 77
    output = args.output or Path(tempfile.mkdtemp(prefix="p4tc-add-entry-diagnostics-"))
    output.mkdir(parents=True, exist_ok=True)

    problems = []
    results = {}
    for name, expected in CASES.items():
        sample = SAMPLES / (name + ".p4")
        case_dir = output / name
        case_dir.mkdir(exist_ok=True)
        result = subprocess.run(
            [
                str(args.compiler.resolve()),
                "-I",
                str(ROOT / "p4include"),
                str(sample),
                "-o",
                str(case_dir),
            ],
            capture_output=True,
            text=True,
        )
        # Status 1 is the exit of a program the compiler rejected.  A signal
        # (reported by subprocess as a negative status) or any other exit is the
        # compiler failing on the program rather than rejecting it.
        clean_rejection = result.returncode == 1
        named = expected in result.stderr
        results[name] = {
            "returncode": result.returncode,
            "diagnostic_named": named,
            "clean_rejection": clean_rejection,
        }
        if not clean_rejection:
            problems.append(
                "%s: the compiler exited %d; a rejected program must exit 1"
                % (name, result.returncode)
            )
        if not named:
            problems.append("%s: the diagnostic does not name %r" % (name, expected))

    record = {
        "status": "pass" if not problems else "fail",
        "scope": SCOPE,
        "cases": results,
        "problems": problems,
    }
    (output / "result.json").write_text(json.dumps(record, indent=2) + "\n")
    print(json.dumps(record, indent=2))
    return 0 if record["status"] == "pass" else 1


if __name__ == "__main__":
    sys.exit(main())
