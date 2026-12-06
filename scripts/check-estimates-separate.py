#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

import re, subprocess, sys

listed, malformed = [], 0
with open(sys.argv[1], encoding="utf-8") as f:
    for n, line in enumerate(f, 1):
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        fields = line.rstrip("\n").split("\t")
        if len(fields) != 4 or fields[2] not in ("B", "C") or not fields[3].strip():
            print(f"{sys.argv[1]}:{n}: want FILE<TAB>TEXT<TAB>B or C<TAB>REASON", file=sys.stderr)
            malformed += 1
            continue
        listed.append((fields[0], fields[1]))
files = subprocess.run(["git", "ls-files", "--", "core/src", "cli/src", ":!core/src/estimate.c", ":!core/src/estimate.h"],
                       capture_output=True, text=True, check=True).stdout.split()
word = re.compile(r"\b(heating|hardness|Hardness|nominalCutSize)\b")
hits = []
for path in files:
    with open(path, encoding="utf-8", errors="replace") as f:
        hits += [(path, line.strip()) for line in f if word.search(line)]
unexcepted = [h for h in hits if h not in listed]
for path, text in unexcepted:
    print(f"not excepted: {path}: {text}", file=sys.stderr)
stale = [e for e in listed if hits.count(e) == 0]
ambiguous = [e for i, e in enumerate(listed) if hits.count(e) > 1 or e in listed[:i]]
for path, text in stale + ambiguous:
    print(f"{'stale' if hits.count((path, text)) == 0 else 'ambiguous'}: {path}: {text}", file=sys.stderr)
print(f"separate: {len(files)} files, {len(hits)} lines, {len(unexcepted)} not excepted, {len(stale)} stale, "
      f"{len(ambiguous)} ambiguous, {malformed} malformed")
sys.exit(1 if unexcepted or stale or ambiguous or malformed or not files else 0)
