#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
package
file broth.ozen <<'OZEN'
recipe broth {
  ingredients {
    water: 200 ml
  }
  let warmed = warm(water)
}
OZEN
"$ozen" build > /dev/null 2>&1
want "$?" 0 "build without --record"
rm -rf out
"$ozen" build --record > /dev/null 2>&1
want "$?" 1 "build status"
grep -q '"code":"REC003"' out/broth/diagnostics.json || fail "build lacks REC003"
msg=$("$ozen" render --record --kind recipe --lang en broth 2>&1)
want "$?" 1 "render status"
grep -q 'REC003 servingsMissing' <<< "$msg" || fail "render lacks REC003: $msg"
for sub in ir schedule; do
  msg=$("$ozen" debug $sub --record broth.ozen 2>&1)
  want "$?" 1 "debug $sub status"
  grep -q 'REC003 servingsMissing' <<< "$msg" || fail "debug $sub lacks REC003"
done
