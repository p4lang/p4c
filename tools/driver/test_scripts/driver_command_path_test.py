#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
# SPDX-License-Identifier: Apache-2.0

import contextlib
import io
import os
import unittest

from p4c_src.driver import BackendDriver
from test_scripts.driver_test_utils import DriverTestCase


class TestCommandPathResolution(DriverTestCase):
    def setUp(self):
        super().setUp()
        self.driver = BackendDriver("fake", "fake")
        # The guard under test runs before the command is spawned, so a dry run
        # exercises it without depending on an interpreter being present.
        self.driver._dry_run = True
        os.chdir(self.tmpdir)

    def enable(self, cmd: str) -> None:
        self.driver.add_command("compiler", cmd)
        self.driver.enable_commands(["compiler"])

    def run_driver(self) -> int:
        with contextlib.redirect_stdout(io.StringIO()):
            return self.driver.run()

    def test_relative_path_with_directory(self):
        self.write("bin", "p4c-fake")

        self.enable("./bin/p4c-fake")
        self.assertEqual(self.run_driver(), 0)

    def test_relative_path_in_current_directory(self):
        self.write(".", "p4c-fake")

        self.enable("./p4c-fake")
        self.assertEqual(self.run_driver(), 0)

    def test_relative_path_without_leading_dot(self):
        self.write("build", "p4c-fake")

        self.enable("build/p4c-fake")
        self.assertEqual(self.run_driver(), 0)

    def test_absolute_path(self):
        tool = self.write(".", "p4c-fake")

        self.enable(str(tool))
        self.assertEqual(self.run_driver(), 0)

    def test_bare_name_not_on_path_is_rejected(self):
        self.set_path("empty")

        self.enable("p4c-does-not-exist")
        with self.assertRaises(SystemExit) as caught:
            self.run_driver()
        self.assertEqual(caught.exception.code, 1)


if __name__ == "__main__":
    unittest.main()
