#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail
unset GIT_DIR GIT_INDEX_FILE GIT_WORK_TREE GIT_PREFIX

here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0

new_repo() {
  local d
  d=$(mktemp -d "$work/r.XXXX")
  git init -q "$d"
  printf '%s\n' "$d"
}

# expect NAME REPO WANT-STATUS WANT-LAST-LINE SUBCOMMAND [ARG...]
expect() {
  local name=$1 d=$2 want_status=$3 want_last=$4 got st
  shift 4
  cases=$((cases + 1))
  git -C "$d" add -A
  set +e
  got=$(cd "$d" && python3 -B "$here/rules_docs.py" "$@" 2>&1)
  st=$?
  set -e
  if [ "$st" -ne "$want_status" ] || [ "$(tail -n 1 <<< "$got")" != "$want_last" ]; then
    echo "FAIL $name: status $st, got '$(tr '\n' ';' <<< "$got")'" >&2
    failed=$((failed + 1))
  fi
}

fake_ozen() {
  cat > "$1/ozen" <<'SH'
#!/bin/sh
case "$1 $2" in
  "debug definitions")
    echo '{"definitions":[{"kind":"action","module":"std.a","local":false},{"kind":"action","module":"std.b","local":true},{"kind":"unit","module":"std.c","local":false}]}' ;;
  "debug fields") printf 'rec f1\nrec f2\n' ;;
  "check --format")
    if [ -f unused ]; then echo '{"schemaVersion":1,"diagnostics":[{"name":"unended"}]}'; else echo '{"schemaVersion":1,"diagnostics":[]}'; fi ;;
  "check "*)
    if grep -q BAD "$2" 2>/dev/null; then echo "error SYN018 old"; fi
    if grep -q WORSE "$2" 2>/dev/null; then echo "error NAM022 x"; fi
    echo "result ok errors=0" ;;
esac
SH
  chmod +x "$1/ozen"
}

d=$(new_repo); printf 'Documents under docs/ are written in English, not Japanese.\n' > "$d/CLAUDE.md"
expect claudemd-clean "$d" 0 "claudemd: 2 items, 0 failed" claudemd
d=$(new_repo); printf 'Documents are written in English, not Japanese.\n' > "$d/CLAUDE.md"
expect claudemd-no-docs-rule "$d" 1 "claudemd: 1 items, 1 failed" claudemd
d=$(new_repo); printf 'Documents under docs/ are written in English.\n' > "$d/CLAUDE.md"
expect claudemd-no-japanese-rule "$d" 1 "claudemd: 1 items, 1 failed" claudemd
d=$(new_repo)
expect empty-input "$d" 1 "claudemd: 0 items, 2 failed" claudemd

docs_repo() {
  local d f
  d=$(new_repo)
  for f in README.md CONTRIBUTING.md cli/README.md core/README.md stdlib/README.md estimates/README.md renderers/README.md \
           bindings/README.md spec/README.md site/README.md; do
    mkdir -p "$d/$(dirname "$f")"
    printf '# %s\n' "$f" > "$d/$f"
  done
  printf 'See [guide](CONTRIBUTING.md) and [site](https://example.org/x).\n' >> "$d/README.md"
  printf '%s\n' "$d"
}

d=$(docs_repo)
expect links-clean "$d" 0 "links: 1 items, 0 failed" links
d=$(docs_repo); printf '[gone](missing.md#a)\n' >> "$d/core/README.md"
expect links-dead "$d" 1 "links: 2 items, 1 failed" links
d=$(docs_repo); printf 'tmp/\n' > "$d/.gitignore"; mkdir "$d/tmp"; printf 'x\n' > "$d/tmp/f"; printf '[o](../tmp/f)\n' >> "$d/core/README.md"
expect links-ignored-target "$d" 1 "links: 2 items, 1 failed" links
d=$(new_repo)
expect links-empty-input "$d" 1 "links: 0 items, 1 failed" links
d=$(docs_repo); mkdir "$d/docs"; printf '# A\n\n[x](missing.md)\n' > "$d/docs/a.md"
expect links-docs-dead "$d" 1 "links: 2 items, 1 failed" links
d=$(docs_repo); printf '[c](../CONTRIBUTING.md#nope)\n' >> "$d/core/README.md"
expect links-anchor-missing "$d" 1 "links: 2 items, 1 failed" links
d=$(docs_repo); mkdir "$d/docs"; printf '# A\n\n## Two words\n\n```text\n# not a heading\n```\n\n[s](#two-words) [r](../CONTRIBUTING.md#contributingmd) [n](#not-a-heading)\n' > "$d/docs/a.md"
expect links-anchor-in-fence "$d" 1 "links: 4 items, 1 failed" links
d=$(docs_repo); mkdir "$d/docs"; printf '# A\n\n## Two words\n\n[s](#two-words) [r](../CONTRIBUTING.md#contributingmd)\n' > "$d/docs/a.md"
expect links-anchor-clean "$d" 0 "links: 3 items, 0 failed" links
d=$(docs_repo); mkdir "$d/docs" "$d/reference"; printf '# Concept\n' > "$d/docs/concept.md"
printf '# R\n\n[c](../docs/concept.md#gone)\n' > "$d/reference/a.md"
expect links-reference-anchor-missing "$d" 1 "links: 2 items, 1 failed" links

structure_repo() {
  (cd "$repo" && cp -r --parents README.md CONTRIBUTING.md docs/gates.md NOTICE LICENSE-MIT LICENSE-APACHE LICENSE-CC-BY-4.0 \
    scripts/core-configs.txt reference site/index.html cli/README.md core/README.md stdlib/README.md estimates/README.md \
    renderers/README.md bindings/README.md spec/README.md site/README.md "$1")
  mkdir -p "$1/ci"
  printf 'sweep ci.yml schedule\n' > "$1/ci/jobs.txt"
  printf '%s\n' "$2" >> "$1/docs/gates.md"
}

d=$(new_repo); structure_repo "$d" '- `sweep` (schedule): a sweep of every goal'
expect structure-job-class "$d" 0 "structure: 361 items, 0 failed" structure
d=$(new_repo); structure_repo "$d" 'A sweep of every goal runs on a schedule.'
expect structure-job-common-word "$d" 1 "structure: 361 items, 1 failed" structure
d=$(new_repo); structure_repo "$d" "$(printf -- '- `sweep`: a sweep of every goal\n\nIt runs on a schedule.')"
expect structure-job-without-class "$d" 1 "structure: 361 items, 1 failed" structure
d=$(new_repo); structure_repo "$d" '- `sweep` (schedule): a sweep of every goal'; printf '\nSee [plans](plans/x.md).\n' >> "$d/README.md"
expect structure-readme-link-into-plans "$d" 1 "structure: 369 items, 1 failed" structure
d=$(new_repo); structure_repo "$d" '- `sweep` (schedule): a sweep of every goal'; rm "$d/reference/std.md"
expect structure-reference-names "$d" 1 "structure: 361 items, 1 failed" structure
d=$(new_repo); structure_repo "$d" '- `sweep` (schedule): a sweep of every goal'
sed -i '/^core-gcc-release\t/d' "$d/scripts/core-configs.txt"
expect structure-build-config-unlisted "$d" 1 "structure: 360 items, 1 failed" structure
d=$(new_repo)
expect structure-empty-input "$d" 1 "structure: 38 items, 28 failed" structure

reference_repo() {
  local d
  d=$(new_repo)
  mkdir -p "$d/reference" "$d/core/src"
  fake_ozen "$d"
  printf '## `a`\n' > "$d/reference/std.md"
  printf 'OZNI_DIAG(SYN001, SYN, x, ERROR)\nOZNI_DIAG(SYN002, SYN, y, ERROR)\n' > "$d/core/src/diag_codes.def"
  printf '## SYN001 x\n## SYN002 y\n' > "$d/reference/diagnostics.md"
  printf '/* retired */\n' > "$d/core/src/diag_retired.def"
  printf 'guide\n' > "$d/reference/ai-guide.md"
  printf '`f1` `f2`\n' > "$d/reference/language.md"
  printf '%s\n' "$d"
}

names_repo() {
  local d
  d=$(new_repo)
  mkdir -p "$d/reference" "$d/core/src" "$d/cli/src"
  printf '        "       ozen debug ast FILE\\n"\n        "       ozen debug steps|ir [FILE]\\n"\n' > "$d/cli/src/main.c"
  printf 'OZNI_BUILTIN(ceil, 1, QTY, NONE)\n' > "$d/core/src/builtins.def"
  printf 'OZNI_ANNOTATION("allow", PLAIN, BY, OZNI_ARGS(), ON_ANY)\n' > "$d/core/src/annotations.def"
  printf '| `ast FILE` |\n| `steps [FILE]` |\n| `ir [FILE]` |\n`ceil(q)` `@allow(NAME)` `check CODE name: CONDITION else warn`\n' > "$d/reference/language.md"
  printf '%s\n' "$d"
}

d=$(names_repo)
expect reference-names-clean "$d" 0 "reference-names: 6 items, 0 failed" reference-names
d=$(names_repo); printf 'OZNI_BUILTIN(floor, 1, QTY, NONE)\n' >> "$d/core/src/builtins.def"
expect reference-missing-builtin "$d" 1 "reference-names: 7 items, 1 failed" reference-names
d=$(names_repo); printf 'OZNI_ANNOTATION("warn", PLAIN, BY, OZNI_ARGS(), ON_ANY)\n' >> "$d/core/src/annotations.def"
expect reference-missing-annotation "$d" 1 "reference-names: 7 items, 1 failed" reference-names
d=$(names_repo); printf '        "       ozen debug fields\\n"\n' >> "$d/cli/src/main.c"
expect reference-missing-debug-mode "$d" 1 "reference-names: 7 items, 1 failed" reference-names
d=$(names_repo); printf '`ast` and `steps` and `ir` in the text\n| `ceil(q)` | `@allow(NAME)` | `check CODE name: CONDITION else warn` |\n' > "$d/reference/language.md"
expect reference-mode-word-only "$d" 1 "reference-names: 6 items, 1 failed" reference-names
d=$(names_repo); printf '| `ast FILE` |\n| `steps [FILE]` |\n| `ir [FILE]` |\n`ceil(q)` `@allow(NAME)`\n' > "$d/reference/language.md"
expect reference-missing-check-form "$d" 1 "reference-names: 5 items, 1 failed" reference-names
d=$(new_repo)
expect reference-names-empty-input "$d" 1 "reference-names: 0 items, 4 failed" reference-names

d=$(reference_repo)
expect reference-clean "$d" 0 "reference: 10 items, 0 failed" reference ./ozen
d=$(reference_repo); printf '## `b`\n' >> "$d/reference/std.md"
expect reference-std-entries "$d" 1 "reference: 10 items, 1 failed" reference ./ozen
d=$(reference_repo); printf '## SYN003 z\n' >> "$d/reference/diagnostics.md"
expect reference-diagnostic-entries "$d" 1 "reference: 10 items, 1 failed" reference ./ozen
d=$(reference_repo); printf 'OZNI_DIAG_RETIRED(SYN002)\n' >> "$d/core/src/diag_retired.def"
expect retired-heading "$d" 1 "reference: 10 items, 1 failed" reference ./ozen
d=$(reference_repo); printf 'OZNI_DIAG_RETIRED(SYN002)\n' >> "$d/core/src/diag_retired.def"; printf '## SYN001 x\n' > "$d/reference/diagnostics.md"
expect retired-def "$d" 0 "reference: 10 items, 0 failed" reference ./ozen
d=$(reference_repo); printf 'OZNI_DIAG_RETIRED(SYN002)\n' >> "$d/core/src/diag_retired.def"; printf '## SYN002 y\n' > "$d/reference/diagnostics.md"
expect heading-swapped "$d" 1 "reference: 10 items, 1 failed" reference ./ozen
d=$(reference_repo); rm "$d/core/src/diag_retired.def"
expect no-retired-def-all-live "$d" 0 "reference: 10 items, 0 failed" reference ./ozen
d=$(reference_repo); head -c 70000 /dev/zero | tr '\0' x > "$d/reference/ai-guide.md"
expect reference-guide-size "$d" 1 "reference: 10 items, 1 failed" reference ./ozen
d=$(reference_repo); printf '`f1`\n' > "$d/reference/language.md"
expect reference-field-missing "$d" 1 "reference: 10 items, 1 failed" reference ./ozen
d=$(new_repo)
expect reference-empty-input "$d" 1 "reference: 2 items, 6 failed" reference ./ozen

old_forms_repo() {
  local d f
  d=$(new_repo)
  mkdir -p "$d/cli" "$d/reference" "$d/docs" "$d/site"
  mkdir -p "$d/tests/golden/removed" "$d/tests/golden/silent" "$d/tests/golden/people"
  for f in README.md cli/README.md reference/a.md docs/concept.md site/index.html a.ozen tests/golden/removed/x.ozen \
    tests/golden/silent/x.ozen tests/golden/people/diner-type.ozen tests/golden/people/allergy-undefined-record-fields.ozen; do
    printf 'clean\n' > "$d/$f"
  done
  printf '%s\n' "$d"
}

d=$(old_forms_repo)
expect old-forms-clean "$d" 0 "no-old-forms: 16 items, 0 failed" no-old-forms
d=$(old_forms_repo); printf 'let x: T<int>\n' > "$d/a.ozen"
expect old-forms-found "$d" 1 "no-old-forms: 16 items, 1 failed" no-old-forms
d=$(old_forms_repo); rm "$d/tests/golden/people/diner-type.ozen"
expect old-forms-exclude-gone "$d" 1 "no-old-forms: 16 items, 1 failed" no-old-forms
d=$(old_forms_repo); rm "$d/site/index.html"
expect old-forms-pathspec-missing "$d" 1 "no-old-forms: 15 items, 1 failed" no-old-forms
d=$(new_repo)
expect old-forms-empty-input "$d" 1 "no-old-forms: 10 items, 2 failed" no-old-forms

syntax_repo() {
  local d
  d=$(new_repo)
  mkdir -p "$d/scripts" "$d/tests/golden/removed"
  cp "$here/check-annotations.sh" "$d/scripts/"
  fake_ozen "$d"
  printf 'recipe a\n' > "$d/a.ozen"
  printf 'recipe b\n' > "$d/b.ozen"
  printf 'BAD\n' > "$d/tests/golden/removed/old.ozen"
  printf '%s\n' "$d"
}

d=$(syntax_repo)
expect current-syntax-clean "$d" 0 "current-syntax: 8 items, 0 failed" current-syntax "$d/ozen"
d=$(syntax_repo); printf 'BAD\n' > "$d/b.ozen"
expect current-syntax-old-form "$d" 1 "current-syntax: 8 items, 1 failed" current-syntax "$d/ozen"
d=$(syntax_repo); printf 'WORSE\n' > "$d/b.ozen"
expect current-syntax-annotation "$d" 1 "current-syntax: 5 items, 2 failed" current-syntax "$d/ozen"
d=$(new_repo); mkdir -p "$d/scripts"; cp "$here/check-annotations.sh" "$d/scripts/"; fake_ozen "$d"
expect current-syntax-empty-input "$d" 1 "current-syntax: 1 items, 4 failed" current-syntax "$d/ozen"

d=$(new_repo); mkdir "$d/samples"; printf 'recipe soup\n' > "$d/samples/a.ozen"
expect std-only-clean "$d" 0 "std-only: 1 items, 0 failed" std-only
d=$(new_repo); mkdir "$d/samples"; printf '  local ingredient x\n' > "$d/samples/a.ozen"
expect std-only-declaration "$d" 1 "std-only: 1 items, 1 failed" std-only
d=$(new_repo)
expect std-only-empty-input "$d" 1 "std-only: 0 items, 1 failed" std-only

d=$(new_repo); fake_ozen "$d"; mkdir -p "$d/samples/a" "$d/samples/b"
expect unused-clean "$d" 0 "unused: 5 items, 0 failed" unused "$d/ozen"
d=$(new_repo); fake_ozen "$d"; mkdir -p "$d/samples/a" "$d/samples/b"; : > "$d/samples/b/unused"
expect unused-value "$d" 1 "unused: 5 items, 1 failed" unused "$d/ozen"
d=$(new_repo); fake_ozen "$d"
expect unused-empty-input "$d" 1 "unused: 1 items, 2 failed" unused "$d/ozen"

min_table() {
  mkdir -p "$1/stdlib"
  printf '# std\n\n## Safe doneness\n\n| Ingredient | `minDoneness` | Guideline |\n| --- | --- | --- |\n%s\n\n## Next\n' "$2" \
    > "$1/stdlib/README.md"
  printf 'ingredient Pork : Meat, Hazard {\n  props {\n    minDoneness: done\n  }\n}\ningredient Salt : Seasoning {\n  props {\n    minDoneness: raw\n  }\n}\n' \
    > "$1/stdlib/prelude.ozen"
}
d=$(new_repo); min_table "$d" $'| `Pork` | `done` | cook |\n| `Salt` | `raw` | as bought |'
expect min-table-clean "$d" 0 "min-doneness-table: 8 items, 0 failed" min-doneness-table
d=$(new_repo); min_table "$d" $'| `Pork` | `surface` | cook |\n| `Salt` | `raw` | as bought |'
expect min-table-differs "$d" 1 "min-doneness-table: 8 items, 1 failed" min-doneness-table
d=$(new_repo); min_table "$d" $'| `Pork` | `done` | cook |'
expect min-table-missing-row "$d" 1 "min-doneness-table: 5 items, 1 failed" min-doneness-table
d=$(new_repo); min_table "$d" $'| `Pork`, `Beef` | `done` | cook |\n| `Salt` | `raw` | as bought |'
expect min-table-unknown-ingredient "$d" 1 "min-doneness-table: 11 items, 1 failed" min-doneness-table
d=$(new_repo)
expect min-table-empty-input "$d" 1 "min-doneness-table: 0 items, 4 failed" min-doneness-table

hazard_repo() {
  local r
  r=$(new_repo)
  mkdir -p "$r/stdlib" "$r/estimates"
  printf 'trait Meat\ntrait Hazard\ntrait Smelly\n%s\n' "$2" > "$r/stdlib/prelude.ozen"
  printf '%s\n' "$3" > "$r/estimates/ingredients.ozen"
  eval "$1=\$r"
}
pork=$'ingredient Pork : Meat, Hazard {\n  props {\n    minDoneness: done\n  }\n}'
pork_data=$'extend ingredient Pork {\n  estimates {\n    heating {\n      fry {\n        done: 1..3 min @source(provisional)\n      }\n    }\n  }\n}'
hazard_repo d "$pork" "$pork_data"
expect hazard-data-ok "$d" 0 "hazard-heating: 2 items, 0 failed" hazard-heating
hazard_repo d "$pork" ""
expect hazard-no-data "$d" 1 "hazard-heating: 2 items, 1 failed" hazard-heating
hazard_repo d $'trait RawFood : Hazard\ntrait Poultry : Meat, RawFood\ningredient Chicken : Poultry {\n}' "$pork_data"
expect hazard-through-trait "$d" 1 "hazard-heating: 2 items, 1 failed" hazard-heating
hazard_repo d "$pork" $'extend ingredient Pork {\n  estimates {\n    heating {\n    }\n  }\n}'
expect hazard-empty-heating "$d" 1 "hazard-heating: 2 items, 1 failed" hazard-heating
hazard_repo d "$pork" $'extend ingredient Pork {\n  estimates {\n    heating {\n      fry {\n      }\n    }\n  }\n}'
expect hazard-empty-action "$d" 1 "hazard-heating: 2 items, 1 failed" hazard-heating
hazard_repo d "$pork" $'extend ingredient Pork {\n  estimates {\n    thickness: 10..20 mm @source(provisional)\n  }\n}'
expect hazard-no-heating "$d" 1 "hazard-heating: 2 items, 1 failed" hazard-heating
hazard_repo d $'dirt rawMeat : Hazard, Smelly\n'"$pork" "$pork_data"
expect hazard-dirt-ok "$d" 0 "hazard-heating: 2 items, 0 failed" hazard-heating
hazard_repo d "$pork"$'\nalias Komagire = Pork<form: pieces(style: biteSize)>' "$pork_data"
expect hazard-alias-ok "$d" 0 "hazard-heating: 2 items, 0 failed" hazard-heating
d=$(new_repo)
expect hazard-heating-empty-input "$d" 1 "hazard-heating: 0 items, 2 failed" hazard-heating

std_check_repo() {
  local d f
  d=$(new_repo)
  mkdir -p "$d/stdlib" "$d/docs" "$d/reference" "$d/site" "$d/cli"
  printf 'type Options {\n  check SCH101 tooManyCooks: cooks <= kitchen.floor.capacity else warn\n}\n' > "$d/stdlib/prelude.ozen"
  printf '  type Options {\n    check SCH101 tooManyCooks: cooks <= kitchen.floor.capacity  else warn\n  }\n' > "$d/docs/concept.md"
  for f in README.md cli/README.md reference/language.md site/index.html; do
    printf 'clean\n' > "$d/$f"
  done
  printf '%s\n' "$d"
}
wrong_check='  check TYP901 tooManyCooks: cooks <= 2 else warn'

d=$(std_check_repo)
expect std-check-codes-ok "$d" 0 "std-check-codes: 6 items, 0 failed" std-check-codes
d=$(std_check_repo); printf '%s\n' "$wrong_check" > "$d/docs/concept.md"
expect std-check-codes-wrong "$d" 1 "std-check-codes: 6 items, 1 failed" std-check-codes
d=$(std_check_repo); printf '  check OZN901 portion: mass <= 400 g else warn\n' > "$d/docs/concept.md"
expect std-check-codes-own "$d" 0 "std-check-codes: 6 items, 0 failed" std-check-codes
d=$(std_check_repo); printf '  check SCH101 bigCrew: cooks <= 2 else warn\n' >> "$d/docs/concept.md"
expect std-check-codes-name "$d" 1 "std-check-codes: 6 items, 1 failed" std-check-codes
d=$(std_check_repo); printf '%s\n' "$wrong_check" >> "$d/reference/language.md"
expect std-check-codes-reference "$d" 1 "std-check-codes: 6 items, 1 failed" std-check-codes
d=$(std_check_repo); printf '<pre>%s</pre>\n' "$wrong_check" >> "$d/site/index.html"
expect std-check-codes-site "$d" 1 "std-check-codes: 6 items, 1 failed" std-check-codes
d=$(std_check_repo); printf '%s\n' "$wrong_check" >> "$d/cli/README.md"
expect std-check-codes-readme "$d" 1 "std-check-codes: 6 items, 1 failed" std-check-codes
d=$(std_check_repo); printf 'type Options {\n}\n' > "$d/stdlib/prelude.ozen"
expect std-check-codes-empty "$d" 1 "std-check-codes: 5 items, 1 failed" std-check-codes
d=$(new_repo)
expect std-check-codes-empty-input "$d" 1 "std-check-codes: 0 items, 2 failed" std-check-codes

est_docs_repo() {
  local d
  d=$(new_repo)
  mkdir -p "$d/core/src" "$d/reference" "$d/estimates"
  printf 'OZNI_DIAG(SYN001, SYN, badEscape, ERROR)\nOZNI_DIAG(EST001, EST, unevenAddition, WARNING)\nOZNI_DIAG(EST002, EST, oldCheck, WARNING)\nOZNI_DIAG(EST003, EST, liquidBoilsAway, WARNING)\n' \
    > "$d/core/src/diag_codes.def"
  printf '/* retired */\nOZNI_DIAG_RETIRED(EST002)\n' > "$d/core/src/diag_retired.def"
  printf 'property riseTime = { low: 8..15 min/L } @source(provisional)\nproperty waitLimit = 2 h @source(provisional)\n' \
    > "$d/estimates/prelude.ozen"
  printf '# Estimates\n\n| Code | Name | Level | When |\n| --- | --- | --- | --- |\n| `EST001` | `unevenAddition` | warning | x |\n| `EST003` | `liquidBoilsAway` | warning | y |\n\n`riseTime` and `waitLimit`.\n' \
    > "$d/reference/estimates.md"
  printf '# estimates\n\n- `riseTime`\n- `waitLimit`\n' > "$d/estimates/README.md"
  printf '%s\n' "$d"
}
d=$(est_docs_repo)
expect estimates-docs-clean "$d" 0 "estimates-docs: 8 items, 0 failed" estimates-docs
d=$(est_docs_repo); sed -i '/EST003/d' "$d/reference/estimates.md"
expect estimates-docs-row-missing "$d" 1 "estimates-docs: 7 items, 1 failed" estimates-docs
d=$(est_docs_repo); printf '| `EST002` | `oldCheck` | warning | z |\n' >> "$d/reference/estimates.md"
expect estimates-docs-row-retired "$d" 1 "estimates-docs: 9 items, 1 failed" estimates-docs
d=$(est_docs_repo); printf '| `EST003` | `liquidBoilsAway` | warning | twice |\n' >> "$d/reference/estimates.md"
expect estimates-docs-row-twice "$d" 1 "estimates-docs: 9 items, 1 failed" estimates-docs
d=$(est_docs_repo); sed -i 's/| `liquidBoilsAway` |/| `liquidGone` |/' "$d/reference/estimates.md"
expect estimates-docs-row-name "$d" 1 "estimates-docs: 8 items, 1 failed" estimates-docs
d=$(est_docs_repo); sed -i '/waitLimit/d' "$d/estimates/README.md"
expect estimates-docs-property-readme "$d" 1 "estimates-docs: 8 items, 1 failed" estimates-docs
d=$(est_docs_repo); sed -i 's/ and `waitLimit`//' "$d/reference/estimates.md"
expect estimates-docs-property-reference "$d" 1 "estimates-docs: 8 items, 1 failed" estimates-docs
d=$(new_repo)
expect estimates-docs-empty-input "$d" 1 "estimates-docs: 0 items, 4 failed" estimates-docs

one_place_repo() {
  local d
  d=$(new_repo)
  mkdir -p "$d/core/src" "$d/cli/src" "$d/reference" "$d/renderers" "$d/stdlib"
  printf 'static const char *const reserved[] = {\n    "and", "if",\n};\n' > "$d/core/src/lex.c"
  printf '%s\n' 'OZEN_FLAG("--help", "-h", nullptr, FLAG_HELP, nullptr, nullptr, REPEAT_ONCE, CMD_EVERY, USAGE_IN_COMMAND, nullptr)' \
    'OZEN_FLAG("--kitchen", "-k", "NAME|FILE", FLAG_VALUE, nullptr, &opt.kitchen, REPEAT_ONCE, CMD_CHECK, USAGE_LISTED, "options: ")' \
    'OZEN_FLAG("--kind", nullptr, "recipe|html", FLAG_VALUE, nullptr, &opt.kind, REPEAT_ONCE, CMD_RENDER, USAGE_LISTED, "render:  ")' \
    > "$d/cli/src/flags.def"
  printf 'OZNI_EMIT(ir, 1, "ir")\nOZNI_EMIT(schedule, 2, "schedules")\n' > "$d/core/src/emit.def"
  printf 'OZNI_TARGET(LET, "let")\nOZNI_TARGET(INGREDIENT, "ingredient line")\nOZNI_ANNOTATION("group", PLAIN, ONCE, OZNI_ARGS(),\n                ON_LET)\n' \
    > "$d/core/src/annotations.def"
  printf 'property whileWarm = @serveWithin(10 min)\n' > "$d/stdlib/prelude.ozen"
  printf '# Language\n\n## Reserved words\n\n`and`, `if`\n\n## Annotations\n\n| Annotation | Attached to | Meaning |\n| --- | --- | --- |\n| `@group(NAME)` | `let` | a heading |\n\n`std` has `@whileWarm`.\n' \
    > "$d/reference/language.md"
  printf '# ozen\n\n`-k`, `--kitchen` and `--kind`.\n\n| Value | Key |\n| --- | --- |\n| `ir` | `ir` |\n| `schedule` | `schedules` |\n' \
    > "$d/cli/README.md"
  printf '# renderer\n\n`recipe` and `html`.\n' > "$d/renderers/README.md"
  printf '%s\n' "$d"
}

d=$(one_place_repo)
expect one-place-names-clean "$d" 0 "one-place-names: 13 items, 0 failed" one-place-names
d=$(one_place_repo); sed -i 's/"and", "if",/"and", "if", "let",/' "$d/core/src/lex.c"
expect reserved-missing "$d" 1 "one-place-names: 14 items, 1 failed" one-place-names
d=$(one_place_repo); sed -i 's/^`and`, `if`$/`and`, `if`, `let`/' "$d/reference/language.md"
expect reserved-extra "$d" 1 "one-place-names: 14 items, 1 failed" one-place-names
d=$(one_place_repo); printf 'static const char *const reserved[] = {\n};\n' > "$d/core/src/lex.c"
expect names-empty "$d" 1 "one-place-names: 11 items, 2 failed" one-place-names
d=$(one_place_repo)
printf '%s\n' 'OZEN_FLAG("--lang", nullptr, "ja|en", FLAG_VALUE, nullptr, &opt.lang, REPEAT_ONCE, CMD_RENDER, USAGE_LISTED, nullptr)' \
  >> "$d/cli/src/flags.def"
expect flag-missing "$d" 1 "one-place-names: 14 items, 1 failed" one-place-names
d=$(one_place_repo); sed -i 's/`--kitchen`/`--kitchens`/' "$d/cli/README.md"
expect flag-prefix "$d" 1 "one-place-names: 13 items, 1 failed" one-place-names
d=$(one_place_repo); printf 'OZNI_EMIT(types, 32, "types")\n' >> "$d/core/src/emit.def"
expect emit-missing "$d" 1 "one-place-names: 14 items, 1 failed" one-place-names
d=$(one_place_repo); sed -i 's/^| `schedule` | `schedules` |$/| `schedule` | a schedule |/' "$d/cli/README.md"
expect emit-key-missing "$d" 1 "one-place-names: 13 items, 1 failed" one-place-names
d=$(one_place_repo); sed -i 's/recipe|html/recipe|html|book/' "$d/cli/src/flags.def"
expect kind-missing "$d" 1 "one-place-names: 14 items, 1 failed" one-place-names
d=$(one_place_repo); printf 'It also had `@beforeMelts`.\n' >> "$d/reference/language.md"
expect annotation-undefined "$d" 1 "one-place-names: 14 items, 1 failed" one-place-names
d=$(one_place_repo); printf '```ozen\nproperty beforeMelts = 5 min\nlet x = y @beforeMelts\n```\n' >> "$d/reference/language.md"
expect annotation-declared-in-example "$d" 0 "one-place-names: 14 items, 0 failed" one-place-names
d=$(one_place_repo); sed -i 's/| `let` | a heading |/| `let`, ingredient line | a heading |/' "$d/reference/language.md"
expect annotation-target "$d" 1 "one-place-names: 13 items, 1 failed" one-place-names
d=$(new_repo)
expect one-place-names-empty-input "$d" 1 "one-place-names: 0 items, 7 failed" one-place-names

one_concept_repo() {
  local d
  d=$(new_repo)
  mkdir -p "$d/docs" "$d/estimates"
  printf '# Concept\n\nA reason.\n\n<!-- file: a.ozen -->\n```ozen\nrecipe a {}\n```\n<!-- run: ozen check a.ozen -->\n```text\nerror TYP001 dimension a.ozen:1:1-1:2: dimension\n```\n\n## Next\n' \
    > "$d/docs/concept.md"
  printf '# estimates\n\nNo codes.\n' > "$d/estimates/README.md"
  printf '%s\n' "$d"
}

d=$(one_concept_repo)
expect one-place-concept-clean "$d" 0 "one-place-concept: 59 items, 0 failed" one-place-concept
d=$(one_concept_repo); printf '| a | b |\n' >> "$d/docs/concept.md"
expect concept-table "$d" 1 "one-place-concept: 63 items, 1 failed" one-place-concept
d=$(one_concept_repo); printf 'a | b\n--- | :---:\n1 | 2\n' >> "$d/docs/concept.md"
expect concept-table-no-outer-pipes "$d" 1 "one-place-concept: 71 items, 1 failed" one-place-concept
d=$(one_concept_repo); printf '```\nx\n```\n' >> "$d/docs/concept.md"
expect concept-bare-fence "$d" 1 "one-place-concept: 71 items, 1 failed" one-place-concept
d=$(one_concept_repo); printf '~~~\nx\n~~~\n' >> "$d/docs/concept.md"
expect concept-tilde-fence "$d" 1 "one-place-concept: 71 items, 1 failed" one-place-concept
d=$(one_concept_repo); printf '  ```ozen\n  recipe b {}\n  ```\n  ```text\n  ok\n  ```\n' >> "$d/docs/concept.md"
expect concept-indented-fence "$d" 1 "one-place-concept: 83 items, 1 failed" one-place-concept
d=$(one_concept_repo); printf '```text\nx\n  ```\n' >> "$d/docs/concept.md"
expect concept-indented-closer "$d" 1 "one-place-concept: 71 items, 1 failed" one-place-concept
d=$(one_concept_repo); sed -i 's/^## Next$/```ozen\nrecipe b {}\n```\n## Next/' "$d/docs/concept.md"
expect concept-unrun-ozen "$d" 1 "one-place-concept: 71 items, 1 failed" one-place-concept
d=$(one_concept_repo); printf '```ozen\nrecipe b {}\n```\n' >> "$d/docs/concept.md"
expect concept-unrun-ozen-at-end "$d" 1 "one-place-concept: 71 items, 1 failed" one-place-concept
d=$(one_concept_repo); printf '```ozen\nrecipe b {}\n' >> "$d/docs/concept.md"
expect concept-unclosed-ozen "$d" 1 "one-place-concept: 67 items, 1 failed" one-place-concept
d=$(one_concept_repo); printf 'It says TYP001.\n' >> "$d/docs/concept.md"
expect concept-code "$d" 1 "one-place-concept: 63 items, 1 failed" one-place-concept
d=$(one_concept_repo); printf 'It gives NAM001.\n' >> "$d/estimates/README.md"
expect estimates-readme-code "$d" 1 "one-place-concept: 60 items, 1 failed" one-place-concept
d=$(one_concept_repo); : > "$d/docs/concept.md"
expect concept-empty "$d" 1 "one-place-concept: 3 items, 4 failed" one-place-concept
d=$(one_concept_repo); : > "$d/estimates/README.md"
expect estimates-readme-empty "$d" 1 "one-place-concept: 56 items, 1 failed" one-place-concept
d=$(new_repo)
expect one-place-concept-empty-input "$d" 1 "one-place-concept: 0 items, 5 failed" one-place-concept

cases=$((cases + 1))
if (cd "$work" && python3 -B "$here/rules_docs.py" no-such >/dev/null 2>&1); then
  echo "FAIL unknown-subcommand: exit 0" >&2
  failed=$((failed + 1))
fi

echo "test-rules-docs: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
