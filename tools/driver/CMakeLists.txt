# SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
# Copyright 2013-present Barefoot Networks, Inc.
#
# SPDX-License-Identifier: Apache-2.0

set (P4C_DRIVER_PATH "${P4C_BINARY_DIR}/${P4C_DRIVER_NAME}")
set (P4C_DRIVER_BIN ".")
configure_file (p4c.in "${P4C_DRIVER_PATH}" @ONLY)
execute_process (COMMAND chmod a+x "${P4C_DRIVER_PATH}")

file (GLOB P4C_DRIVER_SRCS CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" "p4c_src/*.py")

set (P4C_TARGET_CFGS)
if (ENABLE_BMV2)
  list (APPEND P4C_TARGET_CFGS p4c_src/p4c.bmv2.cfg)
endif()
if (ENABLE_EBPF)
  list (APPEND P4C_TARGET_CFGS p4c_src/p4c.ebpf.cfg)
endif()
if (ENABLE_DPDK)
  list (APPEND P4C_TARGET_CFGS p4c_src/p4c.dpdk.cfg)
endif()

# Keep the launcher next to its importable package in both layouts. A
# relative link in bin also works with DESTDIR and relocated installations.
set (P4C_DRIVER_BIN "../../${P4C_RUNTIME_OUTPUT_DIRECTORY}")
configure_file (p4c.in "${CMAKE_CURRENT_BINARY_DIR}/installed/${P4C_DRIVER_NAME}" @ONLY)
file (CREATE_LINK "../${P4C_ARTIFACTS_OUTPUT_DIRECTORY}/${P4C_DRIVER_NAME}"
      "${CMAKE_CURRENT_BINARY_DIR}/${P4C_DRIVER_NAME}" SYMBOLIC)
install (PROGRAMS "${CMAKE_CURRENT_BINARY_DIR}/installed/${P4C_DRIVER_NAME}"
         DESTINATION ${P4C_ARTIFACTS_OUTPUT_DIRECTORY})
install (FILES "${CMAKE_CURRENT_BINARY_DIR}/${P4C_DRIVER_NAME}"
         DESTINATION ${P4C_RUNTIME_OUTPUT_DIRECTORY})
install (FILES ${P4C_DRIVER_SRCS} ${P4C_TARGET_CFGS}
         DESTINATION ${P4C_ARTIFACTS_OUTPUT_DIRECTORY}/p4c_src)

set (P4C_DRIVER_DST)
foreach (src IN LISTS P4C_DRIVER_SRCS P4C_TARGET_CFGS)
  set (dst "${P4C_BINARY_DIR}/${src}")
  add_custom_command (OUTPUT "${dst}"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${P4C_BINARY_DIR}/p4c_src"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/${src}" "${dst}"
    DEPENDS "${src}"
    VERBATIM)
  list (APPEND P4C_DRIVER_DST "${dst}")
endforeach ()
add_custom_target (p4c_driver ALL DEPENDS ${P4C_DRIVER_DST})

add_test(NAME driver_inputs_test_1 COMMAND ${P4C_SOURCE_DIR}/tools/driver/test_scripts/driver_inputs_test_1 ${P4C_DRIVER_PATH})
add_test(NAME driver_inputs_test_2 COMMAND ${P4C_SOURCE_DIR}/tools/driver/test_scripts/driver_inputs_test_2 ${P4C_DRIVER_PATH})
add_test(NAME driver_inputs_test_3 COMMAND ${P4C_SOURCE_DIR}/tools/driver/test_scripts/driver_inputs_test_3 ${P4C_DRIVER_PATH})
add_test(NAME driver_inputs_test_4 COMMAND ${P4C_SOURCE_DIR}/tools/driver/test_scripts/driver_inputs_test_4 ${P4C_DRIVER_PATH})
add_test(NAME driver_quoting_test COMMAND ${P4C_SOURCE_DIR}/tools/driver/test_scripts/driver_quoting_test ${P4C_DRIVER_PATH})

function (add_driver_test name module)
  add_test (NAME ${name}
    COMMAND "${PYTHON_EXECUTABLE}" -m unittest "test_scripts.${module}"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
endfunction ()

add_driver_test(driver_find_bin_test driver_find_bin_test)
add_driver_test(driver_config_warning_modifiers_test config_warning_modifiers_test)
add_driver_test(driver_command_path_test driver_command_path_test)
add_driver_test(driver_entry_point_test driver_entry_point_test)

add_test (NAME driver_launcher_test COMMAND "${P4C_DRIVER_PATH}" --version
          WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
set_tests_properties (driver_launcher_test PROPERTIES PASS_REGULAR_EXPRESSION "p4c ${P4C_SEM_VERSION_STRING}")
