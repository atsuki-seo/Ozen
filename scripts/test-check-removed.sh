#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0

cat > "$work/ozen" <<'SH'
#!/bin/sh
grep -q 'CRASH' "$2" && exit 3
grep -q 'parallel' "$2" && echo "error SYN018 removedSyntax $2:1:1-1:9 args=[\"parallel\", \"data flow\"]: removed syntax"
echo "result ok errors=0 warnings=0 infos=0"
SH
chmod +x "$work/ozen"

setup() {
  rm -rf "$work/g" "$work/src"
  mkdir -p "$work/g" "$work/src"
  cat > "$work/plan.md" <<'MD'
- **S1** Each construct of this table is `SYN018 removedSyntax`. Its first argument is the word.

  | Construct | Word | Replacement |
  | --- | --- | --- |
  | `parallel { }` | `parallel` | `data flow` |
  | `a <-> b` | `<->` | `none` |

- **S2** Another item.

  | `x` | `ignored` | `row` |
MD
  echo 'parallel {}' > "$work/g/word-parallel.ozen"
  printf 'error SYN018 removedSyntax word-parallel.ozen:1:1-1:9 args=["parallel", "data flow"]: removed syntax\nerror NAM001 undefined word-parallel.ozen:3:1-3:2 args=["x"]: undefined\nexit 1\n' > "$work/g/word-parallel.out"
  echo 'a <-> b' > "$work/g/word-link.ozen"
  printf 'error SYN018 removedSyntax word-link.ozen:1:3-1:6 args=["<->", "none"]: removed syntax\nerror NAM001 undefined word-link.ozen:3:1-3:2 args=["x"]: undefined\nexit 1\n' > "$work/g/word-link.out"
  echo 'recipe a {}' > "$work/src/a.ozen"
  echo 'recipe b {}' > "$work/src/b.ozen"
  printf '%s\n' "$work/src/a.ozen" "$work/src/b.ozen" > "$work/files.txt"
}

expect() {
  local name=$1 want=$2 status=$3 got st
  cases=$((cases + 1))
  set +e
  got=$("$here/check-removed.sh" "$work/ozen" --plan "$work/plan.md" --goldens "$work/g" --files "$work/files.txt" 2>/dev/null | tail -n 1)
  st=$?
  set -e
  if [ "$got" != "$want" ] || [ "$st" -ne "$status" ]; then
    echo "FAIL $name: got '$got' ($st)" >&2
    failed=$((failed + 1))
  fi
}

setup; expect good "removed: 2 words, 2 goldens, 2 files checked, 0 with SYN018" 0
setup; rm "$work/g/word-link.ozen" "$work/g/word-link.out"
expect word-without-golden "removed: 2 words, 1 goldens, 2 files checked, 0 with SYN018" 1
setup; sed -i 's/"<->", "none"/"<->", "other"/' "$work/g/word-link.out"
expect wrong-replacement "removed: 2 words, 2 goldens, 2 files checked, 0 with SYN018" 1
setup; cp "$work/g/word-link.ozen" "$work/g/word-link2.ozen"; cp "$work/g/word-link.out" "$work/g/word-link2.out"
expect two-goldens-for-a-word "removed: 2 words, 3 goldens, 2 files checked, 0 with SYN018" 1
setup; sed -i 's/SYN018 removedSyntax/SYN003 unexpectedToken/' "$work/g/word-link.out"
expect golden-without-the-code "removed: 2 words, 2 goldens, 2 files checked, 0 with SYN018" 1
setup; sed -i '/NAM001/d' "$work/g/word-link.out"
expect no-second-diagnostic "removed: 2 words, 2 goldens, 2 files checked, 0 with SYN018" 1
setup; rm "$work/g/word-link.ozen"
expect output-without-input "removed: 2 words, 2 goldens, 2 files checked, 0 with SYN018" 1
setup; echo 'parallel {}' > "$work/src/b.ozen"
expect file-with-removed-syntax "removed: 2 words, 2 goldens, 2 files checked, 1 with SYN018" 1
setup; echo 'CRASH' > "$work/src/b.ozen"
expect file-without-result "removed: 2 words, 2 goldens, 1 files checked, 0 with SYN018" 1
setup; : > "$work/files.txt"
expect no-files "removed: 2 words, 2 goldens, 0 files checked, 0 with SYN018" 1
setup; sed -i '/^  | `/d' "$work/plan.md"
expect no-table "" 2
setup; cat >> "$work/g/word-link.out" <<'OUT'
error SYN018 removedSyntax word-link.ozen:5:1-5:9 args=["parallel", "data flow"]: removed syntax
OUT
expect golden-with-two-words "removed: 2 words, 2 goldens, 2 files checked, 0 with SYN018" 1

echo "test-check-removed: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
