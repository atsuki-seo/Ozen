#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
file package.ozen <<'OZEN'
package demo {
  version: "0.1.0"
  requires: {
    std: "0.1"
    dashi: "1.2"
  }
}
OZEN
file deps/dashi/package.ozen <<'OZEN'
package dashi {
  version: "1.2.0"
}
OZEN
file deps/dashi/stock.ozen <<'OZEN'
ingredient Katsuobushi : Seasoning { axes: form, surface, temp; initial: { temp: room } }
recipe stockBase {
  ingredients {
    kombu: Wakame 10 g
    bonito: Katsuobushi 10 g
  }
  let sliced = bonito |> cut(style: slice)
}
OZEN
file dinner.ozen <<'OZEN'
import dashi.stock.{stockBase}
menu dinner(people: 1) {
  let stock = make stockBase
  serve main {
    plate perPerson on Platter { stock }
  }
}
OZEN
out=$("$ozen" bundle dinner -o dinner.bundle.ozen 2>&1)
want "$?" 1 "bundle status"
grep -q 'error PKG015 dependencyErrors package.ozen:5:5-5:17 args=\["dashi", "1"\]' <<< "$out" || fail "bundle output: $out"
[ -e dinner.bundle.ozen ] && fail "bundle wrote dinner.bundle.ozen"
out=$("$ozen" bundle dinner --allow PKG -o dinner.bundle.ozen 2>&1)
want "$?" 1 "relaxed bundle status"
grep -q 'error PKG015' <<< "$out" || fail "relaxed bundle output: $out"
[ -e dinner.bundle.ozen ] && fail "relaxed bundle wrote dinner.bundle.ozen"
exit 0
