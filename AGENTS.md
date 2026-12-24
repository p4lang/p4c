<!--
SPDX-FileCopyrightText: 2026 The P4 Language Consortium

SPDX-License-Identifier: Apache-2.0
-->

# Repository Guidelines

## Project Structure & Module Organization
Two-level map of the repository (major folders only):
```text
.
|-- .github/               # CI config (workflows/).
|-- backends/              # Backends.
|   |-- {bmv2,dpdk,ebpf,graphs,p4fmt,p4test,p4tools,tc,tofino,ubpf}/ # Targets.
|-- bazel/                 # Bazel build.
|-- build/                 # Local build output (generated).
|-- cmake/                 # CMake helpers.
|-- control-plane/         # Control-plane APIs.
|-- debian/                # Debian packaging.
|-- docs/                  # Docs.
|-- extensions/            # Extensions.
|-- frontends/             # Frontend stages.
|   |-- {common,p4,p4-14,parsers}/ # Frontend layers.
|-- ir/                    # IR definitions.
|-- json_outputs/          # JSON output helpers.
|-- lib/                   # Shared libraries.
|-- midend/                # Midend passes.
|-- p4include/             # P4 headers.
|-- test/                  # Unit tests.
|-- testdata/              # Test inputs/outputs.
|   |-- {p4_14,core,shared,bmv2,dpdk,ebpf,tc,tofino,ubpf,output}/ # Test suites.
|-- tools/                 # Dev scripts.
```

## Build, Test, and Development Commands
- `mkdir -p build `
- `cmake -B build -DCMAKE_BUILD_TYPE=Release`: configure.
- `cmake --build build`: compile.
- `cmake --build build --target check`: run tests.


Optional tools:
- `cmake --build build --target clang-format cpplint black isort`: format/lint checks (`*-fix-errors` to fix).

## Coding Style & Naming Conventions
- Follow the P4 coding standard philosophy and `.clang-tidy`.
- C++ uses `clang-format` and `cpplint`; Python uses `black` and `isort`.
- Prefer IR node casts via `node->to<Node>()`; use `node->checkedTo<Node>()` when `nullptr` is not acceptable. Avoid `dynamic_cast`.
- Main C++ dependency is Abseil; do not introduce new Boost dependencies.

## P4 Language Notes
- Follow the P4 language spec.
- `p4include/` has `core.p4` plus target models: `v1model.p4` (BMv2), `ebpf_model.p4`, `ubpf_model.p4`, `xdp_model.p4`, `pna.p4`, and `p4include/{bmv2,dpdk,tc}/{pna,psa}.p4`. Tofino uses `backends/tofino/bf-p4c/p4include/tna.p4`.

## Backend Guides
- See `backends/{bmv2,dpdk,ebpf,graphs,p4fmt,p4test,p4tools,tc,tofino,ubpf}/AGENTS.md` for backend-specific guidance.

## Testing Guidelines
- See [Measuring compiler performance](CONTRIBUTING.md#measuring-compiler-performance).
- Run the full suite with `cmake --build build --target check` (additional `check-*` targets are defined in CMake files when present).
- Idiomatic filtered runs: `ctest --test-dir build -j<N> --output-on-failure -R <filter>` (use the relevant suite or backend filter).
- Expected outputs live under `testdata/output/`; refresh them with `P4TEST_REPLACE=1 cmake --build build --target check`.
- Pass compiler flags via `P4C_ARGS`, e.g. `P4C_ARGS="-Xp4c=MY_CUSTOM_FLAG" cmake --build build --target check`.

### Contributing a Test
- Every language or compiler fix needs a P4 program in its suite under `testdata/`. Use `core/` for P4-16 language regressions and the suite's `errors/` directory for programs that must be rejected.
- Write the result under test to an `inout` or `out` parameter of the control or parser so that the compiler keeps the computation and Gauntlet can observe the result.
- Name the file after the GitHub issue it covers (`issue1234.p4`) or after the feature under test (`generic-extern-inference.p4`). The suite directory identifies the backend and architecture.
- If it targets a particular backend and compiles, add a packet test (PTF/STF) to ensure compilation behaves as expected.
- Suites are globbed at configure time, so re-run cmake after adding a file, otherwise `ctest` will not see the new test.
- Generate the reference outputs and commit them together with the test: `P4TEST_REPLACE=1 ctest --test-dir build -R <test-name>`. The reference directory mirrors the input's directory under `testdata/output/`.

## Commit & Pull Request Guidelines
- Use DCO sign-off for every commit (`git commit --signoff`).
- Use a ~50-character summary plus a body explaining why/how and linking issues.
- Single-commit PRs inherit the message; multi-commit PRs should include a synopsis and be squashed on merge.
- Code review is required; tests and format/lint must pass.
- Install hooks to enforce formatting checks: `./tools/install_git_hooks.sh`.
