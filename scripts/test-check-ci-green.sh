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
case "$1 $2" in
  "run list")
    wf=""
    prev=""
    for a in "$@"; do
      [ "$prev" = --workflow ] && wf=$a
      prev=$a
    done
    if [ "$wf" = agents.yml ]; then
      if [ -f "$FAKE_GH/agents.json" ]; then cat "$FAKE_GH/agents.json"
      else printf '[{"databaseId": 1, "headSha": "sha1", "status": "completed", "conclusion": "success", "event": "push", "displayTitle": "agents"}]\n'
      fi
    else
      cat "$FAKE_GH/runs.json"
    fi
    ;;
  "run view")
    id=$3
    if [ -f "$FAKE_GH/jobs-$id.json" ]; then cat "$FAKE_GH/jobs-$id.json"
    else printf '{"jobs": [{"name": "linux", "conclusion": "failure"}]}\n'
    fi
    ;;
  *) echo "fake gh: $*" >&2; exit 2 ;;
esac
SH
chmod +x "$work/bin/gh"
export PATH="$work/bin:$PATH" FAKE_GH="$work/gh"

repo=$work/repo
git init -q -b main "$repo"
git -C "$repo" -c user.name=t -c user.email=t@example.invalid commit -q --allow-empty -m base
base=$(git -C "$repo" rev-parse HEAD)
git -C "$repo" -c user.name=t -c user.email=t@example.invalid commit -q --allow-empty -m "Another change"

run() { printf '{"databaseId": %s, "headSha": "sha%s", "status": "%s", "conclusion": "%s", "event": "%s", "displayTitle": "%s"}' "$1" "$1" "${4:-completed}" "$2" "${3:-push}" "${5:-x}"; }

expect() {
  local name=$1 want_status=$2 want_line=$3 out st
  cases=$((cases + 1))
  out=$(cd "$repo" && "$here/check-ci-green.sh" --main --range "$base..HEAD" 2>&1)
  st=$?
  if [ "$st" -ne "$want_status" ] || ! grep -qxF -- "$want_line" <<< "$out"; then
    echo "FAIL $name: status $st (want $want_status), want the line '$want_line' in:" >&2
    sed 's/^/  /' <<< "$out" >&2
    failed=$((failed + 1))
  fi
}

printf '[%s]\n' "$(run 101 success)" > "$work/gh/runs.json"
expect green 0 "main is green: run 101 of sha101"

printf '[%s]\n' "$(run 102 failure)" > "$work/gh/runs.json"
expect red-without-fix 1 "push only a fix, with the trailer 'CI-Fix: 102'"

printf '[%s,%s]\n' "$(run 201 failure schedule)" "$(run 101 success)" > "$work/gh/runs.json"
printf '%s\n' '{"jobs": [{"name": "ios", "conclusion": "cancelled"}, {"name": "platforms", "conclusion": "failure"}, {"name": "tools", "conclusion": "failure"}]}' > "$work/gh/jobs-201.json"
expect cancelled-job 1 "main is red: run 201 of sha201 (schedule) failed: ios, platforms, tools"

printf '[%s,%s]\n' "$(run 202 cancelled schedule)" "$(run 101 success)" > "$work/gh/runs.json"
printf '%s\n' '{"jobs": [{"name": "ios", "conclusion": "cancelled"}]}' > "$work/gh/jobs-202.json"
expect cancelled-run 1 "main is red: run 202 of sha202 (schedule) failed: ios"

printf '[%s,%s]\n' "$(run 302 cancelled push)" "$(run 301 success push)" > "$work/gh/runs.json"
printf '%s\n' '{"jobs": [{"name": "linux", "conclusion": "cancelled"}, {"name": "checks", "conclusion": "cancelled"}]}' > "$work/gh/jobs-302.json"
expect cancelled-push 0 "main is green: run 301 of sha301"

printf '[]\n' > "$work/gh/runs.json"
expect empty-input 1 "unknown: no decisive push run of ci.yml on main"

printf '[%s,%s]\n' "$(run 401 "" push in_progress)" "$(run 400 success push)" > "$work/gh/runs.json"
expect running-push 1 "unknown: newest push run of ci.yml on main is still running"

printf '[%s,%s,%s]\n' "$(run 501 "" schedule in_progress)" "$(run 500 success workflow_dispatch completed "ci fail_job=none")" "$(run 400 success push)" > "$work/gh/runs.json"
expect running-schedule 1 "unknown: newest scheduled or hand run of ci.yml on main is still running"

printf '[%s,%s,%s]\n' "$(run 511 "" workflow_dispatch in_progress "ci fail_job=none")" "$(run 510 success schedule)" "$(run 400 success push)" > "$work/gh/runs.json"
expect running-dispatch 1 "unknown: newest scheduled or hand run of ci.yml on main is still running"

printf '[%s,%s,%s]\n' "$(run 521 "" workflow_dispatch in_progress "ci fail_job=linux")" "$(run 520 success workflow_dispatch completed "ci fail_job=none")" "$(run 400 success push)" > "$work/gh/runs.json"
expect skip-fail-job-dispatch 0 "main is green: run 520 of sha520 (workflow_dispatch)"

printf '[%s,%s,%s]\n' "$(run 601 failure workflow_dispatch completed "ci fail_job=none")" "$(run 600 success schedule)" "$(run 400 success push)" > "$work/gh/runs.json"
expect later-failed-dispatch 1 "main is red: run 601 of sha601 (workflow_dispatch) failed: linux"

printf '[%s,%s,%s]\n' "$(run 701 success workflow_dispatch completed "ci fail_job=none")" "$(run 700 failure schedule)" "$(run 400 success push)" > "$work/gh/runs.json"
expect dispatch-closes-failed-schedule 0 "main is green: run 701 of sha701 (workflow_dispatch)"

printf '[%s]\n' "$(run 101 success)" > "$work/gh/runs.json"
printf '[%s]\n' "$(run 202 failure push)" > "$work/gh/agents.json"
printf '%s\n' '{"jobs": [{"name": "agents", "conclusion": "failure"}]}' > "$work/gh/jobs-202.json"
expect agents-red 1 "main is red: agents run 202 of sha202 failed: agents"
expect agents-red-ci-still-green 1 "main is green: run 101 of sha101"

printf '[%s]\n' "$(run 211 "" push in_progress)" > "$work/gh/agents.json"
expect agents-running 1 "unknown: newest push run of agents.yml on main is still running"

printf '[%s]\n' "$(run 221 cancelled push)" > "$work/gh/agents.json"
printf '%s\n' '{"jobs": [{"name": "agents", "conclusion": "cancelled"}]}' > "$work/gh/jobs-221.json"
expect agents-cancelled 1 "main is red: agents run 221 of sha221 failed: agents"

printf '[]\n' > "$work/gh/agents.json"
expect agents-empty 1 "unknown: no decisive push run of agents.yml on main"

printf '[%s]\n' "$(run 231 success push)" > "$work/gh/agents.json"
expect agents-green 0 "main is green: agents run 231 of sha231"

echo "test-check-ci-green: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
