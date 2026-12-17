#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail
shopt -s nullglob

usage() {
  echo "usage: $0 [--dir DIR] [--ozen PATH]" >&2
  exit 2
}

dir=tests/props
ozen=build/core-gcc-release/ozen
while [ $# -gt 0 ]; do
  case "$1" in
    --dir) [ $# -ge 2 ] || usage; dir="${2%/}"; shift 2 ;;
    --ozen) [ $# -ge 2 ] || usage; ozen="$2"; shift 2 ;;
    *) usage ;;
  esac
done
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

tests=0
cases=0
differences=0
for t in "$dir"/*.py; do
  name=$(basename "$t" .py)
  [ "$name" = irprops ] && continue
  tests=$((tests + 1))
  python3 -B "$t" --ozen "$ozen" > "$work/out" 2> "$work/err"
  st=$?
  cat "$work/err" "$work/out"
  last=$(grep -v '^[[:space:]]*$' "$work/out" | tail -n 1)
  if [[ $last =~ ^$name:\ ([0-9]+)\ cases,\ ([0-9]+)\ (differences|decreases)$ ]]; then
    cases=$((cases + BASH_REMATCH[1]))
    differences=$((differences + BASH_REMATCH[2]))
    if [ "$st" -ne 0 ] && [ "${BASH_REMATCH[2]}" -eq 0 ]; then
      echo "failed: $name (exit $st): $last"
      differences=$((differences + 1))
    fi
  else
    echo "failed: $name (exit $st): ${last:-no output}"
    differences=$((differences + 1))
  fi
done
echo "props: $tests tests, $cases cases, $differences differences"
[ "$tests" -ge 1 ] && [ "$cases" -ge 1 ] && [ "$differences" -eq 0 ]
