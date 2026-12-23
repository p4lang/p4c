# SPDX-FileCopyrightText: 2022 The P4 Language Consortium
#
# SPDX-License-Identifier: Apache-2.0

# General test utilities.
include(${P4TOOLS_SOURCE_DIR}/cmake/TestUtils.cmake)
# This file defines how we write the tests we generate.
include(${CMAKE_CURRENT_LIST_DIR}/TestTemplate.cmake)

#############################################################################
# TEST PROGRAMS
#############################################################################
include(${CMAKE_CURRENT_LIST_DIR}/Inputs.cmake)
set(V1_SEARCH_PATTERNS "include.*v1model.p4" "main|common_v1_test")
set(P4TESTS_FOR_BMV2 "${P4C_SOURCE_DIR}/testdata/core/*.p4" ${BMV2_V1MODEL_INPUTS})
p4c_find_tests("${P4TESTS_FOR_BMV2}" P4C_V1_TEST_SUITES_P416 INCLUDE "${V1_SEARCH_PATTERNS}")

#############################################################################
# TEST SUITES
#############################################################################
option(P4TOOLS_TESTGEN_BMV2_TEST_METADATA "Run tests on the Metadata test back end" ON)
option(P4TOOLS_TESTGEN_BMV2_TEST_PROTOBUF "Run tests on the Protobuf test back end" OFF)
option(P4TOOLS_TESTGEN_BMV2_TEST_PROTOBUF_IR "Run tests on the Protobuf test back end" ON)
option(P4TOOLS_TESTGEN_BMV2_TEST_PTF "Run tests on the PTF test back end" ON)
option(P4TOOLS_TESTGEN_BMV2_TEST_STF "Run tests on the STF test back end" ON)
# Test settings.
set(EXTRA_OPTS "--strict --print-traces --seed 1000 --max-tests 10 --track-coverage STATEMENTS --track-coverage TABLE_ENTRIES --track-coverage ACTIONS ")

# ASSERT_ASSUME TESTS
include(${CMAKE_CURRENT_LIST_DIR}/AssumeAssertTests.cmake)

# Two select cases that lead to the same state must be distinguishable in the trace.
p4tools_add_test_with_args(
  P4TEST "${CMAKE_CURRENT_LIST_DIR}/signed-parser-select-single.p4"
  TAG "testgen-p4c-bmv2-trace" ALIAS "signed-parser-select-single.p4" DRIVER ${P4TESTGEN_DRIVER}
  TARGET "bmv2" ARCH "v1model" TEST_ARGS "-I${P4C_BINARY_DIR}/p4include --test-backend STF ${EXTRA_OPTS} "
)
set_tests_properties(
  "testgen-p4c-bmv2-trace/signed-parser-select-single.p4"
  PROPERTIES PASS_REGULAR_EXPRESSION "SelectCase.: -1 -> hit.*SelectCase.: 2 &&& -2. -> hit|SelectCase.: 2 &&& -2. -> hit.*SelectCase.: -1 -> hit"
)

# Protobuf
if(P4TOOLS_TESTGEN_BMV2_TEST_PROTOBUF)
  p4tools_add_tests(
    TESTS "${P4C_V1_TEST_SUITES_P416}"
    TAG "testgen-p4c-bmv2-protobuf" DRIVER ${P4TESTGEN_DRIVER}
    TARGET "bmv2" ARCH "v1model" VALIDATE_PROTOBUF TEST_ARGS "--test-backend PROTOBUF ${EXTRA_OPTS} "
  )
  include(${CMAKE_CURRENT_LIST_DIR}/BMV2ProtobufXfail.cmake)
endif()

# Protobuf IR
if(P4TOOLS_TESTGEN_BMV2_TEST_PROTOBUF_IR)
  p4tools_add_tests(
    TESTS "${P4C_V1_TEST_SUITES_P416}"
    TAG "testgen-p4c-bmv2-protobuf-ir" DRIVER ${P4TESTGEN_DRIVER}
    TARGET "bmv2" ARCH "v1model" VALIDATE_PROTOBUF_IR TEST_ARGS "--test-backend PROTOBUF_IR ${EXTRA_OPTS} "
  )
  include(${CMAKE_CURRENT_LIST_DIR}/BMV2ProtobufIrXfail.cmake)
endif()

# Metadata
if(P4TOOLS_TESTGEN_BMV2_TEST_METADATA)
  p4tools_add_tests(
    TESTS "${P4C_V1_TEST_SUITES_P416}"
    TAG "testgen-p4c-bmv2-metadata" DRIVER ${P4TESTGEN_DRIVER}
    TARGET "bmv2" ARCH "v1model" TEST_ARGS "--test-backend METADATA ${EXTRA_OPTS} "
  )
  include(${CMAKE_CURRENT_LIST_DIR}/BMV2MetadataXfail.cmake)
endif()

function(add_bmv2_ptf_tests)
  if(NOT P4TOOLS_TESTGEN_BMV2_TEST_PTF)
    return()
  endif()
  if (NOT ENABLE_BMV2 OR NOT HAVE_SIMPLE_SWITCH_GRPC)
    message(
      WARNING
      "BMv2 PTF tests are enabled, but simple_switch_grpc was not found. BMv2 PTF tests will be skipped."
    )
  return()
  endif()

  execute_process(COMMAND bash -c "printf \"import google.rpc\nimport google.protobuf\" | python3" RESULT_VARIABLE result)
  if(result AND NOT result EQUAL 0)
    message(
      WARNING
      "BMv2 PTF tests are enabled, but the Python3 module 'google.rpc' can not be found. BMv2 PTF tests will fail."
    )
  endif()
  # Filter some programs  because they have issues that are not captured with Xfails.
  set (P4C_V1_TEST_SUITES_P416_PTF ${P4C_V1_TEST_SUITES_P416})
  list(REMOVE_ITEM P4C_V1_TEST_SUITES_P416_PTF
       # A particular test (or packet?) combination leads to an infinite loop in the simple switch.
       "${P4C_SOURCE_DIR}/testdata/bmv2/v1model/v1model-special-ops.p4"
  )
  # Currently, the test back end only support ports 0-8.
  # TODO: Support the full range of ports.
  p4tools_add_tests(
    TESTS "${P4C_V1_TEST_SUITES_P416_PTF}"
    TAG "testgen-p4c-bmv2-ptf" DRIVER ${P4TESTGEN_DRIVER}
    TARGET "bmv2" ARCH "v1model" P416_PTF TEST_ARGS "--test-backend PTF --packet-size-range 0:12000 --port-ranges 0:8 ${EXTRA_OPTS} "
  )
  include(${CMAKE_CURRENT_LIST_DIR}/BMV2PTFXfail.cmake)
endfunction()

function(add_bmv2_stf_tests)
  if(NOT P4TOOLS_TESTGEN_BMV2_TEST_STF)
    return()
  endif()
  if (NOT ENABLE_BMV2 OR NOT HAVE_SIMPLE_SWITCH)
    message(
      WARNING
      "BMv2 STF tests are enabled, but simple_switch was not found. BMv2 STF tests will be skipped."
    )
  return()
  endif()

  p4tools_add_tests(
    TESTS "${P4C_V1_TEST_SUITES_P416}"
    TAG "testgen-p4c-bmv2-stf" DRIVER ${P4TESTGEN_DRIVER}
    TARGET "bmv2" ARCH "v1model" ENABLE_RUNNER TEST_ARGS "--test-backend STF ${EXTRA_OPTS} "
  )
  include(${CMAKE_CURRENT_LIST_DIR}/BMV2STFXfail.cmake)
endfunction()


# PTF
# TODO: The PTF test back end currently does not support packet sizes over 12000 bits, so we limit
# the range.
add_bmv2_ptf_tests()


# STF
add_bmv2_stf_tests()
