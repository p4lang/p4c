/*
 * SPDX-FileCopyrightText: 2026 Anant Kumar
 *
 * SPDX-License-Identifier: Apache-2.0
 */

struct S<T> {
    T t;
}

header H<T> {
    T t;
}

package Inner<T>(S<T> s, H<T>[2] st);
package Top<A, B>(Inner<A> i, S<B> s, B b);

// The type arguments are inferred.
Top(Inner({ 8w1 }, { { 8w2 }, { 8w3 } }), { true }, false) main;
