#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

usage() { echo "usage: $0 BUILD-DIR | --list" >&2; exit 2; }
[ $# -eq 1 ] || usage
root=$(cd "$(dirname "$0")/.." && pwd)
def=$root/core/tests/unit/tests.def
will_fail="arena_poison_detects stack_return_detects"

mapfile -t names < <(sed -nE 's/^OZN_TEST\(([a-z0-9_]+)\)$/\1/p' "$def" 2>/dev/null)
[ ${#names[@]} -gt 0 ] || { echo "run-unit: no OZN_TEST line in $def" >&2; exit 1; }

if [ "$1" = --list ]; then
  echo "symbols_prefixed sh core/tests/check-symbols.sh libozen.a"
  for t in "${names[@]}"; do
    if [ "$t" = span_nesting ]; then echo "$t ozen_unit $t tests/golden/**/*.ozen"; else echo "$t ozen_unit $t"; fi
  done
  echo "std_check_other_std ozen_stdcheck_test"
  echo "will_fail_with_sanitizers $will_fail"
  exit 0
fi
dir=$(cd "$1" 2>/dev/null && pwd) || { echo "run-unit: no folder $1" >&2; exit 2; }
san=0
case "$dir" in *-san) san=1 ;; esac
mapfile -t golden < <(find "$root/tests/golden" -name '*.ozen' 2>/dev/null | LC_ALL=C sort)

n=0
bad=0
one() {
  local name=$1 out st expect=0
  shift
  n=$((n + 1))
  [ "$san" -eq 1 ] && case " $will_fail " in *" $name "*) expect=1 ;; esac
  out=$(cd "$dir" && "$@" 2>&1)
  st=$?
  if { [ "$expect" -eq 0 ] && [ "$st" -ne 0 ]; } || { [ "$expect" -eq 1 ] && [ "$st" -eq 0 ]; }; then
    bad=$((bad + 1))
    echo "FAIL $name"
    [ "$expect" -eq 1 ] && echo "exit 0, but the test is marked WILL_FAIL in this configuration"
    tail -n 5 <<< "$out"
  fi
}
one symbols_prefixed sh "$root/core/tests/check-symbols.sh" "$dir/libozen.a"
for t in "${names[@]}"; do
  if [ "$t" = span_nesting ]; then one "$t" "$dir/ozen_unit" "$t" "${golden[@]}"; else one "$t" "$dir/ozen_unit" "$t"; fi
done
one std_check_other_std "$dir/ozen_stdcheck_test"
echo "unit: $n tests, $bad failed"
[ "$n" -ge 1 ] && [ "$bad" -eq 0 ]
