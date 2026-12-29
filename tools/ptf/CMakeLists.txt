# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
#
# SPDX-License-Identifier: Apache-2.0

foreach(module IN ITEMS grpc google.rpc.code_pb2 google.rpc.status_pb2 p4.v1.p4runtime_pb2_grpc ptf scapy)
  find_python_module(${module})
  string(TOUPPER "${module}" module_upper)
  if(NOT PY_${module_upper})
    message(STATUS "Skipping ptf_base_test because Python module ${module} was not found.")
    return()
  endif()
endforeach()

add_test(
  NAME ptf_base_test
  COMMAND "${PYTHON_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/test_base_test.py"
)
