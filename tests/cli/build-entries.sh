#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
mkdir parsed many broken
cd parsed || exit 1
package
recipe soup.ozen soup
file odd.ozen <<'OZEN'
phrases ja """
recipe ghost {
}
"""
  recipe indented {
    ingredients {
      rice: 300 g
    }
    let washed = rice |> wash
    let cooked = washed |> simmer(20 min)
  }
OZEN
"$ozen" build > /dev/null 2>&1
grep -q '"entry":"indented"' out/index.json || fail "an indented recipe is not built: $(cat out/index.json)"
grep -q '"entry":"ghost"' out/index.json && fail "a recipe inside a string is built: $(cat out/index.json)"
want "$("$ozen" build --entry soup 2>&1 | tail -n 1)" "build: 1 entries, 1 passed" "build --entry soup"
grep -q '"entry":"indented"' out/index.json && fail "build --entry soup built another entry: $(cat out/index.json)"
before=$(cat out/index.json)
out=$("$ozen" build nosuch --format sarif 2>&1)
want "$?" 1 "build nosuch status"
want "$(head -n 1 <<< "$out")" 'error NAM010 noEntry odd.ozen:1:1-1:1 args=["nosuch"]: There is no menu or recipe to use as the entry' "build nosuch"
want "$(cat out/index.json)" "$before" "build nosuch keeps out/"
out=$("$ozen" build --entry nosuch 2>&1)
want "$?" 1 "build --entry nosuch status"
want "$(cat out/index.json)" "$before" "build --entry nosuch keeps out/"
cd ../many || exit 1
package
for i in $(seq -w 1 66); do recipe "r$i.ozen" "r$i"; done
want "$("$ozen" build 2>&1 | tail -n 1)" "build: 66 entries, 66 passed" "build of 66 entries"
cd ../broken || exit 1
package
recipe soup.ozen soup
printf 'recipe broken {\n' > broken.ozen
mkdir out
touch out/keep
out=$("$ozen" build 2>&1)
want "$?" 1 "build with a syntax error status"
[[ $(head -n 1 <<< "$out") == "error SYN"* ]] || fail "build with a syntax error: $out"
[ -e out/keep ] || fail "build with a syntax error cleared out/"
[ ! -e out/index.json ] || fail "build with a syntax error wrote out/index.json"
