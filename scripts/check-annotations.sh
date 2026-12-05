#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

if [ $# -lt 1 ]; then
  echo "usage: $0 OZEN [FILE...]" >&2
  exit 2
fi
oz=$1
shift
root=$(git rev-parse --show-toplevel)
cd "$root" || exit 2

files=("$@")
if [ ${#files[@]} -eq 0 ]; then
  while IFS= read -r f; do
    expected=${f%.ozen}.out
    if [ -f "$expected" ] && grep -q ' NAM022 ' "$expected"; then
      continue
    fi
    files+=("$f")
  done < <(git ls-files '*.ozen')
fi

checked=0
bad=0
for f in "${files[@]}"; do
  out=$("$oz" check "$f" 2>&1)
  if grep -q '^result ' <<< "$out"; then
    checked=$((checked + 1))
  else
    echo "no result: $f" >&2
  fi
  if grep -q ' NAM022 ' <<< "$out"; then
    bad=$((bad + 1))
    echo "NAM022: $f" >&2
  fi
done

[ ${#files[@]} -gt 0 ] || echo "no .ozen file to check" >&2
echo "annotations: ${#files[@]} files, $checked checked, $bad with NAM022"
[ ${#files[@]} -gt 0 ] && [ "$checked" -eq "${#files[@]}" ] && [ "$bad" -eq 0 ]
