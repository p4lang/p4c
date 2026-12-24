# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
#
# SPDX-License-Identifier: Apache-2.0

# A parent project adds P4C with add_subdirectory(), then switches from a
# P4Runtime checkout to an installed release in the same build directory.
# P4C must use the installed schemas and report the installed version.

cmake_minimum_required(VERSION 3.16.3)
project(Downstream C CXX)
get_filename_component(p4c "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
include("${p4c}/cmake/third_party/CPM.cmake")
add_custom_target(check)
add_custom_target(uninstall)

set(src "${CMAKE_CURRENT_BINARY_DIR}/checkout")
file(WRITE "${src}/CMakeLists.txt" [=[
  project(p4runtime VERSION 1.8.2 LANGUAGES NONE)
  add_library(p4runtime_cpp INTERFACE)
  add_library(p4runtime::cpp ALIAS p4runtime_cpp)
]=])
CPMFindPackage(NAME p4runtime VERSION 1.6.0 SOURCE_DIR "${src}"
  FIND_PACKAGE_ARGUMENTS "CONFIG COMPONENTS cpp")

# The parent's registered package must take precedence over a checkout override.
set(CPM_LOCAL_PACKAGES_ONLY ON)
set(CPM_p4runtime_SOURCE "${src}/unused")
set(CMAKE_DISABLE_FIND_PACKAGE_BMV2 ON)
foreach(component GTESTS GC BMV2 DPDK EBPF UBPF P4TC P4C_GRAPHS P4FMT P4TEST)
  set(ENABLE_${component} OFF)
endforeach()
add_subdirectory("${p4c}" p4c)
if(CPM_DOWNLOAD_p4runtime)
  set(expected 1.8.2)
  set(schemas "${src}/proto")
else()
  set(expected 1.6.0)
  set(schemas "${CMAKE_PREFIX_PATH}/lib/cmake/p4runtime/proto")
endif()
file(READ "${CMAKE_CURRENT_BINARY_DIR}/p4c/build_dependencies.h" header)
string(FIND "${header}" "name: p4runtime, version: ${expected}, revision: unknown" record)
if(record EQUAL -1 OR NOT P4RUNTIME_STD_DIR STREQUAL schemas)
  message(FATAL_ERROR
    "Expected P4Runtime ${expected} with ${schemas}, got ${P4RUNTIME_STD_DIR}:\n${header}")
endif()
if(NOT header MATCHES "name: multiprecision, version: 1[.]83[.]0,")
  message(FATAL_ERROR "Expected the installed Boost version:\n${header}")
endif()
