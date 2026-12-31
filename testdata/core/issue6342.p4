/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// Annotations whose names start with "pragma" are ordinary annotations.

@pragmatic const bit<8> a = 1;

@pragmatic
const bit<8> b = 2;

@pragma_1("x") const bit<8> c = 3;

@pragma2[k="v"] const bit<8> d = 4;

// `@pragma` itself still extends to the end of the line.
@pragma name "e"
const bit<8> e = 5;
