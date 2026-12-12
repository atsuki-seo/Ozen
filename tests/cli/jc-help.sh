#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
for args in "--help" "-h" "check --help" "build --help" "render --help" "bundle --help" "debug --help" "check -h" \
  "init --help" "init -h" "unbundle --help" "check soup.ozen --help"; do
  out=$("$ozen" $args 2> err.txt)
  want "$?" 0 "$args status"
  grep -q '^usage: ozen ' <<< "$out" || fail "$args prints no usage on standard output"
  [ -s err.txt ] && fail "$args writes to standard error"
done
out=$("$ozen" 2> err.txt)
want "$?" 2 "no argument status"
[ -z "$out" ] || fail "no argument prints on standard output"
grep -q '^usage: ozen ' err.txt || fail "no argument prints no usage on standard error"
exit 0
