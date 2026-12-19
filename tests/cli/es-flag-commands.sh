#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
package
recipe rice.ozen plainRice
judged rice.ozen
on_of() { grep -oE '"estimates":\{"on":(true|false)' "$1" | sed 's/.*://'; }
"$ozen" check --format json --estimates off rice > check.json
want "$?" 0 "check status"
want "$(on_of check.json)" false "check"
"$ozen" build --estimates off > /dev/null
want "$?" 0 "build status"
want "$(on_of out/rice/diagnostics.json)" false "build"
"$ozen" build --estimates on > /dev/null
want "$(on_of out/rice/diagnostics.json)" true "build with on"
file node.sh <<'SH'
#!/bin/sh
cat
SH
chmod +x node.sh
OZEN_NODE=./node.sh "$ozen" render --estimates off rice.ozen > render.json
want "$?" 0 "render status"
want "$(on_of render.json)" false "render"
mkdir -p bundles
"$ozen" bundle --estimates off --entry plainRice -o bundles/off.txt > /dev/null
want "$?" 0 "bundle status"
"$ozen" bundle --entry plainRice -o bundles/on.txt > /dev/null
cmp -s bundles/on.txt bundles/off.txt || fail "bundle differs with the estimates off"
for sub in ir schedule; do
  "$ozen" debug "$sub" --estimates off rice.ozen > off.txt
  want "$?" 0 "debug $sub status"
  "$ozen" debug "$sub" rice.ozen > on.txt
  cmp -s on.txt off.txt || fail "debug $sub differs with the estimates off"
done
file soup.ozen <<'OZ'
recipe onionSoup {
  ingredients {
    onion: 1 pcs
  }
  let soup = onion |> peel |> cut(dice, 10 mm) |> simmer(until: doneness >= done)
}
OZ
count() { echo "$(grep -c ' ASM010 ' <<<"$1") $(grep -c ' SCH012 ' <<<"$1")"; }
for sub in ir schedule steps requires record; do
  want "$(count "$("$ozen" debug "$sub" soup.ozen 2>&1)")" "1 0" "ASM010 and SCH012 of debug $sub"
  want "$(count "$("$ozen" debug "$sub" --estimates off soup.ozen 2>&1)")" "0 1" "ASM010 and SCH012 of debug $sub with the estimates off"
done
