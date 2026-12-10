#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
top=$(cd "$here/.." && pwd)
mkdir -p "$top/build"
wt=$(mktemp -d "$top/build/test-bump-version.XXXX")
rmdir "$wt"
git -C "$top" worktree add -q --detach "$wt" HEAD
trap 'git -C "$top" worktree remove --force "$wt"' EXIT

cases=0
failed=0

check() {
  local name=$1 cond=$2
  cases=$((cases + 1))
  if ! (eval "$cond"); then
    echo "FAIL $name: $cond" >&2
    failed=$((failed + 1))
  fi
}

for bad in 1.2 v1.2.3 1.2.3.4 1.2.x ""; do
  set +e
  "$wt/scripts/bump-version.sh" "$bad" > /dev/null 2>&1
  status=$?
  set -e
  check "bad-argument '$bad'" "[ $status -eq 2 ] && [ -z \"\$(git -C '$wt' status --porcelain)\" ]"
done
set +e
"$wt/scripts/bump-version.sh" > /dev/null 2>&1
status=$?
set -e
check empty-input "[ $status -eq 2 ] && [ -z \"\$(git -C '$wt' status --porcelain)\" ]"

"$wt/scripts/bump-version.sh" 0.9.9 > /dev/null
check changed-files "[ \"\$(git -C '$wt' status --porcelain | LC_ALL=C sort | tr '\n' ' ')\" = ' M VERSION  M cli/README.md  M stdlib/package.ozen ' ]"
check version-file "[ \"\$(cat '$wt/VERSION')\" = 0.9.9 ]"
check stdlib-version "grep -qx '  version: \"0.9.9\"' '$wt/stdlib/package.ozen'"
check readme-std-version "grep -qx '  std: \"0.9.9\"' '$wt/cli/README.md'"
check std-version-check "grep -q 'std: \"0.99.0\"' '$wt/tests/golden/bundle/std-version-check.ozen'"
git -C "$wt" -c user.name=t -c user.email=146819854+atsuki-seo@users.noreply.github.com -c core.hooksPath=/dev/null \
  commit -q -am "bump to 0.9.9"

goal_case() {
  local name=$1 goal=$2 out
  cases=$((cases + 1))
  if ! out=$("$wt/scripts/goals.sh" --root "$wt" "$goal" 2>&1); then
    echo "FAIL $name: $goal failed:" >&2
    sed 's/^/  /' <<< "$out" >&2
    failed=$((failed + 1))
  fi
}

(cd "$wt" && scripts/build-core.sh > /dev/null 2>&1)
for g in G-CORE-GOLDEN G-CLI-TESTS G-REPO-VERSION G-DOCS-EXAMPLES; do
  goal_case "bumped $g" "$g"
done

echo 9.9.8 > "$wt/VERSION"
shown=$( (cases=0 failed=0; goal_case probe G-REPO-VERSION) 2>&1 >/dev/null || true)
git -C "$wt" checkout -q -- VERSION
check goal-output-shown "grep -q \"^  FAIL  ozen --version: got 'ozen 0.9.9', want 'ozen 9.9.8'\$\" <<< \"\$shown\""

echo "bump-version: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
