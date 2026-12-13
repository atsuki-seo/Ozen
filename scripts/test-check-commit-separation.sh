#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-commit-separation.sh"

cases=0
failed=0

new_repo() {
  local dir
  dir=$(mktemp -d)
  git -C "$dir" init -q
  git -C "$dir" config user.email test@example.invalid
  git -C "$dir" config user.name test
  printf '^spec/fixtures/\t^tools/vocabcheck/\n' > "$dir/rules.txt"
  git -C "$dir" commit -q --allow-empty -m base
  git -C "$dir" tag base
  printf '%s\n' "$dir"
}

commit() {
  local repo=$1 f
  shift
  for f in "$@"; do
    mkdir -p "$(dirname "$repo/$f")"
    date +%s%N >> "$repo/$f"
    git -C "$repo" add "$f"
  done
  git -C "$repo" commit -q -m "change $*"
}

expect() {
  local name=$1 repo=$2 want_last=$3 want_status=$4 got got_status
  shift 4
  cases=$((cases + 1))
  set +e
  got=$(cd "$repo" && "$checker" --rules rules.txt "$@" 2>/dev/null | tail -n 1)
  got_status=$?
  set -e
  if [ "$got" != "$want_last" ] || [ "$got_status" -ne "$want_status" ]; then
    echo "FAIL $name: got '$got' (status $got_status), want '$want_last' (status $want_status)" >&2
    failed=$((failed + 1))
  fi
  rm -rf "$repo"
}

r=$(new_repo); commit "$r" spec/fixtures/a.yaml; commit "$r" tools/vocabcheck/v.py
expect range-separate "$r" "separation: 2 commits, 1 with expectations, 0 mixed" 0 base..HEAD

r=$(new_repo); commit "$r" spec/fixtures/a.yaml tools/vocabcheck/v.py
expect range-mixed "$r" "separation: 1 commits, 1 with expectations, 1 mixed" 1 base..HEAD

r=$(new_repo); printf '^spec/fixtures/\t^tools/vocabcheck/\t^tools/vocabcheck/list\\.txt$\n' > "$r/rules.txt"
commit "$r" spec/fixtures/a.yaml tools/vocabcheck/list.txt
expect range-excepted "$r" "separation: 1 commits, 1 with expectations, 0 mixed" 0 base..HEAD

r=$(new_repo); printf '^spec/fixtures/\t^tools/vocabcheck/\t^tools/vocabcheck/list\\.txt$\n' > "$r/rules.txt"
commit "$r" spec/fixtures/a.yaml tools/vocabcheck/list.txt tools/vocabcheck/v.py
expect range-excepted-and-mixed "$r" "separation: 1 commits, 1 with expectations, 1 mixed" 1 base..HEAD

r=$(new_repo)
expect empty-input "$r" "separation: staged: 0 files, 0 with expectations, 0 mixed" 1 --staged

echo "test-check-commit-separation: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
