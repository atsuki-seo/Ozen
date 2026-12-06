#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
top=$(cd "$here/.." && pwd)
mkdir -p "$top/build"
work=$(mktemp -d "$top/build/test-pre-push.XXXX")
trap 'rm -rf "$work"' EXIT

nr=146819854+atsuki-seo@users.noreply.github.com
export HOME="$work/home" GIT_CONFIG_NOSYSTEM=1
mkdir -p "$HOME"

cases=0
failed=0

git init -q --bare "$work/remote.git"
git init -q -b main "$work/clone"
mkdir -p "$work/clone/scripts" "$work/clone/.githooks"
cp "$here/goals.sh" "$here/rc-third-party.txt" "$here/email-allowed.txt" "$work/clone/scripts/"
cp -p "$top/.githooks/pre-push" "$work/clone/.githooks/pre-push"
git -C "$work/clone" config core.hooksPath .githooks
git -C "$work/clone" config user.name t
git -C "$work/clone" config user.email "$nr"
git -C "$work/clone" remote add origin "$work/remote.git"
git -C "$work/clone" add -A
git -C "$work/clone" commit -q -m base

cases=$((cases + 1))
if ! git -C "$work/clone" push -q origin main >/dev/null 2>&1; then
  echo "FAIL noreply-push: a push of a noreply commit was refused" >&2
  failed=$((failed + 1))
fi
before=$(git -C "$work/remote.git" rev-parse -q --verify main || true)

echo x > "$work/clone/x.txt"
git -C "$work/clone" add x.txt
git -C "$work/clone" -c user.email=someone@example.org commit -q -m other
cases=$((cases + 1))
if git -C "$work/clone" push -q origin main >/dev/null 2>&1 ||
   [ "$(git -C "$work/remote.git" rev-parse -q --verify main || true)" != "$before" ]; then
  echo "FAIL other-address-push: a push of a commit with another address went through" >&2
  failed=$((failed + 1))
fi

git -C "$work/clone" reset -q --hard "$before"
sed -n '1s/\\b//gp' "$here/rc-third-party.txt" > "$work/clone/notes.txt"
git -C "$work/clone" add notes.txt
git -C "$work/clone" commit -q -m notes
cases=$((cases + 1))
if git -C "$work/clone" push -q origin main >/dev/null 2>&1 ||
   [ "$(git -C "$work/remote.git" rev-parse -q --verify main || true)" != "$before" ]; then
  echo "FAIL third-party-push: a push of a file with a third-party name went through" >&2
  failed=$((failed + 1))
fi

git init -q -b main "$work/empty"
mkdir -p "$work/empty/scripts" "$work/empty/.githooks"
cp "$here/goals.sh" "$work/empty/scripts/goals.sh"
cp -p "$top/.githooks/pre-push" "$work/empty/.githooks/pre-push"
git -C "$work/empty" config user.email "$nr"
cases=$((cases + 1))
if (cd "$work/empty" && .githooks/pre-push origin "$work/remote.git" < /dev/null >/dev/null 2>&1); then
  echo "FAIL empty-input: the hook passed in a repository without commits" >&2
  failed=$((failed + 1))
fi

echo "pre-push: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
