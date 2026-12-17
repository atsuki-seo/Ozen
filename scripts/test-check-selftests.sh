#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-selftests.sh"

cases=0
failed=0
unset GITHUB_ACTIONS OZEN_CI_SKIPS_OK

new_repo() {
  local dir
  dir=$(mktemp -d)
  git -C "$dir" init -q
  mkdir -p "$dir/scripts"
  printf '%s\n' "$dir"
}

script() {
  printf '#!/bin/sh\n[ "${1:-}" = empty-input ] && exit 1\nexit %s\n' "$3" > "$1/$2"
  chmod +x "$1/$2"
}

expect() {
  local name=$1 repo=$2 want_last=$3 want_status=$4 got got_status
  shift 4
  cases=$((cases + 1))
  set +e
  git -C "$repo" add -A
  got=$("$checker" --root "$repo" "$@" 2>/dev/null | tail -n 1)
  got_status=$?
  set -e
  if [ "$got" != "$want_last" ] || [ "$got_status" -ne "$want_status" ]; then
    echo "FAIL $name: got '$got' (status $got_status), want '$want_last' (status $want_status)" >&2
    failed=$((failed + 1))
  fi
  rm -rf "$repo"
}

r=$(new_repo)
script "$r" scripts/check-a.sh 0; script "$r" scripts/test-check-a.sh 0
printf 'scripts/check-a.sh scripts/test-check-a.sh\n' > "$r/scripts/selftests.txt"
expect all-pass "$r" "selftests: 1 scripts, 0 without test, 0 without empty-input, 0 excused, 0 failed, 0 skipped" 0

r=$(new_repo)
script "$r" scripts/check-a.sh 0; script "$r" scripts/run-b.sh 0; script "$r" scripts/test-check-a.sh 0
printf 'scripts/check-a.sh scripts/test-check-a.sh\n' > "$r/scripts/selftests.txt"
expect unlisted-script "$r" "selftests: 2 scripts, 1 without test, 0 without empty-input, 0 excused, 0 failed, 0 skipped" 1

skip_repo() {
  local r; r=$(new_repo)
  script "$r" scripts/check-a.sh 0; script "$r" scripts/test-check-a.sh 0
  printf 'scripts/check-a.sh !nosuchtool-x scripts/test-check-a.sh\n' > "$r/scripts/selftests.txt"
  printf '%s\n' "$r"
}
SKIPPED="selftests: 1 scripts, 0 without test, 0 without empty-input, 0 excused, 0 failed, 1 skipped"
GITHUB_ACTIONS=true expect ci-skip-fails "$(skip_repo)" "$SKIPPED" 1
GITHUB_ACTIONS=true OZEN_CI_SKIPS_OK=1 expect ci-skip-ok "$(skip_repo)" "$SKIPPED" 0

# A line of selftest-exceptions.txt is KIND PATH REASON and at least 3 words; a line that excuses nothing is stale.
exc_repo() {
  local r; r=$(new_repo)
  script "$r" scripts/check-a.sh 0; script "$r" scripts/test-check-a.sh 0; script "$r" scripts/run-b.sh 0
  printf 'scripts/check-a.sh scripts/test-check-a.sh\n' > "$r/scripts/selftests.txt"
  printf '# KIND PATH REASON WORDS\n%s\n' "$1" > "$r/scripts/selftest-exceptions.txt"
  printf '%s\n' "$r"
}
expect reason-three-words "$(exc_repo 'coverage scripts/run-b.sh helper runs the fixture')" \
  "selftests: 1 scripts, 0 without test, 0 without empty-input, 1 excused, 0 failed, 0 skipped" 0
expect reason-two-words "$(exc_repo 'coverage scripts/run-b.sh helper runs fixtures')" \
  "selftests: 2 scripts, 1 without test, 0 without empty-input, 0 excused, 1 failed, 0 skipped" 1
expect reason-kind-only "$(exc_repo 'coverage scripts/run-b.sh helper')" \
  "selftests: 2 scripts, 1 without test, 0 without empty-input, 0 excused, 1 failed, 0 skipped" 1
r=$(exc_repo 'empty-input scripts/test-check-a.sh frozen its checker takes no input')
sed -i 's/empty-input/nothing/' "$r/scripts/test-check-a.sh"
expect excused-empty-input "$r" "selftests: 2 scripts, 1 without test, 0 without empty-input, 1 excused, 0 failed, 0 skipped" 1
expect stale-selftest-exceptions "$(exc_repo 'coverage scripts/check-a.sh helper but it has a self-test')" \
  "selftests: 2 scripts, 1 without test, 0 without empty-input, 0 excused, 1 failed, 0 skipped" 1
expect stale-selftest-exceptions-not-runnable "$(exc_repo 'coverage scripts/test-check-a.sh test is not a runnable file')" \
  "selftests: 2 scripts, 1 without test, 0 without empty-input, 0 excused, 1 failed, 0 skipped" 1
expect stale-selftest-exceptions-empty-input "$(exc_repo 'empty-input scripts/test-check-a.sh frozen but it has the case')" \
  "selftests: 2 scripts, 1 without test, 0 without empty-input, 0 excused, 1 failed, 0 skipped" 1
r=$(exc_repo 'empty-input scripts/run-b.sh frozen but no line tests with it')
sed -i 's/empty-input/nothing/' "$r/scripts/run-b.sh"
expect stale-selftest-exceptions-empty-input-not-a-test "$r" \
  "selftests: 2 scripts, 1 without test, 0 without empty-input, 0 excused, 1 failed, 0 skipped" 1
r=$(exc_repo 'coverage scripts/run-b.sh helper runs the fixture')
git -C "$r" add -A
msgs=$("$checker" --root "$r" 2>&1 >/dev/null || true)
[ -z "$msgs" ] || { echo "FAIL excused-quiet: a used line printed '$msgs'" >&2; failed=$((failed + 1)); }
cases=$((cases + 1)); rm -rf "$r"
r=$(exc_repo 'coverage scripts/check-a.sh helper but it has a self-test')
git -C "$r" add -A
msgs=$("$checker" --root "$r" 2>&1 >/dev/null || true)
grep -qx 'stale: scripts/selftest-exceptions.txt:2: scripts/check-a.sh has a line in scripts/selftests.txt' <<< "$msgs" ||
  { echo "FAIL stale-selftest-exceptions-message: no stale line" >&2; failed=$((failed + 1)); }
cases=$((cases + 1)); rm -rf "$r"

r=$(new_repo)
expect empty-input "$r" "selftests: 0 scripts, 0 without test, 0 without empty-input, 0 excused, 0 failed, 0 skipped" 1

echo "test-check-selftests: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
