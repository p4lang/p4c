#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
# SPDX-License-Identifier: Apache-2.0

import unittest

from p4c_src.util import find_bin
from test_scripts.driver_test_utils import DriverTestCase


class TestFindBin(DriverTestCase):
    def test_executable_is_found(self):
        expected = self.write("bin", "p4c-fake", executable=True)
        self.set_path("bin")
        self.assertEqual(find_bin("p4c-fake"), expected)

    def test_non_executable_is_not_found(self):
        self.write("bin", "p4c-fake", executable=False)
        self.set_path("bin")
        self.assertIsNone(find_bin("p4c-fake"))

    def test_non_executable_does_not_shadow_executable(self):
        self.write("first", "p4c-fake", executable=False)
        expected = self.write("second", "p4c-fake", executable=True)
        self.set_path("first", "second")
        self.assertEqual(find_bin("p4c-fake"), expected)

    def test_subdirectory_of_a_path_entry_is_not_searched(self):
        # exec does not look inside the directories on PATH, so neither do we
        self.write("bin/nested", "p4c-fake", executable=True)
        self.set_path("bin")
        self.assertIsNone(find_bin("p4c-fake"))

    def test_missing_name_is_not_found(self):
        self.set_path("bin")
        self.assertIsNone(find_bin("p4c-does-not-exist"))


if __name__ == "__main__":
    unittest.main()
