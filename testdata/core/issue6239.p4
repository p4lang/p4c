/*
 * SPDX-FileCopyrightText: 2026 Pantherun Technologies
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// Check that the enclosing @noWarn is parsed before checking for suppression
// of the unknown annotation on the parameter.
@noWarn("unused")
extern Example {
    Example(@unknown_annotation("value") bit<8> value);
}
