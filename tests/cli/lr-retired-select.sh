#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
recipe gohan.ozen gohan
plain=$("$ozen" check gohan.ozen 2>&1)
want "$?" 0 "plain status"
for name in parallelConsume quotePlacement spliceOutsideQuote macroBody undefinedInMacro spliceNotName whereUnsatisfied; do
  for flag in --allow --warn --deny; do
    out=$("$ozen" check "$flag" "$name" gohan.ozen 2>&1)
    want "$?" 0 "$flag $name status"
    want "$out" "$plain" "$flag $name output"
  done
done
out=$("$ozen" check --deny noSuchDiagnostic gohan.ozen 2>&1)
want "$?" 1 "unknown name status"
grep -q 'NAM017 unknownDiagnostic .*"noSuchDiagnostic"' <<< "$out" || fail "an unknown name is not reported: $out"
