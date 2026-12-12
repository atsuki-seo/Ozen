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
for args in "check --output out.txt soup.ozen" "build -o out.txt soup.ozen" "debug ir -o out.txt soup.ozen"; do
  msg=$("$ozen" $args 2>&1)
  want "$?" 2 "$args status"
  want "$msg" "cli: --output applies to render, bundle and unbundle only" "$args message"
done
for pair in "--lang:check soup.ozen --lang ja" "--lang:bundle --lang ja" "--kind:unbundle --kind recipe soup-bundle.ozen"; do
  args=${pair#*:}
  msg=$("$ozen" $args 2>&1)
  want "$?" 2 "$args status"
  want "$msg" "cli: ${pair%%:*} applies to render only" "$args message"
done
"$ozen" render --kind recipe --lang ja soup.ozen > /dev/null 2>&1
st=$?
[ "$st" -ne 2 ] || fail "render --lang ja is refused"
package
"$ozen" bundle -o soup-bundle.ozen > /dev/null 2>&1
want "$?" 0 "bundle -o status"
[ -s soup-bundle.ozen ] || fail "bundle -o wrote no bundle"
"$ozen" unbundle soup-bundle.ozen -o parts > /dev/null 2>&1
want "$?" 0 "unbundle -o status"
[ -d parts ] || fail "unbundle -o wrote no folder"
exit 0
