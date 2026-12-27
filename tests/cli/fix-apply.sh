#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
file soup.ozen <<'OZEN'
recipe soup {
  ingredients {
    onion: 1 pcs
    water: 400 ml
  }
  let onionCut = onion |> cut(slice, 3 mm)
  let soup = [water, onionCut] |> simmer(10 min)
}
OZEN
"$ozen" fix soup.ozen
want "$?" 0 "fix status"
grep -q 'onion |> peel |> cut' soup.ozen || fail "fix did not write the subject-first peel"
"$ozen" check soup.ozen > /dev/null
want "$?" 0 "check after fix"
