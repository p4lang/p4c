#!/usr/bin/env python
# SPDX-FileCopyrightText: 2026 Anant Kumar
# SPDX-License-Identifier: GPL-2.0-only
# Reason-GPL: import-scapy

"""Packet tests for the P4 port of the NAT64 translator from xdp-project/bpf-examples.

The expected packets follow nat64_handle_v6() and nat64_handle_v4() in nat64_kern.c. Scapy
computes their checksums from scratch, which checks the incremental updates in the program.
"""

import ipaddress

from common import *
from scapy.layers.inet import ICMP, IP, TCP, UDP, IPOption_NOP
from scapy.layers.inet6 import (
    ICMPv6DestUnreach,
    ICMPv6EchoReply,
    ICMPv6EchoRequest,
    IPv6,
    IPv6ExtHdrFragment,
)
from scapy.layers.l2 import Ether
from scapy.packet import Raw

PREFIX = "64:ff9b::"
CLIENT6, CLIENT4 = "fc00:1::10", "10.0.1.10"
SERVER4 = "198.51.100.7"
SERVER6 = PREFIX + SERVER4

CLIENT_MAC, SERVER_MAC = "02:00:00:00:00:01", "02:00:00:00:00:02"
ROUTER_MAC = "02:00:00:00:00:fe"
T = "ingress_"


def hi(addr, plen=None):
    """The first 96 bits of an IPv6 address, as a key or action parameter."""
    value = "0x" + ipaddress.IPv6Address(addr).packed[:12].hex()
    return value if plen is None else "{}/{}".format(value, plen)


def lo(addr):
    """The last 32 bits of an IPv6 address."""
    return str(int.from_bytes(ipaddress.IPv6Address(addr).packed[12:], "big"))


def v6(l4, src=CLIENT6, dst=SERVER6, size=40, hlim=33, **ip):
    return (
        Ether(dst=ROUTER_MAC, src=CLIENT_MAC)
        / IPv6(src=src, dst=dst, tc=0x28, hlim=hlim, **ip)
        / l4
        / Raw(b"x" * size)
    )


def v4(l4, src=SERVER4, dst=CLIENT4, size=40, ttl=33, **ip):
    return (
        Ether(dst=ROUTER_MAC, src=SERVER_MAC)
        / IP(src=src, dst=dst, tos=0x28, ttl=ttl, id=77, **ip)
        / l4
        / Raw(b"x" * size)
    )


def to_v4(l4, size=40, flags=0):
    return (
        Ether(dst=SERVER_MAC, src=ROUTER_MAC)
        / IP(src=CLIENT4, dst=SERVER4, tos=0x28, ttl=32, flags=flags)
        / l4
        / Raw(b"x" * size)
    )


def to_v6(l4, size=40):
    return (
        Ether(dst=CLIENT_MAC, src=ROUTER_MAC)
        / IPv6(src=SERVER6, dst=CLIENT6, tc=0x28, fl=0, hlim=32)
        / l4
        / Raw(b"x" * size)
    )


class Nat64Test(P4EbpfTest):
    """PORT0 faces the IPv6 clients and PORT1 the IPv4 servers.

    All cases share one test, so that the pipeline is loaded only once.
    """

    p4_file_path = "../psa/examples/nat64.p4"
    p4info_reference_file_path = "../psa/examples/nat64.p4info.txtpb"

    def setUp(self):
        super().setUp()
        self.table_add(T + "nat64_v6_prefix", key=[hi(PREFIX)], action=1)
        self.table_add(T + "nat64_allowed_src", key=[hi("fc00::", 8)], action=1)
        self.table_add(
            T + "nat64_v6_to_v4", key=[hi(CLIENT6), lo(CLIENT6)], action=1, data=[CLIENT4]
        )
        self.table_add(T + "nat64_v4_pool", key=["10.0.1.0/24"], action=1, data=[hi(PREFIX)])
        self.table_add(
            T + "nat64_v4_to_v6", key=[CLIENT4], action=1, data=[hi(CLIENT6), lo(CLIENT6)]
        )
        self.table_add(
            T + "ipv4_forward",
            key=["198.51.100.0/24"],
            action=1,
            data=[DP_PORTS[1], ROUTER_MAC, SERVER_MAC],
        )
        self.table_add(
            T + "ipv6_forward",
            key=[hi("fc00::", 8)],
            action=1,
            data=[DP_PORTS[0], ROUTER_MAC, CLIENT_MAC],
        )
        self.add_entries_for_drops()

    def add_entries_for_drops(self):
        """A mapping and routes that let each dropped packet through if its check is missing."""
        self.table_add(
            T + "nat64_v6_to_v4",
            key=[hi("2001:db8::1"), lo("2001:db8::1")],
            action=1,
            data=["10.0.1.12"],
        )
        routes = [
            ("ipv6_forward", hi(PREFIX, 96), 1, SERVER_MAC),
            ("ipv4_forward", "10.0.1.0/24", 0, CLIENT_MAC),
            ("ipv4_forward", "0.0.0.0/32", 1, SERVER_MAC),
            ("ipv4_forward", "127.0.0.0/8", 1, SERVER_MAC),
            ("ipv4_forward", "224.0.0.0/4", 1, SERVER_MAC),
        ]
        for table, key, port, mac in routes:
            self.table_add(T + table, key=[key], action=1, data=[DP_PORTS[port], ROUTER_MAC, mac])

    def send(self, pkt, port, out_port):
        """Send pkt and return what comes out on out_port, or None."""
        self.dataplane.flush()
        testutils.send_packet(self, port, pkt)
        r = testutils.dp_poll(self, port_number=out_port, timeout=1)
        return Ether(r.packet) if isinstance(r, self.dataplane.PollSuccess) else None

    def assert_translated(self, pkt, port, out_port, expected):
        out = self.send(pkt, port, out_port)
        self.assertIsNotNone(out, "the packet was not translated")
        if IP in expected and IP in out:
            # A random identification, as in the C version, for packets sent without DF.
            expected[IP].id = out[IP].id
        expected = Ether(bytes(expected))
        self.assertEqual(bytes(out), bytes(expected), "\n" + out.show2(dump=True))
        testutils.verify_no_other_packets(self)

    def assert_dropped(self, pkt, port):
        self.dataplane.flush()
        testutils.send_packet(self, port, pkt)
        testutils.verify_no_other_packets(self)

    def runTest(self):
        self.check_v6_to_v4()
        self.check_dont_fragment()
        self.check_v4_to_v6()
        self.check_udp_checksum_ffff()
        self.check_untranslatable()
        self.check_lengths()
        self.check_ttl()
        self.check_forwarding()

    def check_v6_to_v4(self):
        for l4 in (
            TCP(sport=40000, dport=443, flags="S", seq=1000),
            UDP(sport=40000, dport=53),
        ):
            self.assert_translated(v6(l4), PORT0, PORT1, to_v4(l4))
        pkt = v6(ICMPv6EchoRequest(id=7, seq=1))
        self.assert_translated(pkt, PORT0, PORT1, to_v4(ICMP(type=8, id=7, seq=1)))
        pkt = v6(ICMPv6EchoReply(id=7, seq=2))
        self.assert_translated(pkt, PORT0, PORT1, to_v4(ICMP(type=0, id=7, seq=2)))

    def check_dont_fragment(self):
        """IPv4 packets of up to 1260 bytes are sent without DF (RFC 7915, 5.1).

        Larger packets keep DF and, as in the C version, get no identification.
        """
        l4 = UDP(sport=40000, dport=53)
        # 1260 bytes: no DF and a random identification.
        self.assert_translated(v6(l4, size=1232), PORT0, PORT1, to_v4(l4, size=1232))
        outs = [self.send(v6(l4), PORT0, PORT1) for _ in range(4)]
        self.assertNotIn(None, outs, "a packet was not translated")
        self.assertGreater(len({out[IP].id for out in outs}), 1, "the identification is not random")
        # 1261 bytes: DF.
        expected = to_v4(l4, size=1233, flags="DF")
        expected[IP].id = 0
        out = self.send(v6(l4, size=1233), PORT0, PORT1)
        self.assertIsNotNone(out, "the packet was not translated")
        self.assertEqual(bytes(out), bytes(Ether(bytes(expected))))

    def check_v4_to_v6(self):
        l4 = TCP(sport=443, dport=40000, flags="SA", seq=2000, ack=1001)
        # DF is ignored, as in the C version.
        self.assert_translated(v4(l4, flags="DF"), PORT1, PORT0, to_v6(l4))
        l4 = UDP(sport=53, dport=40000)
        self.assert_translated(v4(l4), PORT1, PORT0, to_v6(l4))
        pkt = v4(ICMP(type=0, id=7, seq=1))
        self.assert_translated(pkt, PORT1, PORT0, to_v6(ICMPv6EchoReply(id=7, seq=1)))
        pkt = v4(ICMP(type=8, id=7, seq=2))
        self.assert_translated(pkt, PORT1, PORT0, to_v6(ICMPv6EchoRequest(id=7, seq=2)))

    def check_udp_checksum_ffff(self):
        """A UDP checksum that comes out as zero is sent as 0xffff, because zero means none."""
        for to, port, out_port, back in ((v6, PORT0, PORT1, to_v4), (v4, PORT1, PORT0, to_v6)):
            l4 = UDP(sport=0, dport=53)
            # Move the checksum of the translated packet into the source port.
            l4.sport = Ether(bytes(back(l4)))[UDP].chksum
            expected = back(l4)
            self.assertEqual(Ether(bytes(expected))[UDP].chksum, 0xFFFF)
            self.assert_translated(to(l4), port, out_port, expected)

    def check_untranslatable(self):
        """Traffic to the NAT64 prefix or the IPv4 pool that cannot be translated is dropped."""
        tcp = TCP(sport=40000, dport=443)
        # The source has a mapping but is not in the allowed prefixes.
        self.assert_dropped(v6(tcp, src="2001:db8::1"), PORT0)
        # The source is allowed but has no mapping.
        self.assert_dropped(v6(tcp, src="fc00:1::11"), PORT0)
        # Unspecified, loopback and multicast IPv4 destinations.
        self.assert_dropped(v6(tcp, dst=PREFIX + "0.0.0.0"), PORT0)
        self.assert_dropped(v6(tcp, dst=PREFIX + "127.0.0.1"), PORT0)
        self.assert_dropped(v6(tcp, dst=PREFIX + "224.0.0.1"), PORT0)
        # ICMPv6 errors and extension headers are not translated.
        self.assert_dropped(v6(ICMPv6DestUnreach()), PORT0)
        self.assert_dropped(v6(IPv6ExtHdrFragment() / tcp), PORT0)
        # No mapping for the IPv4 pool address.
        self.assert_dropped(v4(tcp, dst="10.0.1.11"), PORT1)
        # ICMP errors are not translated.
        self.assert_dropped(v4(ICMP(type=3, code=1)), PORT1)
        # IPv4 fragments, packets with the reserved flag and packets with IP options. The
        # parser does not extract the L4 header of non-first fragments.
        self.assert_dropped(v4(tcp, flags="MF"), PORT1)
        self.assert_dropped(v4(tcp, frag=1), PORT1)
        self.assert_dropped(v4(tcp, flags="evil"), PORT1)
        self.assert_dropped(v4(tcp, options=[IPOption_NOP()] * 4), PORT1)
        # IPv6 needs a UDP checksum, which IPv4 can leave out.
        udp = UDP(sport=53, dport=40000, chksum=0)
        self.assert_dropped(v4(udp), PORT1)
        self.assert_dropped(v6(udp), PORT0)

    def check_lengths(self):
        """Packets whose headers do not fit in the lengths they declare are dropped."""
        tcp, udp, echo = TCP(dport=443), UDP(dport=53), ICMPv6EchoRequest()
        # An IPv4 total length or header length shorter than the header, and a wrong version.
        self.assert_dropped(v4(tcp, len=19), PORT1)
        self.assert_dropped(v4(tcp, dst="198.51.100.9", ihl=4), PORT0)
        self.assert_dropped(v4(tcp, version=6), PORT1)
        self.assert_dropped(v6(tcp, version=4), PORT0)
        # No room for the L4 header.
        for l4, size in ((tcp, 20), (udp, 8), (ICMP(), 8)):
            self.assert_dropped(v4(l4, len=20 + size - 1), PORT1)
        for l4, size in ((tcp, 20), (udp, 8), (echo, 8)):
            self.assert_dropped(v6(l4, plen=size - 1), PORT0)
        # An IP length that is longer than the packet, by one byte and by the maximum.
        for length in (81, 65535):
            self.assert_dropped(v4(tcp, len=length), PORT1)
            self.assert_dropped(v4(tcp, dst="198.51.100.9", len=length), PORT0)
        for length in (61, 65515, 65535):
            self.assert_dropped(v6(tcp, plen=length), PORT0)
            self.assert_dropped(v6(tcp, dst="fc00:2::1", plen=length), PORT1)
        # A wrong IPv4 header checksum.
        self.assert_dropped(v4(tcp, chksum=0x1234), PORT1)
        self.assert_dropped(v4(tcp, dst="198.51.100.9", chksum=0x1234), PORT0)
        # TCP and UDP lengths that are too short or longer than the IP payload (60 and 48 bytes).
        for l4 in (TCP(dataofs=4), UDP(len=7), UDP(len=49)):
            self.assert_dropped(v4(l4), PORT1)
            self.assert_dropped(v6(l4), PORT0)
        self.assert_dropped(v4(TCP(dataofs=11), size=20), PORT1)
        self.assert_dropped(v6(TCP(dataofs=11), size=20), PORT0)
        # The packet ends inside the TCP header, which is a parser error.
        self.assert_dropped(Ether(bytes(v6(tcp))[: 14 + 40 + 19]), PORT0)
        self.assert_dropped(Ether(bytes(v6(tcp, dst="fc00:2::1"))[: 14 + 40 + 19]), PORT1)
        # Padding after the IP payload is allowed.
        pkt = bytes(v4(ICMP(type=0, id=7, seq=1), size=0)) + bytes(18)
        expected = bytes(to_v6(ICMPv6EchoReply(id=7, seq=1), size=0)) + bytes(18)
        self.assert_translated(Ether(pkt), PORT1, PORT0, Ether(expected))
        # The shortest packets that are translated.
        l4 = TCP(sport=40000, dport=443)
        self.assert_translated(v6(l4, size=0), PORT0, PORT1, to_v4(l4, size=0))
        l4 = TCP(sport=443, dport=40000, options=[("NOP", None)] * 40)
        self.assert_translated(v4(l4, size=0), PORT1, PORT0, to_v6(l4, size=0))

    def check_ttl(self):
        """Packets that arrive with a TTL or hop limit of 0 or 1 are dropped."""
        tcp = TCP(sport=40000, dport=443)
        for ttl in (0, 1):
            self.assert_dropped(v6(tcp, hlim=ttl), PORT0)
            self.assert_dropped(v4(tcp, ttl=ttl), PORT1)
            self.assert_dropped(v6(tcp, dst="fc00:2::1", hlim=ttl), PORT1)
            self.assert_dropped(v4(tcp, dst="198.51.100.9", ttl=ttl), PORT0)
        expected = to_v4(tcp)
        expected[IP].ttl = 1
        self.assert_translated(v6(tcp, hlim=2), PORT0, PORT1, expected)
        expected = to_v6(tcp)
        expected[IPv6].hlim = 1
        self.assert_translated(v4(tcp, ttl=2), PORT1, PORT0, expected)

    def check_forwarding(self):
        """Traffic outside the NAT64 prefix and the IPv4 pool is routed, with new MAC addresses."""
        tcp = TCP(sport=40000, dport=443)
        pkt = v6(tcp, src="2001:db8::1", dst="fc00:2::1")
        expected = pkt.copy()
        expected[Ether].src, expected[Ether].dst = ROUTER_MAC, CLIENT_MAC
        expected[IPv6].hlim -= 1
        testutils.send_packet(self, PORT1, pkt)
        testutils.verify_packet(self, expected, PORT0)
        testutils.verify_no_other_packets(self)

        # A zero UDP checksum, IP options and fragments only matter for translation.
        udp = UDP(sport=40000, dport=53, chksum=0)
        options = [IPOption_NOP()] * 4
        for l4, ip in ((tcp, {}), (udp, {}), (tcp, {"options": options}), (tcp, {"flags": "MF"})):
            pkt = v4(l4, src="192.0.2.1", dst="198.51.100.9", **ip)
            expected = pkt.copy()
            expected[Ether].src, expected[Ether].dst = ROUTER_MAC, SERVER_MAC
            expected[IP].ttl -= 1
            testutils.send_packet(self, PORT0, pkt)
            testutils.verify_packet(self, expected, PORT1)
            testutils.verify_no_other_packets(self)
