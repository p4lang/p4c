# SPDX-FileCopyrightText: 2025 The P4 Language Consortium
#
# SPDX-License-Identifier: Apache-2.0

set(P4TC_COMPILER_DRIVER "${CMAKE_CURRENT_SOURCE_DIR}/run-tc-test.py")

set (P4_16_SUITES
  "${P4C_SOURCE_DIR}/testdata/p4tc_samples/*.p4")

macro(p4tc_add_test_with_args tag driver isXfail alias p4test test_args cmake_args)
  p4c_add_test_with_args(${tag} ${driver} ${isXfail} ${alias} ${p4test} ${test_args} "")
  p4c_test_set_name(__testname ${tag} ${alias})
  set_tests_properties(${__testname} PROPERTIES FIXTURES_REQUIRED P4TCFixture RESOURCE_LOCK "shared_lock")
  set_tests_properties(${__testname} PROPERTIES RESOURCE_LOCK "shared_lock")
  set_tests_properties(${__testname} PROPERTIES TIMEOUT 1000)
endmacro(p4tc_add_test_with_args)

if (ENABLE_GTESTS)
  add_executable(p4tc-gtest tests/structured_tc_type_annotations.cpp)
  target_link_libraries(p4tc-gtest PRIVATE gtest_main gmock)
  target_compile_definitions(p4tc-gtest PRIVATE
    P4TC_TEST_PROGRAM="${CMAKE_CURRENT_SOURCE_DIR}/tests/structured_tc_type_annotations.p4")
  add_dependencies(p4tc-gtest p4c-pna-p4tc update_includes)
  add_test(NAME p4tc/gtest COMMAND p4tc-gtest
    WORKING_DIRECTORY $<TARGET_FILE_DIR:p4c-pna-p4tc>)
  set_tests_properties(p4tc/gtest PROPERTIES LABELS "p4tc;gtest" TIMEOUT 60)
endif()

include(CheckLinuxKernel)
check_minimum_kernel_version("5.0.0" SUPPORTS_KERNEL)
check_minimum_linux_libc_version("5.0.0" SUPPORTS_LIBC)

if (NOT SUPPORTS_KERNEL OR NOT SUPPORTS_LIBC)
  message(STATUS "Disabling P4TC tests.")
  return()
endif()

# A specific version of clang is required for the P4TC tests.
set (P4TC_CLANG "clang-19")
find_program(P4TC_CLANG_EXEC ${P4TC_CLANG})

if (NOT P4TC_CLANG_EXEC)
  message(STATUS "Disabling P4TC tests.")
  return()
endif()

set(ENABLE_P4TC_STF_TESTS ON)
# brctl is required for the P4TC STF tests.
find_program(BRCTL_EXEC brctl)
if(NOT BRCTL_EXEC)
  message(STATUS "brctl not found. Disabling P4TC STF tests.")
  set(ENABLE_P4TC_STF_TESTS OFF)
endif()

# Only enable P4TC and P4TC STF tests when all required tools are available.
p4c_add_tests("p4tc" ${P4TC_COMPILER_DRIVER} "${P4_16_SUITES}" "")

find_package(Python3 REQUIRED COMPONENTS Interpreter)
foreach(mode counter emission parser deparser deparser-bits reject-error narrow-cache vlan
             comparison advance bitfields arithmetic)
  add_test(NAME "p4tc-codegen/${mode}"
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/codegen/run.py
      --compiler $<TARGET_FILE:p4c-pna-p4tc> --mode ${mode})
  set_tests_properties("p4tc-codegen/${mode}" PROPERTIES
    SKIP_RETURN_CODE 77 TIMEOUT 180 LABELS "p4tc-codegen")
endforeach()

add_test(NAME "p4tc-codegen/register-init"
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/codegen/register_init.py
    --compiler $<TARGET_FILE:p4c-pna-p4tc>)
set_tests_properties("p4tc-codegen/register-init" PROPERTIES
  SKIP_RETURN_CODE 77 TIMEOUT 180 LABELS "p4tc-codegen")

p4c_add_test_with_args("p4tc" ${P4TC_COMPILER_DRIVER} FALSE
  "testdata/p4_16_samples/tc-register-init.p4"
  "testdata/p4_16_samples/tc-register-init.p4" "" "")

p4c_add_test_with_args("p4tc" ${P4TC_COMPILER_DRIVER} FALSE
  "testdata/p4_16_samples/tc-large-header-init.p4"
  "testdata/p4_16_samples/tc-large-header-init.p4" "" "")
p4c_add_test_with_args("p4tc" ${P4TC_COMPILER_DRIVER} FALSE
  "testdata/p4_16_samples/tc-parser-advance.p4"
  "testdata/p4_16_samples/tc-parser-advance.p4" "" "")

if (ENABLE_P4TC_STF_TESTS)
  # Setup fixture
  add_test(NAME p4tc_setup COMMAND bash ${P4C_SOURCE_DIR}/backends/tc/runtime/setup)
  set_tests_properties(p4tc_setup PROPERTIES FIXTURES_SETUP P4TCFixture)

  add_test(NAME p4tc_cleanup COMMAND bash ${P4C_SOURCE_DIR}/backends/tc/runtime/cleanup)
  set_tests_properties(p4tc_cleanup PROPERTIES FIXTURES_CLEANUP P4TCFixture)

  p4tc_add_test_with_args("p4tc" ${P4TC_COMPILER_DRIVER} FALSE "testdata/p4tc_samples_stf/arp_respond.p4" "testdata/p4tc_samples_stf/arp_respond.p4" "-tf ${P4C_SOURCE_DIR}/testdata/p4tc_samples_stf/arp_respond.stf" "")
  p4tc_add_test_with_args("p4tc" ${P4TC_COMPILER_DRIVER} FALSE "testdata/p4tc_samples_stf/simple_l3.p4" "testdata/p4tc_samples_stf/simple_l3.p4" "-tf ${P4C_SOURCE_DIR}/testdata/p4tc_samples_stf/simple_l3.stf" "")
  p4tc_add_test_with_args("p4tc" ${P4TC_COMPILER_DRIVER} FALSE "testdata/p4tc_samples_stf/calc_128.p4" "testdata/p4tc_samples_stf/calc_128.p4" "-tf ${P4C_SOURCE_DIR}/testdata/p4tc_samples_stf/calc_128.stf" "")
  p4tc_add_test_with_args("p4tc" ${P4TC_COMPILER_DRIVER} FALSE "testdata/p4tc_samples_stf/redirect_l2.p4" "testdata/p4tc_samples_stf/redirect_l2.p4" "-tf ${P4C_SOURCE_DIR}/testdata/p4tc_samples_stf/redirect_l2.stf" "")
  p4tc_add_test_with_args("p4tc" ${P4TC_COMPILER_DRIVER} FALSE "testdata/p4tc_samples_stf/routing_default" "testdata/p4tc_samples_stf/routing.p4" "-e InternetChecksum -tf ${P4C_SOURCE_DIR}/testdata/p4tc_samples_stf/routing_default.stf" "")
  p4tc_add_test_with_args("p4tc" ${P4TC_COMPILER_DRIVER} FALSE "testdata/p4tc_samples_stf/routing.p4" "testdata/p4tc_samples_stf/routing.p4" "-e InternetChecksum -tf ${P4C_SOURCE_DIR}/testdata/p4tc_samples_stf/routing.stf" "")
  p4tc_add_test_with_args("p4tc" ${P4TC_COMPILER_DRIVER} FALSE "testdata/p4tc_samples_stf/ipip_encap" "testdata/p4tc_samples_stf/ipip.p4" "-e InternetChecksum -tf ${P4C_SOURCE_DIR}/testdata/p4tc_samples_stf/ipip_encap.stf" "")
  p4tc_add_test_with_args("p4tc" ${P4TC_COMPILER_DRIVER} FALSE "testdata/p4tc_samples_stf/ipip_decap" "testdata/p4tc_samples_stf/ipip.p4" "-e InternetChecksum -tf ${P4C_SOURCE_DIR}/testdata/p4tc_samples_stf/ipip_decap.stf" "")
  p4tc_add_test_with_args("p4tc" ${P4TC_COMPILER_DRIVER} FALSE "testdata/p4tc_samples_stf/varbit_pop" "testdata/p4tc_samples_stf/varbit_pop.p4" "-e InternetChecksum -tf ${P4C_SOURCE_DIR}/testdata/p4tc_samples_stf/varbit_pop.stf" "")
  p4tc_add_test_with_args("p4tc" ${P4TC_COMPILER_DRIVER} FALSE "testdata/p4tc_samples_stf/varbit_reflect" "testdata/p4tc_samples_stf/varbit_reflect.p4" "-tf ${P4C_SOURCE_DIR}/testdata/p4tc_samples_stf/varbit_reflect.stf" "")
  foreach(comparison_test mac_comparisons array_comparisons signed24_comparisons signed_scalar_comparisons const_range)
    p4tc_add_test_with_args("p4tc" ${P4TC_COMPILER_DRIVER} FALSE
      "testdata/p4tc_samples_stf/${comparison_test}"
      "testdata/p4tc_samples_stf/${comparison_test}.p4"
      "-tf ${P4C_SOURCE_DIR}/testdata/p4tc_samples_stf/${comparison_test}.stf" "")
  endforeach()
  add_test(NAME "p4tc/testdata/p4_16_samples/tc-large-header-init-stf"
    COMMAND ${P4TC_COMPILER_DRIVER} ${P4C_SOURCE_DIR}
      ${P4C_SOURCE_DIR}/testdata/p4_16_samples/tc-large-header-init.p4
      -tf ${P4C_SOURCE_DIR}/testdata/p4_16_samples/tc-large-header-init.stf)
  set_tests_properties("p4tc/testdata/p4_16_samples/tc-large-header-init-stf"
    PROPERTIES FIXTURES_REQUIRED P4TCFixture RESOURCE_LOCK shared_lock TIMEOUT 1000
      WORKING_DIRECTORY ${P4C_BINARY_DIR})
  add_test(NAME "p4tc/testdata/p4_16_samples/tc-parser-advance-stf"
    COMMAND ${P4TC_COMPILER_DRIVER} ${P4C_SOURCE_DIR}
      ${P4C_SOURCE_DIR}/testdata/p4_16_samples/tc-parser-advance.p4
      -tf ${P4C_SOURCE_DIR}/testdata/p4_16_samples/tc-parser-advance.stf)
  set_tests_properties("p4tc/testdata/p4_16_samples/tc-parser-advance-stf"
    PROPERTIES FIXTURES_REQUIRED P4TCFixture RESOURCE_LOCK shared_lock TIMEOUT 1000
      WORKING_DIRECTORY ${P4C_BINARY_DIR})
  add_test(NAME "p4tc/testdata/p4_16_samples/tc-codegen-counter-stf"
    COMMAND ${P4TC_COMPILER_DRIVER} ${P4C_SOURCE_DIR}
      ${P4C_SOURCE_DIR}/testdata/p4_16_samples/tc-codegen-counter.p4
      -tf ${P4C_SOURCE_DIR}/testdata/p4_16_samples/tc-codegen-counter.stf)
  set_tests_properties("p4tc/testdata/p4_16_samples/tc-codegen-counter-stf"
    PROPERTIES FIXTURES_REQUIRED P4TCFixture RESOURCE_LOCK shared_lock TIMEOUT 1000
      WORKING_DIRECTORY ${P4C_BINARY_DIR})
  add_test(NAME "p4tc/testdata/p4_16_samples/tc-codegen-emission-stf"
    COMMAND ${P4TC_COMPILER_DRIVER} ${P4C_SOURCE_DIR}
      ${P4C_SOURCE_DIR}/testdata/p4_16_samples/tc-codegen-emission.p4
      -tf ${P4C_SOURCE_DIR}/testdata/p4_16_samples/tc-codegen-emission.stf)
  set_tests_properties("p4tc/testdata/p4_16_samples/tc-codegen-emission-stf"
    PROPERTIES FIXTURES_REQUIRED P4TCFixture RESOURCE_LOCK shared_lock TIMEOUT 1000
      WORKING_DIRECTORY ${P4C_BINARY_DIR})
  add_test(NAME "p4tc/testdata/p4_16_samples/tc-codegen-arithmetic-stf"
    COMMAND ${P4TC_COMPILER_DRIVER} ${P4C_SOURCE_DIR}
      ${P4C_SOURCE_DIR}/testdata/p4_16_samples/tc-codegen-arithmetic.p4
      -tf ${P4C_SOURCE_DIR}/testdata/p4_16_samples/tc-codegen-arithmetic.stf)
  set_tests_properties("p4tc/testdata/p4_16_samples/tc-codegen-arithmetic-stf"
    PROPERTIES FIXTURES_REQUIRED P4TCFixture RESOURCE_LOCK shared_lock TIMEOUT 1000
      WORKING_DIRECTORY ${P4C_BINARY_DIR})
endif()
