#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-schedule-age.sh"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

cases=0
failed=0

# A fake gh that keeps gh's filters: it reads the runs of $FAKE_RUNS, one "EVENT CONCLUSION BRANCH AGE-SECONDS" per
# line, and answers `gh run list` with those that match --event, --status and --branch, newest first, at most --limit.
# FAKE_GH=fail exits 3; FAKE_GH=garbage answers something that is not JSON.
mkdir -p "$work/bin"
cat > "$work/bin/gh" <<'PY'
#!/usr/bin/env python3
import json, os, sys
from datetime import datetime, timedelta, timezone
mode = os.environ.get("FAKE_GH", "")
if mode == "fail":
    sys.exit(3)
if mode == "garbage":
    print("not json")
    sys.exit(0)
args = sys.argv[1:]
opt = {args[i]: args[i + 1] for i in range(len(args) - 1) if args[i].startswith("-")}
now = datetime.now(timezone.utc)
runs = []
for line in open(os.environ["FAKE_RUNS"]) if os.environ.get("FAKE_RUNS") else []:
    event, conclusion, branch, age = line.split()
    when = (now - timedelta(seconds=int(age))).strftime("%Y-%m-%dT%H:%M:%SZ")
    if age == "-1":
        when = "yesterday"
    if opt.get("--event", event) == event and opt.get("--status", conclusion) == conclusion \
            and opt.get("--branch", branch) == branch:
        runs.append({"createdAt": when, "event": event, "conclusion": conclusion, "headBranch": branch, "age": int(age)})
runs.sort(key=lambda r: r.pop("age"))
print(json.dumps(runs[:int(opt.get("--limit", opt.get("-L", "20")))]))
PY
chmod +x "$work/bin/gh"
# The age is computed without GNU date (or any date command).
printf '#!/bin/sh\necho "date called" >&2\nexit 1\n' > "$work/bin/date"
chmod +x "$work/bin/date"

D=86400
H=3600

# expect NAME STATUS LAST-LINE-REGEX RUNS [ENV...]: RUNS are the lines of $FAKE_RUNS, separated by ';'.
expect() {
  local name=$1 want_status=$2 want_re=$3 runs=$4 got got_status
  shift 4
  cases=$((cases + 1))
  tr ';' '\n' <<< "$runs" | sed '/^ *$/d; s/^ *//' > "$work/runs"
  set +e
  got=$(env PATH="$work/bin:$PATH" FAKE_RUNS="$work/runs" "$@" "$checker" 2>&1)
  got_status=$?
  set -e
  if [ "$got_status" -ne "$want_status" ] || ! grep -qE -- "$want_re" <<< "$(tail -n 1 <<< "$got")"; then
    echo "FAIL $name: got '$(tr '\n' ';' <<< "$got")' (status $got_status), want last line /$want_re/ (status $want_status)" >&2
    failed=$((failed + 1))
  fi
}

expect recent 0 '^schedule: 1 runs read, the newest success 3 days old$' "schedule success main $((3 * D))"
expect fourteen-days 0 '^schedule: 1 runs read, the newest success 14 days old$' "schedule success main $((14 * D + 23 * H))"
expect old 1 '^schedule: 1 runs read, the newest success 15 days old$' "schedule success main $((15 * D + H))"
expect empty-input 1 '^schedule: 0 runs read, no successful scheduled or hand run of ci\.yml on main$' ""
expect gh-fails 1 '^schedule: gh failed \(exit 3\)$' "schedule success main $D" FAKE_GH=fail
expect unreadable 1 "^schedule: cannot read gh's answer: not json$" "" FAKE_GH=garbage
expect unreadable-time 1 "^schedule: cannot read gh's answer: " "schedule success main -1"
expect hand-run 0 '^schedule: 2 runs read, the newest success 2 days old$' \
  "schedule success main $((20 * D)); workflow_dispatch success main $((2 * D))"
expect push-run-only 1 '^schedule: 1 runs read, the newest success 20 days old$' \
  "push success main $D; schedule failure main $D; schedule success other $D; schedule success main $((20 * D))"

echo "test-check-schedule-age: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
