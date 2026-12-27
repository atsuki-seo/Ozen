#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
printf '#!/bin/sh\ncat\n' > node.sh
chmod +x node.sh
mkdir project field
cd project || exit 1
package
recipe zsoup.ozen zsoup
file dinner.ozen <<'OZEN'
import zsoup.{zsoup}

menu dinner(people: 2) {
  let soupBowl = make zsoup
  serve main {
    plate perPerson on SoupBowl { soupBowl }
  }
}
OZEN
entry_of() { grep -o '"entry":"[^"]*"' | head -n 1; }
want "$("$ozen" debug entry 2>&1)" "entry menu dinner" "debug entry"
want "$(OZEN_NODE="$work/node.sh" "$ozen" render | entry_of)" '"entry":"dinner"' "render"
"$ozen" bundle -o "$work/dinner.bundle" > /dev/null 2>&1
grep -qx '  entry: dinner' "$work/dinner.bundle" || fail "bundle: $(grep 'entry:' "$work/dinner.bundle")"
want "$("$ozen" check --format json | entry_of)" "" "check without a spec names no entry"
sed 's/dinner/lunch/' dinner.ozen > lunch.ozen
both='error NAM009 ambiguousEntry dinner.ozen:1:1-1:1 args=["dinner", "lunch"]: There are several entries (dinner, lunch); choose one with --entry'
want "$("$ozen" debug entry 2>&1 | head -n 1)" "$both" "debug entry of two menus"
want "$("$ozen" bundle -o "$work/two.bundle" 2>&1 | head -n 1)" "$both" "bundle of two menus"
[ ! -e "$work/two.bundle" ] || fail "bundle of two menus wrote a bundle"
cd ../field || exit 1
file meal.ozen <<'OZEN'
bundle {
  std: "0.1.0"
  entry: soup
  from: book "1.0.0"
}

module book.meal {
recipe soup {
  ingredients {
    dashi: 400 ml
  }
  let simmered = dashi |> simmer(5 min)
}

recipe rice {
  ingredients {
    rice: 300 g
  }
  let washed = rice |> wash
  let cooked = washed |> simmer(20 min)
}
}
OZEN
want "$("$ozen" debug entry meal.ozen 2>&1)" "entry recipe soup" "debug entry of the field"
want "$("$ozen" check --format json meal.ozen | entry_of)" '"entry":"soup"' "check of the field"
want "$(OZEN_NODE="$work/node.sh" "$ozen" render meal.ozen | entry_of)" '"entry":"soup"' "render of the field"
want "$("$ozen" debug entry --entry rice meal.ozen 2>&1)" "entry recipe rice" "debug entry --entry over the field"
want "$("$ozen" check --format json --entry rice meal.ozen | entry_of)" '"entry":"rice"' "check --entry over the field"
want "$(OZEN_NODE="$work/node.sh" "$ozen" render --entry rice meal.ozen | entry_of)" '"entry":"rice"' \
  "render --entry over the field"
