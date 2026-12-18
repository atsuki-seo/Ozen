#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
root=$(cd "$(dirname "$0")/../.." && pwd)
. "$(dirname "$0")/lib.sh"
readme=$root/cli/README.md
help=$("$ozen" --help)
want "$?" 0 "--help status"
usage=$(sed -nE 's/^(usage: |       )(ozen .*)$/\2/p' <<< "$help")
block=$(awk '/^## Commands$/ { on = 1; next } on && /^```$/ { if (inside) exit; inside = 1; next } inside' "$readme" |
  sed -E 's/[[:space:]]+#.*$//')
[ -n "$block" ] || fail "cli/README.md has no block of commands under ## Commands"
[ "$usage" = "$block" ] || fail "the command lines of ozen --help are not cli/README.md's block of commands:
$(diff <(printf '%s\n' "$usage") <(printf '%s\n' "$block"))"
grep -qxF 'ozen bundle [ENTRY|DIR] [-o FILE]' <<< "$usage" || fail "the usage of bundle names no folder"
for name in embedded-std embedded-estimates; do
  grep -qxF "ozen debug $name" <<< "$block" || fail "cli/README.md's block of commands lacks debug $name"
done
