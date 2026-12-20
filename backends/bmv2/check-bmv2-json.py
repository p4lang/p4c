#!/usr/bin/env python3

# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
#
# SPDX-License-Identifier: Apache-2.0

"""Compiles a P4 program for BMv2 and checks values in the JSON output.

Usage: check-bmv2-json.py COMPILER P4_FILE CHECK...

Each CHECK is SECTION/NAME/KEY[/KEY...]=VALUE. SECTION is "tables" (the tables
of all pipelines) or a top-level list of the JSON, such as "action_profiles".
NAME is the "name" of an object in it, the KEYs lead to a value in that object
(a number selects a list element), and VALUE is a JSON value. For example:

    tables/MyIC.tbl_idle_timeout/support_timeout=true

Some settings, such as the idle timeout of a table, have no effect that an STF
test can observe, so tests check them in the JSON with this script.
"""

import json
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import Any, Dict, List


def objects_in(program: Dict[str, Any], section: str) -> List[Any]:
    if section == "tables":
        return [table for pipeline in program["pipelines"] for table in pipeline["tables"]]
    return program.get(section, [])


def run_check(program: Dict[str, Any], check: str) -> bool:
    path, sep, value = check.partition("=")
    parts = path.split("/")
    if not sep or len(parts) < 3:
        print(f"Invalid check {check!r}")
        return False
    section, name, keys = parts[0], parts[1], parts[2:]
    matches = [obj for obj in objects_in(program, section) if obj.get("name") == name]
    if len(matches) != 1:
        print(f"{check}: found {len(matches)} objects named {name!r} in {section!r}")
        return False
    actual = matches[0]
    for key in keys:
        try:
            actual = actual[int(key)] if isinstance(actual, list) else actual[key]
        except (KeyError, IndexError, ValueError, TypeError):
            print(f"{check}: no {key!r} in {json.dumps(actual)}")
            return False
    if actual != json.loads(value):
        print(f"{check}: the value is {json.dumps(actual)}")
        return False
    return True


def main(argv: List[str]) -> int:
    if len(argv) < 4:
        print(__doc__)
        return 2
    compiler, p4_file, checks = argv[1], argv[2], argv[3:]
    with tempfile.TemporaryDirectory() as tmpdir:
        json_file = Path(tmpdir) / "program.json"
        result = subprocess.run([compiler, "-o", str(json_file), p4_file], check=False)
        if result.returncode != 0:
            print(f"{compiler} failed with exit code {result.returncode}")
            return 1
        program = json.loads(json_file.read_text())
    failures = [check for check in checks if not run_check(program, check)]
    print(f"{len(checks) - len(failures)} of {len(checks)} checks passed")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
