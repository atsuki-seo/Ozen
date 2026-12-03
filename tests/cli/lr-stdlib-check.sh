#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
out=$("$ozen" debug std-check 2> err.txt)
want "$?" 0 "status"
want "$(cat err.txt)" "" "standard error"
want "$out" "result ok errors=0 warnings=0 infos=0" "the definition stage over std"
recipe gohan.ozen gohan
want "$("$ozen" debug std-check 2>&1)" "$out" "a file in the folder changes nothing"
"$ozen" debug std-check gohan.ozen > /dev/null 2>&1
want "$?" 2 "an argument: status"
grep -q 'ozen debug std-check' <<< "$("$ozen" 2>&1)" || fail "usage lacks debug std-check"
