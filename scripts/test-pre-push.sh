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
printf '# REGEX<TAB>REASON\n/fixture-hom[e]/\tthe fixture home folder\nfixture-revie[w]\tthe fixture review folder\n' \
  > "$clone/scripts/personal-patterns.txt"
grep -E '^G-REPO-(NOREPLY|NO-THIRD-PARTY|PUBLIC)	' "$top/ci/goals.tsv" > "$clone/ci/goals.tsv"
cp -p "$top/.githooks/pre-push" "$clone/.githooks/pre-push"
printf 'notes\n' > "$clone/notes.txt"
g config core.hooksPath .githooks
g config user.name t
g config user.email "$nr"
g remote add origin "$work/remote.git"
g add -A
g commit -q -m base

remote_refs() { git -C "$work/remote.git" for-each-ref --format='%(refname) %(objectname)'; }

# push_case NAME pass|refuse [OUTPUT-REGEX]: pushes main through the hook; returns 1 when the case failed.
push_case() {
  local name=$1 want=$2 re=${3-} before st out
  cases=$((cases + 1))
  before=$(remote_refs)
  set +e
  out=$(g push -q origin main 2>&1)
  st=$?
  set -e
  if [ "$want" = pass ] && { [ "$st" -ne 0 ] || [ "$(remote_refs)" = "$before" ]; }; then
    echo "FAIL $name: the push was refused: $(tr '\n' ';' <<< "$out")" >&2
  elif [ "$want" = refuse ] && { [ "$st" -eq 0 ] || [ "$(remote_refs)" != "$before" ]; }; then
    echo "FAIL $name: the push went through" >&2
  elif [ -n "$re" ] && ! grep -qE -- "$re" <<< "$out"; then
    echo "FAIL $name: no line /$re/ in: $(tr '\n' ';' <<< "$out")" >&2
  else
    return 0
  fi
  failed=$((failed + 1))
  return 1
}
reset_to_remote() { g reset -q --hard "$(git -C "$work/remote.git" rev-parse main)"; }

push_case clean-push pass || true

export OZEN_TEST_MARK=$work/mark
printf '#!/bin/sh\ntouch "$OZEN_TEST_MARK"\necho "mark: 1 items"\n' > "$clone/scripts/mark.sh"
chmod +x "$clone/scripts/mark.sh"
printf 'G-HOOK-MARK\tprepush\tall\t-\tscripts/mark.sh\t^mark: ([1-9][0-9]*) items$\t-\n' >> "$clone/ci/goals.tsv"
g add -A
g commit -q -m "a goal of the gate prepush"
if push_case prepush-goals pass &&
   { [ ! -e "$OZEN_TEST_MARK" ] || grep -qE 'G-[A-Z0-9]+-[A-Z0-9]' "$clone/.githooks/pre-push"; }; then
  echo "FAIL prepush-goals: the hook did not run the goal of the gate prepush, or names a goal" >&2
  failed=$((failed + 1))
fi
reset_to_remote

personal=/fixture-hom; personal=${personal}e/someone
sed -i '/^\/fixture-hom/d' "$clone/scripts/personal-patterns.txt"
printf 'read %s/notes\n' "$personal" >> "$clone/notes.txt"
g add -A
g commit -q -m "a weaker list of personal patterns"
push_case remote-patterns refuse ': a personal path: read ' || true
reset_to_remote

printf '#!/bin/sh\necho "mark: 1 items"\nexit 1\n' > "$clone/scripts/mark.sh"
sed -i '/^G-HOOK-MARK	/d' "$clone/ci/goals.tsv"
printf 'G-HOOK-MARK\tlint\tall\t-\tscripts/mark.sh\t^mark: ([1-9][0-9]*) items$\t-\n' >> "$clone/ci/goals.tsv"
g add -A
g commit -q -m "drop the gate prepush of a failing goal"
push_case prepush-gate-dropped refuse '^goal G-HOOK-MARK: FAIL' || true
reset_to_remote

echo x >> "$clone/notes.txt"
g add notes.txt
g -c user.email="$other" commit -q -m "other address"
push_case other-address-push refuse || true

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
