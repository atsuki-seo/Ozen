#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-english.sh"

cases=0
failed=0

new_repo() {
  local dir
  dir=$(mktemp -d)
  git -C "$dir" init -q
  mkdir -p "$dir/scripts"
  printf 'English only.\n' > "$dir/README.md"
  printf '%s\n' "$dir"
}

expect() {
  local name=$1 repo=$2 want_last=$3 want_status=$4 got got_status
  shift 4
  cases=$((cases + 1))
  git -C "$repo" add -A
  set +e
  got=$(cd "$repo" && "$checker" "$@" 2>/dev/null | tail -n 1)
  got_status=$?
  set -e
  if [ "$got" != "$want_last" ] || [ "$got_status" -ne "$want_status" ]; then
    echo "FAIL $name: got '$got' (status $got_status), want '$want_last' (status $want_status)" >&2
    failed=$((failed + 1))
  fi
  rm -rf "$repo"
}

allow() {
  printf '%s\t%s\n' "$2" "$3" >> "$1/scripts/japanese-allowed.txt"
}

r=$(new_repo); printf 'A note.\n' > "$r/notes.md"
expect english-only "$r" "english: 2 files, 0 excused, 0 findings" 0

r=$(new_repo); printf 'A note.\n日本語の行\n' > "$r/notes.md"
expect japanese-line "$r" "english: 2 files, 0 excused, 1 findings" 1

r=$(new_repo); printf 'A note.\nA fullwidth comma，\n' > "$r/notes.md"
expect fullwidth-punctuation "$r" "english: 2 files, 0 excused, 1 findings" 1

r=$(new_repo); printf '日本語の行\n' > "$r/notes.md"; allow "$r" notes.md test-data
expect allowed "$r" "english: 3 files, 1 excused, 0 findings" 0

r=$(new_repo); mkdir -p "$r/t"; printf '日本語\n' > "$r/t/a.txt"; printf '日本語\n' > "$r/t/b.txt"; allow "$r" 't/*.txt' test-data
expect glob-allowed "$r" "english: 4 files, 2 excused, 0 findings" 0

r=$(new_repo); printf '日本語の行\n' > "$r/notes.md"; allow "$r" notes.md because
expect unknown-reason "$r" "english: 3 files, 1 excused, 1 findings" 1

r=$(new_repo); printf '日本語の行\n' > "$r/notes.md"; allow "$r" notes.md test-data; allow "$r" 'gone/*' test-data
expect stale-japanese-allowed "$r" "english: 3 files, 1 excused, 1 findings" 1

r=$(new_repo); printf '日本語の行\n' > "$r/notes.md"; printf 'plain\n' > "$r/plain.txt"; allow "$r" notes.md test-data; allow "$r" plain.txt test-data
expect pathspec-without-japanese "$r" "english: 4 files, 1 excused, 1 findings" 1

r=$(new_repo); printf '日本語の行\n' > "$r/notes.md"; printf '日本語\n' >> "$r/README.md"; allow "$r" '*.md' test-data
expect glob-matches-readme "$r" "english: 3 files, 2 excused, 1 findings" 1

r=$(new_repo); mkdir -p "$r/reference"; printf '日本語\n' > "$r/reference/a.md"; allow "$r" 'reference/a.md' test-data
expect reference-allowed "$r" "english: 3 files, 1 excused, 1 findings" 1

r=$(new_repo); mkdir -p "$r/data/x"; printf 'Source: 出典\n' > "$r/data/x/README.md"; allow "$r" 'data/x/README.md' mext
expect mext-other-readme "$r" "english: 3 files, 1 excused, 1 findings" 1

r=$(new_repo); mkdir -p "$r/data/mext-fct-2023"; printf 'Source: 出典\n' > "$r/data/mext-fct-2023/README.md"; allow "$r" 'data/mext-fct-2023/README.md' mext
expect mext-fct-readme "$r" "english: 3 files, 1 excused, 0 findings" 0

r=$(new_repo); mkdir -p "$r/docs"; printf '日本語\n' > "$r/docs/concept.md"; allow "$r" docs/concept.md test-data
expect concept-not-example "$r" "english: 3 files, 1 excused, 1 findings" 1

r=$(new_repo); mkdir -p "$r/docs"; printf '日本語\n' > "$r/docs/concept.md"; allow "$r" docs/concept.md ja-example
expect concept-example "$r" "english: 3 files, 1 excused, 0 findings" 0

r=$(new_repo); printf '\x00\x01日本語\x00' > "$r/blob.bin"
expect binary-skipped "$r" "english: 1 files, 0 excused, 0 findings" 0

r=$(mktemp -d); git -C "$r" init -q
expect empty-input "$r" "english: 0 files, 0 excused, 0 findings" 1

prose() {
  local name=$1 file=$2 want=$3 got
  cases=$((cases + 1))
  got=$({ "$checker" --prose "$file" 2>/dev/null || true; } | wc -l)
  if [ "$got" != "$want" ]; then
    echo "FAIL $name: got $got lines, want $want" >&2
    "$checker" --prose "$file" >&2 || true
    failed=$((failed + 1))
  fi
}

work=$(mktemp -d)
cat > "$work/a.md" <<'EOF'
An English paragraph.

  ```ozen
  recipe 日本語 {}
  // 日本語のコメント
  cut onion  # 玉ねぎ
  ```

~~~
ja.ftl: action-cut = { $x }を切る
~~~

```
plain // English comment
```
EOF
prose prose-fences "$work/a.md" 2

printf 'English.\n。\n' > "$work/b.md"
prose prose-punctuation "$work/b.md" 1

printf 'English.\n' > "$work/c.md"
prose prose-english "$work/c.md" 0
rm -rf "$work"

echo "test-check-english: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
