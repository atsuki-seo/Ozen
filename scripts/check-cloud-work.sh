#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

usage() { echo "usage: $0 [--root DIR] [FILE]" >&2; exit 2; }

root=""
file=""
while [ $# -gt 0 ]; do
  case "$1" in
    --root) [ $# -ge 2 ] || usage; root=$2; shift 2 ;;
    -*) usage ;;
    *) [ -z "$file" ] || usage; file=$1; shift ;;
  esac
done
if [ -z "$root" ]; then
  root=$(git rev-parse --show-toplevel) || exit 2
fi
cd "$root" || exit 2
[ -n "$file" ] || file=docs/cloud-work.tsv

want=$'ts\tfacts\tunit\tskipped\tci_run\tbuild_id\tnotify'
failed=0
rows=0

fail() {
  echo "cloud-work: $1" >&2
  failed=$((failed + 1))
}

if [ ! -f "$file" ]; then
  fail "missing $file"
  echo "cloud-work: 0 rows, $failed failed"
  exit 1
fi

header=$(head -n 1 "$file" | tr -d '\r')
if [ "$header" != "$want" ]; then
  fail "header is not the seven required columns"
fi

while IFS= read -r line || [ -n "$line" ]; do
  [ "$rows" -eq 0 ] && [ "$line" = "$header" ] && { rows=0; continue; }
  [ -n "$line" ] || { fail "empty line"; continue; }
  rows=$((rows + 1))
  IFS=$'\t' read -r ts facts unit skipped ci_run build_id notify rest <<< "$line"
  if [ -n "${rest:-}" ]; then
    fail "row $rows has extra columns"
  fi
  for cell in ts facts unit skipped ci_run build_id notify; do
    if [ -z "${!cell}" ]; then
      fail "row $rows missing $cell"
    fi
  done
  case "$ts" in
    [0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]T[0-9][0-9]:[0-9][0-9]:[0-9][0-9]Z) ;;
    *) fail "row $rows ts is not UTC ISO8601" ;;
  esac
done < "$file"

if [ "$rows" -lt 1 ]; then
  fail "no data rows"
fi

if git rev-parse --is-inside-work-tree >/dev/null 2>&1; then
  leaks=$(git grep -nE 'discord(app)?\.com/api/webhooks/[0-9]+/' -- . || true)
  if [ -n "$leaks" ]; then
    fail "tracked webhook URL"
    printf '%s\n' "$leaks" >&2
  fi
fi

echo "cloud-work: $rows rows, $failed failed"
[ "$failed" -eq 0 ] && [ "$rows" -ge 1 ]
