#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
# A golden cannot hold this input: the variant no-properties of G-API-ESTIMATES-LAYER removes the names it reads.
. "$(dirname "$0")/lib.sh"
cat > names.ozen <<'OZEN'
property limit = waitLimit
property rise = riseTime
ingredient Taro : Vegetable, SkinEdible {
  axes: doneness, form, surface, temp
  initial: { temp: room }
  props { density: 1.1 g/ml @source(cdcPreventingFoodPoisoning) }
}
recipe soup {
  ingredients { taro: 300 g }
  let soft = taro |> cut(dice, 10 mm) |> simmer(10 min)
}
OZEN
off=$("$ozen" check --estimates off names.ozen 2>&1)
want "$?" 0 "status with the estimates off"
want "$(grep -c ' NAM001 ' <<<"$off")" 0 "NAM001 with the estimates off"
want "$(tail -n 1 <<<"$off")" "result ok errors=0 warnings=0 infos=1" "result with the estimates off"
on=$("$ozen" check names.ozen 2>&1)
want "$?" 0 "status with the estimates on"
want "$(grep -c ' NAM001 ' <<<"$on")" 0 "NAM001 with the estimates on"
