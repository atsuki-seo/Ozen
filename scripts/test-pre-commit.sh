#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
top=$(cd "$here/.." && pwd)
mkdir -p "$top/build"
work=$(mktemp -d "$top/build/test-pre-commit.XXXX")
trap 'rm -rf "$work"' EXIT

nr=146819854+atsuki-seo@users.noreply.github.com
export HOME="$work/home" GIT_CONFIG_NOSYSTEM=1 TMPDIR="$work/tmp"
mkdir -p "$HOME" "$TMPDIR"

cases=0
failed=0

git init -q -b main "$work/clone"
mkdir -p "$work/clone/scripts" "$work/clone/.githooks"
cp "$here/goals.sh" "$here/base-tools.txt" "$here/email-allowed.txt" "$work/clone/scripts/"
printf 'G-REPO-NOREPLY\nG-REPO-CLAUDEMD\n' > "$work/clone/scripts/lint.txt"
good='Documents under docs/ are written in English, not Japanese.'
bad='Documents are written in English.'
printf '%s\n' "$good" > "$work/clone/CLAUDE.md"
echo 1 > "$work/clone/y.txt"
cp -p "$top/.githooks/pre-commit" "$work/clone/.githooks/pre-commit"
git -C "$work/clone" config core.hooksPath .githooks
git -C "$work/clone" config user.name t
git -C "$work/clone" config user.email "$nr"
git -C "$work/clone" config ozen.maintainer true
git -C "$work/clone" add -A
git -C "$work/clone" -c core.hooksPath=/dev/null commit -q -m base

echo 2 > "$work/clone/y.txt"
git -C "$work/clone" add y.txt
cases=$((cases + 1))
if ! git -C "$work/clone" commit -q -m passing >/dev/null 2>&1; then
  echo "FAIL lint-passes: a commit was refused although the lint goals pass" >&2
  failed=$((failed + 1))
fi
before=$(git -C "$work/clone" rev-parse -q --verify HEAD || true)

echo x > "$work/clone/x.txt"
git -C "$work/clone" add x.txt
git -C "$work/clone" config user.email someone@example.org
cases=$((cases + 1))
if git -C "$work/clone" commit -q -m other >/dev/null 2>&1 ||
   [ "$(git -C "$work/clone" rev-parse -q --verify HEAD || true)" != "$before" ]; then
  echo "FAIL lint-fails: a commit went through although a lint goal fails" >&2
  failed=$((failed + 1))
fi

cases=$((cases + 1))
msg=$(git -C "$work/clone" commit -q -m other 2>&1 >/dev/null || true)
if ! grep -q '^FAIL  local user.email' <<< "$msg"; then
  echo "FAIL lint-message: the refused commit did not name the failing check" >&2
  failed=$((failed + 1))
fi

git -C "$work/clone" config user.email "$nr"
git -C "$work/clone" reset -q

refused() {
  local name=$1 want=$2 msg=$3 head
  shift 3
  cases=$((cases + 1))
  head=$(git -C "$work/clone" rev-parse HEAD)
  if git -C "$work/clone" commit -q -m "$name" "$@" >/dev/null 2>&1; then got=passed; else got=refused; fi
  if [ "$got" != "$want" ]; then
    echo "FAIL $name: the commit was $got: $msg" >&2
    failed=$((failed + 1))
  fi
  [ "$got" = refused ] || git -C "$work/clone" reset -q --soft "$head"
}

printf '%s\n' "$bad" > "$work/clone/CLAUDE.md"
git -C "$work/clone" add CLAUDE.md
printf '%s\n' "$good" > "$work/clone/CLAUDE.md"
refused staged-violation refused "a staged violation fixed only in the working tree"
git -C "$work/clone" reset -q

printf '%s\n' "$bad" > "$work/clone/CLAUDE.md"
echo 3 > "$work/clone/y.txt"
git -C "$work/clone" add y.txt
refused working-tree-violation passed "a violation only in the working tree"
git -C "$work/clone" reset -q

git -C "$work/clone" add CLAUDE.md
echo 4 > "$work/clone/y.txt"
refused commit-path passed "git commit PATH, whose temporary index holds HEAD's CLAUDE.md" y.txt
git -C "$work/clone" reset -q
printf '%s\n' "$good" > "$work/clone/CLAUDE.md"

printf '%s\n' "$bad" > "$work/clone/CLAUDE.md"
refused commit-all refused "git commit -a, whose temporary index holds the working tree's CLAUDE.md" -a
git -C "$work/clone" reset -q
printf '%s\n' "$good" > "$work/clone/CLAUDE.md"

cases=$((cases + 1))
if [ -n "$(ls -A "$TMPDIR")" ]; then
  echo "FAIL temporary-files: the hook left $(ls -A "$TMPDIR" | tr '\n' ' ')" >&2
  failed=$((failed + 1))
fi

printf '%s\n' "$bad" > "$work/clone/CLAUDE.md"
git -C "$work/clone" add CLAUDE.md
echo 5 > "$work/clone/y.txt"
cases=$((cases + 1))
index_before=$(git -C "$work/clone" ls-files -s); status_before=$(git -C "$work/clone" status --porcelain)
(cd "$work/clone" && .githooks/pre-commit >/dev/null 2>&1) || true
if [ "$(git -C "$work/clone" ls-files -s)" != "$index_before" ] ||
   [ "$(git -C "$work/clone" status --porcelain)" != "$status_before" ] || [ -n "$(ls -A "$TMPDIR")" ]; then
  echo "FAIL index-unchanged: the hook changed the index or the status, or left a temporary file" >&2
  failed=$((failed + 1))
fi
git -C "$work/clone" reset -q
printf '%s\n' "$good" > "$work/clone/CLAUDE.md"
git -C "$work/clone" checkout -q -- y.txt

: > "$work/clone/scripts/lint.txt"
git -C "$work/clone" add scripts/lint.txt
cases=$((cases + 1))
if git -C "$work/clone" commit -q -m empty >/dev/null 2>&1 ||
   [ "$(git -C "$work/clone" rev-parse -q --verify HEAD || true)" != "$before" ]; then
  echo "FAIL empty-input: a commit went through although scripts/lint.txt lists no goal" >&2
  failed=$((failed + 1))
fi

hide=$(mktemp -d "$work/hide.XXXX"); printf 'raise ImportError("hidden")\n' > "$hide/yaml.py"
printf 'G-REPO-NOREPLY\nG-REPO-CLAUDEMD\n# tier 2\nG-REPO-WORKFLOWS\n' > "$work/clone/scripts/lint.txt"
git -C "$work/clone" add scripts/lint.txt
cases=$((cases + 1))
if ! msg=$(env -u GITHUB_ACTIONS PYTHONPATH="$hide" git -C "$work/clone" commit -q -m skip 2>&1 >/dev/null); then
  echo "FAIL skip-shown: a commit was refused although its only tier-2 goal was skipped: $msg" >&2
  failed=$((failed + 1))
elif ! grep -qxF 'goal G-REPO-WORKFLOWS: skipped (need yaml)' <<< "$msg"; then
  echo "FAIL skip-shown: the hook did not show the skipped goal: '$msg'" >&2
  failed=$((failed + 1))
fi

awk '/^all_ids\(\) \{/ { print "goal_G_X_DETAILS() { want_ok \"detail\" bash -c '"'"'echo \"x.c:3: error: the detail\"; exit 1'"'"'; }" } { print }' \
  "$here/goals.sh" > "$work/clone/scripts/goals.sh"
printf 'G-REPO-NOREPLY\nG-X-DETAILS\n' > "$work/clone/scripts/lint.txt"
git -C "$work/clone" add scripts/goals.sh scripts/lint.txt
cases=$((cases + 1))
msg=$(git -C "$work/clone" commit -q -m details 2>&1 >/dev/null || true)
if ! grep -qxF '      | x.c:3: error: the detail' <<< "$msg"; then
  echo "FAIL details-shown: the hook did not show the detail line of the failing goal: '$msg'" >&2
  failed=$((failed + 1))
fi

# fast self-tests of the staged checkers (S1980)
cp "$here/goals.sh" "$here/check-selftests.sh" "$work/clone/scripts/"
printf 'G-REPO-NOREPLY\nG-REPO-CLAUDEMD\n' > "$work/clone/scripts/lint.txt"
printf '#!/bin/sh\necho x\n' > "$work/clone/scripts/check-x.sh"
fast_case() {
  local name=$1 line=$2 test_status=$3 stage=$4 want=$5 want_line=${6:-} msg got head
  printf '%s\n' "$line" > "$work/clone/scripts/selftests.txt"
  printf '#!/bin/sh\necho "FAIL one-case: got x" >&2\necho "x: 1 cases, %s failed"\nexit %s\n' "$test_status" "$test_status" \
    > "$work/clone/scripts/test-check-x.sh"
  chmod +x "$work/clone/scripts/check-x.sh" "$work/clone/scripts/test-check-x.sh"
  git -C "$work/clone" add scripts/goals.sh scripts/check-selftests.sh scripts/lint.txt scripts/selftests.txt scripts/test-check-x.sh
  git -C "$work/clone" -c core.hooksPath=/dev/null commit -q -m "setup $name" >/dev/null 2>&1 || true
  echo "$name" >> "$work/clone/$stage"
  git -C "$work/clone" add "$stage"
  cases=$((cases + 1))
  head=$(git -C "$work/clone" rev-parse HEAD)
  if msg=$(env -u GITHUB_ACTIONS git -C "$work/clone" commit -q -m "$name" 2>&1 >/dev/null); then got=passed; else got=refused; fi
  if [ "$got" != "$want" ] || { [ -n "$want_line" ] && ! grep -qxF -- "$want_line" <<< "$msg"; }; then
    echo "FAIL $name: the commit was $got (want $want)${want_line:+, want the line '$want_line'}: '$msg'" >&2
    failed=$((failed + 1))
  fi
  [ "$got" = refused ] && git -C "$work/clone" reset -q || git -C "$work/clone" reset -q --soft "$head"
}
fast_case fast-selftest-fails 'scripts/check-x.sh fast scripts/test-check-x.sh' 1 scripts/check-x.sh refused 'FAIL one-case: got x'
fast_case fast-selftest-passes 'scripts/check-x.sh fast scripts/test-check-x.sh' 0 scripts/check-x.sh passed
fast_case fast-selftest-not-staged 'scripts/check-x.sh fast scripts/test-check-x.sh' 1 y.txt passed
fast_case fast-selftest-slow-line 'scripts/check-x.sh scripts/test-check-x.sh' 1 scripts/check-x.sh passed
fast_case fast-selftest-goals 'scripts/goals.sh fast scripts/test-check-x.sh' 1 scripts/goals.sh refused 'FAIL one-case: got x'
fast_case fast-selftest-skip-shown 'scripts/check-x.sh !nosuchtool-x fast scripts/test-check-x.sh' 1 scripts/check-x.sh passed \
  'skip: scripts/check-x.sh (need nosuchtool-x)'

# the limit on the commits not pushed (S1978)
printf 'G-REPO-NOREPLY\n' > "$work/clone/scripts/lint.txt"
: > "$work/clone/scripts/selftests.txt"
git -C "$work/clone" add -A
git -C "$work/clone" -c core.hooksPath=/dev/null commit -q -m "setup unpushed" >/dev/null 2>&1 || true
unpushed_case() {
  local name=$1 want=$2 want_line=$3 msg got head
  shift 3
  echo "$name" >> "$work/clone/u.txt"
  git -C "$work/clone" add u.txt
  cases=$((cases + 1))
  head=$(git -C "$work/clone" rev-parse HEAD)
  if msg=$(env "$@" git -C "$work/clone" commit -q -m "$name" 2>&1 >/dev/null); then got=passed; else got=refused; fi
  if [ "$got" != "$want" ] || ! grep -qxF -- "$want_line" <<< "$msg"; then
    echo "FAIL $name: the commit was $got (want $want), want the line '$want_line': '$msg'" >&2
    failed=$((failed + 1))
  fi
  [ "$got" = refused ] && git -C "$work/clone" reset -q || git -C "$work/clone" reset -q --soft "$head"
}
unpushed_case unpushed-no-upstream passed "pre-commit: no upstream; the count of commits not pushed is not checked" X=1
git init -q --bare "$work/remote.git"
git -C "$work/clone" remote add origin "$work/remote.git"
git -C "$work/clone" push -q -u origin main 2>/dev/null
for i in $(seq 1 30); do git -C "$work/clone" -c core.hooksPath=/dev/null commit -q --allow-empty -m "local $i"; done
unpushed_case unpushed-30 passed "" X=1
git -C "$work/clone" -c core.hooksPath=/dev/null commit -q --allow-empty -m "local 31"
unpushed_case unpushed-31 refused "pre-commit: 31 commits are not pushed (limit 30); push them, or commit with OZEN_UNPUSHED_OK=1" X=1
unpushed_case unpushed-ok passed "pre-commit: 31 commits are not pushed; going on with OZEN_UNPUSHED_OK=1" OZEN_UNPUSHED_OK=1
git -C "$work/clone" config ozen.maintainer false
unpushed_case unpushed-contributor passed "" X=1

echo "pre-commit: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
