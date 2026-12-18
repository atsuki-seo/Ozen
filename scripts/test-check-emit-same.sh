#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0

mkdir -p "$work/g/a" "$work/empty"
printf '// args: check --kitchen home\nrecipe a {}\n' > "$work/g/a/a.ozen"
printf 'OZNI_EMIT(ir, 1, "ir")\nOZNI_EMIT(schedule, 2, "schedules")\n' > "$work/emit.def"

# fake NAME BODY: an ozen that prints one diagnostic in the format asked; BODY may change it by the arguments ($*)
fake() {
  cat > "$work/$1" <<EOF
#!/bin/bash
code=TYP001; sev=error; line=1
$2
fmt=text
args=("\$@")
for ((i = 0; i < \${#args[@]}; i++)); do [ "\${args[i]}" = --format ] && fmt=\${args[i+1]}; done
if [ -n "\${refuse:-}" ] && [ "\$1" = check ]; then
  for a in "\$@"; do
    [ "\$a" = --emit ] && [ "\$fmt" != json ] && { echo "cli: --emit applies to check --format json only" >&2; exit 2; }
    [ "\$a" = --fixes ] && [ "\$fmt" != text ] && { echo "cli: --fixes applies to text output only" >&2; exit 2; }
  done
fi
if [ "\$1" = build ]; then
  mkdir -p out/a
  printf '{"entry":"a","outcome":{"status":"error"},"diagnostics":[{"code":"%s","severity":"%s","span":{"start":{"line":%s,"column":1},"end":{"line":%s,"column":2}}}]}\n' "\$code" "\$sev" "\$line" "\$line" > out/a/diagnostics.json
  exit 1
fi
case \$fmt in
  text) printf '%s %s dimension a.ozen:%s:1-%s:2 args=[]: dimension\nresult error errors=1 warnings=0 infos=0\n' "\$sev" "\$code" "\$line" "\$line" ;;
  json) printf '{"outcome":{"status":"error"},"diagnostics":[{"code":"%s","severity":"%s","span":{"start":{"line":%s,"column":1},"end":{"line":%s,"column":2}}}]}\n' "\$code" "\$sev" "\$line" "\$line" ;;
  sarif) printf '{"runs":[{"results":[{"ruleId":"%s","level":"%s","locations":[{"physicalLocation":{"region":{"startLine":%s,"startColumn":1,"endLine":%s,"endColumn":2}}}]}]}]}\n' "\$code" "\$sev" "\$line" "\$line" ;;
esac
exit 1
EOF
  chmod +x "$work/$1"
}

# expect NAME STATUS LAST-LINE-REGEX PROGRAM DIR [ARG...] [-- OUTPUT-TEXT]
expect() {
  local name=$1 want_status=$2 want=$3 prog=$4 dir=$5 text=${6:-} status
  cases=$((cases + 1))
  python3 -B "$here/check-emit-same.py" --emit-def "$work/emit.def" --known ir,schedule "$work/$prog" "$work/$dir" > "$work/out" 2>&1
  status=$?
  if [ "$status" -ne "$want_status" ] || ! tail -n 1 "$work/out" | grep -qE -- "$want" ||
     { [ -n "$text" ] && ! grep -qF -- "$text" "$work/out"; }; then
    echo "FAIL $name: status $status, output: $(tr '\n' '|' < "$work/out" | cut -c1-400)" >&2
    failed=$((failed + 1))
  fi
}

fake same ''
expect same 0 '^emit-same: 1 contexts, 8 runs, 0 differ$' same g

fake emitdiff 'case " $* " in *" --emit schedule "*) code=SCH005 ;; esac'
expect emit-differs 1 ' [1-9][0-9]* differ$' emitdiff g "differs from the run with no --emit"

fake formatdiff 'case " $* " in *" --format json "*) line=2 ;; esac'
expect format-differs 1 ' [1-9][0-9]* differ$' formatdiff g "text and json differ"

fake builddiff '[ "$1" = build ] && sev=warning'
expect build-differs 1 ' 1 differ$' builddiff g "entry a differs from check --entry a"

mkdir -p "$work/entry/a"
printf '// args: check --entry a\nrecipe a {}\n' > "$work/entry/a/a.ozen"
fake entryonce 'n=0; for w in "$@"; do [ "$w" = --entry ] && n=$((n + 1)); done
[ "$n" -gt 1 ] && { echo "cli: --entry given twice" >&2; exit 2; }'
expect entry-given-once 0 '^emit-same: 1 contexts, 8 runs, 0 differ$' entryonce entry

mkdir -p "$work/fixes/a"
printf '// args: check --fixes --kitchen home\nrecipe a {}\n' > "$work/fixes/a/a.ozen"
fake refusing 'refuse=1'
expect unread-dropped 0 '^emit-same: 1 contexts, 8 runs, 0 differ$' refusing fixes

printf 'OZNI_EMIT(steps, 4, "steps")\n' >> "$work/emit.def"
expect emit-kind-unlisted 1 ' [1-9][0-9]* differ$' same g "emit kind steps of"
printf 'OZNI_EMIT(ir, 1, "ir")\nOZNI_EMIT(schedule, 2, "schedules")\n' > "$work/emit.def"

expect empty-input 1 '^emit-same: 0 contexts, 0 runs, 0 differ$' same empty

echo "test-check-emit-same: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
