#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0
import argparse
import concurrent.futures
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cli_flags  # noqa: E402

REGISTRY = cli_flags.read()
TEXT_DIAG = re.compile(r"^(error|warning|info) ([A-Z]{3}[0-9]{3}) \S+ \S*?:(\d+):(\d+)-(\d+):(\d+)(?:[ :]|$)")
TEXT_RESULT = re.compile(r"^result (\S+) ")
OUTPUT_FLAGS = {"--format", "--emit"}


def emit_kinds(path):
    with open(path, encoding="utf-8") as f:
        return re.findall(r"^\s*OZNI_EMIT\(\s*(\w+)\s*,", f.read(), re.M)


def contexts(dirs):
    out = []
    for top in dirs:
        for base, _dirs, names in os.walk(top):
            for n in sorted(names):
                if not n.endswith(".ozen"):
                    continue
                path = os.path.join(base, n)
                with open(path, encoding="utf-8", errors="replace") as f:
                    for line in f:
                        m = re.match(r"^// args: check(?: (.*))?$", line.rstrip("\n"))
                        if not m:
                            continue
                        words, keep, i = shlex.split(m.group(1) or ""), [], 0
                        while i < len(words):
                            if words[i] in OUTPUT_FLAGS:
                                i += 2
                                continue
                            keep.append(words[i])
                            i += 1
                        out.append((path, keep))
    return out


def verdict_text(text):
    diags, status = [], None
    for line in text.split("\n"):
        m = TEXT_DIAG.match(line)
        if m:
            diags.append((m.group(2), m.group(1), *map(int, m.groups()[2:])))
        m = TEXT_RESULT.match(line)
        if m:
            status = m.group(1)
    return status, sorted(diags, key=str)


def verdict_json(doc):
    diags = []
    for d in doc.get("diagnostics") or []:
        sp = d.get("span") or {}
        st, en = sp.get("start") or {}, sp.get("end") or {}
        diags.append((d.get("code"), d.get("severity"), st.get("line"), st.get("column"), en.get("line"), en.get("column")))
    return (doc.get("outcome") or {}).get("status"), sorted(diags, key=str)


SARIF_LEVEL = {"error": "error", "warning": "warning", "note": "info"}


def verdict_sarif(doc):
    diags = []
    for run in doc.get("runs") or []:
        for r in run.get("results") or []:
            reg = (((r.get("locations") or [{}])[0].get("physicalLocation") or {}).get("region") or {})
            diags.append((r.get("ruleId"), SARIF_LEVEL.get(r.get("level"), r.get("level")), reg.get("startLine"),
                          reg.get("startColumn"), reg.get("endLine"), reg.get("endColumn")))
    status = "error" if any(d[1] == "error" for d in diags) else None
    return status, sorted(diags, key=str)


def without_entry(args):
    out, i = [], 0
    while i < len(args):
        if args[i] == "--entry":
            i += 2
            continue
        out.append(args[i])
        i += 1
    return out


def run(ozen, cwd, argv, timeout):
    p = subprocess.run([ozen, *cli_flags.kept_argv(REGISTRY, argv)], cwd=cwd, capture_output=True, text=True, timeout=timeout)
    return p.returncode, p.stdout


def one(ozen, kinds, path, args, timeout):
    cwd, name = os.path.dirname(path) or ".", os.path.basename(path)
    findings, runs = [], 0
    sets = [[]] + [[k] for k in kinds] + [[",".join(kinds)]]
    seen = {}
    for fmt in ("text", "json", "sarif"):
        for emit in sets if fmt == "json" else [[]]:
            argv = ["check", *args, "--format", fmt] + (["--emit", emit[0]] if emit else []) + [name]
            code, out = run(ozen, cwd, argv, timeout)
            runs += 1
            try:
                if fmt == "text":
                    status, diags = verdict_text(out)
                elif fmt == "json":
                    status, diags = verdict_json(json.loads(out))
                else:
                    status, diags = verdict_sarif(json.loads(out))
            except ValueError:
                findings.append(f"{path} {' '.join(argv)}: output is not {fmt}")
                continue
            key = (code, diags) if fmt == "sarif" else (code, status, diags)
            ref = seen.setdefault(fmt, key)
            if key != ref:
                findings.append(f"{path} {' '.join(argv)}: differs from the run with no --emit")
            if fmt == "json":
                seen.setdefault("all", (code, diags))
                if (code, diags) != seen["all"]:
                    findings.append(f"{path} {' '.join(argv)}: differs from the json run with no --emit")
    text_key, json_key = seen.get("text"), seen.get("json")
    if text_key and json_key and (text_key[0], text_key[2]) != (json_key[0], json_key[2]):
        findings.append(f"{path} check {' '.join(args)}: text and json differ")
    sarif_key = seen.get("sarif")
    if sarif_key and json_key and sarif_key != (json_key[0], json_key[2]):
        findings.append(f"{path} check {' '.join(args)}: sarif and json differ")
    work = tempfile.mkdtemp(prefix="emit-same-")
    try:
        shutil.copy(path, os.path.join(work, name))
        run(ozen, work, ["build", *args, name], timeout)
        runs += 1
        for base, _d, names in os.walk(os.path.join(work, "out")):
            if "diagnostics.json" not in names:
                continue
            with open(os.path.join(base, "diagnostics.json"), encoding="utf-8") as f:
                built = json.load(f)
            entry = built.get("entry")
            if not entry:
                continue
            code, out = run(ozen, cwd, ["check", *without_entry(args), "--format", "json", "--entry", entry, name],
                            timeout)
            runs += 1
            try:
                want = verdict_json(json.loads(out))
            except ValueError:
                findings.append(f"{path} check --entry {entry}: output is not json")
                continue
            if verdict_json(built) != want:
                findings.append(f"{path} build {' '.join(args)}: entry {entry} differs from check --entry {entry}")
    finally:
        shutil.rmtree(work, ignore_errors=True)
    return runs, findings


def main():
    ap = argparse.ArgumentParser(description="Check that every ask of check, and build, gives the same verdict.")
    ap.add_argument("--emit-def", default="core/src/emit.def")
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 4)
    ap.add_argument("--timeout", type=float, default=60)
    ap.add_argument("--known", default="", help="comma list of the emit kinds this check knows; empty: all of emit.def")
    ap.add_argument("ozen")
    ap.add_argument("dirs", nargs="+")
    a = ap.parse_args()
    kinds = emit_kinds(a.emit_def)
    findings = []
    if a.known:
        unknown = [k for k in kinds if k not in a.known.split(",")]
        findings += [f"emit kind {k} of {a.emit_def} is not run" for k in unknown]
    ozen = os.path.abspath(a.ozen)
    ctx = contexts(a.dirs)
    runs = 0
    with concurrent.futures.ThreadPoolExecutor(max(1, a.jobs)) as ex:
        for n, f in ex.map(lambda c: one(ozen, kinds, c[0], c[1], a.timeout), ctx):
            runs += n
            findings += f
    for f in findings:
        print(f)
    print(f"emit-same: {len(ctx)} contexts, {runs} runs, {len(findings)} differ")
    return 0 if ctx and runs and kinds and not findings else 1


if __name__ == "__main__":
    sys.exit(main())
