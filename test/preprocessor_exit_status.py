# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
# SPDX-License-Identifier: Apache-2.0

import subprocess
import sys
import unittest


class PreprocessorExitStatusTest(unittest.TestCase):
    def test_preprocessor_exit_status(self):
        for mode, expected_output in (
            ("-M", ("issue6046.o:", "issue6046.p4", "core.p4")),
            ("-E", ("package Switch();", "extern packet_in")),
        ):
            command = [compiler, "--std", "p4-16", mode]
            with self.subTest(mode=mode, include="present"):
                result = subprocess.run([*command, source], capture_output=True, text=True)
                self.assertEqual(result.returncode, 0, result.stderr)
                for expected in expected_output:
                    self.assertIn(expected, result.stdout)

            with self.subTest(mode=mode, include="missing"):
                result = subprocess.run(
                    [*command, "-D", "TEST_MISSING_INCLUDE", source], capture_output=True, text=True
                )
                self.assertGreater(result.returncode, 0, result.stderr)
                self.assertIn("issue6046-missing.p4", result.stderr)


if __name__ == "__main__":
    compiler, source = sys.argv[1:]
    unittest.main(argv=sys.argv[:1])
