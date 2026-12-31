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

The current version of `p4fmt` may change only whitespace, including
indentation and line breaks. It must preserve:

- Token spelling and order.
- Numeric literals as written, including capitalization and leading zeros
  (for example, `16w0x00AB`).
- Parentheses and semicolons, including redundant ones.
- Comments, `@pragma` lines, and preprocessing directives.
- All branches of conditional compilation.

Source preservation takes precedence over layout. `p4fmt` parses the original
source without preprocessing, using the P4 compiler's parser. It applies the
whitespace proposed by `P4::ToP4` to the original tokens where these rules
permit. If it cannot satisfy the preservation requirements, it falls back.

Formatting may change source line numbers and any names that `p4c` derives
from them, including the names of synthesized actions.

## Preprocessing requirements

`p4c` preprocesses the source before parsing. Changes to whitespace can
therefore affect program semantics.

Given the same preprocessing environment, the original and formatted source
must produce the same sequence of tokens after preprocessing, excluding
preprocessor-generated line markers. This requirement applies whether macros
are defined in the source file, in included files, or on the command line.
See [Limitations](#limitations) for known exceptions.

Three sources define how the preprocessor behaves:

- [P4-16](https://github.com/p4lang/p4-spec/blob/0370191bea5d26cd17c3ed25a6849d2df306b56b/p4-16/spec/P4-16-spec.adoc#L1076-L1093)
  recommends support for object-like macros (`#define`), `#undef`, `#include`,
  conditional compilation directives, and backslash-newline splicing.
  Function-like macros are optional. `p4c` supports both macro forms.
- [C11](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf) specifies
  the preprocessing semantics referenced in the tables below.
- `p4c` invokes the system preprocessor (`cpp` or `cc -E`) with
  [these options](https://github.com/p4lang/p4c/blob/9d653affc41cef92c12b18373675fc8a60e3619e/frontends/common/parser_options.cpp#L445-L460).
  See [GCC and Clang behavior](#gcc-and-clang-behavior) for differences from C11.

| C11 reference | Construct | Required `p4fmt` behavior |
|---|---|---|
| §5.1.1.2 | Line splicing | Fall back on backslash-newline sequences. |
| §6.4.8 | Preprocessing numbers | Preserve token boundaries. `0xe+V` is one preprocessing number; `0xe + V` consists of three preprocessing tokens. |
| §6.10.3 ¶11 | Directives in macro arguments | Fall back if a preprocessing directive occurs in a potential macro argument list. |
| §6.10.3.2 | Stringification (`#`) | Preserve whitespace within potential macro argument lists. |
| §6.10.3.3 | Token concatenation (`##`) | Preserve preprocessing directives verbatim. |
| §6.10.8.1 | `__LINE__` | Fall back if the source contains an explicit `__LINE__` token. |

A preprocessing directive begins with `#` as the first preprocessing token
of a logical line (C11 §6.10 ¶2).

### Potential macro arguments

`p4fmt` treats a parenthesized list as a potential macro argument list
in these cases:

- The list follows an identifier, as in `STR(a+b)`.
- The list follows another potential macro argument list, as in `SELECT(0)(a+b)`.
- The list follows `>` or `>>`.

The preprocessor treats P4 keywords such as `if` as identifiers, so these
rules also apply to conditions and parameter lists. When checking for
directives, `p4fmt` also considers any parenthesized list that follows `)`.

Stringification discards leading and trailing whitespace and replaces each
sequence of whitespace between argument tokens with a single space
(C11 §6.10.3.2). Given `#define STR(x) #x`, the preprocessor expands `STR(a+b)`
to `"a+b"` and `STR(a + b)` to `"a + b"`. As a precaution, `p4fmt` preserves
all whitespace within potential macro argument lists.

## GCC and Clang behavior

With the preprocessing options used by `p4c`, GCC and Clang behave as follows:

| GCC and Clang behavior | C11 semantics | Required `p4fmt` behavior |
|---|---|---|
| Whitespace between a backslash and a newline does not prevent line splicing. | §5.1.1.2 requires the newline to follow the backslash immediately. | Fall back on these sequences. |
| Trigraphs are not replaced. | §5.2.1.1 specifies trigraph replacement. | Treat trigraphs as ordinary text. |
| An unmatched single or double quote suppresses macro expansion for the rest of the logical line. | §6.4 ¶3 leaves the behavior undefined. | Fall back. |

GCC also splices lines when NUL characters occur between a backslash and
a newline. `p4fmt` falls back on these sequences.

`p4fmt` falls back in two cases where P4 and the preprocessor interpret
quotes differently:

- **Multiline string literals.** [P4-16 string literals](https://github.com/p4lang/p4-spec/blob/0370191bea5d26cd17c3ed25a6849d2df306b56b/p4-16/spec/P4-16-spec.adoc#L1243-L1249)
  may span multiple lines. GCC and Clang stop looking for the closing quote
  at the end of the logical line.
- **Single quotes outside string literals and comments.** In C, single quotes
  delimit character constants (C11 §6.4.4.4). P4 has no character constants.

## Fallback

Fallback applies to the entire input file.

- By default, `p4fmt` returns the original input unchanged.
- With `--fail-on-fallback`, `p4fmt` reports the input filename and the reason
  for fallback, then exits with a nonzero status. It produces no formatted
  output and leaves any existing file specified by `-o` unchanged.

`checkfmt` also supports `--fail-on-fallback`.

    ./build/p4fmt --fail-on-fallback input.p4

`p4fmt` falls back if any of the following conditions hold:

- A rule above requires fallback.
- A string literal or block comment is unterminated.
- A character outside a string literal or comment is neither printable ASCII
  nor ASCII whitespace.
- `#`, `##`, or a backslash occurs outside directives, string literals, and
  comments. The P4 token `{#}` is exempt.
- The compiler cannot parse or print the source without preprocessing.
- The printer changes token spelling, order, or boundaries, for example by
  removing redundant parentheses or combining `> >` into `>>`.

Successful formatting may leave the input unchanged. For example, already
formatted files, empty files, and supported files containing only comments
can all pass `--fail-on-fallback`.

## Limitations

`p4fmt` does not expand macros or resolve includes. It cannot guarantee
semantic preservation when macro expansion makes the result depend on
whitespace or line numbers. Such changes can go undetected even with
`--fail-on-fallback`.

For example:

    #define L __LI##NE__
    #define OPEN STR(1

- **Indirect use of `__LINE__`.** When the preprocessor expands `L`, `##`
  forms the token `__LINE__`. Rescanning expands that token to the current
  line number (C11 §6.10.3.3 and §6.10.3.4). Formatting may change this value.
- **Unmatched parentheses.** Expanding `OPEN` introduces an opening
  parenthesis. If `STR` stringifies its argument, whitespace after `OPEN`
  in the source can affect the resulting string.

GCC also expands macros on lines that begin with `#` but name an
unrecognized directive. A macro invocation on such a line can consume
arguments from the next line:

    #define STR(x) #x
    #define SELECT(x) STR
    #vendor SELECT(0)
    (a+b)

GCC expands `SELECT(0)` to `STR` and then `STR(a+b)` to `"a+b"`.
`p4fmt` may change the whitespace in `(a+b)` because it does not recognize
the list as a macro argument in this context. The P4 compiler's lexer skips
the `#vendor` line.

## Reference Checker for P4Fmt

Sample Usage:
    `./build/checkfmt --file <p4 source file> --reference-file <p4 reference file>`
