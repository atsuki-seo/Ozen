#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
top=$(cd "$here/.." && pwd)
mkdir -p "$top/build"
work=$(mktemp -d "$top/build/test-pre-commit.XXXX")
trap 'rm -rf "$work"' EXIT

nr=146819854+atsuki-seo@users.noreply.github.com
export HOME="$work/home" GIT_CONFIG_NOSYSTEM=1
mkdir -p "$HOME"

cases=0
failed=0

git init -q -b main "$work/clone"
mkdir -p "$work/clone/scripts" "$work/clone/.githooks"
cp "$here/goals.sh" "$work/clone/scripts/goals.sh"
printf 'G-REPO-NOREPLY\n' > "$work/clone/scripts/lint.txt"
cp -p "$top/.githooks/pre-commit" "$work/clone/.githooks/pre-commit"
git -C "$work/clone" config core.hooksPath .githooks
git -C "$work/clone" config user.name t
git -C "$work/clone" config user.email "$nr"
git -C "$work/clone" add -A
git -C "$work/clone" -c core.hooksPath=/dev/null commit -q -m base

echo y > "$work/clone/y.txt"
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
: > "$work/clone/scripts/lint.txt"
cases=$((cases + 1))
if git -C "$work/clone" commit -q -m empty >/dev/null 2>&1 ||
   [ "$(git -C "$work/clone" rev-parse -q --verify HEAD || true)" != "$before" ]; then
  echo "FAIL empty-input: a commit went through although scripts/lint.txt lists no goal" >&2
  failed=$((failed + 1))
fi

echo "pre-commit: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
