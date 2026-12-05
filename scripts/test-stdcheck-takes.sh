#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
tool="$here/../tools/stdcheck/provenance.py"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

cases=0
failed=0

provisional='{"name":"source","args":["provisional"]}'
hands='{"uses":[{"text":"hands","name":"hands"}],"annotations":[]}'

action() {
  printf '{"kind":"action","name":"%s","module":"std.prelude","members":[%s],"annotations":[]}' "$1" "$2"
}

takes() {
  printf '{"takes":{"text":"%s","annotations":[%s]},"annotations":[%s]}' "$1" "${3:-}" "${2:-}"
}

variant() {
  printf '{"variant":"%s","members":[%s],"annotations":[]}' "$1" "$2"
}

# check NAME DEFINITIONS EXIT LAST_LINE [STDERR_PATTERN]
check() {
  local name=$1 defs=$2 want_exit=$3 want_line=$4 want_err=${5:-}
  cases=$((cases + 1))
  printf '{"definitions":[%s]}' "$defs" > "$work/defs.json"
  local out status=0
  out=$(python3 -B "$tool" "$work/defs.json" 2> "$work/err") || status=$?
  if [ "$status" != "$want_exit" ] || [ "$(tail -n 1 <<< "$out")" != "$want_line" ] ||
     { [ -n "$want_err" ] && ! grep -qF -- "$want_err" "$work/err"; }; then
    failed=$((failed + 1))
    echo "FAIL $name: exit $status, '$(tail -n 1 <<< "$out")', stderr '$(tr '\n' ' ' < "$work/err")'" >&2
  fi
}

check "takes with a source on the line" \
  "$(action knead "$hands,$(takes '2..3 min' "$provisional")")" \
  0 "provenance: 1 values, 0 without source"

check "takes with a source on the value" \
  "$(action knead "$hands,$(takes '2..3 min' '' "$provisional")")" \
  0 "provenance: 1 values, 0 without source"

check "takes without a source" \
  "$(action knead "$hands,$(takes '2..3 min')")" \
  1 "provenance: 1 values, 1 without source" "without source: actions.knead.time = 2..3 min"

check "takes in a variant" \
  "$(action cook "$(variant oven "$hands,$(takes '30 min' "$provisional")"),$(variant pot "$hands,$(takes '10 min')")")" \
  1 "provenance: 2 values, 1 without source" "without source: actions.cook.variants[1].time = 10 min"

check "takes that names a parameter" \
  "$(action hold "$hands,$(takes time)")" \
  0 "provenance: 0 values, 0 without source"

check "uses without takes" \
  "$(action wipe "$hands")" \
  0 "provenance: 0 values, 0 without source"

check "takes of the action and of a variant" \
  "$(action warm "$(takes '1 min' "$provisional"),$(variant pan "$hands,$(takes '2..4 min' "$provisional")")")" \
  0 "provenance: 2 values, 0 without source"

check empty-input "" 1 "provenance: 0 values, 0 without source" "no definitions in module std"

echo "test-stdcheck-takes: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
