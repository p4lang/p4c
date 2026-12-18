/*
 * SPDX-FileCopyrightText: 2026 anant
 *
 * SPDX-License-Identifier: Apache-2.0
 */

struct S<T> {
    tuple<T, T> t;
}

const S<bit<32>> x = { a = ... };
