# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
#
# SPDX-License-Identifier: Apache-2.0

execute_process(
  COMMAND "${PYTHON_EXECUTABLE}" -c
    "import google.protobuf.text_format, google.rpc.code_pb2, google.rpc.status_pb2, grpc, p4.config.v1.p4info_pb2, p4.v1.p4runtime_pb2, p4.v1.p4runtime_pb2_grpc, ptf"
  RESULT_VARIABLE _ptf_deps_status
  ERROR_QUIET
)
if(_ptf_deps_status EQUAL 0)
  add_test(
    NAME ptf_base_test
    COMMAND ${PYTHON_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_base_test.py
  )
else()
  message(STATUS "Skipping ptf_base_test; required Python modules for tools/ptf were not found.")
endif()
