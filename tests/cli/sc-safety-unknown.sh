#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
file pork.ozen <<'OZEN'
recipe porkStrips {
  ingredients {
    pork: Prok 200 g
  }
  let sliced = pork |> cut(style: slice)
}
OZEN
out=$("$ozen" build --allow NAM pork.ozen 2>&1)
want "$?" 1 "build status"
want "$out" "build: 1 entries, 0 passed" "build output"
grep -q '"entry":"porkStrips","status":"error"' out/index.json || fail "build index: $(cat out/index.json 2>&1)"
grep -q '"code":"SAF008","name":"safetyUnknown","category":"SAF","severity":"error"' out/pork/diagnostics.json ||
  fail "build diagnostics: $(cat out/pork/diagnostics.json 2>&1)"
rm -rf out
out=$("$ozen" render --allow NAM pork.ozen 2>&1)
want "$?" 1 "render status"
grep -q 'error NAM001' <<< "$out" || fail "render output: $out"
[ -e out ] && fail "render wrote out/"
exit 0
