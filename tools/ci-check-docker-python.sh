#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
#
# SPDX-License-Identifier: Apache-2.0

# Checks the Python environment of a p4lang/p4c Docker image. Run it as root
# inside the image, e.g.:
#   docker run --rm -v "$PWD/tools/ci-check-docker-python.sh:/check.sh:ro" \
#     p4lang/p4c bash /check.sh
# The sudo checks run only if sudo is installed in the image.

set -uo pipefail

FAILED=0
pass() { echo "PASS: $*"; }
fail() { echo "FAIL: $*"; FAILED=1; }
skip() { echo "SKIP: $*"; }

# The virtual environment inherited from the base image.
venv="${VIRTUAL_ENV:-}"
if [[ -n "${venv}" && -f "${venv}/pyvenv.cfg" && -x "${venv}/bin/python" ]]; then
  pass "VIRTUAL_ENV=${venv} is a virtual environment"
else
  fail "VIRTUAL_ENV='${venv}' is not a usable virtual environment"
  exit 1
fi

# `python3` on PATH is the venv interpreter.
python=$(command -v python3 || true)
if [[ "${python}" == "${venv}/bin/python3" ]]; then
  pass "python3 resolves to ${python}"
else
  fail "python3 resolves to '${python}', expected ${venv}/bin/python3"
fi
prefix=$(python3 -c 'import sys; print(sys.prefix)')
if [[ "${prefix}" == "${venv}" ]]; then
  pass "sys.prefix is ${prefix}"
else
  fail "sys.prefix is ${prefix}, expected ${venv}"
fi

# Packages from pyproject.toml, PI and BMv2 import from the venv.
for module in google.protobuf grpc google.rpc.status_pb2 scapy ptf \
              p4.v1.p4runtime_pb2 p4.config.v1.p4info_pb2 thrift bm_runtime \
              sswitch_runtime pynng; do
  if location=$(python3 -c "import ${module}, sys; print(sys.modules['${module}'].__file__)" 2>&1); then
    if [[ "${location}" == "${venv}/"* ]]; then
      pass "import ${module}"
    else
      fail "import ${module} found it outside the venv: ${location}"
    fi
  else
    fail "import ${module}: ${location##*$'\n'}"
  fi
done

# The ptf launcher is the venv's and has an absolute shebang, so it keeps
# working when sudo resets PATH.
ptf=$(command -v ptf || true)
if [[ "${ptf}" == "${venv}/bin/ptf" ]] && ptf --help > /dev/null 2>&1; then
  pass "ptf resolves to ${ptf} and runs"
else
  fail "ptf resolves to '${ptf}', expected a working ${venv}/bin/ptf"
fi
if [[ -n "${ptf}" && "$(head -n 1 "${ptf}")" == "#!${venv}/bin/python"* ]]; then
  pass "ptf shebang points into the venv"
else
  fail "ptf shebang is '$(head -n 1 "${ptf}" 2> /dev/null)'"
fi

# In images that keep the source tree, `uv run --active` (used by CI) must use
# the venv instead of creating /p4c/.venv.
if [[ -f /p4c/pyproject.toml ]]; then
  had_dot_venv=0
  [[ -e /p4c/.venv ]] && had_dot_venv=1
  uv_prefix=$(cd /p4c && uv run --active --no-sync python -c 'import sys; print(sys.prefix)' 2>&1)
  if [[ "${uv_prefix}" == "${venv}" ]]; then
    pass "uv run --active uses ${venv}"
  else
    fail "uv run --active used: ${uv_prefix}"
  fi
  if [[ "${had_dot_venv}" == 0 && -e /p4c/.venv ]]; then
    fail "uv run created /p4c/.venv"
  fi
else
  skip "uv run --active (no /p4c/pyproject.toml in this image)"
fi

# Supported sudo patterns.
if command -v sudo > /dev/null; then
  if sudo "${ptf}" --help > /dev/null 2>&1; then
    pass "sudo \"\$(command -v ptf)\" works"
  else
    fail "sudo \"\$(command -v ptf)\" failed"
  fi
  if sudo -E env PATH="${PATH}" python3 -c 'import ptf, scapy, grpc' > /dev/null 2>&1; then
    pass "sudo -E env PATH=\"\$PATH\" python3 imports ptf, scapy, grpc"
  else
    fail "sudo -E env PATH=\"\$PATH\" python3 cannot import ptf, scapy, grpc"
  fi
  if sudo "${venv}/bin/python" -c 'import ptf' > /dev/null 2>&1; then
    pass "sudo \$VIRTUAL_ENV/bin/python imports ptf"
  else
    fail "sudo \$VIRTUAL_ENV/bin/python cannot import ptf"
  fi
else
  skip "sudo checks (sudo is not installed)"
fi

if [[ "${FAILED}" != 0 ]]; then
  echo "Docker Python environment check FAILED"
  exit 1
fi
echo "Docker Python environment check passed"
