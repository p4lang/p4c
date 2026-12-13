#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Mojatatu Networks
#
# SPDX-License-Identifier: Apache-2.0
"""Check emitted template constants against the iproute2 parser.

Every other oracle in this directory models the runtime's grammar: it decodes a
value with int(token, 0) or with a pattern we wrote down. A form the runtime
cannot read therefore passes. This test asks the real parser instead: it links
the iproute2 tree's tc/p4_types.c, the same code tc uses when it loads a
template, and feeds it every constant the compiler emitted.

Accepted constants are compared with the value AND the mask the runtime
writes: a parser that drops a mask, or one that silently stores only the low
half of a wide value, would otherwise pass on the verdict alone. The expected
bytes are authored in EXPECTED, one entry per fixture constant, and are never
derived from the token the compiler emitted. A compiler that drops a suffix
such as "/0xff000000" changes the decoded mask while the expectation stays
fixed, so the comparison fails; a constant without an expectation and an
expectation without a constant are both failures.

The parser is built from the tree named by --iproute2 (or $P4TC_IPROUTE2). When
no tree is configured the test skips; a tree that is present but cannot produce
the parser fails the run, so a CI job that is meant to exercise the parser
cannot pass by skipping. The driver links only the libraries the tree was
configured with, read from its config.mk. The tokens the parser must refuse are
listed below. A tree whose parser accepts them predates the bit<128>/IPv6-mask
grammar fix: the emitted corpus is still checked, the negative half is only
reported, and --expect-fixed turns that report into a failure for a run that is
meant to have the fix.
"""

import argparse
import json
import os
import platform
import shlex
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

import register_init
import run

HERE = Path(__file__).resolve().parent

# The compiler emits these; both are compiled here so the parser sees the text
# of the artifact and not a transcription of it.
FIXTURES = {
    'register-init': 'testdata/tc/tc-register-init.p4',
    'typed-keys': 'testdata/tc/compiler/const_typed_keys.p4',
    'action-argument': 'testdata/tc/compiler/test_ipv6_example.p4',
}

# Values the parser has to refuse. None of them is emitted by the compiler, so
# a parser that accepts one cannot be trusted to judge the emitted text.
REJECTED = [
    ('bit128', '12345', 'decimal where the type requires hexadecimal'),
    ('bit128', '0', 'a bare zero has no prefix'),
    ('bit128', '0100', 'a leading zero is not a hexadecimal prefix'),
    ('bit128', '0ff', 'a leading zero is not a hexadecimal prefix'),
    ('bit128', '0xzz', 'not a number'),
    ('bit32', '0xzz', 'not a number'),
    (
        'ipv6',
        '1:db8:0:0:0:0:0:0/0x00ffffff0000000000000000000000',
        'a mask that is not 32 hexadecimal digits',
    ),
]

LIBRARY_DIRS = (
    '/usr/lib/x86_64-linux-gnu',
    '/usr/lib64',
    '/usr/lib',
    '/lib/x86_64-linux-gnu',
)


def optional_path(value):
    return Path(value) if value else None


def shared_library(name):
    for directory in LIBRARY_DIRS:
        candidate = Path(directory) / name
        if candidate.exists():
            return str(candidate)
    return None


def configured_with(iproute2, switch):
    """Whether the tree was configured with a HAVE_* dependency.

    iproute2 writes its configure result to config.mk, so the driver links only
    the libraries that tree was built against. A tree configured without libcap
    has no drop_cap to resolve, and the host that built it may not have libcap at
    all; adding the flag there turns a working tree into a skipped test.
    """
    config = iproute2 / 'config.mk'
    if not config.exists():
        return False
    for line in config.read_text().splitlines():
        line = line.strip()
        for separator in (':=', '='):
            prefix = switch + separator
            if line.startswith(prefix):
                return line[len(prefix) :].strip() == 'y'
    return False


def build_driver(iproute2, output):
    """Compile tc/p4_types.c and the driver into one binary.

    The archive members the parser needs pull in two helpers that live outside
    it: libnetlink for attribute handling and libcap for utils' drop_cap. Each is
    linked only when the tree was configured with it, and is taken from the host
    as a shared object when no development symlink is installed.
    """
    source = iproute2 / 'tc/p4_types.c'
    if not source.exists():
        return None, f'{source} not found'
    library = iproute2 / 'lib/libutil.a'
    if not library.exists():
        return None, f'{library} not found: run make in {iproute2}'

    command = [
        os.environ.get('CC', 'cc'),
        '-O1',
        '-o',
        str(output),
        str(HERE / 'grammar_driver.c'),
        str(source),
        f'-I{iproute2 / "include"}',
        f'-I{iproute2 / "tc"}',
        f'-I{iproute2 / "include/uapi"}',
        f'-L{iproute2 / "lib"}',
        '-Wl,--start-group',
        '-lutil',
        '-lnetlink',
        '-Wl,--end-group',
    ]
    for switch, name, fallback in (
        ('HAVE_MNL', 'libmnl', '-lmnl'),
        ('HAVE_CAP', 'libcap', '-lcap'),
    ):
        if configured_with(iproute2, switch):
            command.append(
                shared_library(f'{name}.so.0') or shared_library(f'{name}.so') or fallback
            )

    result = subprocess.run(command, capture_output=True)
    if result.returncode:
        return None, result.stderr.decode(errors='replace')
    return output, None


def parse(driver, pairs):
    """Return the parser's verdict for each (ptype, token) pair, in order."""
    payload = ''.join(f'{ptype}\t{token}\n' for ptype, token in pairs)
    result = subprocess.run([str(driver)], input=payload.encode(), capture_output=True)
    if result.returncode:
        raise AssertionError(result.stderr.decode(errors='replace'))
    verdicts = result.stdout.decode().splitlines()
    if len(verdicts) != len(pairs):
        raise AssertionError(f'parser answered {len(verdicts)} of {len(pairs)} tokens')
    return verdicts, result.stderr.decode(errors='replace')


def decode(verdict):
    fields = verdict.split('\t')
    if fields[0] == 'reject':
        return None
    if fields[0] == 'error':
        raise AssertionError(verdict)
    return bytes.fromhex(fields[1]), bytes.fromhex(fields[2])


# The expected bytes, authored per fixture constant and never derived from the
# token the compiler emitted. A dropped suffix such as "/0xff000000" changes the
# decoded mask while these bytes stay fixed, so the comparison fails. Value and
# mask are the bytes the runtime parser writes for the constant: bit and int
# types are little-endian, be, bit<128>, IPv4 and IPv6 are big-endian, and only
# a type that carries a mask writes one (bit<128> does not). A ternary key is
# stored with its value already masked, so the second IPv6 entry below is
# 128w0x20010db8... ANDed with 128w0x00ffffff...
EXPECTED = {
    'register-init': {
        'Ingress.scalar.a_value': ('0d000000', 'ffffffff'),
        'Ingress.wide.a_value': ('1032547698badcfe', 'ffffffffffffffff'),
        'Ingress.pair.protocol': ('11', 'ff'),
        'Ingress.pair.aux': ('16', 'ff'),
        'Ingress.zero.a_value': ('00000000', 'ffffffff'),
    },
    'typed-keys': {
        'typed_keys[0].hdr.ipv4.dstAddr': ('0a000001', 'ffffffff'),
        'typed_keys[0].hdr.ipv6.dstAddr': (
            '20010db8000000000000000000000001',
            'ffffffffffffffffffffffffffffffff',
        ),
        'typed_keys[1].hdr.ipv4.dstAddr': ('0a000000', 'ff000000'),
        'typed_keys[1].hdr.ipv6.dstAddr': (
            '00010db8000000000000000000000000',
            '00ffffff000000000000000000000000',
        ),
    },
    'action-argument': {
        'case/MainControlImpl/set_dst.addr6': (
            'ffff111122223333444455556666aaaa',
            '00000000000000000000000000000000',
        ),
    },
    'wide-128': {
        'Ingress.scalar.a_value': ('0d000000', 'ffffffff'),
        'Ingress.wide.a_value': (
            'fedcba98765432100123456789abcdef',
            '00000000000000000000000000000000',
        ),
        'Ingress.pair.protocol': ('11', 'ff'),
        'Ingress.pair.aux': ('16', 'ff'),
        'Ingress.zero.a_value': ('00000000', 'ffffffff'),
    },
    'wide-128-leading-zero': {
        'Ingress.scalar.a_value': ('0d000000', 'ffffffff'),
        'Ingress.wide.a_value': (
            '0123456789abcdef0123456789abcdef',
            '00000000000000000000000000000000',
        ),
        'Ingress.pair.protocol': ('11', 'ff'),
        'Ingress.pair.aux': ('16', 'ff'),
        'Ingress.zero.a_value': ('00000000', 'ffffffff'),
    },
}


def expected_bytes(fixture, label):
    """The authored value and mask bytes for one fixture constant."""
    try:
        return EXPECTED[fixture][label]
    except KeyError:
        raise AssertionError(f'{fixture}: no expectation for {label!r}')


def register_defaults(directory):
    """Every extern control-path default, with the type the artifact declares."""
    metadata = json.loads((directory / 'case.json').read_text())
    if not metadata.get('externs'):
        return []
    spellings = register_init.emitted(directory)[1]
    cases = []
    for instance in metadata['externs'][0]['instances']:
        for param in instance['params']:
            if param['attr'] == 'tc_key':
                continue
            token = spellings[instance['inst_name']][param['name']]
            if token is None:
                continue
            label = f'{instance["inst_name"]}.{param["name"]}'
            cases.append((param['type'], token, label))
    return cases


def typed_key_entries(directory):
    """Every key value and mask in a table entry, typed from the introspection.

    The label carries the table name and the entry's ordinal, so two entries
    that populate the same field have distinct expectations.
    """
    metadata = json.loads((directory / 'case.json').read_text())
    text = (directory / 'case.template').read_text().replace('\\\n', ' ')
    cases = []
    for table in metadata['tables']:
        keys = {key['name']: key for key in table['keyfields']}
        name = table['name'].rsplit('/', 1)[-1]
        entry = 0
        for line in text.splitlines():
            tokens = shlex.split(line)
            if not tokens or 'entry' not in tokens:
                continue
            if not any(token.endswith(f'/{table["name"]}') for token in tokens):
                continue
            position = tokens.index('entry') + 1
            while position + 1 < len(tokens) and tokens[position] in keys:
                field = tokens[position]
                token = tokens[position + 1]
                cases.append((keys[field]['type'], token, f'{name}[{entry}].{field}'))
                position += 2
            entry += 1
    return cases


def action_arguments(directory):
    """Every constant action argument, typed from the introspection."""
    metadata = json.loads((directory / 'case.json').read_text())
    text = (directory / 'case.template').read_text().replace('\\\n', ' ')
    pipeline = metadata.get('pipeline_name', '')
    signatures = {}
    for table in metadata.get('tables', []):
        for action in table['actions']:
            name = f'{pipeline}/{action["name"]}'
            signatures[name] = {param['name']: param for param in action['params']}
    cases = []
    for line in text.splitlines():
        tokens = shlex.split(line)
        if 'action' not in tokens:
            continue
        position = tokens.index('action') + 1
        if position >= len(tokens):
            continue
        name = tokens[position]
        if name not in signatures:
            continue
        position += 1
        while position + 2 < len(tokens) and tokens[position] == 'param':
            argname, token = tokens[position + 1], tokens[position + 2]
            param = signatures[name].get(argname)
            if param is None:
                break
            cases.append((param['type'], token, f'{name}.{argname}'))
            position += 3
    return cases


def collect(compiler, root):
    """Compile the fixtures and gather the constants they emitted."""
    directories = []
    for name, source in FIXTURES.items():
        directory = root / name
        directory.mkdir(exist_ok=True)
        shutil.copyfile(run.ROOT / source, directory / 'case.p4')
        run.execute(
            [compiler, '-I', run.ROOT / 'p4include', directory / 'case.p4', '-o', directory],
            directory,
            'p4',
        )
        directories.append(directory)

    # The 128-bit Register default only exists in the source-level variant that
    # widens the Register, so take it from the one place that defines it.
    variants = root / 'variants'
    variants.mkdir(exist_ok=True)
    register_init.variants(compiler, variants)
    for name in ('wide-128', 'wide-128-leading-zero'):
        directories.append(variants / name)

    cases = []
    for directory in directories:
        for ptype, token, label in (
            register_defaults(directory)
            + typed_key_entries(directory)
            + action_arguments(directory)
        ):
            cases.append((directory.name, ptype, token, label))
    return cases


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--compiler', type=Path, required=True)
    parser.add_argument(
        '--iproute2',
        type=optional_path,
        default=optional_path(os.environ.get('P4TC_IPROUTE2')),
        help='a built iproute2 tree; the parser is compiled from its tc/p4_types.c',
    )
    parser.add_argument(
        '--expect-fixed',
        action='store_true',
        help='fail instead of skipping when the parser predates the grammar fix',
    )
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()

    if platform.system() != 'Linux' or platform.machine() != 'x86_64':
        print('SKIP: the parser is only exercised on Linux x86-64')
        return 77
    if args.iproute2 is None:
        print('SKIP: no iproute2 tree given (--iproute2 or P4TC_IPROUTE2)')
        return 77
    iproute2 = args.iproute2.resolve()
    if not iproute2.is_dir():
        print(f'SKIP: {iproute2} is not a directory')
        return 77

    root = args.output
    temporary = None
    if root is None:
        temporary = tempfile.TemporaryDirectory(prefix='p4tc-grammar-')
        root = Path(temporary.name)
    root.mkdir(parents=True, exist_ok=True)

    driver, error = build_driver(iproute2, root / 'grammar-driver')
    if driver is None:
        print(f'FAIL: cannot build the parser from {iproute2}\n{error}')
        return 1
    print(f'parser: {iproute2}/tc/p4_types.c')

    cases = collect(args.compiler.resolve(), root)
    if not cases:
        print('FAIL: no emitted constant was collected')
        return 1

    verdicts, diagnostics = parse(driver, [(ptype, token) for _, ptype, token, _ in cases])
    failures = []
    records = []
    matched = set()
    for (fixture, ptype, token, label), verdict in zip(cases, verdicts):
        decoded = decode(verdict)
        record = {'fixture': fixture, 'label': label, 'type': ptype, 'token': token}
        try:
            expected_value, expected_mask = expected_bytes(fixture, label)
        except AssertionError as error:
            failures.append(str(error))
            record.update(
                {'value': None, 'mask': None, 'expected_value': None, 'expected_mask': None}
            )
            records.append(record)
            continue
        matched.add((fixture, label))
        if decoded is None:
            failures.append(f'{fixture}: the parser rejects {label} {ptype} value {token!r}')
            record.update(
                {
                    'value': None,
                    'mask': None,
                    'expected_value': expected_value,
                    'expected_mask': expected_mask,
                }
            )
            records.append(record)
            continue
        if decoded != (bytes.fromhex(expected_value), bytes.fromhex(expected_mask)):
            failures.append(
                f'{fixture}: {label} token {token!r} decodes to value {decoded[0].hex()} '
                f'mask {decoded[1].hex()}, expected value {expected_value} mask {expected_mask}'
            )
        record.update(
            {
                'value': decoded[0].hex(),
                'mask': decoded[1].hex(),
                'expected_value': expected_value,
                'expected_mask': expected_mask,
            }
        )
        records.append(record)

    # An expectation that no emitted constant matched means the fixture stopped
    # exercising the form it is there to pin down.
    for fixture, expectations in EXPECTED.items():
        for label in expectations:
            if (fixture, label) not in matched:
                failures.append(f'{fixture}: expectation for {label!r} has no emitted constant')

    # The negative half: the parser has to refuse forms the compiler never
    # emits, or a green run says nothing about the ones it does.
    rejected_verdicts, _ = parse(driver, [(ptype, token) for ptype, token, _ in REJECTED])
    accepted = [
        f'{ptype} {token!r}: the parser accepts it ({reason})'
        for (ptype, token, reason), verdict in zip(REJECTED, rejected_verdicts)
        if decode(verdict) is not None
    ]

    record = {
        'iproute2': str(iproute2),
        'parser': str(driver),
        'checked': len(cases),
        'types': sorted({ptype for _, ptype, _, _ in cases}),
        'cases': records,
        'strict': not accepted,
        'failures': failures,
        'unexpected_accepts': accepted,
        'diagnostics': diagnostics,
    }
    (root / 'result.json').write_text(json.dumps(record, indent=2) + '\n')
    print(json.dumps(record, indent=2))

    if failures:
        return 1
    if accepted:
        # The corpus half of this test still stands: every constant the
        # compiler wrote was read by the runtime's own parser and decoded to
        # the expected bytes. What a lenient parser cannot show is that it
        # would have rejected a malformed one, so the negative half is
        # reported and only fails when the caller says the fix is in the tree.
        print(
            'NOTE: this iproute2 predates the bit<128>/IPv6-mask grammar fix, '
            'so the negative half is informational here'
        )
        return 1 if args.expect_fixed else 0
    return 0


if __name__ == '__main__':
    sys.exit(main())
