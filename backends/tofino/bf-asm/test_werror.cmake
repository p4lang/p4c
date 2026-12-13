# SPDX-FileCopyrightText: 2026 Abhishek Agarwal
#
# SPDX-License-Identifier: Apache-2.0

# -Werror must be accepted quietly, and any other -W option reported as unknown.
execute_process(COMMAND "${BFAS}" -Werror /dev/null OUTPUT_VARIABLE output ERROR_VARIABLE output)
if(output MATCHES "Unknown warning option")
  message(FATAL_ERROR "bfas rejected -Werror: ${output}")
endif()
execute_process(COMMAND "${BFAS}" -Wnonsense /dev/null OUTPUT_VARIABLE output ERROR_VARIABLE output)
if(NOT output MATCHES "Unknown warning option -Wnonsense")
  message(FATAL_ERROR "bfas accepted -Wnonsense: ${output}")
endif()
