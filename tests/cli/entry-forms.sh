#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
package
recipe menus/dinner.ozen dinner
file menus/meals.ozen <<'OZEN'
recipe lunch {
  ingredients {
    rice: 300 g
  }
  let washed = rice |> wash
  let cooked = washed |> simmer(20 min)
}
recipe brunch {
  ingredients {
    rice: 200 g
  }
  let washed = rice |> wash
  let cooked = washed |> simmer(20 min)
}
OZEN
recipe side.ozen lunch
recipe side/lunch.ozen special
check() {
  out=$("$ozen" build "$@" 2>&1 | tail -n 1)
  want "$out" "build: 1 entries, 1 passed" "build $*"
  [ -f "out/$dir/schedule.json" ] || fail "build $*: no out/$dir/schedule.json"
  rm -rf out
}
dir=menus/dinner check menus.dinner
dir=menus/meals/lunch check menus.meals.lunch
dir=menus/dinner check menus/dinner.ozen
dir=menus/meals/brunch check menus/meals.ozen --entry brunch
out=$("$ozen" build side.lunch 2>&1)
want "$?" 1 "build side.lunch status"
want "$(head -n 1 <<< "$out")" 'error NAM009 ambiguousEntry menus/dinner.ozen:1:1-1:1 args=["side.lunch", "side.lunch.special"]: There are several entries (side.lunch, side.lunch.special); choose one with --entry' "build side.lunch"
[ ! -e out ] || fail "build side.lunch wrote out/"
dir=side check side.lunch --entry lunch
dir=side/lunch check side.lunch.special
