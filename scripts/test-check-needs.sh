#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
cases=0
failed=0

expect() {
  local name=$1 needs=$2 want_status=$3 want_line=$4 out st
  cases=$((cases + 1))
  out=$(NEEDS=$needs python3 -B "$here/check-needs.py" 2>&1)
  st=$?
  if [ "$st" -ne "$want_status" ] || ! grep -qxF -- "$want_line" <<< "$out"; then
    echo "FAIL $name: status $st (want $want_status), want the line '$want_line' in: $(tr '\n' ';' <<< "$out")" >&2
    failed=$((failed + 1))
  fi
}

expect all-success '{"linux": {"result": "success", "outputs": {}}, "ios": {"result": "success", "outputs": {}}}' 0 "needs: 2 jobs, all succeeded"
expect one-failure '{"linux": {"result": "failure", "outputs": {}}, "ios": {"result": "success", "outputs": {}}}' 1 "needs: linux: failure"
expect skipped '{"linux": {"result": "success", "outputs": {}}, "android": {"result": "skipped", "outputs": {}}}' 1 "needs: android: skipped"
expect cancelled '{"ios": {"result": "cancelled", "outputs": {}}}' 1 "needs: ios: cancelled"
expect empty-input '' 1 "needs: no input"
expect empty-object '{}' 1 "needs: no input"
expect not-json 'linux=failure' 1 "needs: the input is not JSON"

echo "test-check-needs: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
