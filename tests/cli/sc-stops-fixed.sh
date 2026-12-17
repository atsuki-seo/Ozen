#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
package
file soup.ozen <<'OZEN'
options home {
  cooks: 1 2
}
recipe soup {
  ingredients {
    dashi: 400 ml
  }
  let simmered = simmer(dashi, 5 min)
}
OZEN
out=$("$ozen" build --allow SYN 2>&1)
want "$?" 1 "build status"
want "$out" "build: 1 entries, 0 passed" "build output"
grep -q '"entry":"soup","status":"error"' out/index.json || fail "build index: $(cat out/index.json 2>&1)"
grep -q '"code":"SYN003","name":"unexpectedToken","category":"SYN","severity":"error"' out/soup/diagnostics.json ||
  fail "build diagnostics: $(cat out/soup/diagnostics.json 2>&1)"
rm -rf out
out=$("$ozen" render --allow SYN soup 2>&1)
want "$?" 1 "render status"
grep -q 'error SYN003' <<< "$out" || fail "render output: $out"
[ -e out ] && fail "render wrote out/"
out=$("$ozen" bundle --allow SYN -o soup.bundle.ozen 2>&1)
want "$?" 1 "bundle status"
grep -q 'error SYN003' <<< "$out" || fail "bundle output: $out"
[ -e soup.bundle.ozen ] && fail "bundle wrote soup.bundle.ozen"
exit 0
