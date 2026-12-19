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
  let soup = simmer([tofu, stock], 5 min)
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
  'info ASM005 defaultServings soup.ozen:13:8-13:16 args=["4"]: default servings' \
  'info ASM007 provisionalValue soup.ozen:13:38-13:55 args=["plate"]: provisional value' \
  'error KIT003 vesselShortage soup.ozen:13:38-13:55 args=["SoupBowl", "4", "2"]: vessel shortage' \
  'info EST016 heatingNotJudged soup.ozen:18:14-18:42 args=["simmer", "Dashi", "done"]: heating not judged' \
  'info EST016 heatingNotJudged soup.ozen:18:14-18:42 args=["simmer", "Tofu", "done"]: heating not judged')" "check"
want "$(lines check --format text)" "$checked" "check --format text against check"
want "$(lines debug ir)" "$checked" "debug ir against check"
want "$(lines debug steps)" "$checked" "debug steps against check"
plain=$(listed) || fail "the JSON output is not read"
grep -q '"code": "KIT003"' <<< "$plain" || fail "check --format json lacks the vessel shortage"
want "$(listed --emit ir)" "$plain" "--emit ir against no --emit, as JSON"
