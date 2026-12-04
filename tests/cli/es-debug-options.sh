#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
want "$("$ozen" debug options --estimates off)" "options cli {
  estimates: off
}" "debug options --estimates off"
want "$("$ozen" debug options --estimates on --cooks 2)" "options cli {
  cooks: 2
  estimates: on
}" "debug options --estimates on --cooks 2"
file today.ozen <<'OZEN'
options today {
  estimates: off
}
OZEN
want "$("$ozen" debug options --options today.ozen --estimates on)" "options today {
  estimates: off
}
options cli {
  estimates: on
}" "debug options with a file"
