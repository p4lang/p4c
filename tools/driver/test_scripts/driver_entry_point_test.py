# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
# SPDX-License-Identifier: Apache-2.0

import os
import sys
from pathlib import Path
from unittest.mock import patch

from p4c_src.main import cli
from test_scripts.driver_test_utils import DriverTestCase


# On Python 3.10, patch("p4c_src.main.main") follows the package's re-exported main function.
@patch.object(sys.modules["p4c_src.main"], "main")
class TestDriverEntryPoint(DriverTestCase):
    def test_console_script(self, run):
        launcher = self.write("bin", "p4c")
        os.chdir(self.tmpdir)
        with patch.object(sys, "argv", [str(launcher), "--help"]):
            cli()

        run.assert_called_once_with()
        self.assertEqual(os.environ["P4C_BUILD_TYPE"], "INSTALLED")
        self.assertEqual(Path(os.environ["P4C_BIN_DIR"]), launcher.parent)
        self.assertEqual(
            Path(os.environ["P4C_16_INCLUDE_PATH"]), self.tmpdir / "share" / "p4c" / "p4include"
        )
        self.assertTrue((Path(os.environ["P4C_CFG_PATH"]) / "p4c.bmv2.cfg").is_file())

    def test_build_tree(self, run):
        root = Path(__file__).resolve().parents[1]
        cli(bin_dir=root)

        run.assert_called_once_with()
        self.assertEqual(os.environ["P4C_BUILD_TYPE"], "DEVELOPER")
        self.assertEqual(Path(os.environ["P4C_CFG_PATH"]), root / "p4c_src")
        self.assertEqual(Path(os.environ["P4C_14_INCLUDE_PATH"]), root / "p4_14include")
