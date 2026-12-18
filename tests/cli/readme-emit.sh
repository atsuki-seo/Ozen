#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
root=$(cd "$(dirname "$0")/../.." && pwd)
. "$(dirname "$0")/lib.sh"
def=$root/core/src/emit.def
rows=$(sed -nE 's/^OZNI_EMIT\(([a-z]+), [0-9]+, "([a-zA-Z]+)"\)$/| `\1` | `\2` |/p' "$def")
[ "$(grep -c '^OZNI_EMIT(' "$def")" -ge 1 ] || fail "core/src/emit.def has no OZNI_EMIT line"
[ "$(grep -c '^OZNI_EMIT(' "$def")" = "$(grep -c . <<< "$rows")" ] || fail "cannot read every line of core/src/emit.def"
table=$(awk '/^\| Value \| Key it adds \|$/ { on = 1; next } on && /^\| --- / { next } on && /^\|/ { print; next } on { exit }' \
  "$root/cli/README.md")
[ -n "$table" ] || fail "cli/README.md has no table of the --emit values (| Value | Key it adds |)"
[ "$table" = "$rows" ] || fail "cli/README.md's table of the --emit values is not core/src/emit.def's lines:
$(diff <(printf '%s\n' "$rows") <(printf '%s\n' "$table"))"
grep -qxF '| `schedule` | `schedules` |' <<< "$table" || fail "the table does not say that schedule adds schedules"
