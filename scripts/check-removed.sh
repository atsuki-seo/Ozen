#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

usage() {
  echo "usage: $0 OZEN --plan PLAN [--goldens DIR] [--files LIST]" >&2
  exit 2
}

[ $# -ge 1 ] || usage
oz=$1
shift
plan=""
goldens=tests/golden/removed
files=""
while [ $# -gt 0 ]; do
  case "$1" in
    --plan) [ $# -ge 2 ] || usage; plan=$2; shift 2 ;;
    --goldens) [ $# -ge 2 ] || usage; goldens=$2; shift 2 ;;
    --files) [ $# -ge 2 ] || usage; files=$2; shift 2 ;;
    *) usage ;;
  esac
done
[ -n "$plan" ] || usage

list=$(mktemp)
trap 'rm -f "$list"' EXIT
if [ -n "$files" ]; then
  cat "$files" > "$list" || exit 2
else
  git ls-files '*.ozen' | grep -vE '^tests/golden/(removed|silent)/' > "$list"
fi

python3 -B - "$oz" "$plan" "$goldens" "$list" <<'PY'
import glob
import os
import re
import subprocess
import sys

oz, plan, goldens, list_path = sys.argv[1:5]

rows = []
in_item = False
for line in open(plan, encoding="utf-8"):
    if re.match(r"- \*\*S[0-9]+\*\* Each construct of this table is `SYN018 removedSyntax`", line):
        in_item = True
        continue
    if in_item and re.match(r"- \*\*S[0-9]+\*\*", line):
        break
    if in_item and line.startswith("  |"):
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if len(cells) == 3 and all(re.fullmatch(r"`[^`]+`", c) for c in cells[1:]):
            rows.append((cells[1].strip("`"), cells[2].strip("`")))
if not rows:
    print(f"check-removed: {plan}: no table of removed constructs", file=sys.stderr)
    sys.exit(2)

problems = 0
outs = sorted(glob.glob(os.path.join(goldens, "word-*.out")))
covered = {}
for out in outs:
    lines = open(out, encoding="utf-8", errors="replace").read().splitlines()
    found = [row for row in rows
             if any(f' SYN018 removedSyntax ' in l and f'args=["{row[0]}", "{row[1]}"]' in l for l in lines)]
    if len(found) != 1:
        problems += 1
        print(f"{out}: shows {len(found)} rows of the table, want 1", file=sys.stderr)
    for row in found:
        covered.setdefault(row, []).append(out)
    if not any(re.match(r"(error|warning|info) (?!SYN018 )[A-Z]{3}[0-9]{3} ", l) for l in lines):
        problems += 1
        print(f"{out}: no second diagnostic after the removed construct", file=sys.stderr)
    if not os.path.exists(out[:-4] + ".ozen"):
        problems += 1
        print(f"{out}: no input beside it", file=sys.stderr)
for row in rows:
    n = len(covered.get(row, []))
    if n != 1:
        problems += 1
        print(f"word {row[0]}: {n} goldens, want 1", file=sys.stderr)

paths = [l.rstrip("\n") for l in open(list_path, encoding="utf-8") if l.strip()]
checked = 0
with_syn = 0
for path in paths:
    run = subprocess.run([oz, "check", path], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, check=False)
    text = run.stdout.decode("utf-8", errors="replace")
    if re.search(r"^result ", text, re.M):
        checked += 1
    else:
        print(f"no result: {path}", file=sys.stderr)
    if " SYN018 " in text:
        with_syn += 1
        print(f"SYN018: {path}", file=sys.stderr)

print(f"removed: {len(rows)} words, {len(outs)} goldens, {checked} files checked, {with_syn} with SYN018")
sys.exit(0 if problems == 0 and with_syn == 0 and checked == len(paths) and paths else 1)
PY
