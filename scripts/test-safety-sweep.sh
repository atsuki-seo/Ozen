#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
tool="$here/safety-sweep.py"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
list=scripts/safety-sweep-exceptions.txt
why="the loss is outside the criterion of this plan"

# The fake ozen reads every .ozen file under its folder. Allergen<k> gives SAF004 (TYP013 for an unknown k), Hazard
# SAF001, a word soil SAF007 unless a line `dirt soil` drops its parent, `leaves: rawMeat` an SCH006 and a wash (a
# rinse when another leaves: comes first); Alergen< and Hazzard are NAM001. `cooks: 1 2` and --max-nodes stop the
# checks; SAF, SYN and MAC keep their severity when relaxed. The line `// fake: WORDS` asks for more: `closed` adds
# a fixed SAF008 to each NAM001, `nocause` a SAF008 whose cause is not shown, and `rounds N` makes a mutant show an
# error named roundK, K the number of names roundJ allowed, and drop its SAF004 once K reaches N. With
# `--emit definitions` it prints its registry of diagnostics, as ozen does.
cat > "$work/ozen" <<'FAKE'
#!/usr/bin/env python3
import json
import os
import re
import sys

STD = """trait Root
trait Hazard
trait Soiled
trait Allergen<kind: AllergenKind>
dirt soil : Soiled
dirt rawMeat : Hazard
ingredient Carrot : Root {
  leaves: soil
}
"""
args = sys.argv[1:]
if args[:2] == ["debug", "embedded-std"]:
    print("// file: prelude.ozen\n" + STD)
    sys.exit(0)
if not args or args[0] != "check":
    sys.exit(2)
allow, warn = [], []
for i, a in enumerate(args[:-1]):
    if a == "--allow":
        allow.append(args[i + 1])
    elif a == "--warn":
        warn.append(args[i + 1])
text = ""
for d, dirs, files in sorted(os.walk(".")):
    dirs.sort()
    for f in sorted(files):
        if f.endswith(".ozen"):
            text += open(os.path.join(d, f), encoding="utf-8").read()
marks = " ".join(re.findall(r"// fake: (.*)", text)).split()
ds, cleans = [], []


def diag(code, name, severity, *a):
    ds.append({"code": code, "name": name, "category": code[:3], "severity": severity, "args": list(a)})


stopped = True
if "cooks: 1 2" in text:
    diag("SYN003", "unexpectedToken", "error")
elif "--max-nodes" in args:
    diag("MAC003", "nodeLimit", "error")
elif "rounds" in marks:
    stopped = False
    n = int(marks[marks.index("rounds") + 1])
    k = sum(1 for a in allow if a.startswith("round"))
    mutant = "Alergen<" in text
    if mutant and k < n:
        diag("TST%03d" % k, "round%d" % k, "error")
    for kind in re.findall(r"\bAl+ergen<(\w+)>", text):
        if not (mutant and k >= n):
            diag("SAF004", "allergenServed", "error", kind)
else:
    stopped = False
    for kind in re.findall(r"\bAllergen<(\w+)>", text):
        if kind in ("wheat", "egg", "milk"):
            diag("SAF004", "allergenServed", "error", kind)
        else:
            diag("TYP013", "axisValue", "error", kind)
    for typo in re.findall(r"\b(Alergen|Hazzard)\b", text):
        diag("NAM001", "undefined", "error", typo)
        if "closed" in marks:
            diag("SAF008", "safetyUnknown", "error", "Roll", "NAM001")
    for _ in re.findall(r"\bHazard\b", text):
        diag("SAF001", "undercooked", "error", "Pork", "raw")
    shadowed = re.search(r"(?m)^dirt soil\s*$", text)
    if shadowed:
        diag("NAM006", "localOverride", "info", "soil")
    elif re.search(r"\bsoil\b", text):
        diag("SAF007", "soilServed", "error", "Carrot")
    if "leaves: rawMeat" in text:
        first = re.search(r"leaves: (\w+)", text).group(1)
        diag("SCH006", "washInserted", "info", "board#1", "rawMeat")
        cleans.append({"resource": "board#1", "level": "wash" if first == "rawMeat" else "rinse"})
    if "nocause" in marks:
        diag("SAF008", "safetyUnknown", "error", "Prok", "NAM001")
out, kept = [], False
for d in ds:
    fixed = d["code"].startswith("SAF") or d["category"] in ("SYN", "MAC")
    if d["name"] in allow or d["category"] in allow:
        if fixed:
            kept = True
            out.append(d)
        continue
    if d["name"] in warn:
        if fixed:
            kept = True
        elif d["severity"] == "error":
            d["severity"] = "warning"
    out.append(d)
if kept:
    out.append({"code": "SAF002", "name": "fixedSeverity", "category": "SAF", "severity": "info", "args": []})
status = "error" if any(d["severity"] == "error" for d in out) else "ok"
tasks = [{"kind": c["level"], "cleans": c} for c in cleans]
doc = {"outcome": {"status": status}, "diagnostics": out,
       "schedules": [] if stopped else [{"name": "dish", "schedule": {"tasks": tasks}}]}
if "definitions" in args:
    doc["definitions"] = {"diagnostics": [{"code": c, "name": n} for c, n in (
        ("SYN003", "unexpectedToken"), ("MAC003", "nodeLimit"), ("NAM001", "undefined"), ("NAM006", "localOverride"),
        ("TYP013", "axisValue"), ("SCH006", "washInserted"), ("SAF001", "undercooked"), ("SAF002", "fixedSeverity"),
        ("SAF004", "allergenServed"), ("SAF007", "soilServed"), ("SAF008", "safetyUnknown"))]}
print(json.dumps(doc))
FAKE
chmod +x "$work/ozen"

cases=0
failed=0

# tree: a new scratch tree of the repository's shape, its path printed.
tree() {
  local t
  t=$(mktemp -d "$work/tree.XXXXXX")
  mkdir -p "$t/tests/golden" "$t/scripts"
  printf '%s\n' "$t"
}

# golden TREE NAME TEXT: a golden of one file that runs check.
golden() {
  printf '// args: check\n%s\n' "$3" > "$1/tests/golden/$2.ozen"
}

# exceptions TREE LINE...: the list of exceptions with its header.
exceptions() {
  local t=$1
  shift
  { echo "# CASE<TAB>KIND<TAB>REASON"; [ $# -eq 0 ] || printf '%s\n' "$@"; } > "$t/$list"
}

# expect NAME TREE WANT_LAST WANT_STATUS WANT_LINE ARGS...: WANT_LINE (or -) is a line the output must hold.
expect() {
  local name=$1 t=$2 want_last=$3 want_status=$4 want_line=$5 out got got_status
  shift 5
  cases=$((cases + 1))
  out=$(cd "$t" && python3 -B "$tool" "$@" 2>&1)
  got_status=$?
  got=$(tail -n 1 <<< "$out")
  if [ "$got" != "$want_last" ] || [ "$got_status" -ne "$want_status" ] ||
     { [ "$want_line" != - ] && ! grep -qxF -- "$want_line" <<< "$out"; }; then
    echo "FAIL $name: got '$got' (status $got_status), want '$want_last' (status $want_status) and '$want_line': $(tr '\n' ';' <<< "$out")" >&2
    failed=$((failed + 1))
  fi
}

oz=(--ozen "$work/ozen")
roll='ingredient Roll : Allergen<wheat> {
}'
pork='ingredient Pork : Hazard {
}'

t=$(tree)
rmdir "$t/tests/golden"
expect empty-input "$t" "safety_sweep: 0 cases, 0 mutants, 0 silent, 0 excused, 0 closed" 1 \
  "no case shows a safety judgement" "${oz[@]}"

t=$(tree)
golden "$t" plain 'recipe plain {
}'
expect sweep-empty "$t" "safety_sweep: 0 cases, 0 mutants, 0 silent, 0 excused, 0 closed" 1 \
  "no case shows a safety judgement" "${oz[@]}"

t=$(tree)
golden "$t" pork "$pork"
expect sweep-silent "$t" "safety_sweep: 1 cases, 1 mutants, 1 silent, 0 excused, 0 closed" 1 \
  "silent: tests/golden/pork.ozen [pork.ozen] pork.ozen trait-typo:Hazard 1: --allow undefined" \
  "${oz[@]}" --kinds trait-typo:Hazard

t=$(tree)
golden "$t" pork "// fake: closed
$pork"
expect sweep-closed "$t" "safety_sweep: 1 cases, 1 mutants, 0 silent, 0 excused, 1 closed" 0 - \
  "${oz[@]}" --kinds trait-typo:Hazard

t=$(tree)
golden "$t" pork 'ingredient Pork : Thing {
  leaves: rawMeat
}'
expect sweep-rinse "$t" "safety_sweep: 1 cases, 1 mutants, 1 silent, 0 excused, 0 closed" 1 \
  "silent: tests/golden/pork.ozen [pork.ozen] pork.ozen leaves-before 1: as is" "${oz[@]}" --kinds leaves-before

t=$(tree)
golden "$t" rolls "$roll
${roll/Roll/Bun}
${roll/Roll/Loaf}"
expect sweep-two-matches "$t" "safety_sweep: 1 cases, 2 mutants, 0 silent, 0 excused, 2 closed" 0 - \
  "${oz[@]}" --kinds trait-typo:Allergen

t=$(tree)
golden "$t" roll "// fake: rounds 5
$roll"
expect sweep-rounds "$t" "safety_sweep: 1 cases, 1 mutants, 0 silent, 0 excused, 0 closed" 0 - \
  "${oz[@]}" --kinds trait-typo:Allergen

t=$(tree)
golden "$t" roll "// fake: rounds 4
$roll"
expect sweep-rounds-four "$t" "safety_sweep: 1 cases, 1 mutants, 1 silent, 0 excused, 0 closed" 1 \
  "silent: tests/golden/roll.ozen [roll.ozen] roll.ozen trait-typo:Allergen 1: --allow round0 --allow round1 --allow round2 --allow round3" \
  "${oz[@]}" --kinds trait-typo:Allergen

t=$(tree)
want=$(printf '%s\n' syntax-elsewhere limit trait-typo:Allergen trait-typo:Hazard kind-typo:trait kind-typo:diner \
  food-typo:type food-typo:implicit food-typo:buy food-typo:alias field-typo:minDoneness field-typo:leaves \
  value-typo:minDoneness value-typo:leaves options-typo:diners shadow:traits shadow:leaves shadow:both redeclare \
  plus compare \
  typearg-first typearg-last allergen-kind initial-before record-key leaves-before leaves-after diners-before \
  diners-after allergies-before allergies-after)
cases=$((cases + 1))
got=$(cd "$t" && python3 -B "$tool" --list-kinds 2>&1)
if [ "$got" != "$want" ]; then
  echo "FAIL sweep-list-kinds: got $(tr '\n' ' ' <<< "$got")" >&2
  failed=$((failed + 1))
fi

t=$(tree)
golden "$t" salad 'recipe salad {
  uses soil
}'
expect sweep-measured-kind "$t" "safety_sweep: 1 cases, 2 mutants, 0 silent, 0 excused, 2 closed" 0 - "${oz[@]}"
expect sweep-measured-kind-named "$t" "safety_sweep: 1 cases, 1 mutants, 1 silent, 0 excused, 0 closed" 1 \
  "silent: tests/golden/salad.ozen [salad.ozen] salad.ozen shadow:dirt 1: as is" "${oz[@]}" --kinds shadow:dirt

t=$(tree)
golden "$t" prok "// fake: nocause
recipe prok {
}"
expect sweep-cause-missing "$t" "safety_sweep: 1 cases, 1 mutants, 0 silent, 0 excused, 1 closed" 1 \
  'cause missing: tests/golden/prok.ozen prok.ozen: SAF008 ["Prok", "NAM001"]' "${oz[@]}" --kinds limit

# A case relaxed by name hides the cause it allows from every run, so the code's name comes from the registry.
t=$(tree)
printf '// args: check --allow undefined\n// fake: closed\n%s\n%s\n' "${pork/Hazard/Hazzard}" "${roll/Roll/Bun}" \
  > "$t/tests/golden/hazzard.ozen"
expect sweep-cause-allowed-base "$t" "safety_sweep: 1 cases, 1 mutants, 0 silent, 0 excused, 1 closed" 0 - \
  "${oz[@]}" --kinds limit

t=$(tree)
printf '// args: check --allow undefined\n// fake: closed\n%s\n' "$pork" > "$t/tests/golden/pork.ozen"
expect sweep-cause-allowed-mutant "$t" "safety_sweep: 1 cases, 1 mutants, 0 silent, 0 excused, 1 closed" 0 - \
  "${oz[@]}" --kinds trait-typo:Hazard

t=$(tree)
golden "$t" pork "$pork"
exceptions "$t" "tests/golden/pork.ozen	trait-typo:Hazard	$why"
expect sweep-excused "$t" "safety_sweep: 1 cases, 1 mutants, 0 silent, 1 excused, 0 closed" 0 \
  "excused: tests/golden/pork.ozen [pork.ozen] pork.ozen trait-typo:Hazard 1: --allow undefined" \
  "${oz[@]}" --kinds trait-typo:Hazard

t=$(tree)
golden "$t" pork "// fake: closed
$pork"
exceptions "$t" "tests/golden/pork.ozen	trait-typo:Hazard	$why" "tests/golden/pork.ozen	plus	$why"
expect stale-safety-sweep-exceptions "$t" "safety_sweep: 1 cases, 1 mutants, 0 silent, 0 excused, 1 closed" 1 \
  "stale: $list:2: tests/golden/pork.ozen trait-typo:Hazard excuses no silent mutant" \
  "${oz[@]}" --kinds trait-typo:Hazard

t=$(tree)
golden "$t" pork "$pork"
exceptions "$t" "tests/golden/pork.ozen	trait-typo:Hazard	a reason of five words"
expect sweep-reason-short "$t" "safety_sweep: 1 cases, 1 mutants, 1 silent, 0 excused, 0 closed" 1 \
  "$list:2: a reason of fewer than 6 words" "${oz[@]}" --kinds trait-typo:Hazard

t=$(tree)
mkdir -p "$t/tests/golden/pkg/deps/bakery"
: > "$t/tests/golden/pkg/expected.out"
printf 'recipe bake {\n}\n' > "$t/tests/golden/pkg/main.ozen"
printf '%s\n' "${roll/Roll/Bread}" > "$t/tests/golden/pkg/deps/bakery/bake.ozen"
expect sweep-deps "$t" "safety_sweep: 1 cases, 1 mutants, 1 silent, 0 excused, 0 closed" 1 \
  "silent: tests/golden/pkg [] deps/bakery/bake.ozen trait-typo:Allergen 1: --allow undefined" \
  "${oz[@]}" --kinds trait-typo:Allergen

t=$(tree)
golden "$t" roll "$roll"
expect sweep-kinds "$t" "safety_sweep: 1 cases, 1 mutants, 1 silent, 0 excused, 0 closed" 1 - \
  "${oz[@]}" --kinds trait-typo:Allergen
expect sweep-kinds-default "$t" "safety_sweep: 1 cases, 6 mutants, 3 silent, 0 excused, 2 closed" 1 - "${oz[@]}"
expect sweep-kinds-unknown "$t" "safety-sweep.py: error: unknown kind: nosuch" 2 - "${oz[@]}" --kinds nosuch

t=$(tree)
golden "$t" pork "$pork"
exceptions "$t"
expect lint-ok "$t" "safety-sweep-exceptions: 1 files, 0 lines, 0 refused, 0 stale" 0 - --lint
exceptions "$t" "tests/golden/pork.ozen	trait-typo:Hazard	$why"
expect lint-line "$t" "safety-sweep-exceptions: 1 files, 1 lines, 0 refused, 0 stale" 0 - --lint
exceptions "$t" "tests/golden/gone.ozen	trait-typo:Hazard	$why" "tests/golden/pork.ozen	nosuch	$why"
expect lint-stale "$t" "safety-sweep-exceptions: 1 files, 2 lines, 0 refused, 2 stale" 1 \
  "stale: $list:2: tests/golden/gone.ozen is not a golden or a sample" --lint
exceptions "$t" "tests/golden/pork.ozen	trait-typo:Hazard	five words are too few" \
  "tests/golden/pork.ozen trait-typo:Hazard $why"
expect lint-refused "$t" "safety-sweep-exceptions: 1 files, 2 lines, 2 refused, 0 stale" 1 \
  "$list:3: want CASE<TAB>KIND<TAB>REASON" --lint
rm "$t/$list"
expect lint-no-file "$t" "safety-sweep-exceptions: 0 files, 0 lines, 0 refused, 0 stale" 1 - --lint

echo "test-safety-sweep: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
