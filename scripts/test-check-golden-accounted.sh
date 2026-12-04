#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-golden-accounted.py"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

export GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_SYSTEM=/dev/null
export GIT_AUTHOR_NAME=test GIT_AUTHOR_EMAIL=test@example.invalid
export GIT_COMMITTER_NAME=test GIT_COMMITTER_EMAIL=test@example.invalid

# A repository with two file goldens, one folder golden and an output that belongs to no golden.
repo="$work/repo"
g="$repo/tests/golden"
mkdir -p "$g/a" "$g/b/pack/recipes" "$repo/scripts"
printf 'recipe one {}\n' > "$g/a/one.ozen"
printf 'one\n' > "$g/a/one.out"
printf 'recipe two {}\n' > "$g/a/two.ozen"
printf 'two\n' > "$g/a/two.out"
printf 'not a golden\n' > "$g/a/notes.out"
printf 'check\n' > "$g/b/pack/args"
printf 'package pack\n' > "$g/b/pack/package.ozen"
printf 'recipe broth {}\n' > "$g/b/pack/recipes/broth.ozen"
printf 'pack\n' > "$g/b/pack/expected.out"
printf '# retired tests\n' > "$repo/scripts/retired-tests.txt"
git init -q "$repo"
git -C "$repo" add -A
git -C "$repo" commit -q -m base
git -C "$repo" tag start

list="$work/list.txt"
reasons="$work/reasons.txt"
printf '%s\n' syntax-dump composite-type dish-label choice level input-changed > "$reasons"
cases=0
failed=0

# Puts the working tree back to the tag and empties the list.
fresh() {
  git -C "$repo" reset -q --hard start
  git -C "$repo" clean -q -f -d -x
  : > "$list"
}

# expect NAME WANT STATUS STDERR [ARG...]: STDERR is a pattern that a line of stderr matches, or
# "-" for an empty stderr.
expect() {
  local name=$1 want=$2 want_status=$3 pattern=$4 got status ok=1
  shift 4
  cases=$((cases + 1))
  got=$(python3 -B "$checker" --root "$repo" --base start --list "$list" --reasons "$reasons" "$@" tests/golden 2> "$work/err")
  status=$?
  got=$(tail -n 1 <<< "$got")
  if [ "$got" != "$want" ] || [ "$status" -ne "$want_status" ]; then ok=0; fi
  if [ "$pattern" = "-" ]; then
    [ -s "$work/err" ] && ok=0
  elif ! grep -qE -- "$pattern" "$work/err"; then
    ok=0
  fi
  if [ "$ok" -eq 0 ]; then
    echo "FAIL $name: got '$got' (status $status), want '$want' (status $want_status), stderr:" >&2
    sed 's/^/  /' "$work/err" >&2
    failed=$((failed + 1))
  fi
}

fresh
expect unchanged 'accounted: 0 changed outputs, 0 listed' 0 -

fresh
cases=$((cases + 1))
got=$(cd "$repo/tests" && python3 -B "$checker" --base start --list "$list" --reasons "$reasons" tests/golden 2>&1)
status=$?
if [ "$got" != 'accounted: 0 changed outputs, 0 listed' ] || [ "$status" -ne 0 ]; then
  echo "FAIL root-from-git: got '$got' (status $status)" >&2
  failed=$((failed + 1))
fi

fresh
printf 'ONE\n' > "$g/a/one.out"
printf 'tests/golden/a/one.out syntax-dump\n' > "$list"
expect changed-listed 'accounted: 1 changed outputs, 1 listed' 0 -

fresh
printf 'ONE\n' > "$g/a/one.out"
printf '# the changed outputs\n\ntests/golden/a/one.out dish-label the label of the dish, P2-1\n' > "$list"
expect listed-with-note 'accounted: 1 changed outputs, 1 listed' 0 -

fresh
printf 'ONE\n' > "$g/a/one.out"
git -C "$repo" commit -q -a -m change
expect changed-committed 'accounted: 1 changed outputs, 0 listed' 1 '^tests/golden/a/one\.out: differs from start and is not listed$'

fresh
printf 'ONE\n' > "$g/a/one.out"
expect changed-unlisted 'accounted: 1 changed outputs, 0 listed' 1 '^tests/golden/a/one\.out: differs from start and is not listed$'

fresh
printf 'ONE\n' > "$g/a/one.out"
printf 'TWO\n' > "$g/a/two.out"
printf 'tests/golden/a/two.out level\n' > "$list"
expect one-of-two-listed 'accounted: 2 changed outputs, 1 listed' 1 '^tests/golden/a/one\.out: differs from start'

fresh
printf 'ONE\n' > "$g/a/one.out"
printf 'tests/golden/a/one.out wording\n' > "$list"
expect unknown-reason 'accounted: 1 changed outputs, 0 listed' 1 'one\.out: unknown reason wording$'

fresh
printf 'ONE\n' > "$g/a/one.out"
printf 'tests/golden/a/one.out estimates-line\n' > "$list"
expect reason-not-in-file 'accounted: 1 changed outputs, 0 listed' 1 'one\.out: unknown reason estimates-line$'

fresh
printf 'ONE\n' > "$g/a/one.out"
printf 'tests/golden/a/one.out estimates-line\n' > "$list"
printf 'estimates-line\n' >> "$reasons"
expect reason-from-file 'accounted: 1 changed outputs, 1 listed' 0 -
printf '%s\n' syntax-dump composite-type dish-label choice level input-changed > "$reasons"

fresh
cases=$((cases + 1))
python3 -B "$checker" --root "$repo" --base start --list "$list" tests/golden > "$work/out" 2> "$work/err"
status=$?
if [ "$status" -ne 2 ] || ! grep -q -- '--reasons' "$work/err"; then
  echo "FAIL reasons-required: status $status" >&2
  failed=$((failed + 1))
fi

fresh
printf 'ONE\n' > "$g/a/one.out"
printf 'tests/golden/a/one.out\n' > "$list"
expect no-reason 'accounted: 1 changed outputs, 0 listed' 1 'one\.out: no reason$'

fresh
printf 'tests/golden/a/one.out syntax-dump\n' > "$list"
expect unchanged-listed 'accounted: 0 changed outputs, 0 listed' 1 'one\.out: the output did not change since start$'

fresh
printf 'ONE\n' > "$g/a/one.out"
printf 'tests/golden/a/one.out choice\ntests/golden/a/one.ozen choice\n' > "$list"
expect input-listed 'accounted: 1 changed outputs, 1 listed' 1 'one\.ozen: not an expected output of a golden at start$'

fresh
printf 'NOTES\n' > "$g/a/notes.out"
expect not-a-golden 'accounted: 0 changed outputs, 0 listed' 0 -

fresh
printf 'NOTES\n' > "$g/a/notes.out"
printf 'tests/golden/a/notes.out level\n' > "$list"
expect not-a-golden-listed 'accounted: 0 changed outputs, 0 listed' 1 'notes\.out: not an expected output of a golden at start$'

fresh
printf 'ONE\n' > "$g/a/one.out"
printf 'tests/golden/a/one.out choice\ntests/golden/a/one.out level\n' > "$list"
expect listed-twice 'accounted: 1 changed outputs, 1 listed' 1 'one\.out: listed twice \(first at line 1\)$'

fresh
printf 'ONE\n' > "$g/a/one.out"
printf 'tests/golden/a/one.out input-changed\n' > "$list"
expect input-same 'accounted: 1 changed outputs, 0 listed' 1 'one\.out: input-changed, but the input is the same as at start$'

fresh
printf 'ONE\n' > "$g/a/one.out"
printf 'recipe one { plate on dish }\n' > "$g/a/one.ozen"
printf 'tests/golden/a/one.out input-changed\n' > "$list"
expect input-changed 'accounted: 1 changed outputs, 1 listed' 0 -

fresh
printf 'recipe one { plate on dish }\n' > "$g/a/one.ozen"
expect input-only 'accounted: 0 changed outputs, 0 listed' 0 -

fresh
rm "$g/a/one.out" "$g/a/one.ozen"
expect deleted 'accounted: 0 changed outputs, 0 listed' 1 '^tests/golden/a/one\.out: the golden was deleted and cgolden/a/one is not a retired test$'

fresh
rm "$g/a/one.out" "$g/a/one.ozen"
printf 'cgolden/a/two D1 another test\n# cgolden/a/one\n' > "$work/retired.txt"
expect deleted-other-retired 'accounted: 0 changed outputs, 0 listed' 1 'cgolden/a/one is not a retired test$' --retired "$work/retired.txt"

fresh
rm "$g/a/one.out" "$g/a/one.ozen"
printf 'cgolden/a/one D1 replaced by cgolden/a/three\n' > "$work/retired.txt"
expect deleted-retired 'accounted: 0 changed outputs, 0 listed' 0 - --retired "$work/retired.txt"

fresh
rm "$g/a/one.out" "$g/a/one.ozen"
printf 'cgolden/a/one D1 replaced by cgolden/a/three\n' >> "$repo/scripts/retired-tests.txt"
expect deleted-retired-default 'accounted: 0 changed outputs, 0 listed' 0 -

fresh
rm "$g/a/one.out" "$g/a/one.ozen"
printf 'cgolden/a/one D1 replaced\n' > "$work/retired.txt"
printf 'tests/golden/a/one.out syntax-dump\n' > "$list"
expect deleted-listed 'accounted: 0 changed outputs, 0 listed' 1 'one\.out: the output was deleted, not changed$' --retired "$work/retired.txt"

fresh
printf 'PACK\n' > "$g/b/pack/expected.out"
printf 'tests/golden/b/pack/expected.out composite-type\n' > "$list"
expect folder-listed 'accounted: 1 changed outputs, 1 listed' 0 -

fresh
printf 'PACK\n' > "$g/b/pack/expected.out"
expect folder-unlisted 'accounted: 1 changed outputs, 0 listed' 1 '^tests/golden/b/pack/expected\.out: differs from start and is not listed$'

fresh
printf 'PACK\n' > "$g/b/pack/expected.out"
printf 'tests/golden/b/pack/expected.out input-changed\n' > "$list"
expect folder-input-same 'accounted: 1 changed outputs, 0 listed' 1 'expected\.out: input-changed, but the input is the same as at start$'

fresh
printf 'PACK\n' > "$g/b/pack/expected.out"
printf 'recipe broth { simmer }\n' > "$g/b/pack/recipes/broth.ozen"
printf 'tests/golden/b/pack/expected.out input-changed\n' > "$list"
expect folder-input-edited 'accounted: 1 changed outputs, 1 listed' 0 -

fresh
printf 'PACK\n' > "$g/b/pack/expected.out"
printf 'recipe rice {}\n' > "$g/b/pack/recipes/rice.ozen"
printf 'tests/golden/b/pack/expected.out input-changed\n' > "$list"
expect folder-input-added 'accounted: 1 changed outputs, 1 listed' 0 -

fresh
printf 'PACK\n' > "$g/b/pack/expected.out"
rm "$g/b/pack/args"
printf 'tests/golden/b/pack/expected.out input-changed\n' > "$list"
expect folder-input-removed 'accounted: 1 changed outputs, 1 listed' 0 -

fresh
rm -r "$g/b/pack"
expect folder-deleted 'accounted: 0 changed outputs, 0 listed' 1 'expected\.out: the golden was deleted and cgolden/b/pack is not a retired test$'

fresh
rm -r "$g/b/pack"
printf 'cgolden/b/pack D1 replaced\n' > "$work/retired.txt"
expect folder-deleted-retired 'accounted: 0 changed outputs, 0 listed' 0 - --retired "$work/retired.txt"

fresh
cases=$((cases + 1))
python3 -B "$checker" --root "$repo" --base start --list "$list" --reasons "$reasons" tests/nowhere > "$work/out" 2> "$work/err"
status=$?
if [ "$status" -ne 1 ] || ! grep -q '^tests/nowhere: no golden at start$' "$work/err"; then
  echo "FAIL no-golden: status $status" >&2
  failed=$((failed + 1))
fi

echo "check-golden-accounted: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
