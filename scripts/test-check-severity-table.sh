#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0

mkdir -p "$work/std"
printf 'OZNI_DIAG(TYP001, TYP, dimension, ERROR)\nOZNI_DIAG(LIN001, LIN, leftoverPart, INFO)\nOZNI_DIAG(SCH012, SCH, durationUnknown, WARNING)\nOZNI_DIAG(SCH101, SCH, tooManyCooks, WARNING)\n' > "$work/reg.def"
printf 'type Options {\n  check SCH101 tooManyCooks: cooks <= 2 else warn\n}\n' > "$work/std/types.ozen"
printf 'severity\tA\tTYP:dimension\terror\tE\nseverity\tB\tLIN:leftoverPart\tinfo\tE\nseverity\tC\tSCH:tooManyCooks\twarning\tE\nseverity\tD\tSCH:washInserted\tinfo\tF\ncategory\tE\tTYP:dimension\t-\tD\n' > "$work/ex.txt"

expect() {
  local name=$1 want=$2 status=$3 got st
  shift 3
  cases=$((cases + 1))
  set +e
  got=$(python3 -B "$here/check-severity-table.py" "$@" 2>/dev/null | tail -n 1)
  st=$?
  set -e
  if [ "$got" != "$want" ] || [ "$st" -ne "$status" ]; then
    echo "FAIL $name: got '$got' ($st), want '$want' ($status)" >&2
    failed=$((failed + 1))
  fi
}

expect phase-e "severity: 3 examples, 0 mismatched; categories: 1 examples, 0 mismatched; std checks: 1 checks, 0 mismatched" 0 --phase E "$work/ex.txt" "$work/reg.def" "$work/std"
expect all-phases "severity: 4 examples, 1 mismatched; categories: 1 examples, 0 mismatched; std checks: 1 checks, 0 mismatched" 1 "$work/ex.txt" "$work/reg.def" "$work/std"
sed -i 's/LIN001, LIN, leftoverPart, INFO/LIN001, LIN, leftoverPart, WARNING/' "$work/reg.def"
expect wrong-severity "severity: 3 examples, 1 mismatched; categories: 1 examples, 0 mismatched; std checks: 1 checks, 0 mismatched" 1 --phase E "$work/ex.txt" "$work/reg.def" "$work/std"
sed -i 's/TYP001, TYP, dimension/TYP001, TYP, unitMismatch/' "$work/reg.def"
expect unregistered "severity: 3 examples, 2 mismatched; categories: 1 examples, 1 mismatched; std checks: 1 checks, 0 mismatched" 1 --phase E "$work/ex.txt" "$work/reg.def" "$work/std"
: > "$work/empty.txt"
expect empty-input "severity: 0 examples, 0 mismatched; categories: 0 examples, 0 mismatched; std checks: 1 checks, 0 mismatched" 1 "$work/empty.txt" "$work/reg.def" "$work/std"

std() {
  printf 'type Options {\n  check %s: cooks <= 2%s\n}\n' "$1" "$2" > "$work/std/types.ozen"
}
cp "$work/reg.def" "$work/reg-ok.def"
sed -i 's/LIN001, LIN, leftoverPart, WARNING/LIN001, LIN, leftoverPart, INFO/; s/TYP001, TYP, unitMismatch/TYP001, TYP, dimension/' "$work/reg-ok.def"
want_std() {
  expect "$1" "severity: 3 examples, 0 mismatched; categories: 1 examples, 0 mismatched; std checks: 1 checks, $2 mismatched" "$3" \
    --phase E "$work/ex.txt" "$work/reg-ok.def" "$work/std"
}
std "SCH101 tooManyCooks" " else warn"
want_std all-agree 0 0
std "SCH109 tooManyCooks" " else warn"
want_std code-unregistered 2 1
std "SCH101 tooFewCooks" " else warn"
want_std name-differs 1 1
std "SCH101 tooManyCooks" ""
want_std severity-differs 1 1
std "SCH012 tooManyCooks" " else warn"
want_std code-other-registered 2 1
std "SCH101 tooManyCooks" " else warn"
sed 's/SCH101, SCH, tooManyCooks/SCH101, LIN, tooManyCooks/' "$work/reg-ok.def" > "$work/reg-cat.def"
expect category-differs "severity: 3 examples, 1 mismatched; categories: 1 examples, 0 mismatched; std checks: 1 checks, 1 mismatched" 1 \
  --phase E "$work/ex.txt" "$work/reg-cat.def" "$work/std"
printf 'OZNI_DIAG(SCH102, SCH, tooManyPans, WARNING)\n' >> "$work/reg-ok.def"
want_std registry-without-check 1 1

echo "test-check-severity-table: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
