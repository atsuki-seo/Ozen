#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0

check() {
  local name=$1 cond=$2
  cases=$((cases + 1))
  if ! eval "$cond"; then
    echo "FAIL $name: $cond" >&2
    sed 's/^/  /' "$work/out" >&2
    failed=$((failed + 1))
  fi
}

fixture() {
  local r=$1 cfg=$2 tests=$3 unit=$4
  mkdir -p "$r/scripts" "$r/core/tests/unit" "$r/build/$cfg" "$r/tests/golden/b" "$r/tests/golden/a"
  cp "$here/run-unit.sh" "$r/scripts/" 2>/dev/null
  printf '#!/bin/sh\n[ -f "$1" ]\n' > "$r/core/tests/check-symbols.sh"
  printf '/* tests */\n' > "$r/core/tests/unit/tests.def"
  for t in $tests; do printf 'OZN_TEST(%s)\n' "$t" >> "$r/core/tests/unit/tests.def"; done
  : > "$r/build/$cfg/libozen.a"
  printf '#!/bin/sh\n%s\n' "$unit" > "$r/build/$cfg/ozen_unit"
  printf '#!/bin/sh\nexit 0\n' > "$r/build/$cfg/ozen_stdcheck_test"
  chmod +x "$r/build/$cfg/ozen_unit" "$r/build/$cfg/ozen_stdcheck_test"
  printf 'x\n' > "$r/tests/golden/b/two.ozen"; printf 'x\n' > "$r/tests/golden/a/one.ozen"; printf 'x\n' > "$r/tests/golden/a/one.out"
}
run() {
  local r=$1 cfg=$2
  "$r/scripts/run-unit.sh" "$r/build/$cfg" > "$work/out" 2>&1
  status=$?
  last=$(tail -n 1 "$work/out")
}

r=$work/pass; fixture "$r" core-gcc-release "one two" 'exit 0'
run "$r" core-gcc-release
check all-pass '[ "$status" -eq 0 ] && [ "$last" = "unit: 4 tests, 0 failed" ]'

r=$work/fail; fixture "$r" core-gcc-release "one two" '[ "$1" = two ] || exit 0; printf "l1\nl2\nl3\nl4\nl5\nl6\nl7\n"; exit 1'
run "$r" core-gcc-release
check one-fails '[ "$status" -eq 1 ] && [ "$last" = "unit: 4 tests, 1 failed" ] && grep -qx "FAIL two" "$work/out" &&
  grep -qx "l3" "$work/out" && grep -qx "l7" "$work/out" && ! grep -qx "l2" "$work/out"'

r=$work/empty; fixture "$r" core-gcc-release "" 'exit 0'
run "$r" core-gcc-release
check empty-input '[ "$status" -ne 0 ] && grep -q "no OZN_TEST" "$work/out"'

detects='case "$1" in arena_poison_detects | stack_return_detects) exit 1 ;; esac; exit 0'
r=$work/san; fixture "$r" core-clang-debug-san "one arena_poison_detects stack_return_detects" "$detects"
run "$r" core-clang-debug-san
check will-fail-san '[ "$status" -eq 0 ] && [ "$last" = "unit: 5 tests, 0 failed" ]'

r=$work/rel; fixture "$r" core-clang-release "one arena_poison_detects" "$detects"
run "$r" core-clang-release
check will-fail-release '[ "$status" -eq 1 ] && grep -qx "FAIL arena_poison_detects" "$work/out"'

r=$work/passes; fixture "$r" core-gcc-debug-san "one arena_poison_detects" 'exit 0'
run "$r" core-gcc-debug-san
check will-fail-passes '[ "$status" -eq 1 ] && [ "$last" = "unit: 4 tests, 1 failed" ] && grep -qx "FAIL arena_poison_detects" "$work/out"'

r=$work/span; fixture "$r" core-gcc-release "one span_nesting" '[ "$1" = span_nesting ] && printf "%s\n" "$@" > "$(dirname "$0")/args"; exit 0'
run "$r" core-gcc-release
want=$(printf '%s\n' span_nesting "$r/tests/golden/a/one.ozen" "$r/tests/golden/b/two.ozen")
check span-nesting-args '[ "$status" -eq 0 ] && [ "$(cat "$r/build/core-gcc-release/args")" = "$want" ]'

r=$work/list; fixture "$r" core-gcc-debug-san "one span_nesting" 'exit 0'
"$r/scripts/run-unit.sh" --list > "$work/out" 2>&1
check list "[ \"\$(cat \"\$work/out\")\" = \"\$(printf '%s\n' 'symbols_prefixed sh core/tests/check-symbols.sh libozen.a' \
  'one ozen_unit one' 'span_nesting ozen_unit span_nesting tests/golden/**/*.ozen' 'std_check_other_std ozen_stdcheck_test' \
  'will_fail_with_sanitizers arena_poison_detects stack_return_detects')\" ]"

echo "test-run-unit: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
