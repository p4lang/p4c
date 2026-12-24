# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
#
# SPDX-License-Identifier: Apache-2.0

function(p4c_record_abseil_version)
  if(absl_SOURCE_DIR)
    # Abseil's CMake project version omits the LTS patch level.
    set(version "")
    file(STRINGS "${absl_SOURCE_DIR}/absl/base/config.h" lts_version
      REGEX "^#define ABSL_LTS_RELEASE_VERSION [0-9]+")
    file(STRINGS "${absl_SOURCE_DIR}/absl/base/config.h" lts_patch
      REGEX "^#define ABSL_LTS_RELEASE_PATCH_LEVEL [0-9]+")
    if(lts_version AND lts_patch)
      string(REGEX MATCH "[0-9]+" release "${lts_version}")
      string(REGEX MATCH "[0-9]+" patch "${lts_patch}")
      set(version "${release}.${patch}")
    endif()
  else()
    CPMGetPackageVersion(absl version)
  endif()
  p4c_record_dependency(NAME absl VERSION "${version}" SOURCE_DIR "${absl_SOURCE_DIR}")
endfunction()

macro(p4c_obtain_abseil)
  set(P4C_ABSEIL_VERSION "20240722.1")
  if(ENABLE_ABSEIL_STATIC)
    set(SAVED_CMAKE_FIND_LIBRARY_SUFFIXES ${CMAKE_FIND_LIBRARY_SUFFIXES})
    set(CMAKE_FIND_LIBRARY_SUFFIXES .a)
  endif()

  p4c_find_package(
    NAME absl
    LEGACY_OPTION P4C_USE_PREINSTALLED_ABSEIL
    LEGACY_SOURCE FETCHCONTENT_SOURCE_DIR_ABSEIL
    URL https://github.com/abseil/abseil-cpp/releases/download/${P4C_ABSEIL_VERSION}/abseil-cpp-${P4C_ABSEIL_VERSION}.tar.gz
    URL_HASH SHA256=40cee67604060a7c8794d931538cb55f4d444073e556980c88b6c49bb9b19bb7
    FIND_PACKAGE_ARGUMENTS CONFIG
    EXCLUDE_FROM_ALL YES
    SYSTEM YES
    OPTIONS
      # Abseil's sources cannot be combined into unity translation units.
      "CMAKE_UNITY_BUILD OFF"
      # Reuse P4C's GoogleTest targets if Abseil needs them.
      "ABSL_USE_EXTERNAL_GOOGLETEST ON"
      "ABSL_FIND_GOOGLETEST OFF"
      "ABSL_BUILD_TESTING OFF"
      "ABSL_ENABLE_INSTALL OFF"
      "ABSL_USE_SYSTEM_INCLUDES ON"
      # Keep Abseil's C++ standard consistent with the code that includes its headers.
      "ABSL_PROPAGATE_CXX_STD ON"
  )
  if(ENABLE_ABSEIL_STATIC)
    set(CMAKE_FIND_LIBRARY_SUFFIXES ${SAVED_CMAKE_FIND_LIBRARY_SUFFIXES})
  endif()

  p4c_record_abseil_version()

  if(absl_ADDED)
    # SYSTEM suppresses warnings when P4C includes Abseil headers. Suppress
    # warnings in Abseil's own compilation separately, only for targets we added.
    get_all_targets(ABSL_BUILD_TARGETS ${absl_SOURCE_DIR})
    foreach(target ${ABSL_BUILD_TARGETS})
      get_target_property(target_type ${target} TYPE)
      if(target MATCHES "absl_.*" AND NOT target_type STREQUAL "INTERFACE_LIBRARY")
        target_compile_options(${target} PRIVATE "-Wno-error" "-w")
      endif()
    endforeach()
  endif()
  message(STATUS "Done with setting up Abseil for P4C.")
endmacro()
