#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

import re, subprocess, sys

if len(sys.argv) != 1:
    print("usage: check-estimates-separate.py", file=sys.stderr)
    sys.exit(2)
# The files of the analysis layer (scripts/layers.txt) may name the model; every other file is read.
with open("scripts/layers.txt", encoding="utf-8") as f:
    analysis = {l.split("\t")[0] for l in f if l.rstrip("\n").endswith("\tanalysis")}
files = [p for p in subprocess.run(["git", "ls-files", "--", "core/src", "cli/src", ":!core/src/removed.def"],
                                   capture_output=True, text=True, check=True).stdout.split() if p not in analysis]
# Only letters and digits make a word, so that FIELD_HEATING is found and preheating is not.
word = re.compile(r"(?<![A-Za-z0-9])(heating|hardness|nominalcutsize)(?![A-Za-z0-9])", re.I)
found = []
for path in files:
    with open(path, encoding="utf-8", errors="replace") as f:
        found += [(path, line.strip()) for line in f if word.search(line)]
for path, text in found:
    print(f"found: {path}: {text}", file=sys.stderr)
print(f"separate: {len(files)} files, {len(found)} found")
sys.exit(1 if found or not files else 0)
