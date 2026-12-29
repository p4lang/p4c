# SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
# Copyright 2013-present Barefoot Networks, Inc.
#
# SPDX-License-Identifier: Apache-2.0

################################################################################
# GTests
################################################################################

set (GTEST_UNITTEST_SOURCES
  gtest/annotations.cpp
  gtest/arch_test.cpp
  gtest/bitrange.cpp
  gtest/bitvec_test.cpp
  gtest/call_graph_test.cpp
  gtest/complex_bitwise.cpp
  gtest/constant_expr_test.cpp
  gtest/constant_folding.cpp
  gtest/cstring.cpp
  gtest/diagnostics.cpp
  gtest/structured_diagnostics.cpp
  gtest/diagnostic_options_test.cpp
  gtest/dumpjson.cpp
  gtest/error_reporter_test.cpp
  gtest/enumerator_test.cpp
  gtest/equiv_test.cpp
  gtest/exception_test.cpp
  gtest/expr_uses_test.cpp
  gtest/fdstream.cpp
  gtest/flat_map.cpp
  gtest/format_test.cpp
  gtest/gc.cpp
  gtest/helpers.cpp
  gtest/hash.cpp
  gtest/hvec_map.cpp
  gtest/hvec_set.cpp
  gtest/indexed_vector.cpp
  gtest/interpreter.cpp
  gtest/ir.cpp
  gtest/ir-splitter.cpp
  gtest/ir-traversal.cpp
  gtest/json_test.cpp
  gtest/log_test.cpp
  gtest/map.cpp
  gtest/midend_def_use.cpp
  gtest/midend_pass.cpp
  gtest/midend_test.cpp
  gtest/frontend_test.cpp
  gtest/opeq_test.cpp
  gtest/parser_source_mapping.cpp
  gtest/ordered_map.cpp
  gtest/ordered_set.cpp
  gtest/parser_unroll.cpp
  gtest/remove_dontcare_args_test.cpp
  gtest/source_file_test.cpp
  gtest/strength_reduction.cpp
  gtest/string_map.cpp
  gtest/to_p4_test.cpp
  gtest/transforms.cpp
  gtest/rtti_test.cpp
  gtest/nethash.cpp
  gtest/visitor.cpp
  gtest/metrics_test.cpp
  gtest/version_option_test.cpp
)

if (ENABLE_CONTROL_PLANE)
set (GTEST_UNITTEST_SOURCES ${GTEST_UNITTEST_SOURCES}
  gtest/p4runtime.cpp
)
endif ()
# Combine the executable and the non-backend-specific unit tests into a single
# unity compilation group.
set (GTEST_BASE_SOURCES
  gtest/gtestp4c.cpp
  ${GTEST_UNITTEST_SOURCES}
)

# Merge the base sources with the tests added to GTEST_SOURCES by specific
# backends or by extensions. We can't assume that one extension's GTests can be
# unity with another's, so we can't handle unity compilation transparently
# for all GTests.
# XXX(seth): The current approach is an awkward fit for cmake anyway. We should
# restructure backend-specific GTests to live in their own libraries, and just
# link the libraries in.
set (GTESTP4C_SOURCES ${GTEST_SOURCES} ${GTEST_BASE_SOURCES})

# Build `gtestp4c`, which will contain all of our tests. Backends and extensions
# can add GTests to `GTEST_SOURCES` to include them in the test executable. They
# can also link in additional libraries, if needed, by adding them to
# `GTEST_LDADD`.
include_directories(${CMAKE_CURRENT_BINARY_DIR}/test)
configure_file(gtest/env.h.in ${CMAKE_CURRENT_BINARY_DIR}/gtest/env.h)
add_executable (gtestp4c ${GTESTP4C_SOURCES})
target_link_libraries (gtestp4c ${GTEST_LDADD} ${P4C_LIBRARIES} GTest::gtest ${P4C_LIB_DEPS})

# The load_ir_from_json test needs this file. Easier to copy to build directory
# rather than pass absolute path in the case where build/ isn't located in the
# p4c root.
add_custom_target(copy_gtest_deps
  COMMAND ${CMAKE_COMMAND} -E copy ${P4C_SOURCE_DIR}/test/test_fromJSON.p4 ${P4C_BINARY_DIR}/test/)
add_dependencies(gtestp4c copy_gtest_deps)

# Tests
add_test (NAME gtestp4c COMMAND gtestp4c WORKING_DIRECTORY ${P4C_BINARY_DIR})
set_tests_properties (gtestp4c PROPERTIES LABELS "gtest")

add_executable(diagnostic-api-example ${P4C_SOURCE_DIR}/docs/examples/diagnostics.cpp)
target_link_libraries(diagnostic-api-example ${P4C_LIBRARIES} ${P4C_LIB_DEPS})
add_test(NAME diagnostic-api-example COMMAND diagnostic-api-example)

if (ENABLE_P4TEST AND ENABLE_BMV2)
  add_test(NAME structured-diagnostics COMMAND ${PYTHON_EXECUTABLE}
    ${P4C_SOURCE_DIR}/test/diagnostics/test_diagnostics.py
    --build-dir ${P4C_BINARY_DIR} --source-dir ${P4C_SOURCE_DIR}
    --evidence-dir ${P4C_BINARY_DIR}/Testing/StructuredDiagnostics)
endif()

add_test(NAME driver_diagnostics COMMAND ${PYTHON_EXECUTABLE}
  ${P4C_SOURCE_DIR}/test/diagnostics/test_driver_diagnostics.py)
