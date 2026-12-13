#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
#
# SPDX-License-Identifier: Apache-2.0
"""Check digest memcpy sources in generated C, without a P4TC runtime."""

import argparse
import re
import tempfile
from pathlib import Path

import run


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", type=Path, required=True)
    args = parser.parse_args()
    cases = [
        (
            "p4_16_samples/tc-digest-metadata.p4",
            [("user_meta", "metadata_t"), ("&local_digest_0", "local_digest_t")],
        ),
        ("p4tc_samples/digest.p4", [("&mac_learn_digest_0", "mac_learn_digest_t")]),
    ]
    with tempfile.TemporaryDirectory(prefix="p4tc-digest-") as temporary:
        for source, expected in cases:
            directory = Path(temporary) / Path(source).stem
            directory.mkdir()
            run.execute(
                [
                    args.compiler.resolve(),
                    "-I",
                    run.ROOT / "p4include",
                    run.ROOT / "testdata" / source,
                    "-o",
                    directory,
                ],
                directory,
                "p4",
            )
            (generated,) = directory.glob("*_control_blocks.c")
            text = generated.read_text()
            sources = re.findall(
                r"__builtin_memcpy\(ext_params.in_params, ([^,]+), sizeof\(struct (\w+)\s*\)\);",
                text,
            )
            assert sources == expected, f"{source}: expected {expected}, got {sources}"
            print(f"{source}: {sources}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
