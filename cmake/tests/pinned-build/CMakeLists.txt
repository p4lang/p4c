# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
#
# SPDX-License-Identifier: Apache-2.0

# A developer builds from pinned sources even when a system package exists.
# After the developer changes the cache location, a second build must reuse
# the cached sources offline. The dependency's options apply only to that dependency.

cmake_minimum_required(VERSION 3.16.3)
project(PinnedBuild NONE)
list(PREPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/../..")
include(P4CDependencies)
include(CPM)

# Make an installed package available to catch accidental host discovery.
set(P4CFixture_DIR "${CMAKE_CURRENT_BINARY_DIR}/installed")
file(WRITE "${P4CFixture_DIR}/P4CFixtureConfig.cmake"
  "message(FATAL_ERROR \"The pinned build used the host package\")\n")
set(BUILD_SHARED_LIBS ON)
p4c_find_package(NAME P4CFixture URL "${ARCHIVE}" URL_HASH SHA256=${HASH}
  OPTIONS "BUILD_SHARED_LIBS OFF")
get_target_property(shared P4CFixture shared)
string(FIND "${P4CFixture_SOURCE_DIR}" "${CPM_SOURCE_CACHE}/" cache_prefix)
if(shared OR NOT BUILD_SHARED_LIBS OR NOT cache_prefix EQUAL 0)
  message(FATAL_ERROR "Expected cached sources with private build options: ${P4CFixture_SOURCE_DIR}")
endif()
