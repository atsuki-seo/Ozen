#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

import argparse
import os
import re
import sys

OPEN = re.compile(r"^(?:local\s+)?(?:(extend)\s+)?(\w+)\s+([A-Za-z]\w*)\b[^{]*\{$")
SECTION = re.compile(r"^([A-Za-z]\w*)\s*\{$")
FIELD = re.compile(r"^([A-Za-z]\w*)\s*:\s*(.*)$")
ENUM = re.compile(r"^enum\s+Hardness\s*\{(.*)\}$")
PROPERTY = re.compile(r"^property\s+nominalCutSize\s*=\s*(.*)$")
ANNOTATIONS = re.compile(r"^(.*?)((?:\s+@[A-Za-z]\w*(?:\([^)]*\))?)*)$")


def split_annotations(text):
    m = ANNOTATIONS.match(text.strip())
    return m.group(1).strip(), " ".join(m.group(2).split())


def records(paths):
    found = []
    for path in paths:
        stack = []
        with open(path, encoding="utf-8") as f:
            for raw in f:
                line = raw.strip()
                if not line or line.startswith("//"):
                    continue
                m = ENUM.match(line)
                if m and not stack:
                    found.append(("enum Hardness", ", ".join(v.strip() for v in m.group(1).split(",")), ""))
                    continue
                m = PROPERTY.match(line)
                if m and not stack:
                    value, notes = split_annotations(m.group(1))
                    found.append(("property nominalCutSize", value, notes))
                    continue
                if line == "}":
                    if stack:
                        stack.pop()
                    continue
                m = OPEN.match(line)
                if m and not stack:
                    stack.append(("ingredient", m.group(3)) if m.group(2) == "ingredient" else ("other", m.group(3)))
                    continue
                m = SECTION.match(line)
                if m:
                    stack.append(("section", m.group(1)))
                    continue
                m = FIELD.match(line)
                if not m or not stack or stack[0][0] != "ingredient" or len(stack) < 2:
                    continue
                if stack[1][1] not in ("props", "estimates"):
                    continue
                inner = [name for _kind, name in stack[2:]]
                name = m.group(1)
                if (inner and inner[0] == "heating") or (not inner and name == "hardness"):
                    value, notes = split_annotations(m.group(2))
                    key = ".".join([stack[0][1], *inner, name])
                    found.append((f"ingredient {key}", value, notes))
    return found


def ozen_files(top):
    out = []
    for base, dirs, names in os.walk(top):
        dirs.sort()
        out += [os.path.join(base, n) for n in sorted(names) if n.endswith(".ozen")]
    return out


def line(r):
    return "\t".join(r)


def main():
    ap = argparse.ArgumentParser(
        description="Lists or compares the data of the estimates in the .ozen files of a folder: the heating "
                    "sections and the hardness of ingredients (inside props or estimates), enum Hardness and "
                    "property nominalCutSize.")
    ap.add_argument("--dump", action="store_true", help="print one line a value: key, value, annotations")
    ap.add_argument("--base", metavar="FILE", help="compare the values with FILE, a dump made earlier")
    ap.add_argument("dir")
    a = ap.parse_args()
    found = records(ozen_files(a.dir))
    if a.dump:
        for r in found:
            print(line(r))
        return 0
    if not a.base:
        ap.error("give --dump or --base FILE")
    with open(a.base, encoding="utf-8") as f:
        base = [tuple(x.rstrip("\n").split("\t")) for x in f if x.strip() and not x.startswith("#")]
    base = [b + ("",) * (3 - len(b)) for b in base]
    now = {}
    for r in found:
        now.setdefault(r[0], []).append(r)
    differ = 0
    for b in base:
        got = now.get(b[0], [])
        if got != [b]:
            differ += 1
            print(f"differs: {line(b)} -> {' | '.join(line(g) for g in got) or 'missing'}")
    keys = {b[0] for b in base}
    for key, rs in sorted(now.items()):
        if key not in keys:
            differ += len(rs)
            print(f"not in the record: {' | '.join(line(r) for r in rs)}")
    print(f"same: {len(base)} values, {differ} differ")
    return 1 if differ or not base else 0


if __name__ == "__main__":
    sys.exit(main())
