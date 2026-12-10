/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

extern void f<T>(in T x);
extern T id<T>(in T x);

control c()() {
    apply {
        f(id({#}));
    }
}
