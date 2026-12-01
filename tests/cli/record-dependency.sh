#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
entry() {
  file package.ozen <<OZEN
package book {
  version: "1.0.0"
$1
  requires: {
    std: "0.1"
    dashi: "1.2"
  }
}
OZEN
}
dependency() {
  file deps/dashi/package.ozen <<OZEN
package dashi {
  version: "1.2.0"
$1
}
OZEN
}
file deps/dashi/stock.ozen <<'OZEN'
recipe stockBase {
  ingredients {
    water: 200 ml
  }
  let warmed = warm(water)
}
OZEN
file soup.ozen <<'OZEN'
recipe soup {
  ingredients {
    water: 200 ml
  }
  let warmed = warm(water)
}
OZEN
missing() { "$ozen" check "$@" 2>&1 | grep 'REC003 servingsMissing' | sed -E 's/.*args=\["([^"]*)"\].*/\1/' | tr '\n' ' '; }
checks() { "$ozen" debug record "$@" 2>/dev/null | grep '^record ' | sed 's/^record //' | tr '\n' ' '; }
entry "  record: on"
dependency ""
want "$(missing)" "soup " "entry on"
want "$(checks)" "stockBase checks=off soup checks=on " "record output, entry on"
entry ""
want "$(missing --record)" "soup " "entry with --record"
want "$(checks --record)" "stockBase checks=off soup checks=on " "record output, entry with --record"
dependency "  record: on"
want "$(missing)" "" "dependency on, entry off"
want "$(checks)" "stockBase checks=off soup checks=off " "record output, dependency on, entry off"
