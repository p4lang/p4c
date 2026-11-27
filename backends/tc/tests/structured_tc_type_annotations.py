# SPDX-FileCopyrightText: 2026 SammyRyuga
#
# SPDX-License-Identifier: Apache-2.0

"""Check structured tc_type bodies on fields, action parameters, and keys."""

import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory


def replace_once(source, original, replacement):
    count = source.count(original)
    if count != 1:
        raise ValueError(f"Expected one fixture fragment {original!r}, found {count}")
    return source.replace(original, replacement, 1)


def generated_files(directory):
    files = {}
    for path in directory.iterdir():
        if path.suffix in (".c", ".h", ".json", ".template"):
            contents = path.read_text()
            if path.suffix in (".c", ".h"):
                contents = "\n".join(contents.splitlines()[2:])
            files[path.name] = contents
    assert len(files) == 5, f"Expected five compiler artifacts, got {sorted(files)}"
    return files


def main():
    compiler, fixture = map(Path, sys.argv[1:])
    source = fixture.read_text()
    locations = {
        "header": ('@tc_type ("macaddr") bit<48> dstAddr;', "bit<48> dstAddr;", "macaddr"),
        "parameter": ('@tc_type("macaddr") bit<48> dmac', "bit<48> dmac", "macaddr"),
        "key": (
            'hdr.ipv4.srcAddr : exact @tc_type ("ipv4");',
            "hdr.ipv4.srcAddr : exact",
            "ipv4",
        ),
    }
    cases = [("ordinary", source, None)]
    diagnostic = "@tc_type: expected exactly one string argument"
    for location, (original, declaration, value) in locations.items():
        bodies = {
            "empty": "[]",
            "named": f'[k="{value}"]',
            "number": "[1]",
            "boolean": "[true]",
            "extra": f'["{value}", "x"]',
            "folded-number": "[1 + 2]",
            "string": f'["{value}"]',
            "folded-string": f'["{value[:2]}" ++ "{value[2:]}"]',
            "trailing-comma": f'["{value}",]',
        }
        for body_name, body in bodies.items():
            annotation = f"@tc_type{body}"
            replacement = (
                f"{declaration} {annotation};"
                if location == "key"
                else f"{annotation} {declaration}"
            )
            program = replace_once(source, original, replacement)
            expected = (
                None if body_name in ("string", "folded-string", "trailing-comma") else diagnostic
            )
            cases.append((f"{location}-{body_name}", program, expected))
    header, declaration, _ = locations["header"]
    for name, annotation in (
        ("ordinary-number", "@tc_type(1)"),
        ("ordinary-extra", '@tc_type("macaddr", "x")'),
    ):
        program = replace_once(source, header, f"{annotation} {declaration}")
        cases.append((name, program, "syntax error"))

    failures = []
    with TemporaryDirectory() as directory:
        reference = None
        for name, program, expected_diagnostic in cases:
            output = Path(directory) / name
            output.mkdir()
            input_file = output / fixture.name
            input_file.write_text(program)
            result = subprocess.run(
                [compiler, input_file, "-o", output], capture_output=True, text=True
            )
            try:
                assert "Compiler Bug" not in result.stderr, "Internal compiler error"
                assert result.returncode == (
                    0 if expected_diagnostic is None else 1
                ), f"Unexpected compiler exit {result.returncode}"
                if expected_diagnostic is not None:
                    assert expected_diagnostic in result.stderr, "Missing annotation diagnostic"
                    assert f"{input_file}(" in result.stderr, "Missing source location"
                elif reference is None:
                    reference = generated_files(output)
                else:
                    assert generated_files(output) == reference, "Generated artifacts changed"
                print(f"PASS {name}")
            except AssertionError as error:
                failures.append(f"{name}: {error}\n{result.stderr}")
                print(f"FAIL {name}")
    if failures:
        print("\n".join(failures), file=sys.stderr)
    return int(bool(failures))


if __name__ == "__main__":
    sys.exit(main())
