#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

import argparse
import glob
import os
import re
import subprocess
import sys

KINDS = ("builtin", "dimension", "unit", "axis", "enum", "trait", "ingredient", "kind", "vessel", "dirt",
         "alias", "rule", "property", "source", "action", "type", "value")
WHOLE = ("cleaning", "Cleanup", "Preference")
ROW = re.compile(r'^OZNI_LANG\(\s*([A-Za-z_]\w*)\s*,\s*([a-z]+)\s*,\s*([A-Za-z_]\w*)\s*,\s*"[^"]+"\s*\)\s*$')
DECL = re.compile(r"^(?:local[ \t]+)?(dimension|unit|axis|enum|trait|ingredient|kind|vessel|dirt|alias|rule|property|"
                  r"source|action|type)[ \t]+([^\n]*)", re.M)
NAME = re.compile(r"[A-Za-z_]\w*")
VALUE_SEP = re.compile(r"\s*,\s*(?![^()]*\))")


def fail(message):
    sys.stderr.write(f"check-lang-items: {message}\n")
    sys.exit(2)


def read(path):
    try:
        with open(path, encoding="utf-8") as f:
            return f.read()
    except OSError as e:
        fail(f"cannot read {path}: {e.strerror}")


INCLUDE = re.compile(r'^#include\s+"([\w.-]+\.def)"\s*$')


def lines_of(path, seen=()):
    if os.path.realpath(path) in seen:
        fail(f"{path} includes itself")
    for n, line in enumerate(read(path).splitlines(), 1):
        m = INCLUDE.match(line.strip())
        if m:
            yield from lines_of(os.path.join(os.path.dirname(path), m.group(1)), seen + (os.path.realpath(path),))
        else:
            yield path, n, line


def rows_of(table, rows):
    before = len(rows)
    for path, n, line in lines_of(table):
        if not line.strip() or line.lstrip().startswith("//"):
            continue
        m = ROW.match(line)
        if not m:
            fail(f'{path}:{n}: not a row OZNI_LANG(name, kind, owner, "use")')
        name, kind, owner = m.groups()
        if kind not in KINDS:
            fail(f"{path}:{n}: unknown kind {kind}")
        if (kind == "value") == (owner == "_"):
            fail(f"{path}:{n}: a value names its axis or enum, and any other row has the owner _")
        if (name, kind, owner) in rows or (kind != "value" and any(name == n and k != "value" for n, k, _ in rows)):
            fail(f"{path}:{n}: {name} is listed twice")
        rows.append((name, kind, owner))
    if len(rows) == before:
        fail(f"no row in {table}")
    return rows


def blank(text, strings):
    """The text with comments (and strings, when asked) replaced by spaces, at the same length."""
    out, i = [], 0
    while i < len(text):
        if text.startswith("//", i):
            end = text.find("\n", i)
            end = len(text) if end < 0 else end
        elif strings and text.startswith('"""', i):
            end = text.find('"""', i + 3)
            end = len(text) if end < 0 else end + 3
        elif strings and text[i] == '"':
            end = text.find('"', i + 1)
            end = len(text) if end < 0 else end + 1
        else:
            out.append(text[i])
            i += 1
            continue
        out.append(re.sub(r"[^\n]", " ", text[i:end]))
        i = end
    return "".join(out)


def library(folder):
    """The declarations of the library as {(kind, name)}, and the values of each axis and enum and the modes of each
    trait."""
    decls, values = set(), {}
    paths = sorted(glob.glob(os.path.join(folder, "**", "*.ozen"), recursive=True))
    if not paths:
        fail(f"no .ozen file in {folder}")
    for path in paths:
        text = blank(read(path), True)
        for m in DECL.finditer(text):
            kind, rest = m.groups()
            if kind == "dimension":
                for name in NAME.findall(rest.split("@")[0]):
                    decls.add((kind, name))
                continue
            first = NAME.match(rest)
            if not first:
                continue
            decls.add((kind, first.group(0)))
            if kind not in ("axis", "enum", "trait"):
                continue
            head = text.find("\n", m.start())
            brace = text.find("{", m.start(), len(text) if head < 0 else head)
            if brace < 0:
                continue
            depth, end = 0, brace
            for end in range(brace, len(text)):
                depth += {"{": 1, "(": 1, "}": -1, ")": -1}.get(text[end], 0)
                if depth == 0:
                    break
            found, depth, line = [], 0, ""
            for ch in text[brace + 1:end] + "\n":
                if ch in "({":
                    depth += 1
                elif ch in ")}":
                    depth -= 1
                if depth == 0 and ch == "\n":
                    words = line.split()[:1]
                    if kind == "trait":
                        if words == ["modes:"]:
                            found += NAME.findall(line.split(":", 1)[1])
                    elif words != ["finer"]:
                        found += [w.group(0) for w in map(NAME.match, VALUE_SEP.split(line.strip())) if w]
                    line = ""
                else:
                    line += ch
            values[first.group(0)] = found
    return decls, values


def literals(path):
    """The string literals of a C file as (line, text), without comments, characters and includes."""
    text, out, i, line = read(path), [], 0, 1
    while i < len(text):
        ch = text[i]
        if text.startswith("//", i):
            end = text.find("\n", i)
            i = len(text) if end < 0 else end
        elif text.startswith("/*", i):
            end = text.find("*/", i + 2)
            end = len(text) if end < 0 else end + 2
            line += text.count("\n", i, end)
            i = end
        elif ch == "#" and re.match(r"#[ \t]*include\b", text[i:i + 40]):
            end = text.find("\n", i)
            i = len(text) if end < 0 else end
        elif ch in "\"'":
            j = i + 1
            while j < len(text) and text[j] != ch and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            if ch == '"':
                out.append((line, text[i + 1:j]))
            i = j + 1
        else:
            line += ch == "\n"
            i += 1
    return out


# The reads of a row of the base table (core/src/lang.h): by name, by its owner and name, through its index among its
# owner's values (LANG_INDEX reads the first value and the one named), or through all its owner's values (LANG_NTH,
# OZNI_LANG_N_).
READS = re.compile(r"\b(?:(LANG|LANG_ID|LANG_STR)\(\s*(\w+)\s*\)"
                   r"|(LANG_OF|LANG_OWNER)\(\s*(\w+)\s*,\s*(\w+)\s*\)"
                   r"|OZNI_LANG_ID\(\s*(\w+)\s*,\s*(\w+)\s*\)"
                   r"|LANG_INDEX\(\s*(\w+)\s*,\s*(\w+)\s*,\s*(\w+)\s*\)"
                   r"|LANG_NTH\(\s*(\w+)\s*,|OZNI_LANG_N_(\w+)\b(?!\s*=))")
BASE_SIDE = ("base", "check")


def code(path):
    """The text of a C file without comments, literals and preprocessor lines, which hold no read of a row."""
    text = re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', " ", read(path), flags=re.S)
    return re.sub(r"^[ \t]*#(?:[^\n]*\\\n)*[^\n]*", " ", text, flags=re.M)


def reads_of(path):
    """The rows a file reads, as (name, owner), with (None, owner) for every value of an owner."""
    out = set()
    for m in READS.finditer(code(path)):
        g = m.groups()
        if g[0]:
            out.add((g[1], "_"))
        elif g[2]:
            out.add((g[4], g[3]))
        elif g[5]:
            out.add((g[5], g[6]))
        elif g[7]:
            out |= {(g[8], g[7]), (g[9], g[7])}
        else:
            out.add((None, g[10] or g[11]))
    return out


def layers_of(path, core):
    """The layer of each file of the core, from a file in the form of scripts/layers.txt, by the file's name."""
    prefix = subprocess.run(["git", "-C", core, "rev-parse", "--show-prefix"], capture_output=True, text=True)
    if prefix.returncode != 0:
        fail(f"git rev-parse failed in {core}")
    out = {}
    for line in read(path).splitlines():
        words = line.split("\t")
        if len(words) == 2 and not line.startswith("#") and os.path.dirname(words[0]) + "/" == prefix.stdout.strip():
            out[os.path.basename(words[0])] = words[1]
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--table", required=True, action="append", help="a table of items; give it again for each table")
    ap.add_argument("--std", required=True, action="append", help="a library folder; give it again for each folder")
    ap.add_argument("--core", required=True)
    ap.add_argument("--allow", required=True)
    ap.add_argument("--layers", required=True, help="the layer of each file of the core (scripts/layers.txt)")
    args = ap.parse_args()

    rows = rows_of(args.table[0], [])
    base = len(rows)
    for table in args.table[1:]:
        rows_of(table, rows)
    decls, values = set(), {}
    for folder in args.std:
        found, found_values = library(folder)
        decls |= found
        values.update(found_values)
    allowed, allow_lines = {}, []
    for n, line in enumerate(read(args.allow).splitlines(), 1):
        words = line.split("#")[0].split()
        if not words:
            continue
        before = allowed.get(words[0], set())
        allowed[words[0]] = None if len(words) == 1 or before is None else before | set(words[1:])
        allow_lines.append((n, words[0], set(words[1:])))

    missing = []
    for name, kind, owner in rows:
        if kind == "builtin":
            continue
        if kind == "value":
            if name not in values.get(owner, []):
                missing.append(f"not declared: {name} (a value of {owner})")
        elif (kind, name) not in decls:
            missing.append(f"not declared: {name} ({kind})")
    for owner in WHOLE:
        listed = [name for name, kind, o in rows if kind == "value" and o == owner]
        declared = values.get(owner, [])
        for value in declared:
            if value not in listed:
                missing.append(f"not declared: the value {value} of {owner} has no row")
        if sorted(listed) == sorted(declared) and listed != declared:
            missing.append(f"not declared: the rows of {owner} are not in the order of its declaration")
    typed = {name for name, kind, _ in rows if kind == "type"}
    for kind, name in sorted(decls):
        if kind == "type" and name.endswith("Spec") and name not in typed:
            missing.append(f"not declared: the type {name} has no row")

    names = {name for _, name in decls}
    for found in values.values():
        names.update(found)
    outside = []
    listed = subprocess.run(["git", "-C", args.core, "ls-files", "--", "*.c", "*.h", "*.def"],
                            capture_output=True, text=True)
    if listed.returncode != 0:
        fail(f"git ls-files failed in {args.core}")
    tables = {os.path.realpath(t) for t in args.table}
    files = sorted(p for p in (os.path.join(args.core, f) for f in listed.stdout.split("\n") if f and "/" not in f)
                   if os.path.isfile(p) and os.path.realpath(p) not in tables)
    if not any(p.endswith((".c", ".h")) for p in files):
        fail(f"no C file in {args.core}")
    in_table = {name for name, _, _ in rows}
    excused = 0
    held = set()
    for path in files:
        for line, text in literals(path):
            held.add((os.path.basename(path), text))
            # A .def file gives the types of fields and arguments as text; a name of the table is read through it.
            if text not in names or (path.endswith(".def") and text in in_table):
                continue
            if text in allowed and (allowed[text] is None or os.path.basename(path) in allowed[text]):
                excused += 1
            else:
                outside.append(f'literal: {path}:{line}: "{text}"')
    stale = []
    for n, text, named in allow_lines:
        if named and not any((f, text) in held for f in named):
            stale.append(f'stale: {args.allow}:{n}: "{text}" is a string literal of no file it names')
        elif not named and not any(t == text for _, t in held):
            stale.append(f'stale: {args.allow}:{n}: "{text}" is a string literal of no file of the core')

    # A value of the base table that only the analysis reads belongs to the analysis' table (estimate_items.def). A
    # definition's row is the base's whoever reads it by name: lang.c reserves the name (NAM024), and an item of the
    # analysis' table is not reserved.
    layer = layers_of(args.layers, args.core)
    readers = {}
    for path in files:
        here = layer.get(os.path.basename(path))
        for key in reads_of(path) if path.endswith((".c", ".h")) else ():
            readers.setdefault(key, set()).add(here)
        for _, text in literals(path) if path.endswith(".def") else ():
            readers.setdefault((text, "*"), set()).add(here)
    only = []
    for name, kind, owner in rows[:base]:
        by = readers.get((name, owner), set()) | readers.get((None, owner), set()) | readers.get((name, "*"), set())
        if kind == "value" and "analysis" in by and not by & set(BASE_SIDE):
            row = name if owner == "_" else f"{name} (a value of {owner})"
            only.append(f"analysis only: {row}: no file of the base or the check reads it, and a file of the analysis "
                        f"does; move its row to the analysis' table, estimate_items.def, and read it with ITEM, ITEM_OF or "
                        f"ITEM_OWNER (estimate.h)")

    for message in missing + outside + stale + only:
        sys.stderr.write(message + "\n")
    print(f"lang-items: {len(rows)} rows, {len(missing)} not declared, "
          f"{len(outside)} literals outside the table and the allow list, {excused} excused, {len(stale)} stale, "
          f"{len(only)} analysis only")
    return 1 if missing or outside or stale or only else 0


if __name__ == "__main__":
    sys.exit(main())
