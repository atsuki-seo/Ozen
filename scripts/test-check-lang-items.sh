#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-lang-items.py"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

cases=0
failed=0

fresh() {
  libraries=(--std "$work/case/std")
  tables=(--table "$work/case/table.def")
  rm -rf "$work/case"
  mkdir -p "$work/case/std/units" "$work/case/core"
  cat > "$work/case/std/prelude.ozen" <<'EOF'
dimension Mass, Time
unit g : Mass
unit min : Time = 60 s
axis doneness : ordered { raw, done }
axis shape : { whole, cut(style: CutStyle, size: Length), pureed }
axis cleaning : ordered { none, rinse, wash }
enum CutStyle {
  slice, dice, mince
  finer slice -> dice, mince
  finer dice -> mince
}
enum Preference { fewerWashes, lessWaiting }
enum Cleanup { none, afterMeal }
trait Hazard
trait Vegetable
// trait Commented
ingredient Mixture {
  structural: true
}
ingredient Onion : Vegetable {
  axes: doneness, shape
}
kind Sink : Washing
vessel Bowl
dirt starch
property strict = diagnostics("warning as error")
type Options {
  cooks: Count
}
action plate(x: Food) {
  uses hands
  takes 1 min
}
local action stir(x: Food) -> x {
  uses hands
  takes 1 min
}
EOF
  cat > "$work/case/std/units/jp.ozen" <<'EOF'
unit gou : Mass = 150 g
EOF
  cat > "$work/case/table.def" <<'EOF'
OZNI_LANG(Food, builtin, _, "the type of a food parameter")
OZNI_LANG(Mass, dimension, _, "amounts by weight")
OZNI_LANG(Hazard, trait, _, "food that soils what it touches")
OZNI_LANG(Mixture, ingredient, _, "the result of combining")
OZNI_LANG(Sink, kind, _, "where washing is done")
OZNI_LANG(plate, action, _, "the step of a plate")
OZNI_LANG(Options, type, _, "the conditions of a day")
OZNI_LANG(strict, property, _, "warnings as errors")
OZNI_LANG(doneness, axis, _, "the state that heating changes")
OZNI_LANG(done, value, doneness, "cooked through")
OZNI_LANG(none, value, cleaning, "no cleaning")
OZNI_LANG(rinse, value, cleaning, "cleaning with water")
OZNI_LANG(wash, value, cleaning, "cleaning with detergent")
OZNI_LANG(none, value, Cleanup, "no clean-up")
OZNI_LANG(afterMeal, value, Cleanup, "clean-up after the meal")
OZNI_LANG(fewerWashes, value, Preference, "prefer fewer washes")
OZNI_LANG(lessWaiting, value, Preference, "prefer less waiting")
EOF
  cat > "$work/case/core/sema.c" <<'EOF'
#include "ozni.h"
// A comment may say "Hazard".
/* and so may "Onion" here */
static const char *message = "unit";
static char quote = '"';
static bool is_seconds(Str name) { return str_is(name, "min"); }
EOF
  cat > "$work/case/core/ozni.h" <<'EOF'
#define OZNI_NAME "ozen"
EOF
  printf 'min # the built-in function min, not the unit\n' > "$work/case/allow.txt"
  # The layer of each file of the core, in the form of scripts/layers.txt, which the rule analysis only reads.
  printf 'core/sema.c\tcheck\ncore/ozni.h\tbase\n' > "$work/case/layers.txt"
  git -C "$work/case" init -q
}

# check NAME EXIT LAST_LINE [STDERR_PATTERN]
check() {
  local name=$1 want_exit=$2 want_line=$3 want_err=${4:-}
  cases=$((cases + 1))
  local out status=0
  git -C "$work/case" add -A
  git -C "$work/case" rm -q --cached --ignore-unmatch core/untracked.c
  out=$(python3 -B "$checker" "${tables[@]}" "${libraries[@]}" --core "$work/case/core" \
    --allow "$work/case/allow.txt" --layers "$work/case/layers.txt" 2> "$work/err") || status=$?
  if [ "$status" != "$want_exit" ] || [ "$(tail -n 1 <<< "$out")" != "$want_line" ] ||
     { [ -n "$want_err" ] && ! grep -qF -- "$want_err" "$work/err"; }; then
    failed=$((failed + 1))
    echo "FAIL $name: exit $status, '$(tail -n 1 <<< "$out")', stderr '$(tr '\n' ' ' < "$work/err")'" >&2
  fi
}

ok="lang-items: 17 rows, 0 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only"

fresh
check "a table that matches the library and the core" 0 "$ok"

fresh
echo 'OZNI_LANG(Assembly, ingredient, _, "the result of assembling")' >> "$work/case/table.def"
check "a row that the library does not declare" 1 \
  "lang-items: 18 rows, 1 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only" "not declared: Assembly (ingredient)"

fresh
sed -i 's/^OZNI_LANG(Hazard, trait,/OZNI_LANG(Hazard, kind,/' "$work/case/table.def"
check "a row declared with another kind" 1 \
  "lang-items: 17 rows, 1 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only" "not declared: Hazard (kind)"

fresh
echo 'OZNI_LANG(Commented, trait, _, "a name that only a comment declares")' >> "$work/case/table.def"
check "a declaration inside a comment" 1 \
  "lang-items: 18 rows, 1 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only" "not declared: Commented (trait)"

fresh
echo 'OZNI_LANG(stir, action, _, "a local action")' >> "$work/case/table.def"
check "a declaration marked local" 0 "lang-items: 18 rows, 0 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only"

fresh
echo 'OZNI_LANG(Time, dimension, _, "the second name of a dimension line")' >> "$work/case/table.def"
check "the second name of a dimension line" 0 \
  "lang-items: 18 rows, 0 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only"

fresh
echo 'OZNI_LANG(gou, unit, _, "a unit of another file of the library")' >> "$work/case/table.def"
check "a declaration in another file of the library" 0 \
  "lang-items: 18 rows, 0 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only"

second_library() {
  mkdir -p "$work/case/estimates"
  printf 'enum Firmness { soft, medium, hard }\nproperty waitLimit = 2 h\n' > "$work/case/estimates/prelude.ozen"
  printf '%s\n' 'OZNI_LANG(Firmness, enum, _, "the firmness of an ingredient")' \
    'OZNI_LANG(soft, value, Firmness, "a soft food")' 'OZNI_LANG(waitLimit, property, _, "the longest wait")' \
    >> "$work/case/table.def"
}

fresh
second_library
libraries+=(--std "$work/case/estimates")
check "declarations in a second library folder" 0 \
  "lang-items: 20 rows, 0 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only"

fresh
second_library
check "declarations in a library folder that is not given" 1 \
  "lang-items: 20 rows, 3 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only" "not declared: soft (a value of Firmness)"

fresh
second_library
libraries+=(--std "$work/case/estimates")
echo 'static bool f(Str name) { return str_is(name, "medium"); }' >> "$work/case/core/sema.c"
check "a literal that names a value of the second folder" 1 \
  "lang-items: 20 rows, 0 not declared, 1 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only" 'sema.c:7: "medium"'

second_table() {
  mkdir -p "$work/case/estimates"
  printf 'enum Firmness { soft, medium, hard }\nproperty riseTime = { low: 10 min/L }\n' > "$work/case/estimates/prelude.ozen"
  printf '%s\n' 'OZNI_LANG(riseTime, property, _, "the time to boil a volume")' > "$work/case/core/estimate_items.def"
  libraries+=(--std "$work/case/estimates")
  tables+=(--table "$work/case/core/estimate_items.def")
}

fresh
second_table
echo 'static const char *rise = "riseTime";' >> "$work/case/core/sema.c"
check "a literal that names a row of the second table" 1 \
  "lang-items: 18 rows, 0 not declared, 1 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only" 'sema.c:7: "riseTime"'

fresh
second_table
check "the rows of a second table" 0 "lang-items: 18 rows, 0 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only"

fresh
second_table
echo 'OZNI_LANG(waitLimit, property, _, "the longest wait")' >> "$work/case/core/estimate_items.def"
check "a row of the second table that the library does not declare" 1 \
  "lang-items: 19 rows, 1 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only" "not declared: waitLimit (property)"

fresh
second_table
echo 'OZNI_LANG(strict, property, _, "listed in both tables")' >> "$work/case/core/estimate_items.def"
check "a row listed in both tables" 2 "" "strict is listed twice"

fresh
second_table
: > "$work/case/core/estimate_items.def"
check "a second table without rows" 2 "" "no row in $work/case/core/estimate_items.def"

fresh
libraries+=(--std "$work/case/estimates")
check "a second library folder without files" 2 "" "no .ozen file in $work/case/estimates"

# A row of the first table that only files of the analysis read belongs to the analysis' table.
fresh
echo 'OZNI_LANG(raw, value, doneness, "the state that the estimates heat from")' >> "$work/case/table.def"
printf 'static bool fresh(Str v) { return str_is(v, LANG_OF(doneness, raw)); }\n' > "$work/case/core/estimate.c"
printf 'core/estimate.c\tanalysis\n' >> "$work/case/layers.txt"
check analysis-only-item 1 \
  "lang-items: 18 rows, 0 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 1 analysis only" \
  "analysis only: raw (a value of doneness)"
printf 'static bool uncooked(Str v) { return str_is(v, LANG_OF(doneness, raw)); }\n' >> "$work/case/core/sema.c"
check shared-item-ok 0 \
  "lang-items: 18 rows, 0 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only"

# A definition's row is the base's too: the base reserves its name (NAM024), which an item of the analysis' table is not.
fresh
echo 'OZNI_LANG(Onion, ingredient, _, "an ingredient that only the estimates read by name")' >> "$work/case/table.def"
printf 'static bool vegetable(Str type) { return str_is(type, LANG(Onion)); }\n' > "$work/case/core/estimate.c"
printf 'core/estimate.c\tanalysis\n' >> "$work/case/layers.txt"
check analysis-only-definition-ok 0 \
  "lang-items: 18 rows, 0 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only"

# A row of the second table with an owner is declared by that owner, as a row of the first table is.
fresh
second_table
echo 'OZNI_LANG(low, value, Heat, "a heat of a step")' >> "$work/case/core/estimate_items.def"
check estimates-owner-undeclared 1 \
  "lang-items: 19 rows, 1 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only" \
  "not declared: low (a value of Heat)"

# A file reads a row through its owner, its index or its place in its owner's values, or through the text of a .def
# file, as well as by its name.
fresh
cat >> "$work/case/table.def" <<'TABLE'
OZNI_LANG(Onion, ingredient, _, "an ingredient that the check and the analysis read")
OZNI_LANG(raw, value, doneness, "the state before heating")
TABLE
cat > "$work/case/core/state.c" <<'C'
static bool heated(Str axis) { return str_is(axis, LANG_OWNER(doneness, raw)); }
static int levels(void) { return LANG_INDEX(cleaning, none, wash) + OZNI_LANG_N_Cleanup; }
static const char *preferred(int k) { return LANG_NTH(Preference, fewerWashes, k); }
C
printf 'OZNI_FIELD("ingredient", "base", VALUE, "Onion", "", ONCE)\n' > "$work/case/core/fields.def"
cat > "$work/case/core/estimate.c" <<'C'
static bool read(Str a, Str b) {
  return str_is(a, LANG(Onion)) || str_is(b, LANG_OF(doneness, raw)) || str_is(b, LANG_OF(cleaning, wash)) ||
         str_is(b, LANG_OF(Preference, lessWaiting)) || str_is(b, LANG_OF(Cleanup, afterMeal));
}
C
printf 'core/state.c\tcheck\ncore/fields.def\tcheck\ncore/estimate.c\tanalysis\n' >> "$work/case/layers.txt"
check shared-item-owner-ok 0 \
  "lang-items: 19 rows, 0 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only"

fresh
echo 'OZNI_LANG(cut, value, shape, "a value with parameters")' >> "$work/case/table.def"
check "a value with parameters" 0 "lang-items: 18 rows, 0 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only"

fresh
echo 'OZNI_LANG(style, value, shape, "the parameter of a value")' >> "$work/case/table.def"
check "the parameter of a value is not a value" 1 \
  "lang-items: 18 rows, 1 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only" \
  "not declared: style (a value of shape)"

fresh
echo 'OZNI_LANG(finer, value, CutStyle, "the word of an order")' >> "$work/case/table.def"
check "the word finer is not a value" 1 \
  "lang-items: 18 rows, 1 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only" \
  "not declared: finer (a value of CutStyle)"

fresh
echo 'OZNI_LANG(mince, value, CutStyle, "a value named again after finer")' >> "$work/case/table.def"
check "a value of an enum with an order" 0 \
  "lang-items: 18 rows, 0 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only"

fresh
echo 'OZNI_LANG(done, value, shape, "a value of another axis")' >> "$work/case/table.def"
check "a value row that names another axis" 1 \
  "lang-items: 18 rows, 1 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only" \
  "not declared: done (a value of shape)"

fresh
printf 'trait HeatSource : Capability {\n  modes: stovetop, oven\n}\n' >> "$work/case/std/prelude.ozen"
echo 'OZNI_LANG(stovetop, value, HeatSource, "a mode of a trait")' >> "$work/case/table.def"
check "a mode of a trait" 0 "lang-items: 18 rows, 0 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only"

fresh
printf 'trait HeatSource : Capability {\n  modes: stovetop, oven\n}\n' >> "$work/case/std/prelude.ozen"
echo 'static bool f(Str name) { return str_is(name, "oven"); }' >> "$work/case/core/sema.c"
check "a literal that names a mode of a trait" 1 \
  "lang-items: 17 rows, 0 not declared, 1 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only" 'sema.c:7: "oven"'

fresh
printf 'trait HeatSource : Capability {\n  modes: stovetop, oven\n}\n' >> "$work/case/std/prelude.ozen"
echo 'OZNI_LANG(grill, value, HeatSource, "a name that is no mode of the trait")' >> "$work/case/table.def"
check "a value row that is no mode of the trait" 1 \
  "lang-items: 18 rows, 1 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only" \
  "not declared: grill (a value of HeatSource)"

fresh
sed -i 's/^enum Preference { fewerWashes, lessWaiting }/enum Preference { fewerWashes, lessWaiting, speed }/' \
  "$work/case/std/prelude.ozen"
check "a value of Preference that only the library has" 1 \
  "lang-items: 17 rows, 1 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only" \
  "not declared: the value speed of Preference has no row"

fresh
sed -i 's/^axis cleaning : ordered { none, rinse, wash }/axis cleaning : ordered { none, rinse, wash, soak }/' \
  "$work/case/std/prelude.ozen"
check "a value of cleaning that only the library has" 1 \
  "lang-items: 17 rows, 1 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only" \
  "not declared: the value soak of cleaning has no row"

fresh
sed -i '/^OZNI_LANG(afterMeal, value, Cleanup,/d' "$work/case/table.def"
check "a value of Cleanup without a row" 1 \
  "lang-items: 16 rows, 1 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only" \
  "not declared: the value afterMeal of Cleanup has no row"

fresh
sed -i 's/^axis cleaning : ordered { none, rinse, wash }/axis cleaning : ordered { none, wash, rinse }/' \
  "$work/case/std/prelude.ozen"
check "the values of cleaning in another order" 1 \
  "lang-items: 17 rows, 1 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only" \
  "not declared: the rows of cleaning are not in the order of its declaration"

fresh
printf 'type StoveSpec {\n  burners: Count\n}\n' >> "$work/case/std/prelude.ozen"
check "a type of the library named Spec without a row" 1 \
  "lang-items: 17 rows, 1 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only" \
  "not declared: the type StoveSpec has no row"

fresh
printf 'type StoveSpec {\n  burners: Count\n}\n' >> "$work/case/std/prelude.ozen"
echo 'OZNI_LANG(StoveSpec, type, _, "the fields of a stove")' >> "$work/case/table.def"
check "a type of the library named Spec with a row" 0 \
  "lang-items: 18 rows, 0 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only"

fresh
sed -i 's/^axis doneness : ordered { raw, done }/axis doneness : ordered { raw, par, done }/' "$work/case/std/prelude.ozen"
check "a value of an axis that the core does not read whole" 0 "$ok"

fresh
echo 'static bool f(Str name) { return str_is(name, "Hazard"); }' >> "$work/case/core/sema.c"
check "a literal that names a definition" 1 \
  "lang-items: 17 rows, 0 not declared, 1 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only" 'sema.c:7: "Hazard"'

fresh
echo 'static bool f(Str name) { return str_is(name, "pureed") || str_is(name, "lessWaiting"); }' >> "$work/case/core/sema.c"
check "literals that name an axis value and an enum value" 1 \
  "lang-items: 17 rows, 0 not declared, 2 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only" '"lessWaiting"'

fresh
echo '#define SINK "Sink"' >> "$work/case/core/ozni.h"
check "a literal in a header" 1 \
  "lang-items: 17 rows, 0 not declared, 1 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only" 'ozni.h:2: "Sink"'

fresh
: > "$work/case/allow.txt"
check "a literal that the allow list does not name" 1 \
  "lang-items: 17 rows, 0 not declared, 1 literals outside the table and the allow list, 0 excused, 0 stale, 0 analysis only" 'sema.c:6: "min"'

fresh
echo 'static const char *text = "Hazard and \"Onion\" in a sentence";' >> "$work/case/core/sema.c"
check "a literal that only holds a name" 0 "$ok"

fresh
echo '#include "Onion"' >> "$work/case/core/sema.c"
check "the file name of an include" 0 "$ok"

fresh
echo 'OZNI_LANG(Hazard)' >> "$work/case/table.def"
check "a row with missing fields" 2 "" 'not a row OZNI_LANG(name, kind, owner, "use")'

fresh
echo 'OZNI_LANG(Vegetable, trait, _, "")' >> "$work/case/table.def"
check "a row without a use" 2 "" 'not a row OZNI_LANG(name, kind, owner, "use")'

fresh
echo 'OZNI_LANG(Vegetable, group, _, "an unknown kind")' >> "$work/case/table.def"
check "a row with an unknown kind" 2 "" "unknown kind group"

fresh
echo 'OZNI_LANG(done, value, _, "a value without its axis")' >> "$work/case/table.def"
check "a value row without an owner" 2 "" "a value names its axis or enum"

fresh
echo 'OZNI_LANG(Vegetable, trait, doneness, "a trait with an owner")' >> "$work/case/table.def"
check "a row of a definition with an owner" 2 "" "a value names its axis or enum"

fresh
echo 'OZNI_LANG(Hazard, trait, _, "the same row again")' >> "$work/case/table.def"
check "a row listed twice" 2 "" "Hazard is listed twice"

fresh
echo 'OZNI_LANG(Hazard, kind, _, "the same name with another kind")' >> "$work/case/table.def"
check "a name listed with two kinds" 2 "" "Hazard is listed twice"

fresh
rm "$work/case/table.def"
check "no table" 2 "" "cannot read"

fresh
rm "$work/case/core/sema.c" "$work/case/core/ozni.h"
check "no C file in the core" 2 "" "no C file"

fresh
rm -r "$work/case/std"
mkdir "$work/case/std"
check "no file in the library" 2 "" "no .ozen file"

fresh
: > "$work/case/table.def"
printf 'ingredient Mixture\n' > "$work/case/std/prelude.ozen"
check "empty-input" 2 "" "no row in"

fresh
printf 'OZNI_FIELD("ingredient", "kind", VALUE, "Vegetable", "", ONCE)\n' > "$work/case/core/fields.def"
check def-read 1 "lang-items: 17 rows, 0 not declared, 1 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only" \
  'fields.def:1: "Vegetable"'

fresh
printf 'OZNI_ANNOTATION("slicing", PLAIN, ONCE, OZNI_ARGS(OZNI_ONE("style", DECLARED, "CutStyle")), ON_LET)\n' > "$work/case/core/annotations.def"
check def-literal-undeclared 1 "lang-items: 17 rows, 0 not declared, 1 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only" \
  'annotations.def:1: "CutStyle"'

fresh
printf 'OZNI_FIELD("ingredient", "safe", VALUE, "doneness", "", ONCE)\nOZNI_FIELD("ingredient", "unit", QUANTITY, "Mass", "", ONCE)\n' > "$work/case/core/fields.def"
check def-literal-declared 0 "$ok"

fresh
printf 'static const char *n = "Onion";\n' > "$work/case/core/untracked.c"
check untracked-ignored 0 "$ok"

fresh
grep '^OZNI_LANG(Hazard,' "$work/case/table.def" > "$work/case/more.def"
sed -i 's/^OZNI_LANG(Hazard,.*/#include "more.def"/' "$work/case/table.def"
check def-include 0 "$ok"

fresh
printf 'min ozni.h # the built-in function min, named in ozni.h only\n' > "$work/case/allow.txt"
check allow-other-file 1 \
  "lang-items: 17 rows, 0 not declared, 1 literals outside the table and the allow list, 0 excused, 1 stale, 0 analysis only" 'sema.c:6: "min"'
check stale-lang-items-allow-named-file 1 \
  "lang-items: 17 rows, 0 not declared, 1 literals outside the table and the allow list, 0 excused, 1 stale, 0 analysis only" \
  'stale: '"$work"'/case/allow.txt:1: "min" is a string literal of no file it names'

fresh
printf 'min ozni.h sema.c # the built-in function min, named in ozni.h and sema.c\n' > "$work/case/allow.txt"
check allow-own-file 0 "$ok"

# A line whose literal no file it names (any file of the core, when it names none) holds is stale.
fresh
printf 'discard # the field discard of a part\n' >> "$work/case/allow.txt"
check stale-lang-items-allow 1 "lang-items: 17 rows, 0 not declared, 0 literals outside the table and the allow list, 1 excused, 1 stale, 0 analysis only" \
  'stale: '"$work"'/case/allow.txt:2: "discard" is a string literal of no file of the core'
fresh
echo 'static const char *label = "discard";' >> "$work/case/core/sema.c"
printf 'discard # the field discard of a part, a literal but not a name of the library\n' >> "$work/case/allow.txt"
check allow-literal-not-a-name 0 "lang-items: 17 rows, 0 not declared, 0 literals outside the table and the allow list, 1 excused, 0 stale, 0 analysis only"

echo "test-check-lang-items: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
