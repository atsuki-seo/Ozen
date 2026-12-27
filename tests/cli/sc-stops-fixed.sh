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
  let simmered = dashi |> simmer(5 min)
}
OZEN
out=$("$ozen" build --allow SYN 2>&1)
want "$?" 1 "build status"
grep -q '^error SYN003 unexpectedToken soup.ozen:' <<< "$out" || fail "build output: $out"
[ -e out ] && fail "build wrote out/"
out=$("$ozen" render --allow SYN soup 2>&1)
want "$?" 1 "render status"
grep -q 'error SYN003' <<< "$out" || fail "render output: $out"
[ -e out ] && fail "render wrote out/"
out=$("$ozen" bundle --allow SYN -o soup.bundle.ozen 2>&1)
want "$?" 1 "bundle status"
grep -q 'error SYN003' <<< "$out" || fail "bundle output: $out"
[ -e soup.bundle.ozen ] && fail "bundle wrote soup.bundle.ozen"
exit 0
