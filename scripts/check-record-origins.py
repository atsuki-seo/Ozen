#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0
import argparse
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "tools", "jsoncheck"))
from validate import validate  # noqa: E402

PLAN_ROWS = {
    "Supplied kinds": "supplied",
    "Not-recorded kinds": "notRecorded",
    "Parts": "parts",
    "Origins": "origins",
    "Coverage statuses": "statuses",
    "Slots": "slots",
}


def enumerations(schema):
    defs = schema["$defs"]
    slot = defs["recordSlot"]["properties"]
    cover = defs["coverageEntry"]["properties"]
    return {
        "supplied": [v for v in slot["kind"]["enum"] if v is not None],
        "notRecorded": [v for v in cover["notRecorded"]["items"]["properties"]["kind"]["enum"] if v is not None],
        "parts": list(defs["recordPosition"]["properties"]["part"]["enum"]),
        "origins": [v for v in slot["origin"]["enum"] if v is not None],
        "statuses": list(cover["status"]["enum"]),
        "slots": list(slot["slot"]["enum"]),
    }


def plan_lists(path):
    lists = {}
    for line in open(path, encoding="utf-8"):
        for row, key in PLAN_ROWS.items():
            if line.startswith("| " + row + " |"):
                lists[key] = re.findall(r"`([A-Za-z]+)`", line.split("|")[2])
    return lists


def compare_lists(schema, plan):
    enums = enumerations(schema)
    lists = plan_lists(plan)
    out = []
    for key in PLAN_ROWS.values():
        have, want = set(enums.get(key, [])), set(lists.get(key, []))
        if have != want:
            out.append(f"{key}: schema lacks {sorted(want - have)}, plan lacks {sorted(have - want)}")
    return out


def blocked(result):
    for d in result.get("diagnostics", []):
        code = d.get("code", "")
        if code.startswith("REC") or code in ("NAM022", "TYP025", "NAM001"):
            return True
    return False


def record_problems(result, where):
    problems = []
    if blocked(result):
        return problems
    for entry in result.get("record", []):
        if not entry.get("checks"):
            continue
        for slot in entry.get("slots", []):
            origin = slot.get("origin")
            label = f"{where}: {entry.get('dish')} {slot.get('slot')} {slot.get('label', '')} {slot.get('name', '')}".rstrip()
            if origin is None:
                problems.append(f"{label}: null origin")
            elif origin in ("stated", "statedVague") and slot.get("slot") != "duration" and not slot.get("positions"):
                problems.append(f"{label}: {origin} without a position")
    return problems


def seen_values(result, seen):
    for entry in result.get("record", []):
        for slot in entry.get("slots", []):
            seen["slots"].add(slot.get("slot"))
            seen["origins"].add(slot.get("origin"))
            if "kind" in slot:
                seen["supplied"].add(slot["kind"])
            for pos in slot.get("positions", []):
                seen["parts"].add(pos.get("part"))
        for cov in entry.get("coverage", []):
            seen["parts"].add(cov.get("part"))
            seen["statuses"].add(cov.get("status"))
            for nr in cov.get("notRecorded", []):
                seen["notRecorded"].add(nr.get("kind"))


def run(ozen, path, record=True):
    flags = ["--record"] if record else []
    if os.path.isdir(path):
        cmd, cwd = [ozen, "check", *flags, "--format", "json", "--emit", "ir,record"], path
    else:
        cmd = [ozen, "check", *flags, "--format", "json", "--emit", "ir,record", os.path.basename(path)]
        cwd = os.path.dirname(path) or "."
    r = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True)
    return r.stdout


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ozen")
    ap.add_argument("--schema", required=True)
    ap.add_argument("--lists")
    ap.add_argument("paths", nargs="*")
    a = ap.parse_args()
    schema = json.load(open(a.schema, encoding="utf-8"))
    if a.lists:
        out = compare_lists(schema, a.lists)
        for line in out:
            print(line)
        return 1 if out else 0
    entries = []
    for p in a.paths:
        if os.path.isdir(p) and not os.path.exists(os.path.join(p, "expected.out")):
            for name in sorted(os.listdir(p)):
                full = os.path.join(p, name)
                if name.endswith(".ozen") or (os.path.isdir(full) and os.path.exists(os.path.join(full, "expected.out"))):
                    entries.append(full)
        else:
            entries.append(p)
    ozen = os.path.abspath(a.ozen) if os.sep in a.ozen else a.ozen
    outputs, problems = 0, []
    seen = {k: set() for k in PLAN_ROWS.values()}
    for path in entries:
        text = run(ozen, path)
        try:
            result = json.loads(text)
        except json.JSONDecodeError:
            problems.append(f"{path}: no JSON output")
            continue
        if "record" not in result:
            continue
        outputs += 1
        for err in validate(schema, result):
            problems.append(f"{path}: {err}")
        problems.extend(record_problems(result, path))
        seen_values(result, seen)
        try:
            seen_values(json.loads(run(ozen, path, record=False)), seen)
        except json.JSONDecodeError:
            problems.append(f"{path}: no JSON output without the record checks")
    unseen = []
    for key, values in enumerations(schema).items():
        unseen.extend(f"{key}: {v}" for v in values if v not in seen[key])
    for line in problems:
        print(line, file=sys.stderr)
    for line in unseen:
        print(f"unseen {line}", file=sys.stderr)
    print(f"record-origins: {outputs} outputs, {len(problems)} problems, {len(unseen)} enumeration values unseen")
    return 0 if not problems and not unseen and outputs > 0 else 1


if __name__ == "__main__":
    sys.exit(main())
