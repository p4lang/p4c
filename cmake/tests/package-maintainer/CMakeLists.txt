# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
#
# SPDX-License-Identifier: Apache-2.0

# A distribution maintainer builds P4C offline. One recipe requires installed
# libraries. An older recipe uses system Protobuf and supplies unpacked sources
# for Abseil, Boost and Z3. Both builds must report the versions they actually use.

cmake_minimum_required(VERSION 3.16.3)
project(Packager NONE)
get_filename_component(P4C_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
set(P4C_BINARY_DIR "${CMAKE_CURRENT_BINARY_DIR}")
list(PREPEND CMAKE_MODULE_PATH "${P4C_SOURCE_DIR}/cmake")
include(P4CDependencies)
include(P4CUtils)
include(Abseil)
include(Protobuf)

if(FETCHCONTENT_SOURCE_DIR_ABSEIL)
  file(WRITE "${FETCHCONTENT_SOURCE_DIR_ABSEIL}/CMakeLists.txt" "add_library(absl_base INTERFACE)\n")
  file(WRITE "${FETCHCONTENT_SOURCE_DIR_ABSEIL}/absl/base/config.h"
    "#define ABSL_LTS_RELEASE_VERSION 20240722\n#define ABSL_LTS_RELEASE_PATCH_LEVEL 2\n")
  set(expected 20240722.2)

  # Use unpacked headers without configuring the Boost projects or downloading archives.
  include(Multiprecision)
  foreach(package IN ITEMS MULTIPRECISION BOOST_CONFIG)
    set(FETCHCONTENT_SOURCE_DIR_${package} "${P4C_BINARY_DIR}/${package}")
    file(WRITE "${P4C_BINARY_DIR}/${package}/CMakeLists.txt"
      "message(FATAL_ERROR \"Unexpected Boost build\")\n")
  endforeach()
  p4c_obtain_multiprecision()
  if(NOT multiprecision_SOURCE_DIR STREQUAL FETCHCONTENT_SOURCE_DIR_MULTIPRECISION OR
     NOT boost_config_SOURCE_DIR STREQUAL FETCHCONTENT_SOURCE_DIR_BOOST_CONFIG)
    message(FATAL_ERROR "Expected the unpacked Boost sources")
  endif()

  # The installed Z3 is too old. Use the unpacked copy without editing it
  # or replacing the maintainer's uninstall target.
  include(Z3)
  add_custom_target(uninstall)
  set(CPM_DOWNLOAD_Z3 OFF)
  set(Z3_INCLUDE_DIR "${P4C_BINARY_DIR}/old" CACHE PATH "")
  set(Z3_LIBRARY "${P4C_BINARY_DIR}/old/libz3.so" CACHE FILEPATH "")
  file(WRITE "${Z3_INCLUDE_DIR}/z3_version.h" [=[
#define Z3_MAJOR_VERSION 4
#define Z3_MINOR_VERSION 8
#define Z3_BUILD_NUMBER 10
#define Z3_REVISION_NUMBER 0
]=])
  set(FETCHCONTENT_SOURCE_DIR_Z3 "${P4C_BINARY_DIR}/z3")
  file(WRITE "${FETCHCONTENT_SOURCE_DIR_Z3}/CMakeLists.txt" [=[
    project(Z3 VERSION 4.13.3 LANGUAGES NONE)
    add_custom_target(uninstall)
    add_library(libz3 INTERFACE)
  ]=])
  obtain_z3()
  file(READ "${FETCHCONTENT_SOURCE_DIR_Z3}/CMakeLists.txt" original)
  if(NOT TARGET libz3 OR original MATCHES "z3_uninstall")
    message(FATAL_ERROR "Expected a source build of Z3 with the original checkout intact")
  endif()
else()
  set(expected 20240722)
endif()
p4c_obtain_abseil()
p4c_obtain_protobuf()
get_property(absl GLOBAL PROPERTY P4C_DEP_absl_VERSION)
get_property(protobuf GLOBAL PROPERTY P4C_DEP_protobuf_VERSION)
if(NOT absl STREQUAL expected OR NOT protobuf STREQUAL "29.1")
  message(FATAL_ERROR "Expected Abseil ${expected} and Protobuf 29.1, got ${absl} and ${protobuf}")
endif()
