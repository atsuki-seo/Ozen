#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
package
recipe soup.ozen soup
for args in "check --format bogus --help" "check --lang en --help" "--help --help" "check --kitchen a --kitchen b --help" \
  "check --entry --help" "check --emit bogus --help" "check --max-depth x --help" "check --prefer a,a -h" \
  "debug options --servings -h" "init a --name x --name y --help" "init a --name --help"; do
  out=$("$ozen" $args 2> err.txt)
  want "$?" 0 "$args status"
  grep -q '^usage: ozen ' <<< "$out" || fail "$args prints no usage on standard output"
  [ -s err.txt ] && fail "$args writes to standard error"
done
[ -e a ] && fail "init with --help wrote the folder a"
for args in "check --bogus --help" "check --help --bogus" "check --kitchen a --kitchen b --bogus --help" "init --bogus --help"; do
  out=$("$ozen" $args 2> err.txt)
  want "$?" 2 "$args status"
  [ -z "$out" ] || fail "$args prints on standard output"
  want "$(cat err.txt)" "cli: unknown option: --bogus" "$args"
done
exit 0
