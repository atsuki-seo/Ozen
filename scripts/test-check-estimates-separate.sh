#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0

fresh() {
  rm -rf "$work/repo"
  mkdir -p "$work/repo/core/src" "$work/repo/cli/src"
  git -C "$work/repo" init -q
  printf 'static int warm(void) { return 0; }\nint other(void) { return 1; }\n' > "$work/repo/core/src/a.c"
  printf 'int hardness = 2;\n' > "$work/repo/core/src/estimate.c"
  printf 'int main(void) { return 0; }\n' > "$work/repo/cli/src/main.c"
  mkdir -p "$work/repo/scripts"
  printf 'core/src/a.c\tcheck\ncore/src/estimate.c\tanalysis\ncore/src/estimate_req.h\tcheck\ncli/src/main.c\tentry\n' > "$work/repo/scripts/layers.txt"
  args=()
}

# expect NAME STATUS LAST-LINE [STDERR-TEXT]; the command gets the words of "args".
expect() {
  local name=$1 want_status=$2 want=$3 want_err=${4:-} got status
  cases=$((cases + 1))
  git -C "$work/repo" add -A
  got=$(cd "$work/repo" && python3 -B "$here/check-estimates-separate.py" "${args[@]}" 2> "$work/err")
  status=$?
  if [ "$(tail -n 1 <<< "$got")" != "$want" ] || [ "$status" -ne "$want_status" ] ||
     { [ -n "$want_err" ] && ! grep -qF -- "$want_err" "$work/err"; }; then
    echo "FAIL $name: got '$(tail -n 1 <<< "$got")' ($status), want '$want' ($want_status); stderr: $(tr '\n' ' ' < "$work/err")" >&2
    failed=$((failed + 1))
  fi
}

fresh
expect clean 0 "separate: 2 files, 0 found"

fresh
printf 'int nominalCutSize;\n' > "$work/repo/core/src/sema.c"
expect found 1 "separate: 3 files, 1 found" "found: core/src/sema.c: int nominalCutSize;"

fresh
printf 'static int heating(void) { return 0; }\n' >> "$work/repo/core/src/a.c"
printf 'static int heating(void) { return 0; }\n' >> "$work/repo/core/src/a.c"
expect found-twice 1 "separate: 2 files, 2 found" "found: core/src/a.c: static int heating(void) { return 0; }"

fresh
printf 'int Hardness;\n' >> "$work/repo/cli/src/main.c"
expect found-cli 1 "separate: 2 files, 1 found" "found: cli/src/main.c: int Hardness;"

fresh
printf 'int Hardness;\n' >> "$work/repo/cli/src/main.c"
printf 'cli/src/main.c\tint Hardness;\tC2\tan old exception\n' > "$work/repo/old-exceptions.txt"
expect stray-file 1 "separate: 2 files, 1 found" "found: cli/src/main.c: int Hardness;"

fresh
printf 'int Hardness;\n' >> "$work/repo/cli/src/main.c"
printf 'cli/src/main.c\tint Hardness;\tC2\tan old exception\n' > "$work/repo/old-exceptions.txt"
args=(old-exceptions.txt)
expect no-file 2 "" "usage: "

fresh
rm "$work/repo/core/src/a.c" "$work/repo/cli/src/main.c"
expect empty-input 1 "separate: 0 files, 0 found"

fresh
printf 'int HEATING_LIMIT;\n' >> "$work/repo/cli/src/main.c"
expect upper-case-word 1 "separate: 2 files, 1 found" "found: cli/src/main.c: int HEATING_LIMIT;"

fresh
printf 'case FIELD_HEATING: break;\n' >> "$work/repo/cli/src/main.c"
expect underscore-word 1 "separate: 2 files, 1 found" "found: cli/src/main.c: case FIELD_HEATING: break;"

fresh
printf 'int preheating, hardnessless, heating2;\n' >> "$work/repo/cli/src/main.c"
expect inside-word 0 "separate: 2 files, 0 found"

fresh
printf 'int heating;\n' > "$work/repo/core/src/estimate_stage.c"
printf 'OZNI_FIELD("ingredient.heating", "at", QUANTITY, "Length", "")\n' > "$work/repo/core/src/estimate_fields.def"
printf 'core/src/estimate_stage.c\tanalysis\ncore/src/estimate_fields.def\tanalysis\n' >> "$work/repo/scripts/layers.txt"
expect estimate-files-skipped 0 "separate: 2 files, 0 found"

fresh
printf 'OZNI_REMOVED(HEATING_CALL, CALL, "expression", "heating()", "until:")\n' > "$work/repo/core/src/removed.def"
expect removed-def-skipped 0 "separate: 2 files, 0 found"

fresh
printf 'OZNI_REMOVED(HEATING_CALL, CALL, "expression", "heating()", "until:")\n' > "$work/repo/cli/src/removed.def"
printf 'OZNI_REMOVED(PROPS_HARDNESS, FIELD, "x", "props.hardness", "estimates")\n' > "$work/repo/core/src/gone.def"
expect removed-def-only 1 "separate: 4 files, 2 found" "found: cli/src/removed.def: "

fresh
printf 'int heating_need(void);\n' > "$work/repo/core/src/estimate_req.h"
expect req-header 1 "separate: 3 files, 1 found" "found: core/src/estimate_req.h"

echo "test-check-estimates-separate: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
