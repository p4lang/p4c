# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
#
# SPDX-License-Identifier: Apache-2.0

macro(p4c_obtain_multiprecision)
  set(P4C_MULTIPRECISION_VERSION "1.90.0")
  # On CMake 3.30.3+, CPM's DOWNLOAD_ONLY ignores disconnected mode.
  # Neither Boost package has an include/CMakeLists.txt, so pointing
  # FetchContent there skips both projects while honoring offline builds.
  if(FETCHCONTENT_FULLY_DISCONNECTED AND CMAKE_VERSION VERSION_GREATER_EQUAL 3.30.3)
    set(_boost_source_args SOURCE_SUBDIR include)
  else()
    set(_boost_source_args DOWNLOAD_ONLY YES)
  endif()
  p4c_find_package(
    NAME multiprecision
    LEGACY_OPTION P4C_USE_PREINSTALLED_MULTIPRECISION
    URL https://github.com/boostorg/multiprecision/archive/refs/tags/boost-${P4C_MULTIPRECISION_VERSION}.tar.gz
    URL_HASH SHA256=b28a20f95712e596b3eb8aa4ae2264363016a609a63ebc3d84ee8cb49831de67
    FIND_PACKAGE_ARGUMENTS MODULE
    ${_boost_source_args}
  )
  # Usage requirements for the P4C libraries whose headers use big_int.
  add_library(p4c_multiprecision INTERFACE)
  if(multiprecision_SOURCE_DIR)
    # Standalone Multiprecision still needs Boost.Config from the same release.
    # FORCE keeps this header-only source dependency out of installed-package discovery.
    CPMAddPackage(
      NAME boost_config
      URL https://github.com/boostorg/config/archive/refs/tags/boost-${P4C_MULTIPRECISION_VERSION}.tar.gz
      URL_HASH SHA256=1390bd79fbf270e40cfe5ac6b899f4a9c4e47139b6e17b4c1f7f78822adaa9fc
      ${_boost_source_args}
      FORCE YES
    )
    set(P4C_MULTIPRECISION_INCLUDE_DIR ${multiprecision_SOURCE_DIR}/include)
    set(P4C_BOOST_CONFIG_INCLUDE_DIR ${boost_config_SOURCE_DIR}/include)
    set(P4C_MULTIPRECISION_STANDALONE ON)
    # An unpacked FetchContent override need not match the archive URL.
    if(FETCHCONTENT_SOURCE_DIR_MULTIPRECISION)
      set(multiprecision_VERSION unknown)
    else()
      CPMGetPackageVersion(multiprecision multiprecision_VERSION)
    endif()
    add_compile_definitions(BOOST_MP_STANDALONE)
    target_compile_definitions(p4c_multiprecision INTERFACE BOOST_MP_STANDALONE)
  else()
    # Older installed releases need their matching Boost dependencies and do
    # not support BOOST_MP_STANDALONE. Reload the paths found by the find module.
    find_package(multiprecision REQUIRED)
    set(P4C_MULTIPRECISION_STANDALONE OFF)
  endif()
  unset(_boost_source_args)
  p4c_record_dependency(NAME multiprecision VERSION "${multiprecision_VERSION}"
    SOURCE_DIR "${multiprecision_SOURCE_DIR}")
  include_directories(SYSTEM ${P4C_MULTIPRECISION_INCLUDE_DIR} ${P4C_BOOST_CONFIG_INCLUDE_DIR})
  target_include_directories(p4c_multiprecision SYSTEM INTERFACE
    ${P4C_MULTIPRECISION_INCLUDE_DIR} ${P4C_BOOST_CONFIG_INCLUDE_DIR})
  message(STATUS "Done with setting up Multiprecision for P4C.")
endmacro()
