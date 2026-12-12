/*
 * SPDX-FileCopyrightText: 2026 anant
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>

typedef bit<16> EthT;

enum EthT EthTypes {
    IPv4 = 2048,
    RARP = 32821
};

header Ethernet {
    EthTypes type;
}

struct Headers {}

parser prs(packet_in p, out Headers h)() {
    Ethernet e;
    state start {
        transition select(e.type) {
            (EthTypes.ARP): accept;
        }
    }
}
