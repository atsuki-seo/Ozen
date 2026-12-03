#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

import argparse
import re
import sys

TABLES_SECTION = "4.15"
PATHS_SECTION = "4.17"
FIELDS_TITLE = "Fields of each declaration"
ANNOTATIONS_TITLE = "Targets of each built-in annotation"

TICKED = re.compile(r"`([^`]+)`")
TICKED_OR_PARENS = re.compile(r"`([^`]+)`|\(([^()]*)\)")
TICKED_LIST = re.compile(r"`[^`]+`(\s*,\s*`[^`]+`)*")


def fail(message):
    print(f"plan-tables: {message}", file=sys.stderr)
    sys.exit(2)


def read_lines(path):
    try:
        with open(path, encoding="utf-8") as f:
            return f.read().splitlines()
    except OSError as e:
        fail(f"{path}: {e}")


def section(lines, number):
    heading = re.compile(rf"### {re.escape(number)}(\s|$)")
    start = next((i for i, line in enumerate(lines) if heading.match(line)), None)
    if start is None:
        fail(f"no section {number}")
    end = next((i for i in range(start + 1, len(lines)) if re.match(r"#{1,3} ", lines[i])), len(lines))
    return lines[start + 1:end]


def table(lines, number, title=None):
    name = f"the table '{title}'" if title else "a table"
    at = 0
    if title:
        at = next((i for i, line in enumerate(lines) if line.startswith(f"**{title}**")), None)
        if at is None:
            fail(f"section {number} has no {name}")
        at += 1
        while at < len(lines) and not lines[at].strip():
            at += 1
    else:
        while at < len(lines) and not lines[at].startswith("|"):
            at += 1
    rows = []
    while at < len(lines) and lines[at].startswith("|"):
        rows.append([cell.strip() for cell in re.split(r"(?<!\\)\|", lines[at].strip())[1:-1]])
        at += 1
    if len(rows) < 3 or not all(re.fullmatch(r":?-+:?", cell) for cell in rows[1]):
        fail(f"section {number} has no {name} with a header and rows")
    if any(len(row) < 2 for row in rows[2:]):
        fail(f"{name} of section {number} has a row with fewer than 2 columns")
    return rows[2:]


def kind_key(cell):
    part = re.match(r"an? (\w+) in\b", cell)
    if part:
        return part.group(1)
    return ".".join(TICKED.findall(cell))


def fields(plan):
    out = []
    for row in table(section(read_lines(plan), TABLES_SECTION), TABLES_SECTION, FIELDS_TITLE):
        kind = kind_key(row[0])
        if not kind:
            fail(f"no declaration in the row '{row[0]}'")
        last = None
        for m in TICKED_OR_PARENS.finditer(row[1].split("the values of")[0]):
            if m.group(1) is not None:
                last = m.group(1)
                out.append(f"{kind} {last}")
            elif last is not None and TICKED_LIST.fullmatch(m.group(2).strip()):
                out.extend(f"{kind}.{last} {word}" for word in TICKED.findall(m.group(2)))
    return sorted(out)


def annotations(plan):
    out = []
    for row in table(section(read_lines(plan), TABLES_SECTION), TABLES_SECTION, ANNOTATIONS_TITLE):
        targets = [re.sub(r"^an? ", "", item.strip()).replace("`", "") for item in row[1].split(",")]
        names = TICKED.findall(row[0])
        if not names:
            fail(f"no annotation in the row '{row[0]}'")
        out.extend(f"{name}: {', '.join(targets)}" for name in names)
    return sorted(out)


def alternatives(regex):
    parts = [""]
    depth = 0
    in_class = False
    i = 0
    while i < len(regex):
        c = regex[i]
        if c == "\\":
            parts[-1] += regex[i:i + 2]
            i += 2
            continue
        if in_class:
            in_class = c != "]"
        elif c == "[":
            in_class = True
        elif c == "(":
            depth += 1
        elif c == ")":
            depth -= 1
        elif c == "|" and depth == 0:
            parts.append("")
            i += 1
            continue
        parts[-1] += c
        i += 1
    return parts


def literal_prefix(regex):
    out = []
    i = 0
    while i < len(regex):
        c = regex[i]
        if c == "\\":
            escaped = regex[i + 1:i + 2]
            if not escaped or escaped.isalnum():
                break
            out.append(escaped)
            i += 2
            continue
        if c in "[()*+?|{^$.":
            if c in "*?{" and out:
                out.pop()
            break
        out.append(c)
        i += 1
    return "".join(out)


def scope_check(plan, scope_file):
    paths = []
    for row in table(section(read_lines(plan), PATHS_SECTION), PATHS_SECTION):
        paths.extend(TICKED.findall(row[0]))
    if not paths:
        fail(f"the table of section {PATHS_SECTION} names no path")
    lines = read_lines(scope_file)
    outside = 0
    for line in lines:
        prefixes = [literal_prefix(a) for a in alternatives(line)]
        if not all(any(prefix.startswith(path) for path in paths) for prefix in prefixes):
            outside += 1
            print(f"outside {PATHS_SECTION}: {line}", file=sys.stderr)
    print(f"scope: {len(lines)} lines, {outside} outside {PATHS_SECTION}")
    return 0 if outside == 0 else 1


def main():
    parser = argparse.ArgumentParser()
    commands = parser.add_subparsers(dest="command", required=True)
    for name in ("fields", "annotations"):
        commands.add_parser(name).add_argument("plan", metavar="PLAN")
    scope = commands.add_parser("scope-check")
    scope.add_argument("plan", metavar="PLAN")
    scope.add_argument("scope_file", metavar="SCOPE_FILE")
    args = parser.parse_args()

    if args.command == "scope-check":
        return scope_check(args.plan, args.scope_file)
    lines = fields(args.plan) if args.command == "fields" else annotations(args.plan)
    print("\n".join(lines))
    return 0


if __name__ == "__main__":
    sys.exit(main())
