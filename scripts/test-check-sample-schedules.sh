#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-sample-schedules.py"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

# A fake ozen: it answers the command lines of the two runs of the sample soup, each only from
# the folder of the sample, with the file of $STUB_OUT for the run.
cat > "$work/ozen" <<'STUB'
#!/usr/bin/env bash
case "$(basename "$PWD"): $*" in
  "soup: check --format json --emit schedule --entry soup")
    cat "$STUB_OUT/plain.json" ;;
  "soup: check --format json --emit schedule --kitchen home --options weekday --cooks 2 --entry party --servings 4")
    cat "$STUB_OUT/full.json" ;;
  *)
    echo "unexpected command in $(basename "$PWD"): $*" >&2
    exit 2 ;;
esac
STUB
chmod +x "$work/ozen"

# gen.py STATEMENT...: prints the output of a run, after the statements changed it. D is the
# output, S the schedule and T its tasks.
cat > "$work/gen.py" <<'GEN'
import json
import sys


def time(seconds):
    return {"den": 1, "num": seconds}


def task(ident, kind, op, start, lo, hi, deps, cook, uses, wave=None, unattended=False):
    return {"cook": cook, "deps": deps, "endHi": time(hi), "endLo": time(lo), "food": "Rice/raw", "id": ident,
            "kind": kind, "leaves": [], "op": op, "start": time(start), "targets": [], "unattended": unattended,
            "uses": uses, "wave": wave}


T = [
    task(2, "op", "wash", 0, 60, 180, [], 1, ["sink#1"]),
    task(3, "op", "soak", 180, 1980, 1980, [2], None, ["bowl#1"], unattended=True),
    task(4, "op", "simmer", 1980, 2400, 2580, [3], 1, ["stove#1", "pot#1"]),
    task(5, "plate", "perPerson", 2580, 2640, 2700, [4, 2], 1, [], wave=1),
]
S = {"cleanup": "none", "cooks": 1, "dishes": [], "holds": [], "resources": [], "rules": [], "schemaVersion": 1,
     "tasks": T, "waves": [{"after": None, "gap": time(0), "id": 1, "serveAt": time(2700)}]}
D = {"diagnostics": [], "entry": "soup", "level": 2, "schedules": [{"name": "soup", "schedule": S}]}
for statement in sys.argv[1:]:
    exec(statement)
print(json.dumps(D, ensure_ascii=False))
GEN

gen() {
  python3 -B "$work/gen.py" "$@"
}

cases=0
failed=0

# Puts back the samples, the schedules before and the outputs of the stub, all the same.
fresh() {
  rm -rf "$work/samples" "$work/before" "$work/out"
  mkdir -p "$work/samples/soup" "$work/samples/notes" "$work/before" "$work/out"
  # The word of the comment is not `choose`, so the sample counts.
  printf '// for a chooser of soups\nrecipe soup {}\n' > "$work/samples/soup/soup.ozen"
  cat > "$work/samples/soup/expect.yaml" <<'YAML'
entry: soup
runs:
  - name: plain
    expect:
      errors: 0
  - name: full
    kitchen: home
    options: weekday
    cooks: 2
    entry: party
    args: [--servings, 4]
YAML
  printf 'recipe notes {}\n' > "$work/samples/notes/notes.ozen"
  gen > "$work/out/plain.json"
  gen > "$work/out/full.json"
  gen 'del D["diagnostics"]' > "$work/before/soup--plain.json"
  gen 'del D["diagnostics"]' > "$work/before/soup--full.json"
}

# A sample with a `choose`; the stub answers none of its runs.
add_choose_sample() {
  mkdir -p "$work/samples/menu"
  printf 'menu dinner {\n  choose main { soup }\n}\n' > "$work/samples/menu/dinner.ozen"
  printf 'entry: dinner\nruns:\n  - name: even\n  - name: picks\n' > "$work/samples/menu/expect.yaml"
}

# expect NAME WANT STATUS STDERR: STDERR is a pattern that a line of stderr matches, or "-" for
# an empty stderr. The paths are relative, as in the goal.
expect() {
  local name=$1 want=$2 want_status=$3 pattern=$4 got status ok=1
  cases=$((cases + 1))
  got=$(cd "$work" && STUB_OUT="$work/out" python3 -B "$checker" --before before --ozen ./ozen samples 2> "$work/err")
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

# changed NAME STDERR STATEMENT...: the output of the run plain differs by the statements.
changed() {
  local name=$1 pattern=$2
  shift 2
  fresh
  gen "$@" > "$work/out/plain.json"
  expect "$name" 'schedules: 2 runs, 1 differ' 1 "$pattern"
}

# same NAME STATEMENT...: the statements change nothing that is compared.
same() {
  local name=$1
  shift
  fresh
  gen "$@" > "$work/out/plain.json"
  expect "$name" 'schedules: 2 runs, 0 differ' 0 -
}

fresh
expect same 'schedules: 2 runs, 0 differ' 0 -

changed end-hi '^soup/plain: schedule soup: task 2 \(op soak\): endHi 2000, was 1980$' 'T[1]["endHi"]["num"] = 2000'
changed end-lo 'task 1 \(op wash\): endLo 90, was 60$' 'T[0]["endLo"]["num"] = 90'
changed start 'task 3 \(op simmer\): start 2000, was 1980$' 'T[2]["start"]["num"] = 2000'
changed order 'task 1 \(op wash\): op "soak", was "wash"$' 'T[0], T[1] = T[1], T[0]'
changed extra-task 'schedule soup: 5 tasks, were 4$' 'T.append(task(6, "wipe", "wipe", 2700, 2760, 2760, [5], 1, []))'
changed missing-task 'schedule soup: 3 tasks, were 4$' 'del T[3]'
changed kind 'task 3 \(op simmer\): kind "run", was "op"$' 'T[2]["kind"] = "run"'
changed op 'task 3 \(op simmer\): op "boil", was "simmer"$' 'T[2]["op"] = "boil"'
changed cook 'task 3 \(op simmer\): cook 2, was 1$' 'T[2]["cook"] = 2'
changed unattended 'task 3 \(op simmer\): unattended true, was false$' 'T[2]["unattended"] = True'
changed uses 'task 3 \(op simmer\): uses \["stove#2", "pot#1"\], was' 'T[2]["uses"][0] = "stove#2"'
changed task-wave 'task 4 \(plate perPerson\): wave null, was 1$' 'T[3]["wave"] = None'
changed deps 'task 4 \(plate perPerson\): deps on tasks \[2, 3\], were \[1, 3\]$' 'T[3]["deps"] = [4, 3]'
changed deps-fewer 'task 4 \(plate perPerson\): deps on tasks \[3\], were \[1, 3\]$' 'T[3]["deps"] = [4]'
changed cooks 'schedule soup: cooks 2, was 1$' 'S["cooks"] = 2'
changed serve-at 'wave 1: serveAt 2760, was 2700$' 'S["waves"][0]["serveAt"]["num"] = 2760'
changed gap 'wave 1: gap 60, was 0$' 'S["waves"][0]["gap"]["num"] = 60'
changed wave-after 'wave 1: after 1, was null$' 'S["waves"][0]["after"] = 1'
changed extra-wave 'schedule soup: 2 waves, were 1$' 'S["waves"].append({"after": 1, "gap": time(0), "id": 2, "serveAt": time(3000)})'
changed schedule-name 'soup/plain: schedules \["broth"\], were \["soup"\]$' 'D["schedules"][0]["name"] = "broth"'
changed extra-schedule 'soup/plain: schedules \["soup", "side"\], were \["soup"\]$' 'D["schedules"].append({"name": "side", "schedule": S})'
changed no-schedules 'soup/plain: schedules \[\], were \["soup"\]$' 'D["schedules"] = []'

# What the plan changes without changing a schedule: the types of the foods, the numbers of
# the tasks, and the parts of the output that are not the tasks, the cooks or the waves.
same food-and-id \
  'for t in T: t["food"] = "Food<Rice>"' \
  'for t in T: t["id"] += 10; t["deps"] = [d + 10 for d in reversed(t["deps"])]'
same other-parts \
  'T[2]["leaves"] = [{"dirt": "starch", "food": "Rice", "resource": "pot#1"}]' \
  'T[3]["targets"] = ["Diner"]' \
  'S["rules"] = [{"dirt": "starch"}]; S["resources"] = [{"id": "pot#1"}]; S["dishes"] = ["soup"]' \
  'S["holds"] = [1]; S["schemaVersion"] = 2; S["cleanup"] = "all"; D["level"] = 3; D["entry"] = "x"'
same equal-fraction 'T[0]["endHi"] = {"den": 2, "num": 360}'

fresh
printf 'not json\n' > "$work/out/plain.json"
expect not-json 'schedules: 2 runs, 1 differ' 1 '^soup/plain: no JSON output$'

fresh
rm "$work/before/soup--full.json"
expect no-before 'schedules: 2 runs, 1 differ' 1 '^soup/full: no schedule before: before/soup--full\.json$'

fresh
printf 'not json\n' > "$work/before/soup--full.json"
expect before-not-json 'schedules: 2 runs, 1 differ' 1 '^soup/full: not JSON: before/soup--full\.json$'

fresh
add_choose_sample
expect choose-skipped 'schedules: 2 runs, 0 differ' 0 -

fresh
add_choose_sample
rm -r "$work/samples/soup"
expect only-choose 'schedules: 0 runs, 0 differ' 1 -

fresh
printf 'recipe soup { choose }\n' > "$work/samples/soup/extra.ozen"
expect choose-in-any-file 'schedules: 0 runs, 0 differ' 1 -

# The stub answers a run only when every argument of the run reaches it.
argument() {
  local name=$1 edit=$2
  fresh
  sed -i "$edit" "$work/samples/soup/expect.yaml"
  expect "$name" 'schedules: 2 runs, 1 differ' 1 '^soup/full: no JSON output: unexpected command in soup: check '
}

argument kitchen 's/kitchen: home/kitchen: cafe/'
argument no-kitchen '/kitchen: home/d'
argument options 's/options: weekday/options: holiday/'
argument cooks 's/cooks: 2/cooks: 3/'
argument run-entry 's/entry: party/entry: lunch/'
argument args 's/--servings, 4/--servings, 6/'

fresh
sed -i 's/^entry: soup/entry: stew/' "$work/samples/soup/expect.yaml"
expect file-entry 'schedules: 2 runs, 1 differ' 1 '^soup/plain: no JSON output: unexpected command in soup: check .* --entry stew$'

echo "check-sample-schedules: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
