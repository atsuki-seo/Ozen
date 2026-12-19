#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0

ok() {
  cases=$((cases + 1))
  if ! "${@:2}"; then
    echo "FAIL $1" >&2
    failed=$((failed + 1))
  fi
}

fake() {
  printf '#!/bin/bash\n%s\n' "$2" > "$work/$1"
  chmod +x "$work/$1"
}

compare() {
  local out=$1
  shift
  (cd "$work/in" && python3 -B "$here/compare-outputs.py" --jobs 4 "$@") > "$out" 2>&1
  echo $? > "$out.status"
}
status_is() { [ "$(cat "$1.status")" = "$2" ]; }
last_is() { tail -n 1 "$1" | grep -qE "$2"; }
has() { grep -qF -- "$2" "$1"; }
has_line() { grep -qxF -- "$2" "$1"; }
lacks_line() { ! grep -qxF -- "$2" "$1"; }
lacks() { ! grep -qF -- "$2" "$1"; }

mkdir -p "$work/in/g" "$work/in/s/pkg/sub" "$work/in/empty" "$work/in/none"
printf '// args: check --format json --kitchen home\n// args: debug ir\nrecipe a {}\n' > "$work/in/g/a.ozen"
printf 'recipe b {}\n' > "$work/in/g/a.out"
printf '// args: check --max-nodes 50\nrecipe b {}\n' > "$work/in/g/b.ozen"
printf 'package pkg {\n  version: "0.1.0"\n}\n' > "$work/in/s/pkg/package.ozen"
printf 'recipe dinner {}\n' > "$work/in/s/pkg/dinner.ozen"
printf 'recipe side {}\n' > "$work/in/s/pkg/sub/side.ozen"
printf 'check --format json --emit ir --options family --entry dinner\n' > "$work/in/s/pkg/args"
printf 'entry: dinner\nruns:\n  - name: picks\n    kitchen: home\n    expect:\n      errors: 0\n' > "$work/in/s/pkg/expect.yaml"
printf 'notes\n' > "$work/in/none/README.txt"

fake ref 'echo "args: $*"'
fake usage-new-debug '[ $# -eq 0 ] && { echo "usage: ozen debug newmode FILE" >&2; exit 2; }; echo "args: $*"'

compare "$work/list.out" --list "$work/ref" "$work/ref" g s
ok contexts-from-args has "$work/list.out" "g/a.ozen --kitchen home | check | check --kitchen home a.ozen | g"
ok contexts-from-args-debug has "$work/list.out" "g/a.ozen | debug.ir | debug ir a.ozen | g"
ok contexts-from-expect has "$work/list.out" "s/pkg --kitchen home --entry dinner | check.json | check --format json --kitchen home --entry dinner | s/pkg"
ok contexts-from-expect-args has "$work/list.out" "s/pkg --options family --entry dinner | check | check --options family --entry dinner | s/pkg"
ok ast-per-file has "$work/list.out" "s/pkg/sub/side.ozen | debug.ast | debug ast side.ozen | s/pkg/sub"
ok ast-per-file-rules has "$work/list.out" "g/b.ozen | debug.ast.rules | debug ast --rules b.ozen | g"
ok as-written has "$work/list.out" "g/a.ozen --kitchen home | as-written: check --format json --kitchen home | check --format json --kitchen home a.ozen | g"
paths_count() {
  local p
  for p in check check.json check.sarif check.emit-ir check.emit-schedule check.emit-steps check.emit-signatures \
           check.emit-definitions check.emit-types check.emit-record check.estimates-on check.estimates-off check.record \
           check.strict check.fixes debug.steps debug.requires debug.ir debug.schedule debug.record debug.definitions \
           debug.entry debug.modules debug.ast debug.ast.no-spans debug.ast.rules debug.fields debug.annotations \
           debug.std-check debug.embedded-std debug.embedded-estimates debug.options build build.sarif bundle \
           bundle.unbundle render init check.record.estimates-off build.estimates-off bundle.estimates-off; do
    grep -q " | $p | " "$work/list.out" || { echo "no path $p" >&2; return 1; }
  done
  grep -qF " | build.sarif | build --format sarif " "$work/list.out"
}
ok paths-count paths_count
ok combined-masks-bindings has "$work/list.out" "--emit ir,schedule,steps,definitions --kitchen home a.ozen"
ok combined-masks-types has "$work/list.out" "--emit ir,schedule,steps,definitions,types --kitchen home a.ozen"
ok combined-masks-golden has "$work/list.out" "--emit ir,schedule,steps,signatures,definitions,types --kitchen home a.ozen"
option_paths() {
  local p
  for p in "<global> | usage |  | " "<global> | version | --version | " "| check --bogus |" "| check --kitchen |" \
           "| check --emit bogus |" "| check --format bogus |" " -k home" " -s 3 -c 2 -t 18:00" " -o out.ozen"; do
    grep -qF -- "$p" "$work/list.out" || { echo "no option path '$p'" >&2; return 1; }
  done
}
ok option-paths option_paths
ok no-text-emit-paths lacks "$work/list.out" " | check.text.emit-"
ok unread-dropped has "$work/list.out" "s/pkg --kitchen home --entry dinner | debug.definitions | debug definitions --kitchen home | s/pkg"
ok unread-kept has "$work/list.out" "s/pkg --kitchen home --entry dinner | debug.entry | debug entry --kitchen home --entry dinner | s/pkg"

compare "$work/same.out" "$work/ref" "$work/ref" g s
ok same-programs last_is "$work/same.out" '^compare: [1-9][0-9]* contexts, [1-9][0-9]* runs, 0 differ, 0 allowed, 0 stale, 0\.0% allowed$'
ok same-programs-status status_is "$work/same.out" 0
fake refuse-unread 'if [ "$1 $2" = "debug definitions" ]; then for a; do [ "$a" = --entry ] && { echo "cli: --entry applies to check only" >&2; exit 2; }; done; fi; echo "args: $*"'
compare "$work/unread.out" "$work/ref" "$work/refuse-unread" g s
ok unread-not-run last_is "$work/unread.out" '^compare: [1-9][0-9]* contexts, [1-9][0-9]* runs, 0 differ, '
fake stdout 'echo "args: $* x"'
compare "$work/stdout.out" "$work/ref" "$work/stdout" g s
ok stdout-differs last_is "$work/stdout.out" ' [1-9][0-9]* differ, '
ok stdout-differs-status status_is "$work/stdout.out" 1
fake stderr 'echo "args: $*"; echo x >&2'
compare "$work/stderr.out" "$work/ref" "$work/stderr" g s
ok stderr-differs last_is "$work/stderr.out" ' [1-9][0-9]* differ, '
ok stderr-differs-part has "$work/stderr.out" "  stderr:"
fake status 'echo "args: $*"; exit 1'
compare "$work/status.out" "$work/ref" "$work/status" g s
ok status-differs last_is "$work/status.out" ' [1-9][0-9]* differ, '
ok status-differs-part has "$work/status.out" "  status:"
fake ref-file 'echo "args: $*"; [ "$1" = init ] && echo a > notes.txt; exit 0'
fake file 'echo "args: $*"; [ "$1" = init ] && echo b > notes.txt; exit 0'
fake nofile 'echo "args: $*"'
compare "$work/file.out" "$work/ref-file" "$work/file" g s
ok file-differs last_is "$work/file.out" ' 2 differ, '
ok file-differs-part has "$work/file.out" "  file notes.txt:"
compare "$work/nofile.out" "$work/ref-file" "$work/nofile" g s
ok file-missing last_is "$work/nofile.out" ' 2 differ, '
ok file-missing-part has "$work/nofile.out" "  file notes.txt:"

fake render-ref 'if [ "$1" = render ]; then echo json-in; else echo "args: $*"; fi'
fake render-node 'if [ "$1" = render ]; then echo json-in | "$OZEN_NODE" --kind x; else echo "args: $*"; fi'
compare "$work/render.out" "$work/render-ref" "$work/render-node" g s
ok render-stand-in last_is "$work/render.out" ' 0 differ, '
fake init-ref 'if [ "$1" = init ]; then echo "files:"; else echo "args: $*"; fi'
fake init-ls 'if [ "$1" = init ]; then echo "files:$(ls -A)"; else echo "args: $*"; fi'
compare "$work/init.out" "$work/init-ref" "$work/init-ls" g s
ok init-folder last_is "$work/init.out" ' 0 differ, '
fake env-ref 'echo ok'
fake env-probe "bad=0
for a in \"\$@\"; do case \$a in /*) bad=1 ;; esac; done
[ \"\$LC_ALL\" = C ] && [ \"\$TZ\" = UTC ] || bad=1
case \$PWD in $work/in|$work/in/*) bad=1 ;; esac
[ \"\$*\" = 'check --kitchen home a.ozen' ] && { [ -f a.ozen ] && [ -f b.ozen ] || bad=1; }
[ \$bad = 0 ] && echo ok || echo bad"
compare "$work/env.out" "$work/env-ref" "$work/env-probe" g s
ok absolute-path last_is "$work/env.out" ' 0 differ, '
fake hang 'if [ "$1" = --version ]; then sleep 5; fi; echo "args: $*"'
compare "$work/hang.out" --timeout 1 "$work/ref" "$work/hang" g s
ok hang last_is "$work/hang.out" ' 1 differ, '
ok hang-shown has "$work/hang.out" "timeout"
fake v1 'if [ "$1" = --version ]; then echo v1; else echo "args: $*"; fi'
fake v2 'if [ "$1" = --version ]; then echo v2; else echo "args: $*"; fi'
compare "$work/diff.out" "$work/v1" "$work/v2" g s
diff_shown() { has "$work/diff.out" "differ: <global> | version" && has "$work/diff.out" "-v1" && has "$work/diff.out" "+v2"; }
ok diff-shown diff_shown
fake long1 'if [ "$1" = --version ]; then seq 1 100; else echo "args: $*"; fi'
fake long2 'if [ "$1" = --version ]; then seq 101 200; else echo "args: $*"; fi'
compare "$work/long.out" "$work/long1" "$work/long2" g s
ok diff-shown-20 test "$(grep -c '^    ' "$work/long.out")" -le 20

sed 's/RECIPE_EMIT_RECORD = 64/RECIPE_EMIT_RECORD = 64,\n  RECIPE_EMIT_FOO = 128/' "$root/core/include/ozen.h" > "$work/ozen.h"
compare "$work/header.out" --header "$work/ozen.h" "$work/ref" "$work/ref" g s
ok header-new-emit has "$work/header.out" "path table: check.emit-foo missing"
ok header-new-emit-status status_is "$work/header.out" 1
compare "$work/usage.out" "$work/ref" "$work/usage-new-debug" g s
ok usage-new-debug has "$work/usage.out" "path table: debug.newmode missing"
ok usage-new-debug-status status_is "$work/usage.out" 1

compare "$work/empty.out" "$work/ref" "$work/ref" empty
ok empty-input last_is "$work/empty.out" '^compare: 0 contexts, 0 runs, '
ok empty-input-status status_is "$work/empty.out" 1
compare "$work/none.out" "$work/ref" "$work/ref" none
ok no-runs last_is "$work/none.out" '^compare: 0 contexts, 0 runs, '
ok no-runs-status status_is "$work/none.out" 1
fake entries 'bash '"$here"'/golden-entries.sh "$@"; echo g/extra.ozen'
compare "$work/entries.out" --entries-script "$work/entries" "$work/ref" "$work/ref" g s
ok entries-count has "$work/entries.out" "entries: 3 read, 4 from"
ok entries-count-status status_is "$work/entries.out" 1

fake alloc 'if [ "$*" = "check --format json --max-nodes 50 b.ozen" ]; then echo other; else echo "args: $*"; fi'
printf 'g/b.ozen --max-nodes 50 | check.json | allocations\n' > "$work/changed"
compare "$work/allowed.out" --changed "$work/changed" "$work/ref" "$work/alloc" g s
ok changed-allowed last_is "$work/allowed.out" ' 0 differ, 1 allowed, 0 stale, [0-9]+\.[0-9]% allowed$'
ok changed-allowed-status status_is "$work/allowed.out" 0
compare "$work/stale.out" --changed "$work/changed" "$work/ref" "$work/ref" g s
ok changed-stale last_is "$work/stale.out" ' 0 differ, 0 allowed, 1 stale, [0-9]+\.[0-9]% allowed$'
ok changed-stale-status status_is "$work/stale.out" 1
printf 'g/b.ozen --max-nodes 50 | check.json | \n' > "$work/noreason"
compare "$work/noreason.out" --changed "$work/noreason" "$work/ref" "$work/alloc" g s
ok changed-no-reason has "$work/noreason.out" "changed: line 1: want CONTEXT | PATH | REASON"
ok changed-no-reason-status status_is "$work/noreason.out" 1
fake kitchen 'if [ "$*" = "check --kitchen home a.ozen" ]; then echo other; else echo "args: $*"; fi'
printf 'g/a.ozen --kitchen home | check | a changed output\n' > "$work/anyctx"
compare "$work/anyctx.out" --changed "$work/anyctx" "$work/ref" "$work/kitchen" g s
ok changed-any-context last_is "$work/anyctx.out" ' 0 differ, 1 allowed, 0 stale, [0-9]+\.[0-9]% allowed$'
ok changed-any-context-status status_is "$work/anyctx.out" 0
fake rules 'case "$*" in "debug ast --rules "*) echo "args: $*"; echo other ;; *) echo "args: $*" ;; esac'
printf '* | debug.ast.rules | same-diff: every context\n' > "$work/star"
compare "$work/star.out" --changed "$work/star" "$work/ref" "$work/rules" g s
star_allowed() {
  local n
  n=$(grep -c ' | debug.ast.rules | ' "$work/list.out")
  [ "$n" -ge 2 ] && last_is "$work/star.out" " 0 differ, $n allowed, 0 stale, [0-9]+\\.[0-9]% allowed\$"
}
ok changed-star-allowed star_allowed
ok changed-star-allowed-status status_is "$work/star.out" 0
compare "$work/starstale.out" --changed "$work/star" "$work/ref" "$work/ref" g s
ok changed-star-stale last_is "$work/starstale.out" ' 0 differ, 0 allowed, 1 stale, [0-9]+\.[0-9]% allowed$'
ok changed-star-stale-status status_is "$work/starstale.out" 1
ok changed-star-stale-named has "$work/starstale.out" "stale: * | debug.ast.rules"
compare "$work/starkitchen.out" --changed "$work/star" "$work/ref" "$work/kitchen" g s
ok changed-star-other-path last_is "$work/starkitchen.out" ' 1 differ, 0 allowed, 1 stale, [0-9]+\.[0-9]% allowed$'

# info-only lines: the new output is the old one plus info diagnostics of the named codes
fake infobase 'case "$*" in
  "check --kitchen home a.ozen") printf "info SCH009 criticalPath a.ozen:1:1-1:2 args=[]: critical path\nresult ok errors=0 warnings=0 infos=1\n" ;;
  "check --format json --kitchen home a.ozen") echo "{\"outcome\":{\"status\":\"ok\",\"errors\":0,\"warnings\":0,\"infos\":0},\"diagnostics\":[]}" ;;
  "check --format sarif --kitchen home a.ozen") echo "{\"runs\":[{\"tool\":{\"driver\":{\"rules\":[]}},\"results\":[]}]}" ;;
  *) echo "args: $*" ;; esac'
fake infonew 'case "$*" in
  "check --kitchen home a.ozen") printf "info SCH009 criticalPath a.ozen:1:1-1:2 args=[]: critical path\ninfo ASM007 provisional a.ozen:1:1-1:2 args=[]: provisional\ninfo SCH009 criticalPath a.ozen:2:1-2:2 args=[]: critical path\nresult ok errors=0 warnings=0 infos=3\n" ;;
  "check --format json --kitchen home a.ozen") echo "{\"outcome\":{\"status\":\"ok\",\"errors\":0,\"warnings\":0,\"infos\":1},\"diagnostics\":[{\"code\":\"SCH009\",\"severity\":\"info\"}]}" ;;
  "check --format sarif --kitchen home a.ozen") echo "{\"runs\":[{\"tool\":{\"driver\":{\"rules\":[{\"id\":\"SCH009\"}]}},\"results\":[{\"ruleId\":\"SCH009\",\"ruleIndex\":0,\"level\":\"note\"}]}]}" ;;
  *) echo "args: $*" ;; esac'
fake infowarn 'case "$*" in
  "check --kitchen home a.ozen") printf "info SCH009 criticalPath a.ozen:1:1-1:2 args=[]: critical path\nwarning SCH009 criticalPath a.ozen:2:1-2:2 args=[]: critical path\nresult ok errors=0 warnings=1 infos=1\n" ;;
  *) echo "args: $*" ;; esac'
fake inforemoved 'case "$*" in
  "check --kitchen home a.ozen") printf "result ok errors=0 warnings=0 infos=0\n" ;;
  *) echo "args: $*" ;; esac'
fake infofile 'case "$*" in
  *sarif*) echo "args: $*" ;;
  build*) mkdir -p out && echo "{\"outcome\":{\"infos\":1},\"diagnostics\":[{\"code\":\"SCH009\",\"severity\":\"info\"}]}" > out/diagnostics.json && echo "{\"entries\":[{\"infos\":1,\"errors\":0}]}" > out/index.json ;;
  *) echo "args: $*" ;; esac'
fake infofilebase 'case "$*" in
  *sarif*) echo "args: $*" ;;
  build*) mkdir -p out && echo "{\"outcome\":{\"infos\":0},\"diagnostics\":[]}" > out/diagnostics.json && echo "{\"entries\":[{\"infos\":0,\"errors\":0}]}" > out/index.json ;;
  *) echo "args: $*" ;; esac'
fake infofilebad 'case "$*" in
  *sarif*) echo "args: $*" ;;
  build*) mkdir -p out && echo "{\"outcome\":{\"infos\":0},\"diagnostics\":[]}" > out/diagnostics.json && echo "{\"entries\":[{\"infos\":1,\"errors\":1}]}" > out/index.json ;;
  *) echo "args: $*" ;; esac'
printf 'g/a.ozen --kitchen home | check | info-only SCH009,ASM007: the schedule on every run\ng/a.ozen --kitchen home | check.json | info-only SCH009: the schedule on every run\ng/a.ozen --kitchen home | check.sarif | info-only SCH009: the schedule on every run\ng/a.ozen --kitchen home | as-written: check --format json --kitchen home | info-only SCH009: the schedule on every run\n' > "$work/infoonly"
compare "$work/infopass.out" --changed "$work/infoonly" "$work/infobase" "$work/infonew" g s
ok info-only-pass last_is "$work/infopass.out" ' 0 differ, 4 allowed, 0 stale, [0-9]+\.[0-9]% allowed$'
printf 'g/a.ozen --kitchen home | check | info-only SCH009: the schedule on every run\n' > "$work/infoother"
compare "$work/infoother.out" --changed "$work/infoother" "$work/infobase" "$work/infonew" g s
ok info-only-other-code has_line "$work/infoother.out" "differ: g/a.ozen --kitchen home | check"
ok info-only-other-code-status status_is "$work/infoother.out" 1
compare "$work/infowarn.out" --changed "$work/infoother" "$work/infobase" "$work/infowarn" g s
ok info-only-warning has_line "$work/infowarn.out" "differ: g/a.ozen --kitchen home | check"
compare "$work/inforemoved.out" --changed "$work/infoother" "$work/infobase" "$work/inforemoved" g s
ok info-only-removed has_line "$work/inforemoved.out" "differ: g/a.ozen --kitchen home | check"
printf '* | build | info-only SCH009: the schedule on every run\n* | build.estimates-off | info-only SCH009: the schedule on every run\n' > "$work/infobuild"
compare "$work/infobuild.out" --changed "$work/infobuild" "$work/infofilebase" "$work/infofile" g s
ok info-only-build-file last_is "$work/infobuild.out" ' 0 differ, [1-9][0-9]* allowed, 0 stale, [0-9]+\.[0-9]% allowed$'
compare "$work/infobuildbad.out" --changed "$work/infobuild" "$work/infofilebase" "$work/infofilebad" g s
ok info-only-build-file-bad has_line "$work/infobuildbad.out" "differ: g/a.ozen | build"
printf '* | check | info-only SCH009,ASM007: every context\n* | check.json | info-only SCH009: every context\n* | check.sarif | info-only SCH009: every context\n* | as-written: check --format json --kitchen home | info-only SCH009: every context\n' > "$work/infostar"
compare "$work/infostar.out" --changed "$work/infostar" "$work/infobase" "$work/infonew" g s
ok info-only-star last_is "$work/infostar.out" ' 0 differ, 4 allowed, 0 stale, [0-9]+\.[0-9]% allowed$'
compare "$work/infostale.out" --changed "$work/infoonly" "$work/infobase" "$work/infobase" g s
ok info-only-stale last_is "$work/infostale.out" ' 0 differ, 0 allowed, 4 stale, [0-9]+\.[0-9]% allowed$'
# info-only lines of codes of the analysis layer (core/src/diag_layers.def): the line of the estimates printed beside
# the added infos is added too, and is not a change of its own
fake estbase 'case "$*" in
  "check --kitchen home a.ozen") printf "info SCH009 criticalPath a.ozen:1:1-1:2 args=[]: critical path\nresult ok errors=0 warnings=0 infos=1\n" ;;
  *) echo "args: $*" ;; esac'
fake estnew 'case "$*" in
  "check --kitchen home a.ozen") printf "info SCH009 criticalPath a.ozen:1:1-1:2 args=[]: critical path\ninfo EST016 heatingNotJudged a.ozen:1:1-1:2 args=[\"simmer\", \"Dashi\", \"done\"]: heating not judged\nestimates version=0.5.0 sources=\nresult ok errors=0 warnings=0 infos=2\n" ;;
  *) echo "args: $*" ;; esac'
fake estshown 'case "$*" in
  "check --kitchen home a.ozen") printf "info SCH009 criticalPath a.ozen:1:1-1:2 args=[]: critical path\nestimates version=0.5.0 sources=provisional\nresult ok errors=0 warnings=0 infos=1\n" ;;
  *) echo "args: $*" ;; esac'
fake estalone 'case "$*" in
  "check --kitchen home a.ozen") printf "info SCH009 criticalPath a.ozen:1:1-1:2 args=[]: critical path\nestimates version=0.5.0 sources=\nresult ok errors=0 warnings=0 infos=1\n" ;;
  *) echo "args: $*" ;; esac'
fake estother 'case "$*" in
  "check --kitchen home a.ozen") printf "info SCH009 criticalPath a.ozen:1:1-1:2 args=[]: critical path\ninfo SCH009 criticalPath a.ozen:2:1-2:2 args=[]: critical path\nestimates version=0.5.0 sources=\nresult ok errors=0 warnings=0 infos=2\n" ;;
  *) echo "args: $*" ;; esac'
printf 'g/a.ozen --kitchen home | check | info-only EST016: a step not judged\n' > "$work/infoest"
compare "$work/infoest.out" --changed "$work/infoest" "$work/estbase" "$work/estnew" g s
ok info-only-estimates-line last_is "$work/infoest.out" ' 0 differ, 1 allowed, 0 stale, [0-9]+\.[0-9]% allowed$'
compare "$work/infoestchanged.out" --changed "$work/infoest" "$work/estshown" "$work/estnew" g s
ok info-only-estimates-line-changed has_line "$work/infoestchanged.out" "differ: g/a.ozen --kitchen home | check"
compare "$work/infoestalone.out" --changed "$work/infoest" "$work/estbase" "$work/estalone" g s
ok info-only-estimates-line-alone has_line "$work/infoestalone.out" "differ: g/a.ozen --kitchen home | check"
printf 'g/a.ozen --kitchen home | check | info-only EST016,SCH009: a step not judged and the schedule\n' > "$work/infoestsch"
compare "$work/infoestother.out" --changed "$work/infoestsch" "$work/estbase" "$work/estother" g s
ok info-only-estimates-line-other-layer has_line "$work/infoestother.out" "differ: g/a.ozen --kitchen home | check"
printf 'OZNI_DIAG_LAYER(EST, CHECK)\n' > "$work/layers-check.def"
compare "$work/infoestlayers.out" --layers "$work/layers-check.def" --changed "$work/infoest" "$work/estbase" "$work/estnew" g s
ok info-only-estimates-line-layers has_line "$work/infoestlayers.out" "differ: g/a.ozen --kitchen home | check"

# a line with the path * covers every path of its context; * | * every pair
printf 'g/a.ozen --kitchen home | * | the kitchen run changes\n' > "$work/ctxall"
compare "$work/ctxall.out" --changed "$work/ctxall" "$work/ref" "$work/kitchen" g s
ok changed-context-all-paths last_is "$work/ctxall.out" ' 0 differ, 1 allowed, 0 stale, [0-9]+\.[0-9]% allowed$'
compare "$work/ctxallstale.out" --changed "$work/ctxall" "$work/ref" "$work/ref" g s
ok changed-context-all-paths-stale last_is "$work/ctxallstale.out" ' 0 differ, 0 allowed, 1 stale, [0-9]+\.[0-9]% allowed$'
# a run that differs counts for the one most specific line that allows it, so a line with the path * that every run
# of its context leaves to a narrower line is stale
printf 'g/a.ozen --kitchen home | check | the kitchen run\ng/a.ozen --kitchen home | * | the kitchen run changes\n' > "$work/ctxshadow"
compare "$work/ctxshadow.out" --changed "$work/ctxshadow" "$work/ref" "$work/kitchen" g s
ok changed-context-star-shadowed-stale last_is "$work/ctxshadow.out" ' 0 differ, 1 allowed, 1 stale, [0-9]+\.[0-9]% allowed$'
ok changed-context-star-shadowed-stale-named has_line "$work/ctxshadow.out" "stale: g/a.ozen --kitchen home | *"
printf '* | debug.ast.rules | same-diff: every context\ng/b.ozen | * | the rules of b change\n' > "$work/pathshadow"
compare "$work/pathshadow.out" --changed "$work/pathshadow" "$work/ref" "$work/rules" g s
ok changed-context-star-path-shadowed-stale has_line "$work/pathshadow.out" "stale: g/b.ozen | *"
ok changed-context-star-path-shadowed-kept lacks_line "$work/pathshadow.out" "stale: * | debug.ast.rules"
printf '* | * | info-only SCH009,ASM007: every pair\n' > "$work/allall"
compare "$work/allall.out" --changed "$work/allall" "$work/infobase" "$work/infonew" g s
ok changed-all-pairs-info-only last_is "$work/allall.out" ' 0 differ, 4 allowed, 0 stale, [0-9]+\.[0-9]% allowed$'
compare "$work/allallwarn.out" --changed "$work/allall" "$work/infobase" "$work/infowarn" g s
ok changed-all-pairs-info-only-warning has_line "$work/allallwarn.out" "differ: g/a.ozen --kitchen home | check"
printf '* | * | info-only SCH009,ASM007: every pair\ng/a.ozen --kitchen home | check | a warning of the kitchen run\n' > "$work/allexact"
compare "$work/allexact.out" --changed "$work/allexact" "$work/infobase" "$work/infowarn" g s
ok changed-exact-before-all lacks_line "$work/allexact.out" "differ: g/a.ozen --kitchen home | check"

# except lines: the new output is the old one once every match of the pattern is removed from each of its parts
fake exref 'echo "args: $*"; case "$1" in build) mkdir -p out && echo r > out/r.txt ;; esac; exit 0'
lid_rest='  build*) echo "args: $*; lid=none"; mkdir -p out && echo "r; lid=none" > out/r.txt ;;
  debug*) echo "args: $*; lid=none"; printf "; lid=none" >&2 ;;
  *) echo "args: $*; lid=none" ;;
esac
exit 0'
lid_fake() { fake "$1" "$(printf '%s\n' 'case "$*" in' "${@:2}" "$lid_rest")"; }
lid_fake expass
lid_fake exother '  "check --kitchen home a.ozen") echo "other; lid=none" ;;'
lid_fake exstderr '  "check --kitchen home a.ozen") echo "args: $*; lid=none"; echo x >&2 ;;'
lid_fake exstatus '  "check --kitchen home a.ozen") echo "args: $*; lid=none"; exit 1 ;;'
lid_fake exfile '  init) echo "args: $*; lid=none"; printf "; lid=none" > notes.txt ;;'
printf '* | * | except ; lid=none: the lid on every run\n' > "$work/except"
compare "$work/expass.out" --changed "$work/except" "$work/exref" "$work/expass" g s
every_run_allowed() {
  grep -qE '^compare: [0-9]+ contexts, ([1-9][0-9]*) runs, 0 differ, \1 allowed, 0 stale, [0-9]+\.[0-9]% allowed$' "$1"
}
ok except-pass every_run_allowed "$work/expass.out"
ok except-pass-status status_is "$work/expass.out" 0
compare "$work/exother.out" --changed "$work/except" "$work/exref" "$work/exother" g s
ok except-other has_line "$work/exother.out" "differ: g/a.ozen --kitchen home | check"
ok except-other-status status_is "$work/exother.out" 1
compare "$work/exstderr.out" --changed "$work/except" "$work/exref" "$work/exstderr" g s
ok except-stderr has_line "$work/exstderr.out" "differ: g/a.ozen --kitchen home | check"
compare "$work/exstatus.out" --changed "$work/except" "$work/exref" "$work/exstatus" g s
ok except-status has_line "$work/exstatus.out" "differ: g/a.ozen --kitchen home | check"
compare "$work/exfile.out" --changed "$work/except" "$work/exref" "$work/exfile" g s
ok except-file-one-side has_line "$work/exfile.out" "differ: <global> | init"
compare "$work/exstale.out" --changed "$work/except" "$work/exref" "$work/exref" g s
ok except-stale has_line "$work/exstale.out" "stale: * | *"
ok except-stale-status status_is "$work/exstale.out" 1
fake excolonref 'case "$*" in "check --format json"*) echo "{\"a\":1}" ;; *) echo "args: $*" ;; esac'
fake excolon 'case "$*" in "check --format json"*) echo "{\"a\":1,\"lid\":\"none\"}" ;; *) echo "args: $*" ;; esac'
printf '* | * | except ,"lid":"none": the lid in JSON\n' > "$work/excolon.txt"
compare "$work/excolon.out" --changed "$work/excolon.txt" "$work/excolonref" "$work/excolon" g s
ok except-colon last_is "$work/excolon.out" ' 0 differ, [1-9][0-9]* allowed, 0 stale, [0-9]+\.[0-9]% allowed$'
printf '* | check.strict | except ; lid=none: the lid\n* | check | except a(b: a pattern that does not compile\n' \
  > "$work/exbad"
compare "$work/exbad.out" --changed "$work/exbad" "$work/exref" "$work/exother" g s
ok except-bad-regex has "$work/exbad.out" "changed: line 2: "
ok except-bad-regex-status status_is "$work/exbad.out" 2
ok except-bad-regex-no-trace sh -c '! grep -q Traceback "$1"' - "$work/exbad.out"
printf '* | check | except ; lid=none\n' > "$work/exnoreason"
compare "$work/exnoreason.out" --changed "$work/exnoreason" "$work/exref" "$work/expass" g s
ok except-no-reason has "$work/exnoreason.out" "changed: line 1: want except REGEX: REASON"
ok except-no-reason-status status_is "$work/exnoreason.out" 1
# A pattern that can match a line break or the empty text could remove more than the text its line names.
printf '* | check | except ;\\s+lid=none: the lid after any space\n' > "$work/exnewline"
compare "$work/exnewline.out" --changed "$work/exnewline" "$work/exref" "$work/expass" g s
ok except-newline has "$work/exnewline.out" "changed: line 1: the regular expression ';\\\\s+lid=none' may match a line break"
ok except-newline-status status_is "$work/exnewline.out" 1
printf '* | check | except ; lid=none: the lid\n* | debug.ir | except (; lid=none)?: the lid if any\n' > "$work/exempty"
compare "$work/exempty.out" --changed "$work/exempty" "$work/exref" "$work/expass" g s
ok except-empty-match has "$work/exempty.out" "changed: line 2: the regular expression '(; lid=none)?' matches the empty text"
ok except-empty-match-status status_is "$work/exempty.out" 1
printf '* | check | except .*: anything\n' > "$work/exany"
compare "$work/exany.out" --changed "$work/exany" "$work/exref" "$work/expass" g s
ok except-any has "$work/exany.out" "changed: line 1: the regular expression '.*' matches the empty text"
fake exstrict 'case "$*" in
  "check --strict --kitchen home a.ozen") echo other ;;
  "check --strict --format "*) echo "args: $*" ;;
  "check --strict "*) echo "args: $*; lid=none" ;;
  *) echo "args: $*" ;;
esac'
printf '* | check.strict | except ; lid=none: the lid\ng/a.ozen --kitchen home | check.strict | the kitchen run\n' \
  > "$work/exexact"
compare "$work/exexact.out" --changed "$work/exexact" "$work/ref" "$work/exstrict" g s
ok except-exact-first last_is "$work/exexact.out" ' 0 differ, [1-9][0-9]* allowed, 0 stale, [0-9]+\.[0-9]% allowed$'
printf '* | check.strict | except ; lid=none: the lid\ng/a.ozen --kitchen home | * | the kitchen run changes\n' \
  > "$work/exfallback"
compare "$work/exfallback.out" --changed "$work/exfallback" "$work/ref" "$work/exstrict" g s
ok except-no-fallback has_line "$work/exfallback.out" "differ: g/a.ozen --kitchen home | check.strict"
ok except-no-fallback-status status_is "$work/exfallback.out" 1

# A line of every context needs a rule: a plain reason there would allow any change of every run of its path.
printf '* | debug.ast.rules | every context\n' > "$work/starplain"
compare "$work/starplain.out" --changed "$work/starplain" "$work/ref" "$work/rules" g s
ok star-plain-refused has_line "$work/starplain.out" \
  "changed: line 1: a line of every context needs except, info-only, same-diff or mask"
ok star-plain-refused-status status_is "$work/starplain.out" 1
printf '* | * | every pair\n' > "$work/starstarplain"
compare "$work/starstarplain.out" --changed "$work/starstarplain" "$work/ref" "$work/rules" g s
ok star-star-plain-refused has_line "$work/starstarplain.out" \
  "changed: line 1: a line of every context needs except, info-only, same-diff or mask"
ok star-star-plain-refused-status status_is "$work/starstarplain.out" 1
printf 'g/b.ozen --max-nodes 50 | check.json | allocations\ng/b.ozen --max-nodes 50 | check.json | allocations again\n' \
  > "$work/twice"
compare "$work/twice.out" --changed "$work/twice" "$work/ref" "$work/alloc" g s
ok key-twice has_line "$work/twice.out" "changed: line 2: g/b.ozen --max-nodes 50 | check.json is written twice"
ok key-twice-status status_is "$work/twice.out" 1
fake ctxexact 'case "$*" in
  "check --kitchen home a.ozen"|"check --format json --max-nodes 50 b.ozen") echo other ;;
  *) echo "args: $*" ;;
esac'
printf 'g/a.ozen --kitchen home | * | the kitchen run changes\ng/b.ozen --max-nodes 50 | check.json | allocations\n' \
  > "$work/ctxplain"
compare "$work/ctxplain.out" --changed "$work/ctxplain" "$work/ref" "$work/ctxexact" g s
ok context-star-plain-ok sh -c '! grep -q "^changed: " "$1"' - "$work/ctxplain.out"
ok context-star-plain-ok-status status_is "$work/ctxplain.out" 0

# same-diff lines: every run the line takes differs as the first one does, in the order of context and path. The
# definitions follow one line per argument, so the same removed line sits at another position in each context.
defs_fake() {
  fake "$1" "case \"\$*\" in
$2
  \"check --format json --emit definitions \"*) printf '%s\\n' \"\$@\"; printf '$3' ;;
  *) echo \"args: \$*\" ;;
esac"
}
defs_fake sdbase '' 'def A\ndef B\n'
defs_fake sdpass '' 'def A\n'
defs_fake sdother '  "check --format json --emit definitions --max-nodes 50 b.ozen") printf "%s\n" "$@" ;;' 'def A\n'
defs_fake sdstatus '  "check --format json --emit definitions --max-nodes 50 b.ozen") printf "%s\n" "$@"; echo "def A"; exit 1 ;;' \
  'def A\n'
defs_fake sdorder '  "check --format json --emit definitions a.ozen") sleep 1; printf "%s\n" "$@"; echo "def B" ;;' 'def A\n'
printf '* | check.emit-definitions | same-diff: B leaves the std\n' > "$work/samediff"
compare "$work/sdpass.out" --changed "$work/samediff" "$work/sdbase" "$work/sdpass" g s
ok same-diff-pass last_is "$work/sdpass.out" ' 0 differ, 5 allowed, 0 stale, [0-9]+\.[0-9]% allowed$'
ok same-diff-pass-status status_is "$work/sdpass.out" 0
compare "$work/sdother.out" --changed "$work/samediff" "$work/sdbase" "$work/sdother" g s
ok same-diff-other has_line "$work/sdother.out" "differ: g/b.ozen --max-nodes 50 | check.emit-definitions"
ok same-diff-other-count last_is "$work/sdother.out" ' 1 differ, 4 allowed, 0 stale, '
ok same-diff-other-status status_is "$work/sdother.out" 1
compare "$work/sdstatus.out" --changed "$work/samediff" "$work/sdbase" "$work/sdstatus" g s
ok same-diff-status has_line "$work/sdstatus.out" "differ: g/b.ozen --max-nodes 50 | check.emit-definitions"
ok same-diff-status-count last_is "$work/sdstatus.out" ' 1 differ, 4 allowed, 0 stale, '
compare "$work/sdstale.out" --changed "$work/samediff" "$work/sdbase" "$work/sdbase" g s
ok same-diff-stale has_line "$work/sdstale.out" "stale: * | check.emit-definitions"
ok same-diff-stale-status status_is "$work/sdstale.out" 1
# The runs are listed with g/a.ozen --kitchen home before g/a.ozen, and the run of g/a.ozen ends last: the first run
# is g/a.ozen all the same, so the four others differ from it.
compare "$work/sdorder4.out" --changed "$work/samediff" "$work/sdbase" "$work/sdorder" g s
compare "$work/sdorder1.out" --changed "$work/samediff" --jobs 1 "$work/sdbase" "$work/sdorder" g s
same_diff_order() {
  lacks_line "$work/sdorder4.out" "differ: g/a.ozen | check.emit-definitions" &&
    has_line "$work/sdorder4.out" "differ: g/a.ozen --kitchen home | check.emit-definitions" &&
    last_is "$work/sdorder4.out" ' 4 differ, 1 allowed, 0 stale, ' &&
    cmp -s "$work/sdorder4.out" "$work/sdorder1.out"
}
ok same-diff-order same_diff_order
# The run of g/b.ozen exits 1 in both builds and the others exit 0: the exit status does not change, so each run has
# the same difference.
defs_fake sdmixbase '  "check --format json --emit definitions --max-nodes 50 b.ozen") printf "%s\n" "$@"; printf "def A\ndef B\n"; exit 1 ;;' \
  'def A\ndef B\n'
defs_fake sdmixnew '  "check --format json --emit definitions --max-nodes 50 b.ozen") printf "%s\n" "$@"; echo "def A"; exit 1 ;;' \
  'def A\n'
compare "$work/sdmix.out" --changed "$work/samediff" "$work/sdmixbase" "$work/sdmixnew" g s
ok same-diff-status-mixed last_is "$work/sdmix.out" ' 0 differ, 5 allowed, 0 stale, [0-9]+\.[0-9]% allowed$'
ok same-diff-status-mixed-status status_is "$work/sdmix.out" 0
# The run that times out is g/a.ozen, the first by context and path, so no other run's difference decides it.
defs_fake sdhang '  "check --format json --emit definitions a.ozen") sleep 5 ;;' 'def A\n'
compare "$work/sdhang.out" --changed "$work/samediff" --timeout 1 "$work/sdbase" "$work/sdhang" g s
ok same-diff-timeout has_line "$work/sdhang.out" "differ: g/a.ozen | check.emit-definitions"
ok same-diff-timeout-status status_is "$work/sdhang.out" 1

# mask lines: every match of the pattern leaves both builds' outputs before they are compared
defs_fake mkbase '' 'def A at prelude.ozen:10:1-10:5\ndef B at prelude.ozen:20:1-20:5\n'
defs_fake mkshift '' 'def A at prelude.ozen:12:1-12:5\ndef B at prelude.ozen:22:1-22:5\n'
defs_fake mkother '  "check --format json --emit definitions --max-nodes 50 b.ozen") printf "%s\n" "$@"; printf "def A at prelude.ozen:12:1-12:5\ndef C at prelude.ozen:22:1-22:5\n" ;;' \
  'def A at prelude.ozen:12:1-12:5\ndef B at prelude.ozen:22:1-22:5\n'
printf '* | check.emit-definitions | mask prelude\\.ozen:[0-9:-]+: the spans of the std move\n' > "$work/mask"
compare "$work/mkshift.out" --changed "$work/mask" "$work/mkbase" "$work/mkshift" g s
ok mask-span-shift last_is "$work/mkshift.out" ' 0 differ, 5 allowed, 0 stale, [0-9]+\.[0-9]% allowed$'
ok mask-span-shift-status status_is "$work/mkshift.out" 0
compare "$work/mkother.out" --changed "$work/mask" "$work/mkbase" "$work/mkother" g s
ok mask-other-change has_line "$work/mkother.out" "differ: g/b.ozen --max-nodes 50 | check.emit-definitions"
ok mask-other-change-count last_is "$work/mkother.out" ' 1 differ, 4 allowed, 0 stale, '
ok mask-other-change-status status_is "$work/mkother.out" 1
defs_fake mkstatus '  "check --format json --emit definitions --max-nodes 50 b.ozen") printf "%s\n" "$@"; printf "def A at prelude.ozen:12:1-12:5\ndef B at prelude.ozen:22:1-22:5\n"; exit 1 ;;' \
  'def A at prelude.ozen:12:1-12:5\ndef B at prelude.ozen:22:1-22:5\n'
compare "$work/mkstatus.out" --changed "$work/mask" "$work/mkbase" "$work/mkstatus" g s
ok mask-status has_line "$work/mkstatus.out" "differ: g/b.ozen --max-nodes 50 | check.emit-definitions"
ok mask-status-count last_is "$work/mkstatus.out" ' 1 differ, 4 allowed, 0 stale, '
ok mask-status-status status_is "$work/mkstatus.out" 1
# B leaves and the span of every later definition moves: the mask hides the spans, same-diff the removed line.
fake mksdbase 'case "$*" in
  "check --format json --emit definitions "*) printf "def A at prelude.ozen:10:1-10:5\ndef B at prelude.ozen:20:1-20:5\n%s at prelude.ozen:30:1-30:5\n" "$*" ;;
  *) echo "args: $*" ;;
esac'
fake mksdnew 'case "$*" in
  "check --format json --emit definitions "*) printf "def A at prelude.ozen:10:1-10:5\n%s at prelude.ozen:25:1-25:5\n" "$*" ;;
  *) echo "args: $*" ;;
esac'
printf '* | check.emit-definitions | mask prelude\\.ozen:[0-9:-]+: same-diff: B leaves the std\n' > "$work/masksd"
compare "$work/mksd.out" --changed "$work/masksd" "$work/mksdbase" "$work/mksdnew" g s
ok mask-same-diff last_is "$work/mksd.out" ' 0 differ, 5 allowed, 0 stale, [0-9]+\.[0-9]% allowed$'
ok mask-same-diff-status status_is "$work/mksd.out" 0
# A context that prints no definition sees only the spans move: the mask makes it equal, and same-diff neither compares
# it nor takes it as the first run, whether it is g/b.ozen or g/a.ozen, the smallest by context and path.
mask_only_fake() {
  fake "$1" "case \"\$*\" in
  \"$2\") printf '%s at prelude.ozen:$3:1-$3:5\n' \"\$*\" ;;
  \"check --format json --emit definitions \"*) printf '$4%s at prelude.ozen:$3:1-$3:5\n' \"\$*\" ;;
  *) echo \"args: \$*\" ;;
esac"
}
for ctx in "--max-nodes 50 b.ozen" "a.ozen"; do
  name=${ctx##* }
  mask_only_fake "mobase-$name" "check --format json --emit definitions $ctx" 30 \
    'def A at prelude.ozen:10:1-10:5\ndef B at prelude.ozen:20:1-20:5\n'
  mask_only_fake "monew-$name" "check --format json --emit definitions $ctx" 25 'def A at prelude.ozen:10:1-10:5\n'
  compare "$work/mo-$name.out" --changed "$work/masksd" "$work/mobase-$name" "$work/monew-$name" g s
done
ok mask-same-diff-mask-only last_is "$work/mo-b.ozen.out" ' 0 differ, 5 allowed, 0 stale, [0-9]+\.[0-9]% allowed$'
ok mask-same-diff-mask-only-status status_is "$work/mo-b.ozen.out" 0
ok mask-same-diff-mask-only-first last_is "$work/mo-a.ozen.out" ' 0 differ, 5 allowed, 0 stale, [0-9]+\.[0-9]% allowed$'
ok mask-same-diff-mask-only-first-status status_is "$work/mo-a.ozen.out" 0
printf '* | check | mask .*: anything\n* | debug.ir | mask ;\\s+lid=none: the lid after any space\n' > "$work/maskbad"
compare "$work/maskbad.out" --changed "$work/maskbad" "$work/exref" "$work/expass" g s
mask_bad_pattern() {
  has_line "$work/maskbad.out" "changed: line 1: the regular expression '.*' matches the empty text" &&
    has_line "$work/maskbad.out" "changed: line 2: the regular expression ';\\\\s+lid=none' may match a line break"
}
ok mask-bad-pattern mask_bad_pattern
ok mask-bad-pattern-status status_is "$work/maskbad.out" 1

# The summary ends with the share of the runs allowed, to one decimal.
share_line() {
  local m p
  m=$(sed -n 's/^compare: [0-9]* contexts, \([0-9]*\) runs, 0 differ, 1 allowed, 0 stale, .*/\1/p' "$work/allowed.out")
  [ -n "$m" ] || return 1
  p=$(python3 -c "print(f'{100 / $m:.1f}')")
  has_line "$work/allowed.out" "compare: $(cut -d' ' -f2 <<< "$(tail -n 1 "$work/allowed.out")") contexts, $m runs, 0 differ, 1 allowed, 0 stale, $p% allowed"
}
ok share-line share_line
mkdir -p "$work/in/one"
printf 'recipe x {}\n' > "$work/in/one/x.ozen"
fake third 'case "$*" in
  "debug ast x.ozen"|"debug ast --no-spans x.ozen") echo other ;;
  *x.ozen) echo "args: $*" ;;
  *) echo other ;;
esac'
printf '<global> | * | every global run\none/x.ozen | debug.ast | the tree\none/x.ozen | debug.ast.no-spans | the tree\n' \
  > "$work/thirdchanged"
compare "$work/third.out" --changed "$work/thirdchanged" "$work/ref" "$work/third" one
ok share-rounding last_is "$work/third.out" '^compare: 2 contexts, 61 runs, 0 differ, 21 allowed, 0 stale, 34\.4% allowed$'

fake estoff 'case "$*" in
  "check --record --estimates off --max-nodes 50 b.ozen"|"build --estimates off --max-nodes 50 b.ozen") echo other ;;
  *) echo "args: $*" ;; esac'
compare "$work/estoff.out" "$work/ref" "$work/estoff" g s
estimates_off_paths() {
  has_line "$work/estoff.out" "differ: g/b.ozen --max-nodes 50 | check.record.estimates-off" &&
    has_line "$work/estoff.out" "differ: g/b.ozen --max-nodes 50 | build.estimates-off" &&
    last_is "$work/estoff.out" ' 2 differ, '
}
ok estimates-off-paths estimates_off_paths
fake bundleoff 'case "$*" in "bundle --estimates off") echo other ;; *) echo "args: $*" ;; esac'
compare "$work/bundleoff.out" "$work/ref" "$work/bundleoff" g s
bundle_estimates_off() {
  has_line "$work/bundleoff.out" "differ: s/pkg | bundle.estimates-off" && last_is "$work/bundleoff.out" ' 1 differ, '
}
ok bundle-estimates-off bundle_estimates_off

repo=$work/repo
mkdir -p "$repo" "$work/clean" "$work/bin"
git -C "$root" archive HEAD core cli stdlib estimates VERSION | tar -x -C "$repo"
git -C "$repo" init -q
git -C "$repo" add -A
git -C "$repo" -c user.name=test -c user.email=test@example.invalid commit -q -m snapshot
git -C "$repo" archive HEAD stdlib estimates | tar -x -C "$work/clean"
committed=$(head -n 1 "$repo/VERSION")
echo 9.9.9 > "$repo/VERSION"
first=$(cd "$repo/stdlib" && find . -name '*.ozen' | LC_ALL=C sort | head -n 1)
echo '// changed in the working tree' >> "$repo/stdlib/$first"
printf '#!/bin/sh\nprintf "%%s\\n" "$*" >> %s/cc.log\nexec gcc "$@"\n' "$work" > "$work/cc-log"
chmod +x "$work/cc-log"
(cd "$repo" && CC="$work/cc-log" bash "$here/build-plain.sh" HEAD "$work/b1") > "$work/b1.out" 2>&1
(cd "$repo" && bash "$here/build-plain.sh" HEAD "$work/b2") > "$work/b2.out" 2>&1
ok build-from-rev test "$("$work/b1/ozen" --version 2>/dev/null)" = "ozen $committed"
embedded() {
  "$work/b1/ozen" debug embedded-std 2>/dev/null | cmp -s - <(bash "$here/concat-std.sh" "$work/clean/stdlib") &&
    "$work/b1/ozen" debug embedded-estimates 2>/dev/null | cmp -s - <(bash "$here/concat-std.sh" "$work/clean/estimates")
}
ok embedded-std embedded
flags_from_cmake() {
  local f n=0
  local flags=(-O3 -DNDEBUG)
  local std
  std=$(sed -n 's/^set(CMAKE_C_STANDARD \([0-9]*\))$/\1/p' "$repo/core/CMakeLists.txt")
  read -r -a more <<< "$(sed -n 's/^add_compile_options(\(.*\))$/\1/p' "$repo/core/CMakeLists.txt" | head -n 1)"
  flags+=("${more[@]}")
  [ ${#more[@]} -ge 5 ] || return 1
  while IFS= read -r line; do
    case " $line " in *" -c "*) ;; *) continue ;; esac
    n=$((n + 1))
    case " $line " in *" -std=c$std "* | *" -std=c2x "*) ;; *) echo "missing -std=c$std: $line" >&2; return 1 ;; esac
    for f in "${flags[@]}"; do
      case " $line " in *" $f "*) ;; *) echo "missing $f: $line" >&2; return 1 ;; esac
    done
  done < "$work/cc.log"
  [ "$n" -ge 10 ]
}
ok flags-from-cmake flags_from_cmake
ok build-twice cmp -s "$work/b1/ozen" "$work/b2/ozen"
printf '#!/bin/sh\necho clang >> %s/clang.log\nout=\nwhile [ $# -gt 0 ]; do [ "$1" = -o ] && out=$2; shift; done\nprintf "#!/bin/sh\\n" > "$out"\nchmod +x "$out"\n' "$work" > "$work/bin/clang"
chmod +x "$work/bin/clang"
(cd "$repo" && PATH="$work/bin:$PATH" CC=clang bash "$here/build-plain.sh" HEAD "$work/b3") > "$work/b3.out" 2>&1
cc_clang() {
  local want
  want=$(( $(git -C "$repo" ls-files 'core/src/*.c' | wc -l) + 2 ))
  [ -s "$work/clang.log" ] && [ -x "$work/b3/ozen" ] && [ "$(ls "$work"/b3/obj/core/*.o | wc -l)" -eq "$want" ]
}
ok cc-clang cc_clang
printf '#!/bin/sh\ncase " $* " in *" -std=c23 "*) echo "unrecognized option -std=c23" >&2; exit 1 ;; esac\nprintf "%%s\\n" "$*" >> %s/c2x.log\nexec gcc "$@"\n' "$work" > "$work/cc-c2x"
chmod +x "$work/cc-c2x"
(cd "$repo" && CC="$work/cc-c2x" bash "$here/build-plain.sh" HEAD "$work/b4") > "$work/b4.out" 2>&1
std_c2x() {
  [ -x "$work/b4/ozen" ] && grep -q -- ' -c ' "$work/c2x.log" && ! grep -- ' -c ' "$work/c2x.log" | grep -qv -- '-std=c2x'
}
ok std-c2x std_c2x
cp -r "$work/clean/estimates" "$work/est"
echo '// another package in a folder' >> "$work/est/package.ozen"
(cd "$repo" && bash "$here/build-plain.sh" --estimates "$work/est" HEAD "$work/b5") > "$work/b5.out" 2>&1
estimates_dir() {
  "$work/b5/ozen" debug embedded-estimates 2>/dev/null | cmp -s - <(bash "$here/concat-std.sh" "$work/est") &&
    ! "$work/b5/ozen" debug embedded-estimates 2>/dev/null | cmp -s - <(bash "$here/concat-std.sh" "$work/clean/estimates") &&
    "$work/b5/ozen" debug embedded-std 2>/dev/null | cmp -s - <(bash "$here/concat-std.sh" "$work/clean/stdlib")
}
ok estimates-dir estimates_dir
mkdir -p "$work/old/g" "$work/old/s"
cp -R "$work/in/s/." "$work/old/s/"
printf '// args: check --format json --kitchen home\n// args: debug ir\nrecipe OLD {}\n' > "$work/old/g/a.ozen"
printf '// args: check --max-nodes 50\nrecipe b {}\n' > "$work/old/g/b.ozen"
sed -i 's/recipe a {}/recipe NEW {}/' "$work/in/g/a.ozen"
fake reads-old 'f=${@: -1}; if [ $# -gt 0 ] && [ -f "$f" ]; then grep -q NEW "$f" && echo unreadable || sed s/OLD/NEW/ "$f"; else echo "args: $*"; fi'
fake reads-new 'f=${@: -1}; if [ $# -gt 0 ] && [ -f "$f" ]; then cat "$f"; else echo "args: $*"; fi'
compare "$work/base-off.out" "$work/reads-old" "$work/reads-new" g s
ok base-inputs-needed last_is "$work/base-off.out" ' [1-9][0-9]* differ, '
compare "$work/base-on.out" --base-inputs "$work/old" "$work/reads-old" "$work/reads-new" g s
ok base-inputs-pair last_is "$work/base-on.out" '^compare: [1-9][0-9]* contexts, [1-9][0-9]* runs, 0 differ, 0 allowed, 0 stale, [0-9]+\.[0-9]% allowed$'
ok base-inputs-pair-status status_is "$work/base-on.out" 0
printf 'recipe c {}\n' > "$work/in/g/c.ozen"
compare "$work/base-new-only.out" --base-inputs "$work/old" "$work/reads-old" "$work/reads-new" g s
ok base-inputs-new-only last_is "$work/base-new-only.out" ' 0 differ, '
rm "$work/in/g/c.ozen"
printf 'recipe gone {}\n' > "$work/old/g/gone.ozen"
compare "$work/base-removed.out" --base-inputs "$work/old" "$work/reads-old" "$work/reads-new" g s
ok base-inputs-removed has_line "$work/base-removed.out" "removed: g/gone.ozen"
ok base-inputs-removed-status status_is "$work/base-removed.out" 1
printf 'g/gone.ozen | * | the input moved\n' > "$work/gone.txt"
compare "$work/base-removed-ok.out" --base-inputs "$work/old" --changed "$work/gone.txt" "$work/reads-old" "$work/reads-new" g s
ok base-inputs-removed-listed status_is "$work/base-removed-ok.out" 0
rm "$work/old/g/gone.ozen"
sed -i 's/recipe NEW {}/recipe a {}/' "$work/in/g/a.ozen"

(cd "$repo" && bash "$here/build-plain.sh" --estimates "$work/no-such-folder" HEAD "$work/b6") > "$work/b6.out" 2>&1
ok estimates-dir-missing test $? -eq 2

echo "test-compare-outputs: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
