#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
export HOME="$work/home" GIT_CONFIG_NOSYSTEM=1
mkdir -p "$HOME"

nr=146819854+atsuki-seo@users.noreply.github.com
other=me@personal; other=$other.test
cases=0
failed=0

new_repo() {
  local r
  r=$(mktemp -d "$work/repo.XXXX")
  git -C "$r" init -q -b main
  git -C "$r" config user.name t
  git -C "$r" config user.email "$nr"
  printf 'base\n' > "$r/notes.txt"
  git -C "$r" add notes.txt
  git -C "$r" commit -q -m base
  printf '%s\n' "$r"
}

# Appends TEXT to notes.txt and commits it.
commit() {
  printf '%s\n' "$2" >> "$1/notes.txt"
  git -C "$1" add notes.txt
  git -C "$1" commit -q -m change
}

# expect NAME REPO STATUS LINE-REGEX RANGE...
expect() {
  local name=$1 r=$2 want_status=$3 want_line=$4 out st
  shift 4
  cases=$((cases + 1))
  set +e
  out=$(cd "$r" && "$here/check-push-range.sh" "$@" 2>&1)
  st=$?
  set -e
  if [ "$st" -ne "$want_status" ] || ! grep -qE -- "$want_line" <<< "$out"; then
    echo "FAIL $name: status $st (want $want_status), want a line /$want_line/ in:" >&2
    sed 's/^/  /' <<< "$out" >&2
    failed=$((failed + 1))
  fi
}

r=$(new_repo); commit "$r" hello
expect clean "$r" 0 '^push-range: 1 commits, 1 added lines, 0 findings$' HEAD~1..HEAD

r=$(new_repo); commit "$r" "write to $other"
expect address "$r" 1 "^[0-9a-f]+ notes.txt: an address that no line allows: $other\$" HEAD~1..HEAD

r=$(new_repo)
expect empty-input "$r" 2 '^usage: '

echo "test-check-push-range: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
