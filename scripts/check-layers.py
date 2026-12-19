#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

import argparse
import os
import re
import subprocess
import sys

LAYERS = ["base", "check", "analysis", "schedule", "output", "driver", "entry"]
RANK = {name: i for i, name in enumerate(LAYERS)}
GENERATED = {
    "gen:std_embedded": ("std_embedded.c", ["ozni_std_files", "ozni_std_file_count"]),
    "gen:estimates_embedded": ("estimates_embedded.c", ["ozni_estimates_files", "ozni_estimates_file_count"]),
    "gen:agents_template": ("agents_template.h", ["agents_template"]),
}
FOLDERS = ["core/src", "core/include", "cli/src"]
# The functions that report a diagnostic: an output file that calls one chooses a diagnostic through a variable.
REPORTERS = re.compile(r"\b(ozni_diag_add|ozni_sema_diag|ozni_sema_limit_diag_at)\s*\(")
# A file of these layers reports only the codes of its own layer (est and own cover the analysis).
AT_LAYERS = ("base", "check", "schedule")
REQUESTS = {
    "steps_json": re.compile(r"\bsteps_json\b"),
    "record_json": re.compile(r"\brecord_json\b"),
}
# What the check keeps for the estimates is the same whatever their setting, and a record is never changed after it
# is pushed (plan F, D6): a function of the check reads est.on only to set it from the options (rule setting), and
# takes no step record for writing (rule record).
ONCE = {
    "setting": ("est.on", re.compile(r"\best\s*\.\s*on\b"), re.compile(r"\best\s*\.\s*on\b(?!\s*=(?!=))"),
                "reads whether the estimates are on (est.on), where the check makes the same records either way"),
    "record": ("step_records", re.compile(r"\bstep_records\b"), re.compile(r"\bozni_table_at\s*\([^,;]*\bstep_records\b"),
               "takes a step record for writing (ozni_table_at), where a record is never changed after it is pushed"),
}
DIAG = re.compile(r"\bOZNI_D_([A-Z]{3})_(\w+)")
INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*"([^"]+)"', re.M)
DEFINE = re.compile(r"^[ \t]*#[ \t]*define[ \t]+\w+(?:\([^)]*\))?((?:[^\n]*\\\n)*[^\n]*)", re.M)
DIRECTIVE = re.compile(r"^[ \t]*#(?:[^\n]*\\\n)*[^\n]*", re.M)
FUNCTION = re.compile(r"^(?:static\s+|inline\s+)*[A-Za-z_][\w \t*]*?\b([A-Za-z_]\w*)\s*\([^;{}]*\)\s*\{", re.M)
EXTERNAL_FUNCTION = re.compile(r"^(?!static\b|typedef\b|extern\b|struct\b|enum\b|union\b)[A-Za-z_][\w \t*]*?\b([A-Za-z_]\w*)\s*\([^;{}]*\)\s*\{", re.M)
EXTERNAL_DATA = re.compile(r"^(?!static\b|extern\b|typedef\b)(?:const\s+)?[A-Za-z_]\w*\s+(?:const\s+)?\**\s*([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*=", re.M)
DECLARATION = re.compile(r"^(?:extern\s+)?[A-Za-z_][\w \t*]*?\b[A-Za-z_]\w*\s*\([^;{}=]*\)\s*;", re.M)
SEMA = "core/src/sema_int.h"
SEMA_FIXED = ("pr", "c")
# The layers whose files write no member through a part of another layer: the check alone writes its parts, and
# the analysis keeps its results in its own part settled (plan F, D7).
WRITE_LAYERS = ("analysis", "schedule", "output", "driver")
STRUCT = re.compile(r"\b(?:struct|union)\s+(\w*)\s*\{")
# The initializer of struct sema names every part, as its declaration does.
SEMA_INIT = re.compile(r"\(\s*sema\s*\)\s*\{")
# Comments and literals become blanks of the same length, so that offsets keep their lines; the name of an
# #include stays, because the rule dir reads it.
TOKEN = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)


def blank(m):
    s = m.group(0)
    if s.startswith('"') and re.search(r"#[ \t]*include[ \t]*$", m.string[max(0, m.start() - 40):m.start()]):
        return s
    return re.sub(r"[^\n]", " ", s)


def data_lines(path):
    try:
        with open(path, encoding="utf-8") as f:
            lines = f.read().split("\n")
    except OSError as e:
        sys.exit(f"check-layers: cannot read {path}: {e.strerror}")
    for n, line in enumerate(lines, 1):
        if line.strip() and not line.startswith("#"):
            yield n, line


def body_end(text, brace):
    depth = 0
    for i in range(brace, len(text)):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return i + 1
    return len(text)


def functions(text):
    out = []
    for m in FUNCTION.finditer(text):
        brace = m.end() - 1
        out.append((brace, body_end(text, brace), m.group(1)))
    return out


def struct_members(text):
    out = []
    for m in STRUCT.finditer(text):
        body = text[m.end():body_end(text, m.end() - 1) - 1]
        flat, depth = [], 0
        for ch in body:
            depth += {"{": 1, "}": -1}.get(ch, 0)
            if depth == 0 and ch != "}":
                flat.append(ch)
        names = []
        for decl in "".join(flat).split(";"):
            decl = re.sub(r"\[[^\]]*\]|:\s*\d+\s*$", "", decl)
            for one in decl.split(","):
                w = re.search(r"\(\s*\*\s*(\w+)\s*\)", one) or re.search(r"(\w+)\s*$", one)
                if w:
                    names.append(w.group(1))
        out.append((m.group(1), names))
    return out


def blank_spans(text, pattern):
    for m in pattern.finditer(text):
        end = body_end(text, m.end() - 1)
        text = text[:m.start()] + re.sub(r"[^\n]", " ", text[m.start():end]) + text[end:]
    return text


def writes(text, part):
    through = r"(?:->|\.)\s*" + part + r"\s*(?:\.|->)\s*\w+(?:\s*(?:(?:\.|->)\s*\w+|\[[^\]]*\]))*"
    found = [m.start() for m in re.finditer(through + r"\s*(?:[-+*/%&|^]|<<|>>)?=(?!=)", text)]
    found += [m.start() for m in re.finditer(through + r"\s*(?:\+\+|--)", text)]
    found += [m.start() for m in re.finditer(r"(?:\+\+|--)\s*\w+\s*" + through, text)]
    found += [m.start() for m in re.finditer(r"\.\s*" + part + r"\s*=\s*\{", text)]
    found += [m.start() for m in re.finditer(r"\bozni_table_(?:push|truncate|at)\s*\(\s*&?\s*\w+\s*" + through, text)]
    for m in re.finditer(r"&\s*\(?\s*\w+\s*(?:->|\.)\s*" + part + r"\b", text):
        before = text[:m.start()].rstrip()
        if not before or before[-1] in "(,=;{}?:!" or re.search(r"\breturn$", before):
            found.append(m.start())
    return found


def use_text(path, text):
    pieces = [m.group(1) for m in DEFINE.finditer(text)]
    rest = DIRECTIVE.sub(lambda m: re.sub(r"[^\n]", " ", m.group(0)), text)
    if path.endswith(".c"):
        pieces.append(DECLARATION.sub(lambda m: re.sub(r"[^\n]", " ", m.group(0)), rest))
    else:
        pieces += [rest[s:e] for s, e, _ in functions(rest)]
    return "\n".join(pieces)


def main():
    ap = argparse.ArgumentParser(description="Check that the files of the compiler use only their layer and those left of it.")
    ap.add_argument("--layers", default="scripts/layers.txt")
    ap.add_argument("--diag-codes", default="core/src/diag_codes.def")
    ap.add_argument("--diag-layers", default="core/src/diag_layers.def")
    ap.add_argument("--deciders", default="scripts/deciders.txt")
    a = ap.parse_args()

    malformed = 0

    def bad(message):
        nonlocal malformed
        malformed += 1
        print(message)

    tracked = subprocess.run(["git", "ls-files", "--", *FOLDERS], capture_output=True, text=True)
    if tracked.returncode != 0:
        sys.exit("check-layers: git ls-files failed")
    files = [p for p in tracked.stdout.split("\n") if p]
    layer, gen, part_layer = {}, {}, {}
    listed = set()
    for n, line in data_lines(a.layers):
        parts = line.split("\t")
        if parts[0] in listed:
            bad(f"{a.layers}:{n}: {parts[0]}: listed twice")
            continue
        listed.add(parts[0])
        if len(parts) != 2 or parts[1] not in RANK:
            bad(f"{a.layers}:{n}: want PATH<TAB>LAYER with a known layer" +
                (f", unknown layer {parts[1]}" if len(parts) == 2 else ""))
            continue
        if parts[0].startswith("part:"):
            part_layer[parts[0][len("part:"):]] = parts[1]
            continue
        if parts[0].startswith("gen:"):
            if parts[0] not in GENERATED:
                bad(f"{a.layers}:{n}: {parts[0]} is not one of {', '.join(GENERATED)}")
                continue
            gen[parts[0]] = parts[1]
        elif parts[0] not in files:
            bad(f"{a.layers}:{n}: {parts[0]}: not a tracked file of {', '.join(FOLDERS)}")
            continue
        layer[parts[0]] = parts[1]
    for g in GENERATED:
        if g not in gen:
            bad(f"{a.layers}: no line {g}")
    for p in files:
        if p not in layer:
            bad(f"{p}: not in {a.layers}")

    sources = [p for p in files if p.endswith((".c", ".h", ".def")) and p in layer]
    text = {}
    for p in sources:
        with open(p, encoding="utf-8", errors="replace") as f:
            text[p] = TOKEN.sub(blank, f.read())

    owner = {}
    for p in sources:
        if p.endswith(".c"):
            plain = DIRECTIVE.sub("", text[p])
            for m in EXTERNAL_FUNCTION.finditer(plain):
                owner.setdefault(m.group(1), p)
            for m in EXTERNAL_DATA.finditer(plain):
                owner.setdefault(m.group(1), p)
    for g, (_, names) in GENERATED.items():
        for name in names:
            owner.setdefault(name, g)
    owner.pop("main", None)
    by_include = {os.path.basename(p): p for p in sources if not p.endswith(".c")}
    by_include.update({f: g for g, (f, _) in GENERATED.items()})
    names = re.compile(r"\b(" + "|".join(sorted(map(re.escape, owner), key=len, reverse=True)) + r")\b") if owner else None

    codes, diag_layer, code_layer = {}, {}, {}
    if os.path.exists(a.diag_codes):
        for _, line in data_lines(a.diag_codes):
            m = re.match(r"^\s*OZNI_DIAG\(\s*([A-Z]{3}[0-9]{3})\s*,\s*([A-Z]{3})\s*,\s*(\w+)", line)
            if m:
                codes[(m.group(2), m.group(3))] = m.group(1)
    if os.path.exists(a.diag_layers):
        for _, line in data_lines(a.diag_layers):
            m = re.match(r"^\s*OZNI_DIAG_LAYER\(\s*([A-Z]{3})\s*,\s*([A-Z]+)\s*\)", line)
            if m:
                diag_layer[m.group(1)] = m.group(2).lower()
            m = re.match(r"^\s*OZNI_DIAG_CODE_LAYER\(\s*([A-Z]{3}[0-9]{3})\s*,\s*([A-Z]+)\s*\)", line)
            if m:
                code_layer[m.group(1)] = m.group(2).lower()

    findings, edges = [], 0
    if not part_layer:
        bad(f"parts: {a.layers}: no part: line")
    plain_of = {p: DIRECTIVE.sub("", text[p]) for p in sources}
    sema_struct = [ms for name, ms in struct_members(plain_of[SEMA]) if name == "sema"] if SEMA in plain_of else []
    if not sema_struct:
        bad(f"parts: {SEMA}: no struct sema")
    seen_requests = set()
    seen_once = set()

    def hit(rule, p, name, what):
        if (rule, p, name) not in [f[:3] for f in findings]:
            findings.append((rule, p, name, what))

    if sema_struct and part_layer:
        for name in sema_struct[0]:
            if name not in SEMA_FIXED and name not in part_layer:
                hit("parts", SEMA, name, "is a member of struct sema with no part: line in " + a.layers)
        for name in part_layer:
            if name not in sema_struct[0]:
                hit("parts", SEMA, name, "is listed as a part and is no member of struct sema")
    for p in sources:
        for struct, members in struct_members(plain_of[p]):
            for name in members:
                if name in part_layer and not (p == SEMA and struct == "sema"):
                    hit("parts", p, name, f"is a part's name and a member of struct {struct or '(no name)'}")
    part_ref = re.compile(r"(?:->|\.)\s*(" + "|".join(map(re.escape, sorted(part_layer, key=len, reverse=True))) +
                          r")\b") if part_layer else None

    for p in sources:
        here = RANK[layer[p]]
        t = text[p]
        for m in INCLUDE.finditer(t):
            target = by_include.get(os.path.basename(m.group(1)))
            if target is None:
                continue
            edges += 1
            there = layer.get(target) or gen.get(target)
            if RANK[there] > here:
                hit("dir", p, os.path.basename(m.group(1)), f"includes {m.group(1)} ({there})")
        uses = use_text(p, t)
        for m in names.finditer(uses) if names else ():
            target = owner[m.group(1)]
            if target == p:
                continue
            edges += 1
            there = layer.get(target) or gen.get(target)
            if RANK[there] > here:
                hit("dir", p, m.group(1), f"uses {m.group(1)} of {target} ({there})")
        plain = DIRECTIVE.sub(lambda m: m.group(0) if re.match(r"\s*#\s*define", m.group(0)) else "", t)
        for name, pattern in REQUESTS.items():
            if pattern.search(plain):
                seen_requests.add(name)
        if layer[p] == "output":
            for m in DIAG.finditer(uses):
                hit("diag", p, m.group(0), f"names the diagnostic {m.group(0)}")
            for m in REPORTERS.finditer(uses):
                hit("diag", p, m.group(1), f"calls {m.group(1)}, which reports a diagnostic")
        for m in DIAG.finditer(uses):
            code = codes.get((m.group(1), m.group(2)))
            of_analysis = code_layer.get(code, diag_layer.get(m.group(1))) == "analysis"
            if layer[p] == "analysis" and not of_analysis:
                hit("est", p, m.group(0), f"emits {m.group(0)}, which is not a diagnostic of the analysis layer")
            elif layer[p] != "analysis" and of_analysis:
                hit("own", p, m.group(0), f"names {m.group(0)}, a diagnostic of the analysis layer, outside it")
            elif layer[p] in AT_LAYERS and code is not None:
                at = code_layer.get(code, diag_layer.get(m.group(1)))
                if at is not None and at != layer[p]:
                    hit("at", p, m.group(0), f"reports {code}, a diagnostic of the {at} layer")
        if part_ref:
            for m in part_ref.finditer(blank_spans(plain, SEMA_INIT)):
                there = part_layer[m.group(1)]
                if RANK[there] > here:
                    hit("reach", p, m.group(1), f"names the part {m.group(1)} of the {there} layer")
            if layer[p] in WRITE_LAYERS:
                for name, there in part_layer.items():
                    if there != layer[p] and writes(plain, re.escape(name)):
                        hit("write", p, name, f"writes through the part {name} of the {there} layer")
        for rule, (_, used, _, _) in ONCE.items():
            if used.search(plain):
                seen_once.add(rule)
        if layer[p] == "check":
            for s, e, fn in functions(plain):
                for name, pattern in REQUESTS.items():
                    if pattern.search(plain, s, e):
                        hit("ask", p, fn, f"{fn} reads the output request {name}")
                for rule, (_, _, pattern, what) in ONCE.items():
                    if pattern.search(plain, s, e):
                        hit(rule, p, fn, f"{fn} {what}")

    deciders = []
    for n, line in data_lines(a.deciders) if os.path.exists(a.deciders) else ():
        parts = line.split("\t")
        if len(parts) != 3 or not parts[1].isdigit() or not parts[2].strip():
            bad(f"{a.deciders}:{n}: want NAME<TAB>CALLS<TAB>REASON")
            continue
        deciders.append((parts[0], int(parts[1])))
    for name, want in deciders:
        call = re.compile(r"\b" + re.escape(name) + r"\s*\(")
        got = 0
        for p in sources:
            if not p.endswith(".c"):
                continue
            plain = DIRECTIVE.sub("", text[p])
            defs = {m.start(1) for m in FUNCTION.finditer(plain) if m.group(1) == name}
            got += sum(1 for m in call.finditer(plain) if m.start() not in defs)
        if got != want:
            findings.append(("calls", name, f"{got} calls", f"want {want}: one function decides this, and only its callers call it"))
    if sources:
        for name in REQUESTS:
            if name not in seen_requests:
                bad(f"ask: {name} is found nowhere in the sources; the list of output requests is out of date")
        for rule, (word, _, _, _) in ONCE.items():
            if rule not in seen_once:
                bad(f"{rule}: {word} is found nowhere in the sources; the rule is out of date")
    for rule, p, name, what in findings:
        print(f"{rule}\t{p}\t{name}\t{what}")
    count = len([p for p in layer if not p.startswith("gen:")])
    print(f"layers: {count} files, {edges} edges, {len(findings)} findings, {malformed} malformed")
    return 0 if sources and edges and not (findings or malformed) else 1


if __name__ == "__main__":
    sys.exit(main())
