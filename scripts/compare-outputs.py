#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

import argparse
import concurrent.futures
import difflib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cli_flags  # noqa: E402

EMITS = ["ir", "schedule", "steps", "signatures", "definitions", "types", "record"]
OUTPUT_VALUED = {"--format", "--emit", "--estimates", "-o", "--output", "--kind", "--lang", "--dialect", "--stage"}
OUTPUT_BARE = {"--record", "--strict", "--fixes", "--no-spans", "--rules"}
REGISTRY = cli_flags.read()
VALUED = cli_flags.valued(REGISTRY)
COMMANDS = {"check", "build", "render", "bundle", "unbundle", "init"}

CONTEXT_PATHS = {
    "check": ["check"],
    "check.json": ["check", "--format", "json"],
    "check.sarif": ["check", "--format", "sarif"],
    **{f"check.emit-{e}": ["check", "--format", "json", "--emit", e] for e in EMITS},
    "check.emit-all": ["check", "--format", "json", "--emit", ",".join(EMITS)],
    "check.mask-bindings": ["check", "--format", "json", "--emit", "ir,schedule,steps,definitions"],
    "check.mask-bindings-types": ["check", "--format", "json", "--emit", "ir,schedule,steps,definitions,types"],
    "check.mask-golden-json": ["check", "--format", "json", "--emit", "ir,schedule,steps,signatures,definitions,types"],
    "check.estimates-on": ["check", "--estimates", "on"],
    "check.estimates-off": ["check", "--estimates", "off"],
    "check.json.estimates-off": ["check", "--format", "json", "--estimates", "off", "--emit", "ir,schedule,steps"],
    "check.record": ["check", "--record"],
    "check.record.json": ["check", "--record", "--format", "json", "--emit", "record"],
    "check.record.estimates-off": ["check", "--record", "--estimates", "off"],
    "check.strict": ["check", "--strict"],
    "check.strict.json": ["check", "--strict", "--format", "json"],
    "check.fixes": ["check", "--fixes"],
    "debug.steps": ["debug", "steps"],
    "debug.requires": ["debug", "requires"],
    "debug.ir": ["debug", "ir"],
    "debug.schedule": ["debug", "schedule"],
    "debug.schedule.json": ["debug", "schedule", "--format", "json"],
    "debug.schedule.estimates-on": ["debug", "schedule", "--estimates", "on"],
    "debug.schedule.estimates-off": ["debug", "schedule", "--estimates", "off"],
    "debug.ir.estimates-off": ["debug", "ir", "--estimates", "off"],
    "debug.record": ["debug", "record", "--record"],
    "debug.definitions": ["debug", "definitions"],
    "debug.entry": ["debug", "entry"],
    "render": ["render", "--kind", "recipe", "--lang", "en"],
    "build": ["build"],
    "build.sarif": ["build", "--format", "sarif"],
    "build.estimates-off": ["build", "--estimates", "off"],
}
PACKAGE_PATHS = {"debug.modules": ["debug", "modules"], "bundle": ["bundle"],
                 "bundle.estimates-off": ["bundle", "--estimates", "off"], "bundle.unbundle": None}
FILE_PATHS = {"debug.ast": ["debug", "ast"], "debug.ast.no-spans": ["debug", "ast", "--no-spans"],
              "debug.ast.rules": ["debug", "ast", "--rules"]}
GLOBAL_PATHS = {
    "usage": [],
    "version": ["--version"],
    "debug.fields": ["debug", "fields"],
    "debug.annotations": ["debug", "annotations"],
    "debug.std-check": ["debug", "std-check"],
    "debug.embedded-std": ["debug", "embedded-std"],
    "debug.embedded-estimates": ["debug", "embedded-estimates"],
    "debug.options": ["debug", "options"],
    "option.long-forms": ["debug", "options", "--servings", "3", "--cooks", "2", "--serve-at", "18:00", "--cleanup",
                          "afterMeal", "--prefer", "a,b", "--strict", "--estimates", "off", "--allow", "x", "--warn",
                          "y", "--deny", "z"],
    "option.short-forms": ["debug", "options", "-s", "3", "-c", "2", "-t", "18:00"],
    "option.short-kitchen": ["check", "-k", "home"],
    "option.short-output": ["bundle", "-o", "out.ozen"],
    "option.unknown": ["check", "--bogus"],
    "option.missing-value": ["check", "--kitchen"],
    "option.emit-unknown": ["check", "--emit", "bogus"],
    "option.format-unknown": ["check", "--format", "bogus"],
    "option.estimates-unknown": ["check", "--estimates", "maybe"],
    "init": ["init"],
    "init.dir": ["init", "kitchenNotes", "--name", "notes"],
}
WRITERS = {"build", "bundle", "unbundle", "init"}
ARGV0 = "ozen"
NODE_STAND_IN = "#!/bin/sh\nexec cat\n"


def fail(message):
    sys.stderr.write(f"compare-outputs: {message}\n")
    sys.exit(2)


def entries_of(top):
    packages = set()
    for base, _dirs, names in os.walk(top):
        if "expected.out" in names or "expect.yaml" in names:
            packages.add(base)
    found = []
    for base, dirs, names in os.walk(top):
        dirs.sort()
        if base in packages:
            found.append(base)
        if any(base == p or base.startswith(p + os.sep) for p in packages):
            continue
        found += [os.path.join(base, n) for n in names if n.endswith(".ozen")]
    return sorted(set(found))


def args_lines(entry):
    lines = []
    if os.path.isdir(entry):
        path = os.path.join(entry, "args")
        if os.path.isfile(path):
            with open(path, encoding="utf-8", errors="replace") as f:
                lines = [line.rstrip("\n") for line in f if line.strip()]
    else:
        with open(entry, encoding="utf-8", errors="replace") as f:
            for line in f:
                if not line.startswith("// args: "):
                    break
                lines.append(line[len("// args: "):].rstrip("\n"))
    return lines or ["check"]


def context_of(line):
    words = line.split()
    k = 0
    if words and words[0] == "debug":
        k = 2
    elif words and words[0] in COMMANDS:
        k = 1
    kept = []
    while k < len(words):
        w = words[k]
        if w in OUTPUT_VALUED:
            k += 2
        elif w in OUTPUT_BARE:
            k += 1
        elif w in VALUED and k + 1 < len(words):
            kept += words[k:k + 2]
            k += 2
        else:
            kept.append(w)
            k += 1
    return tuple(kept)


def sample_contexts(sample):
    # Read without PyYAML, which the lint may not have: only the keys the samples use.
    with open(os.path.join(sample, "expect.yaml"), encoding="utf-8") as f:
        text = f.read()
    top = re.search(r"^entry: *(\S+)", text, re.M)
    out = []
    for block in re.split(r"^  - name:", text, flags=re.M)[1:]:
        argv = []
        for key, flag in (("kitchen", "--kitchen"), ("options", "--options"), ("cooks", "--cooks")):
            m = re.search(rf"^    {key}: *(\S+)", block, re.M)
            if m:
                argv += [flag, m.group(1)]
        m = re.search(r"^    entry: *(\S+)", block, re.M)
        entry = m.group(1) if m else (top.group(1) if top else None)
        if entry:
            argv += ["--entry", entry]
        m = re.search(r"^    args: *\[(.*)\]", block, re.M)
        if m:
            argv += [a.strip() for a in m.group(1).split(",") if a.strip()]
        out.append(tuple(argv))
    return out


class Run:
    __slots__ = ("context", "path", "folder", "argv", "private", "unbundle")

    def __init__(self, context, path, folder, argv, private=False, unbundle=False):
        self.context, self.path, self.folder, self.argv = context, path, folder, argv
        self.private, self.unbundle = private, unbundle


def plan_runs(inputs, tree):
    runs, read = [], 0
    for top in inputs:
        for entry in entries_of(os.path.join(tree, top)):
            rel = os.path.relpath(entry, tree)
            is_dir = os.path.isdir(entry)
            folder = rel if is_dir else os.path.dirname(rel)
            target = [] if is_dir else [os.path.basename(entry)]
            lines = args_lines(entry)
            read += 1
            contexts = sample_contexts(entry) if is_dir and os.path.isfile(os.path.join(entry, "expect.yaml")) else []
            contexts += [context_of(line) for line in lines]
            seen = []
            for c in contexts:
                if c not in seen:
                    seen.append(c)
            for ctx in seen:
                cid = " ".join([rel, *ctx])
                for name, head in CONTEXT_PATHS.items():
                    argv = [*cli_flags.kept_argv(REGISTRY, [*head, *ctx]), *target]
                    runs.append(Run(cid, name, folder, argv, private=head[0] in WRITERS))
            for line in lines:
                words = line.split()
                runs.append(Run(" ".join([rel, *context_of(line)]), "as-written: " + line, folder, [*words, *target],
                                private=bool(set(words) & (WRITERS | {"-o", "--output"}))))
            if is_dir and os.path.isfile(os.path.join(entry, "package.ozen")):
                for name, head in PACKAGE_PATHS.items():
                    runs.append(Run(rel, name, folder, head or [], private=True, unbundle=head is None))
            files = [entry] if not is_dir else sorted(
                os.path.join(b, n) for b, _d, ns in os.walk(entry) for n in ns if n.endswith(".ozen"))
            for f in files:
                frel = os.path.relpath(f, tree)
                for name, head in FILE_PATHS.items():
                    runs.append(Run(frel, name, os.path.dirname(frel), [*head, os.path.basename(f)]))
    package = next((r.folder for r in runs if r.path == "bundle"), None)
    for name, argv in GLOBAL_PATHS.items():
        folder = package if argv[:1] in (["check"], ["bundle"]) and package else None
        runs.append(Run("<global>", name, folder, argv, private=True))
    return runs, read


def files_of(folder):
    out = {}
    for base, _dirs, names in os.walk(folder):
        for n in names:
            p = os.path.join(base, n)
            with open(p, "rb") as f:
                out[os.path.relpath(p, folder)] = f.read()
    return out


def execute(program, run, tree, scratch, env, timeout):
    shutil.rmtree(scratch, ignore_errors=True)
    os.makedirs(scratch)
    if run.private:
        cwd = os.path.join(scratch, "w")
        if run.folder is None:
            os.makedirs(cwd)
        else:
            shutil.copytree(os.path.join(tree, run.folder), cwd)
        before = files_of(cwd)
    else:
        cwd = os.path.join(tree, run.folder)
    parts = {}
    try:
        if run.unbundle:
            b = subprocess.run([ARGV0, "bundle"], executable=program, cwd=cwd, env=env, capture_output=True,
                               timeout=timeout)
            parts["bundle status"] = str(b.returncode).encode()
            parts["bundle stderr"] = b.stderr
            with open(os.path.join(scratch, "b.ozen"), "wb") as f:
                f.write(b.stdout)
            cwd = scratch
            argv = [ARGV0, "unbundle", "b.ozen", "-o", "u"]
            before = files_of(cwd)
        else:
            argv = [ARGV0, *run.argv]
        proc = subprocess.run(argv, executable=program, cwd=cwd, env=env, capture_output=True, timeout=timeout)
        parts["stdout"], parts["stderr"], parts["status"] = proc.stdout, proc.stderr, str(proc.returncode).encode()
    except subprocess.TimeoutExpired:
        return {"timeout": b"timeout"}
    if run.private or run.unbundle:
        after = files_of(cwd)
        for name in sorted(after):
            if before.get(name) != after[name]:
                parts["file " + name] = after[name]
        for name in sorted(set(before) - set(after)):
            parts["file " + name] = b"(removed)"
    return parts


def show(data):
    return data.decode("utf-8", "replace").splitlines()


def compare(base, new, run):
    if "timeout" in base or "timeout" in new:
        return ["timeout"]
    lines = []
    for part in sorted(set(base) | set(new)):
        if base.get(part) == new.get(part):
            continue
        a = show(base[part]) if part in base else ["(missing)"]
        b = show(new[part]) if part in new else ["(missing)"]
        lines.append(f"  {part}:")
        lines += ["    " + x for x in list(difflib.unified_diff(a, b, "base", "new", lineterm=""))[:20]]
    return lines


INFO_ONLY = re.compile(r"^info-only ([A-Z]{3}[0-9]{3}(?:,[A-Z]{3}[0-9]{3})*):")
PATTERN_RULE = re.compile(r"^(?:except|mask) (.+?): ")
SAME_DIFF = "same-diff: "
STATUS_PARTS = {"status", "bundle status"}
TEXT_INFO = re.compile(r"^info ([A-Z]{3}[0-9]{3}) ")
TEXT_RESULT = re.compile(r"^(result \S+ errors=\d+ warnings=\d+ infos=)(\d+)$")
TEXT_ESTIMATES = re.compile(r"^estimates version=\S* sources=\S*$")
LAYER_ROW = re.compile(r"^OZNI_DIAG_(?:CODE_)?LAYER\((\w+), (\w+)\)$")
LAYERS = {}


def read_layers(path):
    """The table of the diagnostics' layers: a code's own row, else its category's."""
    try:
        with open(path, encoding="utf-8") as f:
            for line in f:
                m = LAYER_ROW.match(line.strip())
                if m is not None:
                    LAYERS[m.group(1)] = m.group(2)
    except OSError as e:
        fail(f"cannot read {path}: {e.strerror}")


def of_analysis(codes):
    return all(LAYERS.get(c, LAYERS.get(c[:3])) == "ANALYSIS" for c in codes)


def added_only(old, new, extra):
    added, i = [], 0
    for item in new:
        if i < len(old) and item == old[i]:
            i += 1
        elif extra(item):
            added.append(item)
        else:
            return None
    return added if i == len(old) else None


def infos_text(old, new, codes):
    """Added infos of the codes, and, when every code is of the analysis layer, the one line of the estimates that the
    CLI prints when such a code is reported."""
    a, b = show(old), show(new)
    line = of_analysis(codes)
    added = added_only([x for x in a if not TEXT_RESULT.match(x)], [x for x in b if not TEXT_RESULT.match(x)],
                       lambda x: bool(TEXT_INFO.match(x)) and TEXT_INFO.match(x).group(1) in codes or
                       line and bool(TEXT_ESTIMATES.match(x)))
    if added is None:
        return False
    lines = [x for x in added if TEXT_ESTIMATES.match(x)]
    added = [x for x in added if not TEXT_ESTIMATES.match(x)]
    if len(lines) > 1 or lines and not added:
        return False
    ra = [TEXT_RESULT.match(x) for x in a if TEXT_RESULT.match(x)]
    rb = [TEXT_RESULT.match(x) for x in b if TEXT_RESULT.match(x)]
    if len(ra) != len(rb) or len(ra) > 1:
        return False
    return not ra or (ra[0].group(1) == rb[0].group(1) and int(rb[0].group(2)) == int(ra[0].group(2)) + len(added))


def infos_json(a, b, codes):
    if isinstance(a, dict) and isinstance(b, dict) and isinstance(a.get("diagnostics"), list):
        added = added_only(a["diagnostics"], b.get("diagnostics") or [],
                           lambda d: isinstance(d, dict) and d.get("severity") == "info" and d.get("code") in codes)
        if added is None:
            return False
        oa, ob = dict(a.get("outcome") or {}), dict(b.get("outcome") or {})
        if "infos" in oa or "infos" in ob:
            if ob.get("infos") != (oa.get("infos") or 0) + len(added):
                return False
            oa.pop("infos", None)
            ob.pop("infos", None)
        rest_a = {k: v for k, v in a.items() if k not in ("diagnostics", "outcome")}
        rest_b = {k: v for k, v in b.items() if k not in ("diagnostics", "outcome")}
        return oa == ob and rest_a == rest_b
    if isinstance(a, dict) and isinstance(b, dict) and isinstance(a.get("runs"), list):
        ra, rb = a["runs"], b.get("runs")
        if not isinstance(rb, list) or len(ra) != len(rb):
            return False
        for x, y in zip(ra, rb):
            rules_x = ((x.get("tool") or {}).get("driver") or {}).get("rules") or []
            rules_y = ((y.get("tool") or {}).get("driver") or {}).get("rules") or []
            if added_only(rules_x, rules_y, lambda r: isinstance(r, dict) and r.get("id") in codes) is None:
                return False
            strip = lambda rs: [{k: v for k, v in r.items() if k != "ruleIndex"} for r in rs]
            res_x, res_y = strip(x.get("results") or []), strip(y.get("results") or [])
            if added_only(res_x, res_y, lambda r: r.get("level") == "note" and r.get("ruleId") in codes) is None:
                return False
            for r, rules in ((x.get("results") or [], rules_x), (y.get("results") or [], rules_y)):
                if any(rules[q["ruleIndex"]].get("id") != q.get("ruleId") for q in r
                       if isinstance(q.get("ruleIndex"), int) and q["ruleIndex"] < len(rules)):
                    return False
            drop = lambda run: {k: (v if k != "tool" else {**v, "driver": {kk: vv for kk, vv in v.get("driver", {}).items() if kk != "rules"}})
                                for k, v in run.items() if k != "results"}
            if drop(x) != drop(y):
                return False
        return {k: v for k, v in a.items() if k != "runs"} == {k: v for k, v in b.items() if k != "runs"}
    return counts_only(a, b)


def counts_only(a, b):
    if isinstance(a, dict) and isinstance(b, dict):
        if set(a) != set(b):
            return False
        return all(counts_only(a[k], b[k]) if k != "infos" else isinstance(a[k], int) and isinstance(b[k], int)
                   and b[k] >= a[k] for k in a)
    if isinstance(a, list) and isinstance(b, list):
        return len(a) == len(b) and all(counts_only(x, y) for x, y in zip(a, b))
    return a == b


def infos_only(base, new, codes):
    if "timeout" in base or "timeout" in new or set(base) != set(new):
        return False
    for part in base:
        if base[part] == new[part]:
            continue
        try:
            a, b = json.loads(base[part]), json.loads(new[part])
        except ValueError:
            if not infos_text(base[part], new[part], codes):
                return False
            continue
        if not infos_json(a, b, codes):
            return False
    return True


def equal_after(base, new, pattern, both):
    if "timeout" in base or "timeout" in new or set(base) != set(new):
        return False
    for part in base:
        if part in STATUS_PARTS:
            if base[part] != new[part]:
                return False
            continue
        old = base[part].decode("utf-8", "surrogateescape")
        if both:
            old = pattern.sub("", old)
        if pattern.sub("", new[part].decode("utf-8", "surrogateescape")) != old:
            return False
    return True


def difference(base, new, mask):
    if "timeout" in base or "timeout" in new:
        return None

    def lines(data, part):
        if data is None:
            return ["(missing)"]
        text = data.decode("utf-8", "surrogateescape")
        return (mask.sub("", text) if mask is not None and part not in STATUS_PARTS else text).splitlines()

    out = []
    for part in sorted(set(base) | set(new)):
        a, b = lines(base.get(part), part), lines(new.get(part), part)
        if a == b:
            continue
        removed, added = [], []
        for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
            if tag != "equal":
                removed += a[i1:i2]
                added += b[j1:j2]
        out.append((part, tuple(sorted(removed)), tuple(sorted(added))))
    return tuple(out)


def may_match_newline(pattern):
    """Whether a text a match of pattern consumes may hold a line break, read from the parsed pattern: no sample text
    decides it, since a pattern matches a line break only beside the text around it."""
    try:
        import re._parser as parser
    except ImportError:
        import sre_parse as parser
    parsed = parser.parse(pattern)

    def in_class(items):
        hit, negate = False, False
        for op, av in items:
            name = str(op)
            if name == "NEGATE":
                negate = True
            elif name == "LITERAL":
                hit = hit or av == 10
            elif name == "RANGE":
                hit = hit or av[0] <= 10 <= av[1]
            elif name == "CATEGORY":
                c = str(av)
                hit = hit or (("SPACE" in c or "LINEBREAK" in c) and "NOT_" not in c) or \
                    "NOT_DIGIT" in c or "NOT_WORD" in c
        return hit != negate

    def walk(items, dotall):
        for op, av in items:
            name = str(op)
            if name == "LITERAL" and av == 10 or name == "NOT_LITERAL" and av != 10 or name == "ANY" and dotall:
                return True
            if name == "IN" and in_class(av):
                return True
            if name == "SUBPATTERN" and walk(av[3], (dotall or bool(av[1] & re.S)) and not av[2] & re.S):
                return True
            if name in ("MAX_REPEAT", "MIN_REPEAT", "POSSESSIVE_REPEAT") and walk(av[2], dotall):
                return True
            if name == "BRANCH" and any(walk(b, dotall) for b in av[1]):
                return True
            if name == "ATOMIC_GROUP" and walk(av, dotall):
                return True
            if name == "GROUPREF_EXISTS" and any(walk(b, dotall) for b in av[1:] if b is not None):
                return True
        return False

    return walk(parsed, bool(parsed.state.flags & re.S))


def pattern_of(text, n, bad):
    try:
        rx = re.compile(text)
    except re.error as e:
        fail(f"changed: line {n}: the regular expression {text!r} does not compile: {e}")
    if rx.fullmatch(""):
        bad.append(f"changed: line {n}: the regular expression {text!r} matches the empty text")
        return None
    if may_match_newline(text):
        bad.append(f"changed: line {n}: the regular expression {text!r} may match a line break")
        return None
    return rx


def rule_of(reason, n, bad):
    for word in ("except", "mask"):
        if not reason.startswith(word + " "):
            continue
        m = PATTERN_RULE.match(reason)
        if m is None:
            bad.append(f"changed: line {n}: want {word} REGEX: REASON")
            return None
        rx = pattern_of(m.group(1), n, bad)
        if rx is None:
            return None
        if word == "mask" and reason[m.end():].startswith(SAME_DIFF):
            return "same-diff", rx
        return word, rx
    m = INFO_ONLY.match(reason)
    if m is not None:
        return "info-only", set(m.group(1).split(","))
    if reason.startswith(SAME_DIFF):
        return "same-diff", None
    return "plain", None


def read_changed(path):
    allowed, seen, bad = {}, set(), []
    with open(path, encoding="utf-8") as f:
        for n, line in enumerate(f, 1):
            if not line.strip():
                continue
            parts = [p.strip() for p in line.rstrip("\n").split(" | ")]
            if len(parts) != 3 or not all(parts):
                bad.append(f"changed: line {n}: want CONTEXT | PATH | REASON")
                continue
            key, reason = (parts[0], parts[1]), parts[2]
            if key in seen:
                bad.append(f"changed: line {n}: {key[0]} | {key[1]} is written twice")
                continue
            seen.add(key)
            rule = rule_of(reason, n, bad)
            if rule is None:
                continue
            if rule[0] == "plain" and key[0] == "*":
                bad.append(f"changed: line {n}: a line of every context needs except, info-only, same-diff or mask")
                continue
            allowed[key] = rule
    return allowed, bad


def usage_modes(program, env):
    proc = subprocess.run([ARGV0], executable=program, env=env, capture_output=True, timeout=60)
    modes = []
    for line in (proc.stdout + proc.stderr).decode("utf-8", "replace").splitlines():
        m = re.match(r"^\s*(?:usage:)?\s*ozen debug (\S+)", line)
        if m:
            modes += m.group(1).split("|")
    return modes


def header_kinds(header):
    try:
        with open(header, encoding="utf-8") as f:
            text = f.read()
    except OSError as e:
        fail(f"cannot read {header}: {e.strerror}")
    return [k.lower() for k in re.findall(r"\bRECIPE_EMIT_([A-Z]+)\b", text)]


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    ap = argparse.ArgumentParser(description="Run two ozen programs on every context and path and compare.")
    ap.add_argument("--changed", help="lines CONTEXT | PATH | REASON: pairs allowed to differ; the context * stands for every context and the path * for every path; a reason 'info-only CODE[,CODE...]: ...' allows only added info diagnostics of those codes; a reason 'except REGEX: ...' allows only an output that removing every match of REGEX from each part of the second build's output makes the first's; a reason 'mask REGEX: ...' allows only outputs that removing every match of REGEX from each part of both builds' outputs makes equal; a reason 'same-diff: ...' allows only runs whose removed and added lines of each part, and exit status, are those of the first run the line takes in the order of context and path, and 'mask REGEX: same-diff: ...' allows a run the mask makes equal and applies same-diff to the others; a line of the context * needs one of these rules")
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 4)
    ap.add_argument("--timeout", type=float, default=60)
    ap.add_argument("--header", default=os.path.join(here, "..", "core", "include", "ozen.h"))
    ap.add_argument("--layers", default=os.path.join(here, "..", "core", "src", "diag_layers.def"),
                    help="the table of the diagnostics' layers; an info-only line whose codes are all of the analysis "
                    "layer also allows the line of the estimates printed beside the added infos")
    ap.add_argument("--entries-script", default=os.path.join(here, "golden-entries.sh"))
    ap.add_argument("--list", action="store_true", help="print the runs instead of running them")
    ap.add_argument("--base-inputs", help="a folder holding the inputs of the first build at the same relative paths; "
                    "an input missing there is run by both builds on the second tree's copy")
    ap.add_argument("base")
    ap.add_argument("new")
    ap.add_argument("inputs", nargs="+")
    a = ap.parse_args()

    programs = [os.path.abspath(a.base), os.path.abspath(a.new)]
    for p in programs:
        if not os.access(p, os.X_OK):
            fail(f"not a program: {p}")
    allowed, bad = read_changed(a.changed) if a.changed else ({}, [])
    read_layers(a.layers)
    work = tempfile.mkdtemp(prefix="compare-")
    try:
        tree = os.path.join(work, "tree")
        for top in a.inputs:
            if os.path.isabs(top) or not os.path.isdir(top):
                fail(f"not a folder relative to here: {top}")
            shutil.copytree(top, os.path.join(tree, top), symlinks=True)
        trees = [tree, tree]
        removed = []
        if a.base_inputs:
            trees[0] = os.path.join(work, "base-tree")
            shutil.copytree(tree, trees[0], symlinks=True)
            for top in a.inputs:
                old = os.path.join(a.base_inputs, top)
                if not os.path.isdir(old):
                    continue
                shutil.copytree(old, os.path.join(trees[0], top), symlinks=True, dirs_exist_ok=True)
                now = {os.path.relpath(e, tree) for e in entries_of(os.path.join(tree, top))}
                removed += sorted(r for r in (os.path.relpath(e, a.base_inputs) for e in entries_of(old)) if r not in now)
        node = os.path.join(work, "node")
        with open(node, "w", encoding="utf-8") as f:
            f.write(NODE_STAND_IN)
        os.chmod(node, 0o755)
        renderer = os.path.join(work, "renderer.mjs")
        open(renderer, "w").close()
        env = {"PATH": os.environ.get("PATH", "/usr/bin:/bin"), "LC_ALL": "C", "TZ": "UTC", "HOME": work,
               "OZEN_NODE": node, "OZEN_RENDERER": renderer}

        runs, read = plan_runs(a.inputs, tree)
        if read == 0:
            print("compare: 0 contexts, 0 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed")
            return 1
        listed = subprocess.run(["bash", a.entries_script, *a.inputs], capture_output=True, text=True)
        expected = len([line for line in listed.stdout.splitlines() if line.strip()])
        if listed.returncode != 0 or read != expected:
            print(f"entries: {read} read, {expected} from {a.entries_script}")
            return 1
        names = set(CONTEXT_PATHS) | set(PACKAGE_PATHS) | set(FILE_PATHS) | set(GLOBAL_PATHS)
        missing = [f"check.emit-{k}" for k in header_kinds(a.header) if f"check.emit-{k}" not in names]
        missing += [f"debug.{m}" for m in usage_modes(programs[1], env) if f"debug.{m}" not in names]
        for name in missing:
            print(f"path table: {name} missing")
        if missing:
            return 1
        if a.list:
            for r in runs:
                print(f"{r.context} | {r.path} | {' '.join(r.argv) if not r.unbundle else 'bundle; unbundle b.ozen -o u'}"
                      f" | {r.folder if r.folder is not None else '(fresh folder)'}")
            return 0

        def one(item):
            i, run = item
            scratch = os.path.join(work, "runs", str(i))
            out = [execute(p, run, t, scratch, env, a.timeout) for p, t in zip(programs, trees)]
            shutil.rmtree(scratch, ignore_errors=True)
            lines = compare(*out, run)
            key = next((k for k in ((run.context, run.path), ("*", run.path), (run.context, "*"), ("*", "*"))
                        if k in allowed), None)
            kind, arg = allowed.get(key, (None, None))
            if not lines or key is None:
                return run, lines, key, key is not None
            if kind == "info-only":
                return run, lines, key, infos_only(*out, arg)
            if kind in ("except", "mask"):
                return run, lines, key, equal_after(*out, arg, both=kind == "mask")
            if kind == "same-diff":
                if arg is not None and equal_after(*out, arg, both=True):
                    return run, lines, key, True
                return run, lines, key, difference(*out, arg)
            return run, lines, key, True

        with concurrent.futures.ThreadPoolExecutor(max(1, a.jobs)) as ex:
            results = list(ex.map(one, enumerate(runs), chunksize=8))

        def compared(lines, key, verdict):
            return lines and key is not None and allowed[key][0] == "same-diff" and verdict is not True

        first = {}
        for run, lines, key, verdict in results:
            if compared(lines, key, verdict):
                order = (run.context, run.path)
                if key not in first or order < first[key][0]:
                    first[key] = order, verdict
        differ = allowed_n = 0
        found = set()
        for run, lines, key, verdict in results:
            if not lines:
                continue
            found.add(key)
            if compared(lines, key, verdict):
                verdict = verdict is not None and verdict == first[key][1]
            if verdict:
                allowed_n += 1
                continue
            differ += 1
            print(f"differ: {run.context} | {run.path}")
            for line in lines:
                print(line)
        for rel in removed:
            found.update((k for k in allowed if k[0] == rel))
            if not any(k[0] == rel for k in allowed):
                differ += 1
                print(f"removed: {rel}")
        stale = [k for k in allowed if k not in found]
        for k in stale:
            print(f"stale: {k[0]} | {k[1]}")
        for line in bad:
            print(line)
        contexts = len({r.context for r in runs})
        if not runs:
            print("compare: no context or no run")
        share = 100 * allowed_n / len(runs) if runs else 0
        print(f"compare: {contexts} contexts, {len(runs)} runs, {differ} differ, {allowed_n} allowed, {len(stale)} stale, "
              f"{share:.1f}% allowed")
        return 1 if differ or stale or bad or not runs or not contexts else 0
    finally:
        shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
