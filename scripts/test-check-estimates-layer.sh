#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-estimates-layer.py"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

# A fake ozen: it logs its arguments, then prints KEY.MODE (check), KEY.ir-MODE (debug ir) or KEY.sched-MODE
# (debug schedule) and exits with KEY.status-MODE, KEY.ir-status-MODE or KEY.sched-status-MODE (0 if missing),
# where KEY is the .ozen file it was given or "run", and MODE is on or off.
cat > "$work/ozen" <<'STUB'
#!/usr/bin/env bash
echo "$*" >> "$PWD/calls.log"
key=run mode=on kind=
args=("$@")
for ((k = 0; k < $#; k++)); do
  case "${args[$k]}" in
    --estimates) mode=${args[$((k + 1))]} ;;
    *.ozen) key=${args[$k]%.ozen} ;;
  esac
done
[ "$1 ${2:-}" = "debug ir" ] && kind=ir-
[ "$1 ${2:-}" = "debug schedule" ] && kind=sched-
[ -f "$key.$kind$mode" ] && cat "$key.$kind$mode"
exit "$(cat "$key.${kind}status-$mode" 2>/dev/null || echo 0)"
STUB
chmod +x "$work/ozen"

cases=0
failed=0
g=$work/tests/golden
layers() {
  printf 'OZNI_DIAG_LAYER(TYP, CHECK)\nOZNI_DIAG_LAYER(SCH, SCHEDULE)\nOZNI_DIAG_LAYER(ASM, CHECK)\n' > "$work/layers.def"
  printf 'OZNI_DIAG_LAYER(EST, ANALYSIS)\nOZNI_DIAG_CODE_LAYER(ASM010, ANALYSIS)\n' >> "$work/layers.def"
}
layers

plain() {
  printf 'warning SCH012 durationUnknown one.ozen:4:16-4:70 args=["fry"]: duration unknown\n'
}

# fresh: a file golden whose step is estimated and a folder golden without estimates.
fresh() {
  rm -rf "$work/tests"
  mkdir -p "$g/pack"
  printf '// args: debug schedule --estimates off --kitchen home\nrecipe a {}\n' > "$g/one.ozen"
  {
    printf 'info ASM010 estimatedDuration one.ozen:3:16-3:70 args=["simmer", "480..900 s", "heating"]: estimated duration\n'
    printf 'error TYP014 vesselLiquid one.ozen:5:3-5:20 args=["soup", "FlatPlate"]: vessel liquid\n'
    printf 'warning EST001 unevenAddition one.ozen:6:3-6:20 args=["Cabbage", "Carrot"]: uneven addition\n'
    printf 'info SCH009 criticalPath one.ozen:2:8-2:11 args=["900 s"]: critical path\n'
    printf 'estimates version=0.1.0 sources=provisional\n'
    printf 'result error errors=1 warnings=1 infos=2\n'
  } > "$g/one.on"
  {
    printf 'warning SCH012 durationUnknown one.ozen:3:16-3:70 args=["simmer"]: duration unknown\n'
    printf 'error TYP014 vesselLiquid one.ozen:5:3-5:20 args=["soup", "FlatPlate"]: vessel liquid\n'
    printf 'result error errors=1 warnings=1 infos=0\n'
  } > "$g/one.off"
  echo 1 > "$g/one.status-on"
  echo 1 > "$g/one.status-off"
  printf 'ir a\n  %%1 = in onion : Onion 1 pcs\n  %%2 = op simmer %%1 until=doneness >= done : Onion -> Onion [HeatSource, Pot; 480..900 s; unattended]\n' \
    > "$g/one.ir-on"
  printf 'ir a\n  %%1 = in onion : Onion 1 pcs\n  %%2 = op simmer %%1 until=doneness >= done : Onion -> Onion [HeatSource, Pot; ?; unattended]\n' \
    > "$g/one.ir-off"
  printf 'check\n' > "$g/pack/args"
  printf 'pack\n' > "$g/pack/expected.out"
  printf 'recipe b {}\n' > "$g/pack/main.ozen"
  printf 'result ok errors=0 warnings=0 infos=0\n' > "$g/pack/run.on"
  cp "$g/pack/run.on" "$g/pack/run.off"
}

# expect NAME LAST_LINE EXIT PATTERN [ARG...]: the checker's last line, its exit status and, unless
# PATTERN is -, a line that matches PATTERN.
expect() {
  local name=$1 last=$2 code=$3 pattern=$4 out status
  shift 4
  cases=$((cases + 1))
  out=$(cd "$work" && python3 -B "$checker" --ozen ./ozen --jobs 2 --layers "$work/layers.def" "$@" tests/golden 2>&1)
  status=$?
  if [ "$(tail -n 1 <<< "$out")" != "$last" ] || [ "$status" -ne "$code" ] \
    || { [ "$pattern" != - ] && ! grep -qE -- "$pattern" <<< "$out"; }; then
    echo "FAIL $name (exit $status)"
    sed 's/^/  /' <<< "$out"
    failed=$((failed + 1))
  fi
}

ok='layer: 2 inputs, 0 differ'
one='layer: 2 inputs, 1 differ'

fresh
expect same "$ok" 0 -
cases=$((cases + 1))
if ! grep -qxF 'check --kitchen home one.ozen --estimates on' "$g/calls.log" \
  || ! grep -qxF 'check --kitchen home one.ozen --estimates off' "$g/calls.log" \
  || ! grep -qxF 'debug ir --kitchen home one.ozen --estimates off' "$g/calls.log" \
  || ! grep -qxF 'debug schedule --kitchen home one.ozen --estimates on' "$g/calls.log" \
  || ! grep -qxF 'debug schedule --kitchen home one.ozen --estimates off' "$g/calls.log" \
  || ! grep -qxF 'check --estimates on' "$g/pack/calls.log"; then
  echo "FAIL commands"
  cat "$g/calls.log" "$g/pack/calls.log" | sed 's/^/  /'
  failed=$((failed + 1))
fi

rm -rf "$work/tests"
mkdir -p "$g"
expect empty-input 'layer: 0 inputs, 0 differ' 1 -

fresh
grep -v TYP014 "$g/one.off" | sed 's/errors=1/errors=0/; s/result error/result ok/' > "$g/off" && mv "$g/off" "$g/one.off"
echo 0 > "$g/one.status-off"
expect language-dropped "$one" 1 '^tests/golden/one\.ozen: missing with the estimates off: error TYP014 '

fresh
printf 'warning EST001 unevenAddition one.ozen:6:3-6:20 args=["Cabbage", "Carrot"]: uneven addition\n' >> "$g/one.off"
expect reported-off "$one" 1 '^tests/golden/one\.ozen: reported with the estimates off: warning EST001 '

fresh
printf 'estimates version=0.1.0 sources=provisional\n' >> "$g/one.off"
expect line-off "$one" 1 'reported with the estimates off: estimates version='

fresh
sed -i '/SCH009/d; s/infos=2/infos=1/' "$g/one.on"
expect schedule-kept "$ok" 0 -

fresh
printf 'info SCH009 criticalPath one.ozen:2:8-2:11 args=["900 s"]: critical path\n' >> "$g/one.off"
expect schedule-off "$one" 1 'only with the estimates off: info SCH009 '

fresh
sed -i 's/^warning SCH012.*/warning SCH012 durationUnknown one.ozen:3:16-3:70 args=["boil"]: duration unknown/' "$g/one.off"
expect wrong-step "$one" 1 'only with the estimates off: warning SCH012 .*"boil"'

fresh
sed -i 's/^result .*/result error errors=1 warnings=0 infos=0/' "$g/one.off"
expect result-line "$one" 1 'the result line with the estimates off is not result error errors=1 warnings=1 infos=0'

fresh
echo 0 > "$g/one.status-off"
expect status "$one" 1 'exits 0 with the estimates off, not 1'

fresh
sed -i '/ASM010/d' "$work/layers.def"
expect code-row-missing "$one" 1 'missing with the estimates off: info ASM010 '
layers

fresh
grep -v TYP014 "$g/one.off" | sed 's/errors=1/errors=0/; s/result error/result ok/' > "$g/off" && mv "$g/off" "$g/one.off"
echo 0 > "$g/one.status-off"
expect code-of-check "$one" 1 'missing with the estimates off: error TYP014 '
echo 'OZNI_DIAG_CODE_LAYER(TYP014, ANALYSIS)' >> "$work/layers.def"
expect codes-from-table "$ok" 0 -
layers

fresh
sed -i '/ANALYSIS/d' "$work/layers.def"
expect no-analysis-rows 'check-estimates-layer: no diagnostic of the analysis layer in '"$work"'/layers.def' 1 -
layers

fresh
sed -i 's/^error TYP014/warning TYP014/' "$g/one.on"
sed -i 's/^error TYP014/warning TYP014/; s/^result .*/result ok errors=0 warnings=2 infos=0/' "$g/one.off"
sed -i 's/^warning EST001/error EST001/; s/^result .*/result error errors=1 warnings=1 infos=2/' "$g/one.on"
echo 0 > "$g/one.status-off"
expect denied-estimate "$ok" 0 -

fresh
sed -i 's/^info SCH009 .*/error SCH005 capacityShortage one.ozen:2:8-2:11 args=["Fridge", "2", "1"]: capacity shortage/' "$g/one.on"
sed -i 's/^result .*/result error errors=2 warnings=1 infos=1/' "$g/one.on"
expect schedule-error "$one" 1 '^tests/golden/one\.ozen: 2 errors with the estimates on and 1 off$'

fresh
printf 'error SCH005 capacityShortage one.ozen:2:8-2:11 args=["Fridge", "2", "1"]: capacity shortage\n' > "$g/one.sched-on"
echo 1 > "$g/one.sched-status-on"
expect schedule-run-error "$one" 1 '^tests/golden/one\.ozen: debug schedule has 1 errors with the estimates on and 0 off$'

fresh
echo 1 > "$g/one.sched-status-on"
expect schedule-run-status "$one" 1 '^tests/golden/one\.ozen: debug schedule exits 1 with the estimates on and 0 off$'

fresh
printf 'error EST001 unevenAddition one.ozen:6:3-6:20 args=["Cabbage", "Carrot"]: uneven addition\n' > "$g/one.sched-on"
echo 1 > "$g/one.sched-status-on"
expect schedule-run-denied "$ok" 0 -

fresh
sed -i 's/Pot; ?;/Pan; ?;/' "$g/one.ir-off"
expect ir-other "$one" 1 'debug ir differs: .*Pan; \?;'

fresh
sed -i '/ASM010/d; s/infos=2/infos=1/' "$g/one.on"
sed -i '/SCH012/d; s/warnings=1/warnings=0/' "$g/one.off"
sed -i '/SCH009/d; s/infos=1/infos=0/' "$g/one.on"
expect time-without-estimate "$one" 1 '1 steps lose their time with the estimates off, and 0 ASM010'

fresh
cp "$g/one.ir-on" "$g/one.ir-off"
expect time-kept "$one" 1 '0 steps lose their time with the estimates off, and 1 ASM010'

fresh
printf 'ir a\n' > "$g/one.ir-off"
expect ir-lines "$one" 1 'debug ir has 3 lines with the estimates on and 1 off'

fresh
sed -i '/ASM010/d; /^estimates /d; s/infos=2/infos=1/' "$g/one.on"
expect hidden-estimate "$ok" 0 -

fresh
sed -i '/ASM010/d; /^estimates /d; s/infos=2/infos=1/' "$g/one.on"
sed -i '/SCH012/d; s/warnings=1/warnings=0/' "$g/one.off"
expect hidden-without-unknown "$one" 1 '1 steps lose their time with the estimates off, and 0 ASM010'

fresh
sed -i '/ASM010/d; /^estimates /d; s/infos=2/infos=1/' "$g/one.on"
printf 'warning SCH012 durationUnknown one.ozen:4:16-4:70 args=["fry"]: duration unknown\n' >> "$g/one.off"
expect hidden-twice "$one" 1 'only with the estimates off: warning SCH012 .*"fry"'

# The comparison with the records: a repository whose tag `record` holds the goldens.
base() {
  fresh
  rm -rf "$work/.git" "$work/base"
  mkdir -p "$work/base"
  printf 'ir a\n  %%1 = in onion : Onion 1 pcs\n  %%2 = op simmer %%1 until=doneness >= done : Onion -> Onion [HeatSource, Pot; 60..120 s; unattended]\nexit 0\n' \
    > "$work/base/tests%golden%one.ozen.ir"
  printf 'result ok errors=0 warnings=0 infos=0\nexit 0\n' > "$work/base/tests%golden%pack.ir"
  printf 'calls.log\n' > "$work/.gitignore"
  (cd "$work" && git init -q && git add tests && git -c user.name=test -c user.email=test@example.invalid commit -qm start \
    && git tag record)
}

expect_base() {
  local name=$1 last=$2 code=$3 pattern=$4
  expect "$name" "$last" "$code" "$pattern" --ir-base base --since record
}

base
expect_base base-same 'ir-base: 2 same, 0 differ, 0 changed inputs' 0 -

base
sed -i 's/in onion/in leek/' "$work/base/tests%golden%one.ozen.ir"
expect_base base-differ 'ir-base: 1 same, 1 differ, 0 changed inputs' 1 '^tests/golden/one\.ozen: .*in onion'

base
sed -i 's/Pot; 60..120 s/Pan; 60..120 s/' "$work/base/tests%golden%one.ozen.ir"
expect_base base-until-other 'ir-base: 1 same, 1 differ, 0 changed inputs' 1 'Pot; 480..900 s'

base
sed -i 's/until=doneness >= done/time=600 s/' "$g/one.ir-on" "$work/base/tests%golden%one.ozen.ir"
sed -i 's/60..120 s/600 s/' "$work/base/tests%golden%one.ozen.ir"
sed -i 's/480..900 s/600 s/' "$g/one.ir-on"
expect_base base-written-time 'ir-base: 2 same, 0 differ, 0 changed inputs' 0 -
sed -i 's/Pot; 600 s/Pot; 480..900 s/' "$g/one.ir-on"
expect_base base-written-time-differs 'ir-base: 1 same, 1 differ, 0 changed inputs' 1 -

base
expect base-without-since 'check-estimates-layer.py: error: --ir-base and --until-base want --since' 2 - --ir-base base

base
expect base-since-unknown 'estimates-layer: git diff --name-only nosuch failed' 2 - --ir-base base --since nosuch

base
printf '\n' >> "$g/one.ozen"
expect_base base-changed 'ir-base: 1 same, 0 differ, 1 changed inputs' 0 -

base
printf 'recipe c {}\n' > "$g/two.ozen"
expect_base base-added 'ir-base: 2 same, 0 differ, 1 changed inputs' 0 -

base
printf 'ir a\n  %%1 = in pork : Pork 1 pcs\n  %%2 = op simmer %%1 heat=low : Pork -> Pork [HeatSource, Pot; 0 s]\nerror TYP022 untilTime one.ozen:3:16-3:70 args=["simmer", "[any amount]"]: until time\n' \
  > "$work/base/tests%golden%one.ozen.ir"
printf 'ir a\n  %%1 = in pork : Pork 1 pcs\n  %%2 = op simmer %%1 heat=low : Pork -> Pork [HeatSource, Pot; ?]\n' > "$g/one.ir-on"
expect_base base-untimed 'ir-base: 2 same, 0 differ, 0 changed inputs' 0 -
sed -i '/TYP022/d' "$work/base/tests%golden%one.ozen.ir"
expect_base base-untimed-without-typ022 'ir-base: 1 same, 1 differ, 0 changed inputs' 1 'Pot; \?\]$'

# The comparison of the until: estimates with the record: one row per step, and a package
# whose nominal sizes the checker reads.
until_base() {
  base
  mkdir -p "$work/pkg"
  printf 'property nominalCutSize = { roughChop: 3 cm, rollCut: 25 mm } @source(provisional)\n' > "$work/pkg/prelude.ozen"
  printf '# job\tspan\trange\tmode\ntests/golden/one.ozen\tone.ozen:3:16-3:70\t480..900\tplain\n' > "$work/until.tsv"
}

expect_until() {
  local name=$1 last=$2 code=$3 pattern=$4
  expect "$name" "$last" "$code" "$pattern" --until-base until.tsv --package pkg --since record
}

cut_line='  %%3 = op cut %%1 style=%s size=%s : Onion -> Onion [hands; 60..180 s]\n'

until_base
expect until-without-since 'check-estimates-layer.py: error: --ir-base and --until-base want --since' 2 - --until-base until.tsv --package pkg

until_base
expect_until until-same 'until-same: 1 same, 0 differ, 0 written-size, 0 changed inputs, 0 record checks' 0 -

until_base
sed -i 's/480\.\.900/480..899.2/' "$work/until.tsv"
expect_until until-outward 'until-same: 1 same, 0 differ, 0 written-size, 0 changed inputs, 0 record checks' 0 -

until_base
sed -i 's/480\.\.900/60..120/' "$work/until.tsv"
expect_until until-differ 'until-same: 0 same, 1 differ, 0 written-size, 0 changed inputs, 0 record checks' 1 \
  '^tests/golden/one\.ozen: one\.ozen:3:16-3:70: 480\.\.900 s, 60\.\.120 s in the record$'

until_base
sed -i 's/480\.\.900/60..120/' "$work/until.tsv"
printf "$cut_line" roughChop '3 mm' >> "$g/one.ir-on"
expect_until until-written 'until-same: 0 same, 0 differ, 1 written-size, 0 changed inputs, 0 record checks' 0 -

until_base
sed -i 's/480\.\.900/60..120/' "$work/until.tsv"
printf "$cut_line" roughChop '30 mm' >> "$g/one.ir-on"
expect_until until-nominal-size 'until-same: 0 same, 1 differ, 0 written-size, 0 changed inputs, 0 record checks' 1 -

until_base
sed -i 's/480\.\.900/60..120/' "$work/until.tsv"
printf "$cut_line" dice '3 mm' >> "$g/one.ir-on"
expect_until until-no-nominal 'until-same: 0 same, 1 differ, 0 written-size, 0 changed inputs, 0 record checks' 1 -

until_base
sed -i '/ASM010/d' "$g/one.on"
expect_until until-missing 'until-same: 0 same, 1 differ, 0 written-size, 0 changed inputs, 0 record checks' 1 ': 0 ASM010$'

until_base
sed -i 's/plain$/record/' "$work/until.tsv"
sed -i 's/^info ASM010 .*/warning SCH012 durationUnknown one.ozen:3:16-3:70 args=["simmer"]: duration unknown/' "$g/one.on"
expect_until until-record 'until-same: 0 same, 0 differ, 0 written-size, 0 changed inputs, 1 record checks' 0 -

until_base
sed -i 's/plain$/record/' "$work/until.tsv"
expect_until until-record-estimated 'until-same: 0 same, 1 differ, 0 written-size, 0 changed inputs, 0 record checks' 1 \
  'no SCH012, or an ASM010, with the record checks'

until_base
printf '\n' >> "$g/one.ozen"
expect_until until-changed 'until-same: 0 same, 0 differ, 0 written-size, 1 changed inputs, 0 record checks' 0 -

until_base
printf 'tests/golden/pack\tmain.ozen:1:1-1:9\t60..120\tplain\n' >> "$work/until.tsv"
printf 'info ASM010 estimatedDuration main.ozen:1:1-1:9 args=["fry", "60..120 s", "heating"]: estimated duration\n' > "$g/pack/run.on"
printf 'other\n' > "$g/pack/expected.out"
expect_until until-output-changed 'until-same: 2 same, 0 differ, 0 written-size, 0 changed inputs, 0 record checks' 0 -

until_base
printf 'tests/golden/gone.ozen\tgone.ozen:1:1-1:9\t60..120\tplain\n' >> "$work/until.tsv"
expect_until until-gone 'until-same: 1 same, 1 differ, 0 written-size, 0 changed inputs, 0 record checks' 1 \
  '^tests/golden/gone\.ozen: no such input$'

echo "test-check-estimates-layer: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
