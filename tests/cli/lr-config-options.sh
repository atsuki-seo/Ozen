#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
package
recipe recipes/gohan.ozen gohan
file conditions/today.ozen <<'OZEN'
options today {
  cooks: 2
}
OZEN
file conditions/typo.ozen <<'OZEN'
options typo {
  cokes: 2
}
OZEN
file conditions/none.ozen <<'OZEN'
kitchen spare {
}
OZEN
file conditions/pair.ozen <<'OZEN'
options first {
  cooks: 2
}
options second {
  cooks: 3
  serveAt: 30 min
}
OZEN
want "$("$ozen" debug schedule --options today | head -n 1)" "schedule gohan level=1 cooks=2" "by name, text"
want "$("$ozen" debug schedule --options conditions/today.ozen | head -n 1)" "schedule gohan level=1 cooks=2" "by path, text"
json=$("$ozen" check --format json --emit schedule --options today)
grep -q '"level":1' <<< "$json" || fail "by name, JSON: level"
grep -q '"cooks":2,' <<< "$json" || fail "by name, JSON: cooks"
out=$("$ozen" check --options typo 2>&1)
want "$?" 1 "an unknown field: status"
grep -q "error NAM013 unknownArgument .*typo.ozen:2:3-2:11 args=\\[\"Options\", \"cokes\"\\]" <<< "$out" || fail "an unknown field: text: $out"
"$ozen" check --format json --options typo 2>/dev/null | grep -q '"code":"NAM013"' || fail "an unknown field: JSON"
msg=$("$ozen" check --options today --kitchen today 2>&1)
want "$?" 2 "options are not a kitchen: status"
want "$msg" "cli: kitchen not found: today" "options are not a kitchen: message"
plan() {
  "$ozen" debug schedule "$@" 2>/dev/null | grep -e '^schedule' -e '^  total'
}
want "$(plan --options first)" "$(printf 'schedule gohan level=1 cooks=2\n  total 1380')" "two blocks, the first named"
want "$(plan --options second)" "$(printf 'schedule gohan level=1 cooks=3\n  total 1800')" "two blocks, the second named"
want "$(plan --options first -c 4)" "$(printf 'schedule gohan level=1 cooks=4\n  total 1380')" "two blocks, the first named, with a flag"
json=$("$ozen" check --format json --emit schedule --options second 2>/dev/null)
grep -q '"cooks":3,' <<< "$json" || fail "two blocks, the second named, JSON: cooks"
msg=$("$ozen" check --options conditions/pair.ozen 2>&1)
want "$?" 2 "a file with two blocks: status"
want "$msg" "cli: options not found in conditions/pair.ozen" "a file with two blocks: message"
msg=$("$ozen" check --options conditions/none.ozen 2>&1)
want "$?" 2 "a file without a block: status"
want "$msg" "cli: options not found in conditions/none.ozen" "a file without a block: message"
