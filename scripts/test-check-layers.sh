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
static int judging(const sema *s) { return s->c->est.on + (s->asks.step_records != nullptr); }
int ozni_out(void) {
  const sema *s = ozni_sema();
  return printing(s) + ir_on(s) + (s->c->steps_json != nullptr) + (s->c->record_json != nullptr) + s->schedule + ozni_est() + OZNI_D_COUNT;
}
EOF
  cat > "$r/core/src/sema_int.h" <<'EOF'
typedef struct sema_eval {
  int values;
  int portions;
} sema_eval;
typedef struct sema_units {
  int dims;
} sema_units;
typedef struct sema_config {
  int level;
} sema_config;
typedef struct sema_ir {
  int ir_count;
} sema_ir;
typedef struct sema_requests {
  int *unstated_times;
} sema_requests;
struct sema_sched;
struct sema_outputs;
typedef struct sema {
  int *pr;
  int *c;
  sema_eval eval;
  sema_units unitset;
  sema_config config;
  sema_ir irb;
  sema_requests asks;
  struct sema_sched *sched;
  struct sema_outputs *outputs;
} sema;
EOF
  printf 'int recipe_run(void);\n' > "$r/core/include/ozen.h"
  printf '#include "agents_template.h"\nint main(void) { return ozni_out() + ozni_std_file_count; }\n' > "$r/cli/src/main.c"
  printf 'core/src/base.h\tbase\ncore/src/base.c\tbase\ncore/src/base2.c\tbase\ncore/src/diag_codes.def\tbase\ncore/src/diag_layers.def\tbase\ncore/src/chk.c\tcheck\ncore/src/est.c\tanalysis\ncore/src/out.h\toutput\ncore/src/out.c\toutput\ncore/src/sema_int.h\tcheck\ncore/include/ozen.h\tentry\ncli/src/main.c\tentry\ngen:std_embedded\tcheck\ngen:estimates_embedded\tcheck\ngen:agents_template\tentry\n' \
    > "$r/scripts/layers.txt"
  printf 'part:eval\tcheck\npart:unitset\tcheck\npart:config\tcheck\npart:irb\tcheck\npart:asks\tcheck\npart:sched\tschedule\npart:outputs\tdriver\n' \
    >> "$r/scripts/layers.txt"
  printf '# NAME<TAB>CALLS<TAB>REASON\n' > "$r/scripts/deciders.txt"
}

# expect NAME STATUS LAST-LINE-REGEX [OUTPUT-TEXT [ARG...]]
expect() {
  local name=$1 want_status=$2 want=$3 want_text=${4:-} status
  shift $(($# < 4 ? $# : 4))
  cases=$((cases + 1))
  git -C "$r" add -A
  (cd "$r" && python3 -B "$here/check-layers.py" "$@") > "$work/out" 2>&1
  status=$?
  if ! tail -n 1 "$work/out" | grep -qE -- "$want" || [ "$status" -ne "$want_status" ] ||
     { [ -n "$want_text" ] && ! grep -qF -- "$want_text" "$work/out"; }; then
    echo "FAIL $name: status $status, output: $(tr '\n' '|' < "$work/out")" >&2
    failed=$((failed + 1))
  fi
}
pass_line='^layers: 12 files, [1-9][0-9]* edges, 0 findings, 0 malformed$'

fresh
expect edge-left 0 "$pass_line"
expect ask-in-output-ok 0 "$pass_line"

fresh
printf 'int ozni_base3(void) { return ozni_base2() + ozni_base(); }\n' > "$r/core/src/base3.c"
printf 'core/src/base3.c\tbase\n' >> "$r/scripts/layers.txt"
expect edge-same 0 '^layers: 13 files, [1-9][0-9]* edges, 0 findings, '

fresh
printf 'int ozni_chk2(void) { return ozni_out(); }\n' >> "$r/core/src/chk.c"
expect edge-right 1 ' 1 findings, ' "dir	core/src/chk.c	ozni_out	"

fresh
printf 'int ozni_chk2(void) { return ozni_out(); }\n' >> "$r/core/src/chk.c"
printf 'dir\tcore/src/chk.c\tozni_out\tP6\tthe call moves with the split\n' > "$r/scripts/old-exceptions.txt"
expect finding-fails 1 ' 1 findings, 0 malformed$' "dir	core/src/chk.c	ozni_out	"
expect no-exceptions-option 2 'unrecognized arguments: --exceptions' '' --exceptions scripts/old-exceptions.txt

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
expect include-def-right 1 '^layers: 13 files, [1-9][0-9]* edges, 1 findings, ' "dir	core/src/chk.c	emit.def	"

fresh
printf 'int ozni_out2(void) { return OZNI_D_TYP_untilTarget; }\n' >> "$r/core/src/out.c"
expect diag-in-output 1 ' 1 findings, ' "diag	core/src/out.c	OZNI_D_TYP_untilTarget	"
fresh
expect diag-count-ok 0 "$pass_line"

fresh
printf 'static int walk(const sema *s) {\n  return s->c->steps_json != nullptr;\n}\n' >> "$r/core/src/chk.c"
expect ask-in-check 1 ' 1 findings, ' "ask	core/src/chk.c	walk	"

fresh
printf 'static int plan(const sema *s) {\n  return s->c->record_json ? 1 : 0;\n}\n' >> "$r/core/src/chk.c"
expect ask-other-name 1 ' 1 findings, ' "ask	core/src/chk.c	plan	"

fresh
sed -i 's/ + s->schedule//; s/return s->out != nullptr;/return s->c != nullptr;/' "$r/core/src/out.c"
expect ask-out-gone-ok 0 "$pass_line"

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
cp "$here/../core/src/diag_codes.def" "$here/../core/src/diag_layers.def" "$r/core/src/"
printf 'int ozni_sch(void) { return OZNI_D_ASM_provisionalValue; }\n' > "$r/core/src/sch.c"
printf 'core/src/sch.c\tschedule\n' >> "$r/scripts/layers.txt"
expect code-layer-asm007 0 '^layers: 13 files, [1-9][0-9]* edges, 0 findings, 0 malformed$'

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
expect decider-callers 1 ' 1 findings, ' "calls	ozni_chk	"

fresh
printf 'ozni_gone\t1\tnothing defines it\n' >> "$r/scripts/deciders.txt"
expect decider-missing 1 ' 1 findings, ' "calls	ozni_gone	"

fresh
grep '^ozni_decl_check	' "$here/deciders.txt" >> "$r/scripts/deciders.txt"
printf 'int ozni_decl_check(bool std) { return std; }\nint ozni_std(void) { return ozni_decl_check(true); }\nint ozni_run(void) { return ozni_decl_check(false); }\n' \
  >> "$r/core/src/chk.c"
expect decider-decl-ok 0 "$pass_line"
printf 'int ozni_est3(void) { return ozni_decl_check(false); }\n' >> "$r/core/src/est.c"
expect decider-decl-third 1 ' 1 findings, ' "calls	ozni_decl_check	"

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
expect no-edges 1 '^layers: 12 files, 0 edges, 0 findings, 0 malformed$'

# The parts of struct sema (D21): each member but pr and c is a part of scripts/layers.txt, named nowhere else.
fresh
expect parts-ok 0 "$pass_line"

fresh
sed -i 's/^  int \*c;$/&\n  int extra;/' "$r/core/src/sema_int.h"
expect parts-unlisted 1 ' 1 findings, ' "parts	core/src/sema_int.h	extra	"

fresh
printf 'part:eval\tcheck\n' >> "$r/scripts/layers.txt"
expect parts-twice 1 ' 0 findings, 1 malformed$' "part:eval: listed twice"

fresh
printf 'part:plates\tcheck\n' >> "$r/scripts/layers.txt"
expect parts-not-member 1 ' 1 findings, ' "parts	core/src/sema_int.h	plates	"

fresh
printf 'typedef struct other {\n  int count;\n  int config;\n} other;\n' >> "$r/core/src/base.h"
expect parts-name-shared 1 ' 1 findings, ' "parts	core/src/base.h	config	"

fresh
printf 'int ozni_sema_size(void);\n' > "$r/core/src/sema_int.h"
expect parts-no-struct 1 ' 0 findings, 1 malformed$' "parts: core/src/sema_int.h: no struct sema"

fresh
sed -i '/^part:/d' "$r/scripts/layers.txt"
expect parts-none-listed 1 ' 0 findings, 1 malformed$' "parts: scripts/layers.txt: no part: line"

fresh
sed -i 's/^part:eval\tcheck$/part:eval\tmiddle/' "$r/scripts/layers.txt"
expect parts-layer-unknown 1 ' 1 findings, 1 malformed$' "unknown layer middle"

# A file names no part of a layer to its right.
fresh
printf 'static int late(const sema *s) { return s->sched != nullptr; }\n' >> "$r/core/src/chk.c"
expect reach-right 1 ' 1 findings, ' "reach	core/src/chk.c	sched	"

fresh
printf 'static int asked(const sema *s) { return s->outputs != nullptr; }\n' >> "$r/core/src/out.c"
expect reach-output-driver 1 ' 1 findings, ' "reach	core/src/out.c	outputs	"

fresh
printf 'int ozni_sch(const sema *s) { return s->irb.ir_count; }\n' > "$r/core/src/sch.c"
printf 'core/src/sch.c\tschedule\n' >> "$r/scripts/layers.txt"
expect reach-left-ok 0 '^layers: 13 files, [1-9][0-9]* edges, 0 findings, 0 malformed$'

# A file of the output or the driver layer writes no member through a part of another layer.
driver() {
  printf 'core/src/run.c\tdriver\n' >> "$r/scripts/layers.txt"
  printf '%s\n' "$1" > "$r/core/src/run.c"
}
fresh
printf 'void ozni_out_level(sema *s) { s->config.level = 2; }\n' >> "$r/core/src/out.c"
expect write-assign 1 ' 1 findings, ' "write	core/src/out.c	config	"

fresh
driver 'void ozni_run(sema *s) { s->irb.ir_count++; }'
expect write-increment 1 ' 1 findings, ' "write	core/src/run.c	irb	"

fresh
driver 'void ozni_run(sema *s) { --s->eval.portions; s->irb.ir_count += 2; }'
expect write-prefix-compound 1 ' 2 findings, ' "write	core/src/run.c	eval	"

fresh
driver 'void ozni_run(sema *s) { ozni_keep(&s->eval.values); }'
expect write-address 1 ' 1 findings, ' "write	core/src/run.c	eval	"

fresh
driver 'void ozni_run(void) { sema s = {0}; s.unitset.dims = 3; }'
expect write-value-struct 1 ' 1 findings, ' "write	core/src/run.c	unitset	"

fresh
driver 'void ozni_run(void) { sema s = {.config = {.level = 1}}; ozni_use(&s); }'
expect write-designated 1 ' 1 findings, ' "write	core/src/run.c	config	"

fresh
driver 'void ozni_run(sema *s) { ozni_table_truncate(s->asks.unstated_times, 0); }'
expect write-table-call 1 ' 1 findings, ' "write	core/src/run.c	asks	"

fresh
driver 'void ozni_run(sema *s) { *(int *)ozni_table_at(s->asks.unstated_times, 0) = 1; }'
expect write-table-at 1 ' 1 findings, ' "write	core/src/run.c	asks	"

fresh
driver 'int ozni_run(sema *s, int x) { return x && s->eval.values == 0 && (x & s->irb.ir_count) != s->config.level; }'
expect write-read-ok 0 '^layers: 13 files, [1-9][0-9]* edges, 0 findings, 0 malformed$'

fresh
printf 'void ozni_chk_level(sema *s) { s->config.level = 2; }\n' >> "$r/core/src/chk.c"
expect write-own-ok 0 "$pass_line"

fresh
driver 'void ozni_run(sema *s) { s->outputs->steps = 1; }'
expect write-own-driver-ok 0 '^layers: 13 files, [1-9][0-9]* edges, 0 findings, 0 malformed$'

# The analysis and the schedule write no member through a part of the check either (plan F, D10): the analysis keeps
# its results in its part settled.
fresh
printf 'void ozni_est_place(sema *s) { s->irb.ir_count = 3; }\n' >> "$r/core/src/est.c"
expect write-analysis 1 ' 1 findings, ' "write	core/src/est.c	irb	"

fresh
printf 'void ozni_sch_reported(sema *s) { ozni_table_truncate(s->asks.unstated_times, 0); }\n' > "$r/core/src/sch.c"
printf 'core/src/sch.c\tschedule\n' >> "$r/scripts/layers.txt"
expect write-schedule 1 ' 1 findings, ' "write	core/src/sch.c	asks	"

fresh
sed -i 's/^struct sema_sched;$/struct sema_estimates;\n&/; s/^  sema_requests asks;$/&\n  struct sema_estimates *settled;/' "$r/core/src/sema_int.h"
printf 'part:settled\tanalysis\n' >> "$r/scripts/layers.txt"
printf 'void ozni_est_keep(sema *s, int *r) { s->settled->est_done = s->irb.ir_count; ozni_table_push(s->settled->results, r, 0); }\n' \
  >> "$r/core/src/est.c"
expect write-analysis-own-ok 0 "$pass_line"

# The check makes its records whatever the setting of the estimates and never changes a record after pushing it
# (plan F, D6, S5, S58): a function of the check reads no est.on but to set it, and takes no record for writing.
fresh
printf 'static int judged(const sema *s) {\n  return s->c->est.on ? 1 : 0;\n}\n' >> "$r/core/src/chk.c"
expect setting-read-in-check 1 ' 1 findings, ' "setting	core/src/chk.c	judged	"

fresh
printf 'static bool judged(const sema *s) { return s->c->est . on == true; }\n' >> "$r/core/src/chk.c"
expect setting-compared-in-check 1 ' 1 findings, ' "setting	core/src/chk.c	judged	"

fresh
printf 'void ozni_chk_options(sema *s, bool off) {\n  s->c->est.on = !off;\n}\n' >> "$r/core/src/chk.c"
expect setting-set-in-check-ok 0 "$pass_line"

fresh
printf 'void ozni_chk_irn(sema *s) {\n  ((ozni_step_record *)ozni_table_at(s->asks.step_records, 0))->irn = 1;\n}\n' >> "$r/core/src/chk.c"
expect record-changed-in-check 1 ' 1 findings, ' "record	core/src/chk.c	ozni_chk_irn	"

fresh
printf 'uint32_t ozni_chk_keep(sema *s, const ozni_step_record *r) {\n  ozni_table_push(s->asks.step_records, r, 0);\n  return ozni_table_count(s->asks.step_records) + ((const ozni_step_record *)ozni_table_get(s->asks.step_records, 0))->irn;\n}\n' \
  >> "$r/core/src/chk.c"
expect record-pushed-ok 0 "$pass_line"

fresh
sed -i 's/s->c->est.on + //' "$r/core/src/out.c"
expect setting-name-missing 1 '' "setting: est.on is found nowhere"

fresh
sed -i 's/ + (s->asks.step_records != nullptr)//' "$r/core/src/out.c"
expect record-name-missing 1 '' "record: step_records is found nowhere"

# The narration (D14) is a part by value, a buffer that the check writes and only the driver prints.
narration() {
  sed -i 's/^  sema_requests asks;$/&\n  ozni_buf narration;/' "$r/core/src/sema_int.h"
  printf 'part:narration\tcheck\n' >> "$r/scripts/layers.txt"
}
fresh; narration
printf 'void ozni_out_note(sema *s) { ozni_buf_puts(&s->narration, "schedule\\n"); }\n' >> "$r/core/src/out.c"
expect write-narration 1 ' 1 findings, ' "write	core/src/out.c	narration	"

fresh; narration
driver 'void ozni_run(sema *s) { s->narration.len = 0; ozni_buf_discard(&s->narration); }'
expect write-narration-driver 1 ' 1 findings, ' "write	core/src/run.c	narration	"

fresh; narration
printf 'void ozni_chk_note(sema *s) { ozni_buf_puts(&s->narration, "peel\\n"); }\n' >> "$r/core/src/chk.c"
expect narration-check-ok 0 "$pass_line"

fresh; narration
driver 'void ozni_run(sema *s, ozni_buf *out) { if (!s->narration.failed) { ozni_buf_put(out, s->narration.p, s->narration.len); } }'
expect narration-print-driver-ok 0 '^layers: 13 files, [1-9][0-9]* edges, 0 findings, 0 malformed$'

echo "test-check-layers: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
