#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
oracle="$here/es-oracle.py"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

# A fake ozen: for each step of oracle.ozen whose text is a line of $work/answers ("TEXT<TAB>RANGE"), it
# prints the ASM010 of that range once, or $work/times times.
cat > "$work/ozen" <<'STUB'
#!/usr/bin/env python3
import os, re, sys
work = os.environ["ORACLE_WORK"]
answers = dict(l.rstrip("\n").split("\t") for l in open(os.path.join(work, "answers")) if l.strip())
times = int(open(os.path.join(work, "times")).read()) if os.path.exists(os.path.join(work, "times")) else 1
kind = open(os.path.join(work, "kind")).read().strip() if os.path.exists(os.path.join(work, "kind")) else "heating"
for n, line in enumerate(open(sys.argv[-1]), 1):
    m = re.match(r"  let out = (.*)$", line)
    if m and m.group(1) in answers:
        action = re.search(r"(\w+)\(until:", m.group(1)).group(1)
        for _ in range(times):
            print(f'info ASM010 estimatedDuration {sys.argv[-1]}:{n}:13-{n}:60 args=["{action}", "{answers[m.group(1)]}", "{kind}"]: estimated duration')
print("result ok errors=0 warnings=0 infos=0")
STUB
chmod +x "$work/ozen"
export ORACLE_WORK=$work

cases=0
failed=0

fresh() {
  rm -rf "$work/pkg" "$work/times" "$work/kind"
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
    hardness: medium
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
  printf 'property nominalCutSize = { roughChop: 30 mm, rollCut: 25 mm, biteSize: 25 mm } @source(provisional)\n' \
    > "$work/pkg/prelude.ozen"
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
TSV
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
expect same 'oracle: 17 cases, 0 differ' 0 -

fresh
sed -i 's/388\.\.747 s/388..748 s/' "$work/answers"
expect wrong-range 'oracle: 17 cases, 1 differ' 1 '^Onion simmer cut\(dice, 7 mm\) until done: want \["simmer", "388\.\.747 s", "heating"\]'

fresh
sed -i 's/^\(cabbage .*cut(roughChop, 20 mm).*\t\)180\.\.360 s$/\1540..1080 s/' "$work/answers"
expect done-scaled 'oracle: 17 cases, 1 differ' 1 '^Cabbage simmer cut\(roughChop, 20 mm\) until done: want \["simmer", "180\.\.360 s", "heating"\]'

fresh
sed -i '/cut(rollCut) |>/d' "$work/answers"
expect missing 'oracle: 17 cases, 1 differ' 1 'cut\(rollCut\) until done: .*got \[\]$'

fresh
echo 2 > "$work/times"
expect twice 'oracle: 17 cases, 17 differ' 1 -

fresh
echo model > "$work/kind"
expect kind 'oracle: 17 cases, 17 differ' 1 -

fresh
sed -i 's/at: 1 cm/at: 20 mm/' "$work/pkg/ingredients.ozen"
expect at 'oracle: 17 cases, 10 differ' 1 -

fresh
sed -i 's/^    hardness: medium$/    thickness: 40 mm @source(provisional)/' "$work/pkg/ingredients.ozen"
sed -i 's/^\(onion |> peel |> simmer(until: doneness >= done)\t\)480\.\.900 s$/\13180..5400 s/' "$work/answers"
expect whole-thickness 'oracle: 17 cases, 0 differ' 0 -

fresh
sed -i 's/^    hardness: medium$/    thickness: 40 mm @source(provisional)/' "$work/pkg/ingredients.ozen"
expect whole-at 'oracle: 17 cases, 1 differ' 1 '^Onion simmer uncut until done: want \["simmer", "3180\.\.5400 s", "heating"\]'

fresh
printf 'property riseTime = { low: 10 min/L } @source(provisional)\n' >> "$work/pkg/prelude.ozen"
cat >> "$work/answers" <<'TSV'
[egg |> crack, water] |> simmer(until: doneness >= par, heat: low)	360..420 s
[egg |> crack, water] |> simmer(until: doneness >= done, heat: low)	480..600 s
[onion |> peel, water] |> simmer(until: doneness >= done, heat: low)	780..1200 s
[cabbage |> peel, water] |> simmer(until: doneness >= done, heat: low)	480..660 s
TSV
expect rise 'oracle: 21 cases, 0 differ' 0 -

fresh
printf 'property riseTime = { low: 10 min/L } @source(provisional)\n' >> "$work/pkg/prelude.ozen"
cat >> "$work/answers" <<'TSV'
[egg |> crack, water] |> simmer(until: doneness >= par, heat: low)	60..120 s
[egg |> crack, water] |> simmer(until: doneness >= done, heat: low)	180..300 s
[onion |> peel, water] |> simmer(until: doneness >= done, heat: low)	480..900 s
[cabbage |> peel, water] |> simmer(until: doneness >= done, heat: low)	180..360 s
TSV
expect rise-unadded 'oracle: 21 cases, 4 differ' 1 '^Onion simmer uncut until done with water, heat low: want \["simmer", "780\.\.1200 s", "heating"\]'

fresh
sed -i 's/roughChop: 30 mm/roughChop: 10 mm/' "$work/pkg/prelude.ozen"
expect nominal-unread 'oracle: 17 cases, 0 differ' 0 -

fresh
rm "$work/pkg/ingredients.ozen"
expect empty 'oracle: 0 cases, 0 differ' 1 -

fresh
rm "$work/pkg"/*
expect empty-input 'oracle: 0 cases, 0 differ' 1 -

echo "test-es-oracle: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
