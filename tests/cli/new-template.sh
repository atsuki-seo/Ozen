#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
"$ozen" new recipe soup
want "$?" 0 "new recipe status"
[ -f soup.ozen ] || fail "new recipe wrote no file"
"$ozen" check soup.ozen > /dev/null
want "$?" 0 "new recipe checks"
"$ozen" new menu lunch
want "$?" 0 "new menu status"
[ -f lunch.ozen ] || fail "new menu wrote no file"
"$ozen" new kitchen home
want "$?" 0 "new kitchen status"
[ -f home.ozen ] || fail "new kitchen wrote no file"
"$ozen" new recipe soup > /dev/null 2>&1
want "$?" 2 "new refuses an existing file"
