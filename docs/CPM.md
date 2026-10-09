<!--
SPDX-FileCopyrightText: 2026 The P4 Language Consortium

SPDX-License-Identifier: Apache-2.0
-->

# Managing dependencies with CPM

By default, P4C builds the dependency versions pinned in its CMake files.
CMake downloads [CPM.cmake](https://github.com/cpm-cmake/CPM.cmake) and the
sources for the components you enable. You don't need to install CPM separately.

Run the shell commands below from the P4C repository root. The
[CPM integration tests](../cmake/tests) show how to combine these options
in different build environments.

## Choose where dependencies come from

| Goal | CMake option |
| --- | --- |
| Build from pinned sources (default) | `-DCPM_DOWNLOAD_ALL=ON` |
| Prefer installed libraries and build missing ones from source | `-DCPM_USE_LOCAL_PACKAGES=ON` |
| Fail if a required library is missing | `-DCPM_LOCAL_PACKAGES_ONLY=ON` |
| Prefer an installed package for one dependency | `-DCPM_DOWNLOAD_<name>=OFF` |
| Build one dependency from its pinned sources | `-DCPM_DOWNLOAD_<name>=ON` |
| Build one dependency from a checkout or unpacked archive | `-DCPM_<name>_SOURCE=<path>` |

Replace `<name>` with the **case-sensitive** CPM name:

| Dependency | CPM name |
| --- | --- |
| Abseil | `absl` |
| Boehm–Demers–Weiser garbage collector | `LibGc` |
| Boost.Multiprecision | `multiprecision` |
| GoogleTest | `GTest` |
| Inja | `inja` |
| P4Runtime | `p4runtime` |
| Protobuf | `Protobuf` |
| spdlog | `spdlog` |
| Z3 | `Z3` |

### Which setting takes precedence?

P4C uses the first rule that applies to each dependency:

1. If a [parent project](#use-p4c-as-a-subproject) already registered the
   package with CPM, P4C reuses it.
2. If you set `CPM_<name>_SOURCE`, P4C builds from that directory.
3. If `CPM_LOCAL_PACKAGES_ONLY=ON`, CMake must find an installed package.
4. If `CPM_USE_LOCAL_PACKAGES=ON`, CMake looks for an installed package
   first and falls back to pinned sources.
5. Otherwise, `CPM_DOWNLOAD_<name>` overrides `CPM_DOWNLOAD_ALL` for that
   package. `ON` selects pinned sources. `OFF` prefers an installed package
   and falls back to pinned sources.

CMake remembers options in the build directory. If `CPM_DOWNLOAD_<name>=ON`
still selects an installed package, check the settings above it in this list.

## Use an installed package

To look for Protobuf under `/opt/protobuf` and keep the defaults for other
dependencies, run:

```sh
cmake -S . -B build \
  -DCPM_DOWNLOAD_Protobuf=OFF \
  -DCMAKE_PREFIX_PATH=/opt/protobuf
```

`CMAKE_PREFIX_PATH` lists installation prefixes. If the package provides a
CMake configuration file, you can instead point `<name>_DIR` to the directory
that contains it. For example, use `-Dabsl_DIR=/opt/abseil/lib/cmake/absl`
with `-DCPM_DOWNLOAD_absl=OFF`.

Check these requirements when choosing an installation:

- **Protobuf:** The installed package determines whether P4C links a static
  or shared library. P4C builds a static library when it builds Protobuf from source.
- **[P4Runtime](../README.md#p4runtime):** Use version 1.6 or later with the
  `cpp` component and the `.proto` files for Python bindings and backend imports.
- **Boost.Multiprecision:** Use headers from the same Boost release as the
  other installed Boost libraries. P4C builds the pinned version in standalone
  mode with matching Boost.Config headers.
- **Z3:** P4C requires version 4.8.12 or later. See the
  [P4Tools dependencies](../backends/p4tools/README.md#dependencies) for
  platform requirements when garbage collection is enabled.

## Build from a checkout

Use `CPM_<name>_SOURCE` to try a different release or build with local edits.
For example, to build P4C with Protobuf 25.4:

```sh
git clone --branch v25.4 --depth 1 --recurse-submodules --shallow-submodules \
  https://github.com/protocolbuffers/protobuf.git "$HOME/src/protobuf-v25.4"
cmake -S . -B build-protobuf-v25.4 \
  -DCPM_Protobuf_SOURCE="$HOME/src/protobuf-v25.4"
cmake --build build-protobuf-v25.4
```

P4C builds `protoc` and the Protobuf library together. If the release needs
a different version of Abseil, also pass `-DCPM_absl_SOURCE=/path/to/abseil-cpp`.
To change the default Protobuf release for all builds, update the version and
archive checksum in [cmake/Protobuf.cmake](../cmake/Protobuf.cmake).

For a Z3 checkout, P4C renames Z3's `uninstall` target in a copy of
`CMakeLists.txt` in the build directory. The original checkout stays clean.

## Share downloaded sources

Set `CPM_SOURCE_CACHE` before configuring to reuse downloads across build
directories and P4C checkouts:

```sh
export CPM_SOURCE_CACHE="$HOME/.cache/CPM"
cmake -S . -B build
```

You can also pass `-DCPM_SOURCE_CACHE=/path/to/cache` to CMake. The cache
stores the CPM script and dependency sources. Each build compiles its own
libraries. Use ccache to reuse compiled objects.

### Configure offline

First, populate the cache by configuring online with the same dependencies
and backends enabled. Then pass `-DFETCHCONTENT_FULLY_DISCONNECTED=ON` to
prevent CMake's FetchContent module from downloading sources. CMake loads
the CPM script separately, so the script must already be in the cache.

`CPM_LOCAL_PACKAGES_ONLY=ON` controls library selection. It still allows
downloads of source-only dependencies such as Boost.Config and bpftool.
The eBPF build expects bpftool in `backends/ebpf/runtime/contrib/bpftool`
in each P4C checkout. Put the sources there or pass `-DENABLE_EBPF=OFF`.

For example, to build a distribution package offline, unpack P4Runtime into
`sources/p4runtime` and install the other libraries on the build host. With
the CPM script cached as above, run:

```sh
cmake -S . -B build \
  -DCPM_SOURCE_CACHE="$HOME/.cache/CPM" \
  -DCPM_LOCAL_PACKAGES_ONLY=ON \
  -DCPM_p4runtime_SOURCE="$PWD/sources/p4runtime" \
  -DFETCHCONTENT_FULLY_DISCONNECTED=ON \
  -DENABLE_EBPF=OFF
```

## Use P4C as a subproject

Set P4C options in the parent project's `CMakeLists.txt` before calling
`add_subdirectory()`. For example, if the P4C checkout is in `p4c/`:

```cmake
set(ENABLE_GTESTS OFF)
set(ENABLE_EBPF OFF)
add_subdirectory(p4c)
```

If the parent has already loaded CPM, P4C reuses its settings, source cache
and registered packages. The first project to register a package chooses its
version and build options. For example, if the parent registers `absl`, P4C
and Protobuf use that version even if `CPM_absl_SOURCE` points elsewhere.

Choose a version that works for all consumers. CPM can warn when a project
requests a newer version, but it keeps the registered package. P4C does not
patch packages that the parent supplies. In particular, the parent's Z3
build must be compatible with P4C's garbage collector.

P4C defines `check`, `uninstall`, lint targets and CPack settings only in a
top-level build. The parent can define its own targets with those names.

## Check dependency versions

Run a backend binary with `--version` to see the versions that CMake selected:

```sh
build/p4test --version
```

For Git checkouts, the output includes the commit ID. Installed packages and
unpacked archives show `revision: unknown`. The `p4c --version` command
reports the driver's version.

## Update an existing build or packaging recipe

P4C still accepts the deprecated options `P4C_USE_PREINSTALLED_<PACKAGE>`
and `USE_PREINSTALLED_Z3`. Reverse the boolean value when switching to
`CPM_DOWNLOAD_<name>`. For example:

| Old option | CPM option | Difference |
| --- | --- | --- |
| `P4C_USE_PREINSTALLED_ABSEIL=OFF` | `CPM_DOWNLOAD_absl=ON` | Both select source builds by default. |
| `P4C_USE_PREINSTALLED_ABSEIL=ON` | `CPM_DOWNLOAD_absl=OFF` | The old option requires an installation. The new one allows source fallback. |

If you set both, the package-specific CPM option takes precedence. To require
installed libraries across the build, use `CPM_LOCAL_PACKAGES_ONLY=ON`.

For local sources, replace `FETCHCONTENT_SOURCE_DIR_ABSEIL` with
`CPM_absl_SOURCE` and `FETCHCONTENT_SOURCE_DIR_BDWGC` with `CPM_LibGc_SOURCE`.
Both old names still work. To select a static or shared Protobuf installation,
point `Protobuf_DIR` to its CMake configuration instead of setting `ENABLE_PROTOBUF_STATIC`.

If you reuse a build directory from before the CPM migration, configure once
with `-DFETCHCONTENT_FULLY_DISCONNECTED=OFF` so CMake can fetch dependencies
whose names changed. You can then restore offline mode.
