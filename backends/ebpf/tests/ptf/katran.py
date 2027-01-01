#!/usr/bin/env python
# SPDX-FileCopyrightText: 2026 Subham Shah
# SPDX-License-Identifier: GPL-2.0-only
# Reason-GPL: import-scapy

"""Packet tests for the P4 port of Katran.

The expected packets follow katran/lib/bpf: create_v4_hdr, create_v6_hdr, encap_v4, encap_v6,
get_packet_hash and lookup_vip.
"""

from common import *
from scapy.layers.inet import ICMP, IP, TCP, UDP, IPOption_NOP
from scapy.layers.inet6 import IPv6, IPv6ExtHdrFragment
from scapy.layers.l2 import Ether

VIP4, VIP6, SRC4, SRC6 = "10.200.1.1", "fc00:1::1", "172.16.7.7", "fc00:2::7"
REALS4 = ["10.0.0.1", "10.0.0.2"]
REALS6 = ["fc00::1", "fc00::2"]
T = "ingress_table_forward_encap_"
VIP_TABLE = "ingress_table_vip_vip_"
PROTO = {TCP: 6, UDP: 17}
ANY_PORT = 0
ETH = Ether(dst="02:00:00:00:00:01", src="02:00:00:00:00:02")


class KatranTest(P4EbpfTest):
    p4_file_path = "../psa/examples/katran.p4"
    p4info_reference_file_path = "../psa/examples/katran.p4info.txtpb"

    def add_vip(self, version, addr, port, proto, vip_num):
        self.table_add(
            VIP_TABLE + version, key=[addr, port, PROTO[proto]], action=1, data=[vip_num]
        )

    def add_reals(self, table, selector, reals, src, vip_num=1):
        gid = self.action_selector_create_empty_group(T + selector)
        for real in reals:
            ref = self.action_selector_add_action(T + selector, action=1, data=[real, src])
            self.action_selector_add_member_to_group(T + selector, gid, ref)
        self.table_add(T + table, key=[vip_num], references=["group {}".format(gid)])

    def setUp(self):
        super().setUp()
        for proto in (TCP, UDP):
            self.add_vip("v4", VIP4, 443, proto, vip_num=1)
            self.add_vip("v6", VIP6, 443, proto, vip_num=1)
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
    """With VIPs for their exact ports, flows that differ only in the port are spread too."""

    def runTest(self):
        for i in range(24):
            self.add_vip("v4", VIP4, 8000 + i, TCP, vip_num=1)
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


class VipSelectsServers(KatranTest):
    """Each VIP has its own servers. A VIP is an address, a port and a protocol."""

    def runTest(self):
        pools = ((TCP, 2, "10.0.0.3", "fc00::3"), (UDP, 3, "10.0.0.4", "fc00::4"))
        for proto, vip_num, real4, real6 in pools:
            self.add_vip("v4", VIP4, 80, proto, vip_num)
            self.add_vip("v6", VIP6, 80, proto, vip_num)
            self.add_reals("table_fwd_encap_v4", "as1", [real4], SRC4, vip_num)
            self.add_reals("table_fwd_encap_v6", "as2", [real6], SRC6, vip_num)
        for sport in range(5000, 5008):
            for proto, _, real4, real6 in pools:
                self.assertEqual(self.balanced(v4(proto, sport=sport, dport=80))[IP].dst, real4)
                self.assertEqual(self.balanced(v6(proto, sport=sport, dport=80))[IPv6].dst, real6)
            self.assertIn(self.balanced(v4(sport=sport))[IP].dst, REALS4)
            self.assertIn(self.balanced(v6(sport=sport))[IPv6].dst, REALS6)


class AnyPortVip(KatranTest):
    """A VIP can accept all ports. A VIP with the exact port goes first, as in lookup_vip. Like
    Katran, the flow then has no destination port, so a client keeps its server on every port."""

    def runTest(self):
        self.add_vip("v4", VIP4, ANY_PORT, TCP, vip_num=2)
        self.add_vip("v6", VIP6, ANY_PORT, UDP, vip_num=2)
        self.add_reals("table_fwd_encap_v4", "as1", ["10.0.0.3", "10.0.0.4"], SRC4, vip_num=2)
        self.add_reals("table_fwd_encap_v6", "as2", ["fc00::3", "fc00::4"], SRC6, vip_num=2)
        for make, layer, outer_len, proto, reals in (
            (v4, IP, 20, TCP, {"10.0.0.3", "10.0.0.4"}),
            (v6, IPv6, 40, UDP, {"fc00::3", "fc00::4"}),
        ):
            seen = set()
            for sport in range(5000, 5024):
                servers = set()
                for dport in (1, 80, 8000, 8004, 65535):
                    pkt = Ether(bytes(make(proto, sport=sport, dport=dport)))
                    o = self.balanced(pkt)[layer]
                    self.assertEqual(
                        bytes(o)[outer_len:], bytes(pkt[layer]), "the inner packet changed"
                    )
                    servers.add(o.dst)
                self.assertEqual(
                    len(servers), 1, "sport {} changed servers: {}".format(sport, servers)
                )
                seen |= servers
            self.assertEqual(seen, reals)
        self.assertIn(self.balanced(v4(dport=443))[IP].dst, REALS4)


class BrokenPacketsAreDropped(KatranTest):
    """Like Katran, the program drops IP fragments, IPv4 packets with options and packets that do
    not parse, before anything else. With a forwarding rule for the VIPs, any packet that is not
    dropped comes out of PORT1."""

    def runTest(self):
        table = "ingress_table_ingress_table_fwd"
        # Keys: outer IPv6 destination, outer IPv4 destination, outer IPv4?, outer IPv6?, IP in IP?
        ones = ":".join(["ffff"] * 8)
        for key in (["::^::", VIP4 + "^0xffffffff", 1, 0, 0], [VIP6 + "^" + ones, "0^0", 0, 1, 0]):
            self.table_add(table, key=key, action=1, data=[DP_PORTS[1]], priority=1)
        # DF alone does not make a fragment.
        df = v4()
        df[IP].flags = "DF"
        for pkt in (v4(), v6(), df):
            pkt = Ether(bytes(pkt))
            testutils.send_packet(self, PORT0, pkt)
            testutils.verify_packet(self, pkt, PORT1)

        options, mf, df_mf, offset = v4(), v4(), v4(), v4()
        options[IP].options = [IPOption_NOP()] * 4
        mf[IP].flags = "MF"
        df_mf[IP].flags = "DF+MF"
        offset[IP].frag = 185
        fragment6 = ETH / IPv6(src="fc00:9::9", dst=VIP6) / IPv6ExtHdrFragment() / TCP(dport=443)
        broken = {
            "IPv4 options": options,
            "IPv4 MF": mf,
            "IPv4 DF and MF": df_mf,
            "IPv4 fragment offset": offset,
            "IPv6 fragment header": fragment6 / ("x" * 40),
            "short TCP header in IPv4": Ether(bytes(v4())[:44]),
            "short TCP header in IPv6": Ether(bytes(v6())[:64]),
        }
        leaked = []
        for name, pkt in broken.items():
            self.dataplane.flush()
            testutils.send_packet(self, PORT0, Ether(bytes(pkt)))
            if isinstance(testutils.dp_poll(self, timeout=1), self.dataplane.PollSuccess):
                leaked.append(name)
        self.assertEqual(leaked, [], "these packets were not dropped")


class OtherTrafficGoesToKernel(KatranTest):
    """Packets that are not for a VIP reach the kernel, which answers them here."""

    def setUp(self):
        # Without cpumap, XDP puts the parsed headers in front of the packet, and they do not fit.
        if self.is_xdp_test() and self.xdp2tc_mode() != "cpumap":
            self.skipTest("the headers are too large for this xdp2tc mode")
        super().setUp()
        self.configure_eth0("add")

    def tearDown(self):
        # The other tests use the same interface.
        self.configure_eth0("del")
        super().tearDown()

    def configure_eth0(self, op):
        for cmd in (
            "ip neigh {} 192.168.9.9 lladdr {} dev eth0".format(op, ETH.src),
            "ip route {} 192.168.9.0/24 dev eth0".format(op),
            "ip addr {} {}/32 dev eth0".format(op, VIP4),
            "ip addr {} 10.200.1.2/32 dev eth0".format(op),
        ):
            self.exec_ns_cmd(cmd, "Cannot configure eth0")

    def send(self, pkt):
        pkt[Ether].dst = "00:00:00:00:00:01"  # MAC of eth0
        return super().send(pkt)

    def runTest(self):
        # The address of the VIP with another port or protocol, and an address that is not a VIP
        other_port, other_addr = v4(dport=444), v4()
        other_addr[IP].dst = "10.200.1.2"
        for pkt in (other_port, other_addr):
            out = self.send(pkt)
            self.assertIsNotNone(out, "the kernel did not answer")
            self.assertEqual(out[IP].src, pkt[IP].dst)
            self.assertEqual(out[TCP].flags, "RA", "expected a reset from the kernel")
        ping = ETH / IP(src="192.168.9.9", dst=VIP4) / ICMP() / ("x" * 40)
        out = self.send(ping)
        self.assertIsNotNone(out, "the kernel did not answer the ping")
        self.assertEqual((out[IP].src, out[ICMP].type), (VIP4, 0))
        # The VIP itself is still balanced.
        self.assertIn(self.balanced(v4())[IP].dst, REALS4)
        # A VIP without servers drops its packets, as in Katran: the kernel answered this one above.
        self.add_vip("v4", VIP4, 444, TCP, vip_num=2)
        self.assertIsNone(self.send(other_port), "a packet to a VIP without servers was answered")
