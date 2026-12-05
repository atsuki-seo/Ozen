#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/fuzz-core.sh"

cases=0
failed=0

logs() {
  local dir runs=$1 seeds=$2 i
  dir=$(mktemp -d)
  mkdir -p "$dir/artifacts" "$dir/seed-parse"
  for i in $(seq 1 "$seeds"); do echo "$i" > "$dir/seed-parse/$i.ozen"; done
  [ "$runs" = none ] || printf '#0\tINITED\nDone %s runs in 600 second(s)\n' "$runs" > "$dir/fuzz-parse.log"
  printf '%s\n' "$dir"
}

expect() {
  local name=$1 dir=$2 want_last=$3 want_status=$4 got got_status
  cases=$((cases + 1))
  set +e
  got=$(OZN_FUZZ_TARGETS=parse "$checker" --judge "$dir" 2>/dev/null | tail -n 1)
  got_status=$?
  set -e
  if [ "$got" != "$want_last" ] || [ "$got_status" -ne "$want_status" ]; then
    echo "FAIL $name: got '$got' (status $got_status), want '$want_last' (status $want_status)" >&2
    failed=$((failed + 1))
  fi
  rm -rf "$dir"
}

d=$(logs 12 10)
expect more-than-seeds "$d" "fuzz-parse: 12 execs in 600 s, 10 seeds, 0 crashes, 0 leaks, 0 timeouts" 0

d=$(logs 11 10)
expect seeds-plus-one "$d" "fuzz-parse: 11 execs in 600 s, 10 seeds, 0 crashes, 0 leaks, 0 timeouts" 1

d=$(logs none 10)
expect missing-log "$d" "fuzz-parse: 0 execs in 0 s, 10 seeds, 0 crashes, 0 leaks, 0 timeouts" 1

d=$(logs 500 10); : > "$d/artifacts/parse-crash-1"
expect crash "$d" "fuzz-parse: 500 execs in 600 s, 10 seeds, 1 crashes, 0 leaks, 0 timeouts" 1

d=$(logs none 0)
expect empty-input "$d" "fuzz-parse: 0 execs in 0 s, 0 seeds, 0 crashes, 0 leaks, 0 timeouts" 1

echo "test-fuzz-core: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
