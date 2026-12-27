#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
file bad.ozen <<'OZEN'
recipe onionSalad {
  ingredients {
    onion: 1 pcs
  }
  let sliced = cut(onion, style: slice)
}
OZEN
out=$("$ozen" check bad.ozen 2>&1)
want "$?" 1 "status"
want "$out" "$(printf 'info SCH009 criticalPath bad.ozen:1:8-1:18 args=["180 s"]: The critical path is 180 s\n--> bad.ozen:1\n | recipe onionSalad {\n |        ^~~~~~~~~~\ninfo ASM013 callForm bad.ozen:5:16-5:40 args=["cut(onion, style: slice)", "onion |> cut(style: slice)"]: cut(onion, style: slice) is written in call form; write onion |> cut(style: slice)\n--> bad.ozen:5\n |   let sliced = cut(onion, style: slice)\n |                ^~~~~~~~~~~~~~~~~~~~~~~~\nerror TYP006 stateRequired bad.ozen:5:20-5:25 args=["cut", "x", "onion"]: onion is not in the state that cut needs for x\n--> bad.ozen:5\n |   let sliced = cut(onion, style: slice)\n |                    ^~~~~\nresult error errors=1 warnings=0 infos=2')" "display"
