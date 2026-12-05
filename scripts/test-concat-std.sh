#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/concat-std.sh"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

cases=0
failed=0

expect() {
  local name=$1 dir=$2 want_status=$3 want=$4 got got_status
  cases=$((cases + 1))
  set +e
  got=$("$checker" "$dir" 2>/dev/null)
  got_status=$?
  set -e
  if [ "$got_status" -ne "$want_status" ] || [ "$got" != "$want" ]; then
    echo "FAIL $name: got '$got' (status $got_status), want '$want' (status $want_status)" >&2
    failed=$((failed + 1))
  fi
}

mkdir -p "$work/two/sub"
printf 'b\n' > "$work/two/b.ozen"
printf 'a\n' > "$work/two/sub/a.ozen"
printf 'not std\n' > "$work/two/README.md"
expect two-files "$work/two" 0 "$(printf '// file: b.ozen\nb\n// file: sub/a.ozen\na')"

mkdir -p "$work/empty"
expect empty-input "$work/empty" 1 ""

expect missing-folder "$work/missing" 1 ""

echo "test-concat-std: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
