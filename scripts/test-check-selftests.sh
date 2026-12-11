#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-selftests.sh"

cases=0
failed=0
unset GITHUB_ACTIONS

new_repo() {
  local dir
  dir=$(mktemp -d)
  git -C "$dir" init -q
  mkdir -p "$dir/scripts"
  printf '%s\n' "$dir"
}

script() {
  mkdir -p "$(dirname "$1/$2")"
  printf '#!/bin/sh\n[ "${1:-}" = empty-input ] && exit 1\nexit %s\n' "$3" > "$1/$2"
  chmod +x "$1/$2"
}

expect() {
  local name=$1 repo=$2 want_last=$3 want_status=$4 got got_status
  shift 4
  cases=$((cases + 1))
  set +e
  git -C "$repo" add -A
  got=$("$checker" --root "$repo" "$@" 2>/dev/null | tail -n 1)
  got_status=$?
  set -e
  if [ "$got" != "$want_last" ] || [ "$got_status" -ne "$want_status" ]; then
    echo "FAIL $name: got '$got' (status $got_status), want '$want_last' (status $want_status)" >&2
    failed=$((failed + 1))
  fi
  rm -rf "$repo"
}

r=$(new_repo)
script "$r" scripts/check-a.sh 0; script "$r" scripts/test-check-a.sh 0
printf 'scripts/check-a.sh scripts/test-check-a.sh\n' > "$r/scripts/selftests.txt"
expect all-pass "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 0 failed, 0 skipped" 0

r=$(new_repo)
script "$r" scripts/check-a.sh 0; script "$r" scripts/run-b.sh 0; script "$r" scripts/test-check-a.sh 0
printf 'scripts/check-a.sh scripts/test-check-a.sh\n' > "$r/scripts/selftests.txt"
expect unlisted-script "$r" "selftests: 2 scripts, 1 without test, 0 without empty-input, 0 failed, 0 skipped" 1

r=$(new_repo)
script "$r" scripts/check-a.sh 0
printf 'scripts/check-a.sh scripts/test-check-a.sh\n' > "$r/scripts/selftests.txt"
expect test-file-missing "$r" "selftests: 1 scripts, 1 without test, 0 without empty-input, 0 failed, 0 skipped" 1

r=$(new_repo)
script "$r" scripts/check-a.sh 0; script "$r" scripts/test-check-a.sh 1
printf 'scripts/check-a.sh scripts/test-check-a.sh\n' > "$r/scripts/selftests.txt"
expect test-fails "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 1 failed, 0 skipped" 1

r=$(new_repo)
mkdir -p "$r/tools/schedcheck"
script "$r" tools/schedcheck/schedcheck.py 0; script "$r" scripts/build-all.sh 0
printf 'tools/schedcheck/schedcheck.py true\n' > "$r/scripts/selftests.txt"
printf 'coverage scripts/build-all.sh build\n' > "$r/scripts/selftest-exceptions.txt"
expect command-test-and-build-excepted "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 0 failed, 0 skipped" 0

covered() {
  local r
  r=$(new_repo)
  script "$r" scripts/check-a.sh 0; script "$r" scripts/test-check-a.sh 0
  printf 'scripts/check-a.sh scripts/test-check-a.sh\n' > "$r/scripts/selftests.txt"
  printf '%s\n' "$r"
}

r=$(covered); printf 'print("tidy")\n' > "$r/scripts/tidy.py"
expect uncovered-python "$r" "selftests: 2 scripts, 1 without test, 0 without empty-input, 0 failed, 0 skipped" 1 --no-run

r=$(covered); script "$r" scripts/tidy 0
expect uncovered-executable "$r" "selftests: 2 scripts, 1 without test, 0 without empty-input, 0 failed, 0 skipped" 1 --no-run

r=$(covered); printf 'x\n' > "$r/scripts/notes.txt"; mkdir -p "$r/tools/one" "$r/renderers/test" "$r/.githooks"
: > "$r/tools/__init__.py"; : > "$r/tools/one/__init__.py"; printf 'import unittest\n' > "$r/tools/one/test_one.py"
script "$r" scripts/test-other.sh 0; printf 'x\n' > "$r/renderers/test/a.test.mjs"
expect tests-need-none "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 0 failed, 0 skipped" 0 --no-run

r=$(covered); script "$r" .githooks/pre-commit 0
expect hook-uncovered "$r" "selftests: 2 scripts, 1 without test, 0 without empty-input, 0 failed, 0 skipped" 1 --no-run

r=$(covered); printf 'print("tidy")\n' > "$r/scripts/tidy.py"; printf 'coverage scripts/tidy.py helper of the build\n' > "$r/scripts/selftest-exceptions.txt"
expect coverage-exception "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 0 failed, 0 skipped" 0 --no-run

r=$(covered); printf 'print("tidy")\n' > "$r/scripts/tidy.py"; printf 'coverage scripts/tidy.py because\n' > "$r/scripts/selftest-exceptions.txt"
expect exception-unknown-reason "$r" "selftests: 2 scripts, 1 without test, 0 without empty-input, 1 failed, 0 skipped" 1 --no-run

r=$(covered); printf 'coverage scripts/gone.py helper\n' > "$r/scripts/selftest-exceptions.txt"
expect exception-missing-path "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 1 failed, 0 skipped" 1 --no-run

r=$(covered); printf 'print("tidy")\n' > "$r/scripts/tidy.py"; printf 'skip scripts/tidy.py helper\n' > "$r/scripts/selftest-exceptions.txt"
expect exception-unknown-kind "$r" "selftests: 2 scripts, 1 without test, 0 without empty-input, 1 failed, 0 skipped" 1 --no-run

r=$(covered); printf '#!/bin/sh\nexit 0\n' > "$r/scripts/test-check-a.sh"
expect no-empty-input "$r" "selftests: 1 scripts, 0 without test, 1 without empty-input, 0 failed, 0 skipped" 1 --no-run

r=$(covered); printf '#!/bin/sh\nexit 0\n' > "$r/scripts/test-check-a.sh"; printf 'empty-input scripts/test-check-a.sh no-input\n' > "$r/scripts/selftest-exceptions.txt"
expect empty-input-exception "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 0 failed, 0 skipped" 0 --no-run

r=$(covered); printf '#!/bin/sh\nexit 0\n' > "$r/scripts/test-check-a.sh"; printf 'empty-input scripts/test-check-a.sh helper\n' > "$r/scripts/selftest-exceptions.txt"
expect empty-input-wrong-reason "$r" "selftests: 1 scripts, 0 without test, 1 without empty-input, 1 failed, 0 skipped" 1 --no-run

r=$(covered); mkdir -p "$r/tools/one"; : > "$r/tools/__init__.py"; : > "$r/tools/one/__init__.py"
printf 'import unittest\nclass T(unittest.TestCase):\n    def test_empty_input(self): pass\n' > "$r/tools/one/test_one.py"
script "$r" tools/one/one.py 0
printf 'scripts/check-a.sh scripts/test-check-a.sh\ntools/one/one.py python3 -B -m unittest tools.one.test_one\n' > "$r/scripts/selftests.txt"
expect empty-input-in-module "$r" "selftests: 2 scripts, 0 without test, 0 without empty-input, 0 failed, 0 skipped" 0 --no-run

r=$(new_repo)
expect empty-input "$r" "selftests: 0 scripts, 0 without test, 0 without empty-input, 0 failed, 0 skipped" 1

ci_repo() {
  local r
  r=$(new_repo)
  mkdir -p "$r/ci" "$r/.github/workflows"
  printf 'linux ci.yml push\nwasm ci.yml push\n' > "$r/ci/jobs.txt"
  printf 'jobs:\n  linux:\n    steps:\n      - run: bash scripts/check-selftests.sh --job linux\n' > "$r/.github/workflows/ci.yml"
  script "$r" scripts/check-a.sh 0; script "$r" scripts/test-check-a.sh 0
  script "$r" scripts/check-b.sh 0; script "$r" scripts/test-check-b.sh 1
  printf '%s\n' "$r"
}

r=$(new_repo)
script "$r" scripts/check-a.sh 0; script "$r" scripts/test-check-a.sh 0
chmod -x "$r/scripts/test-check-a.sh"
printf 'scripts/check-a.sh scripts/test-check-a.sh\n' > "$r/scripts/selftests.txt"
expect test-not-executable "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 1 failed, 0 skipped" 1 --no-run

r=$(new_repo)
script "$r" scripts/check-a.sh 0; script "$r" scripts/test-check-a.sh 0
chmod -x "$r/scripts/test-check-a.sh"
printf 'scripts/check-a.sh bash scripts/test-check-a.sh\n' > "$r/scripts/selftests.txt"
expect test-run-by-bash "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 0 failed, 0 skipped" 0 --no-run

r=$(ci_repo)
printf 'scripts/check-a.sh scripts/test-check-a.sh\nscripts/check-b.sh @linux scripts/test-check-b.sh\n' > "$r/scripts/selftests.txt"
expect ci-tagged-not-run-locally "$r" "selftests: 2 scripts, 0 without test, 0 without empty-input, 0 failed, 0 skipped" 0

r=$(ci_repo)
printf 'scripts/check-a.sh scripts/test-check-a.sh\nscripts/check-b.sh @linux scripts/test-check-b.sh\n' > "$r/scripts/selftests.txt"
expect ci-job-runs-only-its-tests "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 1 failed, 0 skipped" 1 --job linux

r=$(ci_repo)
script "$r" scripts/test-check-b.sh 0
printf 'scripts/check-a.sh scripts/test-check-a.sh\nscripts/check-b.sh @linux scripts/test-check-b.sh\n' > "$r/scripts/selftests.txt"
expect ci-job-passes "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 0 failed, 0 skipped" 0 --job linux

r=$(ci_repo)
script "$r" scripts/test-check-b.sh 0
printf 'scripts/check-a.sh scripts/test-check-a.sh\nscripts/check-b.sh @nojob scripts/test-check-b.sh\n' > "$r/scripts/selftests.txt"
expect ci-unknown-job "$r" "selftests: 2 scripts, 0 without test, 0 without empty-input, 1 failed, 0 skipped" 1

r=$(ci_repo)
script "$r" scripts/test-check-b.sh 0
printf 'scripts/check-a.sh scripts/test-check-a.sh\nscripts/check-b.sh @wasm scripts/test-check-b.sh\n' > "$r/scripts/selftests.txt"
expect ci-job-without-step "$r" "selftests: 2 scripts, 0 without test, 0 without empty-input, 1 failed, 0 skipped" 1

r=$(ci_repo)
printf 'scripts/check-a.sh scripts/test-check-a.sh\n' > "$r/scripts/selftests.txt"
expect ci-unknown-job-option "$r" "selftests: 0 scripts, 0 without test, 0 without empty-input, 1 failed, 0 skipped" 1 --job nojob

# !TOOL fields (S1926, S1927) and tools that are found but do not run (S1982)
bin=$(mktemp -d)
printf '#!/bin/sh\nexit 0\n' > "$bin/faketool-ok"
printf '#!/bin/sh\nexit 127\n' > "$bin/faketool-broken"
chmod +x "$bin"/faketool-*
tool_repo() {
  local r
  r=$(new_repo)
  script "$r" scripts/check-a.sh 0; script "$r" scripts/test-check-a.sh 1
  printf 'scripts/check-a.sh %s scripts/test-check-a.sh\n' "$1" > "$r/scripts/selftests.txt"
  printf '%s\n' "$r"
}
r=$(tool_repo '!nosuchtool-x')
PATH="$bin:$PATH" expect tool-missing-skip "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 0 failed, 1 skipped" 0
r=$(tool_repo '!faketool-ok')
PATH="$bin:$PATH" expect tool-present-run "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 1 failed, 0 skipped" 1
r=$(tool_repo '!faketool-ok,nosuchtool-x')
PATH="$bin:$PATH" expect tool-list-one-missing "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 0 failed, 1 skipped" 0
r=$(tool_repo '!ozen-release')
mkdir -p "$r/build/core-gcc-release"; printf '#!/bin/sh\n' > "$r/build/core-gcc-release/ozen"; chmod +x "$r/build/core-gcc-release/ozen"
expect ozen-release-file "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 1 failed, 0 skipped" 1
r=$(tool_repo '!ozen-wasm')
mkdir -p "$r/build/core-wasm"; printf '//\n' > "$r/build/core-wasm/ozen_bridge.js"
expect ozen-wasm-file "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 1 failed, 0 skipped" 1
r=$(tool_repo '!ozen-wasm')
expect ozen-wasm-missing "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 0 failed, 1 skipped" 0
r=$(tool_repo '!ozen-release')
expect ozen-release-missing "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 0 failed, 1 skipped" 0
r=$(ci_repo)
printf 'scripts/check-a.sh scripts/test-check-a.sh\nscripts/check-b.sh !nosuchtool-x @linux scripts/test-check-b.sh\n' > "$r/scripts/selftests.txt"
expect tool-and-job "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 0 failed, 1 skipped" 0 --job linux
r=$(ci_repo)
printf 'scripts/check-a.sh scripts/test-check-a.sh\nscripts/check-b.sh !nosuchtool-x @linux scripts/test-check-b.sh\n' > "$r/scripts/selftests.txt"
expect tool-and-job-local "$r" "selftests: 2 scripts, 0 without test, 0 without empty-input, 0 failed, 0 skipped" 0
r=$(tool_repo '!nosuchtool-x')
GITHUB_ACTIONS=true expect skip-fails-ci "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 0 failed, 1 skipped" 1
r=$(tool_repo '!faketool-broken')
PATH="$bin:$PATH" expect tool-broken "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 0 failed, 1 skipped" 0
r=$(tool_repo '!faketool-broken')
PATH="$bin:$PATH" GITHUB_ACTIONS=true expect tool-broken-ci "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 0 failed, 1 skipped" 1
r=$(tool_repo 'fast'); script "$r" scripts/test-check-a.sh 0
expect fast-field "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 0 failed, 0 skipped" 0
r=$(tool_repo '!nosuchtool-x fast')
expect fast-after-tool "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 0 failed, 1 skipped" 0
rm -rf "$bin"

echo "test-check-selftests: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
