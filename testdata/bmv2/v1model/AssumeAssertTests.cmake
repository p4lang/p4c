# SPDX-FileCopyrightText: 2023 Intel Corporation
#
# SPDX-License-Identifier: Apache-2.0

p4tools_add_test_with_args(
  P4TEST "${CMAKE_CURRENT_LIST_DIR}/assert_assume_tests/issue6192.p4"
  TAG "testgen-p4c-bmv2-assert" ALIAS "issue6192.p4" DRIVER ${P4TESTGEN_DRIVER}
  TARGET "bmv2" ARCH "v1model" USE_ASSERT_MODE CHECK_EMPTY TEST_ARGS "-I${P4C_BINARY_DIR}/p4include --test-backend STF --strict"
)

# Require a packet whose index is outside the four-element stack.
p4tools_add_test_with_args(
  P4TEST "${CMAKE_CURRENT_LIST_DIR}/assert_assume_tests/issue6192.p4"
  TAG "testgen-p4c-bmv2-assert" ALIAS "issue6192-out-of-range.p4" DRIVER ${P4TESTGEN_DRIVER}
  TARGET "bmv2" ARCH "v1model" DISABLE_ASSUME_MODE
  TEST_ARGS "-I${P4C_BINARY_DIR}/p4include --test-backend STF --strict --port-ranges 4:7"
)

p4tools_add_test_with_args(
  P4TEST "${CMAKE_CURRENT_LIST_DIR}/assert_assume_tests/bmv2_testgen_assert_1.p4"
  TAG "testgen-p4c-bmv2-assert" ALIAS "bmv2_testgen_assert_1.p4" DRIVER ${P4TESTGEN_DRIVER}
  TARGET "bmv2" ARCH "v1model" USE_ASSERT_MODE DISABLE_ASSUME_MODE TEST_ARGS "-I${P4C_BINARY_DIR}/p4include --test-backend STF --print-traces --max-tests 10 "
)

p4tools_add_test_with_args(
  P4TEST "${CMAKE_CURRENT_LIST_DIR}/assert_assume_tests/bmv2_testgen_assert_2.p4"
  TAG "testgen-p4c-bmv2-assert" ALIAS "bmv2_testgen_assert_2.p4" DRIVER ${P4TESTGEN_DRIVER}
  TARGET "bmv2" ARCH "v1model" USE_ASSERT_MODE DISABLE_ASSUME_MODE CHECK_EMPTY TEST_ARGS "-I${P4C_BINARY_DIR}/p4include --test-backend STF --print-traces --max-tests 10 "
)

p4tools_add_test_with_args(
  P4TEST "${CMAKE_CURRENT_LIST_DIR}/assert_assume_tests/bmv2_testgen_assert_assume_1.p4"
  TAG "testgen-p4c-bmv2-assert" ALIAS "bmv2_testgen_assert_assume_1.p4" DRIVER ${P4TESTGEN_DRIVER}
  TARGET "bmv2" ARCH "v1model" USE_ASSERT_MODE USE_ASSUME_MODE CHECK_EMPTY TEST_ARGS "-I${P4C_BINARY_DIR}/p4include --test-backend STF --print-traces --max-tests 10 "
)

p4tools_add_test_with_args(
  P4TEST "${CMAKE_CURRENT_LIST_DIR}/assert_assume_tests/bmv2_testgen_assert_assume_1.p4"
  TAG "testgen-p4c-bmv2-assert" ALIAS "bmv2_testgen_assert_assume_1_neg.p4" DRIVER ${P4TESTGEN_DRIVER}
  TARGET "bmv2" ARCH "v1model" USE_ASSERT_MODE DISABLE_ASSUME_MODE TEST_ARGS "-I${P4C_BINARY_DIR}/p4include --test-backend STF --print-traces --max-tests 10 "
)

p4tools_add_test_with_args(
  P4TEST "${CMAKE_CURRENT_LIST_DIR}/assert_assume_tests/bmv2_testgen_assert_assume_2.p4"
  TAG "testgen-p4c-bmv2-assert" ALIAS "bmv2_testgen_assert_assume_2.p4" DRIVER ${P4TESTGEN_DRIVER}
  TARGET "bmv2" ARCH "v1model" USE_ASSERT_MODE CHECK_EMPTY TEST_ARGS "-I${P4C_BINARY_DIR}/p4include --test-backend STF --print-traces --max-tests 10 "
)

p4tools_add_test_with_args(
  P4TEST "${CMAKE_CURRENT_LIST_DIR}/assert_assume_tests/bmv2_testgen_assert_assume_3.p4"
  TAG "testgen-p4c-bmv2-assert" ALIAS "bmv2_testgen_assert_assume_3.p4" DRIVER ${P4TESTGEN_DRIVER}
  TARGET "bmv2" ARCH "v1model" USE_ASSERT_MODE TEST_ARGS "-I${P4C_BINARY_DIR}/p4include --test-backend STF --print-traces --max-tests 10 "
)
