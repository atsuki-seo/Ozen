#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
file soup.ozen <<'OZEN'
recipe soup {
  ingredients {
    water: 400 ml
  }
  let soup = water |> simmer(10 min)
}
OZEN
"$ozen" check --watch soup.ozen > out.txt 2>&1 &
pid=$!
trap 'kill "$pid" 2>/dev/null; rm -rf "$work"' EXIT
for _ in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20; do
  grep -q 'result ok' out.txt && break
  sleep 0.1
done
grep -q 'result ok' out.txt || fail "watch did not check the first version"
file soup.ozen <<'OZEN'
recipe soup {
  ingredients {
    water: 400 ml
  }
  let soup = water |> simer(10 min)
}
OZEN
for _ in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30; do
  grep -q 'NAM001' out.txt && break
  sleep 0.1
done
kill "$pid" 2>/dev/null
wait "$pid" 2>/dev/null
grep -q 'NAM001' out.txt || fail "watch did not recheck after the file changed"
