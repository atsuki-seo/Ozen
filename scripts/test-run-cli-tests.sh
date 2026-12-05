#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
out=$("$root/scripts/run-cli-tests.sh" /bin/true "$root/tests/cli-selftest" 2>&1)
status=$?
failed=0
[ "$(tail -n 1 <<< "$out")" = "cli: 2 cases, 1 failed" ] || failed=$((failed + 1))
[ "$status" -ne 0 ] || failed=$((failed + 1))
grep -q '^FAIL fail: FAIL: always$' <<< "$out" || failed=$((failed + 1))
empty=$(mktemp -d)
trap 'rm -rf "$empty"' EXIT
out=$("$root/scripts/run-cli-tests.sh" /bin/true "$empty" 2>/dev/null)
status=$?
if [ "$(tail -n 1 <<< "$out")" != "cli: 0 cases, 0 failed" ] || [ "$status" -eq 0 ]; then
  echo "FAIL empty-input: got '$(tail -n 1 <<< "$out")' (status $status)" >&2
  failed=$((failed + 1))
fi
echo "test-run-cli-tests: 4 cases, $failed failed"
[ "$failed" -eq 0 ]
