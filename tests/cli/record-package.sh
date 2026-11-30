#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
file broth.ozen <<'OZEN'
recipe broth {
  ingredients {
    water: 200 ml
  }
  let warmed = warm(water)
}
OZEN
manifest() {
  file package.ozen <<OZEN
package notebook {
  version: "0.1.0"
$1
}
OZEN
}
count() { "$ozen" check "$@" 2>&1 | grep -c 'REC003 servingsMissing'; }
manifest "  record: on"
want "$(count)" 1 "record: on"
want "$("$ozen" check --format json 2>&1 | grep -o '"code":"REC003"' | wc -l)" 1 "record: on through the API"
manifest "  record: off"
want "$(count)" 0 "record: off"
"$ozen" check > /dev/null 2>&1
want "$?" 0 "record: off status"
want "$(count --record)" 1 "record: off with --record"
manifest ""
want "$(count)" 0 "no field"
want "$(count --record)" 1 "no field with --record"
