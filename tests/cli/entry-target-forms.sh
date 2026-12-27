#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
printf '#!/bin/sh\ncat\n' > node.sh
chmod +x node.sh
mkdir project
cd project || exit 1
package
recipe soup.ozen soup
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
entry_of() { grep -o '"entry":"[^"]*"' | head -n 1; }
for t in soup soup.soup menus.meals.brunch; do
  name=${t##*.}
  want "$("$ozen" debug entry "$t" 2>&1)" "entry recipe $name" "debug entry $t"
  want "$("$ozen" check --format json "$t" | entry_of)" "\"entry\":\"$name\"" "check $t"
  want "$(OZEN_NODE="$work/node.sh" "$ozen" render "$t" | entry_of)" "\"entry\":\"$name\"" "render $t"
  want "$("$ozen" debug ir "$t" | head -n 1)" "ir $name" "debug ir $t"
  "$ozen" bundle "$t" -o "$work/$t.bundle" > /dev/null 2>&1
  want "$?" 0 "bundle $t status"
  grep -qx "  entry: $name" "$work/$t.bundle" || fail "bundle $t: $(grep 'entry:' "$work/$t.bundle")"
done
want "$("$ozen" check soup 2>&1)" "$("$ozen" check --entry soup 2>&1)" "check soup and check --entry soup"
want "$("$ozen" check menus.meals.brunch 2>&1)" "$("$ozen" check --entry brunch 2>&1)" "check menus.meals.brunch"
want "$("$ozen" check menus.meals --entry lunch 2>&1)" "$("$ozen" check --entry menus.meals.lunch 2>&1)" \
  "check menus.meals --entry lunch"
both='error NAM009 ambiguousEntry menus/meals.ozen:1:1-1:1 args=["side.lunch", "side.lunch.special"]: There are several entries (side.lunch, side.lunch.special); choose one with --entry'
for cmd in check "debug entry" "debug ir" bundle; do
  read -ra words <<< "$cmd"
  out=$("$ozen" "${words[@]}" side.lunch 2>&1)
  want "$?" 1 "$cmd side.lunch status"
  want "$(head -n 1 <<< "$out")" "$both" "$cmd side.lunch"
done
