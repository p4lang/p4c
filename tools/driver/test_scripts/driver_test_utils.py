# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
# SPDX-License-Identifier: Apache-2.0

import os
import stat
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch


class DriverTestCase(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.tmpdir = Path(tmp.name).resolve()
        self.addCleanup(os.chdir, os.getcwd())
        environment = patch.dict(os.environ)
        environment.start()
        self.addCleanup(environment.stop)

    def write(self, directory: str, name: str, executable: bool = True) -> Path:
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
