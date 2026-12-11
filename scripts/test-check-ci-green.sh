#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
unset OZEN_CI_UNKNOWN_OK
cases=0
failed=0

mkdir -p "$work/bin" "$work/gh"
cat > "$work/bin/gh" <<'SH'
#!/bin/sh
echo "$*" >> "$FAKE_GH/calls"
case "$1 $2" in
  "run list")
    [ -f "$FAKE_GH/error" ] && { echo "gh: HTTP 502" >&2; exit 1; }
    if [ -f "$FAKE_GH/later.json" ] && [ -f "$FAKE_GH/listed" ]; then cat "$FAKE_GH/later.json"; else cat "$FAKE_GH/runs.json"; fi
    touch "$FAKE_GH/listed" ;;
  "run view") [ -f "$FAKE_GH/view-error" ] && { echo "gh: HTTP 502" >&2; exit 1; }
    cat "$FAKE_GH/jobs-$3.json" 2>/dev/null || echo '{"jobs": []}' ;;
  *) echo "fake gh: $*" >&2; exit 2 ;;
esac
SH
chmod +x "$work/bin/gh"
export PATH="$work/bin:$PATH" FAKE_GH="$work/gh"

repo=$work/repo
git init -q -b main "$repo"
g() { git -C "$repo" -c user.name=t -c user.email=t@example.invalid "$@"; }
g commit -q --allow-empty -m base
base=$(g rev-parse HEAD)
g commit -q --allow-empty -m "Fix the build" -m "CI-Fix: 300"
g commit -q --allow-empty -m "Another change"

run() { printf '{"databaseId": %s, "headSha": "sha%s", "status": "%s", "conclusion": "%s", "event": "%s", "displayTitle": "%s"}' "$@"; }
runs() { local IFS=,; printf '[%s]\n' "$*" > "$work/gh/runs.json"; }
jobs() { printf '{"jobs": [%s]}\n' "$2" > "$work/gh/jobs-$1.json"; }
job() { printf '{"name": "%s", "conclusion": "%s"}' "$1" "$2"; }

expect() {
  local name=$1 want_status=$2 want_line=$3 out st
  shift 3
  cases=$((cases + 1))
  out=$(cd "$repo" && "$@" 2>&1)
  st=$?
  if [ "$st" -ne "$want_status" ] || ! grep -qxF -- "$want_line" <<< "$out"; then
    echo "FAIL $name: status $st (want $want_status), want the line '$want_line' in:" >&2
    sed 's/^/  /' <<< "$out" >&2
    failed=$((failed + 1))
  fi
}
check() { "$here/check-ci-green.sh" --main --range "$base..HEAD"; }
rm -f "$work/gh"/*

runs "$(run 101 101 completed success push 'Change one')"
expect green 0 "main is green: run 101 of sha101" check

runs "$(run 102 102 completed failure push 'Change two')" "$(run 101 101 completed success push 'Change one')"
jobs 102 "$(job linux failure),$(job checks success)"
expect red 1 "main is red: run 102 of sha102 failed: linux" check
expect red-message 1 "push only a fix, with the trailer 'CI-Fix: 102'" check

runs "$(run 103 103 in_progress '' push 'Change three')" "$(run 101 101 completed success push 'Change one')"
expect in-progress-skipped 0 "main is green: run 101 of sha101" check

runs "$(run 104 104 completed cancelled push 'Change four')" "$(run 101 101 completed success push 'Change one')"
jobs 104 "$(job linux cancelled),$(job checks skipped)"
expect cancelled-no-failure-skipped 0 "main is green: run 101 of sha101" check

runs "$(run 105 105 completed cancelled push 'Change five')" "$(run 101 101 completed success push 'Change one')"
jobs 105 "$(job linux failure),$(job checks cancelled)"
expect cancelled-with-failure-red 1 "main is red: run 105 of sha105 failed: linux" check

runs "$(run 300 300 completed failure push 'Change')"
jobs 300 "$(job checks failure)"
expect red-with-trailer 0 "main is red: run 300 of sha300 failed: checks; a commit of the push has CI-Fix: 300" check

runs "$(run 301 301 completed failure push 'Change')" "$(run 300 300 completed failure push 'Change')"
jobs 301 "$(job checks failure)"
expect red-old-trailer 1 "push only a fix, with the trailer 'CI-Fix: 301'" check

g commit -q --allow-empty -m "Fix again" -m "CI-Fix: 302"
g commit -q --allow-empty -m "Then more"
runs "$(run 302 302 completed failure push 'Change')"
jobs 302 "$(job linux failure)"
expect red-trailer-in-second-commit 0 "main is red: run 302 of sha302 failed: linux; a commit of the push has CI-Fix: 302" check

runs "$(run 101 101 completed success push 'Change one')" "$(run 401 401 completed failure schedule 'ci')"
jobs 401 "$(job fuzz failure),$(job ios success)"
expect main-schedule-red 1 "main is red: run 401 of sha401 (schedule) failed: fuzz" check

runs "$(run 101 101 completed success push 'Change one')" "$(run 302 302 completed failure schedule 'ci')"
jobs 302 "$(job android failure)"
expect main-schedule-red-fixed 0 "main is red: run 302 of sha302 (schedule) failed: android; a commit of the push has CI-Fix: 302" check

runs "$(run 101 101 completed success push 'Change one')" "$(run 402 402 completed failure workflow_dispatch 'ci fail_job=none')"
jobs 402 "$(job platforms failure)"
expect main-dispatch-red 1 "main is red: run 402 of sha402 (workflow_dispatch) failed: platforms" check

runs "$(run 102 102 completed failure push 'Change two')" "$(run 403 403 completed success schedule 'ci')"
jobs 102 "$(job linux failure)"
expect main-push-red-schedule-green 1 "main is red: run 102 of sha102 failed: linux" check

runs "$(run 101 101 completed success push 'Change one')" "$(run 404 404 completed failure workflow_dispatch 'ci fail_job=linux')" \
  "$(run 405 405 completed success schedule 'ci')"
jobs 404 "$(job linux failure)"
expect main-fail-job-red 0 "main is green: run 405 of sha405 (schedule)" check

runs "$(run 101 101 completed success push 'Change one')"
: > "$work/gh/error"
expect gh-error 1 "unknown: gh run list failed: gh: HTTP 502" check
OZEN_CI_UNKNOWN_OK=1 expect unknown-ok 0 "going on without the CI result" check
rm -f "$work/gh/error"

nogh=$(mktemp -d)
for d in ${PATH//:/ }; do
  for f in "$d"/*; do
    b=${f##*/}
    [ -x "$f" ] && [ ! -e "$nogh/$b" ] && [ "$b" != gh ] && ln -s "$f" "$nogh/$b"
  done
done
PATH=$nogh expect gh-missing 1 "unknown: gh not found" check
rm -rf "$nogh"

runs
expect empty-input 1 "unknown: no decisive push run of ci.yml on main" check

runs "$(run 101 101 completed success push 'Change one')"
cases=$((cases + 1))
start=$(date +%s%N)
(cd "$repo" && check) > /dev/null 2>&1
ms=$(( ($(date +%s%N) - start) / 1000000 ))
if [ "$ms" -gt 10000 ]; then
  echo "FAIL time: the check took $ms ms, want at most 10000" >&2
  failed=$((failed + 1))
fi

expect usage 2 "usage: $here/check-ci-green.sh --main --range RANGE... | --sha SHA --ref REF --wait SECONDS" "$here/check-ci-green.sh" --main

# the arguments of gh, a failed gh run view
runs "$(run 101 101 completed success push 'Change one')"
: > "$work/gh/calls"
(cd "$repo" && check) > /dev/null 2>&1
cases=$((cases + 1))
if ! grep -qE '^run list (.* )?--workflow ci\.yml( |$)' "$work/gh/calls" || ! grep -qE '^run list (.* )?--branch main( |$)' "$work/gh/calls"; then
  echo "FAIL gh-args-main: $(tr '\n' ';' < "$work/gh/calls")" >&2
  failed=$((failed + 1))
fi
runs "$(run 105 105 completed cancelled push 'Change five')" "$(run 101 101 completed success push 'Change one')"
: > "$work/gh/view-error"
expect gh-view-error 1 "unknown: gh run view 105 failed: gh: HTTP 502" check
rm -f "$work/gh/view-error"

# --sha (S1947, S1971)
srun() { printf '{"databaseId": %s, "headSha": "%s", "headBranch": "%s", "status": "%s", "conclusion": "%s", "event": "push", "displayTitle": "x"}' "$@"; }
sha() { "$here/check-ci-green.sh" --sha "$1" --ref "$2" --wait "${3:-0}"; }
runs "$(srun 501 abc main completed success)" "$(srun 500 def main completed failure)"
expect sha-success 0 "ci.yml run 501 of abc on main succeeded" sha abc refs/heads/main
expect sha-failure 1 "ci.yml run 500 of def on main ended with failure" sha def refs/heads/main
runs "$(srun 502 abc main completed cancelled)"
expect sha-cancelled 1 "ci.yml run 502 of abc on main ended with cancelled" sha abc refs/heads/main
runs "$(srun 503 abc main in_progress '')"
expect sha-timeout 1 "no finished ci.yml run of abc on main within 0 s" sha abc refs/heads/main 0
runs "$(srun 504 abc main completed success)" "$(srun 505 abc v9.9.9 completed failure)" "$(srun 506 abc v9.9.9 completed success)"
expect sha-tag-ref 1 "ci.yml run 505 of abc on v9.9.9 ended with failure" sha abc refs/tags/v9.9.9
runs "$(srun 506 abc v9.9.9 completed success)"
expect sha-tag-ref-success 0 "ci.yml run 506 of abc on v9.9.9 succeeded" sha abc refs/tags/v9.9.9
runs "$(srun 504 abc main completed success)"
expect sha-other-ref 1 "no finished ci.yml run of abc on v9.9.9 within 0 s" sha abc refs/tags/v9.9.9
: > "$work/gh/calls"
sha abc refs/tags/v9.9.9 > /dev/null 2>&1
cases=$((cases + 1))
if ! grep -qE '^run list (.* )?--event push( |$)' "$work/gh/calls" || ! grep -qE '^run list (.* )?--workflow ci\.yml( |$)' "$work/gh/calls"; then
  echo "FAIL gh-args-sha: $(tr '\n' ';' < "$work/gh/calls")" >&2
  failed=$((failed + 1))
fi
runs "$(srun 507 abc main in_progress '')"
srun 507 abc main completed success > "$work/gh/later.json.1"; printf '[%s]\n' "$(cat "$work/gh/later.json.1")" > "$work/gh/later.json"
rm -f "$work/gh/listed"
OZEN_CI_POLL=1 expect sha-wait-then-success 0 "ci.yml run 507 of abc on main succeeded" sha abc refs/heads/main 30
rm -f "$work/gh/later.json" "$work/gh/listed"

echo "test-check-ci-green: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
