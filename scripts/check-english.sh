#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

JA='\p{Han}\p{Hiragana}\p{Katakana}\x{3000}-\x{303F}\x{FF00}-\x{FFEF}'
export LC_ALL=C.UTF-8

usage() {
  echo "usage: $0 [--prose FILE]" >&2
  exit 2
}

if [ "${1:-}" = --prose ]; then
  [ $# -eq 2 ] || usage
  awk '
    match($0, /^[ \t]*(```|~~~)/) {
      f = substr($0, RSTART + RLENGTH - 3, 3)
      if (fence == "") { fence = f; next }
      if (f == fence) { fence = ""; next }
    }
    fence == "" { print FILENAME ":" NR ": " $0; next }
    match($0, /\/\/|#/) { print FILENAME ":" NR ": " substr($0, RSTART) }
  ' "$2" | grep -P "[$JA]"
  case "${PIPESTATUS[0]}:${PIPESTATUS[1]}" in
    0:0) exit 1 ;;
    0:1) exit 0 ;;
    *) exit 2 ;;
  esac
fi
[ $# -eq 0 ] || usage

list=scripts/japanese-allowed.txt
reasons=" ja-phrases site mext japanese-plan source-quote test-data checker-literal plan-record ja-example "
findings=0
finding() {
  echo "$1" >&2
  findings=$((findings + 1))
}

ja_files=$(git grep -IlP "[$JA]")
st=$?
[ "$st" -le 1 ] || { echo "english: git grep exit $st" >&2; exit 2; }
declare -A is_ja=() allowed=()
while IFS= read -r f; do
  [ -n "$f" ] && is_ja[$f]=1
done <<< "$ja_files"

if [ -f "$list" ]; then
  n=0
  while IFS=$'\t' read -r spec reason rest; do
    n=$((n + 1))
    case "$spec" in ''|'#'*) continue ;; esac
    if [ -z "$reason" ] || [ -n "$rest" ]; then
      finding "$list:$n: want PATHSPEC<TAB>REASON"
      continue
    fi
    case "$reasons" in *" $reason "*) ;; *) finding "$list:$n: unknown reason $reason" ;; esac
    matched=0
    while IFS= read -r f; do
      [ -n "$f" ] || continue
      case "$reason:$f" in
        mext:data/mext-fct-2023/README.md) ;;
        *:README.md|*/README.md|*:CONTRIBUTING.md|*:reference/*) finding "$list:$n: $spec matches $f, which must be English" ;;
      esac
      if [ "$f" = docs/concept.md ] && [ "$reason" != ja-example ]; then
        finding "$list:$n: docs/concept.md is allowed only as ja-example"
      fi
      if [ -n "${is_ja[$f]:-}" ]; then
        allowed[$f]=1
        matched=1
      fi
    done < <(git ls-files -- "$spec")
    [ "$matched" -eq 1 ] || finding "$list:$n: $spec matches no tracked file with Japanese"
  done < "$list"
fi

for f in "${!is_ja[@]}"; do
  [ -z "${allowed[$f]:-}" ] || continue
  git grep -nIP "[$JA]" -- "$f" | head -n 3 >&2
  findings=$((findings + 1))
done

files=$(git grep -Il -e '' | wc -l)
echo "english: $files files, ${#allowed[@]} allowed, $findings findings"
[ "$files" -ge 1 ] && [ "$findings" -eq 0 ]
