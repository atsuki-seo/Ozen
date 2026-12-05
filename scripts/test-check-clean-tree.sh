#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-clean-tree.sh"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
export HOME="$work/home" GIT_CONFIG_NOSYSTEM=1
mkdir -p "$HOME"

cases=0
failed=0

expect() {
  local name=$1 dir=$2 want_last=$3 want_status=$4 got got_status
  cases=$((cases + 1))
  set +e
  got=$(cd "$dir" && "$checker" 2>/dev/null | tail -n 1)
  got_status=$?
  set -e
  if [ "$got" != "$want_last" ] || [ "$got_status" -ne "$want_status" ]; then
    echo "FAIL $name: got '$got' (status $got_status), want '$want_last' (status $want_status)" >&2
    failed=$((failed + 1))
  fi
}

clone() {
  local d=$work/$1
  git init -q "$d"
  printf 'out/\n' > "$d/.gitignore"
  echo a > "$d/a.txt"
  git -C "$d" add -A
  git -C "$d" -c user.name=t -c user.email=t@example.org commit -q -m base
  printf '%s\n' "$d"
}

d=$(clone clean)
expect clean "$d" "clean-tree: 0 changed" 0

d=$(clone changed); echo b > "$d/a.txt"
expect changed-file "$d" "clean-tree: 1 changed" 1

d=$(clone untracked); echo u > "$d/u.txt"; echo v > "$d/v.txt"
expect untracked-files "$d" "clean-tree: 2 changed" 1

d=$(clone ignored); mkdir -p "$d/out"; echo log > "$d/out/emulator.log"
expect ignored-out "$d" "clean-tree: 0 changed" 0

mkdir -p "$work/not-a-repo"
expect empty-input "$work/not-a-repo" "" 2

echo "test-check-clean-tree: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
