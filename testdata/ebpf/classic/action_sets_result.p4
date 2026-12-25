/*
 * SPDX-FileCopyrightText: 2013 Barefoot Networks, Inc.
 * Copyright 2013-present Barefoot Networks, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <ebpf_model.p4>
#include <core.p4>

#include "ebpf_headers.p4"

struct Headers_t
{
    Ethernet_h ethernet;
    IPv4_h     ipv4;
}

parser prs(packet_in p, out Headers_t headers)
{
    state start
    {
        p.extract(headers.ethernet);
        transition select(headers.ethernet.etherType)
        {
            16w0x800 : ip;
            default : reject;
        }
    }

    state ip
    {
        p.extract(headers.ipv4);
        transition accept;
    }
}

// The generated C also declares a pointer called value for the table lookup.
control pipe(inout Headers_t headers, out bool value)
{
    action Drop() { value = false; }

    table test {
        key = { headers.ipv4.srcAddr : exact; }
        actions = { Drop; NoAction; }
        implementation = hash_table(1024);
        const default_action = NoAction;
    }

    apply {
        value = true;
        test.apply();
    }
}

ebpfFilter(prs(), pipe()) main;
