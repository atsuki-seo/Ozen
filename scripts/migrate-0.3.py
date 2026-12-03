#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0
"""Rewrite .ozen files from the forms of 0.2.0 to the forms of 0.3.

usage: migrate-0.3.py --step STEP [--std FILE] [--skip PREFIX]... [--check] FILE...

Steps:
  actions  x: T<...> becomes x: Food<...>, and an output -> T<...> names the parameter.
"""

import argparse
import re
import sys

def depths(text, start=0):
    """Yield (index, char, depth before the char) and skip strings. `<` opens only as the start of type
    arguments, and `>` closes only what such a `<` opened."""
    depth, angles, i = 0, [], start
    while i < len(text):
        ch = text[i]
        if ch == '"':
            end = text.find('"', i + 1)
            i = len(text) if end < 0 else end + 1
            continue
        before = depth
        nxt = text[i + 1] if i + 1 < len(text) else ""
        prev = text[i - 1] if i > 0 else ""
        if ch in "([":
            depth += 1
        elif ch in ")]":
            depth -= 1
        elif ch == "<" and (prev.isalnum() or prev == "_") and nxt not in ".= ":
            angles.append(depth)
            depth += 1
        elif ch == ">" and angles and nxt != "=" and prev != "-" and angles[-1] == depth - 1:
            angles.pop()
            depth -= 1
        else:
            yield i, ch, before
            i += 1
            continue
        yield i, ch, min(before, depth)
        i += 1


def split_top(text, sep=","):
    parts, last = [], 0
    for i, ch, depth in depths(text):
        if ch == sep and depth == 0:
            parts.append(text[last:i])
            last = i + 1
    parts.append(text[last:])
    return parts


def close_of(text, start):
    """Index of the bracket that closes the one at text[start]."""
    for i, ch, depth in depths(text, start):
        if i > start and depth == 0 and ch in ")]>":
            return i
    return -1


def food_traits(sources):
    parents, ingredient_parents = {}, set()
    for text in sources:
        for m in re.finditer(r"^\s*(?:local\s+)?(trait|ingredient)\s+(\w+)\s*(?::\s*([^{\n]*))?", text, re.M):
            names = [n.strip() for n in (m.group(3) or "").split(",") if n.strip()]
            if m.group(1) == "trait":
                parents[m.group(2)] = names
            else:
                ingredient_parents.update(names)
    found, todo = set(), list(ingredient_parents)
    while todo:
        name = todo.pop()
        if name in found or name not in parents:
            continue
        found.add(name)
        todo.extend(parents[name])
    return found


TYPE_HEAD = re.compile(r"(\s*)(\[?)(\w+)")


def rewrite_param(param, traits, bound):
    m = re.match(r"(\s*)(\w+)(\s*:\s*)(.*)$", param, re.S)
    if not m:
        return param
    lead, name, colon, rest = m.groups()
    t = TYPE_HEAD.match(rest)
    if not t:
        return param
    space, bracket, head = t.groups()
    after = rest[t.end():]
    if len(head) == 1:
        if not bracket:
            bound.setdefault(head, name)
        return f"{lead}{name}{colon}{space}{bracket}Food{after}"
    if not bracket and head in traits and not after.lstrip().startswith("<"):
        return f"{lead}{name}{colon}{space}Food<{head}>{after}"
    return param


def rewrite_output(output, bound):
    def one(text):
        t = TYPE_HEAD.match(text)
        if not t or t.group(2) or len(t.group(3)) != 1 or t.group(3) not in bound:
            return text
        return f"{t.group(1)}{bound[t.group(3)]}{text[t.end():]}"

    stripped = output.lstrip()
    if stripped.startswith("("):
        lead = output[: len(output) - len(stripped)]
        end = close_of(stripped, 0)
        inner = ",".join(one(p) for p in split_top(stripped[1:end]))
        return f"{lead}({inner}){stripped[end + 1:]}"
    return one(output)


ACTION = re.compile(r"^([ \t]*(?:local[ \t]+)?action[ \t]+\w+[ \t]*)\(", re.M)
ARROW = re.compile(r"([ \t]*->)")


def step_actions(text, traits):
    out, pos = "", 0
    for m in ACTION.finditer(text):
        if m.start() < pos:
            continue
        open_at = m.end() - 1
        end = close_of(text, open_at)
        if end < 0:
            continue
        bound = {}
        params = ",".join(rewrite_param(p, traits, bound) for p in split_top(text[open_at + 1:end]))
        out += text[pos:open_at] + "(" + params + ")"
        pos = end + 1
        arrow = ARROW.match(text, pos)
        if not arrow:
            continue
        pos = arrow.end()
        stop = len(text)
        for i, ch, depth in depths(text, pos):
            if depth == 0 and ch in "{@\n":
                stop = i
                break
        out += arrow.group(1) + rewrite_output(text[pos:stop], bound)
        pos = stop
    return out + text[pos:]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--step", required=True, choices=["actions"])
    ap.add_argument("--std", default="stdlib/prelude.ozen")
    ap.add_argument("--skip", action="append", default=[])
    ap.add_argument("--check", action="store_true", help="print the files that would change, and write nothing")
    ap.add_argument("files", nargs="+")
    args = ap.parse_args()

    std = open(args.std, encoding="utf-8").read()
    changed = 0
    for path in args.files:
        if any(path.startswith(prefix) for prefix in args.skip):
            continue
        text = open(path, encoding="utf-8", errors="surrogateescape").read()
        new = step_actions(text, food_traits([std, text]))
        if new == text:
            continue
        changed += 1
        if args.check:
            print(path)
        else:
            open(path, "w", encoding="utf-8", errors="surrogateescape").write(new)
    print(f"migrate: step {args.step}, {changed} files {'would change' if args.check else 'rewritten'}", file=sys.stderr)


if __name__ == "__main__":
    main()
