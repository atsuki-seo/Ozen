#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
mkdir good bad
cd good || exit 1
package
recipe soup.ozen soup
cd ../bad || exit 1
package
file soup.ozen <<'OZEN'
import nosuch.{salt}

recipe soup {
  ingredients {
    dashi: 400 ml
  }
  let simmered = dashi |> simmer(5 min)
}
OZEN
cd .. || exit 1
for cmd in steps requires ir schedule record definitions modules entry; do
  (cd good && "$ozen" debug "$cmd" > /dev/null 2>&1)
  want "$?" 0 "debug $cmd without an error"
  (cd bad && "$ozen" debug "$cmd" > /dev/null 2>&1)
  want "$?" 1 "debug $cmd with an error"
done
for cmd in steps requires ir schedule record; do
  out=$(cd good && "$ozen" debug "$cmd" --entry nosuch 2>&1)
  want "$?" 1 "debug $cmd --entry nosuch"
  grep -q '^error NAM010 noEntry ' <<< "$out" || fail "debug $cmd --entry nosuch: $out"
done
"$ozen" debug ast good/soup.ozen > /dev/null 2>&1
want "$?" 0 "debug ast without an error"
printf 'recipe {\n' > broken.ozen
"$ozen" debug ast broken.ozen > /dev/null 2>&1
want "$?" 1 "debug ast with a syntax error"
"$ozen" debug std-check > /dev/null 2>&1
want "$?" 0 "debug std-check"
out=$("$ozen" debug std-check --fail-alloc-at 5 2>&1)
want "$?" 1 "debug std-check --fail-alloc-at 5"
grep -q '^result error ' <<< "$out" || fail "debug std-check --fail-alloc-at 5: $out"
