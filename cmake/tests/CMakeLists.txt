# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
#
# SPDX-License-Identifier: Apache-2.0

# Each subdirectory describes a build workflow. configure.cmake runs its
# CMake project with the options a user would pass, without compiling P4C.
# Run from the repository root with P4C's usual build tools installed:
#   cmake -S cmake/tests -B build/cpm-tests
#   ctest --test-dir build/cpm-tests --output-on-failure

cmake_minimum_required(VERSION 3.16.3)
project(P4CDependencyTests NONE)
include("${CMAKE_CURRENT_LIST_DIR}/../CPM.cmake")

# Provide a local installation so the tests see the same versions on every host.
include(CMakePackageConfigHelpers)
set(prefix "${CMAKE_CURRENT_BINARY_DIR}/prefix")
function(installed_package name version config)
  set(dir "${prefix}/lib/cmake/${name}")
  file(WRITE "${dir}/${name}Config.cmake" "${config}")
  write_basic_package_version_file("${dir}/${name}ConfigVersion.cmake"
    VERSION "${version}" COMPATIBILITY ExactVersion ARCH_INDEPENDENT)
endfunction()

# Abseil's installed version omits the patch in the release archive's name.
installed_package(absl 20240722 [=[
  foreach(lib bits flat_hash_map flat_hash_set node_hash_set stacktrace str_format strings symbolize)
    if(NOT TARGET absl::${lib})
      add_library(absl::${lib} INTERFACE IMPORTED)
    endif()
  endforeach()
]=])
installed_package(Protobuf 29.1 [=[
  function(protobuf_generate)
  endfunction()
]=])
installed_package(p4runtime 1.6.0 [=[
  if(NOT TARGET p4runtime::cpp)
    add_library(p4runtime::cpp INTERFACE IMPORTED)
  endif()
  set(p4runtime_PROTO_DIR "${CMAKE_CURRENT_LIST_DIR}/proto")
]=])
file(WRITE "${prefix}/include/boost/config.hpp" "")
file(WRITE "${prefix}/include/boost/multiprecision/cpp_int.hpp" "")
file(WRITE "${prefix}/include/boost/version.hpp" "#define BOOST_VERSION 108300\n")

enable_testing()
foreach(workflow package-maintainer pinned-build downstream-project)
  add_test(NAME cpm-${workflow}
    COMMAND ${CMAKE_COMMAND}
      -DWORKFLOW=${workflow} -DCPM_SCRIPT=${CPM_FILE} -DPREFIX=${prefix}
      -P "${CMAKE_CURRENT_LIST_DIR}/configure.cmake")
endforeach()
