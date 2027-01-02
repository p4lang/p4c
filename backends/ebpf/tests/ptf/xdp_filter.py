#!/usr/bin/env python
# SPDX-FileCopyrightText: 2026 Ishan Raj Singh
# SPDX-License-Identifier: GPL-2.0-only
# Reason-GPL: import-scapy

"""Packet tests for the P4 version of xdp-filter.

The cases follow xdp-filter/tests/test-xdp-filter.sh. A packet that passes the filter goes to the
kernel stack of the switch. The stack routes it to port 1, answers it, or updates its neighbor
table. A packet that is dropped has no effect.
"""

from common import *
from scapy.layers.inet import IP, TCP, UDP, IPOption_NOP
from scapy.layers.inet6 import (
    ICMPv6ND_NA,
    ICMPv6ND_NS,
    ICMPv6NDOptDstLLAddr,
    ICMPv6NDOptSrcLLAddr,
    IPv6,
)
from scapy.layers.l2 import ARP, Dot1Q, Ether

SWITCH_MAC, HOST_MAC = "00:00:00:00:00:01", "02:00:00:00:00:cc"
SWITCH4, HOST4, REMOTE4 = "10.0.0.1", "10.0.0.2", "20.0.0.15"
SWITCH6, HOST6, REMOTE6 = "fc00:1::1", "fc00:1::2", "fc00:2::15"
NEXT_HOP = "02:00:00:00:00:aa"
# Neighbors whose MAC address changes from OLD_MAC to HOST_MAC
NEIGHBOR4, NEIGHBOR6, OLD_MAC = "10.0.0.77", "fc00:1::77", "02:00:00:00:00:01"
# Addresses in a VLAN and in a VLAN inside a provider VLAN
VLAN_SWITCH4, VLAN_HOST4 = "10.0.5.1", "10.0.5.2"
QINQ_SWITCH4, QINQ_HOST4 = "10.0.7.1", "10.0.7.2"
PORT = 10000
VERDICT_ABORTED, VERDICT_DROP, VERDICT_PASS = 0, 1, 2
ETH = Ether(dst=SWITCH_MAC, src=HOST_MAC)


def v4(proto=TCP, dport=PORT, sport=1234, option_words=0):
    ip = IP(src=HOST4, dst=REMOTE4, options=[IPOption_NOP()] * (4 * option_words))
    return ETH / ip / proto(sport=sport, dport=dport) / ("x" * 40)


def fragment():
    """The last fragment of a packet, too short to contain a TCP header"""
    return ETH / IP(src=HOST4, dst=REMOTE4, proto=6, frag=100) / ("x" * 8)


def short_options():
    """A TCP header with a length that exceeds the packet"""
    return ETH / IP(src=HOST4, dst=REMOTE4) / TCP(sport=1234, dport=PORT, dataofs=15) / ("x" * 8)


def v6(proto=TCP, dport=PORT, sport=1234):
    return ETH / IPv6(src=HOST6, dst=REMOTE6) / proto(sport=sport, dport=dport) / ("x" * 40)


def arp(tags=(), src=HOST4, dst=SWITCH4, **fields):
    pkt = Ether(dst="ff:ff:ff:ff:ff:ff", src=HOST_MAC)
    for tpid, vlan in tags:
        pkt.lastlayer().setfieldval("type", tpid)
        pkt = pkt / Dot1Q(vlan=vlan)
    return pkt / ARP(op=1, hwsrc=HOST_MAC, psrc=src, pdst=dst, **fields) / ("\0" * 18)


def arp_vlan():
    return arp([(0x8100, 5)], VLAN_HOST4, VLAN_SWITCH4)


def arp_qinq():
    return arp([(0x88A8, 6), (0x8100, 7)], QINQ_HOST4, QINQ_SWITCH4)


def arp_reply():
    reply = ARP(op=2, hwsrc=HOST_MAC, psrc=NEIGHBOR4, hwdst=SWITCH_MAC, pdst=SWITCH4)
    return ETH / reply / ("\0" * 18)


def nd_advertisement():
    return (
        ETH
        / IPv6(src=HOST6, dst=SWITCH6, hlim=255)
        / ICMPv6ND_NA(R=0, S=1, O=1, tgt=NEIGHBOR6)
        / ICMPv6NDOptDstLLAddr(lladdr=HOST_MAC)
    )


def nd():
    return (
        Ether(dst="33:33:ff:00:00:01", src=HOST_MAC)
        / IPv6(src=HOST6, dst="ff02::1:ff00:1", hlim=255)
        / ICMPv6ND_NS(tgt=SWITCH6)
        / ICMPv6NDOptSrcLLAddr(lladdr=HOST_MAC)
    )


class XdpFilterTest(P4EbpfTest):
    p4_file_path = "../psa/examples/xdp-filter.p4"
    p4info_reference_file_path = "../psa/examples/xdp-filter.p4info.txtpb"
    # True if a packet that matches no rule goes to the kernel stack
    default_pass = True

    def setUp(self):
        super().setUp()
        for cmd in (
            "sysctl -w net.ipv6.conf.all.disable_ipv6=0",
            "sysctl -w net.ipv6.conf.eth0.disable_ipv6=0",
            "sysctl -w net.ipv6.conf.eth1.disable_ipv6=0",
            "sysctl -w net.ipv6.conf.eth0.accept_dad=0",
            "sysctl -w net.ipv6.conf.all.forwarding=1",
            "sysctl -w net.ipv4.neigh.eth0.locktime=0",
            "ip addr replace {}/24 dev eth0".format(SWITCH4),
            "ip addr replace {}/64 dev eth0 nodad".format(SWITCH6),
            "ip route replace {}/32 dev eth1".format(REMOTE4),
            "ip route replace {}/128 dev eth1".format(REMOTE6),
            "ip neigh replace {} lladdr {} dev eth1 nud permanent".format(REMOTE4, NEXT_HOP),
            "ip neigh replace {} lladdr {} dev eth1 nud permanent".format(REMOTE6, NEXT_HOP),
            "ip neigh replace {} lladdr {} dev eth0 nud permanent".format(HOST4, HOST_MAC),
            "ip neigh replace {} lladdr {} dev eth0 nud permanent".format(HOST6, HOST_MAC),
            "ip link add link eth0 name eth0.5 type vlan id 5",
            "ip addr add {}/24 dev eth0.5".format(VLAN_SWITCH4),
            "ip link set dev eth0.5 up",
            "ip link add link eth0 name eth0.6 type vlan proto 802.1ad id 6",
            "ip link set dev eth0.6 up",
            "ip link add link eth0.6 name eth0.6.7 type vlan id 7",
            "ip addr add {}/24 dev eth0.6.7".format(QINQ_SWITCH4),
            "ip link set dev eth0.6.7 up",
        ):
            self.exec_ns_cmd(cmd, "Cannot configure the switch")

    def tearDown(self):
        self.exec_ns_cmd("ip link del dev eth0.6.7")
        self.exec_ns_cmd("ip link del dev eth0.6")
        self.exec_ns_cmd("ip link del dev eth0.5")
        self.exec_ns_cmd("ip addr flush dev eth0")
        self.exec_ns_cmd("ip route flush dev eth1")
        self.exec_ns_cmd("ip -6 route flush dev eth1")
        self.exec_ns_cmd("ip neigh flush all nud permanent")
        self.exec_ns_cmd("sysctl -w net.ipv6.conf.all.disable_ipv6=1")
        super().tearDown()

    def updates_neighbor(self, pkt, address, timeout):
        """Send the packet and return whether the kernel stack learned the MAC address from it."""
        self.exec_ns_cmd(
            "ip neigh replace {} lladdr {} dev eth0 nud stale".format(address, OLD_MAC),
            "Cannot add a neighbor",
        )
        # The stack ignores ARP replies that arrive right after a change of the entry.
        time.sleep(0.1)
        testutils.send_packet(self, PORT0, pkt)
        deadline = time.time() + timeout
        while True:
            _, stdout, _ = self.exec_ns_cmd("ip neigh show {} dev eth0".format(address))
            if HOST_MAC in stdout.decode():
                return True
            if time.time() > deadline:
                return False
            time.sleep(0.05)

    def passes(self, pkt, timeout):
        """Send the packet to port 0 and return whether the kernel stack handled it."""
        pkt = Ether(bytes(pkt))
        if ARP in pkt and pkt[ARP].op == 2:
            return self.updates_neighbor(pkt, NEIGHBOR4, timeout)
        if ICMPv6ND_NA in pkt:
            return self.updates_neighbor(pkt, NEIGHBOR6, timeout)
        if ARP in pkt:

            def done(p):
                return ARP in p and p[ARP].op == 2 and p[ARP].psrc == pkt[ARP].pdst

            port = PORT0
        elif ICMPv6ND_NS in pkt:
            port, done = PORT0, lambda p: IPv6 in p and p[IPv6].src == SWITCH6 and p[IPv6].nh == 58
        else:
            l3 = IP if IP in pkt else IPv6

            def done(p):
                return (
                    p.dst == NEXT_HOP and l3 in p and bytes(p[l3].payload) == bytes(pkt[l3].payload)
                )

            port = PORT1
        self.dataplane.flush()
        testutils.send_packet(self, PORT0, pkt)
        deadline = time.time() + timeout
        while time.time() < deadline:
            r = testutils.dp_poll(self, port_number=port, timeout=timeout)
            if isinstance(r, self.dataplane.PollSuccess) and done(Ether(r.packet)):
                return True
        return False

    def check_passes(self, pkt, expected, message=None):
        # A packet that passes arrives within milliseconds, so a short wait is enough to see that a
        # packet was dropped.
        self.assertEqual(self.passes(pkt, timeout=1 if expected else 0.1), expected, message)

    def check_rule(self, table, key, matching, others=()):
        """The rule must affect only the matching packets, and only while it is installed."""
        table = "ingress_" + table
        self.table_add(table, key=key, action=1)
        for pkt in matching:
            self.check_passes(pkt, not self.default_pass, table + ": a packet that matches")
        for pkt in others:
            self.check_passes(pkt, self.default_pass, table + ": a packet that does not match")
        self.table_verify(
            table, key=key, action=1, counters={table + "_hits": {"packets": len(matching)}}
        )
        self.table_delete(table, key=key)
        for pkt in matching:
            self.check_passes(pkt, self.default_pass, table + ": after the removal of the rule")

    def check_port_rules(self):
        for proto, number, other in ((TCP, 6, UDP), (UDP, 17, TCP)):
            self.check_rule(
                "port_dst",
                [PORT, number],
                [v4(proto), v6(proto)],
                [v4(proto, PORT + 1), v6(proto, PORT + 1), v4(other), v4(proto, 1234, PORT)],
            )
            self.check_rule("port_src", [1234, number], [v4(proto), v6(proto)], [v4(other)])

    def check_ipv4_rules(self):
        self.check_rule("ipv4_dst", [REMOTE4], [v4()], [v6(), arp()])
        self.check_rule("ipv4_src", [HOST4], [v4(), arp()], [v6()])
        # The target of an ARP request counts as a destination, that of a reply as a source.
        self.check_rule("ipv4_dst", [SWITCH4], [arp()], [v4(), arp_reply()])
        self.check_rule("ipv4_src", [SWITCH4], [arp_reply()], [arp()])
        self.check_rule("ipv4_src", [NEIGHBOR4], [arp_reply()], [arp()])

    def check_ipv6_rules(self):
        self.check_rule("ipv6_dst", [REMOTE6], [v6()], [v4(), nd()])
        self.check_rule("ipv6_src", [HOST6], [v6(), nd()], [v4()])
        # The target of a neighbor solicitation counts as a destination, that of an advertisement
        # as a source.
        self.check_rule("ipv6_dst", [SWITCH6], [nd(), nd_advertisement()], [v6()])
        self.check_rule("ipv6_src", [NEIGHBOR6], [nd_advertisement()], [nd()])
        self.check_rule("ipv6_dst", [NEIGHBOR6], [], [nd_advertisement()])

    def check_ethernet_rules(self):
        self.check_rule("eth_dst", [SWITCH_MAC], [v4(), v6()], [arp()])
        self.check_rule("eth_src", [HOST_MAC], [v4(), v6(), arp()])

    def check_vlan_tags(self):
        """The rules apply to the packet behind the VLAN tags."""
        for pkt, src, dst in (
            (arp_vlan(), VLAN_HOST4, VLAN_SWITCH4),
            (arp_qinq(), QINQ_HOST4, QINQ_SWITCH4),
        ):
            self.check_rule("ipv4_src", [src], [pkt], [arp()])
            self.check_rule("ipv4_dst", [dst], [pkt], [arp()])
            self.check_rule("eth_src", [HOST_MAC], [pkt])

    def check_ipv4_options(self):
        """The ports are found behind IPv4 options of every length."""
        packets = [v4(option_words=n) for n in range(11)]
        others = [v4(option_words=n, dport=PORT + 1) for n in (1, 10)]
        self.check_rule("port_dst", [PORT, 6], packets, others)

    def counted(self, verdict):
        entry = self.counter_get("ingress_verdicts", key=[verdict])["entries"][0]["value"]
        return int(entry["packets"], 0), int(entry["bytes"], 0)

    def check_counted(self, verdict, pkt):
        packets, num_bytes = self.counted(verdict)
        self.passes(pkt, timeout=0.1)
        self.assertEqual(self.counted(verdict), (packets + 1, num_bytes + len(pkt)))

    def check_first_match(self):
        """A packet that matches several rules is counted only for the first one."""
        rules = (("eth_src", [HOST_MAC], 1), ("ipv4_dst", [REMOTE4], 0), ("port_dst", [PORT, 6], 0))
        for table, key, _ in rules:
            self.table_add("ingress_" + table, key=key, action=1)
        self.check_counted(VERDICT_DROP if self.default_pass else VERDICT_PASS, v4())
        for table, key, hits in rules:
            table = "ingress_" + table
            self.table_verify(
                table, key=key, action=1, counters={table + "_hits": {"packets": hits}}
            )
            self.table_delete(table, key=key)

    def check_malformed_packets(self):
        """Malformed packets are dropped, unless a rule on an outer header accepts them."""
        self.check_passes(arp(), self.default_pass)
        for pkt in (arp(hwlen=7), fragment(), short_options()):
            self.check_passes(pkt, False)
        self.check_counted(VERDICT_ABORTED, arp(hwlen=7))
        self.table_add("ingress_port_dst", key=[PORT, 6], action=1)
        self.check_passes(short_options(), False)
        self.table_add("ingress_ipv4_src", key=[HOST4], action=1)
        self.check_passes(arp(hwlen=7), False)
        for pkt in (arp(), fragment(), short_options()):
            self.check_passes(pkt, not self.default_pass)

    def runTest(self):
        # One test for all packets, because it takes long to compile and load the filter.
        self.check_port_rules()
        self.check_ipv4_rules()
        self.check_ipv6_rules()
        self.check_ethernet_rules()
        self.check_vlan_tags()
        self.check_ipv4_options()
        self.check_first_match()
        self.check_malformed_packets()


class XdpFilterDenyTest(XdpFilterTest):
    p4c_additional_args = "-DFILT_MODE_DENY"
    default_pass = False
