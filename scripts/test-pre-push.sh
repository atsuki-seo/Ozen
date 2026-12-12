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
other=me@personal; other=$other.test
clone=$work/clone
g() { git -C "$clone" "$@"; }

cases=0
failed=0

git init -q --bare "$work/remote.git"
git init -q -b main "$clone"
mkdir -p "$clone/scripts" "$clone/.githooks"
mkdir -p "$clone/ci"
cp "$here/goals.sh" "$here/goals.py" "$here/rulelib.py" "$here/rules_repo.py" "$here/rc-third-party.txt" \
  "$here/email-allowed.txt" "$here/check-push-range.sh" "$here/base-tools.txt" "$clone/scripts/"
grep -E '^G-REPO-(NOREPLY|NO-THIRD-PARTY)	' "$top/ci/goals.tsv" > "$clone/ci/goals.tsv"
cp -p "$top/.githooks/pre-push" "$clone/.githooks/pre-push"
printf 'notes\n' > "$clone/notes.txt"
g config core.hooksPath .githooks
g config user.name t
g config user.email "$nr"
g remote add origin "$work/remote.git"
g add -A
g commit -q -m base

remote_refs() { git -C "$work/remote.git" for-each-ref --format='%(refname) %(objectname)'; }

# push_case NAME pass|refuse: pushes main through the hook.
push_case() {
  local name=$1 want=$2 before st
  cases=$((cases + 1))
  before=$(remote_refs)
  set +e
  g push -q origin main >/dev/null 2>&1
  st=$?
  set -e
  if [ "$want" = pass ] && { [ "$st" -ne 0 ] || [ "$(remote_refs)" = "$before" ]; }; then
    echo "FAIL $name: the push was refused" >&2
    failed=$((failed + 1))
  elif [ "$want" = refuse ] && { [ "$st" -eq 0 ] || [ "$(remote_refs)" != "$before" ]; }; then
    echo "FAIL $name: the push went through" >&2
    failed=$((failed + 1))
  fi
}

push_case clean-push pass

echo x >> "$clone/notes.txt"
g add notes.txt
g -c user.email="$other" commit -q -m "other address"
push_case other-address-push refuse

cases=$((cases + 1))
set +e
out=$(cd "$clone" && .githooks/pre-push origin "$work/remote.git" 2>&1 < /dev/null)
st=$?
set -e
if [ "$st" -ne 1 ] || ! grep -qxF 'pre-push: no refs on input' <<< "$out"; then
  echo "FAIL empty-input: status $st (want 1) in: $out" >&2
  failed=$((failed + 1))
fi

echo "pre-push: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
