#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
sample=$(cd "$(dirname "$0")/../../samples/T1" && pwd)
. "$(dirname "$0")/lib.sh"
printf '#!/bin/sh\ncat\n' > node.sh
chmod +x node.sh
mkdir alone t1
file alone/two.ozen <<'OZEN'
recipe soup {
  ingredients {
    dashi: 400 ml
  }
  let simmered = dashi |> simmer(5 min)
}
recipe rice {
  ingredients {
    rice: 300 g
  }
  let washed = rice |> wash
  let cooked = washed |> simmer(20 min)
}
OZEN
out=$(cd alone && "$ozen" check two.ozen 2>&1)
want "$?" 0 "check of a file outside a package"
want "$(grep -c ' SCH009 criticalPath ' <<< "$out")" 2 "check of a file outside a package checks both recipes"
cp -R "$sample"/. t1/
cd t1 || exit 1
entry_of() { grep -o '"entry":"[^"]*"' | head -n 1; }
out=$("$ozen" check buriDinner.ozen 2>&1)
want "$(grep -c ' NAM007 ' <<< "$out")" 0 "check buriDinner.ozen reads the package"
want "$out" "$("$ozen" check --entry buriDinner 2>&1)" "check buriDinner.ozen checks buriDinner"
want "$("$ozen" debug entry buriDinner.ozen 2>&1)" "entry menu buriDinner" "debug entry buriDinner.ozen"
want "$("$ozen" debug entry ./sashimi.ozen 2>&1)" "entry recipe sashimi" "debug entry ./sashimi.ozen"
want "$("$ozen" check --format json buriDinner.ozen | entry_of)" '"entry":"buriDinner"' "check --format json buriDinner.ozen"
want "$(OZEN_NODE="$work/node.sh" "$ozen" render buriDinner.ozen | entry_of)" '"entry":"buriDinner"' "render buriDinner.ozen"
"$ozen" bundle buriDinner.ozen -o "$work/t1.bundle" > /dev/null 2>&1
grep -qx '  entry: buriDinner' "$work/t1.bundle" || fail "bundle buriDinner.ozen: $(grep 'entry:' "$work/t1.bundle")"
