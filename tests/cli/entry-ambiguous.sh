#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
package
file menus/meals.ozen <<'OZEN'
recipe lunch {
  ingredients {
    rice: 300 g
  }
  let washed = rice |> wash
}
recipe brunch {
  ingredients {
    rice: 200 g
  }
  let washed = rice |> wash
}
OZEN
line='error NAM009 ambiguousEntry menus/meals.ozen:1:1-1:1 args=["menus.meals.brunch", "menus.meals.lunch"]: There are several entries (menus.meals.brunch, menus.meals.lunch); choose one with --entry'
for cmd in build check bundle "debug entry"; do
  read -ra words <<< "$cmd"
  msg=$("$ozen" "${words[@]}" menus.meals 2>&1)
  want "$?" 1 "$cmd status"
  want "$(head -n 1 <<< "$msg")" "$line" "$cmd message"
done
[ ! -e out ] || fail "build menus.meals wrote out/"
