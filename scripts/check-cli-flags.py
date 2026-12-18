#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

import argparse
import ast
import collections
import glob
import os
import re
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cli_flags  # noqa: E402

TABLE = "tests/cli/flag-cases.tsv"
ASPECTS = ("twice", "empty", "unknown", "unread")
TOOLS = ("scripts/compare-outputs.py", "scripts/check-format-same.py", "scripts/check-emit-same.py",
         "scripts/check-ir-invariant.py")
GOLDEN_RUNNER = "scripts/run-golden.sh"
RENDERER = "renderers/cli.mjs"
FLAG_TEXT = r"(--[a-z][a-z0-9-]*|-[A-Za-z])"
C_FLAG = re.compile(r'"%s"' % FLAG_TEXT)
NA = "n/a"


def read(root, path):
    try:
        with open(os.path.join(root, path), encoding="utf-8") as f:
            return f.read()
    except OSError:
        return None


def role_sets(text):
    try:
        tree = ast.parse(text)
    except SyntaxError:
        return {}
    out = {}
    for node in tree.body:
        if not (isinstance(node, ast.Assign) and len(node.targets) == 1 and isinstance(node.targets[0], ast.Name)
                and node.targets[0].id.isupper() and isinstance(node.value, (ast.Set, ast.Tuple, ast.List, ast.BinOp))):
            continue
        inner = list(ast.walk(node.value))
        if any(isinstance(n, (ast.Dict, ast.Call)) for n in inner):
            continue
        flags = [n.value for n in inner if isinstance(n, ast.Constant) and isinstance(n.value, str)
                 and re.fullmatch(FLAG_TEXT, n.value)]
        if flags:
            out[node.targets[0].id] = flags
    return out


def usage_lines(main_c):
    m = re.search(r"static void put_usage\(FILE \*f\) \{\s*fputs\(((?:\s*\"(?:[^\"\\]|\\.)*\")+)", main_c)
    if not m:
        return None
    text = "".join(re.findall(r'"((?:[^"\\]|\\.)*)"', m.group(1))).replace("\\n", "\n")
    return [re.sub(r"^(usage:)?\s*", "", line) for line in text.split("\n") if line.strip()]


def main():
    ap = argparse.ArgumentParser(description="Check the registry of the command's flags against its cases and readers.")
    ap.add_argument("--root", default=cli_flags.ROOT)
    root = ap.parse_args().root
    unreadable, missing, stale, unregistered = [], [], [], []

    reg = cli_flags.read(root)
    unreadable += reg.problems
    longs = {f["flag"]: f for f in reg.flags}
    names = cli_flags.names(reg)

    covered = collections.defaultdict(set)
    reasons = collections.Counter()
    table = read(root, TABLE)
    if table is None:
        unreadable.append(f"{TABLE}: no such file")
    for n, line in enumerate((table or "").split("\n"), 1):
        if not line.strip() or line.startswith("#"):
            continue
        where = f"{TABLE}:{n}"
        cells = line.split("\t")
        if len(cells) == 3 and cells[2].startswith(NA):
            m = re.fullmatch(r"n/a: (\S.*)", cells[2])
            if not m:
                stale.append(f"{where}: an n/a line wants n/a: REASON")
                continue
            kind = NA
        elif len(cells) == 5:
            if not re.fullmatch(r"[0-9]+", cells[3]):
                stale.append(f"{where}: the status {cells[3]} is not a number")
                continue
            if not cells[2].strip() or not cells[4]:
                stale.append(f"{where}: want the arguments and a message")
                continue
            kind = "case"
        else:
            stale.append(f"{where}: want FLAG, ASPECT, ARGS, STATUS and MESSAGE, or FLAG, ASPECT and n/a: REASON, "
                         "separated by tabs")
            continue
        flag, aspect = cells[0], cells[1]
        row = reg.find(flag)
        if row is not None and flag != row["flag"]:
            stale.append(f"{where}: names {flag}; write the long form {row['flag']}")
            continue
        if row is None:
            stale.append(f"{where}: names {flag}, which {cli_flags.PATH} does not have")
            continue
        if aspect not in ASPECTS:
            stale.append(f"{where}: the aspect {aspect} is not one of {', '.join(ASPECTS)}")
            continue
        if kind == "case" and not {row["flag"], row["short"]} & set(cells[2].split()):
            stale.append(f"{where}: the arguments do not give {flag}")
            continue
        if kind == NA:
            reasons[m.group(1)] += 1
        covered[(flag, aspect)].add(kind)

    for f in reg.flags:
        for aspect in ASPECTS:
            kinds = covered[(f["flag"], aspect)]
            if not kinds:
                missing.append(f"{f['flag']} {aspect}")
            elif len(kinds) > 1:
                stale.append(f"{f['flag']} {aspect} has a case and an n/a line")

    for path in sorted(glob.glob(os.path.join(root, "cli/src/*.c"))):
        with open(path, encoding="utf-8") as f:
            for n, line in enumerate(f, 1):
                for flag in C_FLAG.findall(line):
                    unregistered.append(f'{os.path.relpath(path, root)}:{n}: "{flag}" is written outside '
                                        f"{cli_flags.PATH}")

    for tool in TOOLS:
        text = read(root, tool)
        sets = role_sets(text or "")
        if not sets:
            unreadable.append(f"{tool} has no role set that names a flag")
        for name, flags in sets.items():
            for flag in flags:
                if flag not in names:
                    unregistered.append(f"{tool}: {name} names {flag}, which {cli_flags.PATH} does not have")

    m = re.search(r'case "\$\{args\[\$k\]\}" in\s*\n\s*([^)\n]+)\)', read(root, GOLDEN_RUNNER) or "")
    if not m:
        unreadable.append(f"{GOLDEN_RUNNER} has no case of the passed flags")
    for flag in m.group(1).split("|") if m else []:
        if flag not in names:
            unregistered.append(f"{GOLDEN_RUNNER}: the passed flags name {flag}, which {cli_flags.PATH} does not have")

    usage = usage_lines(read(root, "cli/src/main.c") or "")
    if usage is None:
        unreadable.append("cli/src/main.c has no put_usage")
    listed = set()
    for line in usage or []:
        words = line.split()
        if len(words) < 2 or words[0] != "ozen":
            unregistered.append(f"the usage line '{line}' names no command")
            continue
        named = [f"debug {s}" for s in words[2].split("|")] if words[1] == "debug" and len(words) > 2 else [words[1]]
        for command in named:
            if command in reg.commands:
                listed.add(command)
            elif command not in longs:
                unregistered.append(f"the usage line '{line}' names {command}, which is no command of {cli_flags.PATH}")
    for command in reg.commands:
        if usage is not None and command not in listed:
            unregistered.append(f"the command {command} of {cli_flags.PATH} has no line of the usage")

    renderer = read(root, RENDERER)
    m = re.search(r"const opts = \{([^}]*)\}", renderer or "")
    if not m:
        unreadable.append(f"{RENDERER} has no opts")
    keys = set(re.findall(r"(\w+):", m.group(1) if m else "")) | set(re.findall(r"key === '(\w+)'", renderer or ""))
    for arg in reg.renderer_args:
        if m and arg[2:] not in keys:
            unregistered.append(f"the renderer argument {arg} is not a key that {RENDERER} accepts")

    for line in unreadable:
        print(f"cannot read: {line}")
    for line in missing:
        print(f"missing: {line}")
    for line in stale:
        print(f"stale: {line}")
    for line in unregistered:
        print(f"unregistered: {line}")
    for reason, count in sorted(reasons.items()):
        print(f"{NA} {count}: {reason}")
    print(f"cli-flags: {len(reg.flags)} flags, {len(ASPECTS) * len(reg.flags)} aspects, {len(missing)} missing, "
          f"{len(stale)} stale, {len(unregistered)} unregistered")
    return 0 if reg.flags and not (unreadable or missing or stale or unregistered) else 1


if __name__ == "__main__":
    sys.exit(main())
