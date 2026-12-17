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
  mkdir -p "$r/core/src" "$r/scripts"
  git -C "$r" init -q
  cat > "$r/core/src/sema.c" <<'C'
static void ozni_sema_unknown(sema *s, ozni_qty *q, int id) {
  q->known = false;
  report(s, id);
}
static bool read_amount(sema *s, ozni_qty *out) {
  if (bad) {
    ozni_sema_unknown(s, out, 1);
    return false;
  }
  out->known = true;
  return true;
}
C
  printf 'core/src/sema.c\tcheck\ncore/src/estimate.c\tanalysis\n' > "$r/scripts/layers.txt"
  printf 'static void est(ozni_qty *q) { q->known = false; }\n' > "$r/core/src/estimate.c"
  printf '# FILE<TAB>TEXT<TAB>REASON\n' > "$r/scripts/unknown-exceptions.txt"
}

# expect NAME STATUS LAST-LINE-REGEX [OUTPUT-TEXT]
expect() {
  local name=$1 want_status=$2 want=$3 text=${4:-} status
  cases=$((cases + 1))
  git -C "$r" add -A
  (cd "$r" && python3 -B "$here/check-unknowns.py") > "$work/out" 2>&1
  status=$?
  if [ "$status" -ne "$want_status" ] || ! tail -n 1 "$work/out" | grep -qE -- "$want" ||
     { [ -n "$text" ] && ! grep -qF -- "$text" "$work/out"; }; then
    echo "FAIL $name: status $status, output: $(tr '\n' '|' < "$work/out")" >&2
    failed=$((failed + 1))
  fi
}

fresh
expect clean 0 '^unknowns: 1 sites, 0 excused, 0 unexcused, 0 stale$'

fresh
printf 'static void drop(ozni_qty *q) {\n  q->known = false;\n}\n' >> "$r/core/src/sema.c"
expect known-false 1 ' 0 excused, 1 unexcused, 0 stale$' "core/src/sema.c: drop: q->known = false;"

fresh
printf 'static void reset(sema *s) {\n  s->servings = (ozni_qty){0};\n}\n' >> "$r/core/src/sema.c"
expect zero-init 1 ' 0 excused, 1 unexcused, 0 stale$' "core/src/sema.c: reset: s->servings = (ozni_qty){0};"

fresh
printf 'static void reset(sema *s) {\n  s->servings = (ozni_qty){0};\n}\n' >> "$r/core/src/sema.c"
printf 'core/src/sema.c\ts->servings = (ozni_qty){0};\tthe servings of a dish start unknown\n' >> "$r/scripts/unknown-exceptions.txt"
expect excused 0 '^unknowns: 2 sites, 1 excused, 0 unexcused, 0 stale$'

fresh
printf 'core/src/sema.c\tq->known = false; // gone\tnothing matches it\n' >> "$r/scripts/unknown-exceptions.txt"
expect stale-unknown-exceptions 1 '^unknowns: 1 sites, 0 excused, 0 unexcused, 1 stale$'

fresh
printf 'core/src/sema.c\ts->x = 1;\n' >> "$r/scripts/unknown-exceptions.txt"
expect malformed 1 '' "want FILE<TAB>TEXT<TAB>REASON"

fresh
rm "$r/core/src/sema.c"
printf 'core/src/estimate.c\tanalysis\n' > "$r/scripts/layers.txt"
expect empty-input 1 '^unknowns: 0 sites, '

echo "test-check-unknowns: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
