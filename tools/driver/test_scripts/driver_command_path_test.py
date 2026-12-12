#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
# SPDX-License-Identifier: Apache-2.0

import contextlib
import io
import os
import stat
import sys
import tempfile
import unittest
from pathlib import Path

# Add driver source directory to PYTHONPATH
sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from p4c_src.driver import BackendDriver  # noqa: E402


def make_executable(path: Path) -> None:
    path.write_text("#!/bin/sh\nexit 0\n")
    path.chmod(path.stat().st_mode | stat.S_IXUSR | stat.S_IXGRP | stat.S_IXOTH)


class TestCommandPathResolution(unittest.TestCase):
    def setUp(self):
        self.driver = BackendDriver("fake", "fake")
        # The guard under test runs before the command is spawned, so a dry run
        # exercises it without depending on an interpreter being present.
        self.driver._dry_run = True
        self.tmp = tempfile.TemporaryDirectory()
        self.tmpdir = Path(self.tmp.name)
        self.cwd = os.getcwd()
        self.path = os.environ["PATH"]

    def tearDown(self):
        os.chdir(self.cwd)
        os.environ["PATH"] = self.path
        self.tmp.cleanup()

    def enable(self, cmd: str) -> None:
        self.driver.add_command("compiler", cmd)
        self.driver.enable_commands(["compiler"])

    def run_driver(self) -> int:
        with contextlib.redirect_stdout(io.StringIO()):
            return self.driver.run()

    def test_relative_path_with_directory(self):
        tool_dir = self.tmpdir / "bin"
        tool_dir.mkdir()
        make_executable(tool_dir / "p4c-fake")
        os.chdir(self.tmpdir)

        self.enable("./bin/p4c-fake")
        self.assertEqual(self.run_driver(), 0)

    def test_relative_path_in_current_directory(self):
        make_executable(self.tmpdir / "p4c-fake")
        os.chdir(self.tmpdir)

        self.enable("./p4c-fake")
        self.assertEqual(self.run_driver(), 0)

    def test_relative_path_without_leading_dot(self):
        tool_dir = self.tmpdir / "build"
        tool_dir.mkdir()
        make_executable(tool_dir / "p4c-fake")
        os.chdir(self.tmpdir)

        self.enable("build/p4c-fake")
        self.assertEqual(self.run_driver(), 0)

    def test_absolute_path(self):
        tool = self.tmpdir / "p4c-fake"
        make_executable(tool)
        os.chdir(self.tmpdir)

        self.enable(str(tool))
        self.assertEqual(self.run_driver(), 0)

    def test_bare_name_not_on_path_is_rejected(self):
        os.chdir(self.tmpdir)
        os.environ["PATH"] = str(self.tmpdir / "empty")

        self.enable("p4c-does-not-exist")
        with self.assertRaises(SystemExit) as caught:
            self.run_driver()
        self.assertEqual(caught.exception.code, 1)


if __name__ == "__main__":
    unittest.main()
