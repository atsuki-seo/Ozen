#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
mkdir project checked
cd project || exit 1
package
recipe pantry.ozen lunch
file home.ozen <<'OZEN'
import pantry

menu lunch(people: 1) {
  let rice = make pantry.lunch
  serve main {
    plate perPerson on SoupBowl { rice }
  }
}
OZEN
for spec in "home.lunch" "--entry home.lunch"; do
  read -ra words <<< "$spec"
  "$ozen" bundle "${words[@]}" -o "$work/checked/lunch.ozen" > /dev/null 2>&1
  want "$?" 0 "bundle $spec status"
  grep -qx '  entry: demo.home.lunch' "$work/checked/lunch.ozen" || fail "bundle $spec: $(grep 'entry:' "$work/checked/lunch.ozen")"
  want "$(cd "$work/checked" && "$ozen" debug entry lunch.ozen 2>&1)" "entry menu lunch" "debug entry of the bundle of $spec"
  out=$(cd "$work/checked" && "$ozen" check lunch.ozen 2>&1)
  want "$?" 0 "check of the bundle of $spec status"
  grep -q ' NAM009 ' <<< "$out" && fail "check of the bundle of $spec: $out"
done
"$ozen" bundle pantry.lunch -o "$work/checked/rice.ozen" > /dev/null 2>&1
want "$?" 0 "bundle pantry.lunch status"
grep -qx '  entry: lunch' "$work/checked/rice.ozen" || fail "bundle pantry.lunch: $(grep 'entry:' "$work/checked/rice.ozen")"
