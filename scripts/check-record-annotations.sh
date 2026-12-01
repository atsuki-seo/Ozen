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
  mapfile -t files < <(git ls-files stdlib samples tests/golden | grep '\.ozen$' | grep -v '^tests/golden/record/')
fi

checked=0
bad=0
for f in "${files[@]}"; do
  out=$("$oz" check --record "$f" 2>&1)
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

echo "record-annotations: ${#files[@]} files, $checked checked, $bad with NAM022"
[ "$checked" -eq "${#files[@]}" ] && [ "$bad" -eq 0 ]
