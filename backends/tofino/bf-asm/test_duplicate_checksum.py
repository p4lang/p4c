# SPDX-FileCopyrightText: 2026 Aditya Gupta
#
# SPDX-License-Identifier: Apache-2.0
"""Regression test for p4lang/p4c#6211."""

import subprocess
import sys
import tempfile
from pathlib import Path

PREFIX = """version:
  target: Tofino2
deparser ingress:
  pov: H0
  partial_checksum 4:
"""
INPUT = "    - H44: { pov: H0(11) }\n"
# Sharing row 7, bus 0 makes gateway pass3 inspect the exact-match table's crossbar.
SUFFIX = """  full_checksum 4:
    - partial_checksum 4: { pov: H0(11) }
stage 0 ingress:
  gateway cond-1 0:
    name: cond-1
    input_xbar:
      exact group 0: { 16: MB1 }
    row: 7
    bus: 0
    unit: 0
    match: { 0: MB1 }
    0x12:
      next: END
    miss:
      next: END
  exact_match lookup 1:
    row: 7
    bus: 0
    column: 2
    ways: [ { group: 0, index: 0..9, rams: [ [7, 2] ] } ]
    input_xbar:
      exact group 0: { 0: B0 }
    match: B0
    format: { match: 0..7, version: 8..11, action: 12..12 }
    hit: [ END ]
    miss: END
    instruction: lookup(action, $DEFAULT)
    actions:
      noop(1, 1):
      - handle: 0x20000001
"""


def check(bfas, duplicates):
    with tempfile.TemporaryDirectory() as workdir:
        source = Path(workdir) / "issue6211.bfa"
        (source.parent / "logs").mkdir()
        source.write_text(PREFIX + INPUT * (1 + duplicates) + SUFFIX)
        result = subprocess.run(
            [bfas, "--target", "tofino2", "--partial", "--no-bin", "--no-warn", source.name],
            cwd=workdir,
            capture_output=True,
            text=True,
        )
    first = len(PREFIX.splitlines()) + 1
    expected = [
        f"{source.name}:{first + i}: error: bytes within H44 appear multiple times in checksum 4"
        for i in range(1, duplicates + 1)
    ]
    errors = [line for line in result.stderr.splitlines() if "error:" in line]
    if (
        result.returncode != (1 if duplicates else 0)
        or errors != expected
        or "Assembler Bug" in result.stderr
    ):
        raise AssertionError(
            f"{duplicates} duplicates: expected {expected}, got exit {result.returncode}\n"
            f"{result.stdout}{result.stderr}"
        )


if __name__ == "__main__":
    for count in range(3):
        check(sys.argv[1], count)
