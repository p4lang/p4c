# SPDX-FileCopyrightText: 2026 Abhishek Agarwal
#
# SPDX-License-Identifier: Apache-2.0

foreach(option IN ITEMS -I. -DFEATURE -UFEATURE -Wall -M -E --nocpp)
  execute_process(
    COMMAND "${P4FMT}" "${option}" "${CMAKE_CURRENT_LIST_DIR}/sample.p4"
    RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE diagnostic)
  if(NOT status STREQUAL "1" OR NOT output STREQUAL "")
    message(FATAL_ERROR "Expected p4fmt to reject ${option} before formatting (exit ${status})")
  endif()
  string(FIND "${diagnostic}" "${option}" position)
  if(position EQUAL -1 OR NOT diagnostic MATCHES "preprocessor options")
    message(FATAL_ERROR "Missing diagnostic for ${option}: ${diagnostic}")
  endif()
endforeach()
