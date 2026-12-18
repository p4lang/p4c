# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
# SPDX-License-Identifier: Apache-2.0

# The BMv2 compiler, p4test, and P4Testgen share these entry points.
set(BMV2_V1MODEL_INPUTS
  "${CMAKE_CURRENT_LIST_DIR}/*.p4"
  "${CMAKE_CURRENT_LIST_DIR}/dash/*.p4"
  "${CMAKE_CURRENT_LIST_DIR}/fabric_*/fabric.p4"
  "${CMAKE_CURRENT_LIST_DIR}/omec/*.p4"
  "${CMAKE_CURRENT_LIST_DIR}/pins/*.p4")
