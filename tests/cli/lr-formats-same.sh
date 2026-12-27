#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
root=$(cd "$(dirname "$0")/../.." && pwd)
. "$(dirname "$0")/lib.sh"
es_version=$(sed -n 's/^ *version: *"\([^"]*\)".*/\1/p' "$root/estimates/package.ozen")
[ -n "$es_version" ] || fail "no version in estimates/package.ozen"

diags() {
  local format=$1 out
  shift
  out=$("$ozen" "$@" --format "$format" 2>/dev/null)
  python3 -c '
import json, re, sys
found = []
if sys.argv[1] == "text":
    line = re.compile(r"^(?:error|warning|info) (\S+) \S+ (\S+?)(?: args=(\[.*\]))?(?: (?:via|firstUse) \S+(?:, \S+)*)?: ", re.M)
    for m in line.finditer(sys.stdin.read()):
        found.append((m.group(1), m.group(2), json.loads(m.group(3) or "[]")))
elif sys.argv[1] == "json":
    doc = json.load(sys.stdin)
    for d in doc["diagnostics"]:
        a, b = d["span"]["start"], d["span"]["end"]
        where = "%s:%d:%d-%d:%d" % (doc["files"][d["span"]["file"]], a["line"], a["column"], b["line"], b["column"])
        found.append((d["code"], where, d["args"]))
else:
    for r in json.load(sys.stdin)["runs"][0]["results"]:
        p = r["locations"][0]["physicalLocation"]
        g = p["region"]
        where = "%s:%d:%d-%d:%d" % (p["artifactLocation"]["uri"], g["startLine"], g["startColumn"], g["endLine"], g["endColumn"])
        found.append((r["ruleId"], where, r["message"]["arguments"]))
for code, where, args in sorted(found):
    print(code, where, json.dumps(args))
' "$format" <<< "$out"
}

same() {
  local text json sarif
  text=$(diags text "$@") || fail "$*: the text output is not read"
  json=$(diags json "$@") || fail "$*: the JSON output is not read"
  sarif=$(diags sarif "$@") || fail "$*: the SARIF output is not read"
  want "$json" "$text" "$*: JSON against text"
  want "$sarif" "$text" "$*: SARIF against text"
}

mkdir book t4 config
cd book || exit 1
package
file dinner.ozen <<'OZEN'
import sides.{pickles}

menu dinner(people: 2) {
  let side = make pickles(servings: 2)
  serve main {
    plate perPerson on SmallBowl { side }
  }
}
OZEN
file sides.ozen <<'OZEN'
recipe pickles(servings: Count = 2) {
  ingredients {
    cucumber: 1 pcs per serving
    salt: [any amount]
  }
  let sliced = cucumber |> cut(slice, 3 mm)
  let salted = season(sliced, salt)
}

recipe salad {
  ingredients {
    onion: 1 pcs
  }
  let bare = peel(onion)
  let again = peel(bare)
}
OZEN

same check --entry dinner
"$ozen" check --entry dinner > /dev/null 2>&1
want "$?" 0 "check --entry dinner: status"
grep -q '^TYP006 ' <<< "$(diags text check --entry dinner)" && fail "check --entry dinner reports another dish"
same check
grep -q '^TYP006 sides.ozen:15:20-15:24 ' <<< "$(diags text check)" || fail "check without an entry lacks the other dish"
same check --entry salad

"$ozen" bundle dinner -o ../dinner.bundle.ozen > /dev/null 2>&1
want "$?" 0 "bundle dinner: status"
[ -s ../dinner.bundle.ozen ] || fail "bundle dinner wrote nothing"
checked=$("$ozen" check --entry salad 2>&1)
want "$?" 1 "check --entry salad: status"
bundled=$("$ozen" bundle sides.salad -o ../salad.bundle.ozen 2>&1)
want "$?" 1 "bundle sides.salad: status"
want "$bundled" "$checked" "bundle sides.salad against check --entry salad"
[ -e ../salad.bundle.ozen ] && fail "bundle sides.salad wrote a bundle"

cd ../t4 || exit 1
package
file karubiDon.ozen <<'OZEN'
menu karubiDon(people: 2) {
  let meat = buy Karubi 300 g
  let topping = meat |> fry(5 min, heat: high)
  serve main {
    plate perPerson on Donburi { topping }
  }
}
OZEN
file rawKarubi.ozen <<'OZEN'
menu rawKarubi(people: 2) {
  let meat = buy Karubi 300 g
  serve main {
    plate perPerson on FlatPlate { meat }
  }
}
OZEN
file kitchen.ozen <<'OZEN'
kitchen home {
  places {
    stove: IHStove { burners: 2 }
  }
  tools {
    pan: FryingPan
  }
  tableware {
    donburi: Donburi { count: 2 }
  }
}
OZEN

same check --kitchen home --entry karubiDon
out=$("$ozen" check --kitchen home --entry karubiDon 2>&1)
want "$?" 0 "check --kitchen home --entry karubiDon: status"
want "$out" "$(printf '%s\n%s\n%s\n%s\n%s' 'info ASM007 provisionalValue karubiDon.ozen:5:5-5:43 args=["plate"]: The time to plate is a provisional value' \
  '--> karubiDon.ozen:5' \
  ' |     plate perPerson on Donburi { topping }' \
  ' |     ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~' \
  'result ok errors=0 warnings=0 infos=1')" "check --kitchen home --entry karubiDon"
same check --kitchen home --entry rawKarubi
want "$(diags text check --kitchen home --entry rawKarubi | grep -c -e '^KIT003 ' -e '^SAF001 ')" 2 "errors of rawKarubi as its own entry"

cd ../config || exit 1
file gohan.ozen <<'OZEN'
kind AutoCooker : Tool, RiceCooking

kitchen home {
  tools {
    auto: AutoCooker
    bowl: MixingBowl
  }
}

options typo {
  cooks: 2
  serving: 3
}

recipe gohan {
  ingredients {
    rice: 300 g
    water: Water 450 ml
  }
  let cooked = rice |> soak |> cookRice(water)
}
OZEN

same check --options typo gohan.ozen
want "$(diags text check --options typo gohan.ozen)" "$(printf '%s\n%s\n%s' 'NAM013 gohan.ozen:12:3-12:13 ["Options", "serving"]' 'SAF008 gohan.ozen:10:9-10:13 ["diners", "NAM013"]' 'SCH003 gohan.ozen:20:16-20:47 ["cookRice", "microwave", "cooker", "earlier"]')" "check --options typo"
same check --kitchen home gohan.ozen
want "$(diags text check --kitchen home gohan.ozen)" "" "check --kitchen home"
