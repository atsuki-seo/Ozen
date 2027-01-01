#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/.." && pwd)
checker="$here/check-prior-work.py"
ozen=${OZEN:-$root/build/core-gcc-release/ozen}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0

expect() {
  local name=$1 want=$2 want_status=$3
  shift 3
  cases=$((cases + 1))
  local got status
  got=$(python3 -B "$checker" "$@" 2>/dev/null | tail -n 1)
  status=$?
  if [ "$got" != "$want" ] || [ "$status" -ne "$want_status" ]; then
    echo "FAIL $name: got '$got' (status $status)" >&2
    failed=$((failed + 1))
  fi
}

expect empty-input "prior-work: 0 claims, 1 mismatches" 1 --ozen "$ozen" --doc "$work/missing.md"

printf '%s\n' '| `nakabe2021-holding-resource` | No counterpart: Ozen does not reserve a tool after a step to hold its product; a candidate to add (holding resources). | — |' > "$work/old.md"
cases=$((cases + 1))
got=$(python3 -B "$checker" --ozen "$ozen" --doc "$work/old.md" 2>/dev/null | tail -n 1)
status=$?
case "$got" in
  "prior-work: 6 claims, "[1-9]*) [ "$status" -ne 0 ] || { echo "FAIL old-claim: status 0" >&2; failed=$((failed + 1)); } ;;
  *) echo "FAIL old-claim: got '$got' (status $status)" >&2; failed=$((failed + 1)) ;;
esac

if [ -x "$ozen" ]; then
  expect current "prior-work: 6 claims, 0 mismatches" 0 --ozen "$ozen" --doc "$root/docs/prior-work.md"
else
  echo "skip current: no ozen binary" >&2
fi

echo "test-check-prior-work: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
