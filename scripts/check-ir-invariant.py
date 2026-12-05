#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

# Checks the IR of every golden and sample that checks without errors: each op node has an input
# for each food parameter of its action and, when the action gives one value, an output type; each
# plate node has an input.
# With --validate-only, it validates every JSON result against the result schema instead. An entry
# that gives no JSON result counts as a problem.

import argparse
import concurrent.futures
import json
import os
import shlex
import subprocess
import sys

FOOD_KINDS = ("ingredient", "trait", "alias")
PASSED_FLAGS = ("--kitchen", "-k", "--options", "--entry", "--estimates")


def entries(dirs):
    """The goldens and samples under the folders: a folder with expected.out, expect.yaml or args
    is one entry, and every other .ozen file is one entry."""
    found = []
    for top in dirs:
        packages = set()
        for base, _dirs, names in os.walk(top):
            if "expected.out" in names or "expect.yaml" in names:
                packages.add(base)
        for base, _dirs, names in os.walk(top):
            inside = any(base == p or base.startswith(p + os.sep) for p in packages)
            if base in packages:
                found.append(base)
            if inside:
                continue
            for name in names:
                if name.endswith(".ozen"):
                    found.append(os.path.join(base, name))
    return sorted(set(found))


def command(entry, ozen):
    """The folder to run in and the arguments of check for an entry, keeping the flags of its
    arguments that choose what is checked."""
    if os.path.isdir(entry):
        rundir, target, line = entry, [], ""
        args_file = os.path.join(entry, "args")
        if os.path.isfile(args_file):
            with open(args_file, encoding="utf-8") as f:
                line = f.readline()
    else:
        rundir, target = os.path.dirname(entry) or ".", [os.path.basename(entry)]
        with open(entry, encoding="utf-8", errors="replace") as f:
            first = f.readline()
        line = first[len("// args: "):] if first.startswith("// args: ") else ""
    words = shlex.split(line, posix=True) if line else []
    flags = []
    k = 0
    while k < len(words):
        if words[k] in PASSED_FLAGS and k + 1 < len(words):
            flags += [words[k], words[k + 1]]
            k += 2
        else:
            if not target and words[k].endswith(".ozen"):
                flags.append(words[k])
            k += 1
    argv = [ozen, "check", "--format", "json", "--emit", "ir,signatures,definitions", *flags, *target]
    return rundir, argv


def run(entry, ozen, timeout):
    rundir, argv = command(entry, ozen)
    try:
        proc = subprocess.run(argv, cwd=rundir, capture_output=True, timeout=timeout)
    except subprocess.TimeoutExpired:
        return entry, None
    text = proc.stdout.decode("utf-8", "replace")
    if not text.startswith("{"):
        return entry, None
    try:
        return entry, json.loads(text)
    except json.JSONDecodeError:
        return entry, None


def signatures(result):
    """For each action, the number of its parameters that take one food, and whether its output is
    one value (not a tuple of parts and not nothing)."""
    kinds = {}
    defs = result.get("definitions") or {}
    for d in defs.get("definitions", []) if isinstance(defs, dict) else []:
        kinds.setdefault(d.get("name"), d.get("kind"))
    counts = {}
    for sig in result.get("signatures") or []:
        n = 0
        for p in sig.get("params", []):
            t = (p.get("type") or "").strip()
            head = t.split("<", 1)[0].split("|", 1)[0].strip()
            if head == "Food" or kinds.get(head) in FOOD_KINDS:
                n += 1
        output = (sig.get("output") or "").strip()
        counts.setdefault(sig.get("name"), (n, output != "" and not output.startswith("(")))
    return counts


def problems(result):
    outcome = result.get("outcome") or {}
    if outcome.get("errors", 1) != 0:
        return []
    found = []
    sigs = signatures(result)
    for dish in result.get("ir") or []:
        for node in dish.get("nodes", []):
            where = f"{dish.get('name')} node {node.get('id')} ({node.get('label')})"
            kind = node.get("kind")
            inputs = node.get("inputs") or []
            if kind == "op":
                need, one_value = sigs.get(node.get("label"), (0, False))
                if one_value and not node.get("type"):
                    found.append(f"{where}: an op without an output type")
                if len(inputs) < need:
                    found.append(f"{where}: {len(inputs)} inputs for {need} food parameters")
            elif kind == "plate" and not inputs:
                found.append(f"{where}: a plate without inputs")
    return found


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ozen", required=True)
    ap.add_argument("--schema", required=True)
    ap.add_argument("--validate-only", action="store_true")
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 4)
    ap.add_argument("--timeout", type=float, default=20)
    ap.add_argument("dirs", nargs="+")
    a = ap.parse_args()
    ozen = os.path.abspath(a.ozen)
    with open(a.schema, encoding="utf-8") as f:
        schema = json.load(f)
    validator = None
    if a.validate_only:
        import jsonschema
        validator = jsonschema.Draft202012Validator(schema)
    todo = entries(a.dirs)
    if not todo:
        print(f"no entry in {' '.join(a.dirs)}", file=sys.stderr)
    results = 0
    bad = 0
    lines = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=a.jobs) as pool:
        for entry, result in pool.map(lambda e: run(e, ozen, a.timeout), todo):
            if result is None:
                lines.append(f"{entry}: no JSON output")
                bad += 1
                continue
            results += 1
            if validator is not None:
                errors = sorted(validator.iter_errors(result), key=lambda e: list(e.absolute_path))
                if errors:
                    bad += 1
                    path = "/".join(str(p) for p in errors[0].absolute_path)
                    lines.append(f"{entry}: {path}: {errors[0].message}")
                continue
            found = problems(result)
            bad += len(found)
            lines += [f"{entry}: {p}" for p in found]
    for line in lines:
        print(line, file=sys.stderr)
    if validator is not None:
        print(f"schema: {results} results, {bad} invalid")
    else:
        print(f"ir-invariant: {results} results, {bad} problems")
    return 1 if bad or not todo else 0


if __name__ == "__main__":
    sys.exit(main())
