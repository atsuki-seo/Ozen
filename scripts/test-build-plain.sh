#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0

ok() {
  cases=$((cases + 1))
  if ! "${@:2}"; then
    echo "FAIL $1" >&2
    failed=$((failed + 1))
  fi
}

repo=$work/repo
mkdir -p "$repo"
git -C "$root" archive HEAD core cli stdlib estimates VERSION | tar -x -C "$repo"
rm -f "$repo/cli/agents-template.md"
mkdir -p "$repo/reference"
printf '# Old place @VERSION@\n' > "$repo/reference/agents-template.md"
git -C "$repo" init -q
commit() {
  git -C "$repo" add -A
  git -C "$repo" -c user.name=test -c user.email=test@example.invalid commit -q -m "$1"
  git -C "$repo" rev-parse HEAD
}
old=$(commit old)
git -C "$repo" rm -q reference/agents-template.md
printf '# New place @VERSION@\n' > "$repo/cli/agents-template.md"
new=$(commit new)
git -C "$repo" rm -q cli/agents-template.md
none=$(commit none)
version=$(head -n 1 "$repo/VERSION")

writes() {
  local rev=$1 want=$2 d=$work/$1
  (cd "$repo" && bash "$here/build-plain.sh" "$rev" "$d") > "$work/$rev.out" 2>&1 || { sed 's/^/  /' "$work/$rev.out" >&2; return 1; }
  (cd "$work" && rm -rf book && "$d/ozen" init book) > /dev/null 2>&1 || return 1
  [ "$(cat "$work/book/AGENTS.md")" = "$want" ]
}
ok old-place writes "$old" "# Old place $version"
ok new-place writes "$new" "# New place $version"

(cd "$repo" && bash "$here/build-plain.sh" "$none" "$work/none") > "$work/none.out" 2>&1
status=$?
ok empty-input test "$status" -ne 0 -a ! -e "$work/none/ozen"
ok empty-input-message grep -q '^build-plain: no agents-template.md in ' "$work/none.out"

echo "test-build-plain: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
