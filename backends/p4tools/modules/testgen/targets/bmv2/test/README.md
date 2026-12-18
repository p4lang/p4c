<!--
SPDX-FileCopyrightText: 2023 The P4 Language Consortium

SPDX-License-Identifier: Apache-2.0
-->

<!-- 
Documentation Inclusion:
This README is integrated as a subsection of the "P4Testgen" page in the P4 compiler documentation.

Refer to the specific section here: [P4Testgen BMv2 target tests - Subsection](https://p4lang.github.io/p4c/p4testgen.html#p4testgen-bmv2-target-tests)
-->
# P4Testgen BMv2 target tests

## CMake Files

Add V1Model programs to `testdata/bmv2/v1model/`. The BMv2 compiler,
`p4test`, and P4Testgen share the input patterns in `Inputs.cmake`.
See the [test guide](../../../../../../../docs/AddingTestGuide.md) for how
to generate the reference outputs.

+ `Testgen.cmake` selects V1Model programs and registers each output format.
+ `AssumeAssertTests.cmake` runs programs in `assert_assume_tests/` with specific assertion and assumption modes.
+ `BMV2*Xfail.cmake` lists expected failures for each output format.

## How to Run tests

+ All P4C submodule tests are tagged with 'testgen-p4c-bmv2' label

```bash
ctest --test-dir build -R testgen-p4c-bmv2
```
