#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

import re
import subprocess
import sys

EXCEPTIONS = "scripts/unknown-exceptions.txt"
OWNER = "ozni_sema_unknown"
SITE = re.compile(r"(?:\.|->)known\s*=\s*false\s*;|(?:(?:\.|->)\w+|\*\w+)\s*=\s*\(ozni_qty\)\{0\}\s*;")
TOKEN = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
FUNCTION = re.compile(r"^(?:static\s+|inline\s+)*[A-Za-z_][\w \t*]*?\b([A-Za-z_]\w*)\s*\([^;{}]*\)\s*\{", re.M)


def blank(m):
    return re.sub(r"[^\n]", " ", m.group(0))


def analysis_files():
    found = set()
    with open("scripts/layers.txt", encoding="utf-8") as f:
        for line in f:
            parts = line.rstrip("\n").split("\t")
            if len(parts) == 2 and parts[1] == "analysis":
                found.add(parts[0])
    return found


def function_at(text, at):
    name = None
    for m in FUNCTION.finditer(text, 0, at):
        name = m.group(1)
    return name


def main():
    malformed, listed = 0, {}
    with open(EXCEPTIONS, encoding="utf-8") as f:
        for n, line in enumerate(f, 1):
            if not line.strip() or line.startswith("#"):
                continue
            parts = line.rstrip("\n").split("\t")
            if len(parts) != 3 or not parts[2].strip():
                print(f"{EXCEPTIONS}:{n}: want FILE<TAB>TEXT<TAB>REASON")
                malformed += 1
                continue
            listed[(parts[0], parts[1])] = 0
    skip = analysis_files()
    files = [p for p in subprocess.run(["git", "ls-files", "--", "core/src/*.c", "core/src/*.h"],
                                       capture_output=True, text=True, check=True).stdout.split() if p not in skip]
    sites, unexcused = 0, []
    for path in files:
        with open(path, encoding="utf-8", errors="replace") as f:
            raw = f.read()
        plain = TOKEN.sub(blank, raw)
        lines = raw.split("\n")
        for m in SITE.finditer(plain):
            sites += 1
            if function_at(plain, m.start()) == OWNER:
                continue
            text = lines[plain.count("\n", 0, m.start())].strip()
            key = (path, text)
            if key in listed:
                listed[key] += 1
            else:
                unexcused.append(f"{path}: {function_at(plain, m.start())}: {text}")
    stale = [k for k, v in listed.items() if v == 0]
    for u in unexcused:
        print(f"unexcused: {u}")
    for path, text in stale:
        print(f"stale: {path}: {text}")
    print(f"unknowns: {sites} sites, {sum(listed.values())} excused, {len(unexcused)} unexcused, {len(stale)} stale")
    return 0 if files and sites and not unexcused and not stale and not malformed else 1


if __name__ == "__main__":
    sys.exit(main())
