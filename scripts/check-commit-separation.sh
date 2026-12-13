#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

usage() {
  echo "usage: $0 --rules FILE [--staged | --head | RANGE]" >&2
  exit 2
}

[ $# -ge 2 ] && [ "$1" = --rules ] || usage
rules=$2
shift 2
[ $# -le 1 ] || usage

expects=()
impls=()
excepts=()
while IFS=$'\t' read -r e i x; do
  case "$e" in ''|'#'*) continue ;; esac
  [ -n "$i" ] || { echo "separation: rule without an implementation side: $e" >&2; exit 2; }
  expects+=("$e")
  impls+=("$i")
  excepts+=("${x:-^$}")
done < "$rules"
[ ${#expects[@]} -gt 0 ] || { echo "separation: no rules in $rules" >&2; exit 2; }

has_expectation() {
  local k
  for k in "${!expects[@]}"; do
    grep -qE "${expects[$k]}" <<< "$1" && return 0
  done
  return 1
}

is_mixed() {
  local k kept
  for k in "${!expects[@]}"; do
    kept=$(grep -vE "${excepts[$k]}" <<< "$1" || true)
    grep -qE "${expects[$k]}" <<< "$kept" && grep -qE "${impls[$k]}" <<< "$kept" && return 0
  done
  return 1
}

check_staged() {
  local files n=0 e=0 mixed=0 f
  files=$(git diff --cached --name-only)
  while IFS= read -r f; do
    [ -n "$f" ] || continue
    n=$((n + 1))
    has_expectation "$f" && e=$((e + 1))
  done <<< "$files"
  if [ "$n" -gt 0 ] && is_mixed "$files"; then
    echo "mixed: the staged files" >&2
    mixed=1
  fi
  echo "separation: staged: $n files, $e with expectations, $mixed mixed"
  [ "$n" -ge 1 ] && [ "$mixed" -eq 0 ]
}

check_commits() {
  local n=0 e=0 mixed=0 sha files
  while IFS= read -r sha; do
    n=$((n + 1))
    files=$(git diff-tree --no-commit-id --name-only -r --root "$sha")
    has_expectation "$files" || continue
    e=$((e + 1))
    if is_mixed "$files"; then
      echo "mixed: $(git log -1 --format='%h %s' "$sha")" >&2
      mixed=$((mixed + 1))
    fi
  done < <(git rev-list --reverse "$@")
  echo "separation: $n commits, $e with expectations, $mixed mixed"
  [ "$n" -ge 1 ] && [ "$mixed" -eq 0 ]
}

check_range() {
  local range=$1 start end
  case "$range" in
    *..*)
      start=${range%%..*}
      end=${range#*..}
      if [[ "$start" =~ ^0+$ ]] || ! git cat-file -e "$start^{commit}" 2>/dev/null \
        || ! git merge-base --is-ancestor "$start" "$end" 2>/dev/null; then
        echo "separation: push range unusable, checking $(git rev-parse --short "$end")"
        check_commits -1 "$end"
        return
      fi ;;
  esac
  check_commits "$range"
}

mode=${1:-}
if [ -z "$mode" ]; then
  if ! git diff --cached --quiet; then
    mode=--staged
  elif [ -n "${OZEN_PUSH_RANGE:-}" ]; then
    mode=$OZEN_PUSH_RANGE
  else
    mode=--head
  fi
fi

case "$mode" in
  --staged) check_staged ;;
  --head) check_commits -1 HEAD ;;
  -*) usage ;;
  *) check_range "$mode" ;;
esac
