#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
recipe soup.ozen soup
for cmd in "check" "build" "debug ir"; do
  for flag in "--lang ja" "--kind recipe" "--dialect plain" "--stage raw"; do
    msg=$("$ozen" $cmd $flag soup.ozen 2>&1)
    want "$?" 2 "$cmd $flag status"
    want "$msg" "cli: ${flag% *} applies to render only" "$cmd $flag message"
  done
done
msg=$("$ozen" check -o out.txt soup.ozen 2>&1)
want "$?" 2 "check -o status"
want "$msg" "cli: --output applies to render, bundle and unbundle only" "check -o message"
[ -e out.txt ] && fail "check -o wrote a file"
"$ozen" render --kind recipe --lang ja soup.ozen > /dev/null 2>&1
st=$?
[ "$st" -ne 2 ] || fail "render --lang ja is refused"
package
"$ozen" bundle -o b.ozen > /dev/null 2>&1
want "$?" 0 "bundle -o status"
[ -s b.ozen ] || fail "bundle -o wrote no bundle"
exit 0
