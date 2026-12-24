# SPDX-FileCopyrightText: 2023 The P4 Language Consortium
#
# SPDX-License-Identifier: Apache-2.0

macro(p4c_obtain_protobuf)
  set(P4C_PROTOBUF_VERSION 25.3)
  if(DEFINED ENABLE_PROTOBUF_STATIC)
    message(DEPRECATION "ENABLE_PROTOBUF_STATIC no longer selects the library type. "
      "Use Protobuf_DIR to select a static or shared installation. Source builds are static.")
  endif()
  if(APPLE)
    # Homebrew uses different installation prefixes on Intel and Apple Silicon.
    set(P4C_PROTOBUF_PATHS PATHS /usr/local/opt/protobuf /opt/homebrew/opt/protobuf)
  endif()
  string(JOIN " " P4C_PROTOBUF_FIND_ARGUMENTS CONFIG ${P4C_PROTOBUF_PATHS})
  p4c_find_package(
    NAME Protobuf
    LEGACY_OPTION P4C_USE_PREINSTALLED_PROTOBUF
    URL https://github.com/protocolbuffers/protobuf/releases/download/v${P4C_PROTOBUF_VERSION}/protobuf-${P4C_PROTOBUF_VERSION}.tar.gz
    URL_HASH SHA256=d19643d265b978383352b3143f04c0641eea75a75235c111cc01a1350173180e
    FIND_PACKAGE_ARGUMENTS "${P4C_PROTOBUF_FIND_ARGUMENTS}"
    EXCLUDE_FROM_ALL YES
    SYSTEM YES
    OPTIONS
      # Protobuf's sources cannot be combined into unity translation units.
      "CMAKE_UNITY_BUILD OFF"
      "CMAKE_POSITION_INDEPENDENT_CODE ON"
      "protobuf_BUILD_TESTS OFF"
      "protobuf_BUILD_PROTOC_BINARIES ON"
      # Build a static library to avoid loading a different installed Protobuf at runtime.
      "protobuf_BUILD_SHARED_LIBS OFF"
      "protobuf_INSTALL OFF"
      # Reuse the Abseil targets that P4C has already selected.
      "protobuf_ABSL_PROVIDER package"
      "utf8_range_ENABLE_INSTALL OFF"
  )

  # SYSTEM covers headers used by P4C, not Protobuf's own compilation.
  # Adjust warnings only for targets added here, preserving a parent's settings.
  if(Protobuf_ADDED)
    foreach(target libprotobuf-lite libprotobuf libprotoc)
      target_compile_options(${target} PRIVATE "-Wno-error" "-w")
    endforeach()
  endif()

  if(Protobuf_SOURCE_DIR)
    get_directory_property(protobuf_version DIRECTORY "${Protobuf_SOURCE_DIR}" DEFINITION protobuf_VERSION)
    # Test scripts are written at configure time, before generator expressions
    # such as $<TARGET_FILE:protoc> can be evaluated. Give them a concrete path.
    set(Protobuf_PROTOC_EXECUTABLE ${Protobuf_BINARY_DIR}/protoc)
    include(${Protobuf_SOURCE_DIR}/cmake/protobuf-generate.cmake)
    set(Protobuf_INCLUDE_DIRS ${Protobuf_SOURCE_DIR}/src)
  else()
    # Reload helpers from the installation CPM selected. A versioned lookup
    # could select a different installation after its targets already exist.
    find_package(Protobuf REQUIRED CONFIG ${P4C_PROTOBUF_PATHS})
    string(REGEX MATCH "^[0-9]+" expected_major "${P4C_PROTOBUF_VERSION}")
    if(NOT Protobuf_VERSION_MAJOR EQUAL expected_major OR Protobuf_VERSION VERSION_LESS P4C_PROTOBUF_VERSION)
      message(WARNING "Found Protobuf ${Protobuf_VERSION}; P4C normally uses ${P4C_PROTOBUF_VERSION}. "
        "You may experience compatibility problems.")
    endif()
    find_program(Protobuf_PROTOC_EXECUTABLE protoc)
    set(protobuf_version "${Protobuf_VERSION}")
  endif()
  p4c_record_dependency(NAME protobuf VERSION "${protobuf_version}" SOURCE_DIR "${Protobuf_SOURCE_DIR}")
  message(STATUS "Done with setting up Protobuf for P4C.")
endmacro()
