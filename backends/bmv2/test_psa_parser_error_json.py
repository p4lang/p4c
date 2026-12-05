# SPDX-FileCopyrightText: 2026 Abhishek Agarwal
#
# SPDX-License-Identifier: Apache-2.0

import json
import subprocess
import sys
import tempfile
from pathlib import Path


def main(compiler, source, includes):
    with tempfile.TemporaryDirectory() as directory:
        output = Path(directory) / "program.json"
        subprocess.run([compiler, "-I", includes, "-o", output, source], check=True)
        program = json.loads(output.read_text())

    errors = dict(program["errors"])
    verify_codes = [
        int(operation["parameters"][1]["value"], 16)
        for parser in program["parsers"]
        for state in parser["parse_states"]
        for operation in state["parser_ops"]
        if operation["op"] == "verify"
    ]
    assert errors.get("InvalidEthernetType") in verify_codes, (errors, verify_codes)


if __name__ == "__main__":
    main(*sys.argv[1:])
