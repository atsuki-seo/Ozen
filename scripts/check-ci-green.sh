#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

usage() { echo "usage: $0 --main --range RANGE... | --sha SHA --ref REF --wait SECONDS" >&2; exit 2; }

if [ "${1:-}" = --sha ]; then
  [ $# -eq 6 ] && [ "$3" = --ref ] && [ "$5" = --wait ] && [ "$6" -ge 0 ] 2>/dev/null || usage
  sha=$2 branch=${4#refs/heads/} wait=$6
  branch=${branch#refs/tags/}
  command -v gh >/dev/null 2>&1 || { echo "unknown: gh not found"; exit 1; }
  start=$(date +%s)
  while :; do
    runs=$(gh run list --workflow ci.yml --event push -L 50 --json databaseId,headSha,headBranch,status,conclusion,createdAt 2>&1) ||
      { echo "unknown: gh run list failed: $(tail -n 1 <<< "$runs")"; exit 1; }
    found=$(python3 -B -c '
import json, sys
sha, branch = sys.argv[2], sys.argv[3]
runs = json.loads(sys.argv[1] or "[]")
runs.sort(key=lambda r: ((r.get("createdAt") or ""), r.get("databaseId") or 0), reverse=True)
for r in runs:
    if r.get("headSha") == sha and r.get("headBranch") == branch:
        print(r["databaseId"], r.get("status"), r.get("conclusion") or "-")
        break
' "$runs" "$sha" "$branch")
    read -r id status conclusion <<< "$found"
    if [ -n "$found" ] && [ "$status" = completed ]; then
      if [ "$conclusion" = success ]; then
        echo "ci.yml run $id of $sha on $branch succeeded"
        exit 0
      fi
      echo "ci.yml run $id of $sha on $branch ended with $conclusion"
      exit 1
    fi
    if [ $(( $(date +%s) - start )) -ge "$wait" ]; then
      echo "no finished ci.yml run of $sha on $branch within $wait s"
      exit 1
    fi
    sleep "${OZEN_CI_POLL:-30}"
  done
fi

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
runs=$(gh run list --workflow ci.yml --branch main -L 50 --json databaseId,headSha,status,conclusion,event,displayTitle,createdAt 2>&1) ||
  unknown "gh run list failed: $(tail -n 1 <<< "$runs")"
agents=$(gh run list --workflow agents.yml --event push --branch main -L 20 --json databaseId,headSha,status,conclusion,event,displayTitle,createdAt 2>&1) ||
  unknown "gh run list agents.yml failed: $(tail -n 1 <<< "$agents")"
fixes=$(git log --format='%(trailers:key=CI-Fix,valueonly)' "${range[@]}" 2>/dev/null | tr -d ' ' | grep -E '^[0-9]+$')

decide() {
  python3 -B -c '
import json, sys
runs = json.loads(sys.argv[1] or "[]")

def out_of_scope(r):
    title = r.get("displayTitle") or ""
    return r.get("event") == "workflow_dispatch" and "fail_job=" in title and "fail_job=none" not in title

def emit(kind, r, state):
    print(state, kind, r.get("databaseId"), r.get("headSha") or "-", r.get("conclusion") or "-", r.get("event") or "-")

def newest_key(r):
    created = r.get("createdAt") or ""
    rid = r.get("databaseId") or 0
    return (created, rid)

def decisive_push_run(r):
    return (r.get("conclusion") or "") != "cancelled"

runs.sort(key=newest_key, reverse=True)

for r in runs:
    if r.get("event") != "push":
        continue
    if (r.get("status") or "") != "completed":
        emit("push", r, "RUNNING")
        break
    if not decisive_push_run(r):
        continue
    emit("push", r, "DONE")
    break

for r in runs:
    event = r.get("event")
    if event not in ("schedule", "workflow_dispatch") or out_of_scope(r):
        continue
    if (r.get("status") or "") != "completed":
        emit("schedule", r, "RUNNING")
        break
    emit("schedule", r, "DONE")
    break
' "$runs"
}

decide_agents() {
  python3 -B -c '
import json, sys
runs = json.loads(sys.argv[1] or "[]")

def newest_key(r):
    created = r.get("createdAt") or ""
    rid = r.get("databaseId") or 0
    return (created, rid)

runs.sort(key=newest_key, reverse=True)
for r in runs:
    event = r.get("event") or "push"
    if event != "push":
        continue
    status = r.get("status") or ""
    conclusion = r.get("conclusion") or "-"
    if status != "completed":
        print("RUNNING", "agents", r.get("databaseId"), r.get("headSha") or "-", conclusion, event)
        break
    print("DONE", "agents", r.get("databaseId"), r.get("headSha") or "-", conclusion, event)
    break
' "$agents"
}

decided=$(decide) || unknown "the runs of gh could not be read"
agents_decided=$(decide_agents) || unknown "the agents.yml runs of gh could not be read"
push_seen=0
agents_seen=0
red=0
while read -r state kind id sha conclusion event; do
  [ -n "$id" ] || continue
  if [ "$state" = RUNNING ]; then
    case "$kind" in
      push) unknown "newest push run of ci.yml on main is still running" ;;
      schedule) unknown "newest scheduled or hand run of ci.yml on main is still running" ;;
      agents) unknown "newest push run of agents.yml on main is still running" ;;
      *) unknown "the runs of gh could not be read" ;;
    esac
  fi
  [ "$state" = DONE ] || unknown "the runs of gh could not be read"
  suffix=""
  [ "$kind" = push ] || suffix=" ($event)"
  [ "$kind" = agents ] && suffix=""
  failed_jobs=""
  if [ "$conclusion" != success ]; then
    view=$(gh run view "$id" --json jobs 2>&1) || unknown "gh run view $id failed: $(tail -n 1 <<< "$view")"
    failed_jobs=$(python3 -B -c '
import json, sys
jobs = json.load(sys.stdin).get("jobs", [])
print(", ".join(j["name"] for j in jobs if j.get("conclusion") not in (None, "success", "skipped")))
' <<< "$view") || unknown "gh run view $id jobs could not be read"
  fi
  [ "$kind" = push ] && push_seen=1
  [ "$kind" = agents ] && agents_seen=1
  label="run $id of $sha$suffix"
  [ "$kind" = agents ] && label="agents run $id of $sha"
  if [ "$conclusion" = success ]; then
    echo "main is green: $label"
  elif grep -qx "$id" <<< "$fixes"; then
    echo "main is red: $label failed: ${failed_jobs:-?}; a commit of the push has CI-Fix: $id"
  else
    echo "main is red: $label failed: ${failed_jobs:-?}"
    echo "push only a fix, with the trailer 'CI-Fix: $id'"
    red=1
  fi
done <<< "$decided
$agents_decided"
[ "$push_seen" -eq 1 ] || unknown "no decisive push run of ci.yml on main"
[ "$agents_seen" -eq 1 ] || unknown "no decisive push run of agents.yml on main"
exit $red
