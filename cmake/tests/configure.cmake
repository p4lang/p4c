# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
#
# SPDX-License-Identifier: Apache-2.0

# Keep each workflow's build directories and cache separate from the user's.
if(NOT WORKFLOW MATCHES "^(package-maintainer|pinned-build|downstream-project)$")
  message(FATAL_ERROR "Run the CPM workflows through CTest (see cmake/tests/CMakeLists.txt).")
endif()
set(root "${CMAKE_CURRENT_BINARY_DIR}/cpm-${WORKFLOW}")
file(REMOVE_RECURSE "${root}")
set(cache "${root}/cache")
foreach(option CPM_DOWNLOAD_ALL CPM_USE_LOCAL_PACKAGES CPM_LOCAL_PACKAGES_ONLY
               CPM_SOURCE_CACHE CPM_DOWNLOAD_P4CFixture CPM_DOWNLOAD_absl CPM_DOWNLOAD_Z3)
  unset(ENV{${option}})
endforeach()

function(configure build)
  # Reuse the CPM script from the test setup so the workflow can run offline.
  file(COPY "${CPM_SCRIPT}" DESTINATION "${cache}/cpm")
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -S "${CMAKE_CURRENT_LIST_DIR}/${WORKFLOW}" -B "${root}/${build}"
      "-DCPM_SOURCE_CACHE:PATH=${cache}" "-DCMAKE_PREFIX_PATH=${PREFIX}" ${ARGN}
    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE errors)
  if(NOT result EQUAL 0)
    message(FATAL_ERROR "${WORKFLOW}/${build} failed:\n${output}\n${errors}")
  endif()
endfunction()

if(WORKFLOW STREQUAL "package-maintainer")
  configure(system -DCPM_LOCAL_PACKAGES_ONLY=ON -DFETCHCONTENT_FULLY_DISCONNECTED=ON)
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
elseif(WORKFLOW STREQUAL "downstream-project")
  configure(parent -DCPM_DOWNLOAD_p4runtime=ON)
  configure(parent -DCPM_DOWNLOAD_p4runtime=OFF)
endif()
