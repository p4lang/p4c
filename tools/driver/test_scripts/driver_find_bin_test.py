#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
# SPDX-License-Identifier: Apache-2.0

import os
import stat
import sys
import tempfile
import unittest
from pathlib import Path

# Add driver source directory to PYTHONPATH
sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from p4c_src.util import find_bin  # noqa: E402


class TestFindBin(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.tmpdir = Path(self.tmp.name)
        self.saved_path = os.environ.get("PATH")

    def tearDown(self):
        if self.saved_path is None:
            os.environ.pop("PATH", None)
        else:
            os.environ["PATH"] = self.saved_path
        self.tmp.cleanup()

    def write(self, directory: str, name: str, executable: bool) -> Path:
        target_dir = self.tmpdir / directory
        target_dir.mkdir(parents=True, exist_ok=True)
        target = target_dir / name
        target.write_text("#!/bin/sh\nexit 0\n")
        if executable:
            target.chmod(target.stat().st_mode | stat.S_IXUSR | stat.S_IXGRP | stat.S_IXOTH)
        else:
            target.chmod(stat.S_IRUSR | stat.S_IWUSR)
        return target

    def set_path(self, *directories: str) -> None:
        os.environ["PATH"] = os.pathsep.join(str(self.tmpdir / d) for d in directories)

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
