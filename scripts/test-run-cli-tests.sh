#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
unset GITHUB_ACTIONS OZEN_CI_SKIPS_OK
cases=4
out=$("$root/scripts/run-cli-tests.sh" /bin/true "$root/tests/cli-selftest" 2>&1)
status=$?
failed=0
[ "$(tail -n 1 <<< "$out")" = "cli: 2 cases, 1 failed, 0 skipped" ] || failed=$((failed + 1))
[ "$status" -ne 0 ] || failed=$((failed + 1))
grep -q '^FAIL fail: FAIL: always$' <<< "$out" || failed=$((failed + 1))
empty=$(mktemp -d)
trap 'rm -rf "$empty"' EXIT
out=$("$root/scripts/run-cli-tests.sh" /bin/true "$empty" 2>/dev/null)
status=$?
if [ "$(tail -n 1 <<< "$out")" != "cli: 0 cases, 0 failed, 0 skipped" ] || [ "$status" -eq 0 ]; then
  echo "FAIL empty-input: got '$(tail -n 1 <<< "$out")' (status $status)" >&2
  failed=$((failed + 1))
fi
only_case() {
  local name=$1 want=$2 want_status=$3 want_line=$4 got st
  shift 4
  cases=$((cases + 1))
  out=$("$root/scripts/run-cli-tests.sh" /bin/true "$root/tests/cli-selftest" "$@" 2>&1)
  st=$?
  got=$(tail -n 1 <<< "$out")
  if [ "$got" != "$want" ] || [ "$st" -ne "$want_status" ] || { [ "$want_line" != - ] && ! grep -qxF -- "$want_line" <<< "$out"; }; then
    echo "FAIL $name: got '$got' (status $st), want '$want' (status $want_status) and '$want_line': $(tr '\n' ';' <<< "$out")" >&2
    failed=$((failed + 1))
  fi
}
only_case only-case "cli: 1 cases, 0 failed, 0 skipped" 0 - --only pass
only_case only-unknown "cli: 0 cases, 0 failed, 0 skipped" 1 "no case nosuch in $root/tests/cli-selftest" --only nosuch
# scripts/cli-case-tools.txt (S1973)
tools_case() {
  local name=$1 tools=$2 want=$3 want_status=$4 want_line=$5 d got st
  shift 5
  cases=$((cases + 1))
  d=$(mktemp -d "$empty/case.XXXX")
  printf '#!/bin/sh\nexit 0\n' > "$d/a.sh"
  printf '#!/bin/sh\necho "FAIL: b"\nexit 1\n' > "$d/b.sh"
  printf '%b' "$tools" > "$d/tools.txt"
  out=$(env "$@" "$root/scripts/run-cli-tests.sh" --tools "$d/tools.txt" /bin/true "$d" 2>&1)
  st=$?
  got=$(tail -n 1 <<< "$out")
  want_line=${want_line//@D/$d}
  if [ "$got" != "$want" ] || [ "$st" -ne "$want_status" ] || ! grep -qxF -- "$want_line" <<< "$out"; then
    echo "FAIL $name: got '$got' (status $st), want '$want' (status $want_status) and '$want_line': $(tr '\n' ';' <<< "$out")" >&2
    failed=$((failed + 1))
  fi
}
bin=$(mktemp -d "$empty/bin.XXXX")
printf '#!/bin/sh\nexit 0\n' > "$bin/faketool-ok"; chmod +x "$bin/faketool-ok"
tools_case case-tool-missing 'b\tnosuchtool-x\n' "cli: 1 cases, 0 failed, 1 skipped" 0 "skip: b (need nosuchtool-x)"
tools_case case-tool-present 'b\tfaketool-ok,sh\n' "cli: 2 cases, 1 failed, 0 skipped" 1 "FAIL b: FAIL: b" PATH="$bin:$PATH"
tools_case ci-skip-fails 'b\tnosuchtool-x\n' "cli: 1 cases, 0 failed, 1 skipped" 1 "skip: b (need nosuchtool-x)" GITHUB_ACTIONS=true
tools_case ci-skip-ok 'b\tnosuchtool-x\n' "cli: 1 cases, 0 failed, 1 skipped" 0 "skip: b (need nosuchtool-x)" GITHUB_ACTIONS=true OZEN_CI_SKIPS_OK=1
tools_case case-tool-unknown-case 'b\tnosuchtool-x\nzzz\tnode\n' "cli: 1 cases, 0 failed, 1 skipped" 1 "@D/tools.txt:2: no case zzz"

echo "test-run-cli-tests: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
