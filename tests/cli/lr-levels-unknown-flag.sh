#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
recipe gohan.ozen gohan
for flag in --allow --warn --deny; do
  out=$("$ozen" check "$flag" QQQ gohan.ozen 2>&1)
  want "$?" 1 "$flag QQQ: status"
  grep -q 'NAM017 unknownDiagnostic .*"QQQ"' <<< "$out" || fail "$flag QQQ is not reported: $out"
  for known in LIN unusedValue strict; do
    out=$("$ozen" check "$flag" "$known" gohan.ozen 2>&1)
    grep -q 'NAM017' <<< "$out" && fail "$flag $known is reported: $out"
  done
done
out=$("$ozen" check --allow LIN --allow QQQ --warn ZZZ gohan.ozen 2>&1)
want "$(grep -c 'NAM017' <<< "$out")" 2 "each unknown name is reported once"
