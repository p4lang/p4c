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

## Source preservation

p4fmt reads original source without running the C preprocessor. It parses it
with the compiler parser and prints it with the `P4::ToP4` IR printer. It then
applies the printer's whitespace to the original tokens.

p4fmt may change whitespace: spaces, indentation and line breaks. It must preserve:

- Token spelling and order.
- Numeric literals as written, including letter case and leading zeros, like `16w0x00AB`.
- Parentheses and semicolons, including redundant ones.
- Comments, `@pragma` lines and preprocessing directives.
- All branches of conditional compilation.

When the printer would change a token, p4fmt falls back.

Line numbers may change. So may the names p4c derives from them, such as the names of
synthesized actions.

## Preprocessing requirements

p4c runs the C preprocessor before it parses, so whitespace can change the meaning of a
program. The formatted file must preprocess to the same tokens as the original, wherever
a macro is defined: in the file, in a header or on the command line. The known exceptions
are listed under Limitations.

Three sources define how the preprocessor behaves:

- [P4-16](https://github.com/p4lang/p4-spec/blob/0370191bea5d26cd17c3ed25a6849d2df306b56b/p4-16/spec/P4-16-spec.adoc#L1076-L1093)
  says compilers should support `#define` without arguments, `#undef`, `#include`, the
  conditional directives and the removal of backslash-newline. Macros with arguments are
  optional. p4c accepts them.
- [C11](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf) defines how these
  constructs behave. The tables cite its sections.
- p4c runs the system preprocessor, `cpp` or `cc -E`, with
  [these flags](https://github.com/p4lang/p4c/blob/9d653affc41cef92c12b18373675fc8a60e3619e/frontends/common/parser_options.cpp#L445-L460).
  The next section lists the GCC and Clang behavior that p4fmt relies on.

| C11 reference | Construct | Required p4fmt behavior |
|---|---|---|
| §5.1.1.2 | Line splicing | Fall back on backslash-newline sequences. |
| §6.4.8 | Preprocessing numbers | Preserve token boundaries. `0xe+V` stays one number and `0xe + V` stays three tokens. |
| §6.10.3 ¶11 | Directives within macro arguments | Fall back. |
| §6.10.3.2 | Stringification (`#`) | Preserve whitespace within potential macro arguments. |
| §6.10.3.3 | Token concatenation (`##`) | Preserve preprocessing directives verbatim. |
| §6.10.8.1 | `__LINE__` | Fall back on explicit occurrences. |

A directive is a line whose first token is `#` (C11 §6.10 ¶2). Potential macro arguments
are a parenthesized list that follows an identifier, as in `STR(a+b)`, and a list that
follows such a list, as in `SELECT(0)(a+b)`. Any identifier can name a macro, including a
keyword like `if`, so conditions and parameter lists count too. p4fmt treats a few more
lists this way than C requires: a list that follows `>` or `>>` and, for the rule on
directives, a list that follows any `)`.

## GCC and Clang behavior

With the flags p4c passes, GCC and Clang both behave as follows:

| GCC and Clang | C11 | Required p4fmt behavior |
|---|---|---|
| Whitespace between a backslash and the end of the line does not prevent splicing. | §5.1.1.2 splices only when the new-line follows immediately. | Fall back in this case too. |
| Trigraphs are not replaced. | §5.2.1.1 replaces them. | Treat trigraphs as ordinary text. |
| An unmatched single or double quote is accepted. No macro is expanded from it to the end of the line. | §6.4 ¶3 leaves the behavior undefined. | Fall back. |

GCC also splices when a NUL character follows the backslash. p4fmt falls back there too.

P4 and the preprocessor read quotes differently. A
[P4-16 string literal](https://github.com/p4lang/p4-spec/blob/0370191bea5d26cd17c3ed25a6849d2df306b56b/p4-16/spec/P4-16-spec.adoc#L1243-L1249)
is an arbitrary sequence of 8-bit characters, so it can span lines. GCC and Clang end it
at the end of its line. C11 §6.4.4.4 reads a single quote as the start of a character
constant, and P4 has none. p4fmt falls back on a string literal that spans lines and on a
single quote outside strings and comments.

## Fallback

Fallback applies to the entire input file. By default, p4fmt returns the original input
unchanged. With `--fail-on-fallback`, it reports the filename and the reason, returns a
nonzero exit status, emits no output and leaves an existing `-o` file untouched.
`checkfmt` accepts the same option.

    ./build/p4fmt --fail-on-fallback input.p4

p4fmt falls back when:

- a rule in the sections above requires it,
- a string or comment is unterminated,
- a character other than printable ASCII and whitespace stands outside strings and comments,
- `#`, `##` or a backslash stands outside directives, strings and comments (the P4 token
  `{#}` is allowed),
- the compiler cannot parse or print the input without preprocessing, or
- the printer changes a token or joins two tokens, for example by dropping redundant
  parentheses or by printing `> >` as `>>`.

Already-formatted files, empty files, and supported comment-only files still
succeed. This option detects fallback, not whether the output changed.

## Limitations

p4fmt does not expand macros or resolve includes. Semantic preservation cannot be
guaranteed when macro expansion introduces additional whitespace-sensitive constructs.
p4fmt does not detect these cases, so `--fail-on-fallback` does not report them.
Examples include indirect uses of `__LINE__` and macros that introduce unmatched
parentheses:

    #define L __LI##NE__
    #define OPEN STR(1

GCC expands macros on a `#` line that is not a directive, and a call that starts there can
take its arguments from the next line, as with `#vendor SELECT(0)` followed by `(a+b)`.
p4fmt does not preserve the whitespace of those arguments. p4c itself skips such a line.

## Reference Checker for P4Fmt

Sample Usage:
    `./build/checkfmt --file <p4 source file> --reference-file <p4 reference file>`
