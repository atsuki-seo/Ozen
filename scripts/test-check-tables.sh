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
  mkdir -p "$r/core/include" "$r/core/src" "$r/cli/src" "$r/stdlib" "$r/reference" \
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
  cat > "$r/cli/src/flags.def" <<'EOF'
OZEN_COMMAND(CMD_CHECK, "check", 1)
OZEN_FLAG("--kitchen", "-k", "NAME|FILE", FLAG_VALUE, nullptr, &opt.kitchen, REPEAT_ONCE, CMD_CHECK, USAGE_LISTED, "options: ")
OZEN_FLAG("--servings", "-s", "N", FLAG_VALUE, "servings", &opt.servings, REPEAT_ONCE, CMD_CHECK, USAGE_LISTED, nullptr)
OZEN_FLAG("--cleanup", nullptr, "MODE", FLAG_VALUE, "cleanup", &opt.cleanup, REPEAT_ONCE, CMD_CHECK, USAGE_LISTED, nullptr)
OZEN_FLAG("--allow", nullptr, "NAME", FLAG_ALLOW, "allow", nullptr, REPEAT_NAMED, CMD_CHECK, USAGE_LISTED, nullptr)
OZEN_FLAG("--warn", nullptr, "NAME", FLAG_WARN, "warn", nullptr, REPEAT_NAMED, CMD_CHECK, USAGE_LISTED, nullptr)
EOF
  cat > "$r/cli/src/main.c" <<'EOF'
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
  printf 'OZNI_DIAG(SYN001, SYN, badEscape, ERROR)\nOZNI_DIAG(SYN002, SYN, oldEscape, ERROR)\n' > "$r/core/src/diag_codes.def"
  printf 'OZNI_DIAG(EST001, EST, unevenAddition, WARNING)\n' >> "$r/core/src/diag_codes.def"
  printf 'OZNI_DIAG_RETIRED(SYN002)\n' > "$r/core/src/diag_retired.def"
  printf 'OZNI_DIAG_FIXED(SYN001, "a bad escape drops the rest of the string")\n' > "$r/core/src/diag_fixed.def"
  printf 'OZNI_DIAG_LAYER(SYN, CHECK)\nOZNI_DIAG_LAYER(EST, ANALYSIS)\n' > "$r/core/src/diag_layers.def"
  cat > "$r/core/src/fields.def" <<'EOF'
OZNI_FIELD("ingredient", "axes", NAMES, "Names", "", ONCE, ingredient_axes)
OZNI_FIELD("ingredient.props", "density", QUANTITY, "Mass/Volume", "", ONCE, ingredient_props_density)
OZNI_FIELD("part.props", "density", QUANTITY, "Mass/Volume", "", ONCE, part_props_density)
EOF
  printf 'OZNI_FIELD("ingredient.heating", "at", QUANTITY, "Length", "", ONCE, ingredient_heating_at)\n' \
    > "$r/core/src/estimate_fields.def"
  printf 'OZNI_BUILTIN(ceil, 1, QTY, NONE, SAME)\nOZNI_BUILTIN(split, 2, FOOD, QTY, FOOD)\n' > "$r/core/src/builtins.def"
  mkdir -p "$r/tests/golden/builtins"
  for b in ceil split; do
    g=$r/tests/golden/builtins/$b-arity
    printf '// args: check\naction rest(wait: Time) {\n  takes %s(wait, wait, wait)\n}\n' "$b" > "$g.ozen"
    printf 'recipe dish {\n  let a = %s(1, 2, 3)\n}\n' "$b" >> "$g.ozen"
    printf 'error NAM012 arity %s-arity.ozen:3:23-3:27 args=["%s"]: arity\n' "$b" "$b" > "$g.out"
    printf 'error NAM012 arity %s-arity.ozen:6:21-6:22 args=["%s"]: arity\n' "$b" "$b" >> "$g.out"
  done
  printf 'static takes_type takes_call(sema *s, ozni_str fn) {\n  return ozni_builtin_find(fn) != nullptr;\n}\n' \
    > "$r/core/src/decl.c"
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
agree='^tables: 13 tables, 35 rows, 0 differences$'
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
expect options-flag-outside-table 1 "$one" 'options flags: "--cleanup" is written in cli/src/main.c, outside cli/src/flags.def'

fresh
sed -i 's/ || opt.cleanup != nullptr//' "$r/cli/src/main.c"
expect conditions-differ 1 "$one" "conditions: core/src/sema.c has servings, cleanup; condition_flags of cli/src/main.c has servings"

fresh
mv "$r/core/src/sema.c" "$r/core/src/config.c"
expect conditions-other-file 0 "$agree"

fresh
cp "$r/core/src/sema.c" "$r/core/src/config.c"
expect conditions-two-files 1 "$one" "conditions: conditions[] is defined in 2 files of core/src: core/src/config.c, core/src/sema.c"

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
printf 'OZNI_DIAG_FIXED(SYN009, "no such code")\n' >> "$r/core/src/diag_fixed.def"
expect fixed-unknown 1 "$one" "fixed codes: core/src/diag_fixed.def lists SYN009, which core/src/diag_codes.def lacks"

fresh
printf 'OZNI_DIAG_FIXED(SYN002, "a retired code")\n' >> "$r/core/src/diag_fixed.def"
expect fixed-retired 1 "$one" "fixed codes: core/src/diag_fixed.def lists SYN002, which core/src/diag_retired.def retires"

fresh
printf 'OZNI_DIAG_FIXED(SYN001, "the same code again")\n' >> "$r/core/src/diag_fixed.def"
expect fixed-twice 1 "$one" "fixed codes: core/src/diag_fixed.def lists SYN001 2 times"

fresh
printf 'OZNI_DIAG_FIXED_CATEGORY(EST, "an estimate is never relaxed")\n' >> "$r/core/src/diag_fixed.def"
expect fixed-category-live 0 ' 0 differences$'

fresh
printf 'OZNI_DIAG_FIXED_CATEGORY(PKG, "no code of this category")\n' >> "$r/core/src/diag_fixed.def"
expect fixed-category-dead 1 "$one" \
  "fixed codes: core/src/diag_fixed.def has a row for the category PKG, which has no live code in core/src/diag_codes.def"

fresh
printf 'OZNI_DIAG_FIXED(EST001, "a code row")\nOZNI_DIAG_FIXED_CATEGORY(EST, "a category row")\n' >> "$r/core/src/diag_fixed.def"
expect fixed-code-under-category 1 "$one" \
  "fixed codes: core/src/diag_fixed.def lists EST001, whose category EST has a row"

fresh
printf 'OZNI_DIAG_FIXED_CATEGORY(EST, "one")\nOZNI_DIAG_FIXED_CATEGORY(EST, "two")\n' >> "$r/core/src/diag_fixed.def"
expect fixed-category-twice 1 "$one" "fixed codes: core/src/diag_fixed.def lists the category EST 2 times"

fresh
sed -i 's/, ingredient_props_density)$/, ingredient_props_densty)/' "$r/core/src/fields.def"
expect field-id-mismatch 1 "$one" \
  "field ids: core/src/fields.def gives ingredient.props density the identifier ingredient_props_densty, not ingredient_props_density"

fresh
printf 'OZNI_FIELD("ingredient", "props_density", QUANTITY, "Mass/Volume", "", ONCE, ingredient_props_density)\n' \
  >> "$r/core/src/fields.def"
expect field-id-collision 1 "$one" "field ids: ingredient_props_density is the identifier of 2 rows"

fresh
sed -i 's/, ingredient_heating_at)$/)/' "$r/core/src/estimate_fields.def"
expect field-id-missing 1 "$one" "field ids: core/src/estimate_fields.def: a row without an identifier"

fresh
expect builtin-ok 0 "$agree"

fresh
rm "$r/tests/golden/builtins/split-arity.out"
expect builtin-no-golden 1 "$one" "builtins: split has no golden tests/golden/builtins/split-arity.ozen with its .out"

fresh
sed -i '1d' "$r/tests/golden/builtins/ceil-arity.out"
expect builtin-one-form 1 "$one" "builtins: tests/golden/builtins/ceil-arity.out has no NAM012 arity of ceil in a takes"

fresh
sed -i '2d' "$r/tests/golden/builtins/split-arity.out"
expect builtin-takes-only 1 "$one" \
  "builtins: tests/golden/builtins/split-arity.out has no NAM012 arity of split outside a takes"

fresh
printf '  if (str_is(fn, "ceil")) {\n    return out;\n  }\n' >> "$r/core/src/decl.c"
expect builtin-text-compare 1 "$one" "builtins: core/src/decl.c:4 compares fn with the built-in ceil as text"

fresh
printf '  bool cut = str_eq(S(s, callee->text), "split");\n' >> "$r/core/src/decl.c"
expect builtin-callee-compare 1 "$one" \
  "builtins: core/src/decl.c:4 compares S(s, callee->text) with the built-in split as text"

fresh
printf 'OZNI_BUILTIN(max, 2, QTY, QTY, BOTH)\nOZNI_BUILTIN(volume, 1, FOOD, NONE, VOLUME)\n' >> "$r/core/src/builtins.def"
for b in max volume; do
  sed "s/ceil/$b/g" "$r/tests/golden/builtins/ceil-arity.ozen" > "$r/tests/golden/builtins/$b-arity.ozen"
  sed "s/ceil/$b/g" "$r/tests/golden/builtins/ceil-arity.out" > "$r/tests/golden/builtins/$b-arity.out"
done
printf '  } else if (na->kind == OZNI_N_NamedArg && str_is(S(s, na->text), "max")) {\n' > "$r/core/src/serve.c"
printf '  return str_is(x, "mass") ? READ_MASS : str_is(x, "volume") ? READ_VOLUME : READ_NONE;\n' > "$r/core/src/dish.c"
expect builtin-other-word-ok 0 '^tables: 13 tables, 37 rows, 0 differences$'

fresh
: > "$r/core/src/removed.def"
expect table-empty 1 ' [0-9]+ differences$' "removed syntax: 0 rows read"

rm -rf "$r"
mkdir -p "$r"
expect empty-input 1 '^tables: 13 tables, 0 rows, [1-9][0-9]* differences$' "emit: 0 rows read"

echo "test-check-tables: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
