#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
oracle="$here/es-oracle.py"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

# A fake ozen: for each step of oracle.ozen whose text is a line of $work/answers ("TEXT<TAB>RANGE"), it
# prints the ASM010 of that range once, or $work/times times; for a step written with a time, it prints EST013
# when the time's upper end, rounded up to a whole second, is below the lower end of the range its until: form
# answers (or, with $work/short, below the end that file names; with "exact", not rounded up); for a step that
# adds a raw food to one heated with `let first`, it prints EST001 when the heated food's upper end is at most the
# raw food's lower end, as printed (or, with $work/order, its upper end), and never with $work/order set to
# "none"; for a run of rests of one food, it prints EST014 at the run's last rest when the summed time is above the
# package's waitLimit (with $work/wait set to "at", at or above it; set to "each", each rest judged alone); with
# $work/sources, it prints the line `estimates` naming the sources that file holds; for an uncovered simmer of 500 ml
# of water written with a time, it prints EST015 when the time is above the boil-away time, rounded up to a whole
# second, from the package's evaporationRate and, for a raw pot, its riseTime (with $work/boil set to "norise", the
# rise is left out), with the boil-away time's ends of a minute or more rounded outward to whole minutes; a pot
# whose onion weighs more than its 500 ml of water is not judged (with $work/boil set to "released", it is), and
# its oil is left out of the evaporating volume but not of the rise (with $work/boil set to "oil", it evaporates);
# for a step written with 60 s and until: whose until: form is not a line of $work/answers, it prints EST016 with
# the action, the food and the value (with $work/unjudged set to "stage", the leaf's stage in place of its type).
cat > "$work/ozen" <<'STUB'
#!/usr/bin/env python3
import math, os, re, sys
work = os.environ["ORACLE_WORK"]
answers = dict(l.rstrip("\n").split("\t") for l in open(os.path.join(work, "answers")) if l.strip())
times = int(open(os.path.join(work, "times")).read()) if os.path.exists(os.path.join(work, "times")) else 1
kind = open(os.path.join(work, "kind")).read().strip() if os.path.exists(os.path.join(work, "kind")) else "heating"
short = open(os.path.join(work, "short")).read().strip() if os.path.exists(os.path.join(work, "short")) else "lo"
order = open(os.path.join(work, "order")).read().strip() if os.path.exists(os.path.join(work, "order")) else "lo"
first = None
for n, line in enumerate(open(sys.argv[-1]), 1):
    m = re.match(r"  let out = (.*)$", line)
    if m and m.group(1) in answers:
        action = re.search(r"(\w+)\(until:", m.group(1)).group(1)
        for _ in range(times):
            print(f'info ASM010 estimatedDuration {sys.argv[-1]}:{n}:13-{n}:60 args=["{action}", "{answers[m.group(1)]}", "{kind}"]: estimated duration')
    t = re.match(r"  let out = (.*) \|> (\w+)\(time: ((\d+(?:\.\d+)?)(?:\.\.(\d+))? s)(?:, until: doneness >= (\w+))?\)$",
                 line)
    key = t and f"{t.group(1)} |> {t.group(2)}(until: doneness >= {t.group(6) or 'done'})"
    if t and key in answers:
        ends = answers[key].split()[0].split("..")
        end = int(ends[-1] if short == "hi" else ends[0])
        written = float(t.group(5) or t.group(4))
        if (written if short == "exact" else math.ceil(written)) < end:
            name = t.group(1).split()[0].capitalize()
            print(f'warning EST013 shortHeating {sys.argv[-1]}:{n}:13-{n}:60 args=["{t.group(2)}", "{name}", "{t.group(3)}", "{answers[key]}"]: short heating')
    h = re.match(r"  let first = (.*) \|> (\w+)\(time: 1 s\)$", line)
    if h:
        first = f"{h.group(1)} |> {h.group(2)}(until: doneness >= done)"
    r = re.match(r"  let out = \[first, (\w+?)2( .*)?\] \|> (\w+)\(time: 1 s\)$", line)
    raw = r and f"{r.group(1)}{r.group(2) or ''} |> {r.group(3)}(until: doneness >= done)"
    if r and first in answers and raw in answers and order != "none":
        hi = int(answers[first].split()[0].split("..")[-1])
        ends = answers[raw].split()[0].split("..")
        if hi <= int(ends[-1] if order == "hi" else ends[0]):
            print(f'warning EST001 unevenAddition {sys.argv[-1]}:{n}:13-{n}:60 args=["{first.split()[0].capitalize()}", "{r.group(1).capitalize()}"]: uneven addition')
prelude = os.path.join(work, "pkg", "prelude.ozen")
limit = re.search(r"^property waitLimit = (\d+) h", open(prelude).read(), re.M) if os.path.exists(prelude) else None
wait = open(os.path.join(work, "wait")).read().strip() if os.path.exists(os.path.join(work, "wait")) else "sum"
src = open(sys.argv[-1]).read().split("\n")
run, name = 0, ""
for n, line in enumerate(src, 1):
    w = re.match(r"  let w(\d+) = (\w+) \|> rest\(time: (\d+) s\)$", line)
    if not w or limit is None:
        continue
    name = w.group(2).capitalize() if w.group(1) == "0" else name
    run = int(w.group(3)) + (run if w.group(1) != "0" and wait != "each" else 0)
    last = n == len(src) or not re.match(r"  let w\d+ = w", src[n])
    lim = int(limit.group(1)) * 3600
    if (last or wait == "each") and (run >= lim if wait == "at" else run > lim):
        print(f'warning EST014 hazardWait {sys.argv[-1]}:{n}:13-{n}:60 args=["{name}", "{run} s", "{lim} s"]: hazard wait')
from fractions import Fraction
def table(name):
    m = re.search(r"^property " + name + r" = \{([^}]*)\}", open(prelude).read(), re.M) if os.path.exists(prelude) else None
    out = {}
    for part in re.split(r",\s*", m.group(1).strip()) if m else ():
        key, _, val = part.partition(":")
        ends = val.split()[0].split("..")
        out[key.strip()] = (Fraction(ends[0]), Fraction(ends[-1]))
    return out
rates, rises = table("evaporationRate"), table("riseTime")
boil = open(os.path.join(work, "boil")).read().strip() if os.path.exists(os.path.join(work, "boil")) else "rise"
pot = ""
for n, line in enumerate(src, 1):
    pot = line if line.startswith("  ingredients {") else pot
    b = re.match(r"  let out = (.*) \|> simmer\(time: (\d+) s, heat: (\w+), lid: uncovered\)$", line)
    if not b or b.group(3) not in rates:
        continue
    mass, oil = re.search(r"onion: (\d+) g", pot), re.search(r"oil: (\d+) ml", pot)
    if mass and int(mass.group(1)) > 500 and boil != "released":
        continue
    liquid = 500 + (int(oil.group(1)) if oil else 0)
    lo, hi = 500 * 60 / rates[b.group(3)][1], 500 * 60 / rates[b.group(3)][0]
    if boil == "oil" and oil:
        lo, hi = liquid * 60 / rates[b.group(3)][1], liquid * 60 / rates[b.group(3)][0]
    if b.group(1).startswith("[") and b.group(3) in rises and boil != "norise":
        lo, hi = lo + Fraction(liquid * 60, 1000) * rises[b.group(3)][0], hi + Fraction(liquid * 60, 1000) * rises[b.group(3)][1]
    if int(b.group(2)) > math.ceil(hi):
        lo, hi = math.floor(lo), math.ceil(hi)
        lo, hi = lo - lo % 60 if lo >= 60 else lo, hi + (60 - hi % 60) % 60 if hi >= 60 else hi
        span = f"{lo} s" if lo == hi else f"{lo}..{hi} s"
        print(f'warning EST015 liquidBoilsAway {sys.argv[-1]}:{n}:13-{n}:60 args=["simmer", "{b.group(2)} s", "{span}"]: liquid boils away')
unjudged = open(os.path.join(work, "unjudged")).read().strip() if os.path.exists(os.path.join(work, "unjudged")) else "type"
for n, line in enumerate(src, 1):
    j = re.match(r"  let out = (.*) \|> (\w+)\(time: 60 s, until: doneness >= (\w+)\)$", line)
    if j and f"{j.group(1)} |> {j.group(2)}(until: doneness >= {j.group(3)})" not in answers:
        var = j.group(1).split()[0]
        food = j.group(3) if unjudged == "stage" else var[0].upper() + var[1:]
        print(f'info EST016 heatingNotJudged {sys.argv[-1]}:{n}:13-{n}:60 args=["{j.group(2)}", "{food}", "{j.group(3)}"]: heating not judged')
if os.path.exists(os.path.join(work, "sources")):
    print(f"estimates version=0.1.0 sources={open(os.path.join(work, 'sources')).read().strip()}")
print("result ok errors=0 warnings=0 infos=0")
STUB
chmod +x "$work/ozen"
export ORACLE_WORK=$work

cases=0
failed=0

fresh() {
  rm -rf "$work/pkg" "$work/times" "$work/kind" "$work/short" "$work/order" "$work/wait" "$work/sources" "$work/boil" \
    "$work/unjudged"
  mkdir -p "$work/pkg"
  cat > "$work/pkg/ingredients.ozen" <<'OZEN'
extend ingredient Egg {
  estimates {
    heating {
      simmer {
        par: 1..2 min @source(provisional)
        done: 3..5 min @source(provisional)
      }
    }
  }
}
extend ingredient Onion {
  estimates {
    heating {
      simmer {
        heatUp: 3..5 min @source(provisional)
        at: 1 cm
        soften: 5..10 min @source(provisional)
      }
    }
  }
}
extend ingredient Cabbage {
  estimates {
    heating {
      simmer {
        done: 3..6 min @source(provisional)
      }
    }
  }
}
OZEN
  printf '// SPDX-License-Identifier: MIT OR Apache-2.0\n' > "$work/pkg/prelude.ozen"
  # heatUp x (thickness / 10 mm)^2 + soften, in seconds, rounded outward.
  cat > "$work/answers" <<'TSV'
egg |> crack |> simmer(until: doneness >= par)	60..120 s
egg |> crack |> cut(roughChop, 20 mm) |> simmer(until: doneness >= par)	60..120 s
egg |> crack |> simmer(until: doneness >= done)	180..300 s
egg |> crack |> cut(roughChop, 20 mm) |> simmer(until: doneness >= done)	180..300 s
onion |> peel |> simmer(until: doneness >= done)	480..900 s
onion |> peel |> cut(dice, 7 mm) |> simmer(until: doneness >= done)	388..747 s
onion |> peel |> cut(dice, 10 mm) |> simmer(until: doneness >= done)	480..900 s
onion |> peel |> cut(roughChop, 10 mm) |> simmer(until: doneness >= done)	480..900 s
onion |> peel |> cut(roughChop, 3 mm) |> simmer(until: doneness >= done)	316..627 s
onion |> peel |> cut(dice, size: 15 mm) |> simmer(until: doneness >= done)	705..1275 s
onion |> peel |> cut(roughChop) |> simmer(until: doneness >= done)	316..627 s
onion |> peel |> cut(rollCut) |> simmer(until: doneness >= done)	316..627 s
onion |> peel |> cut(dice) |> simmer(until: doneness >= done)	316..627 s
onion |> peel |> cut(roughChop, 20 mm) |> cut(dice) |> simmer(until: doneness >= done)	316..627 s
onion |> peel |> cut(rollCut, 10 mm) |> cut(biteSize) |> simmer(until: doneness >= done)	316..627 s
cabbage |> peel |> simmer(until: doneness >= done)	180..360 s
cabbage |> peel |> cut(roughChop, 20 mm) |> simmer(until: doneness >= done)	180..360 s
onion |> peel |> cut(dice, 5.7 mm) |> simmer(until: doneness >= done)	358..698 s
onion |> peel |> cut(dice, 5.8 mm) |> simmer(until: doneness >= done)	360..701 s
onion |> peel |> cut(dice, 13.4 mm) |> simmer(until: doneness >= done)	623..1139 s
onion |> peel |> cut(dice, 13.5 mm) |> simmer(until: doneness >= done)	628..1147 s
onion |> peel |> cut(dice, 15.7 mm) |> simmer(until: doneness >= done)	743..1340 s
onion |> peel |> cut(dice, 15.8 mm) |> simmer(until: doneness >= done)	749..1349 s
onion |> peel |> cut(dice, 18.2 mm) |> simmer(until: doneness >= done)	896..1594 s
onion |> peel |> cut(dice, 18.3 mm) |> simmer(until: doneness >= done)	902..1605 s
onion |> peel |> cut(dice, 23.2 mm) |> simmer(until: doneness >= done)	1268..2215 s
onion |> peel |> cut(dice, 23.3 mm) |> simmer(until: doneness >= done)	1277..2229 s
TSV
}

thick() {
  sed -i '/^extend ingredient Onion/,/^}/ s/^  estimates {$/  estimates {\n    thickness: 40 mm @source(provisional)/' "$work/pkg/ingredients.ozen"
}

# expect NAME LAST_LINE EXIT PATTERN: the oracle's last line, its exit status and, unless PATTERN is -,
# a line that matches PATTERN.
expect() {
  local name=$1 last=$2 code=$3 pattern=$4 out status
  cases=$((cases + 1))
  out=$(python3 -B "$oracle" --ozen "$work/ozen" "$work/pkg" 2>&1)
  status=$?
  if [ "$(tail -n 1 <<< "$out")" != "$last" ] || [ "$status" -ne "$code" ] \
    || { [ "$pattern" != - ] && ! grep -qE -- "$pattern" <<< "$out"; }; then
    echo "FAIL $name (exit $status)"
    sed 's/^/  /' <<< "$out"
    failed=$((failed + 1))
  fi
}

fresh
expect same 'oracle: 322 cases, 0 differ' 0 -
echo provisional > "$work/sources"
expect sourced 'oracle: 322 cases, 0 differ' 0 -
echo provisional,unsourced > "$work/sources"
expect unsourced 'oracle: 322 cases, 1 differ' 1 '^sources: want no unsourced, got provisional,unsourced$'
fresh

fresh
sed -i 's/388\.\.747 s/388..748 s/' "$work/answers"
expect wrong-range 'oracle: 322 cases, 3 differ' 1 '^Onion simmer cut\(dice, 7 mm\) until done: want \["simmer", "388\.\.747 s", "heating"\]'

fresh
sed -i 's/^\(cabbage .*cut(roughChop, 20 mm).*\t\)180\.\.360 s$/\1540..1080 s/' "$work/answers"
expect done-scaled 'oracle: 322 cases, 6 differ' 1 '^Cabbage simmer cut\(roughChop, 20 mm\) until done: want \["simmer", "180\.\.360 s", "heating"\]'

fresh
sed -i '/cut(rollCut) |>/d' "$work/answers"
expect missing 'oracle: 322 cases, 3 differ' 1 'cut\(rollCut\) until done: .*got \[\]$'

fresh
echo hi > "$work/short"
expect short-upper 'oracle: 322 cases, 51 differ' 1 '^Onion simmer cut\(dice, 7 mm\) to done for 388 s: want \[\], got \[\["simmer", "Onion", "388 s", "388\.\.747 s"\]\]$'

fresh
echo exact > "$work/short"
expect written-exact 'oracle: 322 cases, 17 differ' 1 '^Onion simmer cut\(dice, 7 mm\) to done for 387\.5 s: want \[\], got \[\["simmer", "Onion", "387\.5 s", "388\.\.747 s"\]\]$'

fresh
echo hi > "$work/order"
expect order-upper 'oracle: 322 cases, 12 differ' 1 '^Onion cut\(roughChop, 3 mm\) heated, Onion cut\(dice, 13\.4 mm\) raw, by simmer: want \[\], got \[\["Onion", "Onion"\]\]$'

fresh
echo none > "$work/order"
expect order-none 'oracle: 322 cases, 13 differ' 1 '^Cabbage uncut heated, Onion cut\(dice, 5\.8 mm\) raw, by simmer: want \[\["Cabbage", "Onion"\]\], got \[\]$'

fresh
echo 2 > "$work/times"
expect twice 'oracle: 322 cases, 17 differ' 1 -

fresh
echo model > "$work/kind"
expect kind 'oracle: 322 cases, 17 differ' 1 -

fresh
sed -i 's/at: 1 cm/at: 20 mm/' "$work/pkg/ingredients.ozen"
expect at 'oracle: 336 cases, 69 differ' 1 -

fresh
thick
sed -i 's/^\(onion |> peel |> simmer(until: doneness >= done)\t\)480\.\.900 s$/\13180..5400 s/' "$work/answers"
expect whole-thickness 'oracle: 334 cases, 0 differ' 0 -

fresh
thick
expect whole-at 'oracle: 334 cases, 7 differ' 1 '^Onion simmer uncut until done: want \["simmer", "3180\.\.5400 s", "heating"\]'

fresh
printf 'property riseTime = { low: 10 min/L } @source(provisional)\n' >> "$work/pkg/prelude.ozen"
cat >> "$work/answers" <<'TSV'
[egg |> crack, water] |> simmer(until: doneness >= par, heat: low)	360..420 s
[egg |> crack, water] |> simmer(until: doneness >= done, heat: low)	480..600 s
[onion |> peel, water] |> simmer(until: doneness >= done, heat: low)	780..1200 s
[cabbage |> peel, water] |> simmer(until: doneness >= done, heat: low)	480..660 s
TSV
expect rise 'oracle: 326 cases, 0 differ' 0 -

fresh
printf 'property riseTime = { low: 10 min/L } @source(provisional)\n' >> "$work/pkg/prelude.ozen"
cat >> "$work/answers" <<'TSV'
[egg |> crack, water] |> simmer(until: doneness >= par, heat: low)	60..120 s
[egg |> crack, water] |> simmer(until: doneness >= done, heat: low)	180..300 s
[onion |> peel, water] |> simmer(until: doneness >= done, heat: low)	480..900 s
[cabbage |> peel, water] |> simmer(until: doneness >= done, heat: low)	180..360 s
TSV
expect rise-unadded 'oracle: 326 cases, 4 differ' 1 '^Onion simmer uncut until done with water, heat low: want \["simmer", "780\.\.1200 s", "heating"\]'

fresh
printf 'property waitLimit = 2 h @source(provisional)\n' >> "$work/pkg/prelude.ozen"
expect wait 'oracle: 342 cases, 0 differ' 0 -

fresh
printf 'property waitLimit = 2 h @source(provisional)\n' >> "$work/pkg/prelude.ozen"
echo at > "$work/wait"
expect wait-at-limit 'oracle: 342 cases, 10 differ' 1 '^Chicken rested 7200 s: want \[\], got \[\["Chicken", "7200 s", "7200 s"\]\]$'

fresh
printf 'property waitLimit = 2 h @source(provisional)\n' >> "$work/pkg/prelude.ozen"
echo each > "$work/wait"
expect wait-each 'oracle: 342 cases, 5 differ' 1 '^Chicken rested 3600 s then 3601 s: want \[\["Chicken", "7201 s", "7200 s"\]\], got \[\]$'

fresh
printf 'property riseTime = { low: 4..10 min/L, medium: 6..8 min/L } @source(provisional)\n' >> "$work/pkg/prelude.ozen"
expect rise-order 'oracle: 330 cases, 9 differ' 1 '^data: riseTime: the lower end of low is below the lower end of medium$'

fresh
thick
sed -i 's/thickness: 40 mm/thickness: 40..111 mm/' "$work/pkg/ingredients.ozen"
expect thickness-size 'oracle: 334 cases, 8 differ' 1 '^data: Onion: the upper end of thickness is above the upper end of the std.s size$'

fresh
thick
sed -i 's/thickness: 40 mm/thickness: 40..110 mm/' "$work/pkg/ingredients.ozen"
expect thickness-size-equal 'oracle: 334 cases, 7 differ' 1 -

fresh
sed -i 's/roughChop: 30 mm/roughChop: 10 mm/' "$work/pkg/prelude.ozen"
expect nominal-unread 'oracle: 322 cases, 0 differ' 0 -

boiling() {
  printf 'property riseTime = { low: 10 min/L } @source(provisional)\n' >> "$work/pkg/prelude.ozen"
  printf 'property evaporationRate = { low: 2..8 ml/min%s } @source(provisional)\n' "${1:-}" >> "$work/pkg/prelude.ozen"
  cat >> "$work/answers" <<'TSV'
[egg |> crack, water] |> simmer(until: doneness >= par, heat: low)	360..420 s
[egg |> crack, water] |> simmer(until: doneness >= done, heat: low)	480..600 s
[onion |> peel, water] |> simmer(until: doneness >= done, heat: low)	780..1200 s
[cabbage |> peel, water] |> simmer(until: doneness >= done, heat: low)	480..660 s
TSV
}

fresh
boiling
expect evaporation 'oracle: 334 cases, 0 differ' 0 -

fresh
boiling
echo norise > "$work/boil"
expect evaporation-broken 'oracle: 334 cases, 5 differ' 1 '^Onion cut\(slice, 3 mm\) raw in water, uncovered at low for 15300 s: want \[\], got \[\["simmer", "15300 s", "3720\.\.15000 s"\]\]$'

fresh
boiling
echo released > "$work/boil"
expect evaporation-released-judged 'oracle: 334 cases, 1 differ' 1 '^Onion cut\(slice, 3 mm\) raw in water, uncovered at low for 15301 s \(onion: 501 g\): want \[\], got \[\["simmer", "15301 s", "4020\.\.15300 s"\]\]$'

fresh
boiling
echo oil > "$work/boil"
expect evaporation-oil-evaporates 'oracle: 334 cases, 1 differ' 1 '^Onion cut\(slice, 3 mm\) raw in water, uncovered at low for 15361 s \(onion: 1 pcs, oil: 100 ml\): want \[\["simmer", "15361 s", "4080\.\.15360 s"\]\], got \[\]$'

fresh
boiling ', medium: 5..15 ml/min, high: 4..12 ml/min'
expect evaporation-rates-unordered 'oracle: 350 cases, 2 differ' 1 '^data: evaporationRate: the lower end of medium is above the lower end of high$'

fresh
boiling
sed -i 's/low: 2\.\.8 ml\/min/low: 2..15 ml\/min/' "$work/pkg/prelude.ozen"
expect evaporation-rate-bound 'oracle: 334 cases, 1 differ' 1 '^data: evaporationRate: the upper end of low is not below the 14\.8 ml/min that riseTime.s power evaporates$'

fresh
rm "$work/pkg/ingredients.ozen"
: > "$work/answers"
expect empty 'oracle: 180 cases, 0 differ' 1 -

fresh
rm "$work/pkg"/*
: > "$work/answers"
expect empty-input 'oracle: 180 cases, 0 differ' 1 -

fresh
echo stage > "$work/unjudged"
expect not-judged-broken 'oracle: 322 cases, 177 differ' 1 '^Rice fry for 60 s to done: want \[\["fry", "Rice", "done"\]\], got \[\["fry", "done", "done"\]\]$'

fresh
cat >> "$work/pkg/ingredients.ozen" <<'OZEN'
extend ingredient Chicken {
  estimates {
    heating {
      parboil {
        par: 3..4 min @source(provisional)
        done: 1..2 min @source(provisional)
      }
    }
  }
}
OZEN
expect meat-par-above-done 'oracle: 346 cases, 15 differ' 1 '^data: Chicken: the lower end of parboil\.par is not below that of parboil\.done$'

fresh
sed -i 's/par: 1\.\.2 min @source(provisional)/par: 0..2 min @source(provisional)/' "$work/pkg/ingredients.ozen"
expect meat-lower-end-zero 'oracle: 312 cases, 3 differ' 1 '^data: Egg: the lower end of simmer\.par is not above 0$'

echo "test-es-oracle: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
