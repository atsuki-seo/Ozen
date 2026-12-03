#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
package
recipe recipes/gohan.ozen gohan
file kitchens/home.ozen <<'OZEN'
local kitchen home {
  places {
    stove: IHStove
  }
}
OZEN
file kitchens/pair.ozen <<'OZEN'
kitchen first { places { stove: IHStove } }; kitchen second { places { stove: IHStove } }
OZEN
file kitchens/notes.ozen <<'OZEN'
// kitchen ghost {
phrases ja """
kitchen ghost {
}
"""
OZEN
file conditions/today.ozen <<'OZEN'
local options today {
  cooks: 2
}
OZEN
level() {
  "$ozen" check --format json "$@" 2>/dev/null | grep -o '"level":[0-9]'
}
want "$(level -k home)" '"level":2' "a local kitchen"
want "$(level -k second)" '"level":2' "a kitchen after other text on the line"
want "$(level --options today)" '"level":1' "local options"
msg=$("$ozen" check -k ghost 2>&1)
want "$?" 2 "a kitchen in a comment or a string: status"
want "$msg" "cli: kitchen not found: ghost" "a kitchen in a comment or a string: message"
msg=$("$ozen" check --options nowhere 2>&1)
want "$?" 2 "missing options: status"
want "$msg" "cli: options not found: nowhere" "missing options: message"
