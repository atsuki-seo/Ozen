#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

exec python3 -B - <<'PY'
import json
import subprocess
import sys
from datetime import datetime, timezone

LIMIT_DAYS = 14
EVENTS = ("schedule", "workflow_dispatch")


def stop(text):
    print("schedule: " + text)
    sys.exit(1)


runs = []
for event in EVENTS:
    try:
        p = subprocess.run(["gh", "run", "list", "--workflow", "ci.yml", "--branch", "main", "--event", event,
                            "--status", "success", "--limit", "10", "--json", "createdAt,event,conclusion,headBranch"],
                           capture_output=True, text=True, stdin=subprocess.DEVNULL)
    except OSError as e:
        stop("gh failed (%s)" % e)
    if p.returncode != 0:
        stop("gh failed (exit %d)" % p.returncode)
    try:
        for run in json.loads(p.stdout):
            when = datetime.fromisoformat(run["createdAt"].replace("Z", "+00:00"))
            if when.tzinfo is None:
                raise ValueError(run["createdAt"])
            runs.append((run["event"], run["conclusion"], run["headBranch"], when))
    except (ValueError, KeyError, TypeError, AttributeError):
        stop("cannot read gh's answer: %s" % p.stdout.strip()[:200])

ok = [when for event, conclusion, branch, when in runs if event in EVENTS and conclusion == "success" and branch == "main"]
if not ok:
    stop("%d runs read, no successful scheduled or hand run of ci.yml on main" % len(runs))
days = max(0, (datetime.now(timezone.utc) - max(ok)).days)
if days > LIMIT_DAYS:
    print("schedule: more than %d days; the schedule class (fuzz, ios, android, platforms) has not passed since; "
          "start it with gh workflow run ci.yml --ref main" % LIMIT_DAYS)
print("schedule: %d runs read, the newest success %d days old" % (len(runs), days))
sys.exit(1 if days > LIMIT_DAYS else 0)
PY
