#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-ir-invariant.py"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

# A fake ozen: it prints NAME.json for a file NAME.ozen, or result.json in a folder, and only for
# the command line that NAME.argv or argv in the folder holds.
cat > "$work/ozen" <<'STUB'
#!/usr/bin/env bash
last=${!#}
if [ -f argv ]; then
  argv=argv; out=result.json
else
  argv="${last%.ozen}.argv"; out="${last%.ozen}.json"
fi
if [ "$(cat "$argv")" != "$*" ]; then
  echo "unexpected command in $(basename "$PWD"): $*" >&2
  exit 2
fi
cat "$out"
STUB
chmod +x "$work/ozen"

# gen.py STATEMENT...: prints a result, after the statements changed it. D is the result, N the
# nodes of its dish, S its signatures and K the kinds of its definitions.
cat > "$work/gen.py" <<'GEN'
import json
import sys


def sig(name, params, output):
    return {"name": name, "module": "m", "params": [{"name": p, "type": t, "default": None} for p, t in params],
            "output": output, "requires": [], "variants": [], "provisional": False}


def node(ident, kind, label, inputs, type_):
    return {"id": ident, "kind": kind, "label": label, "inputs": [{"node": i, "part": None} for i in inputs],
            "type": type_}


S = [
    sig("wash", [("x", "Food")], "x<prep has washed>"),
    sig("season", [("x", "Pork<doneness: raw>"), ("heat", "Heat")], "x<doneness: done>"),
    sig("rub", [("x", "Meat")], "x<prep has rubbed>"),
    sig("pile", [("xs", "[Food]")], "Mixture"),
    sig("halve", [("x", "Food")], "(x<head>, x<back>)"),
    sig("store", [("x", "Food")], None),
]
K = {"Pork": "ingredient", "Meat": "trait", "Heat": "enum"}
N = [
    node(1, "in", "pork", [], "Pork"),
    node(2, "op", "wash", [1], "Pork"),
    node(3, "op", "season", [2], "Pork"),
    node(4, "op", "rub", [3], "Pork"),
    node(5, "op", "pile", [], "Mixture"),
    node(6, "op", "halve", [4], None),
    node(7, "op", "store", [6], None),
    node(8, "plate", "perPerson", [6], None),
]
D = {"schemaVersion": 1, "outcome": {"status": "ok", "errors": 0, "warnings": 0, "infos": 0},
     "diagnostics": [], "signatures": S, "ir": [{"name": "soup", "nodes": N}]}
for statement in sys.argv[1:]:
    exec(statement)
D["definitions"] = {"definitions": [{"kind": k, "name": n} for n, k in K.items()], "diagnostics": []}
print(json.dumps(D))
GEN

gen() {
  python3 -B "$work/gen.py" "$@"
}

cat > "$work/schema.json" <<'JSON'
{"type": "object", "required": ["outcome"],
 "properties": {"outcome": {"type": "object", "required": ["errors"],
                            "properties": {"errors": {"type": "integer", "minimum": 0}}}}}
JSON

cases=0
failed=0

# Puts back a file golden with arguments and a folder golden whose file is not an entry of its own.
fresh() {
  rm -rf "$work/tests"
  mkdir -p "$work/tests/a" "$work/tests/pack/recipes"
  printf '// args: debug schedule --entry dinner --cooks 2 --estimates off\nrecipe soup {}\n' > "$work/tests/a/soup.ozen"
  printf 'check --format json --emit ir,signatures,definitions --entry dinner --estimates off soup.ozen' > "$work/tests/a/soup.argv"
  gen > "$work/tests/a/soup.json"
  printf 'check --options today -k kitchen.ozen --level 2\n' > "$work/tests/pack/args"
  printf 'pack\n' > "$work/tests/pack/expected.out"
  printf 'recipe broth {}\n' > "$work/tests/pack/recipes/broth.ozen"
  printf 'check --format json --emit ir,signatures,definitions --options today -k kitchen.ozen' > "$work/tests/pack/argv"
  gen > "$work/tests/pack/result.json"
}

# expect NAME WANT STATUS STDERR [ARG...]: STDERR is a pattern that a line of stderr matches, or
# "-" for an empty stderr.
expect() {
  local name=$1 want=$2 want_status=$3 pattern=$4 got status ok=1
  shift 4
  cases=$((cases + 1))
  got=$(cd "$work" && python3 -B "$checker" --ozen ./ozen --schema schema.json "$@" tests 2> "$work/err")
  status=$?
  got=$(tail -n 1 <<< "$got")
  if [ "$got" != "$want" ] || [ "$status" -ne "$want_status" ]; then ok=0; fi
  if [ "$pattern" = "-" ]; then
    [ -s "$work/err" ] && ok=0
  elif ! grep -qE -- "$pattern" "$work/err"; then
    ok=0
  fi
  if [ "$ok" -eq 0 ]; then
    echo "FAIL $name: got '$got' (status $status), want '$want' (status $want_status), stderr:" >&2
    sed 's/^/  /' "$work/err" >&2
    failed=$((failed + 1))
  fi
}

# problem NAME STDERR STATEMENT...: the statements make one problem in the file golden.
problem() {
  local name=$1 pattern=$2
  shift 2
  fresh
  gen "$@" > "$work/tests/a/soup.json"
  expect "$name" 'ir-invariant: 2 results, 1 problems' 1 "$pattern"
}

# fine NAME STATEMENT...: the statements make no problem.
fine() {
  local name=$1
  shift
  fresh
  gen "$@" > "$work/tests/a/soup.json"
  expect "$name" 'ir-invariant: 2 results, 0 problems' 0 -
}

fresh
expect same 'ir-invariant: 2 results, 0 problems' 0 -

problem no-input '^tests/a/soup\.ozen: soup node 2 \(wash\): 0 inputs for 1 food parameters$' 'N[1]["inputs"] = []'
problem no-input-ingredient '^tests/a/soup\.ozen: soup node 3 \(season\): 0 inputs for 1 food parameters$' 'N[2]["inputs"] = []'
problem no-input-trait '^tests/a/soup\.ozen: soup node 4 \(rub\): 0 inputs for 1 food parameters$' 'N[3]["inputs"] = []'
problem enum-as-food '^tests/a/soup\.ozen: soup node 3 \(season\): 1 inputs for 2 food parameters$' 'K["Heat"] = "alias"'
problem no-type '^tests/a/soup\.ozen: soup node 2 \(wash\): an op without an output type$' 'N[1]["type"] = None'
problem plate-empty '^tests/a/soup\.ozen: soup node 8 \(perPerson\): a plate without inputs$' 'N[7]["inputs"] = []'
fresh
printf 'error: no input\n' > "$work/tests/a/soup.json"
expect no-json 'ir-invariant: 1 results, 1 problems' 1 '^tests/a/soup\.ozen: no JSON output$'
fine list-empty 'N[4]["inputs"] = []'
fine tuple-no-type 'N[5]["type"] = None'
fine nothing-no-type 'N[6]["type"] = None'
fine unknown-action 'N[1]["label"] = "split"; N[1]["inputs"] = []; N[1]["type"] = None'
fine errors 'D["outcome"]["errors"] = 1; N[1]["inputs"] = []; N[7]["inputs"] = []'

fresh
printf 'check --format json --emit ir,signatures,definitions soup.ozen' > "$work/tests/a/soup.argv"
expect flags 'ir-invariant: 1 results, 1 problems' 1 '^tests/a/soup\.ozen: no JSON output$'

fresh
printf 'recipe broth {}\n' > "$work/tests/a/plain.ozen"
printf 'check --format json --emit ir,signatures,definitions plain.ozen' > "$work/tests/a/plain.argv"
gen > "$work/tests/a/plain.json"
expect no-args 'ir-invariant: 3 results, 0 problems' 0 -

fresh
gen 'N[1]["inputs"] = []' > "$work/tests/pack/result.json"
expect folder 'ir-invariant: 2 results, 1 problems' 1 '^tests/pack: soup node 2 \(wash\): 0 inputs for 1 food parameters$'

rm -rf "$work/tests"
mkdir -p "$work/tests"
expect empty-input 'ir-invariant: 0 results, 0 problems' 1 '^no entry in tests$'

fresh
expect valid 'schema: 2 results, 0 invalid' 0 - --validate-only
fresh
gen 'D["outcome"]["errors"] = -1' > "$work/tests/pack/result.json"
expect invalid 'schema: 2 results, 1 invalid' 1 '^tests/pack: outcome/errors: -1 is less than the minimum of 0$' --validate-only
fresh
gen 'N[1]["inputs"] = []' > "$work/tests/a/soup.json"
expect valid-ir-ignored 'schema: 2 results, 0 invalid' 0 - --validate-only

echo "check-ir-invariant: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
