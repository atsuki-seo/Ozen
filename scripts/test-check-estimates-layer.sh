#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-estimates-layer.py"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

# A fake ozen: it logs its arguments, then prints KEY.MODE (check), KEY.ir-MODE (debug ir), KEY.sched-MODE
# (debug schedule) or KEY.json-MODE (check --format json --emit ir) and exits with KEY.status-MODE,
# KEY.ir-status-MODE or KEY.sched-status-MODE (0 if missing), where KEY is the .ozen file it was given or "run",
# and MODE is on or off. The variant program reads KEY.v... first; a run on a blanked file (no line ending in
# "estimates {") reads KEY.b... first; both fall back to the plain names. With FAKE_FILES set, a run of check
# on a blanked file appends the file to FAKE_FILES.
cat > "$work/ozen" <<'STUB'
#!/usr/bin/env bash
pre=
echo "$*" >> "$PWD/calls.log"
key=run mode=on kind= json=0 emit=0
args=("$@")
for ((k = 0; k < $#; k++)); do
  case "${args[$k]}" in
    --estimates) mode=${args[$((k + 1))]} ;;
    --format) [ "${args[$((k + 1))]}" = json ] && json=1 ;;
    --emit) [ "${args[$((k + 1))]}" = ir ] && emit=1 ;;
    *.ozen) key=${args[$k]%.ozen} ;;
  esac
done
[ "$1 ${2:-}" = "debug ir" ] && kind=ir-
[ "$1 ${2:-}" = "debug schedule" ] && kind=sched-
[ "$json$emit" = 11 ] && kind=json-
blank=
[ -f "$key.ozen" ] && ! grep -q 'estimates {$' "$key.ozen" && blank=b
[ -n "${FAKE_FILES:-}" ] && [ -f "$key.ozen" ] && [ "$blank$kind" = b ] && cat "$key.ozen" >> "$FAKE_FILES"
pick() {
  local f
  for f in "$key.$pre$blank$1" "$key.$pre$1" "$key.$blank$1" "$key.$1"; do
    [ -f "$f" ] && { echo "$f"; return; }
  done
}
f=$(pick "$kind$mode"); [ -n "$f" ] && cat "$f"
f=$(pick "${kind}status-$mode"); exit "$( [ -n "$f" ] && cat "$f" || echo 0)"
STUB
chmod +x "$work/ozen"
sed 's/^pre=$/pre=v/' "$work/ozen" > "$work/variant"
chmod +x "$work/variant"

cases=0
failed=0
g=$work/tests/golden
layers() {
  printf 'OZNI_DIAG_LAYER(TYP, CHECK)\nOZNI_DIAG_LAYER(SCH, SCHEDULE)\nOZNI_DIAG_LAYER(ASM, CHECK)\n' > "$work/layers.def"
  printf 'OZNI_DIAG_LAYER(EST, ANALYSIS)\nOZNI_DIAG_CODE_LAYER(ASM010, ANALYSIS)\n' >> "$work/layers.def"
}
layers

plain() {
  printf 'warning SCH012 durationUnknown one.ozen:4:16-4:70 args=["fry"]: the time of fry is not known, so the schedule counts it as no time\n'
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
    printf 'warning SCH012 durationUnknown one.ozen:3:16-3:70 args=["simmer"]: the time of simmer is not known, so the schedule counts it as no time\n'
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
printf 'info SCH003 variantChosen one.ozen:2:8-2:11 args=["steam", "pot", "oven", "earlier"]: variant chosen\n' >> "$g/one.off"
expect schedule-off "$one" 1 'only with the estimates off: info SCH003 '

fresh
printf 'info SCH009 criticalPath one.ozen:2:8-2:11 args=["900 s"]: critical path\n' >> "$g/one.off"
sed -i 's/infos=0$/infos=1/' "$g/one.off"
printf 'info ASM007 provisionalValue one.ozen:3:8-3:11 args=["wash"]: provisional value\n' >> "$g/one.on"
sed -i 's/infos=2$/infos=3/' "$g/one.on"
expect time-codes-ignored "$ok" 0 -
printf 'SCH012\nASM010\n' > "$work/no-time-codes.txt"
expect time-codes-listed "$one" 1 'with the estimates off: info (SCH009|ASM007) ' --time-codes "$work/no-time-codes.txt"

fresh
sed -i 's/^warning SCH012.*/warning SCH012 durationUnknown one.ozen:3:16-3:70 args=["boil"]: the time of boil is not known, so the schedule counts it as no time/' "$g/one.off"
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
expect schedule-lost-off "$one" 1 'missing with the estimates off: error SCH005 '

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

# A choose: each variant's time is estimated with the estimates on and unknown with them off.
variants() {
  printf 'ir a\n  %%1 = in onion : Onion 1 pcs\n  %%2 = choose simmer %%1 until=doneness >= done : Onion -> Onion { pot [HeatSource, Pot; %s] | pan [HeatSource, %s; %s; unattended] }\n' "$1" "$2" "$1"
}
fresh
variants '480..900 s' Pan > "$g/one.ir-on"
variants '?' Pan > "$g/one.ir-off"
expect ir-variants "$ok" 0 -

fresh
variants '480..900 s' Pan > "$g/one.ir-on"
variants '?' Wok > "$g/one.ir-off"
expect ir-variant-other "$one" 1 'debug ir differs: .*Wok; \?;'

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
printf 'warning SCH012 durationUnknown one.ozen:4:16-4:70 args=["fry"]: the time of fry is not known, so the schedule counts it as no time\n' >> "$g/one.off"
expect hidden-twice "$one" 1 'only with the estimates off: warning SCH012 .*"fry"'

# A variant program: the core's diagnostics and the JSON IR with the times masked must be the same.
vtest() { expect "$@" --variant "v=$work/variant"; }
vfresh() {
  fresh
  printf '{"ir":[{"name":"a","nodes":[{"id":1,"time":{"lo":1},"until":{"food":"Egg"}}]}]}\n' > "$g/one.json-on"
}
vfresh
vtest variant-same "$ok" 0 -
vfresh
grep -v TYP014 "$g/one.on" > "$g/one.von"
vtest variant-diag-differs "$one" 1 '^tests/golden/one\.ozen: only with the program: error TYP014 '
vfresh
sed 's/480\.\.900 s/3360..8100 s/' "$g/one.on" > "$g/one.von"
printf 'warning EST001 unevenAddition one.ozen:7:3-7:20 args=["Leek", "Carrot"]: uneven addition\n' >> "$g/one.von"
printf 'info SCH008 longWait one.ozen:2:8-2:11 args=["900 s"]: long wait\n' >> "$g/one.von"
printf '{"ir":[{"name":"a","nodes":[{"id":1,"time":{"lo":7},"timeUnknown":true,"until":{"food":"Egg"}}]}]}\n' > "$g/one.vjson-on"
vtest variant-time-only "$ok" 0 -
vfresh
printf '{"ir":[{"name":"a","nodes":[{"id":2,"time":{"lo":1},"until":{"food":"Egg"}}]}]}\n' > "$g/one.vjson-on"
vtest variant-ir-differs "$one" 1 '^tests/golden/one\.ozen: the JSON IR differs'
vfresh
printf '{"ir":[{"name":"a","nodes":[{"id":1,"time":{"lo":1},"until":{"food":"Onion"}}]}]}\n' > "$g/one.vjson-on"
vtest variant-food-differs "$one" 1 'Onion'
vfresh
sed 's/^info ASM010 .*/warning SCH012 durationUnknown one.ozen:3:16-3:70 args=["simmer"]: the time of simmer is not known, so the schedule counts it as no time/' "$g/one.on" > "$g/one.von"
vtest variant-asm-to-sch "$ok" 0 -
vfresh
sed 's/^info ASM010 .*/warning SCH012 durationUnknown one.ozen:9:1-9:5 args=["simmer"]: the time of simmer is not known, so the schedule counts it as no time/' "$g/one.on" > "$g/one.von"
vtest variant-sch-elsewhere "$one" 1 'only with the variant: warning SCH012 '
vfresh
grep -v ASM010 "$g/one.on" > "$g/one.x" && mv "$g/one.x" "$g/one.on"
printf 'warning SCH012 durationUnknown one.ozen:3:16-3:70 args=["simmer"]: the time of simmer is not known, so the schedule counts it as no time\n' > "$g/one.von"
grep -v ASM010 "$g/one.on" >> "$g/one.von"
printf '{"ir":[{"name":"a","nodes":[{"id":1,"time":{"lo":1},"timeUnknown":true,"until":{"food":"Egg"}}]}]}\n' > "$g/one.vjson-on"
vtest variant-hidden-estimate "$ok" 0 -
rm "$g/one.vjson-on"
vtest variant-hidden-without-unknown "$one" 1 'only with the variant: warning SCH012 '
# An annotation inside an estimates section is the estimates' place: what it names may differ with the package.
sectioned() {
  vfresh
  {
    printf '// args: debug schedule --estimates off --kitchen home\ningredient Taro : Vegetable {\n  estimates {\n'
    printf '    thickness: 30 mm @source(x)\n  }\n}\nrecipe a {}\n'
  } > "$g/one.ozen"
  cp "$g/one.on" "$g/one.von"
}
sectioned
printf 'error NAM001 undefined one.ozen:4:30-4:31 args=["x"]: undefined\n' >> "$g/one.von"
vtest variant-section-annotation "$ok" 0 -
sectioned
printf 'error NAM001 undefined one.ozen:4:16-4:21 args=["mm"]: undefined\n' >> "$g/one.von"
vtest variant-section-value "$one" 1 'only with the variant: error NAM001 '
sectioned
printf 'error NAM001 undefined one.ozen:7:8-7:9 args=["a"]: undefined\n' >> "$g/one.von"
vtest variant-outside-section "$one" 1 'only with the variant: error NAM001 '
vfresh
expect variant-missing 'check-estimates-layer: not a program: '"$work"'/nothing' 2 - --variant "v=$work/nothing"

# Blanked inputs: the estimates sections of the input become blanks, lines and columns kept.
bfresh() {
  fresh
  {
    printf 'ingredient Thing {\n  estimates {\n    hardness: hard @source(nope) // { a brace\n  }\n}\n'
    printf 'recipe a { "estimates {" }\n'
  } > "$g/one.ozen"
  cp "$g/one.on" "$g/one.bon"
}
bfresh
rm -f "$work/files.log"
cp "$g/one.ozen" "$work/one.orig"
FAKE_FILES=$work/files.log expect blank-same 'layer: 2 inputs, 0 differ, 0 skipped' 0 - --blank-input
blank_positions() {
  [ -f "$work/files.log" ] && diff <(awk '{ print length($0) }' "$g/one.ozen") <(awk '{ print length($0) }' "$work/files.log") >/dev/null &&
    ! grep -qE 'hardness|estimates \{$' "$work/files.log" && [ "$(sed -n 1p "$work/files.log")" = 'ingredient Thing {' ] &&
    [ "$(sed -n 6p "$work/files.log")" = 'recipe a { "estimates {" }' ] && [ "$(sed -n 5p "$work/files.log")" = '}' ]
}
cases=$((cases + 1))
blank_positions || { echo "FAIL blank-keeps-positions"; cat "$work/files.log" 2>/dev/null | sed 's/^/  /'; failed=$((failed + 1)); }
cases=$((cases + 1))
cmp -s "$g/one.ozen" "$work/one.orig" || { echo "FAIL blank-input-untouched"; failed=$((failed + 1)); }
bfresh
printf 'error NAM023 unknownField one.ozen:3:5-3:13 args=["hardness"]: unknown field\n' >> "$g/one.on"
expect blank-diag-differs 'layer: 2 inputs, 1 differ, 0 skipped' 1 '^tests/golden/one\.ozen: only with the program: error NAM023 ' \
  --blank-input
bfresh
printf 'error SYN001 unexpectedToken one.ozen:3:20-3:21 args=["@"]: unexpected\n' >> "$g/one.on"
expect blank-syntax-skipped 'layer: 2 inputs, 0 differ, 1 skipped' 0 - --blank-input
bfresh
printf 'error NAM001 undefined one.ozen:3:28-3:32 args=["nope"]: undefined\n' >> "$g/one.on"
expect blank-annotation-skipped 'layer: 2 inputs, 0 differ, 1 skipped' 0 - --blank-input
bfresh
printf 'error NAM014 duplicateArgument one.ozen:3:5-3:13 args=["Thing", "hardness"]: duplicate argument\n' >> "$g/one.on"
expect blank-input-duplicate 'layer: 2 inputs, 0 differ, 1 skipped' 0 - --blank-input
bfresh
printf 'error NAM014 duplicateArgument one.ozen:6:1-6:20 args=["Thing", "estimates"]: duplicate argument\n' >> "$g/one.on"
expect blank-input-duplicate-section-key 'layer: 2 inputs, 0 differ, 1 skipped' 0 - --blank-input
bfresh
printf 'error SYN001 unexpectedToken one.ozen:6:3-6:4 args=["x"]: unexpected\n' >> "$g/one.on"
expect blank-syntax-outside 'layer: 2 inputs, 1 differ, 0 skipped' 1 'only with the program: error SYN001 ' --blank-input
bfresh
printf '{"ir":[{"name":"a","nodes":[{"id":1,"time":{"lo":1},"until":{"food":"Egg"}}]}]}\n' > "$g/one.json-on"
printf '{"ir":[{"name":"a","nodes":[{"id":1,"time":{"lo":1},"until":{"food":"Onion"}}]}]}\n' > "$g/one.bjson-on"
expect blank-ir-differs 'layer: 2 inputs, 1 differ, 0 skipped' 1 'Onion' --blank-input
fresh
printf 'package estimates { version: "1" }\ningredient T {\n  estimates {\n    hardness: hard\n  }\n}\n' > "$g/one.ozen"
cp "$g/one.on" "$g/one.bon"
rm -f "$work/files.log"
FAKE_FILES=$work/files.log expect blank-top-level 'layer: 2 inputs, 0 differ, 0 skipped' 0 - --blank-input
cases=$((cases + 1))
[ "$(head -n 1 "$work/files.log" 2>/dev/null)" = 'package estimates { version: "1" }' ] && ! grep -q hardness "$work/files.log" \
  || { echo "FAIL blank-top-level-kept"; failed=$((failed + 1)); }
bfresh
printf '// \377 a byte that is not UTF-8\n' >> "$g/one.ozen"
expect blank-bytes 'layer: 2 inputs, 0 differ, 0 skipped' 0 - --blank-input
rm -rf "$work/tests"
mkdir -p "$g"
expect blank-empty-input 'layer: 0 inputs, 0 differ, 0 skipped' 1 - --blank-input
fresh
expect summary-last "$ok" 0 '^layer: '

# The variants of a package.
mkdir -p "$work/pkg"
printf 'package est {\n  version: "0.1.0"\n}\n' > "$work/pkg/package.ozen"
printf 'enum Firmness { soft, hard }\nproperty pieceSize = {dice: 10 mm}\nproperty riseTime = { low: 10 min/L, high: 4 min/L }\n' \
  > "$work/pkg/prelude.ozen"
printf 'property waitLimit = 2 h @source(cdc)\n' >> "$work/pkg/prelude.ozen"
printf 'source cdc {\n  kind: primary\n  title: "A { brace"\n}\nsource provisional {\n  kind: provisional\n}\n' \
  > "$work/pkg/sources.ozen"
{
  printf '// header\nextend ingredient Onion {\n  estimates {\n    heating {\n      simmer {\n'
  printf '        heatUp: 3..5 min @source(x)\n        at: 10 mm\n        soften: 4 min @source(cdc)\n      }\n'
  printf '      fry {\n        at: 1.5 cm\n        done: 30 s\n      }\n    }\n  }\n}\n'
  printf 'extend ingredient Egg {\n  estimates {\n    heating { boil { done: 10..12 min } }\n  }\n}\n'
} > "$work/pkg/ingredients.ozen"
variants() {
  local v=$work/vars
  rm -rf "$v"
  (cd "$work" && python3 -B "$checker" --make-variants "$v" --package "$work/pkg") >/dev/null 2>&1 || return 1
  for k in empty scaled broken; do
    cmp -s "$work/pkg/prelude.ozen" "$v/$k/prelude.ozen" && cmp -s "$work/pkg/package.ozen" "$v/$k/package.ozen" || return 1
  done
  ! grep -qE 'estimates|ingredient' "$v/empty/ingredients.ozen" && grep -qx '// header' "$v/empty/ingredients.ozen" &&
    grep -qF 'heatUp: 21..45 min @source(x)' "$v/scaled/ingredients.ozen" && grep -qF 'soften: 28..36 min' "$v/scaled/ingredients.ozen" &&
    grep -qF 'done: 210..270 s' "$v/scaled/ingredients.ozen" && grep -qF 'done: 70..108 min' "$v/scaled/ingredients.ozen" &&
    [ "$(grep -c 'at: 2 mm' "$v/scaled/ingredients.ozen")" = 2 ] &&
    [ "$(grep -c 'at: 0 mm' "$v/broken/ingredients.ozen")" = 1 ] &&
    diff <(grep -v 'at: 0 mm' "$v/broken/ingredients.ozen") <(grep -v 'at: 10 mm' "$work/pkg/ingredients.ozen") >/dev/null
}
cases=$((cases + 1))
variants || { echo "FAIL make-variants"; failed=$((failed + 1)); }
cases=$((cases + 1))
{ ! grep -q riseTime "$work/vars/no-properties/prelude.ozen" && grep -qF 'property pieceSize = {dice: 10 mm}' \
    "$work/vars/no-properties/prelude.ozen" && cmp -s "$work/pkg/ingredients.ozen" "$work/vars/no-properties/ingredients.ozen"; } ||
  { echo "FAIL no-properties"; failed=$((failed + 1)); }
cases=$((cases + 1))
{ grep -qF 'property riseTime = { lowTypo: 10 min/L, high: 4 min/L }' "$work/vars/typo-key/prelude.ozen" &&
    cmp -s "$work/pkg/ingredients.ozen" "$work/vars/typo-key/ingredients.ozen"; } ||
  { echo "FAIL typo-key"; failed=$((failed + 1)); }
cases=$((cases + 1))
{ ! grep -qE '^(enum|property)|soft' "$work/vars/no-names/prelude.ozen" &&
    ! grep -q 'source cdc' "$work/vars/no-names/sources.ozen" && grep -qx 'source provisional {' "$work/vars/no-names/sources.ozen" &&
    grep -qF 'soften: 4 min @source(provisional)' "$work/vars/no-names/ingredients.ozen" &&
    grep -qF 'heatUp: 3..5 min @source(x)' "$work/vars/no-names/ingredients.ozen" &&
    diff <(sed 's/@source(cdc)/@source(provisional)/' "$work/pkg/ingredients.ozen") "$work/vars/no-names/ingredients.ozen" >/dev/null &&
    cmp -s "$work/pkg/package.ozen" "$work/vars/no-names/package.ozen"; } ||
  { echo "FAIL no-names"; failed=$((failed + 1)); }
mkdir -p "$work/evap"
cp "$work/pkg/"*.ozen "$work/evap/"
printf 'property evaporationRate = { low: 2..8 ml/min, high: 10..30 ml/min } @source(provisional)\n' >> "$work/evap/prelude.ozen"
cases=$((cases + 1))
{ (cd "$work" && python3 -B "$checker" --make-variants "$work/evapvars" --package "$work/evap") >/dev/null 2>&1 &&
    ! grep -qE 'evaporationRate|riseTime|waitLimit' "$work/evapvars/no-properties/prelude.ozen" &&
    grep -qF 'property pieceSize = {dice: 10 mm}' "$work/evapvars/no-properties/prelude.ozen" &&
    grep -qF 'property evaporationRate = { low: 2..8 ml/min, high: 10..30 ml/min }' "$work/evapvars/scaled/prelude.ozen" &&
    ! grep -q evaporationRate "$work/evapvars/no-names/prelude.ozen"; } ||
  { echo "FAIL no-properties-evaporation"; failed=$((failed + 1)); }
mkdir -p "$work/norise"
cp "$work/pkg/package.ozen" "$work/pkg/ingredients.ozen" "$work/norise/"
cases=$((cases + 1))
(cd "$work" && python3 -B "$checker" --make-variants "$work/norisevars" --package "$work/norise") >/dev/null 2>&1 \
  && { echo "FAIL make-variants-no-rise-time"; failed=$((failed + 1)); }
mkdir -p "$work/nopkg"
cp "$work/pkg/package.ozen" "$work/nopkg/"
cases=$((cases + 1))
(cd "$work" && python3 -B "$checker" --make-variants "$work/novars" --package "$work/nopkg") >/dev/null 2>&1 \
  && { echo "FAIL make-variants-no-section"; failed=$((failed + 1)); }

echo "test-check-estimates-layer: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
