# SPDX-FileCopyrightText: 2022 The P4 Language Consortium
#
# SPDX-License-Identifier: Apache-2.0

# General test utilities.
include(${P4TOOLS_SOURCE_DIR}/cmake/TestUtils.cmake)
# This file defines how we write the tests we generate.
include(${CMAKE_CURRENT_LIST_DIR}/TestTemplate.cmake)

# ##################################################################################################
# TEST PROGRAMS
# ##################################################################################################

set(EBPF_SEARCH_PATTERNS "include.*ebpf_model.p4")
set(P4TESTS_FOR_EBPF "${P4C_SOURCE_DIR}/testdata/ebpf/classic/*.p4")
p4c_find_tests("${P4TESTS_FOR_EBPF}" EBPF_TESTS INCLUDE "${EBPF_SEARCH_PATTERNS}" EXCLUDE "")

# Add ebpf tests from p4c
set(P4C_EBPF_TEST_SUITES_P416 ${EBPF_TESTS})

# Filter some programs  because they have issues that are not captured with Xfails.
list(REMOVE_ITEM P4C_EBPF_TEST_SUITES_P416
     # ebpf_checksum_extern and ebpf_conntrack_extern need a custom extern argument to work.
     "${P4C_SOURCE_DIR}/testdata/ebpf/classic/ebpf_checksum_extern.p4"
     "${P4C_SOURCE_DIR}/testdata/ebpf/classic/ebpf_conntrack_extern.p4"
     # This test is currently flaky in CI. Could be because of a kernel change.
     "${P4C_SOURCE_DIR}/testdata/ebpf/classic/calc.p4"
)
# ##################################################################################################
# TEST SUITES
# ##################################################################################################
option(P4TOOLS_TESTGEN_EBPF_TEST_STF "Run tests on the STF test back end" ON)
# Test settings.
set(EXTRA_OPTS "--strict --print-traces --seed 1000 --max-tests 10")

# This suite runs the generated STF tests through p4c-ebpf.
if(P4TOOLS_TESTGEN_EBPF_TEST_STF AND ENABLE_EBPF)
  p4tools_add_tests(
    TESTS
    "${P4C_EBPF_TEST_SUITES_P416}"
    TAG
    "testgen-p4c-ebpf"
    DRIVER
    ${P4TESTGEN_DRIVER}
    TARGET
    "ebpf"
    ARCH
    "ebpf"
    ENABLE_RUNNER
    RUNNER_ARGS
    ""
    TEST_ARGS
    "--test-backend STF ${EXTRA_OPTS} "
  )

  # These tests need special arguments. TODO: This test is disabled because the z3 solver times out
  # on it. Figure out why. We can not use the solver timeout because it crashes, the solver does not
  # interact well with GC. p4tools_add_tests( TESTS
  # "${P4C_SOURCE_DIR}/testdata/ebpf/classic/ebpf_checksum_extern.p4;" TAG "testgen-p4c-ebpf" DRIVER
  # ${P4TESTGEN_DRIVER} TARGET "ebpf" ARCH "ebpf" ENABLE_RUNNER RUNNER_ARGS "--extern-file
  # ${CMAKE_CURRENT_LIST_DIR}/extern-checksum.c" TEST_ARGS "--test-backend STF
  # ${EXTRA_OPTS} " )

  p4tools_add_tests(
    TESTS
    "${P4C_SOURCE_DIR}/testdata/ebpf/classic/ebpf_conntrack_extern.p4;"
    TAG
    "testgen-p4c-ebpf"
    DRIVER
    ${P4TESTGEN_DRIVER}
    TARGET
    "ebpf"
    ARCH
    "ebpf"
    ENABLE_RUNNER
    RUNNER_ARGS
    "--extern-file ${CMAKE_CURRENT_LIST_DIR}/extern-conntrack.c"
    TEST_ARGS
    # Covers every connection state, which needs more than the default number of tests.
    "--test-backend STF --strict --print-traces --seed 1000 --max-tests 20 "
  )
  include(${CMAKE_CURRENT_LIST_DIR}/EBPFXfail.cmake)
endif()
