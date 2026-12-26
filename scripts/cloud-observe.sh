#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

# Level-triggered GitHub observation. Unknown is exit 1. Do not treat a running
# newest run as green.

set -euo pipefail

unknown() {
  echo "observe: unknown: $1" >&2
  exit 1
}

command -v gh >/dev/null 2>&1 || unknown "gh not found"

repo=${OZEN_OBSERVE_REPO:-}
gh_args=()
[ -n "$repo" ] && gh_args+=(--repo "$repo")

list_runs() {
  local workflow=$1 event=$2
  gh run list "${gh_args[@]}" --workflow "$workflow" --event "$event" --branch main -L 20 \
    --json databaseId,headSha,status,conclusion,event,displayTitle,createdAt 2>&1
}

read_kind() {
  local kind=$1 json=$2
  python3 -B -c '
import json, sys
kind, raw = sys.argv[1], sys.argv[2]
try:
    runs = json.loads(raw or "[]")
except ValueError:
    print("BAD")
    sys.exit(0)
if not isinstance(runs, list):
    print("BAD")
    sys.exit(0)
for r in runs:
    status = r.get("status") or ""
    conclusion = r.get("conclusion") or "-"
    title = r.get("displayTitle") or ""
    created = r.get("createdAt") or ""
    if kind == "dispatch" and "fail_job=" in title and "fail_job=none" not in title:
        continue
    if status != "completed":
        print("RUNNING", r.get("databaseId"), r.get("headSha"), status, conclusion, created)
        sys.exit(0)
    if kind == "push" and conclusion == "cancelled":
        continue
    print("DONE", r.get("databaseId"), r.get("headSha"), status, conclusion, created)
    sys.exit(0)
print("NONE")
' "$kind" "$json"
}

observe_one() {
  local kind=$1 workflow=$2 event=$3
  local raw parsed
  raw=$(list_runs "$workflow" "$event") || unknown "gh run list $workflow $event failed: $(tail -n 1 <<< "$raw")"
  parsed=$(read_kind "$kind" "$raw") || unknown "cannot parse $kind"
  case "$parsed" in
    BAD) unknown "gh run list $workflow $event is not JSON" ;;
    NONE) unknown "no decisive $kind run" ;;
    RUNNING*) unknown "newest $kind is still running: $parsed" ;;
    DONE*) echo "observe: $kind $parsed" >&2 ;;
    *) unknown "cannot read $kind" ;;
  esac
  printf '%s\n' "$parsed"
}

push=$(observe_one push ci.yml push)
schedule=$(observe_one schedule ci.yml schedule)
dispatch=$(observe_one dispatch ci.yml workflow_dispatch)
agents=$(observe_one agents agents.yml push)

prs=$(gh pr list "${gh_args[@]}" --state open --json number 2>&1) || unknown "gh pr list failed: $(tail -n 1 <<< "$prs")"
nprs=$(python3 -B -c 'import json,sys
try:
    print(len(json.loads(sys.argv[1] or "[]")))
except ValueError:
    print("BAD")
' "$prs")
[ "$nprs" != BAD ] || unknown "gh pr list is not JSON"
echo "observe: open_prs $nprs"

python3 -B -c '
import sys
push, schedule, dispatch, agents = sys.argv[1:5]

def fields(row):
    p = row.split()
    return {"conclusion": p[4], "created": p[5] if len(p) > 5 else ""}

p, s, d, a = fields(push), fields(schedule), fields(dispatch), fields(agents)
print("observe: weekly schedule %s dispatch %s closed by later dispatch" % (s["conclusion"], d["conclusion"]))
weekly = s if s["created"] >= d["created"] else d
verdict = "green"
if p["conclusion"] != "success" or a["conclusion"] != "success" or weekly["conclusion"] != "success":
    verdict = "red"
print("observe: verdict %s" % verdict)
sys.exit(0 if verdict == "green" else 1)
' "$push" "$schedule" "$dispatch" "$agents"
