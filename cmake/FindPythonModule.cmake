# SPDX-FileCopyrightText: 2017 Barefoot Networks, Inc.
#
# SPDX-License-Identifier: Apache-2.0

function(find_python_module module)
  string(TOUPPER ${module} module_upper)
  if(ARGC GREATER 1 AND ARGV1 STREQUAL "REQUIRED")
    set(${module}_FIND_REQUIRED TRUE)
  endif()
  # Check on every configure: a cached result goes stale when PYTHON_EXECUTABLE
  # changes. A module's location is usually a directory, but for binary modules
  # it's a .so file.
  execute_process(COMMAND "${PYTHON_EXECUTABLE}" "-c"
    "import re, ${module}; print(re.compile('/__init__.py.*').sub('',${module}.__file__))"
    RESULT_VARIABLE _${module}_status
    OUTPUT_VARIABLE _${module}_location
    ERROR_QUIET OUTPUT_STRIP_TRAILING_WHITESPACE)
  if(NOT _${module}_status)
    set(PY_${module_upper} ${_${module}_location} CACHE STRING
      "Location of Python module ${module}" FORCE)
  else()
    unset(PY_${module_upper} CACHE)
  endif()
  find_package_handle_standard_args(PY_${module} DEFAULT_MSG PY_${module_upper})
endfunction(find_python_module)
