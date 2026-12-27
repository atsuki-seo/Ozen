#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
printf '#!/bin/sh\ncat\n' > node.sh
chmod +x node.sh
mkdir project
cd project || exit 1
package
recipe soup.ozen soup
recipe rice.ozen rice
line='error NAM010 noEntry package.ozen:1:1-1:1 args=["nosuch"]: There is no menu or recipe to use as the entry'
for cmd in check build bundle "debug entry" "debug ir" "debug schedule" "debug steps" "debug requires" "debug record" \
  "debug definitions"; do
  read -ra words <<< "$cmd"
  out=$("$ozen" "${words[@]}" nosuch 2>&1)
  want "$?" 1 "$cmd nosuch status"
  want "$(head -n 1 <<< "$out")" "$line" "$cmd nosuch"
done
for flags in "check --entry nosuch" "bundle --entry nosuch" "debug entry --entry nosuch" "check rice --entry nosuch"; do
  read -ra words <<< "$flags"
  out=$("$ozen" "${words[@]}" 2>&1)
  want "$?" 1 "$flags status"
  want "$(head -n 1 <<< "$out")" "$line" "$flags"
done
out=$(OZEN_NODE="$work/node.sh" "$ozen" render nosuch 2>&1)
want "$?" 1 "render nosuch status"
grep -q 'NAM010' <<< "$out" || fail "render nosuch: $out"
out=$("$ozen" check nosuch --format json 2>&1)
want "$?" 1 "check nosuch --format json status"
want "${out:0:1}" "{" "check nosuch --format json prints a result"
grep -q '"code":"NAM010"' <<< "$out" || fail "check nosuch --format json: $out"
out=$("$ozen" check --entry nosuch --format sarif 2>&1)
want "$?" 1 "check --entry nosuch --format sarif status"
grep -q '"ruleId":"NAM010"' <<< "$out" || fail "check --entry nosuch --format sarif: $out"
