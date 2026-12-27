#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
printf '#!/bin/sh\ncat\n' > node.sh
chmod +x node.sh
mkdir pkg
cd pkg || exit 1
package
recipe soup.ozen soup
recipe stew.ozen stew
recipe side/lunch.ozen lunch
recipe ../outside/solo.ozen solo

run() { "$ozen" "$@" 2>&1; echo "exit $?"; }
out=$("$ozen" bundle soup.ozen -o "$work/relative.ozen" 2>&1) || fail "bundle soup.ozen: $out"
"$ozen" build soup.ozen > "$work/relative.txt" 2>&1 || fail "build soup.ozen"
cp out/index.json "$work/relative.json"
for form in "$work/pkg/soup.ozen" ../pkg/soup.ozen side/../soup.ozen; do
  for cmd in check "check --format json" "debug entry" "debug ir"; do
    read -ra c <<< "$cmd"
    want "$(run "${c[@]}" "$form")" "$(run "${c[@]}" soup.ozen)" "ozen $cmd $form"
  done
  got=$(OZEN_NODE="$work/node.sh" "$ozen" render "$form" 2>&1 | grep -o '"entry":"[^"]*"' | head -n 1)
  want "$got" '"entry":"soup"' "ozen render $form"
  rm -f "$work/form.ozen"
  "$ozen" bundle "$form" -o "$work/form.ozen" > /dev/null 2>&1
  cmp -s "$work/relative.ozen" "$work/form.ozen" || fail "ozen bundle $form writes another bundle than bundle soup.ozen"
  want "$("$ozen" build "$form" 2>&1)" "$(cat "$work/relative.txt")" "ozen build $form"
  cmp -s "$work/relative.json" out/index.json || fail "ozen build $form writes another index than build soup.ozen"
done
want "$(run debug entry "$work/pkg/side/lunch.ozen")" "entry recipe lunch
exit 0" "ozen debug entry of side/lunch.ozen by its absolute path"
want "$(run debug entry ../outside/solo.ozen)" 'error NAM010 noEntry package.ozen:1:1-1:1 args=["../outside/solo.ozen"]: There is no menu or recipe to use as the entry
--> package.ozen:1
 | package demo {
 | ^
result error errors=1 warnings=0 infos=0
exit 1' "ozen debug entry of a file outside the package"
exit 0
