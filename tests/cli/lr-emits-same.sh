#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
file soup.ozen <<'OZEN'
kitchen small {
  places {
    stove: IHStove { burners: 1 }
  }
  tools {
    pot: Pot
  }
  tableware {
    bowl: SoupBowl { count: 2 }
  }
}

recipe misoSoup(servings: Count = 4) @vessel(SoupBowl) {
  ingredients {
    tofu: 50 g per serving
    stock: Dashi 150 ml per serving
  }
  let soup = [tofu, stock] |> simmer(5 min)
}
OZEN

lines() {
  "$ozen" "$@" --kitchen small --entry misoSoup soup.ozen 2>/dev/null | grep -E '^(error|warning|info) '
}
listed() {
  "$ozen" check --format json "$@" --kitchen small --entry misoSoup soup.ozen 2>/dev/null |
    python3 -c 'import json,sys; print(json.dumps(json.load(sys.stdin)["diagnostics"]))'
}

checked=$(lines check)
want "$checked" "$(printf '%s\n%s\n%s\n%s\n%s' \
  'info ASM005 defaultServings soup.ozen:13:8-13:16 args=["4"]: No servings were given, so 4 were assumed' \
  'info ASM007 provisionalValue soup.ozen:13:38-13:55 args=["plate"]: The time to plate is a provisional value' \
  'error KIT003 vesselShortage soup.ozen:13:38-13:55 args=["SoupBowl", "4", "2"]: Not enough SoupBowl (needs 4, has 2)' \
  'info EST016 heatingNotJudged soup.ozen:18:14-18:44 args=["simmer", "Dashi", "done"]: simmer is not checked against the estimates for Dashi at done, for which they have no heating data; check that it is cooked through' \
  'info EST016 heatingNotJudged soup.ozen:18:14-18:44 args=["simmer", "Tofu", "done"]: simmer is not checked against the estimates for Tofu at done, for which they have no heating data; check that it is cooked through')" "check"
want "$(lines check --format text)" "$checked" "check --format text against check"
want "$(lines debug ir)" "$checked" "debug ir against check"
want "$(lines debug steps)" "$checked" "debug steps against check"
plain=$(listed) || fail "the JSON output is not read"
grep -q '"code": "KIT003"' <<< "$plain" || fail "check --format json lacks the vessel shortage"
want "$(listed --emit ir)" "$plain" "--emit ir against no --emit, as JSON"
