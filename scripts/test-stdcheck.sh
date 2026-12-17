#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
ozen=${OZEN:-$root/build/core-gcc-release/ozen}
tools=$root/tools/stdcheck
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0

mkdir -p "$work/empty"
(cd "$work/empty" && "$ozen" debug definitions) > "$work/defs.json"
cp "$root/spec/sources/search-log.yaml" "$work/log.yaml"

mutate() {
  python3 - "$work/defs.json" "$work/m.json" "$1" <<'PY'
import json, sys
src, dst, what = sys.argv[1:4]
d = json.load(open(src, encoding="utf-8"))
defs = d["definitions"]
def find(kind, name):
    return next(x for x in defs if x["kind"] == kind and x["name"] == name)
def field(members, name):
    for m in members:
        if m.get("field") == name:
            return m
        if "section" in m:
            r = field(m["members"], name)
            if r:
                return r
if what == "upper-action":
    find("action", "wash")["name"] = "Wash"
elif what == "provisional-point":
    field(find("ingredient", "ChocolateSauce")["members"], "density")["values"][0]["text"] = "1.30 g/ml"
elif what == "fct-inline":
    chicken = find("ingredient", "Chicken")
    parts = next(m for m in chicken["members"] if m.get("section") == "parts")
    field(parts["members"], "refuse")["values"][0]["text"] = "10..20 %"
elif what == "unprovided":
    defs.remove(find("kind", "Blender"))
elif what == "drop-vessel":
    defs.remove(find("vessel", "Platter"))
elif what == "no-source":
    field(find("ingredient", "Rice")["members"], "density")["annotations"] = []
elif what == "estimates-no-source":
    field(find("extend ingredient", "Onion")["members"], "heatUp")["annotations"] = []
elif what == "estimates-at-no-source":
    field(find("extend ingredient", "Carrot")["members"], "at")["annotations"] = []
elif what == "estimates-property-no-source":
    find("property", "riseTime")["annotations"] = []
elif what == "estimates-property-quote":
    find("property", "waitLimit")["value"]["text"] = "3 h"
elif what == "estimates-no-quote":
    src = find("source", "cdcPreventingFoodPoisoning")
    src["members"] = [m for m in src["members"] if m.get("field") != "quote"]
elif what.startswith("cdc-"):
    src = find("source", "cdcPreventingFoodPoisoning")
    def put(name, text):
        m = next((m for m in src["members"] if m.get("field") == name), None)
        if m is None:
            m = {"field": name, "values": [{"text": text, "annotations": []}], "annotations": []}
            src["members"].append(m)
        m["values"][0]["text"] = text
    def drop(name):
        src["members"] = [m for m in src["members"] if m.get("field") != name]
    kind, _, change = what[4:].partition(":")
    put("kind", kind)
    if change == "no-location":
        drop("location")
    elif change == "no-publisher":
        drop("publisher")
    elif change == "host":
        put("url", '"https://example.com/food-safety/prevention/index.html"')
    elif change == "upper":
        find("property", "waitLimit")["value"]["text"] = "2..4 h"
    elif change == "basis":
        put("basis", '"2 h, the time the quote gives, restated"')
    elif change == "basis-upper":
        put("basis", '"2 h, the time the quote gives, restated"')
        find("property", "waitLimit")["value"]["text"] = "2..4 h"
elif what == "min-doneness-missing":
    props = field(find("ingredient", "Rice")["members"], "minDoneness")
    rice = next(m for m in find("ingredient", "Rice")["members"] if m.get("section") == "props")
    rice["members"].remove(props)
elif what == "quote":
    rice = find("action", "cookRice")
    cooker = next(m for m in rice["members"] if m.get("variant") == "cooker")
    next(m["takes"] for m in cooker["members"] if m.get("takes"))["text"] = "42..55 min"
json.dump(d, open(dst, "w", encoding="utf-8"))
PY
}

expect() {
  local name=$1 want=$2 got
  shift 2
  cases=$((cases + 1))
  got=$("$@" 2>/dev/null | tail -n 1) || true
  if [[ ! $got =~ $want ]]; then
    echo "FAIL $name: got '$got', want /$want/" >&2
    failed=$((failed + 1))
  fi
}

expect_exit() {
  local name=$1 status=$2 want=$3 line=$4 got out code=0
  shift 4
  cases=$((cases + 1))
  out=$("$@" 2>&1) || code=$?
  got=$(printf '%s\n' "$out" | tail -n 1)
  if [ "$code" -ne "$status" ] || [[ ! $got =~ $want ]] || { [ -n "$line" ] && ! grep -qxF -- "$line" <<<"$out"; }; then
    echo "FAIL $name: exit $code, got '$got', want exit $status, /$want/${line:+ and the line '$line'}" >&2
    failed=$((failed + 1))
  fi
}

expect_stderr() {
  local name=$1 code=$2 want=$3 got status=0
  shift 3
  cases=$((cases + 1))
  got=$("$@" 2>&1 >/dev/null) || status=$?
  if [ "$status" -ne "$code" ] || [ "$got" != "$want" ]; then
    echo "FAIL $name: ended with $status and '$got', want $code and '$want'" >&2
    failed=$((failed + 1))
  fi
}

unlisted_defs() {
  python3 - "$@" <<'PY'
import json, sys
dst, extras = sys.argv[1], sys.argv[2:]
def d(kind, name, module="std.prelude", supers=()):
    return {"kind": kind, "name": name, "module": module, "supers": [{"name": s} for s in supers]}
defs = [d("dimension", "Mass"), d("unit", "g"), d("axis", "form"), d("ingredient", "Rice"),
        d("alias", "CookedRice"), d("action", "wash"), d("kind", "Blender"), d("vessel", "Pot"),
        d("dirt", "Grease"), d("rule", "washFirst"), d("trait", "Capability")]
more = {"ignored": [d("enum", "CutStyle"), d("type", "Options"), d("property", "waitLimit"),
                    d("source", "cdc", "std.sources")],
        "other": [d("action", "stir", "recipes"), d("trait", "Local", "recipes")],
        "capability": [d("trait", "Holding", supers=["Capability"])],
        "module-unit": [d("unit", "cup", "std.units.jp")],
        "none": None}
if "none" in extras:
    defs = []
for e in extras:
    defs += more[e] or []
json.dump({"definitions": defs}, open(dst, "w", encoding="utf-8"))
PY
}
cat > "$work/u1.yaml" <<'YAML'
entries:
  - {kind: dimension, id: Mass}
  - {kind: unit, id: g}
  - {kind: axis, id: form}
  - {kind: axisValue, owner: form, id: whole}
  - {kind: ingredient, id: Rice}
  - {kind: alias, id: CookedRice}
YAML
cat > "$work/u2.yaml" <<'YAML'
entries:
  - {kind: action, id: wash}
  - {kind: kind, id: Blender}
  - {kind: vessel, id: Pot}
  - {kind: dirt, id: Grease}
  - {kind: rule, id: washFirst}
  - {kind: trait, id: Capability}
  - {kind: capability, id: Holding}
  - {kind: unit, id: std.units.jp.cup}
  - {kind: allergen, id: wheat}
YAML
U=(python3 -B "$tools/lists.py" --unlisted "$work/u1.yaml" "$work/u2.yaml")
unlisted_defs "$work/u.json"
expect_exit unlisted-ok 0 '^unlisted: 11 definitions, 0 unlisted$' '' "${U[@]}" "$work/u.json"
sed '/id: wash}/d' "$work/u2.yaml" > "$work/u2-no-wash.yaml"
expect_exit unlisted-action 1 '^unlisted: 11 definitions, 1 unlisted$' 'unlisted: action wash' \
  python3 -B "$tools/lists.py" --unlisted "$work/u1.yaml" "$work/u2-no-wash.yaml" "$work/u.json"
unlisted_defs "$work/u.json" ignored
expect_exit unlisted-enum-ignored 0 '^unlisted: 11 definitions, 0 unlisted$' '' "${U[@]}" "$work/u.json"
unlisted_defs "$work/u.json" other
expect_exit unlisted-other-module 0 '^unlisted: 11 definitions, 0 unlisted$' '' "${U[@]}" "$work/u.json"
unlisted_defs "$work/u.json" capability
expect_exit unlisted-capability 0 '^unlisted: 12 definitions, 0 unlisted$' '' "${U[@]}" "$work/u.json"
unlisted_defs "$work/u.json" module-unit
expect_exit unlisted-module-unit 0 '^unlisted: 12 definitions, 0 unlisted$' '' "${U[@]}" "$work/u.json"
unlisted_defs "$work/u.json" none
expect_exit unlisted-empty 1 '^unlisted: 0 definitions, 0 unlisted$' '' "${U[@]}" "$work/u.json"

L=(python3 -B "$tools/lists.py" "$root/spec/coverage/concept-lists.yaml" "$root/spec/coverage/concept-relations.yaml")
expect lists-ok ' 0 missing; values: [0-9]+ checked, 0 mismatched; relations: [0-9]+ listed, 0 mismatched$' "${L[@]}" "$work/defs.json"
mutate drop-vessel
expect lists-missing ' 1 missing;' "${L[@]}" "$work/m.json"
expect static-ok ' 0 naming, 0 provisional-point, 0 fct-inline, 0 fct-unknown, 0 capability-unprovided, 0 min-doneness-missing$' python3 -B "$tools/static.py" "$work/defs.json"
mutate upper-action
expect static-naming ' 1 naming,' python3 -B "$tools/static.py" "$work/m.json"
mutate provisional-point
expect static-point ' 1 provisional-point,' python3 -B "$tools/static.py" "$work/m.json"
mutate fct-inline
expect static-fct ' 1 fct-inline,' python3 -B "$tools/static.py" "$work/m.json"
mutate unprovided
expect static-unprovided ' 1 capability-unprovided,' python3 -B "$tools/static.py" "$work/m.json"
mutate min-doneness-missing
expect static-min-doneness ' 1 min-doneness-missing$' python3 -B "$tools/static.py" "$work/m.json"
csv=$root/data/mext-fct-2023/refuse.csv
grep -v '^12004,' "$csv" > "$work/fct.csv"
expect_exit fct-unknown 1 ' 1 fct-unknown,' 'fct-unknown: ingredients.Egg.props.refuse 12004' \
  python3 -B "$tools/static.py" --fct "$work/fct.csv" "$work/defs.json"
head -n 1 "$csv" > "$work/fct.csv"
expect_exit fct-empty-csv 1 " $(grep -o 'fct(mextFct2023' "$work/defs.json" | wc -l) fct-unknown," '' \
  python3 -B "$tools/static.py" --fct "$work/fct.csv" "$work/defs.json"
expect provenance-ok ' 0 without source$' python3 -B "$tools/provenance.py" "$work/defs.json"
mutate no-source
expect provenance-missing ' 1 without source$' python3 -B "$tools/provenance.py" "$work/m.json"
expect provenance-estimates '^provenance: [1-9][0-9]* values, 0 without source$' \
  python3 -B "$tools/provenance.py" --module estimates "$work/defs.json"
mutate estimates-no-source
expect provenance-estimates-missing ' 1 without source$' python3 -B "$tools/provenance.py" --module estimates "$work/m.json"
expect provenance-std-only ' 0 without source$' python3 -B "$tools/provenance.py" "$work/m.json"
mutate estimates-at-no-source
expect provenance-estimates-at ' 1 without source$' python3 -B "$tools/provenance.py" --module estimates "$work/m.json"
mutate estimates-property-no-source
expect provenance-estimates-record ' 3 without source$' python3 -B "$tools/provenance.py" --module estimates "$work/m.json"
S=(python3 -B "$tools/sources.py")
expect sources-estimates ' [1-9][0-9]* provisional, 0 missing fields, 0 quote mismatches, 0 provisional without search,' \
  "${S[@]}" --module estimates "$work/defs.json" "$root/stdlib/sources.ozen" "$work/log.yaml"
expect sources-ok ' 0 missing fields, 0 quote mismatches, 0 provisional without search, 0 pdf in repo$' "${S[@]}" "$work/defs.json" "$root/stdlib/sources.ozen" "$work/log.yaml"
mutate quote
expect sources-quote ' 1 quote mismatches,' "${S[@]}" "$work/m.json" "$root/stdlib/sources.ozen" "$work/log.yaml"
mutate estimates-property-quote
expect sources-estimates-property-quote ' 1 quote mismatches,' \
  "${S[@]}" --module estimates "$work/m.json" "$root/stdlib/sources.ozen" "$work/log.yaml"
mutate estimates-no-quote
expect sources-estimates-no-quote ' 1 missing fields, 1 quote mismatches,' \
  "${S[@]}" --module estimates "$work/m.json" "$root/stdlib/sources.ozen" "$work/log.yaml"
SUM='^sources: [0-9]+ primary, 0 guide, 0 calculation, [1-9][0-9]* provisional, 0 missing fields, 0 quote mismatches, 0 provisional without search, 0 pdf in repo$'
expect_exit sources-fct-ok 0 "$SUM" '' "${S[@]}" "$work/defs.json" "$root/stdlib/sources.ozen" "$work/log.yaml"
g=$("${S[@]}" --module estimates "$work/defs.json" "$root/stdlib/sources.ozen" "$work/log.yaml" 2>/dev/null |
  sed -n 's/^sources: [0-9]* primary, \([0-9]*\) guide, .*/\1/p') || true
g=${g:-0}
mutate cdc-guide
expect_exit sources-guide-ok 0 "^sources: 0 primary, $((g + 1)) guide, 0 calculation, [1-9][0-9]* provisional, 0 missing fields, 0 quote mismatches," '' \
  "${S[@]}" --module estimates "$work/m.json" "$root/stdlib/sources.ozen" "$work/log.yaml"
mutate cdc-guide:no-location
expect_exit sources-guide-missing-field 1 " $((g + 1)) guide, 0 calculation, [0-9]+ provisional, 1 missing fields," \
  'missing field: cdcPreventingFoodPoisoning.location' \
  "${S[@]}" --module estimates "$work/m.json" "$root/stdlib/sources.ozen" "$work/log.yaml"
mutate cdc-guide:no-publisher
expect_exit sources-guide-missing-publisher 1 " $((g + 1)) guide, 0 calculation, [0-9]+ provisional, 1 missing fields," \
  'missing field: cdcPreventingFoodPoisoning.publisher' \
  "${S[@]}" --module estimates "$work/m.json" "$root/stdlib/sources.ozen" "$work/log.yaml"
mutate cdc-primary:no-publisher
expect_exit sources-primary-no-publisher 0 "^sources: 1 primary, $g guide, 0 calculation, [0-9]+ provisional, 0 missing fields," '' \
  "${S[@]}" --module estimates "$work/m.json" "$root/stdlib/sources.ozen" "$work/log.yaml"
mutate cdc-guide:host
expect_exit sources-guide-host 1 " $((g + 1)) guide, " 'guide host: cdcPreventingFoodPoisoning example.com' \
  "${S[@]}" --module estimates "$work/m.json" "$root/stdlib/sources.ozen" "$work/log.yaml"
mutate cdc-guide:upper
expect_exit sources-guide-mismatch 1 " $((g + 1)) guide, 0 calculation, [0-9]+ provisional, 0 missing fields, 1 quote mismatches," \
  "quote mismatch: property.waitLimit = '2..4 h'" \
  "${S[@]}" --module estimates "$work/m.json" "$root/stdlib/sources.ozen" "$work/log.yaml"
mutate cdc-blog
expect_exit sources-unknown-kind 1 "^sources: 0 primary, $g guide, " 'unknown kind: property.waitLimit blog' \
  "${S[@]}" --module estimates "$work/m.json" "$root/stdlib/sources.ozen" "$work/log.yaml"
mutate cdc-calculation:basis
expect_exit sources-calculation-ok 0 "^sources: 0 primary, $g guide, 1 calculation, [1-9][0-9]* provisional, 0 missing fields, 0 quote mismatches," '' \
  "${S[@]}" --module estimates "$work/m.json" "$root/stdlib/sources.ozen" "$work/log.yaml"
mutate cdc-calculation
expect_exit sources-calculation-no-basis 1 " 1 calculation, [0-9]+ provisional, 1 missing fields," \
  'missing field: cdcPreventingFoodPoisoning.basis' \
  "${S[@]}" --module estimates "$work/m.json" "$root/stdlib/sources.ozen" "$work/log.yaml"
mutate cdc-calculation:basis-upper
expect_exit sources-calculation-mismatch 1 " 1 calculation, [0-9]+ provisional, 0 missing fields, 1 quote mismatches," \
  "quote mismatch: property.waitLimit = '2..4 h'" \
  "${S[@]}" --module estimates "$work/m.json" "$root/stdlib/sources.ozen" "$work/log.yaml"
sed -i '/property\.riseTime\.high$/d; /ingredients\.Potato\.estimates\.thickness$/d' "$work/log.yaml"
expect sources-estimates-unsearched ' 2 provisional without search,' \
  "${S[@]}" --module estimates "$work/defs.json" "$root/stdlib/sources.ozen" "$work/log.yaml"
cp "$root/spec/sources/search-log.yaml" "$work/log.yaml"
sed -i 's/ingredients\.Onion\.estimates\.heating\.simmer\.heatUp$/ingredients.Onion.props.heating.simmer.heatUp/' "$work/log.yaml"
expect sources-estimates-old-key ' [1-9] provisional without search,' \
  "${S[@]}" --module estimates "$work/defs.json" "$root/stdlib/sources.ozen" "$work/log.yaml"
cp "$root/spec/sources/search-log.yaml" "$work/log.yaml"
sed -i '/ingredients\.ChocolateSauce\.props\.density/d' "$work/log.yaml"
expect sources-unsearched ' 1 provisional without search,' "${S[@]}" "$work/defs.json" "$root/stdlib/sources.ozen" "$work/log.yaml"
sed -E 's/^    reason: .*/    reason: "No primary source was found."/' "$root/spec/sources/search-log.yaml" > "$work/log.yaml"
sed -i '0,/^      - .*/s//      - "食品 密度 比重 一覧 公的"/' "$work/log.yaml"
expect_stderr sources-query-japanese 0 '' "${S[@]}" "$work/defs.json" "$root/stdlib/sources.ozen" "$work/log.yaml"
awk '/^    reason: / && ++n == 3 { $0 = "    reason: \"一次情報不明\"" } 1' "$work/log.yaml" > "$work/ja.yaml"
line=$(grep -n '^    reason: "一次' "$work/ja.yaml" | cut -d: -f1)
date=$(head -n "$line" "$work/ja.yaml" | sed -n 's/^  - date: "\(.*\)"$/\1/p' | tail -n 1)
expect_stderr sources-reason-japanese 1 "reason not in English: $line $date" \
  "${S[@]}" "$work/defs.json" "$root/stdlib/sources.ozen" "$work/ja.yaml"
cp "$root/spec/sources/search-log.yaml" "$work/log.yaml"

printf '{"definitions":[]}\n' > "$work/none.json"
: > "$work/none.yaml"
cases=$((cases + 1))
for run in "lists.py $work/none.yaml $work/none.yaml $work/none.json" "static.py $work/none.json" \
    "provenance.py $work/none.json" "provenance.py --module estimates $work/none.json" \
    "sources.py $work/none.json $root/stdlib/sources.ozen $work/log.yaml"; do
  status=0
  python3 -B "$tools/"$run > /dev/null 2>&1 || status=$?
  if [ "$status" -ne 1 ]; then
    echo "FAIL empty-input: $run ended with $status" >&2
    failed=$((failed + 1))
    break
  fi
done

echo "test-stdcheck: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
