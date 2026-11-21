/*
 * SPDX-FileCopyrightText: 2026 anant
 *
 * SPDX-License-Identifier: Apache-2.0
 */

control C();
package P(C c);
control MyC()() { apply {} }
P(MyC.MyC()) main;
