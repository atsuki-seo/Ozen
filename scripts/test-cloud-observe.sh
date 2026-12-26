#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
observe="$here/cloud-observe.sh"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0

mkdir -p "$work/bin"
cat > "$work/bin/gh" <<'PY'
#!/usr/bin/env python3
import json, os, sys
args = sys.argv[1:]
mode = os.environ.get("FAKE_GH", "")
if mode == "fail":
    sys.stderr.write("HTTP 403\n")
    sys.exit(1)
if args[:2] == ["pr", "list"]:
    print(os.environ.get("FAKE_PRS", "[]"))
    sys.exit(0)
if args[:2] != ["run", "list"]:
    sys.stderr.write("fake gh: %s\n" % " ".join(args))
    sys.exit(2)
opt = {args[i]: args[i + 1] for i in range(len(args) - 1) if args[i].startswith("-")}
key = "%s %s" % (opt.get("--workflow", ""), opt.get("--event", ""))
path = os.path.join(os.environ["FAKE_GH_DIR"], key.replace(" ", "_") + ".json")
if not os.path.isfile(path):
    print("[]")
else:
    print(open(path).read())
PY
chmod +x "$work/bin/gh"

run() {
  local workflow=$1 event=$2 json=$3
  printf '%s\n' "$json" > "$work/${workflow}_${event}.json"
}

expect() {
  local name=$1 want_status=$2 want_re=$3 out st
  cases=$((cases + 1))
  out=$(PATH="$work/bin:$PATH" FAKE_GH_DIR="$work" FAKE_GH="${FAKE_GH:-}" FAKE_PRS="${FAKE_PRS:-[]}" "$observe" 2>&1)
  st=$?
  if [ "$st" -ne "$want_status" ] || ! grep -qE -- "$want_re" <<< "$out"; then
    echo "FAIL $name: status $st (want $want_status), want /$want_re/ in:" >&2
    sed 's/^/  /' <<< "$out" >&2
    failed=$((failed + 1))
  fi
}

ok='[{"databaseId":1,"headSha":"aaa","status":"completed","conclusion":"success","event":"EVENT","displayTitle":"ci fail_job=none","createdAt":"2026-12-26T00:00:00Z"}]'

run ci.yml push "${ok/EVENT/push}"
run ci.yml schedule "${ok/EVENT/schedule}"
run ci.yml workflow_dispatch "${ok/EVENT/workflow_dispatch}"
run agents.yml push "${ok/EVENT/push}"
expect green 0 '^observe: verdict green$'

run ci.yml push '[{"databaseId":2,"headSha":"bbb","status":"in_progress","conclusion":null,"event":"push","displayTitle":"x","createdAt":"2026-12-26T01:00:00Z"},{"databaseId":1,"headSha":"aaa","status":"completed","conclusion":"success","event":"push","displayTitle":"x","createdAt":"2026-12-26T00:00:00Z"}]'
expect running-push 1 'newest push is still running'

run ci.yml push "${ok/EVENT/push}"
run ci.yml schedule '[{"databaseId":3,"headSha":"ccc","status":"completed","conclusion":"failure","event":"schedule","displayTitle":"ci","createdAt":"2026-12-21T00:00:00Z"}]'
expect failed-schedule-then-dispatch 0 'weekly schedule failure dispatch success closed by later dispatch'

run ci.yml schedule '[{"databaseId":4,"headSha":"ddd","status":"completed","conclusion":"failure","event":"schedule","displayTitle":"ci","createdAt":"2026-12-27T00:00:00Z"}]'
expect newer-failed-schedule 1 '^observe: verdict red$'

: > "$work/empty"
FAKE_GH=fail expect gh-fails 1 'gh run list'

# empty-input: no runs at all
FAKE_GH=
run ci.yml push '[]'
run ci.yml schedule '[]'
run ci.yml workflow_dispatch '[]'
run agents.yml push '[]'
expect empty-input 1 'no decisive push run'

echo "test-cloud-observe: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
