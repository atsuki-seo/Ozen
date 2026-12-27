#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
file hole.ozen <<'OZEN'
recipe soup {
  ingredients {
    onion: 1 pcs
  }
  let peeled = onion |> _
}
OZEN
"$ozen" check hole.ozen > out.txt 2>&1
want "$?" 1 "hole status"
grep -q 'ASM014 holeUnfilled' out.txt || fail "hole is not ASM014"
grep -q 'NAM001' out.txt && fail "hole still reports NAM001"
grep -q 'peel' out.txt || fail "hole does not name peel"
