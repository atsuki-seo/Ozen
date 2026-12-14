#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
root=$(cd "$(dirname "$0")/../.." && pwd)
. "$(dirname "$0")/lib.sh"
es_version=$(sed -n 's/^ *version: *"\([^"]*\)".*/\1/p' "$root/estimates/package.ozen")
[ -n "$es_version" ] || fail "no version in estimates/package.ozen"
package
file soup.ozen <<'OZEN'
recipe onionSoup {
  ingredients {
    onion: 1 pcs
  }
  let soup = onion |> peel |> cut(dice, 10 mm) |> simmer(until: doneness >= done)
}
OZEN
"$ozen" build > /dev/null
want "$?" 0 "build status"
text=out/soup/ir.txt
want "$(grep -c '^estimates version=' "$text")" 1 "estimates lines"
want "$(tail -n 2 "$text" | head -n 1)" "estimates version=$es_version sources=provisional,unsourced" "line before the result line"
want "$(tail -n 1 "$text" | cut -d' ' -f1)" result "last line"
"$ozen" build --estimates off > /dev/null
want "$(grep -c '^estimates version=' "$text")" 0 "estimates lines with the estimates off"
