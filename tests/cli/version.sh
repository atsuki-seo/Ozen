#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
root=$(cd "$(dirname "$0")/../.." && pwd)
. "$(dirname "$0")/lib.sh"
package
recipe soup.ozen soup

out=$("$ozen" --version 2> err.txt)
want "$?" 0 "--version status"
want "$out" "ozen $(cat "$root/VERSION")" "--version"
[ -s err.txt ] && fail "--version writes to standard error"

for args in "--version --strict" "--version --version" "check --version" "--version check" "--version soup.ozen" \
  "--version --kitchen home"; do
  read -ra argv <<< "$args"
  out=$("$ozen" "${argv[@]}" 2>&1)
  want "$?" 2 "ozen $args status"
  want "$out" "cli: --version takes no other argument" "ozen $args"
done

out=$("$ozen" --version --help 2>&1)
want "$?" 0 "--version --help status"
[[ $out == "usage: ozen "* ]] || fail "--version --help prints '${out%%$'\n'*}', not the usage"
exit 0
