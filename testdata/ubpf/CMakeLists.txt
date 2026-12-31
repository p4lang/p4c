# SPDX-FileCopyrightText: 2019 Orange
# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
# SPDX-License-Identifier: Apache-2.0

set(P4TEST_SUITES ${P4TEST_SUITES} "testdata/ubpf/*.p4" PARENT_SCOPE)

# Run-time dependencies of the uBPF tests, as listed in
# backends/ubpf/README.md#dependencies. Keep the two lists in sync.
# The runner imports the ptf and ply Python packages, and the test runtime
# includes pcap/pcap.h and links against libpcap.
set(UBPF_TEST_MISSING "")
foreach(module ptf ply)
  find_python_module(${module})
  string(TOUPPER "${module}" upper)
  if (NOT PY_${upper})
    list(APPEND UBPF_TEST_MISSING "${module}")
  endif()
endforeach()
include(CheckIncludeFile)
find_library(UBPF_TEST_LIBPCAP pcap)
if (NOT UBPF_TEST_LIBPCAP)
  list(APPEND UBPF_TEST_MISSING "libpcap")
endif()
# Check the header with the compiler on every configure, so the result does not go
# stale.
unset(UBPF_TEST_PCAP_H CACHE)
check_include_file(pcap/pcap.h UBPF_TEST_PCAP_H)
if (NOT UBPF_TEST_PCAP_H)
  list(APPEND UBPF_TEST_MISSING "pcap/pcap.h")
endif()
if (UBPF_TEST_MISSING)
  list(JOIN UBPF_TEST_MISSING ", " missing)
  message(WARNING "Skipping the uBPF tests, missing: ${missing}. "
    "See backends/ubpf/README.md#dependencies.")
  return()
endif()

set(runner "${PYTHON_EXECUTABLE} ${P4C_SOURCE_DIR}/backends/ubpf/run-ubpf-test.py")
set(UBPF_DRIVER "${runner} -t ubpf -c \"${P4C_BINARY_DIR}/p4c-ubpf\"")

# The extern programs need a C implementation in addition to the P4 input.
file(GLOB UBPF_TEST_SUITES "${CMAKE_CURRENT_SOURCE_DIR}/*.p4")
list(REMOVE_ITEM UBPF_TEST_SUITES
  "${CMAKE_CURRENT_SOURCE_DIR}/ubpf_hash_extern.p4"
  "${CMAKE_CURRENT_SOURCE_DIR}/ubpf_checksum_extern.p4")
p4c_add_tests("ubpf" ${UBPF_DRIVER} "${UBPF_TEST_SUITES}" "")

set(UBPF_ERROR_SUITES "${P4C_SOURCE_DIR}/testdata/ubpf/errors/*.p4")
p4c_add_tests("ubpf-errors" ${UBPF_DRIVER} "${UBPF_ERROR_SUITES}" "")

foreach(extern hash checksum)
  set(input "testdata/ubpf/ubpf_${extern}_extern.p4")
  set(source "${CMAKE_CURRENT_SOURCE_DIR}/extern-${extern}.c")
  p4c_add_test_with_args("ubpf" ${UBPF_DRIVER} FALSE "${input}" "${input}"
    "--extern-file ${source}" "")
endforeach()
