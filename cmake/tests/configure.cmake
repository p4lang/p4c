# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
#
# SPDX-License-Identifier: Apache-2.0

# Keep each workflow's build directories and cache separate from the user's.
if(NOT WORKFLOW MATCHES "^(package-maintainer|pinned-build|downstream-project|offline)$")
  message(FATAL_ERROR "Run the CPM workflows through CTest (see cmake/tests/CMakeLists.txt).")
endif()
set(root "${CMAKE_CURRENT_BINARY_DIR}/cpm-${WORKFLOW}")
file(REMOVE_RECURSE "${root}")
set(source "${CMAKE_CURRENT_LIST_DIR}/${WORKFLOW}")
set(cache "${root}/cache")
foreach(option CPM_DOWNLOAD_ALL CPM_USE_LOCAL_PACKAGES CPM_LOCAL_PACKAGES_ONLY CPM_SOURCE_CACHE
               CPM_DOWNLOAD_P4CFixture CPM_DOWNLOAD_absl CPM_DOWNLOAD_multiprecision
               CPM_DOWNLOAD_Protobuf CPM_DOWNLOAD_Z3)
  unset(ENV{${option}})
endforeach()

function(configure build)
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -S "${source}" -B "${root}/${build}"
      "-DCPM_SOURCE_CACHE:PATH=${cache}" "-DCMAKE_PREFIX_PATH=${PREFIX}" ${ARGN}
    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE errors)
  if(NOT result EQUAL 0)
    message(FATAL_ERROR "${WORKFLOW}/${build} failed:\n${output}\n${errors}")
  endif()
endfunction()

if(WORKFLOW STREQUAL "package-maintainer")
  # Simulate a build directory that previously used a downloaded copy of CPM.
  configure(system -DCPM_LOCAL_PACKAGES_ONLY=ON -DFETCHCONTENT_FULLY_DISCONNECTED=ON
    "-DCPM_DIRECTORY:INTERNAL=${cache}/cpm")
  configure(legacy -DP4C_USE_PREINSTALLED_PROTOBUF=ON -DFETCHCONTENT_FULLY_DISCONNECTED=ON
    "-DFETCHCONTENT_SOURCE_DIR_ABSEIL=${root}/legacy/abseil")
elseif(WORKFLOW STREQUAL "pinned-build")
  # Use a local archive so we can remove it to simulate going offline.
  file(WRITE "${root}/src/CMakeLists.txt" [=[
    add_library(P4CFixture INTERFACE)
    set_property(TARGET P4CFixture PROPERTY shared "${BUILD_SHARED_LIBS}")
  ]=])
  set(archive "${root}/package.tar")
  execute_process(COMMAND "${CMAKE_COMMAND}" -E tar cf "${archive}" --format=gnutar CMakeLists.txt
    WORKING_DIRECTORY "${root}/src")
  file(SHA256 "${archive}" hash)
  configure(first "-DARCHIVE=${archive}" "-DHASH=${hash}")
  set(cache "${root}/moved")
  configure(first)
  file(REMOVE "${archive}")
  configure(second "-DARCHIVE=${archive}" "-DHASH=${hash}")
  configure(offline -DFETCHCONTENT_FULLY_DISCONNECTED=ON "-DARCHIVE=${archive}" "-DHASH=${hash}")
elseif(WORKFLOW STREQUAL "downstream-project")
  configure(parent -DCPM_DOWNLOAD_p4runtime=ON)
  configure(parent -DCPM_DOWNLOAD_p4runtime=OFF)
elseif(WORKFLOW STREQUAL "offline")
  # Configure P4C itself with only the test installation, no previous build
  # and no source cache. Disable components outside the test installation.
  set(source "${CMAKE_CURRENT_LIST_DIR}/../..")
  set(cache OFF)
  configure(p4c -DFETCHCONTENT_FULLY_DISCONNECTED=ON -DCPM_LOCAL_PACKAGES_ONLY=ON
    -DCMAKE_DISABLE_FIND_PACKAGE_BMV2=ON -DENABLE_GTESTS=OFF -DENABLE_GC=OFF
    -DENABLE_BMV2=OFF -DENABLE_DPDK=OFF -DENABLE_EBPF=OFF -DENABLE_UBPF=OFF
    -DENABLE_P4TC=OFF -DENABLE_P4C_GRAPHS=OFF -DENABLE_P4FMT=OFF -DENABLE_P4TEST=OFF)
endif()
