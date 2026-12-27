#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cat > "$work/defs.json" <<'JSON'
{"definitions": [
  {"kind": "action", "name": "cookRice", "params": [{"name": "x"}], "members": []},
  {"kind": "ingredient", "name": "Pork", "params": [], "members": [{"section": "parts", "members": [{"marker": "belly"}, {"section": "shoulderLoin", "members": []}]}]},
  {"kind": "vessel", "name": "SoupBowl", "params": [], "members": []},
  {"kind": "trait", "name": "RoundFish", "params": [], "members": [{"section": "parts", "members": [{"marker": "collar"}]}]}
], "diagnostics": [{"code": "NAM001", "name": "undefined"}]}
JSON
full() {
  mkdir -p "$1"
  printf '%s\n' "action-cook-rice = { \$x }を炊く" "ingredient-pork = 豚肉" "part-belly = バラ" "part-shoulder-loin = 肩ロース" \
    "vessel-soup-bowl = 汁椀" "part-collar = カマ" "trait-round-fish = 円筒形の魚" "diag-undefined = { \$arg1 } は定義されていません" > "$1/ja.ftl"
  printf '%s\n' "action-cook-rice = Cook { \$x }" "ingredient-pork = pork" "part-belly = belly" \
    "part-shoulder-loin = shoulder loin" "vessel-soup-bowl = soup bowl" "part-collar = collar" "trait-round-fish = round fish" "diag-undefined =" "    { \$arg1 } is not defined" > "$1/en.ftl"
}
cases=0
failed=0
expect() {
  local name=$1 want=$2 status=$3 dir=$4 defs=${5:-$work/defs.json} got st
  cases=$((cases + 1))
  got=$(node "$here/phrases-check.mjs" "$defs" "$dir" 2>/dev/null)
  st=$?
  if [ "$got" != "$want" ] || [ "$st" -ne "$status" ]; then
    echo "FAIL $name: got '$got' ($st)" >&2
    failed=$((failed + 1))
  fi
}
full "$work/ok"
expect complete "phrases: 8 keys, 0 missing in ja, 0 missing in en, 0 unknown args" 0 "$work/ok"
full "$work/missing"
sed -i '/^part-belly/d' "$work/missing/en.ftl"
expect missing-en "phrases: 8 keys, 0 missing in ja, 1 missing in en, 0 unknown args" 1 "$work/missing"
full "$work/unknown"
sed -i 's/^action-cook-rice = .*/action-cook-rice = { $x }を{ $time }炊く/' "$work/unknown/ja.ftl"
expect unknown-arg "phrases: 8 keys, 0 missing in ja, 0 missing in en, 1 unknown args" 1 "$work/unknown"
expect no-files "phrases: 8 keys, 8 missing in ja, 8 missing in en, 0 unknown args" 1 "$work/none"
echo '{"definitions": [{"kind": "axis", "name": "skin", "params": [], "values": ["intact", "removed"], "members": []}], "diagnostics": []}' > "$work/axis.json"
mkdir -p "$work/axis"
printf '%s\n' "value-intact = そのまま" "value-removed = 取り除いた" "field-tools = 道具" > "$work/axis/ja.ftl"
printf '%s\n' "value-intact = intact" "field-tools = tools" > "$work/axis/en.ftl"
expect axis-value "phrases: 2 keys, 0 missing in ja, 1 missing in en, 0 unknown args" 1 "$work/axis" "$work/axis.json"
echo '{"types": {"kitchen": [{"name": "tools"}], "options": [{"name": "cooks"}], "equipment": [], "vessels": []}}' > "$work/types.json"
cases=$((cases + 1))
got=$(node "$here/phrases-check.mjs" "$work/axis.json" "$work/axis" "$work/types.json" 2>/dev/null)
[ "$got" = "phrases: 4 keys, 1 missing in ja, 2 missing in en, 0 unknown args" ] || { echo "FAIL type-fields: got '$got'" >&2; failed=$((failed + 1)); }
echo '{"definitions": [], "diagnostics": []}' > "$work/empty.json"
expect empty-input "phrases: 0 keys, 0 missing in ja, 0 missing in en, 0 unknown args" 1 "$work/ok" "$work/empty.json"
cases=$((cases + 1))
node "$here/phrases-check.mjs" >/dev/null 2>&1
[ $? -eq 2 ] || { echo "FAIL usage" >&2; failed=$((failed + 1)); }
echo "test-phrases-check: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
