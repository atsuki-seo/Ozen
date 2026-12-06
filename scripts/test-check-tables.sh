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
  mkdir -p "$r/core/include" "$r/core/src" "$r/cli/src" "$r/stdlib" "$r/reference" "$r/docs" \
    "$r/bindings/wasm" "$r/bindings/linux" "$r/bindings/android/test"
  printf 'typedef enum recipe_emit {\n  RECIPE_EMIT_IR = 1,\n  RECIPE_EMIT_SCHEDULE = 2,\n  RECIPE_EMIT_STEPS = 4\n} recipe_emit;\n' \
    > "$r/core/include/ozen.h"
  printf 'OZNI_EMIT(ir, 1, "ir")\nOZNI_EMIT(schedule, 2, "schedules")\nOZNI_EMIT(steps, 4, "steps")\n' > "$r/core/src/emit.def"
  printf 'static const char *const reserved[] = {\n    "and", "for",\n    "macro",\n};\n' > "$r/core/src/lex.c"
  printf '   - Reserved words: and for\n     macro. They cannot be identifiers.\n' > "$r/core/grammar.ebnf"
  cat > "$r/stdlib/prelude.ozen" <<'EOF'
type Options {
  servings: Count? in 1..
  cleanup: Cleanup = none @needs(kitchen)
  diners: [Diner] = []
  allow: [DiagnosticName] = []
  warn: [DiagnosticName] = []
  check SCH101 tooManyCooks: cooks <= kitchen.floor.capacity else warn
}
EOF
  cat > "$r/cli/src/main.c" <<'EOF'
static const struct flag_row {
  const char *line;
} flag_rows[] = {
    {"options: ", "--kitchen", "-k", "NAME|FILE", nullptr, FLAG_VALUE, &opt.kitchen},
    {nullptr, "--servings", "-s", "N", "servings", FLAG_VALUE, &opt.servings},
    {nullptr, "--cleanup", nullptr, "MODE", "cleanup", FLAG_VALUE, &opt.cleanup},
    {nullptr, "--allow", nullptr, "NAME", "allow", FLAG_ALLOW, nullptr},
    {nullptr, "--warn", nullptr, "NAME", "warn", FLAG_WARN, nullptr},
};

static bool condition_flags(void) {
  return opt.servings != nullptr || opt.cleanup != nullptr;
}
EOF
  printf 'static bool conditions(void) {\n  static const char *const conditions[] = {"servings", "cleanup"};\n}\n' > "$r/core/src/sema.c"
  cat > "$r/reference/language.md" <<'EOF'
# The language

The parser skips the construct. `for` and `macro` stay
reserved.

Its fields are the fields of `type Options` in `std`:

| Field | Meaning | Flag that replaces it |
| --- | --- | --- |
| `servings` | the number of people | `-s` |
| `cleanup` | when to wash up (needs a kitchen) | `--cleanup` |
| `diners` | the list of diners | |
| `allow`, `warn` | lists of diagnostic names | `--allow`, `--warn` |

A flag replaces the same field of the block.

## Removed syntax

| Construct | Word | Replacement | Write instead |
| --- | --- | --- | --- |
| `for x in xs { ... }` | `for` | `repeat` | `repeat N { ... }` |
| `before any use` in a `rule` | `before any use` | `wash` | the case without a target |

The forms of action definitions changed too.
EOF
  printf 'OZNI_REMOVED(FOR, BLOCK, "statement", "for", "repeat")\n' > "$r/core/src/removed.def"
  printf 'OZNI_REMOVED(BEFORE_ANY_USE, TOKEN, "rule", "before any use", LANG_OF(cleaning, wash))\n' >> "$r/core/src/removed.def"
  for f in wasm/node-run.mjs wasm/worker.js linux/main.swift android/test/JvmTest.java; do
    printf 'build(mod, { sources: [input], emit: 1 | 2 });\n' > "$r/bindings/$f"
  done
  for f in wasm/worker-test.sh linux/swift-test.sh android/jvm-test.sh android/emulator-test.sh; do
    printf '"$native" check --format json --emit ir,schedule "$(basename "$f")"\n' > "$r/bindings/$f"
  done
  printf 'OZNI_DIAG(SYN001, SYN, badEscape, ERROR)\nOZNI_DIAG(EST001, EST, unevenAddition, WARNING)\n' > "$r/core/src/diag_codes.def"
  printf 'OZNI_DIAG_LAYER(SYN, CHECK)\nOZNI_DIAG_LAYER(EST, ANALYSIS)\n' > "$r/core/src/diag_layers.def"
  printf '# Concept\n\n### 4.8 Removed in 0.3\n\nThe reference lists them ([Removed syntax](../reference/language.md#removed-syntax)).\n\n### 4.9 Next\n\n| a | b |\n| --- | --- |\n' \
    > "$r/docs/concept.md"
}

# expect NAME STATUS LAST-LINE-REGEX [OUTPUT-TEXT]
expect() {
  local name=$1 want_status=$2 want=$3 want_text=${4:-} status
  cases=$((cases + 1))
  python3 -B "$here/check-tables.py" --root "$r" > "$work/out" 2>&1
  status=$?
  if ! tail -n 1 "$work/out" | grep -qE -- "$want" || [ "$status" -ne "$want_status" ] ||
     { [ -n "$want_text" ] && ! grep -qF -- "$want_text" "$work/out"; }; then
    echo "FAIL $name: status $status, output: $(tr '\n' '|' < "$work/out")" >&2
    failed=$((failed + 1))
  fi
}
agree='^tables: 10 tables, 28 rows, 0 differences$'
one=' 1 differences$'

fresh
expect tables-agree 0 "$agree"

fresh
sed -i 's/RECIPE_EMIT_STEPS = 4/RECIPE_EMIT_STEPS = 8/' "$r/core/include/ozen.h"
expect emit-header-differs 1 "$one" "emit: core/include/ozen.h has IR=1, SCHEDULE=2, STEPS=8"

fresh
sed -i 's/"macro",/"quote",/' "$r/core/src/lex.c"
expect reserved-differs 1 ' [0-9]+ differences$' "reserved: quote is reserved in core/src/lex.c and not in core/grammar.ebnf"

fresh
sed -i 's/`for` and `macro` stay/`for`, `macro` and `branch` stay/' "$r/reference/language.md"
expect stay-reserved-missing 1 "$one" "stay reserved: reference/language.md says branch stays reserved"

fresh
sed -i '/^| `diners`/d' "$r/reference/language.md"
expect options-field-missing 1 "$one" "options fields: diners of type Options has no row in the Options table"

fresh
sed -i '/^  warn:/d' "$r/stdlib/prelude.ozen"
expect options-row-several-fields 1 ' 2 differences$' \
  "options fields: the Options table of reference/language.md names warn, which type Options lacks"

fresh
sed -i 's/| `-s` |$/| `-n` |/' "$r/reference/language.md"
expect options-flag-differs 1 ' 2 differences$' "options flags: the reference gives -n for servings"

fresh
printf 'static int strict(const char *a) { return strcmp(a, "--cleanup") == 0; }\n' >> "$r/cli/src/main.c"
expect options-flag-outside-table 1 "$one" 'options flags: "--cleanup" is written outside flag_rows of cli/src/main.c'

fresh
sed -i 's/ || opt.cleanup != nullptr//' "$r/cli/src/main.c"
expect conditions-differ 1 "$one" "conditions: core/src/sema.c has servings, cleanup; condition_flags of cli/src/main.c has servings"

fresh
sed -i 's/ (needs a kitchen)//' "$r/reference/language.md"
expect needs-differs 1 "$one" "needs a kitchen: stdlib/prelude.ozen marks cleanup with @needs(kitchen); reference/language.md marks nothing"

fresh
sed -i 's/| `before any use` | `wash` |/| `before any use` | `clean` |/' "$r/reference/language.md"
expect removed-reference-differs 1 "$one" "removed syntax: row 2: reference/language.md has ('before any use', 'clean')"

fresh
printf 'Ozen.build(sources, emit: 1 | 4)\n' > "$r/bindings/linux/main.swift"
expect binding-mask-differs 1 "$one" "binding masks: bindings/linux/main.swift builds with the mask 1 | 4 (5)"

fresh
sed -i '/(EST,/d' "$r/core/src/diag_layers.def"
expect layer-row-missing 1 "$one" "diagnostic layers: the category EST has 0 rows in core/src/diag_layers.def"

fresh
printf 'OZNI_DIAG_LAYER(SYN, OUTPUT)\n' >> "$r/core/src/diag_layers.def"
expect layer-row-twice 1 "$one" "diagnostic layers: the category SYN has 2 rows in core/src/diag_layers.def"

fresh
printf '\n| Construct | Word |\n| --- | --- |\n| `for x` | `for` |\n' > "$work/table"
sed -i "/^### 4.9 Next/e cat $work/table" "$r/docs/concept.md"
expect concept-table-present 1 "$one" "concept: docs/concept.md §4.8 has a table of its own"

fresh
: > "$r/core/src/removed.def"
expect table-empty 1 ' [0-9]+ differences$' "removed syntax: 0 rows read"

rm -rf "$r"
mkdir -p "$r"
expect empty-input 1 '^tables: 10 tables, 0 rows, [1-9][0-9]* differences$' "emit: 0 rows read"

echo "test-check-tables: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
