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

## What p4fmt may change

p4fmt changes only whitespace: spaces, indentation and line breaks. These stay as written:

- Tokens. Numbers keep their case and leading zeros, like `16w0x00AB`. Extra parentheses
  and semicolons stay too.
- Comments, `@pragma` lines and `#` lines, in every branch of an `#if`.

Line numbers can change, and so can the names p4c builds from them.

### Whitespace and the preprocessor

p4c runs the C preprocessor before it parses, and accepts macros with arguments, which are
[optional in P4-16](https://github.com/p4lang/p4-spec/blob/0370191bea5d26cd17c3ed25a6849d2df306b56b/p4-16/spec/P4-16-spec.adoc#L1076-L1093).
So whitespace can change what a program means. p4fmt follows the C11 rules, plus what GCC
and Clang do with [p4c's flags](https://github.com/p4lang/p4c/blob/main/frontends/common/parser_options.cpp):

- A string may span lines. The preprocessor still ends it at each line end, so it expands
  no macros between the closing quote and the end of that line.
- An unmatched single quote and unknown `#` lines are accepted.
- A backslash joins two lines even with spaces after it.
- Trigraphs are off.

| Why whitespace matters | Example | What p4fmt does |
|---|---|---|
| `#x` copies an argument into a string, spaces included | `STR(a+b)` | Keeps the spacing inside `name(...)`. Any name can be a macro, even a keyword, so this includes conditions and parameter lists |
| A number takes in the text right after it | `0xe+V` | Never adds or removes a space there |
| An open quote hides the rest of its line | `b") T x = N;` | Keeps the rest of that line |
| `__LINE__` depends on line breaks | `x = __LINE__;` | Returns the file unchanged |
| A backslash joins two lines | `x = \` | Returns the file unchanged |
| A `#` line inside macro arguments is undefined in C | `STR(` then `#ifdef A` | Returns the file unchanged |

p4fmt does not expand macros, and it cannot see those from headers or `-D`. Two kinds can
still change the program:

- a macro from a header or `-D` that uses `__LINE__`
- a macro that opens a parenthesis and does not close it, like `#define OPEN STR(1`

## Reference Checker for P4Fmt

Sample Usage:
    `./build/checkfmt --file <p4 source file> --reference-file <p4 reference file>`
