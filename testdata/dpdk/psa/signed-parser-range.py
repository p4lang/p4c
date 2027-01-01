# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
#
# SPDX-License-Identifier: Apache-2.0

import base_test as bt
from ptf import testutils


class SignedParserRangeTest(bt.P4RuntimeTest):
    def setUp(self):
        super().setUp()
        assert self.updateConfig()

    def runTest(self):
        for code, result in (
            (0xFB, 0xFB),
            (0xFC, 1),
            (0xFD, 1),
            (0xFE, 1),
            (0xFF, 2),
            (0x00, 0x00),
            (0x02, 3),
            (0x03, 3),
            (0x04, 0x04),
        ):
            packet = bytes(12) + b"\x08\x00" + bytes([code]) + bytes(497)
            testutils.send_packet(self, 0, packet)
            expected = bytes(12) + b"\x00\xff" + bytes([result]) + bytes(497)
            testutils.verify_packet(self, expected, 1)
            testutils.verify_no_other_packets(self)
