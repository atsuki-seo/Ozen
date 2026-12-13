#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
recipe gohan.ozen gohan
for name in parallelConsume quotePlacement spliceOutsideQuote macroBody undefinedInMacro spliceNotName whereUnsatisfied softBeforeHard untilTime; do
  for flag in --allow --warn --deny; do
    out=$("$ozen" check "$flag" "$name" gohan.ozen 2>&1)
    want "$?" 1 "$flag $name status"
    grep -q "NAM017 unknownDiagnostic .*\"$name\"" <<< "$out" || fail "$flag $name is not reported: $out"
  done
done
out=$("$ozen" check --deny noSuchDiagnostic gohan.ozen 2>&1)
want "$?" 1 "unknown name status"
grep -q 'NAM017 unknownDiagnostic .*"noSuchDiagnostic"' <<< "$out" || fail "an unknown name is not reported: $out"
