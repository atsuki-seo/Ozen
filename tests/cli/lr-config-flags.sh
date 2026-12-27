#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
package
file recipes/gohan.ozen <<'OZEN'
recipe gohan(servings: Count = 2) {
  ingredients {
    rice: 75 g per serving
    salt: [any amount]
  }
  let washed = rice |> wash
  let cooked = washed |> simmer(20 min)
  let seasoned = mix([cooked, salt])
}
OZEN
file recipes/teishoku.ozen <<'OZEN'
action trim(x: Food) -> x {
  uses hands, CuttingSurface; takes 4 min
  leaves: x on CuttingSurface
  waits: true
}
action stew(x: Food) -> x<doneness: done> {
  uses HeatSource<stovetop>, Pot; takes 20 min @unattended
}
action fold(x: Food) -> x {
  uses hands; takes 4 min; waits: true
}
recipe teishoku {
  ingredients {
    lettuce: Lettuce 100 g
    cabbage: Cabbage 100 g
    carrot: Carrot 1 pcs
  }
  let lettuce0 = fold(lettuce)
  let lettuce1 = trim(lettuce0)
  let cabbage0 = trim(cabbage)
  let cabbage1 = fold(cabbage0)
  let carrot0 = trim(carrot)
  let carrot1 = stew(carrot0)
}
OZEN
file kitchens/home.ozen <<'OZEN'
kitchen home {
  places {
    sink: Sink
  }
  tools {
    bowl: MixingBowl
  }
}
OZEN
file kitchens/line.ozen <<'OZEN'
kitchen line {
  places {
    stove: IHStove { burners: 1 }
  }
  tools {
    board: CuttingBoard { count: 2 }
    pot: Pot { count: 1 }
  }
}
OZEN
file conditions/all.ozen <<'OZEN'
options today {
  servings: 3
  cooks: 2
  serveAt: 30 min
  strict: off
}
options tidy {
  cleanup: none
}
options washes {
  cooks: 2
  prefer: [fewerWashes]
}
options tools {
  cooks: 2
  prefer: [fewerTools]
}
options lists {
  deny: [vagueAmount]
}
options empty {
}
OZEN

ir() {
  "$ozen" debug ir --entry gohan "$@" 2>/dev/null
}
schedule() {
  "$ozen" debug schedule --entry gohan "$@" 2>/dev/null
}
grep -q 'in rice : Rice 225 g' <<< "$(ir --options today)" || fail "servings of the block"
grep -q 'in rice : Rice 375 g' <<< "$(ir --options today -s 5)" || fail "-s against servings"
want "$(schedule --options today | head -n 1)" "schedule gohan level=1 cooks=2" "cooks of the block"
want "$(schedule --options today -c 4 | head -n 1)" "schedule gohan level=1 cooks=4" "-c against cooks"
want "$(schedule --options today | grep total)" "  total 1800" "serveAt of the block"
want "$(schedule --options today -t "60 min" | grep total)" "  total 3600" "-t against serveAt"

cleanup() {
  "$ozen" check --format json --emit schedule --entry gohan -k home "$@" 2>/dev/null | grep -o '"cleanup":"[A-Za-z]*"'
}
want "$(cleanup --options tidy)" '"cleanup":"none"' "cleanup of the block"
want "$(cleanup --options tidy --cleanup afterMeal)" '"cleanup":"afterMeal"' "--cleanup against cleanup"

plan() {
  "$ozen" debug schedule --entry teishoku -k line "$@" 2>/dev/null | grep '^  '
}
[ "$(plan --options washes)" != "$(plan --options tools)" ] || fail "the two preferences give one schedule"
want "$(plan --options washes --prefer fewerTools)" "$(plan --options tools)" "--prefer against prefer"

out=$("$ozen" check --entry gohan --options today 2>&1)
want "$?" 0 "strict: off in the block: status"
grep -q '^warning TYP003 vagueAmount ' <<< "$out" || fail "strict: off in the block: $out"
out=$("$ozen" check --entry gohan --options today --strict 2>&1)
want "$?" 1 "--strict against strict: off: status"
grep -q '^error TYP003 vagueAmount ' <<< "$out" || fail "--strict against strict: off: $out"

severity() {
  "$ozen" check --entry gohan --options lists "$@" 2>&1 | grep -o '^[a-z]* TYP003'
}
want "$(severity)" "error TYP003" "deny in the block"
want "$(severity --warn vagueAmount)" "warning TYP003" "--warn after the block's deny"
want "$(severity --allow vagueAmount)" "" "--allow after the block's deny"

level() {
  "$ozen" check --format json --entry gohan "$@" 2>/dev/null | grep -o '"level":[0-9]'
}
want "$(level)" '"level":0' "no options and no flag"
want "$(level --options empty)" '"level":1' "an empty block"
want "$(level -c 2)" '"level":1' "a condition flag"
want "$(level -t "30 min")" '"level":1' "-t alone"
want "$(level --cleanup none)" '"level":1' "--cleanup alone"
want "$(level --prefer fewerTools)" '"level":1' "--prefer alone"
want "$(level --strict)" '"level":0' "a flag that is not a condition"
want "$(level -k home)" '"level":2' "a kitchen"

file conditions/typo.ozen <<'OZEN'
options typo {
  cooks: 2
  serving: 3
}
OZEN
unknown() {
  "$ozen" check --entry gohan --options typo "$@" 2>&1 | grep '^error NAM013 unknownArgument .* args=\["Options", "serving"\]: '
}
want "$(unknown | grep -c conditions/typo.ozen:3:3-3:13)" 1 "an unknown field of the block"
want "$(unknown -s 5)" "$(unknown)" "an unknown field of the block with -s"
