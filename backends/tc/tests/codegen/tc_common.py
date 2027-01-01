# SPDX-FileCopyrightText: 2026 Mojatatu Networks
#
# SPDX-License-Identifier: Apache-2.0
"""Helpers shared by the TC codegen tests."""

import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]


def execute(argv, directory, tag, expect_success=True):
    directory = Path(directory)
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
    directory = Path(directory)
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
