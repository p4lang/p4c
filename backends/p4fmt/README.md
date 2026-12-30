<!--!
\page p4fmt p4fmt (P4 Formatter)                                                               
-->
<!-- 
Documentation Inclusion:
This README is integrated as a standalone page in the P4 compiler documentation.

Refer to the full page here: [p4fmt (P4 Formatter)](https://p4lang.github.io/p4c/p4fmt.html)
-->
<!--!
\internal
-->
# p4fmt (P4 Formatter)
<!--!
\endinternal
-->
<!--!
[TOC]
-->
p4fmt is a WIP formatter for P4. It's in a highly experimental phase
and, not yet stable/reliable for general use.
Contributions and feedbacks from the community
would be highly appreciated.

## Build
- Setup P4C correctly, from [here](https://github.com/p4lang/p4c#dependencies).

- Follow the instructions here to [build](https://github.com/p4lang/p4c#installing-p4c-from-source).

Later `p4fmt` executable can be found inside the `p4c/build/` dir, and can be invoked as `./build/p4fmt` from p4c's root dir.

## Usage
- Takes an output file with a `-o` flag and writes to it.

    `./build/p4fmt <p4 source file> -o <output_file>`

 - If an output file is not provided with `-o` flag, it just prints the output on the stdout.

    `./build/p4fmt <p4 source file>`

Sample Usage:

    ./build/p4fmtsample.p4
    ./build/p4fmt sample.p4 -o out.p4

## Rejecting fallback

    ./build/p4fmt --fail-on-fallback input.p4

By default, unsupported input is returned unchanged. With `--fail-on-fallback`,
p4fmt instead exits unsuccessfully and reports the filename and reason, including
incomplete tokens or an unsuccessful source-preservation check. No output is emitted and an existing `-o`
file is left untouched. `checkfmt` accepts the same option.

Already-formatted files, empty files, and supported comment-only files still
succeed. This option detects fallback, not whether the output changed.

## Source preservation

p4fmt reads original source without running the C preprocessor. It parses it
with the compiler parser and prints it with the `P4::ToP4` IR printer. The result
keeps every token, comment and directive line of the input. If that is not
possible, the whole input is preserved, or p4fmt fails with `--fail-on-fallback`.

## Reference Checker for P4Fmt

Sample Usage:
    `./build/checkfmt --file <p4 source file> --reference-file <p4 reference file>`
