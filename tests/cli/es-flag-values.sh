#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
recipe rice.ozen plainRice
mode() {
  "$ozen" check --format json "$@" rice.ozen > out.json 2> err.txt
  local status=$?
  grep -oE '"estimates":\{"on":(true|false)' out.json | sed 's/.*://'
  return "$status"
}
want "$(mode)" true "no flag"
want "$(mode --estimates on)" true "--estimates on"
want "$(mode --estimates off)" false "--estimates off"
"$ozen" check --estimates perhaps rice.ozen > out.txt 2> err.txt
want "$?" 2 "status of --estimates perhaps"
want "$(cat out.txt)" "" "output of --estimates perhaps"
grep -q '^usage: ' err.txt || fail "--estimates perhaps prints no usage"
"$ozen" check rice.ozen --estimates > out.txt 2> err.txt
want "$?" 2 "status of --estimates without a value"
want "$(cat err.txt)" "cli: --estimates needs a value" "--estimates without a value"
