#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

import argparse
import concurrent.futures
import itertools
import json
import os
import re
import shlex
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cli_flags  # noqa: E402

REGISTRY = cli_flags.read()
VALUED = cli_flags.valued(REGISTRY)
CHOOSING = {"--entry", "--kitchen", "-k", "--options", "--record", "--allow", "--deny", "--warn", "-s",
            "--servings", "-c", "--cooks", "-t", "--serve-at", "--cleanup", "--prefer", "--strict", "--estimates"}
# An allocation count differs between the formats, so a failing allocation is not compared.
DROPPED = {"--format", "-o", "--output", "--fail-alloc-at"}
HEAD = re.compile(r"^(?:error|warning|info) (\S+) \S+ (\S+:\d+:\d+-\d+:\d+)")
ENTRY = re.compile(r"entry \S+ (\S+)\n")
NODE_STAND_IN = "#!/bin/sh\ncat > /dev/null\necho 'node started'\n"


def entries(top):
    found, packages = [], set()
    for base, _dirs, names in os.walk(top):
        if "expected.out" in names or "expect.yaml" in names:
            packages.add(base)
    for base, _dirs, names in os.walk(top):
        if base in packages:
            found.append(base)
        if any(base == p or base.startswith(p + os.sep) for p in packages):
            continue
        found += [os.path.join(base, n) for n in names if n.endswith(".ozen")]
    return sorted(set(found))


def golden_input(entry):
    if os.path.isdir(entry):
        if os.path.isfile(os.path.join(entry, "expect.yaml")):
            return None
        rundir, target, line = entry, [], ""
        path = os.path.join(entry, "args")
        if os.path.isfile(path):
            with open(path, encoding="utf-8", errors="replace") as f:
                line = f.readline()
    else:
        rundir, target = os.path.dirname(entry) or ".", [os.path.basename(entry)]
        with open(entry, encoding="utf-8", errors="replace") as f:
            first = f.readline()
        line = first[len("// args: "):] if first.startswith("// args: ") else ""
    words = shlex.split(line) if line else ["check"]
    own = words[0] == "check"
    flags, k = [], 1
    while k < len(words):
        word = words[k]
        valued = word in VALUED and k + 1 < len(words)
        if word.startswith("-") and (own or word in CHOOSING) and word not in DROPPED:
            flags += words[k:k + 2] if valued else [word]
        elif not word.startswith("-") and own and not target:
            flags.append(word)
        k += 2 if valued else 1
    return entry, rundir, ["check", *flags, *target]


def sample_inputs(sample):
    import yaml
    with open(os.path.join(sample, "expect.yaml"), encoding="utf-8") as f:
        expect = yaml.safe_load(f) or {}
    found, bundled = [], []
    for run in expect.get("runs", []):
        argv = ["check"]
        if run.get("kitchen"):
            argv += ["--kitchen", str(run["kitchen"])]
        if run.get("options"):
            argv += ["--options", str(run["options"])]
        if run.get("cooks") is not None:
            argv += ["--cooks", str(run["cooks"])]
        entry = run.get("entry", expect.get("entry"))
        if entry:
            argv += ["--entry", str(entry)]
            if entry not in bundled:
                bundled.append(entry)
        argv += [str(a) for a in run.get("args", [])]
        found.append((f"{sample} {run.get('name', '?')}", sample, argv))
    return found, [(f"{sample} bundle {e}", sample, str(e)) for e in bundled]


def from_text(text):
    found = []
    for line in text.splitlines():
        m = HEAD.match(line)
        if not m:
            continue
        args, rest = [], line[m.end():]
        if rest.startswith(" args=["):
            try:
                args, _ = json.JSONDecoder().raw_decode(rest[len(" args="):])
            except ValueError:
                args = ["<unreadable>"]
        found.append((m.group(1), m.group(2), args))
    return sorted(found, key=repr)


def where(path, a, b):
    return "%s:%d:%d-%d:%d" % (path, a["line"], a["column"], b["line"], b["column"])


def from_json(text):
    doc = json.loads(text)
    files = doc.get("files") or []
    found = []
    for d in doc.get("diagnostics") or []:
        span = d.get("span") or {}
        f = span.get("file")
        path = files[f] if isinstance(f, int) and 0 <= f < len(files) else "?"
        place = where(path, span["start"], span["end"]) if "start" in span else "?"
        found.append((d.get("code"), place, d.get("args") or []))
    return sorted(found, key=repr)


def from_sarif(text):
    found = []
    for r in json.loads(text)["runs"][0].get("results") or []:
        locations = r.get("locations") or []
        place = "?"
        if locations:
            p = locations[0]["physicalLocation"]
            g = p["region"]
            place = where(p["artifactLocation"]["uri"], {"line": g["startLine"], "column": g["startColumn"]},
                          {"line": g["endLine"], "column": g["endColumn"]})
        found.append((r.get("ruleId"), place, (r.get("message") or {}).get("arguments") or []))
    return sorted(found, key=repr)


def run(ozen, rundir, argv, timeout, both=False, env=None):
    try:
        proc = subprocess.run([ozen, *argv], cwd=rundir, capture_output=True, timeout=timeout, env=env)
    except subprocess.TimeoutExpired:
        return None, None
    out = proc.stdout.decode("utf-8", "replace")
    if both:
        out += proc.stderr.decode("utf-8", "replace")
    return proc.returncode, out


def first_difference(name, want, got):
    for d in got:
        if d not in want:
            return f"only in {name}: {d[0]} {d[1]} {json.dumps(d[2], ensure_ascii=False)}"
    for d in want:
        if d not in got:
            return f"missing in {name}: {d[0]} {d[1]} {json.dumps(d[2], ensure_ascii=False)}"
    return f"{name} repeats a diagnostic a different number of times"


def read_by(command, argv):
    words, flags, targets, k = cli_flags.kept(REGISTRY, command, argv[1:]), [], [], 0
    while k < len(words):
        valued = words[k] in VALUED and k + 1 < len(words)
        (flags if words[k].startswith("-") else targets).extend(words[k:k + 2] if valued else [words[k]])
        k += 2 if valued else 1
    return flags, targets


def in_format(argv, fmt):
    return cli_flags.kept_argv(REGISTRY, [*argv, "--format", fmt])


def render_lane(label, ozen, rundir, argv, timeout, env):
    flags, targets = read_by("render", argv)
    want_argv, want = ["check", *flags, *targets], None
    if "--entry" not in flags:
        want_argv = ["debug", "entry", *[w for part in read_by("debug entry", argv) for w in part]]
        want = run(ozen, rundir, want_argv, timeout)
        m = ENTRY.fullmatch(want[1]) if want[0] == 0 else None
        if m:
            want_argv, want = ["check", *flags, "--entry", m.group(1), *targets], None
    want = want or run(ozen, rundir, want_argv, timeout)
    got = run(ozen, rundir, ["render", *flags, *targets], timeout, env=env)
    if want[0] is None or got[0] is None:
        return f"{label}: timed out"
    if want[0] == 0:
        want = (0, "node started\n")
    if got == want:
        return None
    pairs = itertools.zip_longest(want[1].splitlines(), got[1].splitlines(), fillvalue="")
    n, w, g = next(((n, w, g) for n, (w, g) in enumerate(pairs, 1) if w != g), (0, "", ""))
    where = f"line {n}: {g!r} for {w!r}" if n else f"exit {got[0]} for {want[0]}"
    return f"{label}: render differs from {' '.join(want_argv)}: {where}"


def compare(job, ozen, timeout, env):
    kind, label, rundir, argv = job
    if kind == "bundle":
        status, checked = run(ozen, rundir, ["check", "--entry", argv], timeout, both=True)
        with tempfile.TemporaryDirectory() as tmp:
            bstatus, bundled = run(ozen, rundir, ["bundle", argv, "-o", os.path.join(tmp, "out.ozen")], timeout,
                                   both=True)
        if status is None or bstatus is None:
            return f"{label}: timed out"
        if (status == 0) != (bstatus == 0):
            return f"{label}: check exits {status}, bundle exits {bstatus}"
        if status != 0 and from_text(checked) != from_text(bundled):
            return f"{label}: {first_difference('bundle', from_text(checked), from_text(bundled))}"
        return None
    status, text = run(ozen, rundir, in_format(argv, "text"), timeout, both=True)
    _, as_json = run(ozen, rundir, in_format(argv, "json"), timeout)
    _, as_sarif = run(ozen, rundir, in_format(argv, "sarif"), timeout)
    if text is None or as_json is None or as_sarif is None:
        return f"{label}: timed out"
    want = from_text(text)
    for name, out, read in (("json", as_json, from_json), ("sarif", as_sarif, from_sarif)):
        try:
            got = read(out)
        except (ValueError, KeyError, IndexError, TypeError):
            return f"{label}: the {name} output is not read"
        if got != want:
            return f"{label}: {first_difference(name, want, got)}"
    return render_lane(label, ozen, rundir, argv, timeout, env) if status != 0 else None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ozen", required=True)
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 4)
    ap.add_argument("--timeout", type=float, default=20)
    ap.add_argument("dirs", nargs="+")
    a = ap.parse_args()
    ozen = os.path.abspath(a.ozen)
    jobs = []
    for top in a.dirs:
        for entry in entries(top):
            if os.path.isdir(entry) and os.path.isfile(os.path.join(entry, "expect.yaml")):
                runs, bundles = sample_inputs(entry)
                jobs += [("check", *r) for r in runs] + [("bundle", *b) for b in bundles]
                continue
            found = golden_input(entry)
            if found:
                jobs.append(("check", *found))
    with tempfile.TemporaryDirectory() as tmp:
        node, renderer = os.path.join(tmp, "node"), os.path.join(tmp, "renderer.mjs")
        with open(node, "w", encoding="utf-8") as f:
            f.write(NODE_STAND_IN)
        os.chmod(node, 0o755)
        open(renderer, "w").close()
        env = {**os.environ, "OZEN_NODE": node, "OZEN_RENDERER": renderer}
        with concurrent.futures.ThreadPoolExecutor(max_workers=a.jobs) as pool:
            problems = [p for p in pool.map(lambda j: compare(j, ozen, a.timeout, env), jobs) if p]
    for p in problems:
        print(p)
    print(f"formats: {len(jobs)} inputs, {len(problems)} differ")
    return 1 if problems or not jobs else 0


if __name__ == "__main__":
    sys.exit(main())
