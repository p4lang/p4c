#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Mojatatu Networks
#
# SPDX-License-Identifier: Apache-2.0
"""Check the C type the tc target emits for scalar widths at the boundaries.

The tc target holds a field as a primitive scalar only at widths that fit
u8/u16/u32/u64 (at most 16, 25..32 and 57..64) and as a byte array otherwise.
Compile a header with a field on each side of every boundary and check the
declarations in the generated C header; no P4TC runtime is needed.
"""

import argparse
import re
import tempfile
from pathlib import Path

import run

FIXTURE = run.ROOT / "testdata/tc/tc-codegen-scalar-widths.p4"

# The declaration expected in struct widths_t for each field.
EXPECTED = [
    "u8 w8",
    "u16 w16",
    "u8 w17[3]",
    "u8 w24[3]",
    "u32 w25",
    "u32 w32",
    "u8 w33[5]",
    "u8 w56[7]",
    "u64 w57",
    "u64 w64",
    "u8 w72[9]",
    "s8 s8",
    "s16 s16",
    "u8 s24[3]",
    "s32 s32",
    "s64 s57",
    "u8 pad",
    "u8 pad2",
]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", type=Path, required=True)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="p4tc-scalar-widths-") as temporary:
        directory = Path(temporary)
        run.execute(
            [
                args.compiler.resolve(),
                "-I",
                run.ROOT / "p4include",
                FIXTURE,
                "-o",
                directory,
            ],
            directory,
            "p4",
        )
        (generated,) = directory.glob("*_parser.h")
        text = generated.read_text()
        block = re.search(r"struct widths_t \{(.*?)\n\};", text, re.S)
        assert block is not None, "struct widths_t missing from generated header"
        body = block.group(1)
        for declaration in EXPECTED:
            assert re.search(
                rf"^\s*{re.escape(declaration)};", body, re.M
            ), f"expected declaration {declaration!r} in:\n{body}"
            name = re.match(r"\S+\s+(\w+)", declaration).group(1)
            declared = re.findall(rf"^\s*\w+\s+{re.escape(name)}(?:\[\d+\])?;", body, re.M)
            assert len(declared) == 1, f"expected one declaration of {name!r} in:\n{body}"
        print("scalar widths: " + ", ".join(EXPECTED))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
