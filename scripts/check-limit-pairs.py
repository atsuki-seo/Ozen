# SPDX-License-Identifier: MIT OR Apache-2.0
import argparse
import os
import re
import subprocess
import sys

LIMITS = {
    "--max-steps": "MAC001",
    "--max-nodes": "MAC003",
    "--max-depth": "SYN011",
    "--max-input-bytes": "SYN010",
}


def exact_entries(root):
    for d, dirs, files in os.walk(root):
        dirs.sort()
        if os.path.basename(d).endswith("-exact") and "expected.out" in files:
            yield d, d, []
            dirs[:] = []
            continue
        for f in sorted(files):
            if f.endswith("-exact.ozen"):
                yield os.path.join(d, f), d, [f]


def args_of(entry, rundir, target):
    if target:
        first = open(entry, encoding="utf-8", errors="replace").readline()
        return first[len("// args: "):].split() if first.startswith("// args: ") else ["check"]
    path = os.path.join(rundir, "args")
    return open(path, encoding="utf-8").read().split() if os.path.exists(path) else ["check"]


def pair_findings(ozen, folder, name):
    """What keeps the pair of goldens of a row from reaching its limit exactly; empty when the pair is exact."""
    out = []
    for side, want in (("exact", False), ("over", True)):
        entry = os.path.join(folder, f"internal-{name}-{side}.ozen")
        if not os.path.isfile(entry):
            out.append(f"{entry}: missing")
            continue
        text = subprocess.run([ozen, *args_of(entry, folder, [entry]), os.path.basename(entry)], cwd=folder,
                              capture_output=True, text=True, timeout=60).stdout
        if (f'MAC005 internalLimit' in text and f'args=["{name}"' in text) != want:
            out.append(f"{entry}: MAC005 {name} {'missing' if want else 'reported'}")
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ozen", required=True)
    ap.add_argument("--limits", default="core/src/limits.def")
    ap.add_argument("--bounds", default="scripts/limit-bounds.txt")
    ap.add_argument("golden")
    a = ap.parse_args()
    ozen = os.path.abspath(a.ozen)
    pairs = bad = stale = 0
    values = dict(re.findall(r"^OZNI_LIMIT\((\w+),\s*(\d+)\)", open(a.limits, encoding="utf-8").read(), re.M))
    rows = list(values)
    folder = os.path.join(a.golden, "limits")
    bounded, dead = set(), set()
    for n, line in enumerate(open(a.bounds, encoding="utf-8") if os.path.exists(a.bounds) else [], 1):
        if not line.strip() or line.startswith("#"):
            continue
        parts = line.rstrip("\n").split("\t")
        bounded.add(parts[0])
        pairs += parts[0] in values
        if len(parts) != 4 or not parts[3].strip():
            bad += 1
            print(f"not exact: {a.bounds}:{n}: want ROW<TAB>FILE<TAB>ENUM<TAB>REASON", file=sys.stderr)
            continue
        row, path, enum = parts[:3]
        text = open(path, encoding="utf-8").read() if os.path.exists(path) else ""
        m = re.search(r"^enum %s \{([^}]*)\}" % re.escape(enum), text, re.M)
        if row not in values:
            stale += 1
            print(f"stale: {a.bounds}:{n}: no row {row} in {a.limits}", file=sys.stderr)
            continue
        if not pair_findings(ozen, folder, row):
            stale += 1
            print(f"stale: {a.bounds}:{n}: the pair of goldens of {row} reaches its limit exactly", file=sys.stderr)
            dead.add(row)
            continue
        if m is None:
            bad += 1
            print(f"not exact: {a.bounds}:{n}: no enum {enum} in {path}", file=sys.stderr)
        elif len([v for v in m.group(1).split(",") if v.strip()]) > int(values[row]):
            bad += 1
            print(f"not exact: {a.bounds}:{n}: enum {enum} has more values than the limit {row} {values[row]}",
                  file=sys.stderr)
    excused = len((bounded & set(values)) - dead)
    named = {re.sub(r"^internal-(\w+)-(exact|over)\.ozen$", r"\1", f) for f in
             (os.listdir(folder) if os.path.isdir(folder) else []) if re.match(r"^internal-\w+-(exact|over)\.ozen$", f)}
    named -= bounded
    for name in sorted(named - set(rows)):
        bad += 1
        print(f"not exact: limits/internal-{name}-*: no row {name} in {a.limits}", file=sys.stderr)
    for name in rows:
        if name in bounded:
            continue
        pairs += 1
        for finding in pair_findings(ozen, folder, name):
            bad += 1
            print(f"not exact: {finding}", file=sys.stderr)
    for entry, rundir, target in exact_entries(a.golden):
        args = args_of(entry, rundir, target)
        flags = [k for k, v in enumerate(args) if v in LIMITS and k + 1 < len(args) and args[k + 1].isdigit()]
        if not flags:
            continue
        pairs += 1
        k = flags[0]
        lowered = args[:k + 1] + [str(int(args[k + 1]) - 1)] + args[k + 2:]
        out = subprocess.run([ozen, *lowered, *target], cwd=rundir, capture_output=True, text=True,
                             timeout=30).stdout
        if f" {LIMITS[args[k]]} " not in out:
            bad += 1
            print(f"not exact: {entry}: {args[k]} {int(args[k + 1]) - 1} gives no {LIMITS[args[k]]}", file=sys.stderr)
    print(f"limit-pairs: {pairs} pairs, {excused} excused, {bad} not exact, {stale} stale")
    return 0 if pairs and bad == 0 and stale == 0 else 1


sys.exit(main())
