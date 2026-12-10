# shellcheck shell=bash
# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
#
# SPDX-License-Identifier: Apache-2.0

# Python environment setup for tools/ci-build.sh. This file is meant to be
# sourced, not executed. It expects the caller to define IN_DOCKER and, outside
# Docker, a `sudo` command or function.

_P4C_PYTHON_ENV_DIR=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )

# Fail with an actionable message unless VIRTUAL_ENV names a usable virtual
# environment and `python3` on PATH runs in it. The second check compares
# sys.prefix, with symlinks resolved, instead of the interpreter's path:
# PATH order decides which python3 runs, and a venv's bin/python3 is usually a
# symlink to the base interpreter.
p4c_check_virtual_env() {
  local venv="${VIRTUAL_ENV%/}"
  local problem="" python3_path="" prefix=""
  if [[ -z "${venv}" ]]; then
    problem="VIRTUAL_ENV is not set."
  elif [[ "${venv}" != /* ]]; then
    problem="VIRTUAL_ENV='${venv}' is not an absolute path."
  elif [[ ! -f "${venv}/pyvenv.cfg" ]]; then
    problem="VIRTUAL_ENV='${venv}' is not a virtual environment (no pyvenv.cfg)."
  elif [[ ! -x "${venv}/bin/python" ]] ||
       ! "${venv}/bin/python" -c 'import sys; sys.exit(sys.prefix == sys.base_prefix)'; then
    problem="VIRTUAL_ENV='${venv}' does not contain a working Python interpreter."
  elif ! python3_path=$(command -v python3); then
    problem="python3 is not on PATH; put '${venv}/bin' first on PATH."
  elif ! prefix=$(python3 -c 'import os, sys; print(os.path.realpath(sys.prefix))'); then
    problem="python3 on PATH ('${python3_path}') does not run."
  elif [[ "${prefix}" != "$(cd -- "${venv}" && pwd -P)" ]]; then
    problem="python3 on PATH ('${python3_path}') runs in '${prefix}', not in
VIRTUAL_ENV='${venv}'; put '${venv}/bin' first on PATH."
  fi
  if [[ -n "${problem}" ]]; then
    cat >&2 <<EOF
error: ${problem}
Docker builds install the p4c Python dependencies into the virtual environment
provided by the base image (p4lang/third-party sets
VIRTUAL_ENV=/root/p4-python-venv and puts its bin directory on PATH). Without
it, uv would create a project-local .venv inside the source tree, which is
deleted when a 'build' image is cleaned up, leaving the image without its
Python dependencies. Use a base image that provides such a virtual environment.
EOF
    return 1
  fi
}

# Install uv if needed, select the virtual environment and install the Python
# dependencies from pyproject.toml into it. Every step propagates its failure,
# so this also works when called where `set -e` is suspended.
p4c_setup_python_env() {
  # Docker images must use the base image's virtual environment; never create
  # another one or fall back to a project-local .venv there.
  if [[ "${IN_DOCKER:-}" == "TRUE" ]]; then
    p4c_check_virtual_env || return 1
  fi

  if ! command -v uv &> /dev/null; then
    sudo apt-get install -y python3-dev curl ca-certificates || return 1
    "${_P4C_PYTHON_ENV_DIR}/install-uv.sh" || return 1
    export PATH="${PATH}:${HOME}/.local/bin"
    export VIRTUAL_ENV="${VIRTUAL_ENV:-${HOME}/p4-python-venv}"
    if [[ ! -f "${VIRTUAL_ENV}/pyvenv.cfg" ]]; then
      uv venv --seed "${VIRTUAL_ENV}" || return 1
    fi
  fi

  # Point `uv sync` and `uv run` at the selected environment. Outside Docker,
  # without VIRTUAL_ENV, keep uv's default project environment.
  if [[ -n "${VIRTUAL_ENV:-}" ]]; then
    export UV_PROJECT_ENVIRONMENT="${VIRTUAL_ENV}"
  fi
  uv sync || return 1
  uv tool update-shell || return 1
}
