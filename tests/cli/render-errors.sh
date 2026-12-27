#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
printf '#!/bin/sh\ncat > "$PWD/node-ran.json"\n' > node.sh
chmod +x node.sh
export OZEN_NODE="$work/node.sh"

same_as_check() {
  local name=$1 render_args=() check_args=() out err status want_out
  shift
  while [ "$1" != -- ]; do render_args+=("$1"); shift; done
  shift
  check_args=("$@")
  rm -f node-ran.json
  out=$("$ozen" render "${render_args[@]}" 2> err.txt)
  status=$?
  err=$(cat err.txt)
  want_out=$("$ozen" check "${check_args[@]}" 2> /dev/null)
  want "$status" 1 "$name status"
  want "$out" "$want_out" "$name output"
  want "$err" "" "$name standard error"
  [ ! -e node-ran.json ] || fail "$name started node"
}

file typed.ozen <<'OZEN'
recipe soup {
  ingredients {
    rice: 300 g
  }
  let washed = rice |> wash
  let cooked = washed |> simmer(20 g)
}
OZEN
same_as_check "type error" typed.ozen -- --entry soup typed.ozen
grep -q '^error TYP001 ' <<< "$("$ozen" render typed.ozen 2> /dev/null)" || fail "type error: no TYP001 line"

file allergen.ozen <<'OZEN'
ingredient UdonB : Noodle, Allergen<wheat> {
  axes: doneness, form, surface, temp
  initial: { form: clumped, temp: room }
  leaves: allergen
}
recipe udon(servings: 1) {
  ingredients { noodles: UdonB 200 g, boilingWater: Water 1 L }
  let boiled = noodles |> boil(boilWater(boilingWater), 3 min)
}
menu lunch(people: 1) {
  let bowl = make udon
  serve main { plate perPerson on Bowl { bowl } }
}
options wheatFree {
  diners: [Diner { allergies: [wheat] }]
}
OZEN
same_as_check "safety error" --options wheatFree allergen.ozen -- --options wheatFree --entry lunch allergen.ozen
grep -q '^error SAF004 ' <<< "$("$ozen" render --options wheatFree allergen.ozen 2> /dev/null)" \
  || fail "safety error: no SAF004 line"
same_as_check "unknown entry" --entry nosuch typed.ozen -- --entry nosuch typed.ozen
grep -q '^error NAM010 ' <<< "$("$ozen" render --entry nosuch typed.ozen 2> /dev/null)" \
  || fail "unknown entry: no NAM010 line"

mkdir project
cd project || exit 1
package
cp ../typed.ozen soup.ozen
same_as_check "module target" soup -- --entry soup
cd .. || exit 1

rm -f node-ran.json
"$ozen" render allergen.ozen > /dev/null
want "$?" 0 "no error status"
[ -e node-ran.json ] || fail "no error: node was not started"
