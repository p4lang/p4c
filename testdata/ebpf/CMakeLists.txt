# SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
# SPDX-License-Identifier: Apache-2.0

set(P4TEST_SUITES ${P4TEST_SUITES}
  "testdata/ebpf/classic/*.p4"
  "testdata/ebpf/xdp/*.p4"
  PARENT_SCOPE)

# Runners
set(runner "${PYTHON_EXECUTABLE} ${P4C_SOURCE_DIR}/backends/ebpf/run-ebpf-test.py")
set(compiler_arg "-c \"${P4C_BINARY_DIR}/p4c-ebpf\"")
set(EBPF_DRIVER_KERNEL "${runner} -t kernel ${compiler_arg}")
set(EBPF_DRIVER_BCC "${runner} -t bcc ${compiler_arg}")
set(EBPF_DRIVER_TEST "${runner} -t test ${compiler_arg}")

set (XFAIL_TESTS_BCC
  # ternary not implemented for BCC
  ${P4C_SOURCE_DIR}/testdata/ebpf/classic/ternary.p4
  )
set (XFAIL_TESTS_TEST
  # lpm and ternary not implemented for stf tests
  ${P4C_SOURCE_DIR}/testdata/ebpf/classic/lpm.p4
  ${P4C_SOURCE_DIR}/testdata/ebpf/classic/ternary.p4
  )

# The three runtime drivers share the classic programs. Testgen also uses op_bin
# and calc, and the two extern tests below need extra compiler arguments.
file(GLOB EBPF_TEST_SUITES "${CMAKE_CURRENT_SOURCE_DIR}/classic/*.p4")
foreach(input ebpf_headers op_bin calc ebpf_checksum_extern ebpf_conntrack_extern)
  list(REMOVE_ITEM EBPF_TEST_SUITES "${CMAKE_CURRENT_SOURCE_DIR}/classic/${input}.p4")
endforeach()
# Kernel tests for XDP won't work on other targets (e.g. missing bpf_xdp_* helpers).
set (EBPF_KERNEL_TEST_SUITES
  "${P4C_SOURCE_DIR}/testdata/ebpf/xdp/*.p4"
  )
set (EBPF_ERRORS_SUITES
  "${P4C_SOURCE_DIR}/testdata/ebpf/classic/errors/*.p4"
  )

include(CheckLinuxKernel)
check_minimum_kernel_version("4.15.0" SUPPORTS_KERNEL)
check_minimum_linux_libc_version("4.15.0" SUPPORTS_LIBC)
if (NOT SUPPORTS_LIBC)
  message(WARNING "Disabling eBPF kernel tests.")
  set (SUPPORTS_KERNEL FALSE)
endif()

# Check if we have the right llvm version
set (MIN_LLVM 3.7.1)
# Grab the LLVM version, do not use find_package because it is unstable
# https://github.com/p4lang/p4c/issues/1376
set(LLVM_CMD "llvm-config --version")
message(STATUS "Check LLVM version with '${LLVM_CMD}'")
exec_program(${LLVM_CMD}
    RETURN_VALUE LLVM_RET
    OUTPUT_VARIABLE LLVM_PACKAGE_VERSION)
if (NOT LLVM_RET)
  message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
  if (${LLVM_PACKAGE_VERSION} VERSION_LESS ${MIN_LLVM})
    message(WARNING "LLVM version ${LLVM_PACKAGE_VERSION} too small, expected ${MIN_LLVM}.
    Ignoring ebpf tests...")
    set (SUPPORTS_KERNEL FALSE)
  endif()
else()
  message(WARNING
    "Did not find an LLVM version that can compile the eBPF kernel tests...\n"
    "'llvm-config' reason: ${LLVM_PACKAGE_VERSION}\n"
    "'llvm-config' return value: ${LLVM_RET}" )
  set (SUPPORTS_KERNEL FALSE)
endif()

# Extern tests also compile a C implementation of the extern.
function(add_ebpf_extern suite driver name xfail)
  set(input "testdata/ebpf/classic/ebpf_${name}_extern.p4")
  set(source "${CMAKE_CURRENT_SOURCE_DIR}/classic/extern-${name}.c")
  p4c_add_test_with_args("${suite}" "${driver}" ${xfail} "${input}" "${input}"
    "--extern-file ${source}" "")
endfunction()

# Run-time dependencies of the test runners, as listed in
# backends/ebpf/README.md#dependencies. Keep the two in sync.

# Every runner imports the ptf and ply Python packages.
set(missing "")
foreach(module ptf ply)
  find_python_module(${module})
  string(TOUPPER "${module}" upper)
  if (NOT PY_${upper})
    list(APPEND missing "${module}")
  endif()
endforeach()
if (missing)
  list(JOIN missing ", " missing)
  message(WARNING "Skipping the eBPF tests, missing: ${missing}. "
    "See backends/ebpf/README.md#dependencies.")
  return()
endif()

# The userspace and kernel runtimes include pcap/pcap.h and link against libpcap.
# Check the header with the compiler on every configure, so the result does not go
# stale.
include(CheckIncludeFile)
find_library(EBPF_TEST_LIBPCAP pcap)
unset(EBPF_TEST_PCAP_H CACHE)
check_include_file(pcap/pcap.h EBPF_TEST_PCAP_H)
set(pcap_missing "")
if (NOT EBPF_TEST_LIBPCAP)
  list(APPEND pcap_missing "libpcap")
endif()
if (NOT EBPF_TEST_PCAP_H)
  list(APPEND pcap_missing "pcap/pcap.h")
endif()

# Kernel runner. It also compiles with clang and llc, links against libelf,
# zlib and the libbpf that backends/ebpf/build_libbpf installs, and uses tc, ip,
# iptables and tcpdump.
if (SUPPORTS_KERNEL)
  set(missing ${pcap_missing})
  foreach(program clang llc tc ip iptables tcpdump)
    string(TOUPPER "EBPF_TEST_${program}" var)
    find_program(${var} ${program})
    if (NOT ${var})
      list(APPEND missing "${program}")
    endif()
  endforeach()
  foreach(library elf z)
    string(TOUPPER "EBPF_TEST_LIB${library}" var)
    find_library(${var} ${library})
    if (NOT ${var})
      list(APPEND missing "lib${library}")
    endif()
  endforeach()
  # The runtime links the local libbpf archive and includes its headers, so a
  # system libbpf does not count.
  foreach(file libbpf.a include/bpf/bpf.h include/bpf/bpf_endian.h include/bpf/bpf_helpers.h)
    if (NOT EXISTS "${P4C_SOURCE_DIR}/backends/ebpf/runtime/install/libbpf/${file}")
      list(APPEND missing "runtime/install/libbpf/${file}")
    endif()
  endforeach()
  if (missing)
    list(JOIN missing ", " missing)
    message(WARNING "Skipping the eBPF kernel tests, missing: ${missing}. "
      "See backends/ebpf/README.md#dependencies.")
  else()
    p4c_add_tests("ebpf-kernel" ${EBPF_DRIVER_KERNEL} "${EBPF_TEST_SUITES}" "")
    p4c_add_tests("ebpf-kernel" ${EBPF_DRIVER_KERNEL} "${EBPF_KERNEL_TEST_SUITES}" "")
    add_ebpf_extern("ebpf-kernel" "${EBPF_DRIVER_KERNEL}" conntrack FALSE)
    add_ebpf_extern("ebpf-kernel" "${EBPF_DRIVER_KERNEL}" checksum FALSE)
  endif()
endif()

# The BCC runner does not build or run the program yet, and the error tests stop
# at the compiler, so both need only the common prerequisites.
p4c_add_tests("ebpf-bcc" ${EBPF_DRIVER_BCC} "${EBPF_TEST_SUITES}" "${XFAIL_TESTS_BCC}")
p4c_add_tests("ebpf-errors" ${EBPF_DRIVER_TEST} ${EBPF_ERRORS_SUITES} "${XFAIL_TESTS_TEST}")
# Target and package combinations that the compiler must reject.
set(input "testdata/ebpf/errors/filter_with_xdp_flag.p4")
p4c_add_test_with_args("ebpf-errors" "${EBPF_DRIVER_TEST}" FALSE "${input}" "${input}"
  "--xdp --arch=filter" "")
set(input "testdata/ebpf/errors/xdp_with_test_target.p4")
p4c_add_test_with_args("ebpf-errors" "${EBPF_DRIVER_TEST}" FALSE "${input}" "${input}" "" "")

# Userspace runner
if (NOT pcap_missing)
  p4c_add_tests("ebpf" ${EBPF_DRIVER_TEST} "${EBPF_TEST_SUITES}" "${XFAIL_TESTS_TEST}")
  add_ebpf_extern("ebpf" "${EBPF_DRIVER_TEST}" checksum FALSE)
  # The userspace runner cannot add conntrack tables dynamically.
  add_ebpf_extern("ebpf" "${EBPF_DRIVER_TEST}" conntrack TRUE)
else()
  list(JOIN pcap_missing ", " missing)
  message(WARNING "Skipping the eBPF userspace tests, missing: ${missing}. "
    "See backends/ebpf/README.md#dependencies.")
endif()
