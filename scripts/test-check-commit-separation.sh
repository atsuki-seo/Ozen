#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-commit-separation.sh"

cases=0
failed=0
push_range=

new_repo() {
  local dir
  dir=$(mktemp -d)
  git -C "$dir" init -q
  git -C "$dir" config user.email test@example.invalid
  git -C "$dir" config user.name test
  printf '^spec/fixtures/\t^tools/vocabcheck/\n^tests/golden/.*\\.out$\t^core/src/\n' > "$dir/rules.txt"
  git -C "$dir" commit -q --allow-empty -m base
  git -C "$dir" tag base
  printf '%s\n' "$dir"
}

touch_files() {
  local repo=$1 f
  shift
  for f in "$@"; do
    mkdir -p "$(dirname "$repo/$f")"
    date +%s%N >> "$repo/$f"
    git -C "$repo" add "$f"
  done
}

commit() {
  local repo=$1
  shift
  touch_files "$repo" "$@"
  git -C "$repo" commit -q -m "change $*"
}

expect() {
  local name=$1 repo=$2 want_last=$3 want_status=$4 got got_status
  shift 4
  cases=$((cases + 1))
  set +e
  got=$(cd "$repo" && env ${push_range:+OZEN_PUSH_RANGE="$push_range"} "$checker" --rules rules.txt "$@" 2>/dev/null | tail -n 1)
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

r=$(new_repo); commit "$r" tools/vocabcheck/v.py
expect range-no-expectations "$r" "separation: 1 commits, 0 with expectations, 0 mixed" 0 base..HEAD

r=$(new_repo); commit "$r" spec/fixtures/a.yaml README.md; commit "$r" spec/fixtures/b.yaml
expect other-files-allowed "$r" "separation: 2 commits, 2 with expectations, 0 mixed" 0 base..HEAD

r=$(new_repo); commit "$r" tests/golden/a.out core/src/a.c
expect second-pair-mixed "$r" "separation: 1 commits, 1 with expectations, 1 mixed" 1 base..HEAD

r=$(new_repo); commit "$r" tests/golden/a.out tools/vocabcheck/v.py
expect pairs-not-crossed "$r" "separation: 1 commits, 1 with expectations, 0 mixed" 0 base..HEAD

r=$(new_repo); touch_files "$r" spec/fixtures/a.yaml
expect staged-separate "$r" "separation: staged: 1 files, 1 with expectations, 0 mixed" 0 --staged

r=$(new_repo); touch_files "$r" spec/fixtures/a.yaml tools/vocabcheck/v.py
expect staged-mixed "$r" "separation: staged: 2 files, 1 with expectations, 1 mixed" 1 --staged

r=$(new_repo); commit "$r" spec/fixtures/a.yaml tools/vocabcheck/v.py; touch_files "$r" README.md
expect staged-reads-the-index "$r" "separation: staged: 1 files, 0 with expectations, 0 mixed" 0 --staged

r=$(new_repo); commit "$r" tools/vocabcheck/v.py; touch_files "$r" spec/fixtures/a.yaml; echo work >> "$r/tools/vocabcheck/v.py"
expect staged-ignores-the-working-tree "$r" "separation: staged: 1 files, 1 with expectations, 0 mixed" 0 --staged

r=$(new_repo); commit "$r" spec/fixtures/a.yaml tools/vocabcheck/v.py; commit "$r" spec/fixtures/b.yaml
expect head-alone "$r" "separation: 1 commits, 1 with expectations, 0 mixed" 0 --head

r=$(new_repo); commit "$r" spec/fixtures/b.yaml; commit "$r" spec/fixtures/a.yaml tools/vocabcheck/v.py
expect head-mixed "$r" "separation: 1 commits, 1 with expectations, 1 mixed" 1 --head

r=$(new_repo)
expect empty-input "$r" "separation: staged: 0 files, 0 with expectations, 0 mixed" 1 --staged

r=$(new_repo)
expect empty-range "$r" "separation: 0 commits, 0 with expectations, 0 mixed" 1 HEAD..HEAD

r=$(new_repo); commit "$r" spec/fixtures/a.yaml tools/vocabcheck/v.py; commit "$r" spec/fixtures/b.yaml
expect range-from-zeros "$r" "separation: 1 commits, 1 with expectations, 0 mixed" 0 "0000000000000000000000000000000000000000..$(git -C "$r" rev-parse HEAD)"

r=$(new_repo); commit "$r" spec/fixtures/a.yaml
lost=$(git -C "$r" commit-tree -p HEAD -m lost "$(git -C "$r" rev-parse 'HEAD^{tree}')")
commit "$r" spec/fixtures/b.yaml tools/vocabcheck/v.py
expect range-from-unreachable "$r" "separation: 1 commits, 1 with expectations, 1 mixed" 1 "$lost..$(git -C "$r" rev-parse HEAD)"

r=$(new_repo); commit "$r" spec/fixtures/a.yaml
cases=$((cases + 1))
got=$(cd "$r" && "$checker" --rules rules.txt "0000000000000000000000000000000000000000..$(git rev-parse HEAD)" 2>/dev/null | head -n 1) || true
if [ "$got" != "separation: push range unusable, checking $(git -C "$r" rev-parse --short HEAD)" ]; then
  echo "FAIL range-unusable-message: got '$got'" >&2
  failed=$((failed + 1))
fi
rm -rf "$r"

r=$(new_repo); printf '# no rules\n' > "$r/rules.txt"; commit "$r" spec/fixtures/a.yaml
expect no-rules "$r" "" 2 --head

r=$(new_repo); commit "$r" spec/fixtures/a.yaml tools/vocabcheck/v.py; commit "$r" spec/fixtures/b.yaml
push_range=base..HEAD
expect auto-push-range "$r" "separation: 2 commits, 2 with expectations, 1 mixed" 1
push_range=

r=$(new_repo); commit "$r" spec/fixtures/a.yaml tools/vocabcheck/v.py; touch_files "$r" spec/fixtures/b.yaml
push_range=base..HEAD
expect auto-staged-first "$r" "separation: staged: 1 files, 1 with expectations, 0 mixed" 0
push_range=

r=$(new_repo); commit "$r" spec/fixtures/a.yaml tools/vocabcheck/v.py; commit "$r" spec/fixtures/b.yaml
expect auto-head "$r" "separation: 1 commits, 1 with expectations, 0 mixed" 0

echo "test-check-commit-separation: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
