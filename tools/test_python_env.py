#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
#
# SPDX-License-Identifier: Apache-2.0

"""Offline integration tests for the documented uv commands and Docker boundary."""

import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
UV = shutil.which("uv")
# Exercise the actual Dockerfile check without duplicating its validation logic.
DOCKER_CHECK = re.search(r"RUN python3 -c '(.*?)'", (ROOT / "Dockerfile").read_text(), re.S)
DOCKER_CHECK = DOCKER_CHECK.group(1).replace("\\\n", "")


class PythonEnvironmentTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.work = Path(self.temp.name)
        self.env = dict(os.environ)
        for name in ("VIRTUAL_ENV", "UV_PROJECT_ENVIRONMENT", "PYTHONHOME", "PYTHONPATH"):
            self.env.pop(name, None)
        self.env.update(UV_OFFLINE="true", UV_PYTHON_DOWNLOADS="never")
        self.project = self.work / "project"
        self.project.mkdir()
        (self.project / "pyproject.toml").write_text(
            '[project]\nname = "env-test"\nversion = "0.0.0"\n'
            'requires-python = ">=3.10"\n[tool.uv]\npackage = false\n'
        )
        self.venv = self.work / "venv"
        self.run_command([UV, "venv", "--python", sys.executable, str(self.venv)])

    def run_command(self, args, success=True):
        result = subprocess.run(
            args, cwd=self.project, env=self.env, text=True, capture_output=True, check=False
        )
        self.assertEqual(result.returncode == 0, success, result.stdout + result.stderr)
        return result.stdout.strip()

    def activate(self, venv=None):
        self.env["VIRTUAL_ENV"] = str(venv or self.venv)
        self.env["PATH"] = f"{venv or self.venv}/bin:{os.environ['PATH']}"

    def check_docker(self, success=True):
        self.run_command(["python3", "-c", DOCKER_CHECK], success=success)

    def test_active_environment_preserves_external_modules(self):
        self.activate()
        self.env["UV_PROJECT_ENVIRONMENT"] = str(self.work / "other")
        site = self.run_command(
            ["python3", "-c", "import sysconfig; print(sysconfig.get_path('purelib'))"]
        )
        Path(site, "external_module.py").write_text("VALUE = 5711\n")
        metadata = Path(site, "external_module-0.0.0.dist-info")
        metadata.mkdir()
        (metadata / "METADATA").write_text(
            "Metadata-Version: 2.1\nName: external-module\nVersion: 0.0.0\n"
        )
        (metadata / "RECORD").write_text("external_module.py,,\n")
        self.run_command([UV, "sync", "--active", "--inexact"])
        self.assertFalse((self.work / "other").exists())
        prefix = self.run_command(
            [
                UV,
                "run",
                "--active",
                "python3",
                "-c",
                "import external_module, sys; "
                "assert external_module.VALUE == 5711; print(sys.prefix)",
            ]
        )
        self.assertEqual(Path(prefix).resolve(), self.venv.resolve())
        self.assertFalse((self.project / ".venv").exists())
        self.check_docker()

    def test_local_default_environment(self):
        self.run_command([UV, "sync", "--active", "--inexact"])
        prefix = self.run_command(
            [UV, "run", "--active", "python3", "-c", "import sys; print(sys.prefix)"]
        )
        self.assertEqual(Path(prefix), self.project / ".venv")

    def test_local_explicit_project_environment(self):
        self.env["UV_PROJECT_ENVIRONMENT"] = str(self.venv)
        self.run_command([UV, "sync", "--active", "--inexact"])
        self.assertFalse((self.project / ".venv").exists())

    def test_local_named_environment_can_be_created(self):
        self.activate(self.work / "new")
        self.run_command([UV, "sync", "--active", "--inexact"])
        self.assertTrue((self.work / "new/pyvenv.cfg").is_file())
        self.assertFalse((self.project / ".venv").exists())

    def test_docker_rejects_unset_environment(self):
        self.check_docker(success=False)

    def test_docker_rejects_empty_environment(self):
        self.env["VIRTUAL_ENV"] = ""
        self.check_docker(success=False)

    def test_docker_rejects_relative_environment(self):
        self.activate()
        self.env["VIRTUAL_ENV"] = "../venv"
        self.check_docker(success=False)

    def test_docker_rejects_missing_environment(self):
        self.activate(self.work / "missing")
        self.check_docker(success=False)

    def test_docker_rejects_non_venv_directory(self):
        self.activate(self.work)
        self.check_docker(success=False)

    def test_docker_rejects_incorrect_path_order(self):
        self.activate()
        self.env["PATH"] = f"{Path(sys._base_executable).parent}:{self.env['PATH']}"
        self.check_docker(success=False)

    def test_docker_accepts_interpreter_symlinks(self):
        self.activate()
        self.assertTrue((self.venv / "bin/python3").is_symlink())
        self.check_docker()

    def test_docker_accepts_environment_directory_symlink(self):
        alias = self.work / "alias"
        alias.symlink_to(self.venv, target_is_directory=True)
        self.activate(alias)
        self.check_docker()

    def test_docker_rejects_another_environment_first_on_path(self):
        self.activate()
        other = self.work / "other"
        self.run_command([UV, "venv", "--python", sys.executable, str(other)])
        self.env["PATH"] = f"{other}/bin:{self.env['PATH']}"
        self.check_docker(success=False)

    def test_docker_rejects_broken_interpreter(self):
        self.activate()
        interpreter = self.venv / "bin/python3"
        interpreter.unlink()
        interpreter.write_text("#!/bin/sh\nexit 1\n")
        interpreter.chmod(0o755)
        self.check_docker(success=False)

    def test_docker_accepts_spaces_and_trailing_slash(self):
        alias = self.work / "venv alias"
        alias.symlink_to(self.venv, target_is_directory=True)
        self.activate(alias)
        self.env["VIRTUAL_ENV"] += "/"
        self.check_docker()
        self.run_command([UV, "sync", "--active", "--inexact"])
        prefix = self.run_command(
            [
                UV,
                "run",
                "--active",
                "--no-sync",
                "python3",
                "-c",
                "import sys; print(sys.prefix)",
            ]
        )
        self.assertEqual(Path(prefix).resolve(), self.venv.resolve())
        self.assertFalse((self.project / ".venv").exists())

    def test_dependency_failure_propagates(self):
        self.activate()
        with (self.project / "pyproject.toml").open("a") as project:
            project.write('[tool.uv.sources]\nmissing = { path = "absent" }\n')
        # Use a missing local dependency, so resolution fails without a network request.
        project = self.project / "pyproject.toml"
        project.write_text(
            project.read_text().replace(
                'version = "0.0.0"', 'version = "0.0.0"\ndependencies = ["missing"]'
            )
        )
        self.run_command([UV, "sync", "--active", "--inexact"], success=False)
        self.assertFalse((self.project / ".venv").exists())

    def test_installer_failures_propagate(self):
        commands = self.work / "bin"
        commands.mkdir()
        for command in ("mkdir", "env", "sh"):
            (commands / command).symlink_to(shutil.which(command))
        self.env.update(PATH=str(commands), HOME=str(self.work / "home"))
        for downloader in ("curl", "wget"):
            for failure in ("download", "install"):
                with self.subTest(downloader=downloader, failure=failure):
                    stub = commands / downloader
                    stub.write_text(
                        "#!/bin/sh\n"
                        + ("exit 34\n" if failure == "download" else "echo 'exit 47'\n")
                    )
                    stub.chmod(0o755)
                    result = subprocess.run(
                        ["/bin/bash", str(ROOT / "tools/install-uv.sh")],
                        env=self.env,
                        capture_output=True,
                        check=False,
                    )
                    self.assertEqual(result.returncode, 34 if failure == "download" else 47)
                    stub.unlink()


if __name__ == "__main__":
    unittest.main(verbosity=2)
