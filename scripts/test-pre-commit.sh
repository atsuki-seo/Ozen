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
clone=$work/clone
g() { git -C "$clone" "$@"; }

cases=0
failed=0

git init -q -b main "$clone"
mkdir -p "$clone/scripts" "$clone/.githooks"
mkdir -p "$clone/ci"
cp "$here/goals.sh" "$here/goals.py" "$here/rulelib.py" "$here/rules_repo.py" "$here/rules_docs.py" \
  "$here/cli_flags.py" "$here/base-tools.txt" "$here/email-allowed.txt" "$clone/scripts/"
grep -E '^G-REPO-(NOREPLY|CLAUDEMD)	' "$top/ci/goals.tsv" > "$clone/ci/goals.tsv"
printf 'Documents under docs/ are written in English, not Japanese.\n' > "$clone/CLAUDE.md"
echo 1 > "$clone/y.txt"
cp -p "$top/.githooks/pre-commit" "$clone/.githooks/pre-commit"
g config core.hooksPath .githooks
g config user.name t
g config user.email "$nr"
g config ozen.maintainer true
g add -A
g -c core.hooksPath=/dev/null commit -q -m base

echo 2 > "$clone/y.txt"
g add y.txt
cases=$((cases + 1))
if ! g commit -q -m clean >/dev/null 2>&1; then
  echo "FAIL clean-passes: a commit was refused although the lint goals pass" >&2
  failed=$((failed + 1))
fi
before=$(g rev-parse HEAD)

echo x > "$clone/x.txt"
g add x.txt
g config user.email someone@example.org
cases=$((cases + 1))
msg=$(g commit -q -m other 2>&1 >/dev/null || true)
if [ "$(g rev-parse HEAD)" != "$before" ] || ! grep -q 'FAIL  local user\.email' <<< "$msg"; then
  echo "FAIL lint-fails: the commit went through, or the message did not name the failing check: '$msg'" >&2
  failed=$((failed + 1))
fi
g config user.email "$nr"

: > "$clone/ci/goals.tsv"
g add ci/goals.tsv
cases=$((cases + 1))
if g commit -q -m empty >/dev/null 2>&1 || [ "$(g rev-parse HEAD)" != "$before" ]; then
  echo "FAIL empty-input: a commit went through although ci/goals.tsv lists no goal" >&2
  failed=$((failed + 1))
fi

g checkout -q HEAD -- ci/goals.tsv
NOTICE='^pre-commit: the lint took [0-9]+ ms, over the budget of %s ms; move a goal to lint2 or CI \(docs/gates\.md\)$'
# budget NAME BUDGET WANT-NOTICE(yes|no): commits one change with OZEN_LINT_BUDGET_MS=BUDGET (empty: unset)
budget() {
  local name=$1 b=$2 want=$3 msg st before re
  cases=$((cases + 1))
  before=$(g rev-parse HEAD)
  echo "$name" > "$clone/y.txt"
  g add -A
  set +e
  if [ -n "$b" ]; then msg=$(OZEN_LINT_BUDGET_MS=$b g commit -q -m "$name" 2>&1 >/dev/null); else msg=$(g commit -q -m "$name" 2>&1 >/dev/null); fi
  st=$?
  set -e
  # shellcheck disable=SC2059
  re=$(printf "$NOTICE" "${b:-10000}")
  if [ "$st" -ne 0 ] || [ "$(g rev-parse HEAD)" = "$before" ]; then
    echo "FAIL $name: the commit was refused (status $st): $(tr '\n' ';' <<< "$msg")" >&2
    failed=$((failed + 1))
  elif [ "$want" = yes ] && ! grep -qE -- "$re" <<< "$msg"; then
    echo "FAIL $name: no notice /$re/ in: $(tr '\n' ';' <<< "$msg")" >&2
    failed=$((failed + 1))
  elif [ "$want" = no ] && grep -q 'over the budget' <<< "$msg"; then
    echo "FAIL $name: a notice within the budget: $(tr '\n' ';' <<< "$msg")" >&2
    failed=$((failed + 1))
  fi
}
printf '#!/bin/sh\nsleep 0.3\necho "slow: 1 items, 0 failed"\n' > "$clone/scripts/slow.sh"
chmod +x "$clone/scripts/slow.sh"
printf 'G-X-SLOW\tlint\tall\t-\tscripts/slow.sh\t^slow: ([0-9]+) items, 0 failed$\t-\n' >> "$clone/ci/goals.tsv"
budget budget-notice 100 yes
printf '#!/bin/sh\necho "lint: 2 goals, 500 ms"\n' > "$clone/scripts/goals.sh"
budget budget-over-by-one 499 yes
budget budget-exact 500 no
cp "$here/goals.sh" "$clone/scripts/goals.sh"
budget budget-quiet "" no

echo "pre-commit: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
