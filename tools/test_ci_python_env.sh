#!/usr/bin/env bash
# Each case runs in a $(...) subshell on purpose, so variable changes there are
# meant to stay local.
# shellcheck disable=SC2030,SC2031

# SPDX-FileCopyrightText: 2026 The P4 Language Consortium
#
# SPDX-License-Identifier: Apache-2.0

# Tests for tools/ci-python-env.sh. They use a stub `uv` and need no network.
# Usage: tools/test_ci_python_env.sh

set -uo pipefail

THIS_DIR=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )
SYSTEM_PYTHON=$(command -v python3)
WORK=$(mktemp -d)
trap 'rm -rf "${WORK}"' EXIT
export SYSTEM_PYTHON

# PATH for the tests: only the commands the helper and the stubs need, so a uv
# installed on the host is never found. Cases that need uv add ${STUBBIN}.
BASE_PATH="${WORK}/sandbox-bin"
mkdir -p "${BASE_PATH}"
for cmd in bash cat chmod cp dirname grep ln mkdir python3 rm touch tr; do
  ln -s "$(command -v "${cmd}")" "${BASE_PATH}/${cmd}"
done

# A copy of the helper next to a stub install-uv.sh, so that the "uv is missing"
# path never downloads anything.
mkdir -p "${WORK}/tools" "${WORK}/stubbin"
cp "${THIS_DIR}/ci-python-env.sh" "${WORK}/tools/"
STUBBIN="${WORK}/stubbin"
cat > "${STUBBIN}/uv" <<'EOF'
#!/usr/bin/env bash
# Stub uv: log the call, fail if the subcommand is ${UV_FAIL}, and create a
# minimal venv for `uv venv --seed <path>`.
echo "$*" >> "${UV_LOG}"
[[ "$1" == "${UV_FAIL:-}" ]] && exit 1
if [[ "$1" == "venv" ]]; then
  mkdir -p "$3/bin"
  echo "home = /usr/bin" > "$3/pyvenv.cfg"
  ln -s "${SYSTEM_PYTHON}" "$3/bin/python"
  ln -s python "$3/bin/python3"
fi
EOF
cat > "${WORK}/tools/install-uv.sh" <<EOF
#!/usr/bin/env bash
echo "install-uv.sh" >> "\${UV_LOG}"
[[ "\${UV_FAIL:-}" == install ]] && exit 1
mkdir -p "\${HOME}/.local/bin"
cp "${STUBBIN}/uv" "\${HOME}/.local/bin/uv"
EOF
chmod +x "${STUBBIN}/uv" "${WORK}/tools/install-uv.sh"

# A minimal virtual environment, as recognized by CPython. Like a real one, its
# interpreters are symlinks to the system interpreter.
make_venv() {
  mkdir -p "$1/bin"
  echo "home = /usr/bin" > "$1/pyvenv.cfg"
  ln -s "${SYSTEM_PYTHON}" "$1/bin/python"
  ln -s python "$1/bin/python3"
}

# A PATH entry like /usr/bin: the system python3 and the other commands, but
# no venv.
SYSTEM_BIN="${BASE_PATH}"
# The same commands without python3.
NO_PYTHON_PATH="${WORK}/sandbox-bin-no-python"
mkdir -p "${NO_PYTHON_PATH}"
for cmd in bash cat chmod cp dirname grep ln mkdir rm touch tr; do
  ln -s "$(command -v "${cmd}")" "${NO_PYTHON_PATH}/${cmd}"
done
sudo() { "$@"; }
# shellcheck disable=SC2032  # Called through the sudo function above.
apt-get() { echo "apt-get $*" >> "${UV_LOG}"; }
uv_calls() { grep -v "^apt-get" "${UV_LOG}" | tr '\n' ';'; }
check() { "$@" || echo "CHECK-FAILED: $*"; }

FAILURES=0
CASES=0

# run_case <name> <expected: ok|fail> <setup function> <check function>
# Runs p4c_setup_python_env in a subshell with a clean environment, then the
# check function, which reports problems by printing "CHECK-FAILED: ...".
run_case() {
  local name="$1" expect="$2" setup="$3" checks="$4"
  CASES=$((CASES + 1))
  local dir="${WORK}/case${CASES}"
  mkdir -p "${dir}/home"
  local out
  out=$(
    set +u  # Match tools/ci-build.sh, which does not use `set -u`.
    unset VIRTUAL_ENV UV_PROJECT_ENVIRONMENT IN_DOCKER UV_FAIL
    export HOME="${dir}/home" PATH="${BASE_PATH}" UV_LOG="${dir}/uv.log" DIR="${dir}"
    touch "${UV_LOG}"
    "${setup}"
    # shellcheck source=tools/ci-python-env.sh
    . "${WORK}/tools/ci-python-env.sh"
    if p4c_setup_python_env 2> "${dir}/stderr"; then status=ok; else status=fail; fi
    echo "STATUS=${status}"
    "${checks}"
  )
  if [[ "${out}" == *"STATUS=${expect}"* && "${out}" != *CHECK-FAILED* ]]; then
    echo "PASS: ${name}"
  else
    echo "FAIL: ${name} (expected ${expect})"
    echo "${out}"
    echo "stderr:"
    cat "${dir}/stderr"
    FAILURES=$((FAILURES + 1))
  fi
}

# Docker failure cases: an actionable error, and neither uv nor `uv sync` is
# run, so nothing is installed into another environment or a project .venv.
rejected() {
  check grep -q "^error: " "${DIR}/stderr"
  check grep -q "/root/p4-python-venv" "${DIR}/stderr"
  check test -z "$(grep -E "^(install-uv.sh|venv|sync)" "${UV_LOG}")"
}

docker_unset() { export PATH="${STUBBIN}:${PATH}" IN_DOCKER=TRUE; }
run_case "Docker: VIRTUAL_ENV unset is rejected" fail docker_unset rejected

docker_empty() { docker_unset; export VIRTUAL_ENV=""; }
run_case "Docker: empty VIRTUAL_ENV is rejected" fail docker_empty rejected

docker_relative() { docker_unset; export VIRTUAL_ENV=p4-python-venv; }
run_case "Docker: relative VIRTUAL_ENV is rejected" fail docker_relative rejected

docker_missing_dir() { docker_unset; export VIRTUAL_ENV="${DIR}/does-not-exist"; }
run_case "Docker: nonexistent VIRTUAL_ENV is rejected" fail docker_missing_dir rejected

docker_not_venv() { docker_unset; mkdir -p "${DIR}/dir/bin"; export VIRTUAL_ENV="${DIR}/dir"; }
run_case "Docker: VIRTUAL_ENV without pyvenv.cfg is rejected" fail docker_not_venv rejected

docker_no_python() {
  docker_unset; make_venv "${DIR}/venv"; rm "${DIR}/venv/bin/python"
  export VIRTUAL_ENV="${DIR}/venv" PATH="${DIR}/venv/bin:${PATH}"
}
run_case "Docker: VIRTUAL_ENV without bin/python is rejected" fail docker_no_python rejected

docker_broken_python() {
  docker_no_python
  printf '#!/bin/sh\nexit 1\n' > "${DIR}/venv/bin/python"
  chmod +x "${DIR}/venv/bin/python"
}
run_case "Docker: VIRTUAL_ENV with a broken interpreter is rejected" fail docker_broken_python rejected

docker_not_on_path() { docker_unset; make_venv "${DIR}/venv"; export VIRTUAL_ENV="${DIR}/venv"; }
run_case "Docker: VIRTUAL_ENV whose bin is not on PATH is rejected" fail docker_not_on_path rejected

docker_no_uv_unset() { export IN_DOCKER=TRUE; }
run_case "Docker: uv missing and VIRTUAL_ENV unset is rejected before installing uv" fail \
  docker_no_uv_unset rejected

docker_valid() {
  docker_unset; make_venv "${DIR}/venv"
  export VIRTUAL_ENV="${DIR}/venv" PATH="${DIR}/venv/bin:${PATH}"
}
uses_venv() {
  check test "${UV_PROJECT_ENVIRONMENT:-}" == "${DIR}/venv"
  check test "$(uv_calls)" == "sync;tool update-shell;"
}
run_case "Docker: valid inherited VIRTUAL_ENV is used by uv sync" ok docker_valid uses_venv

docker_conflict() { docker_valid; export UV_PROJECT_ENVIRONMENT="${DIR}/other"; }
run_case "Docker: a conflicting UV_PROJECT_ENVIRONMENT is replaced by VIRTUAL_ENV" ok \
  docker_conflict uses_venv

docker_spaces() {
  docker_unset; make_venv "${DIR}/my venv"
  export VIRTUAL_ENV="${DIR}/my venv/" PATH="${DIR}/my venv/bin:${PATH}"
}
uses_spaced_venv() { check test "${UV_PROJECT_ENVIRONMENT:-}" == "${DIR}/my venv/"; }
run_case "Docker: a venv path with spaces and a trailing slash is accepted" ok \
  docker_spaces uses_spaced_venv

# python3 on PATH must run in VIRTUAL_ENV, whatever the PATH order.
python3_rejected() {
  rejected
  check grep -q "python3" "${DIR}/stderr"
}

docker_system_first() { docker_valid; export PATH="${SYSTEM_BIN}:${PATH}"; }
run_case "Docker: system python3 before the venv on PATH is rejected" fail \
  docker_system_first python3_rejected

docker_other_venv_first() {
  docker_valid; make_venv "${DIR}/other"; export PATH="${DIR}/other/bin:${PATH}"
}
run_case "Docker: another venv's python3 before the venv on PATH is rejected" fail \
  docker_other_venv_first python3_rejected

docker_no_python3() {
  docker_unset; make_venv "${DIR}/venv"; rm "${DIR}/venv/bin/python3"
  export VIRTUAL_ENV="${DIR}/venv" PATH="${DIR}/venv/bin:${STUBBIN}:${NO_PYTHON_PATH}"
}
run_case "Docker: no python3 on PATH is rejected" fail docker_no_python3 python3_rejected

docker_broken_python3() {
  docker_valid; rm "${DIR}/venv/bin/python3"
  printf '#!/bin/sh\nexit 1\n' > "${DIR}/venv/bin/python3"
  chmod +x "${DIR}/venv/bin/python3"
}
run_case "Docker: a python3 that does not run is rejected" fail \
  docker_broken_python3 python3_rejected

docker_spaces_system_first() { docker_spaces; export PATH="${SYSTEM_BIN}:${PATH}"; }
run_case "Docker: a venv path with spaces after system python3 on PATH is rejected" fail \
  docker_spaces_system_first python3_rejected

# A venv reached through a symlinked directory is the same venv.
docker_symlinked_venv() {
  docker_unset; make_venv "${DIR}/real-venv"; ln -s real-venv "${DIR}/venv"
  export VIRTUAL_ENV="${DIR}/venv" PATH="${DIR}/venv/bin:${PATH}"
}
run_case "Docker: VIRTUAL_ENV through a symlinked directory is accepted" ok \
  docker_symlinked_venv uses_venv

docker_symlinked_path() {
  docker_symlinked_venv; export PATH="${DIR}/real-venv/bin:${PATH#*:}"
}
run_case "Docker: venv on PATH by its real path, VIRTUAL_ENV by a symlink is accepted" ok \
  docker_symlinked_path uses_venv

docker_no_uv_valid() { docker_valid; export PATH="${PATH/${STUBBIN}:/}"; }
reuses_venv() {
  check test "${UV_PROJECT_ENVIRONMENT:-}" == "${DIR}/venv"
  check test "$(uv_calls)" == "install-uv.sh;sync;tool update-shell;"
}
run_case "Docker: uv missing installs uv and reuses the inherited venv" ok \
  docker_no_uv_valid reuses_venv

local_unset() { export PATH="${STUBBIN}:${PATH}"; }
uv_default_env() {
  check test -z "${UV_PROJECT_ENVIRONMENT:-}"
  check test "$(uv_calls)" == "sync;tool update-shell;"
}
run_case "Outside Docker: VIRTUAL_ENV unset keeps uv's default project env" ok \
  local_unset uv_default_env

local_custom() { local_unset; export UV_PROJECT_ENVIRONMENT="${DIR}/custom"; }
keeps_custom() { check test "${UV_PROJECT_ENVIRONMENT}" == "${DIR}/custom"; }
run_case "Outside Docker: caller's UV_PROJECT_ENVIRONMENT is kept" ok local_custom keeps_custom

installs_and_creates() {
  check test "${VIRTUAL_ENV:-}" == "${HOME}/p4-python-venv"
  check test "${UV_PROJECT_ENVIRONMENT:-}" == "${HOME}/p4-python-venv"
  check test "$(uv_calls)" == \
    "install-uv.sh;venv --seed ${HOME}/p4-python-venv;sync;tool update-shell;"
}
run_case "Outside Docker: uv missing installs uv and creates \$HOME/p4-python-venv" ok \
  true installs_and_creates

local_existing_venv() { make_venv "${DIR}/venv"; export VIRTUAL_ENV="${DIR}/venv"; }
run_case "Outside Docker: uv missing reuses an existing VIRTUAL_ENV" ok \
  local_existing_venv reuses_venv

# Failures propagate even though run_case calls the helper inside `if`, where
# `set -e` does not apply.
fail_install() { export UV_FAIL=install; }
stops_after() { check test "$(uv_calls)" == "$1"; }
stops_after_install() { stops_after "install-uv.sh;"; }
run_case "A failed uv installation is reported" fail fail_install stops_after_install

fail_venv() { export UV_FAIL=venv; }
stops_after_venv() { stops_after "install-uv.sh;venv --seed ${HOME}/p4-python-venv;"; }
run_case "A failed virtual environment creation is reported" fail fail_venv stops_after_venv

fail_sync() { local_unset; export UV_FAIL=sync; }
stops_after_sync() { stops_after "sync;"; }
run_case "A failed uv sync is reported" fail fail_sync stops_after_sync

echo "${CASES} cases, ${FAILURES} failed"
[[ "${FAILURES}" == 0 ]]
