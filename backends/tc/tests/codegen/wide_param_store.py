#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Mojatatu Networks
#
# SPDX-License-Identifier: Apache-2.0
"""Copy a learned parameter wider than 64 bits into the entry it is stored in.

An action parameter of 128 bits has no C integer type, so the value type keeps
it as a byte array.  A store of such a parameter into ``update_act_bpf_val``
therefore cannot be an assignment: both sides are arrays, and C does not assign
arrays.  The value has to be read out of its storage with ``loadfrom_128()`` and
copied into the parameter with ``assign_128()``.

The first sample learns two plain wide parameters with ``add_entry``; a second
program learns the same parameters with a byte-order annotation on one side and
not the other.  Both generated units are compiled with Clang so an undeclared
helper or an array assignment fails here, not at BPF load.  It compiles only:
no BPF load, no VM and no network interface.
"""

import argparse
import json
import platform
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from tc_common import ROOT, includes

SAMPLE = ROOT / 'testdata/tc/tc-wide-param-store.p4'
ACTION = 'Ingress_restore'
WIDE = ('wide_a', 'wide_b')
SOURCES = ('hdr->ethernet',)

SCOPE = (
    'emitted control block and parser header of the supplied sample, compiled '
    'with Clang; compile and text only, no BPF load and no packet executed'
)

STORE = re.compile(
    r'^assign_(?P<bits>\d+)\(&update_act_bpf_val->u\.(?P<action>\w+)\.'
    r'(?P<field>\w+)\[0\], \(?loadfrom_(?P=bits)\(&(?P<source>[\w>\-\.]+)\.'
    r'(?P=field)\[0\]\)\)\)?;$'
)

ASSIGN_HELPER = re.compile(
    r'^static __always_inline void assign_128\(u8 \*lhs, ' r'struct internal_bit_128 rhs\)$',
    re.MULTILINE,
)

# A value wider than 64 bits is a big-endian byte array on both sides, whatever
# byte order its declaration states, so a copy is the whole conversion.  A
# numeric swap on that path would be applied with no width to apply it at.
CONVERSION = re.compile(r'\b(?:htonll|ntohll|bswap\w*|bpf_cpu_to_be64)\s*\(')

# The same learned parameter with the annotation on one side and not the other,
# in both directions.  The two byte orders differ, which is the case a numeric
# conversion would have to handle and a byte array only has to copy.
ANNOTATED_FIXTURE = '''\
#include <core.p4>
#include <tc/pna.p4>

header ethernet_t {
    bit<32> key;
    @tc_type("ipv6") bit<128> net;
    bit<128> plain;
}
struct headers_t { ethernet_t ethernet; }
struct metadata_t { bit<8> stage; }

parser Parser(packet_in pkt, out headers_t hdr, inout metadata_t meta,
              in pna_main_parser_input_metadata_t istd) {
    state start { pkt.extract(hdr.ethernet); transition accept; }
}

control Ingress(inout headers_t hdr, inout metadata_t meta,
                in pna_main_input_metadata_t istd,
                inout pna_main_output_metadata_t ostd) {
    action restore(@tc_type("ipv6") bit<128> net, bit<128> plain) {
        hdr.ethernet.net = net;
        hdr.ethernet.plain = plain;
    }
    action learn() {
        add_entry("restore", {hdr.ethernet.plain, hdr.ethernet.net},
                  (ExpireTimeProfileId_t)2);
    }
    table saved {
        key = { hdr.ethernet.key : exact @name("key"); }
        actions = { @tableonly restore; @defaultonly learn; }
        const default_action = learn;
        size = 8;
        add_on_miss = true;
    }
    apply { saved.apply(); }
}

control Deparser(packet_out pkt, inout headers_t hdr, in metadata_t meta,
                 in pna_main_output_metadata_t ostd) {
    apply { pkt.emit(hdr.ethernet); }
}
PNA_NIC(Parser(), Ingress(), Deparser()) main;
'''

ANNOTATED_ACTION = 'Ingress_restore'
ANNOTATED_FIELDS = ('net', 'plain')
# The two stores of the annotated program, crossed: the annotated parameter
# takes the plain field and the plain parameter the annotated one.  The first
# keeps the caller's order and is a bare load; the second crosses from the
# network-annotated source to an unannotated destination, which for a byte
# array is still the identity copy.
ANNOTATED_STORES = (
    ('net', 'hdr->ethernet.plain', '(loadfrom_128(&hdr->ethernet.plain[0]))'),
    ('plain', 'hdr->ethernet.net', '(loadfrom_128(&hdr->ethernet.net[0]))'),
)


def run(argv, directory, tag):
    result = subprocess.run([str(x) for x in argv], capture_output=True, text=True)
    (directory / (tag + '.stdout')).write_text(result.stdout)
    (directory / (tag + '.stderr')).write_text(result.stderr)
    if result.returncode:
        raise AssertionError('%s: exit %d: %s' % (tag, result.returncode, result.stderr))
    return result.stdout


def compile_units(output, control, parser, tag, directory):
    """Compile the generated parser and control units with Clang."""
    for source in (control, parser):
        obj = directory / ('%s_%s.o' % (tag, source.stem))
        run(
            [
                'clang-19',
                '-O2',
                '-g',
                '--target=bpfel',
                '-mcpu=v3',
                '-D__KERNEL__',
                '-Werror=implicit-function-declaration',
                # The sample carries add_entry's create block on the stack; this
                # check is about the wide copy compiling, not the frame size.
                '-mllvm',
                '-bpf-stack-size=4096',
                *includes(output),
                '-c',
                source,
                '-o',
                obj,
            ],
            directory,
            '%s-%s' % (tag, source.stem),
        )


def compile_sample(compiler, directory, tag, source):
    output = directory / tag
    output.mkdir(parents=True, exist_ok=True)
    run([compiler, '-o', output, source], directory, tag)
    control = output / ('%s_control_blocks.c' % source.stem)
    header = output / ('%s_parser.h' % source.stem)
    parser = output / ('%s_parser.c' % source.stem)
    for path in (control, header, parser):
        if not path.exists():
            raise AssertionError('missing generated file: %s' % path)
    return control, header, parser, output


def compile_text(compiler, directory, tag, text):
    """Compile a program written for one case, and return its generated files."""
    output = directory / tag
    output.mkdir(parents=True, exist_ok=True)
    (output / 'case.p4').write_text(text)
    run([compiler, '-o', output, output / 'case.p4'], directory, tag)
    control = output / 'case_control_blocks.c'
    header = output / 'case_parser.h'
    parser = output / 'case_parser.c'
    for path in (control, header, parser):
        if not path.exists():
            raise AssertionError('missing generated file: %s' % path)
    return control, header, parser, output


def check(text, header, action=ACTION, fields=WIDE, sources=SOURCES):
    """Return the problems with the wide parameter stores in one control block."""
    problems = []
    if ASSIGN_HELPER.search(header) is None:
        problems.append('assign_128() is not declared')
    found = set()
    for line in text.splitlines():
        line = line.strip()
        if 'update_act_bpf_val->u.' not in line:
            continue
        match = re.search(r'update_act_bpf_val->u\.(\w+)\.(\w+)', line)
        if match is None:
            problems.append('unrecognized parameter store: ' + line)
            continue
        store_action, field = match[1], match[2]
        if store_action != action or field not in fields:
            continue
        store = STORE.match(line)
        if store is None:
            problems.append('wide parameter %s is not copied in: %s' % (field, line))
            continue
        if int(store['bits']) != 128:
            problems.append(
                'wide parameter %s copied at %s bits: %s' % (field, store['bits'], line)
            )
            continue
        found.add((field, store['source']))
    for field in fields:
        for source in sources:
            if (field, source) not in found:
                problems.append('no %s store of %s from %s' % ('assign_128', field, source))
    return problems


def conversion_problems(text):
    """A wide store that applies a numeric conversion it has no width for."""
    problems = []
    for line in text.splitlines():
        if 'update_act_bpf_val->u.' in line and CONVERSION.search(line):
            problems.append('a wide parameter store applies a numeric conversion: ' + line.strip())
    return problems


def annotated_store_problems(text):
    """Return the problems with the two crossed stores of the annotated program."""
    problems = []
    for field, _source, expected in ANNOTATED_STORES:
        want = 'assign_128(&update_act_bpf_val->u.%s.%s[0], %s);' % (
            ANNOTATED_ACTION,
            field,
            expected,
        )
        if want not in text:
            problems.append(
                'the annotated store of %s is not the identity copy a byte array needs: %s'
                % (field, want)
            )
    return problems


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--compiler', type=Path, required=True)
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    if platform.system() != 'Linux' or platform.machine() != 'x86_64':
        return 77
    if shutil.which('clang-19') is None:
        return 77
    output = args.output or Path(tempfile.mkdtemp(prefix='p4tc-wide-param-store-'))
    output.mkdir(parents=True, exist_ok=True)
    problems = []
    control, header, units_parser, sample_out = compile_sample(
        args.compiler.resolve(), output, 'fixture', SAMPLE
    )
    text = control.read_text()
    header_text = header.read_text()
    (output / 'control_blocks.c').write_text(text)
    compile_units(sample_out, control, units_parser, 'fixture', output)
    if ASSIGN_HELPER.search(header_text) is None:
        problems.append('assign_128() is not declared')
    problems.extend(check(text, header_text) + conversion_problems(text))

    # The annotated case: the two sides declare different byte orders, and both
    # stores must still be the identity copy a byte array needs.
    control, annotated_header, annotated_parser, annotated_out = compile_text(
        args.compiler.resolve(), output, 'annotated', ANNOTATED_FIXTURE
    )
    annotated = control.read_text()
    annotated_header_text = annotated_header.read_text()
    (output / 'annotated_control_blocks.c').write_text(annotated)
    compile_units(annotated_out, control, annotated_parser, 'annotated', output)
    if ASSIGN_HELPER.search(annotated_header_text) is None:
        problems.append('assign_128() is not declared')
    problems.extend(annotated_store_problems(annotated) + conversion_problems(annotated))

    passed = not problems
    record = {
        'status': 'pass' if passed else 'fail',
        'scope': SCOPE,
        'checks': 2,
        'problems': problems,
    }
    (output / 'result.json').write_text(json.dumps(record, indent=2) + '\n')
    print(json.dumps(record, indent=2))
    return 0 if passed else 1


if __name__ == '__main__':
    raise SystemExit(main())
