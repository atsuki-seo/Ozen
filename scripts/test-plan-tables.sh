#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
tool="$here/plan-tables.py"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

cat > "$work/plan.md" <<'EOF'
# A small plan

### 4.14 Before

| Declaration | Fields and sections |
| --- | --- |
| `early` | `ignored` |

### 4.15 Things added or changed

| Kind | Items |
| --- | --- |
| Syntax added | `options NAME { }`; `meta { }` |

**Fields of each declaration** (`core/src/fields.def`; a test names every row):

| Declaration | Fields and sections |
| --- | --- |
| `ingredient` | `axes`, `props`, `parts` |
| `ingredient` `props` | `density`, `heating` |
| a part in `parts` | `extends`, `props` (`yield`, `refuse`) |
| `kind` `props` | `washTime` |
| `dirt` | none |
| `ingredient` `heating` | the name of an action; inside it `heatUp`, `at`, and the values of `doneness` |
| `kitchen` | `places`, `calibration` (its keys are the modes of `HeatSource`) |
| `package` | `version`, `record` (`PKG004` stays its diagnostic) |

**Targets of each built-in annotation** (`core/src/annotations.def`):

| Annotation | Targets |
| --- | --- |
| `warn`, `allow` | any declaration, statement or item |
| `unattended` | an action, a variant, a `takes` line |
| `serveWithin` | a recipe, a `plate`, an item of a `plate` or of an `assemble` |
| `cue` | an `enum` |

**Compiler-known names**:

| Kind | Names |
| --- | --- |
| traits | `Hazard`, `Tool` |

### 4.16 Invariants

- The result is the same on every run.

### 4.17 Where code goes

| Path | What goes there |
| --- | --- |
| `core/src/lex.c`, `core/src/parse.c` | the removed constructs and their `SYN018` |
| `core/src/defcheck.c` (new) | the definition stage |
| `stdlib/`, `tools/stdcheck/` | the standard library and `elsewhere/` |
| `docs/concept.md`, the README files | the documents |
| `scripts/`, `VERSION`, `.rulesync/` | the goals and the version |

### 4.18 After

| Path | What goes there |
| --- | --- |
| `later/` | not a path of 4.17 |
EOF

sed -e '/^\*\*Fields of each declaration/d' -e '/^\*\*Targets of each built-in/d' "$work/plan.md" > "$work/untitled.md"
sed -e '/^### 4\.15 /d' "$work/plan.md" > "$work/no-415.md"
sed -e '/^### 4\.17 /d' "$work/plan.md" > "$work/no-417.md"
sed -e '/^| `core\/src\/lex\.c`/,/^| `scripts\/`/d' "$work/plan.md" > "$work/empty-417.md"
sed -e '/^### 4\.17 /,/^### 4\.18 /{/^|/d}' "$work/plan.md" > "$work/table-after-417.md"
sed -e 's/^### 4\.15 .*/### 4.13 Moved/' -e 's/^### 4\.14 .*/### 4.15 Things added or changed/' "$work/plan.md" > "$work/tables-after-415.md"

cases=0
failed=0

# expect NAME WANT_STDOUT WANT_STATUS ARG...
expect() {
  local name=$1 want=$2 want_status=$3 got status
  shift 3
  cases=$((cases + 1))
  set +e
  got=$(python3 "$tool" "$@" 2>/dev/null)
  status=$?
  set -e
  if [ "$got" != "$want" ] || [ "$status" -ne "$want_status" ]; then
    echo "FAIL $name: got '$got' (status $status), want '$want' (status $want_status)" >&2
    failed=$((failed + 1))
  fi
}

# scope NAME WANT_STDOUT WANT_STATUS LINE...
scope() {
  local name=$1 want=$2 want_status=$3
  shift 3
  printf '%s\n' "$@" > "$work/$name.txt"
  expect "$name" "$want" "$want_status" scope-check "$work/plan.md" "$work/$name.txt"
}

expect fields 'ingredient axes
ingredient parts
ingredient props
ingredient.heating at
ingredient.heating heatUp
ingredient.props density
ingredient.props heating
kind.props washTime
kitchen calibration
kitchen places
package record
package version
part extends
part props
part.props refuse
part.props yield' 0 fields "$work/plan.md"

expect annotations 'allow: any declaration, statement or item
cue: enum
serveWithin: recipe, plate, item of a plate or of an assemble
unattended: action, variant, takes line
warn: any declaration, statement or item' 0 annotations "$work/plan.md"

scope inside 'scope: 9 lines, 0 outside 4.17' 0 \
  'core/src/lex\.c' 'core/src/defcheck\.c' 'stdlib/.*' 'tools/stdcheck/[^/]*\.py' \
  'scripts/(test-)?check-x\.(py|sh)' 'VERSION' '\.rulesync/rules/overview\.md' 'docs/concept\.md' \
  'core/src/parse\.c|scripts/goals\.sh'
scope other-folder 'scope: 1 lines, 1 outside 4.17' 1 'docs/.*'
scope other-file 'scope: 1 lines, 1 outside 4.17' 1 'core/src/sema\.c'
scope wider-folder 'scope: 1 lines, 1 outside 4.17' 1 'core/src/[^/]*'
scope prose-in-the-path-column 'scope: 1 lines, 1 outside 4.17' 1 'README\.md'
scope path-in-the-other-column 'scope: 1 lines, 1 outside 4.17' 1 'elsewhere/x'
scope path-of-another-section 'scope: 1 lines, 1 outside 4.17' 1 'later/x'
scope unescaped-dot 'scope: 1 lines, 1 outside 4.17' 1 'core/src/lex.c'
scope no-literal-prefix 'scope: 1 lines, 1 outside 4.17' 1 '.*'
scope optional-last-character 'scope: 1 lines, 1 outside 4.17' 1 'stdlib/?.*'
scope second-alternative 'scope: 1 lines, 1 outside 4.17' 1 'core/src/lex\.c|docs/.*'
scope character-class-escape 'scope: 1 lines, 1 outside 4.17' 1 'st\dlib/x'
scope empty-line 'scope: 3 lines, 1 outside 4.17' 1 'VERSION' '' 'stdlib/package\.ozen'
scope mixed 'scope: 4 lines, 2 outside 4.17' 1 'VERSION' 'docs/.*' 'scripts/goals\.sh' 'tests/golden/.*'

expect fields-untitled '' 2 fields "$work/untitled.md"
expect annotations-untitled '' 2 annotations "$work/untitled.md"
expect fields-no-section '' 2 fields "$work/no-415.md"
expect annotations-no-section '' 2 annotations "$work/no-415.md"
expect scope-no-section '' 2 scope-check "$work/no-417.md" "$work/inside.txt"
expect scope-no-rows '' 2 scope-check "$work/empty-417.md" "$work/inside.txt"
expect scope-table-in-a-later-section '' 2 scope-check "$work/table-after-417.md" "$work/inside.txt"
expect fields-table-in-a-later-section '' 2 fields "$work/tables-after-415.md"
expect annotations-table-in-a-later-section '' 2 annotations "$work/tables-after-415.md"
expect plan-missing '' 2 fields "$work/absent.md"
expect scope-file-missing '' 2 scope-check "$work/plan.md" "$work/absent.txt"
expect no-command '' 2

echo "plan-tables: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
