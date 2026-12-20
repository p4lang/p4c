# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
#
# SPDX-License-Identifier: Apache-2.0

# P4C builds pinned dependency sources by default. An existing CMake setting
# or CPM_DOWNLOAD_ALL environment variable can override this default.
if(DEFINED ENV{CPM_DOWNLOAD_ALL})
  set(P4C_CPM_DOWNLOAD_DEFAULT "$ENV{CPM_DOWNLOAD_ALL}")
else()
  set(P4C_CPM_DOWNLOAD_DEFAULT ON)
endif()
option(CPM_DOWNLOAD_ALL "Build CPM dependencies from source by default" ${P4C_CPM_DOWNLOAD_DEFAULT})
unset(P4C_CPM_DOWNLOAD_DEFAULT)

# Reuse CPM when a parent project has already loaded it.
if(NOT COMMAND CPMAddPackage)
  # CPM's include guard may still point to a copy downloaded by an earlier configure.
  unset(CPM_DIRECTORY CACHE)
  # Unmodified release: https://github.com/cpm-cmake/CPM.cmake/releases/download/v0.42.0/CPM.cmake
  include("${CMAKE_CURRENT_LIST_DIR}/third_party/CPM.cmake")
endif()

# Keep changes to CPM's selection options local to this dependency.
function(p4c_find_package)
  cmake_parse_arguments(arg "" "NAME;FIND_PACKAGE_ARGUMENTS;LEGACY_OPTION;LEGACY_SOURCE" "" ${ARGN})
  set(name "${arg_NAME}")
  set(required ${CPM_LOCAL_PACKAGES_ONLY})
  if(arg_LEGACY_OPTION AND DEFINED "${arg_LEGACY_OPTION}")
    # USE_PREINSTALLED and CPM_DOWNLOAD have opposite meanings. Legacy ON
    # requires the installed package unless the user supplied a CPM override.
    if(${arg_LEGACY_OPTION})
      set(download OFF)
    else()
      set(download ON)
    endif()
    if(NOT "${name}" IN_LIST CPM_PACKAGES)
      message(DEPRECATION
        "${arg_LEGACY_OPTION} is deprecated; use -DCPM_DOWNLOAD_${name}=${download}. "
        "OFF prefers installed packages with source fallback. "
        "Set CPM_LOCAL_PACKAGES_ONLY=ON to require installed libraries. See docs/CPM.md.")
    endif()
    if(NOT DEFINED CPM_DOWNLOAD_${name} AND NOT DEFINED ENV{CPM_DOWNLOAD_${name}})
      set(CPM_DOWNLOAD_${name} ${download})
      if(NOT download)
        set(required ON)
      endif()
    endif()
  endif()

  # Older offline builds used FetchContent names that differ from the package names.
  if(arg_LEGACY_SOURCE AND NOT CPM_${name}_SOURCE AND NOT "${${arg_LEGACY_SOURCE}}" STREQUAL "")
    set(CPM_${name}_SOURCE "${${arg_LEGACY_SOURCE}}")
  endif()

  # Before CMake 3.19, disconnected FetchContent ignores the SOURCE_DIR that
  # CPM declares. Set its override locally so the checkout can change on reconfigure.
  if(CMAKE_VERSION VERSION_LESS 3.19 AND FETCHCONTENT_FULLY_DISCONNECTED AND CPM_${name}_SOURCE)
    string(TOUPPER "${name}" upper_name)
    set(FETCHCONTENT_SOURCE_DIR_${upper_name} "" CACHE PATH "Local sources for ${name}")
    set(FETCHCONTENT_SOURCE_DIR_${upper_name} "${CPM_${name}_SOURCE}")
  endif()

  set(${name}_ADDED NO)
  set(${name}_SOURCE_DIR "")
  set(${name}_BINARY_DIR "")
  if("${name}" IN_LIST CPM_PACKAGES OR CPM_${name}_SOURCE)
    # A parent's package or an explicit checkout takes priority over discovery.
    CPMAddPackage(NAME ${name} ${arg_UNPARSED_ARGUMENTS})
    if(NOT ${name}_ADDED)
      # On reconfigure CPM can return cached paths even when the parent switched
      # to an installed package. FetchContent tracks only the current configure.
      FetchContent_GetProperties(${name} POPULATED populated)
      if(NOT populated)
        set(${name}_SOURCE_DIR "")
        set(${name}_BINARY_DIR "")
      endif()
    endif()
  else()
    # CPMAddPackage infers a version from archive URLs. Use CPMFindPackage's
    # initial lookup instead: only an explicit VERSION constrains installed
    # packages. For example, Abseil's package version omits the LTS patch.
    if(CPM_USE_LOCAL_PACKAGES OR required)
      set(CPM_DOWNLOAD_${name} OFF)
    endif()
    if(required)
      string(APPEND arg_FIND_PACKAGE_ARGUMENTS " REQUIRED")
    endif()
    CPMFindPackage(NAME ${name} ${arg_UNPARSED_ARGUMENTS}
      FIND_PACKAGE_ARGUMENTS "${arg_FIND_PACKAGE_ARGUMENTS}")
  endif()
  if(${name}_SOURCE_DIR AND NOT IS_DIRECTORY "${${name}_SOURCE_DIR}")
    message(FATAL_ERROR
      "CPM did not populate ${name}: ${${name}_SOURCE_DIR}. "
      "If FETCHCONTENT_FULLY_DISCONNECTED is ON, turn it OFF for the initial fetch, "
      "or set CPM_${name}_SOURCE to an existing checkout.")
  endif()
  foreach(field ADDED SOURCE_DIR BINARY_DIR)
    set(${name}_${field} "${${name}_${field}}" PARENT_SCOPE)
  endforeach()
endfunction()
