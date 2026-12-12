/*
 * SPDX-FileCopyrightText: 2026 The P4 Language Consortium & Devansh Singh
 * SPDX-License-Identifier: Apache-2.0
 */
#include <core.p4>
bit<4> f(in bit<8> x) { return x[6+:4]; }
