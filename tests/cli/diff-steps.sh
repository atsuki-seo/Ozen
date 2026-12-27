#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
file before.ozen <<'OZEN'
recipe soup {
  ingredients {
    water: 400 ml
  }
  let soup = water |> simmer(10 min)
}
OZEN
file after.ozen <<'OZEN'
recipe soup {
  ingredients {
    water: 400 ml
  }
  let soup = water |> simmer(20 min)
}
OZEN
"$ozen" diff before.ozen after.ozen > out.txt
want "$?" 0 "diff status"
grep -q '10 min\|600 s' out.txt || fail "diff lacks the old time"
grep -q '20 min\|1200 s' out.txt || fail "diff lacks the new time"
"$ozen" diff before.ozen before.ozen > same.txt
want "$?" 0 "same status"
grep -qx 'no difference' same.txt || fail "same files are not reported as no difference"
