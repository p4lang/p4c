#!/usr/bin/env python
# SPDX-FileCopyrightText: 2026 Subham Shah
# SPDX-License-Identifier: GPL-2.0-only
# Reason-GPL: import-scapy

"""Packet tests for the P4 port of Katran.

The expected packets follow katran/lib/bpf: create_v4_hdr, create_v6_hdr, encap_v4, encap_v6
and get_packet_hash.
"""

from common import *
from scapy.layers.inet import IP, TCP, UDP
from scapy.layers.inet6 import IPv6
from scapy.layers.l2 import Ether

VIP4, VIP6, SRC4, SRC6 = "10.200.1.1", "fc00:1::1", "172.16.7.7", "fc00:2::7"
REALS4 = ["10.0.0.1", "10.0.0.2"]
REALS6 = ["fc00::1", "fc00::2"]
T = "ingress_table_forward_encap_"
ETH = Ether(dst="02:00:00:00:00:01", src="02:00:00:00:00:02")


class KatranTest(P4EbpfTest):
    p4_file_path = "../psa/examples/katran.p4"
    p4info_reference_file_path = "../psa/examples/katran.p4info.txtpb"

    def add_reals(self, table, selector, reals, src):
        gid = self.action_selector_create_empty_group(T + selector)
        for real in reals:
            ref = self.action_selector_add_action(T + selector, action=1, data=[real, src])
            self.action_selector_add_member_to_group(T + selector, gid, ref)
        self.table_add(T + table, key=[1], references=["group {}".format(gid)])

    def setUp(self):
        super().setUp()
        self.add_reals("table_fwd_encap_v4", "as1", REALS4, SRC4)
        self.add_reals("table_fwd_encap_v6", "as2", REALS6, SRC6)

    def send(self, pkt):
        """Send to the VIP and return what comes back on the same port, or None."""
        self.dataplane.flush()
        testutils.send_packet(self, PORT0, pkt)
        r = testutils.dp_poll(self, port_number=PORT0, timeout=1)
        return Ether(r.packet) if isinstance(r, self.dataplane.PollSuccess) else None

    def balanced(self, pkt):
        out = self.send(pkt)
        self.assertIsNotNone(out, "the packet to the VIP was not sent to a server")
        return out


def v4(proto=TCP, src="192.168.9.9", sport=1234, dport=443, tos=0):
    return (
        ETH
        / IP(src=src, dst=VIP4, tos=tos, ttl=33, id=77)
        / proto(sport=sport, dport=dport)
        / ("x" * 40)
    )


def v6(proto=TCP, src="fc00:9::9", sport=1234, dport=443):
    return ETH / IPv6(src=src, dst=VIP6, hlim=33) / proto(sport=sport, dport=dport) / ("x" * 40)


class Ipv4Encap(KatranTest):
    """IPv4 in IPv4: a new outer header in front of the unmodified packet."""

    def runTest(self):
        for proto in (TCP, UDP):
            pkt = Ether(bytes(v4(proto)))
            out = self.balanced(pkt)
            o = out[IP]
            self.assertIn(o.dst, REALS4)
            got = (o.src, o.version, o.ihl, o.len, o.id, int(o.flags), o.frag, o.ttl, o.proto)
            self.assertEqual(got, (SRC4, 4, 5, len(pkt[IP]) + 20, 0, 0, 0, 64, 4))
            self.assertEqual(bytes(o)[20:], bytes(pkt[IP]), "the inner packet changed")
            fixed = o.copy()
            del fixed.chksum
            self.assertEqual(o.chksum, IP(bytes(fixed)).chksum, "outer IPv4 checksum")


class Ipv6Encap(KatranTest):
    """IPv6 in IPv6."""

    def runTest(self):
        for proto in (TCP, UDP):
            pkt = Ether(bytes(v6(proto)))
            o = self.balanced(pkt)[IPv6]
            self.assertIn(o.dst, REALS6)
            got = (o.src, o.version, o.plen, o.nh, o.hlim)
            self.assertEqual(got, (SRC6, 6, len(pkt[IPv6]), 41, 64))
            self.assertEqual(bytes(o)[40:], bytes(pkt[IPv6]), "the inner packet changed")


class HashUsesClientAddress(KatranTest):
    """Clients that differ only in their address are spread over the servers."""

    def runTest(self):
        seen = {self.balanced(v4(src="192.168.9.{}".format(i)))[IP].dst for i in range(1, 25)}
        self.assertEqual(seen, set(REALS4))
        seen = {self.balanced(v6(src="fc00:9::{}".format(i)))[IPv6].dst for i in range(1, 25)}
        self.assertEqual(seen, set(REALS6))


class HashUsesDestinationPort(KatranTest):
    def runTest(self):
        seen = {self.balanced(v4(dport=8000 + i))[IP].dst for i in range(24)}
        self.assertEqual(seen, set(REALS4))


class FlowStaysOnServer(KatranTest):
    """Packets of one flow reach one server, also if their TOS differs."""

    def runTest(self):
        for sport in range(5000, 5008):
            seen = {self.balanced(v4(sport=sport, tos=t))[IP].dst for t in (0, 0, 0x10, 0x20, 0x48)}
            self.assertEqual(len(seen), 1, "flow with sport {} moved: {}".format(sport, seen))


class ForwardEncapsulated(KatranTest):
    """A packet that is already encapsulated and matches table_fwd is forwarded unchanged."""

    def runTest(self):
        table = "ingress_table_ingress_table_fwd"
        # Keys: outer IPv6 destination, outer IPv4 destination, outer IPv4?, outer IPv6?, IP in IP?
        key = ["::^::", VIP4 + "^0xffffffff", 1, 0, 1]
        self.table_add(table, key=key, action=1, data=[DP_PORTS[1]], priority=1)
        ones = ":".join(["ffff"] * 8)
        key = [VIP6 + "^" + ones, "0^0", 0, 1, 1]
        self.table_add(table, key=key, action=1, data=[DP_PORTS[1]], priority=1)

        for outer, inner in (
            (IP(src=SRC4, dst=VIP4), v4()[IP]),
            (IPv6(src=SRC6, dst=VIP6), v6()[IPv6]),
        ):
            pkt = Ether(bytes(ETH / outer / inner))
            testutils.send_packet(self, PORT0, pkt)
            testutils.verify_packet(self, pkt, PORT1)
            testutils.verify_no_other_packets(self)
