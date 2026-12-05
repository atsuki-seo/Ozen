#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

[ $# -ge 1 ] || { echo "usage: $0 DIR..." >&2; exit 2; }
out=$(for dir in "$@"; do
  [ -d "$dir" ] || continue
  find "$dir" \( -name expected.out -o -name expect.yaml \) | while IFS= read -r f; do dirname "$f"; done
  find "$dir" -name '*.ozen' | while IFS= read -r f; do
    d=$(dirname "$f")
    inside=0
    while [ "$d" != "$dir" ] && [ "$d" != "." ] && [ "$d" != "/" ]; do
      if [ -f "$d/expected.out" ] || [ -f "$d/expect.yaml" ]; then inside=1; break; fi
      d=$(dirname "$d")
    done
    { [ -f "$dir/expected.out" ] || [ -f "$dir/expect.yaml" ]; } && inside=1
    if [ "$inside" -eq 0 ]; then printf '%s\n' "$f"; fi
  done
done | LC_ALL=C sort -u)
[ -n "$out" ] || { echo "golden-entries: no entry in $*" >&2; exit 1; }
printf '%s\n' "$out"
