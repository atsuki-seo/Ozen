#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
file meal.ozen <<'OZEN'
recipe soup(servings: 1) {
  ingredients {
    dashi: 200 ml
  }
  let warmed = dashi |> simmer(5 min, heat: low)
}
recipe rice(servings: 1) {
  ingredients {
    rice: 150 g
  }
  let washed = rice |> wash
  let cooked = washed |> simmer(20 min, heat: low)
}
OZEN
dishes=$("$ozen" check --record --format json --emit record meal.ozen | python3 -c 'import json,sys; print(" ".join(r["dish"] for r in json.load(sys.stdin)["record"]))')
want "$dishes" "soup rice" "record entries"
keys=$("$ozen" check --record --format json meal.ozen | python3 -c 'import json,sys; print("record" in json.load(sys.stdin))')
want "$keys" "False" "record without --emit record"
codes() { python3 -c 'import json,sys; print(" ".join(d["code"] for d in json.load(sys.stdin)["diagnostics"]))'; }
plain=$("$ozen" check --record --format json meal.ozen | codes)
emitted=$("$ozen" check --record --format json --emit record meal.ozen | codes)
want "$emitted" "$plain" "the diagnostics with --emit record"
sarif=$("$ozen" check --record --format sarif meal.ozen)
rules=$(python3 -c 'import json,sys; print(" ".join(r["id"] for r in json.load(sys.stdin)["runs"][0]["tool"]["driver"]["rules"]))' <<< "$sarif")
want "$rules" "REC004 REC005 SCH009 EST016" "sarif rules"
