#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

usage() { echo "usage: $0 --main --range RANGE..." >&2; exit 2; }
[ "${1:-}" = --main ] && [ "${2:-}" = --range ] && [ $# -ge 3 ] || usage
shift 2
range=("$@")

unknown() {
  echo "unknown: $1"
  if [ "${OZEN_CI_UNKNOWN_OK:-}" = 1 ]; then
    echo "going on without the CI result"
    exit 0
  fi
  echo "set OZEN_CI_UNKNOWN_OK=1 to push without the CI result"
  exit 1
}

command -v gh >/dev/null 2>&1 || unknown "gh not found"
runs=$(gh run list --workflow ci.yml --branch main -L 50 --json databaseId,headSha,status,conclusion,event,displayTitle 2>&1) ||
  unknown "gh run list failed: $(tail -n 1 <<< "$runs")"
fixes=$(git log --format='%(trailers:key=CI-Fix,valueonly)' "${range[@]}" 2>/dev/null | tr -d ' ' | grep -E '^[0-9]+$')

decide() {
  python3 -B -c '
import json, sys
runs = json.loads(sys.argv[1] or "[]")
for kinds in (("push",), ("schedule", "workflow_dispatch")):
    for r in runs:
        if r.get("event") not in kinds or r.get("status") != "completed":
            continue
        if r["event"] == "workflow_dispatch" and "fail_job=" in r.get("displayTitle", "") and "fail_job=none" not in r["displayTitle"]:
            continue
        print(kinds[0], r["databaseId"], r["headSha"], r.get("conclusion") or "-", r["event"])
' "$runs"
}
decided=$(decide) || unknown "the runs of gh could not be read"
push_seen=0
red=0
done_kinds=" "
while read -r kind id sha conclusion event; do
  [ -n "$id" ] || continue
  case "$done_kinds" in *" $kind "*) continue ;; esac
  suffix=""
  [ "$kind" = push ] || suffix=" ($event)"
  failed_jobs=""
  if [ "$conclusion" != success ]; then
    failed_jobs=$(gh run view "$id" --json jobs 2>/dev/null | python3 -B -c '
import json, sys
try:
    jobs = json.load(sys.stdin).get("jobs", [])
except ValueError:
    jobs = []
print(", ".join(j["name"] for j in jobs if j.get("conclusion") == "failure"))
')
    [ "$conclusion" = failure ] || [ -n "$failed_jobs" ] || continue
  fi
  done_kinds="$done_kinds$kind "
  [ "$kind" = push ] && push_seen=1
  if [ "$conclusion" = success ]; then
    echo "main is green: run $id of $sha$suffix"
  elif grep -qx "$id" <<< "$fixes"; then
    echo "main is red: run $id of $sha$suffix failed: ${failed_jobs:-?}; a commit of the push has CI-Fix: $id"
  else
    echo "main is red: run $id of $sha$suffix failed: ${failed_jobs:-?}"
    echo "push only a fix, with the trailer 'CI-Fix: $id'"
    red=1
  fi
done <<< "$decided"
[ "$push_seen" -eq 1 ] || unknown "no decisive push run of ci.yml on main"
exit $red
