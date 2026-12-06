# SPDX-License-Identifier: MIT OR Apache-2.0
import argparse
import os
import re
import sys

PHASES = "DEFGHIJKL"


def registry(path):
    out = {}
    for line in open(path, encoding="utf-8"):
        m = re.match(r"^\s*OZNI_DIAG\(\s*([A-Z]{3}[0-9]{3})\s*,\s*([A-Z]{3})\s*,\s*(\w+)\s*,\s*([A-Z]+)\s*\)", line)
        if m:
            out[m.group(1)] = (m.group(2), m.group(3), m.group(4).lower())
    return out


def std_checks(stdlib):
    out = []
    sev = {"warn": "warning", "error": "error", "info": "info"}
    for d, _, files in sorted(os.walk(stdlib)):
        for f in sorted(files):
            if not f.endswith(".ozen"):
                continue
            path = os.path.join(d, f)
            for n, line in enumerate(open(path, encoding="utf-8"), 1):
                m = re.match(r"^\s*check\s+([A-Z]{3}[0-9]{3})\s+(\w+)\s*:.*?(?:\belse\s+(\w+))?\s*$", line)
                if m:
                    out.append((f"{path}:{n}", m.group(1), m.group(2), sev.get(m.group(3) or "error", m.group(3))))
    return out


def check_std(rows, checks):
    bad = 0
    for where, code, name, severity in checks:
        row = rows.get(code)
        if row is None:
            problem = "is not registered"
        elif row[0] != code[:3]:
            problem = f"has the category {row[0]} in the registry"
        elif row[1] != name:
            problem = f"is {row[1]} in the registry, not {name}"
        elif row[2] != severity:
            problem = f"is {row[2]} in the registry, not {severity}"
        else:
            continue
        bad += 1
        print(f"std check: {where}: {code} {problem}", file=sys.stderr)
    named = {code for _, code, _, _ in checks}
    for code in sorted(rows):
        if int(code[3:]) >= 100 and code not in named:
            bad += 1
            print(f"std check: the registry row {code} has no std check", file=sys.stderr)
    return bad


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--phase", default=None)
    ap.add_argument("examples")
    ap.add_argument("registry")
    ap.add_argument("stdlib")
    a = ap.parse_args()
    rows = registry(a.registry)
    known = {f"{cat}:{name}": sev for cat, name, sev in rows.values()}
    checks = std_checks(a.stdlib)
    std_bad = check_std(rows, checks)
    limit = PHASES.index(a.phase) if a.phase else len(PHASES)
    counts = {"severity": [0, 0], "category": [0, 0]}
    for line in open(a.examples, encoding="utf-8"):
        if not line.strip() or line.startswith("#"):
            continue
        kind, example, diag, severity, phase = line.rstrip("\n").split("\t")
        if PHASES.index(phase) > limit:
            continue
        counts[kind][0] += 1
        ok = diag in known and (kind == "category" or known[diag] == severity)
        if not ok:
            counts[kind][1] += 1
            got = known.get(diag, "not registered")
            print(f"mismatch: {example}: {diag} is {got}, want {severity if kind == 'severity' else 'registered'}",
                  file=sys.stderr)
    s, c = counts["severity"], counts["category"]
    if s[0] + c[0] == 0:
        print(f"no examples in {a.examples}", file=sys.stderr)
    print(f"severity: {s[0]} examples, {s[1]} mismatched; categories: {c[0]} examples, {c[1]} mismatched; "
          f"std checks: {len(checks)} checks, {std_bad} mismatched")
    return 0 if s[0] + c[0] > 0 and s[1] == 0 and c[1] == 0 and checks and std_bad == 0 else 1


sys.exit(main())
