#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0
r=$work/repo

fresh() {
  rm -rf "$r"
  mkdir -p "$r/core/src" "$r/core/include" "$r/cli/src" "$r/scripts"
  git -C "$r" init -q
  printf 'int ozni_base(void);\nint ozni_base2(void);\n' > "$r/core/src/base.h"
  printf '#include "base.h"\nint ozni_base(void) { return 1; }\n' > "$r/core/src/base.c"
  printf '#include "base.h"\nint ozni_base2(void) { return ozni_base(); }\n' > "$r/core/src/base2.c"
  printf 'OZNI_DIAG(ASM010, ASM, estimatedDuration, INFO)\nOZNI_DIAG(TYP023, TYP, untilTarget, ERROR)\nOZNI_DIAG(EST001, EST, noData, INFO)\n' \
    > "$r/core/src/diag_codes.def"
  printf 'OZNI_DIAG_LAYER(ASM, CHECK)\nOZNI_DIAG_LAYER(TYP, CHECK)\nOZNI_DIAG_LAYER(EST, ANALYSIS)\nOZNI_DIAG_CODE_LAYER(ASM010, ANALYSIS)\n' \
    > "$r/core/src/diag_layers.def"
  cat > "$r/core/src/chk.c" <<'EOF'
#include "base.h"
int ozni_chk(void) { return ozni_base() + OZNI_D_TYP_untilTarget; }
EOF
  cat > "$r/core/src/est.c" <<'EOF'
#include "base.h"
int ozni_est(void) { return ozni_chk() + OZNI_D_EST_noData + OZNI_D_ASM_estimatedDuration; }
EOF
  printf 'int ozni_out(void);\n' > "$r/core/src/out.h"
  cat > "$r/core/src/out.c" <<'EOF'
#include "out.h"
static bool printing(const sema *s) { return s->out != nullptr; }
static bool ir_on(const sema *s) { return s->ir != nullptr; }
int ozni_out(void) {
  const sema *s = ozni_sema();
  return printing(s) + ir_on(s) + (s->c->steps_json != nullptr) + (s->c->record_json != nullptr) + s->schedule + ozni_est() + OZNI_D_COUNT;
}
EOF
  printf 'int recipe_run(void);\n' > "$r/core/include/ozen.h"
  printf '#include "agents_template.h"\nint main(void) { return ozni_out() + ozni_std_file_count; }\n' > "$r/cli/src/main.c"
  printf 'core/src/base.h\tbase\ncore/src/base.c\tbase\ncore/src/base2.c\tbase\ncore/src/diag_codes.def\tbase\ncore/src/diag_layers.def\tbase\ncore/src/chk.c\tcheck\ncore/src/est.c\tanalysis\ncore/src/out.h\toutput\ncore/src/out.c\toutput\ncore/include/ozen.h\tentry\ncli/src/main.c\tentry\ngen:std_embedded\tcheck\ngen:estimates_embedded\tcheck\ngen:agents_template\tentry\n' \
    > "$r/scripts/layers.txt"
  printf '# RULE<TAB>FILE<TAB>NAME<TAB>PLAN<TAB>REASON\n' > "$r/scripts/layer-exceptions.txt"
  printf '# NAME<TAB>CALLS<TAB>REASON\n' > "$r/scripts/deciders.txt"
}

# expect NAME STATUS LAST-LINE-REGEX [OUTPUT-TEXT]
expect() {
  local name=$1 want_status=$2 want=$3 want_text=${4:-} status
  cases=$((cases + 1))
  git -C "$r" add -A
  (cd "$r" && python3 -B "$here/check-layers.py") > "$work/out" 2>&1
  status=$?
  if ! tail -n 1 "$work/out" | grep -qE -- "$want" || [ "$status" -ne "$want_status" ] ||
     { [ -n "$want_text" ] && ! grep -qF -- "$want_text" "$work/out"; }; then
    echo "FAIL $name: status $status, output: $(tr '\n' '|' < "$work/out")" >&2
    failed=$((failed + 1))
  fi
}
pass_line='^layers: 11 files, [1-9][0-9]* edges, 0 findings, 0 excepted, 0 stale, 0 malformed$'

fresh
expect edge-left 0 "$pass_line"
expect ask-in-output-ok 0 "$pass_line"

fresh
printf 'int ozni_base3(void) { return ozni_base2() + ozni_base(); }\n' > "$r/core/src/base3.c"
printf 'core/src/base3.c\tbase\n' >> "$r/scripts/layers.txt"
expect edge-same 0 '^layers: 12 files, [1-9][0-9]* edges, 0 findings, '

fresh
printf 'int ozni_chk2(void) { return ozni_out(); }\n' >> "$r/core/src/chk.c"
expect edge-right 1 ' 1 findings, ' "dir	core/src/chk.c	ozni_out	"

fresh
printf 'int ozni_chk2(void) { return ozni_out(); }\n' >> "$r/core/src/chk.c"
printf 'dir\tcore/src/chk.c\tozni_out\tP6\tthe call moves with the split\n' >> "$r/scripts/layer-exceptions.txt"
expect exception-used 0 ' 0 findings, 1 excepted, 0 stale, 0 malformed$'

fresh
printf 'static inline int ozni_twice(void) { return 2 * ozni_chk(); }\n' >> "$r/core/src/base.h"
expect inline-in-header-right 1 ' 1 findings, ' "dir	core/src/base.h	ozni_chk	"

fresh
printf '#define OZNI_CALL_OUT() \\\n  ozni_out()\n' >> "$r/core/src/base.h"
expect macro-body-right 1 ' 1 findings, ' "dir	core/src/base.h	ozni_out	"

fresh
printf 'int ozni_out(void);\nint ozni_est(void);\n' >> "$r/core/src/base.h"
printf 'int ozni_out(void);\n' >> "$r/core/src/chk.c"
expect declaration-only 0 "$pass_line"

fresh
printf '#include "out.h"\n' >> "$r/core/src/chk.c"
expect include-right 1 ' 1 findings, ' "dir	core/src/chk.c	out.h	"

fresh
printf 'OZNI_EMIT(ir, 1)\n' > "$r/core/src/emit.def"
printf 'core/src/emit.def\toutput\n' >> "$r/scripts/layers.txt"
printf '#define OZNI_EMIT(n, b) b,\nstatic const int bits[] = {\n#include "emit.def"\n};\n' >> "$r/core/src/chk.c"
expect include-def-right 1 '^layers: 12 files, [1-9][0-9]* edges, 1 findings, ' "dir	core/src/chk.c	emit.def	"

fresh
printf 'int ozni_out2(void) { return OZNI_D_TYP_untilTarget; }\n' >> "$r/core/src/out.c"
expect diag-in-output 1 ' 1 findings, ' "diag	core/src/out.c	OZNI_D_TYP_untilTarget	"
fresh
expect diag-count-ok 0 "$pass_line"

fresh
printf 'static int walk(const sema *s) {\n  return s->out != nullptr;\n}\n' >> "$r/core/src/chk.c"
expect ask-in-check 1 ' 1 findings, ' "ask	core/src/chk.c	walk	"

fresh
printf 'static int plan(const sema *s) {\n  return s->schedule ? 1 : 0;\n}\n' >> "$r/core/src/chk.c"
expect ask-other-name 1 ' 1 findings, ' "ask	core/src/chk.c	plan	"

fresh
sed -i 's/ + s->schedule//' "$r/core/src/out.c"
expect ask-field-missing 1 '' "ask: fields is found nowhere"

fresh
sed -i 's/ + (s->c->record_json != nullptr)//' "$r/core/src/out.c"
expect ask-name-missing 1 '' "ask: record_json is found nowhere"

fresh
printf 'int ozni_est2(void) { return OZNI_D_TYP_untilTarget; }\n' >> "$r/core/src/est.c"
expect est-other-code 1 ' 1 findings, ' "est	core/src/est.c	OZNI_D_TYP_untilTarget	"
fresh
expect est-own-code 0 "$pass_line"

fresh
printf 'int ozni_chk3(void) { return OZNI_D_EST_noData; }\n' >> "$r/core/src/chk.c"
expect own-est-outside 1 ' 1 findings, ' "own	core/src/chk.c	OZNI_D_EST_noData	"
fresh
printf 'int ozni_chk3(void) { return OZNI_D_ASM_estimatedDuration; }\n' >> "$r/core/src/chk.c"
expect own-code-outside 1 ' 1 findings, ' "own	core/src/chk.c	OZNI_D_ASM_estimatedDuration	"
fresh
printf 'int ozni_est3(void) { return OZNI_D_EST_noData; }\n' >> "$r/core/src/est.c"
expect own-est-inside 0 "$pass_line"

fresh
printf 'int ozni_new(void) { return 0; }\n' > "$r/core/src/new.c"
expect file-not-listed 1 ' [1-9][0-9]* malformed$' "core/src/new.c: not in scripts/layers.txt"

fresh
printf 'core/src/gone.c\tbase\n' >> "$r/scripts/layers.txt"
expect listed-missing 1 ' [1-9][0-9]* malformed$' "core/src/gone.c: not a tracked file"

fresh
sed -i 's#^core/src/base2.c\tbase$#core/src/base2.c\tmiddle#' "$r/scripts/layers.txt"
expect layer-unknown 1 ' [1-9][0-9]* malformed$' "unknown layer middle"

fresh
printf 'gen:other\tcheck\n' >> "$r/scripts/layers.txt"
expect gen-unknown 1 ' [1-9][0-9]* malformed$' "gen:other"

fresh
printf 'dir\tcore/src/chk.c\tozni_out\tP6\tnothing uses it\n' >> "$r/scripts/layer-exceptions.txt"
expect exception-stale 1 ' 0 findings, 0 excepted, 1 stale, 0 malformed$'

fresh
printf 'dir\tcore/src/chk.c\tozni_out\tP6\n' >> "$r/scripts/layer-exceptions.txt"
expect exception-malformed 1 ' 0 stale, 1 malformed$'

fresh
printf 'dir\tcore/src/chk.c\tozni_out\tC\tthe plan of the estimates\n' >> "$r/scripts/layer-exceptions.txt"
expect exception-plan-c 1 ' 0 stale, 1 malformed$'

fresh
printf 'dir\tcore/src/chk.c\tozni_out\tP6\t \n' >> "$r/scripts/layer-exceptions.txt"
expect exception-no-reason 1 ' 0 stale, 1 malformed$'

fresh
printf 'int ozni_chk2(void) { return ozni_out(); }\n' >> "$r/core/src/chk.c"
printf 'dir\tcore/src/chk.c\tozni_out\tB\tthe plan of the moves has ended\n' >> "$r/scripts/layer-exceptions.txt"
expect plan-b-malformed 1 ' 1 malformed$'

fresh
printf 'int ozni_chk2(void) { return ozni_out(); }\n' >> "$r/core/src/chk.c"
printf 'dir\tcore/src/chk.c\tozni_out\tC1\tthe plan of the rest of the boundary has ended\n' >> "$r/scripts/layer-exceptions.txt"
expect plan-c1-malformed 1 ' 1 malformed$'

fresh
printf 'int ozni_chk2(void) { return ozni_out(); }\n' >> "$r/core/src/chk.c"
printf 'dir\tcore/src/chk.c\tozni_out\tP2\tthe plan of the states and effects has ended\n' >> "$r/scripts/layer-exceptions.txt"
expect plan-p2-refused 1 ' 1 malformed$'

fresh
printf 'int ozni_chk2(void) { return ozni_out(); }\n' >> "$r/core/src/chk.c"
printf 'dir\tcore/src/chk.c\tozni_out\tP3\tthe plan of the ledger moved its site\n' >> "$r/scripts/layer-exceptions.txt"
expect plan-p3-refused 1 ' 1 malformed$'

fresh
printf 'int ozni_chk2(void) { return ozni_out(); }\n' >> "$r/core/src/chk.c"
printf 'dir\tcore/src/chk.c\tozni_out\tP4\tthe plan of the dish type has ended\n' >> "$r/scripts/layer-exceptions.txt"
expect plan-p4-refused 1 ' 1 malformed$'

fresh
printf 'int ozni_chk2(void) { return ozni_out(); }\n' >> "$r/core/src/chk.c"
printf 'dir\tcore/src/chk.c\tozni_out\tP5\tthe plan of the models of the estimates has ended\n' >> "$r/scripts/layer-exceptions.txt"
expect plan-p5-refused 1 ' 1 malformed$'

fresh
printf 'core/src/base.c\tbase\n' >> "$r/scripts/layers.txt"
expect layers-duplicate 1 ' [1-9][0-9]* malformed$' "core/src/base.c: listed twice"

fresh
printf 'core/src/base.c\tcheck\n' >> "$r/scripts/layers.txt"
expect layers-duplicate-other-layer 1 ' [1-9][0-9]* malformed$' "core/src/base.c: listed twice"

fresh
printf 'OZNI_DIAG(SCH001, SCH, staleWait, ERROR)\n' >> "$r/core/src/diag_codes.def"
printf 'OZNI_DIAG_LAYER(SCH, SCHEDULE)\n' >> "$r/core/src/diag_layers.def"
printf 'int ozni_chk4(void) { return OZNI_D_SCH_staleWait; }\n' >> "$r/core/src/chk.c"
expect diag-outside-layer 1 ' 1 findings, ' "at	core/src/chk.c	OZNI_D_SCH_staleWait	"

fresh
printf 'OZNI_DIAG(SCH001, SCH, staleWait, ERROR)\n' >> "$r/core/src/diag_codes.def"
printf 'OZNI_DIAG_LAYER(SCH, SCHEDULE)\n' >> "$r/core/src/diag_layers.def"
printf 'int ozni_chk4(void) { return OZNI_D_SCH_staleWait; }\n' >> "$r/core/src/chk.c"
printf 'at\tcore/src/chk.c\tOZNI_D_SCH_staleWait\tP6\tplan 6 moves the check of the schedule\n' >> "$r/scripts/layer-exceptions.txt"
expect exception-plan-p3 0 ' 0 findings, 1 excepted, 0 stale, 0 malformed$'

fresh
cp "$here/../core/src/diag_codes.def" "$here/../core/src/diag_layers.def" "$r/core/src/"
printf 'int ozni_sch(void) { return OZNI_D_ASM_provisionalValue; }\n' > "$r/core/src/sch.c"
printf 'core/src/sch.c\tschedule\n' >> "$r/scripts/layers.txt"
expect code-layer-asm007 0 '^layers: 12 files, [1-9][0-9]* edges, 0 findings, 0 excepted, 0 stale, 0 malformed$'

fresh
cp "$here/../core/src/diag_codes.def" "$here/../core/src/diag_layers.def" "$r/core/src/"
printf 'int ozni_chk5(void) { return OZNI_D_SCH_kitchenDependent; }\n' >> "$r/core/src/chk.c"
expect code-layer-sch002 0 "$pass_line"

fresh
cp "$here/../core/src/diag_codes.def" "$here/../core/src/diag_layers.def" "$r/core/src/"
printf 'int ozni_chk6(void) { return OZNI_D_SCH_vesselOverflow; }\n' >> "$r/core/src/chk.c"
expect code-layer-sch001 0 "$pass_line"

fresh
printf 'int ozni_out3(int id) { return ozni_diag_add(id); }\n' >> "$r/core/src/out.c"
expect layers-limit-variable-diag 1 ' 1 findings, ' "diag	core/src/out.c	ozni_diag_add	"

fresh
printf 'ozni_chk\t1\tthe one decision of the fixture\n' >> "$r/scripts/deciders.txt"
expect decider-ok 0 "$pass_line"
printf 'int ozni_out5(void) { return ozni_chk(); }\n' >> "$r/core/src/est.c"
expect cut-size-callers 1 ' 1 findings, ' "calls	ozni_chk	"

fresh
printf 'ozni_gone\t1\tnothing defines it\n' >> "$r/scripts/deciders.txt"
expect decider-missing 1 ' 1 findings, ' "calls	ozni_gone	"

fresh
rm -rf "$r/core" "$r/cli"
printf 'gen:std_embedded\tcheck\ngen:estimates_embedded\tcheck\ngen:agents_template\tentry\n' > "$r/scripts/layers.txt"
expect empty-input 1 '^layers: 0 files, '

fresh
for f in base.c base2.c chk.c est.c; do printf 'int ozni_%s_alone(void) { return 0; }\n' "${f%.c}" > "$r/core/src/$f"; done
sed -i -e '/#include/d' -e 's/ + ozni_est()//' "$r/core/src/out.c"
printf 'int main(void) { return 0; }\n' > "$r/cli/src/main.c"
printf '' > "$r/core/src/base.h"
printf '' > "$r/core/src/out.h"
expect no-edges 1 '^layers: 11 files, 0 edges, 0 findings, 0 excepted, 0 stale, 0 malformed$'

echo "test-check-layers: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
