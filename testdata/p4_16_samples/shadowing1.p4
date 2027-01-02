/*
 * Copyright 2026 Andy Fingerhut
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <core.p4>
#include <v1model.p4>

header ethernet_t {
    bit<48> dstAddr;
    bit<48> srcAddr;
    bit<16> etherType;
}

struct headers_t {
    ethernet_t eth;
}

struct metadata_t {
}

const bit<8> i = 5;        // define i1

bit<8> foofunc(in bit<8> i,   // define i2 (shadows i1, p4c warns)
               out bit<8> out1,
               out bit<8> out2,
               out bit<8> out3,
               out bit<8> out4)
{
    bit<8> tmp = i;        // uses i2
    bit<8> i = i + 1;      // define i3 (shadows i2, p4c warns), uses i2 on RHS
    {
        out1 = tmp;        // here only to ensure that i2 value affects final output
        out2 = i;          // uses i3
        {
            bit<8> i = i + 2; // define i4 (shadows i3, p4c warns), uses i3 on RHS
            out3 = i;      // uses i4, here only to ensure that i4 value affects final output
        }
        out4 = i;          // uses i3
    }
    return i;              // uses i3
}

parser fooparser(inout bit<8> i,   // define i10 (shadows i1, p4c warns)
                 out bit<8> out1,
                 out bit<8> out2,
                 out bit<8> out3,
                 out bit<8> out4)
{
    bit<8> tmp = i;           // uses i10
    bit<8> i = i + 4;         // define i11 (shadows i10, p4c warns), uses i10 on RHS
    state start {
        out1 = tmp;           // here only to ensure that i10 value affects final output
        out2 = i;             // uses i11
        {
            bit<8> i = i + 8; // define i12 (shadows i11, p4c warns), uses i11 on RHS
            out3 = i;         // uses i12, here only to ensure that i12 value affects final output
        }
        out4 = i;             // uses i11, here only to ensure that i11 value affects final output
        transition accept;
    }
}

parser parserImpl(packet_in packet,
                  out headers_t hdr,
                  inout metadata_t meta,
                  inout standard_metadata_t stdmeta)
{
    bit<8> i;                // define i20 (shadows i1, p4c warns)
    bit<8> out1;
    bit<8> out2;
    bit<8> out3;
    bit<8> out4;
    state start {
        packet.extract(hdr.eth);
        i = hdr.eth.srcAddr[15:8];              // assigns to i20
        fooparser.apply(i, out1, out2, out3, out4);     // uses i20
        log_msg("i={} out1={} out2={} out3={} out4={}",
            {i, out1, out2, out3, out4});               // uses i20
        transition accept;
    }
}

control fooctrl(inout bit<8> i, // define i30 (shadows i1, p4c warns)
                out bit<8> out1,
                out bit<8> out2,
                out bit<8> out3,
                out bit<8> out4)
{
    bit<8> tmp = i;            // uses i30
    bit<8> i = i + 16;         // define i31 (shadows i30, p4c warns), uses i30 on RHS
    apply {
        out1 = tmp;            // here only to ensure that i30 value affects final output
        out2 = i;              // uses i31
        {
            bit<8> i = i + 32; // define i32 (shadows i31, p4c warns), uses i31 on RHS
            out3 = i;          // uses i32, here only to ensure that i32 value affects final output
        }
        out4 = i;              // uses i31, here only to ensure that i31 value affects final output
    }
}

control ingressImpl(inout headers_t hdr,
                    inout metadata_t meta,
                    inout standard_metadata_t stdmeta)
{
    bit<8> tmp1 = i;      // ensure that global i1 is used somewhere
    bit<8> i;             // define i41 (shadows i1, p4c warns)
    bit<8> out1;
    bit<8> out2;
    bit<8> out3;
    bit<8> out4;
    bit<8> out5;
    apply {
        i = hdr.eth.srcAddr[7:0];                  // assigns to i41
        fooctrl.apply(i, out1, out2, out3, out4);        // uses i41
        log_msg("i={} out1={} out2={} out3={} out4={}",
            {i, out1, out2, out3, out4});                // uses i41
        out5 = foofunc(i, out1, out2, out3, out4);       // uses i41
        log_msg("i={} out1={} out2={} out3={} out4={} out5={} tmp1={}",
            {i, out1, out2, out3, out4, out5, tmp1});    // uses i41
    }
}

control egressImpl(inout headers_t hdr,
                   inout metadata_t meta,
                   inout standard_metadata_t stdmeta)
{ apply { } }

control deparserImpl(packet_out packet, in headers_t hdr)
{ apply { } }

control verifyChecksum(inout headers_t hdr, inout metadata_t meta)
{ apply { } }

control updateChecksum(inout headers_t hdr, inout metadata_t meta)
{ apply { } }

V1Switch(parserImpl(),
         verifyChecksum(),
         ingressImpl(),
         egressImpl(),
         updateChecksum(),
         deparserImpl()) main;
