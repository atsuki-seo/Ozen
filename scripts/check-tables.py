#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

import argparse
import glob
import os
import re
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cli_flags  # noqa: E402

BINDING_MASKS = ["bindings/wasm/node-run.mjs", "bindings/wasm/worker.js", "bindings/linux/main.swift",
                 "bindings/android/test/JvmTest.java"]
BINDING_RUNS = ["bindings/wasm/worker-test.sh", "bindings/linux/swift-test.sh", "bindings/android/jvm-test.sh",
                "bindings/android/emulator-test.sh"]


def read(root, path):
    try:
        with open(os.path.join(root, path), encoding="utf-8") as f:
            return f.read()
    except OSError:
        return ""


def strings(text):
    return re.findall(r'"([^"\\]*)"', text)


def ticked(cell):
    return re.findall(r"`([^`]+)`", cell)


def md_table(text, after):
    m = re.search(after, text, re.M)
    if not m:
        return []
    rows = []
    for line in text[m.end():].split("\n"):
        if line.startswith("|"):
            rows.append([c.strip() for c in line.strip().strip("|").split("|")])
        elif rows:
            break
    return [r for r in rows[2:]]


def emit_rows(root):
    return [(n, int(b)) for n, b in re.findall(r'^OZNI_EMIT\((\w+), *(\d+),', read(root, "core/src/emit.def"), re.M)]


def options_table(ref):
    out = []
    for r in md_table(ref, r"^Its fields are the fields of `type Options`"):
        if len(r) >= 3:
            out.append((ticked(r[0]), r[1], ticked(r[2])))
    return out


def main():
    ap = argparse.ArgumentParser(description="Check that the tables written twice agree.")
    ap.add_argument("--root", default=".")
    root = ap.parse_args().root
    diffs = []
    counts = {}

    def differ(table, what):
        diffs.append(f"{table}: {what}")

    header = re.findall(r"^\s*RECIPE_EMIT_([A-Z]+) = (\d+)", read(root, "core/include/ozen.h"), re.M)
    emit = emit_rows(root)
    counts["emit"] = len(emit)
    if [(n, int(v)) for n, v in header] != [(n.upper(), b) for n, b in emit]:
        differ("emit", f"core/include/ozen.h has {', '.join(f'{n}={v}' for n, v in header)}; core/src/emit.def has "
               f"{', '.join(f'{n.upper()}={b}' for n, b in emit)}")

    lex = read(root, "core/src/lex.c")
    m = re.search(r"reserved\[\] = \{(.*?)\};", lex, re.S)
    reserved = strings(m.group(1)) if m else []
    counts["reserved"] = len(reserved)
    m = re.search(r"Reserved words:(.*?)\.", read(root, "core/grammar.ebnf"), re.S)
    grammar = m.group(1).split() if m else []
    for w in sorted(set(reserved) - set(grammar)):
        differ("reserved", f"{w} is reserved in core/src/lex.c and not in core/grammar.ebnf")
    for w in sorted(set(grammar) - set(reserved)):
        differ("reserved", f"{w} is reserved in core/grammar.ebnf and not in core/src/lex.c")

    ref = read(root, "reference/language.md")
    m = re.search(r"((?:`\w+`(?:,\s*|\s+and\s+))*`\w+`)\s+stay\s+reserved", ref)
    stay = ticked(m.group(1)) if m else []
    counts["stay reserved"] = len(stay)
    for w in stay:
        if w not in reserved:
            differ("stay reserved", f"reference/language.md says {w} stays reserved; core/src/lex.c does not reserve it")

    prelude = read(root, "stdlib/prelude.ozen")
    m = re.search(r"^type Options \{\n(.*?)^\}", prelude, re.S | re.M)
    block = m.group(1) if m else ""
    fields = re.findall(r"^\s+(\w+):", block, re.M)
    counts["options fields"] = len(fields)
    table = options_table(ref)
    named = [f for fs, _, _ in table for f in fs]
    main_c = read(root, "cli/src/main.c")
    registry = cli_flags.parse(read(root, cli_flags.PATH)).flags
    rows = [r for r in registry if r["field"]]
    for f in fields:
        if f not in named:
            differ("options fields", f"{f} of type Options has no row in the Options table of reference/language.md")
    for f in named:
        if f not in fields:
            differ("options fields", f"the Options table of reference/language.md names {f}, which type Options lacks")
    for r in rows:
        if r["field"] not in fields:
            differ("options fields", f"{r['flag']} of cli/src/flags.def sets {r['field']}, which type Options lacks")

    counts["options flags"] = len(rows)
    pairs = set()
    for fs, _, flags in table:
        if flags and len(flags) != len(fs):
            differ("options flags", f"the row of {', '.join(fs)} names {len(flags)} flags for {len(fs)} fields")
            continue
        pairs.update(zip(fs, flags))
    for r in rows:
        if not {(r["field"], r["flag"]), (r["field"], r["short"])} & pairs:
            differ("options flags", f"{r['short'] or r['flag']} of cli/src/flags.def is not the flag of {r['field']} "
                   "in the Options table of reference/language.md")
    for f, g in sorted(pairs):
        if not any(r["field"] == f and g in (r["flag"], r["short"]) for r in rows):
            differ("options flags", f"the reference gives {g} for {f}; cli/src/flags.def has no such flag for it")

    for g in sorted({g for _, g in pairs} | {r[k] for r in rows for k in ("flag", "short") if r[k]}):
        if f'"{g}"' in main_c:
            differ("options flags", f'"{g}" is written in cli/src/main.c, outside cli/src/flags.def')

    found = []
    for path in sorted(glob.glob(os.path.join(root, "core/src/*.c"))):
        rel = os.path.relpath(path, root)
        m = re.search(r"conditions\[\] = \{([^}]*)\}", read(root, rel))
        if m:
            found.append((rel, strings(m.group(1))))
    conditions = found[0][1] if found else []
    counts["conditions"] = len(conditions)
    m = re.search(r"static bool condition_flags\(void\) \{(.*?)\n\}", main_c, re.S)
    slots = re.findall(r"opt\.(\w+) != nullptr", m.group(1)) if m else []
    by_slot = {r["slot"]: r["field"] for r in registry if r["slot"]}
    flagged = [by_slot.get(s, f"opt.{s}") for s in slots]
    if len(found) != 1:
        differ("conditions", f"conditions[] is defined in {len(found)} files of core/src"
               + (": " + ", ".join(p for p, _ in found) if found else ""))
    elif sorted(conditions) != sorted(flagged):
        differ("conditions", f"{found[0][0]} has {', '.join(conditions)}; condition_flags of cli/src/main.c has "
               f"{', '.join(flagged)}")

    needs = re.findall(r"^\s+(\w+):[^\n]*@needs\(kitchen\)", block, re.M)
    marked = [f for fs, meaning, _ in table if "(needs a kitchen)" in meaning for f in fs]
    counts["needs a kitchen"] = len(needs)
    if sorted(needs) != sorted(marked):
        differ("needs a kitchen", f"stdlib/prelude.ozen marks {', '.join(needs) or 'nothing'} with @needs(kitchen); "
               f"reference/language.md marks {', '.join(marked) or 'nothing'} (needs a kitchen)")

    removed = []
    for word, instead in re.findall(r'^OZNI_REMOVED\(\w+, \w+, "[^"]*", "([^"]*)", ("[^"]*"|LANG_OF\(\w+, \w+\))\)',
                                    read(root, "core/src/removed.def"), re.M):
        lang = re.match(r"LANG_OF\(\w+, (\w+)\)", instead)
        removed.append((word, lang.group(1) if lang else instead.strip('"')))
    counts["removed syntax"] = len(removed)
    written = [(c[1].strip("`"), c[2].strip("`")) for c in md_table(ref, r"^## Removed syntax$") if len(c) >= 3]
    if written != removed:
        for k in range(max(len(written), len(removed))):
            a = written[k] if k < len(written) else None
            b = removed[k] if k < len(removed) else None
            if a != b:
                differ("removed syntax", f"row {k + 1}: reference/language.md has {a}, core/src/removed.def has {b}")

    bits = dict(emit)
    runs = set()
    for path in BINDING_RUNS:
        for kinds in re.findall(r"--emit ([a-z,]+)", read(root, path)):
            names = kinds.split(",")
            unknown = [n for n in names if n not in bits]
            if unknown:
                differ("binding masks", f"{path} names the unknown emit kinds {', '.join(unknown)}")
            runs.add(sum(bits.get(n, 0) for n in names))
    masks = 0
    for path in BINDING_MASKS:
        for mask in re.findall(r"\b(\d+(?:\s*\|\s*\d+)+)\b", read(root, path)):
            masks += 1
            value = 0
            for part in mask.split("|"):
                value |= int(part)
            if value not in runs:
                differ("binding masks", f"{path} builds with the mask {mask} ({value}); the CLI runs of bindings/ use "
                       f"{', '.join(map(str, sorted(runs))) or 'none'}")
    counts["binding masks"] = masks if runs else 0

    cats = sorted(set(re.findall(r"^OZNI_DIAG\([A-Z]{3}\d{3}, ([A-Z]{3}),", read(root, "core/src/diag_codes.def"), re.M)))
    layer_rows = re.findall(r"^OZNI_DIAG_LAYER\(([A-Z]{3}),", read(root, "core/src/diag_layers.def"), re.M)
    counts["diagnostic layers"] = len(cats)
    for c in cats:
        if layer_rows.count(c) != 1:
            differ("diagnostic layers", f"the category {c} has {layer_rows.count(c)} rows in core/src/diag_layers.def")
    for c in sorted(set(layer_rows) - set(cats)):
        differ("diagnostic layers", f"core/src/diag_layers.def has a row for {c}, which core/src/diag_codes.def lacks")

    codes = re.findall(r"^OZNI_DIAG\(([A-Z]{3}\d{3}),", read(root, "core/src/diag_codes.def"), re.M)
    retired = re.findall(r"^OZNI_DIAG_RETIRED\(([A-Z]{3}\d{3})\)", read(root, "core/src/diag_retired.def"), re.M)
    fixed_text = read(root, "core/src/diag_fixed.def")
    fixed = re.findall(r'^OZNI_DIAG_FIXED\((\w+), "[^"]+"\)', fixed_text, re.M)
    fixed_cats = re.findall(r'^OZNI_DIAG_FIXED_CATEGORY\((\w+), "[^"]+"\)', fixed_text, re.M)
    counts["fixed codes"] = len(fixed) + len(fixed_cats)
    live = [c for c in codes if c not in retired]
    for c in sorted(set(fixed_cats)):
        if not any(code[:3] == c for code in live):
            differ("fixed codes", f"core/src/diag_fixed.def has a row for the category {c}, which has no live code in "
                   "core/src/diag_codes.def")
        if fixed_cats.count(c) > 1:
            differ("fixed codes", f"core/src/diag_fixed.def lists the category {c} {fixed_cats.count(c)} times")
    for c in sorted(set(fixed)):
        if c not in codes:
            differ("fixed codes", f"core/src/diag_fixed.def lists {c}, which core/src/diag_codes.def lacks")
        elif c in retired:
            differ("fixed codes", f"core/src/diag_fixed.def lists {c}, which core/src/diag_retired.def retires")
        if fixed.count(c) > 1:
            differ("fixed codes", f"core/src/diag_fixed.def lists {c} {fixed.count(c)} times")
        if c[:3] in fixed_cats:
            differ("fixed codes", f"core/src/diag_fixed.def lists {c}, whose category {c[:3]} has a row")

    ids = {}
    counts["field ids"] = 0
    for path in ("core/src/fields.def", "core/src/estimate_fields.def"):
        for line in read(root, path).split("\n"):
            if not line.startswith("OZNI_FIELD("):
                continue
            counts["field ids"] += 1
            m = re.match(r'OZNI_FIELD\("([^"]+)", "([^"]+)", \w+, "[^"]*", "[^"]*", \w+, (\w+)\)$', line)
            if not m:
                differ("field ids", f"{path}: a row without an identifier: {line}")
                continue
            owner, name, ident = m.groups()
            made = owner.replace(".", "_") + "_" + name
            if ident != made:
                differ("field ids", f"{path} gives {owner} {name} the identifier {ident}, not {made}")
            ids[ident] = ids.get(ident, 0) + 1
    for ident, n in sorted(ids.items()):
        if n > 1:
            differ("field ids", f"{ident} is the identifier of {n} rows")

    builtins = re.findall(r"^OZNI_BUILTIN\((\w+),", read(root, "core/src/builtins.def"), re.M)
    counts["builtins"] = len(builtins)
    for name in builtins:
        golden = f"tests/golden/builtins/{name}-arity"
        src, out = read(root, golden + ".ozen"), read(root, golden + ".out")
        if not src or not out:
            differ("builtins", f"{name} has no golden {golden}.ozen with its .out")
            continue
        takes = {k for k, line in enumerate(src.split("\n"), 1) if re.match(r"\s*takes\b", line)}
        lines = [int(n) for n in re.findall(rf'^error NAM012 arity {name}-arity\.ozen:(\d+):\S* args=\["{name}"\]',
                                            out, re.M)]
        if not any(n in takes for n in lines):
            differ("builtins", f"{golden}.out has no NAM012 arity of {name} in a takes")
        if not any(n not in takes for n in lines):
            differ("builtins", f"{golden}.out has no NAM012 arity of {name} outside a takes")
    if builtins:
        compare = re.compile(r'\bstr_(?:is|eq)\(\s*([^,()]*(?:\([^()]*\))?[^,()]*?)\s*,\s*"(' + "|".join(builtins)
                             + r')"\s*\)')
        for path in sorted(glob.glob(os.path.join(root, "core/src/*.c"))):
            rel = os.path.relpath(path, root)
            for k, line in enumerate(read(root, rel).split("\n"), 1):
                for m in compare.finditer(line):
                    if m.group(1) not in ("name", "fn") and "callee" not in m.group(1):
                        continue
                    differ("builtins", f"{rel}:{k} compares {m.group(1)} with the built-in {m.group(2)} as text")

    for table, n in counts.items():
        if n == 0:
            differ(table, "0 rows read")
    for d in diffs:
        print(d)
    print(f"tables: {len(counts)} tables, {sum(counts.values())} rows, {len(diffs)} differences")
    return 0 if not diffs else 1


if __name__ == "__main__":
    sys.exit(main())
