#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
fixtures=$root/tools/jsoncheck/fixtures
check=$root/tools/jsoncheck/validate.py
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0
for f in "$fixtures"/ok.json "$fixtures"/bad-*.json; do
  cases=$((cases + 1))
  out=$(python3 -B "$check" --schema "$fixtures/test.schema.json" "$f" 2>&1 | tail -n 1)
  case "$(basename "$f")" in
    ok.json) want="sarif: 1 files, 0 invalid" ;;
    *) want="sarif: 1 files, 1 invalid" ;;
  esac
  if [ "$out" != "$want" ]; then
    echo "FAIL $(basename "$f"): got '$out'" >&2
    failed=$((failed + 1))
  fi
done
cases=$((cases + 1))
if [ "$(python3 -B "$check" "$root/schemas" "$fixtures" 2>&1 | tail -n 1)" != "json: 0 files, 0 invalid" ]; then
  echo "FAIL suffix: files without the result suffix were checked" >&2
  failed=$((failed + 1))
fi
cases=$((cases + 1))
sarif=$(python3 -B "$check" --schema "$fixtures/test.schema.json" "$work" 2>/dev/null | tail -n 1; echo "${PIPESTATUS[0]}")
json=$(python3 -B "$check" "$root/schemas" "$work" 2>/dev/null | tail -n 1; echo "${PIPESTATUS[0]}")
if [ "$sarif" != "$(printf 'sarif: 0 files, 0 invalid\n1')" ] || [ "$json" != "$(printf 'json: 0 files, 0 invalid\n1')" ]; then
  echo "FAIL empty-input: got '$(tr '\n' ' ' <<< "$sarif")' and '$(tr '\n' ' ' <<< "$json")'" >&2
  failed=$((failed + 1))
fi
echo "test-validate: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
