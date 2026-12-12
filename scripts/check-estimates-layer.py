#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

import argparse
import concurrent.futures
import importlib.util
import json
import math
import os
import re
import shutil
import subprocess
import sys
import tempfile
from fractions import Fraction

HERE = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location("format_same", os.path.join(HERE, "check-format-same.py"))
fs = importlib.util.module_from_spec(spec)
spec.loader.exec_module(fs)

DIAG = re.compile(r"^(error|warning|info) (\S+) (\S+) (\S+:\d+:\d+-\d+:\d+)(?: args=(\[.*?\]))?(?: |:)")
RESULT = re.compile(r"^result (ok|error) errors=\d+ warnings=\d+ infos=\d+$")
ESTIMATES = re.compile(r"^estimates version=\S* sources=\S*$")
UNKNOWN_CODE = "SCH012"
UNKNOWN = re.compile(rf"^warning {UNKNOWN_CODE} durationUnknown ")
SCHEDULE = set()
TIME_CODES = set()
CODE_ROW = re.compile(r"^OZNI_DIAG\(\s*([A-Z]{3}[0-9]{3})\s*,\s*([A-Z]{3})\s*,\s*(\w+)\s*,", re.M)
NAMED = re.compile(r"\bOZNI_D_([A-Z]{3})_(\w+)")
WORD = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")
ANNOTATION = re.compile(r"@[A-Za-z_][A-Za-z0-9_]*")
SPAN = re.compile(r"^(.*):(\d+):(\d+)-\d+:\d+$")
AT_FIELD = re.compile(r"\bat:\s*[0-9.]+(?:\.\.[0-9.]+)?\s*(?:mm|cm)\b")
TIME_VALUE = re.compile(r"(?<![\w.])([0-9]+(?:\.[0-9]+)?)(?:\.\.([0-9]+(?:\.[0-9]+)?))?(\s*)(min|s|h)\b")
TIME = re.compile(r"^(?:\?|[0-9./]+(?:\.\.[0-9./]+)? s)$")
CUT = re.compile(r" op cut %\d+ style=(\w+) size=([0-9./]+) (mm|cm) ")
NOMINAL = re.compile(r"property nominalCutSize = \{([^}]*)\}")
SIZE = re.compile(r"(\w+): *([0-9.]+) *(mm|cm)")


LAYERS = {}


def read_layers(path):
    try:
        text = open(path, encoding="utf-8").read()
    except OSError as e:
        sys.exit(f"check-estimates-layer: cannot read {path}: {e.strerror}")
    for m in re.finditer(r"^\s*OZNI_DIAG_LAYER\(\s*([A-Z]{3})\s*,\s*([A-Z]+)\s*\)", text, re.M):
        LAYERS[m.group(1)] = m.group(2)
    for m in re.finditer(r"^\s*OZNI_DIAG_CODE_LAYER\(\s*([A-Z]{3}[0-9]{3})\s*,\s*([A-Z]+)\s*\)", text, re.M):
        LAYERS[m.group(1)] = m.group(2)
    if "ANALYSIS" not in LAYERS.values():
        sys.exit(f"check-estimates-layer: no diagnostic of the analysis layer in {path}")


def read_text(path):
    try:
        with open(path, encoding="utf-8") as f:
            return f.read()
    except OSError as e:
        sys.exit(f"check-estimates-layer: cannot read {path}: {e.strerror}")


# Goldens may hold bytes that are not UTF-8; latin-1 maps each byte to one character and back, so a blanked
# copy keeps every byte and every column outside the sections.
def read_bytes(path):
    with open(path, encoding="latin-1") as f:
        return f.read()


def schedule_codes(layer_list, codes):
    root = os.path.dirname(os.path.dirname(os.path.abspath(layer_list)))
    rows = {(cat, name): code for code, cat, name in CODE_ROW.findall(read_text(codes))}
    found = set()
    for line in read_text(layer_list).splitlines():
        parts = line.split("\t")
        if line.startswith("#") or len(parts) != 2 or parts[1] != "schedule" or parts[0].startswith("gen:"):
            continue
        for cat, name in NAMED.findall(read_text(os.path.join(root, parts[0]))):
            code = rows.get((cat, name))
            if code and cat in ("SCH", "MAC") and code != UNKNOWN_CODE:
                found.add(code)
    if not found:
        sys.exit("check-estimates-layer: no schedule codes in the files of the schedule layer")
    return found


def own(code):
    return LAYERS.get(code, LAYERS.get(code[:3])) == "ANALYSIS"


def without_estimates(argv):
    out, k = [], 0
    while k < len(argv):
        if argv[k] == "--estimates":
            k += 2
            continue
        out.append(argv[k])
        k += 1
    return out


def run(ozen, rundir, argv, timeout):
    try:
        proc = subprocess.run([ozen, *argv], cwd=rundir, capture_output=True, timeout=timeout)
    except subprocess.TimeoutExpired:
        return None, None
    return proc.returncode, proc.stdout.decode("utf-8", "replace") + proc.stderr.decode("utf-8", "replace")


def result_line(lines):
    counts = {"error": 0, "warning": 0, "info": 0}
    for line in lines:
        m = DIAG.match(line)
        if m:
            counts[m.group(1)] += 1
    status = "error" if counts["error"] else "ok"
    return f"result {status} errors={counts['error']} warnings={counts['warning']} infos={counts['info']}"


# ASM010 and SCH012 are time codes too, but the comparison counts them against the steps that lose their time.
def time_code(code):
    return code in TIME_CODES and code not in ("ASM010", UNKNOWN_CODE)


def untimed(text):
    return "\n".join(l for l in text.splitlines() if not (DIAG.match(l) and time_code(DIAG.match(l).group(2))))


def less(result, removed):
    m = re.match(r"^result (\S+) errors=(\d+) warnings=(\d+) infos=(\d+)$", result)
    e, w, i = (int(m.group(k)) for k in (2, 3, 4))
    e, w, i = e - removed["error"], w - removed["warning"], i - removed["info"]
    return f"result {'error' if e else 'ok'} errors={e} warnings={w} infos={i}"


def expected_off(text, hidden):
    lines = text.splitlines()
    estimated = [DIAG.match(l) for l in lines if DIAG.match(l) and DIAG.match(l).group(2) == "ASM010"]
    out = []
    for line in lines:
        m = DIAG.match(line)
        if ESTIMATES.match(line) or (m and own(m.group(2))):
            continue
        if m and (estimated or hidden) and m.group(2) in SCHEDULE:
            continue
        if RESULT.match(line):
            continue
        out.append(line)
    for m in estimated:
        action = json.loads(m.group(5))[0] if m.group(5) else "?"
        out.append(f"warning SCH012 durationUnknown {m.group(4)} args={json.dumps([action])}: duration unknown")
    return out, len(estimated)


def counted(lines):
    found = {}
    for line in lines:
        if DIAG.match(line):
            found[line] = found.get(line, 0) + 1
    return found


def ir_lines(text):
    return [l for l in text.splitlines() if l.startswith("ir ") or l.startswith("  ")]


def time_parts(line):
    open_at = line.rfind(" [")
    if open_at < 0 or not line.endswith("]"):
        return None, []
    return open_at, line[open_at + 2:-1].split("; ")


def masked(line):
    open_at, parts = time_parts(line)
    if open_at is None:
        return line
    return line[:open_at + 2] + "; ".join("*" if TIME.match(p) else p for p in parts) + "]"


def unknown_time(line):
    return "?" in time_parts(line)[1]


def until_without_time(line):
    return " op " in line and " until=" in line and " time=" not in line


def time_losses(label, ozen, rundir, base, timeout):
    _, ir_on = run(ozen, rundir, ["debug", "ir", *base[1:], "--estimates", "on"], timeout)
    _, ir_off = run(ozen, rundir, ["debug", "ir", *base[1:], "--estimates", "off"], timeout)
    if ir_on is None or ir_off is None:
        return None, f"{label}: debug ir timed out"
    a, b = ir_lines(ir_on), ir_lines(ir_off)
    if len(a) != len(b):
        return None, f"{label}: debug ir has {len(a)} lines with the estimates on and {len(b)} off"
    times = 0
    for x, y in zip(a, b):
        if x != y and masked(x) == masked(y) and unknown_time(y) and not unknown_time(x):
            times += 1
        elif x != y:
            return None, f"{label}: debug ir differs: {y}"
    return times, None


def compare_layer(job, ozen, timeout):
    label, rundir, argv = job
    base = without_estimates(argv)
    on_status, on = run(ozen, rundir, [*base, "--estimates", "on"], timeout)
    off_status, off = run(ozen, rundir, [*base, "--estimates", "off"], timeout)
    if on is None or off is None:
        return f"{label}: timed out"
    removed = {"error": 0, "warning": 0, "info": 0}
    for m in map(DIAG.match, off.splitlines()):
        if m and time_code(m.group(2)):
            removed[m.group(1)] += 1
    on, off = untimed(on), untimed(off)
    for line in off.splitlines():
        m = DIAG.match(line)
        if (m and own(m.group(2))) or ESTIMATES.match(line):
            return f"{label}: reported with the estimates off: {line}"
    times, problem = time_losses(label, ozen, rundir, base, timeout)
    if problem:
        return problem
    visible = sum(1 for m in map(DIAG.match, on.splitlines()) if m and m.group(2) == "ASM010")
    lost = f"{label}: {times} steps lose their time with the estimates off, and {visible} ASM010 are reported on"
    if times < visible:
        return lost
    budget = times - visible
    want, _ = expected_off(on, budget)
    got = off.splitlines()
    want_diags, got_diags = counted(want), counted(got)
    for line in sorted(set(want_diags) | set(got_diags)):
        more = got_diags.get(line, 0) - want_diags.get(line, 0)
        if more > 0 and UNKNOWN.match(line):
            take = min(more, budget)
            want += [line] * take
            budget -= take
            more -= take
        if more > 0:
            return f"{label}: only with the estimates off: {line}"
        if more < 0:
            return f"{label}: missing with the estimates off: {line}"
    if budget:
        return lost
    if [l for l in want if not DIAG.match(l)] != [l for l in got if not DIAG.match(l) and not RESULT.match(l)]:
        return f"{label}: the lines other than diagnostics differ"
    results = [l for l in got if RESULT.match(l)]
    if results and less(results[-1], removed) != result_line(want):
        return f"{label}: the result line with the estimates off is not {result_line(want)}"
    if errors(on) != errors(off):
        return f"{label}: {errors(on)} errors with the estimates on and {errors(off)} off"
    want_status = (1 if result_line(want).startswith("result error") else 0) if on_status in (0, 1) else on_status
    if off_status != want_status:
        return f"{label}: exits {off_status} with the estimates off, not {want_status}"
    return schedule_differs(label, ozen, rundir, base, timeout)


def errors(text):
    return sum(1 for m in map(DIAG.match, text.splitlines()) if m and m.group(1) == "error" and not own(m.group(2)))


def schedule_differs(label, ozen, rundir, base, timeout):
    on_status, on = run(ozen, rundir, ["debug", "schedule", *base[1:], "--estimates", "on"], timeout)
    off_status, off = run(ozen, rundir, ["debug", "schedule", *base[1:], "--estimates", "off"], timeout)
    if on is None or off is None:
        return f"{label}: debug schedule timed out"
    if errors(on) != errors(off):
        return f"{label}: debug schedule has {errors(on)} errors with the estimates on and {errors(off)} off"
    denied = any(m and m.group(1) == "error" and own(m.group(2)) for m in map(DIAG.match, on.splitlines()))
    if not denied and on_status != off_status:
        return f"{label}: debug schedule exits {on_status} with the estimates on and {off_status} off"
    return None


def changed_paths(since):
    try:
        root = subprocess.run(["git", "rev-parse", "--show-toplevel"], capture_output=True,
                              text=True, check=True).stdout.strip()
        names = subprocess.run(["git", "diff", "--name-only", since, "--", "."], cwd=root, capture_output=True,
                               text=True, check=True).stdout.split()
        added = subprocess.run(["git", "ls-files", "--others", "--exclude-standard"], cwd=root,
                               capture_output=True, text=True, check=True).stdout.split()
    except (subprocess.CalledProcessError, FileNotFoundError):
        print(f"estimates-layer: git diff --name-only {since} failed")
        sys.exit(2)
    return {os.path.join(root, n) for n in names + added}


def job_paths(job):
    label, rundir, argv = job
    if label.startswith("samples/") or os.path.isdir(label.split(" ")[0]):
        return os.path.abspath(rundir), True
    return os.path.abspath(label), False


def compare_base(job, ozen, timeout, base_dir, changed):
    label, rundir, argv = job
    key = label.replace("/", "%").replace(" ", "@") + ".ir"
    path, folder = job_paths(job)
    touched = any(p == path or (folder and p.startswith(path + os.sep)) for p in changed)
    record = os.path.join(base_dir, key)
    if touched or not os.path.isfile(record):
        return "changed", None
    _, now = run(ozen, rundir, ["debug", "ir", *without_estimates(argv[1:]), "--estimates", "on"], timeout)
    if now is None:
        return "differ", f"{label}: timed out"
    with open(record, encoding="utf-8") as f:
        text = f.read()
    then, now = ir_lines(text), ir_lines(now)
    untimed = sum(1 for m in map(DIAG.match, text.splitlines()) if m and m.group(2) == "TYP022")
    if len(then) != len(now):
        return "differ", f"{label}: {len(now)} IR lines, {len(then)} in the record"
    for x, y in zip(then, now):
        if x == y or (until_without_time(x) and masked(x) == masked(y)):
            continue
        if untimed and masked(x) == masked(y) and "0 s" in time_parts(x)[1] and unknown_time(y):
            untimed -= 1
            continue
        return "differ", f"{label}: {y}"
    return "same", None


def input_touched(job, changed):
    path, folder = job_paths(job)
    return any(p == path or (folder and p.startswith(path + os.sep)
                             and (p.endswith(".ozen") or os.path.basename(p) == "args")) for p in changed)


def millimetres(value, unit):
    return Fraction(value) * (10 if unit == "cm" else 1)


def nominal_sizes(package):
    sizes = {}
    for name in sorted(os.listdir(package)):
        if not name.endswith(".ozen"):
            continue
        with open(os.path.join(package, name), encoding="utf-8") as f:
            for m in NOMINAL.finditer(f.read()):
                sizes.update({k: millimetres(v, u) for k, v, u in SIZE.findall(m.group(1))})
    return sizes


def whole_seconds(text):
    lo, _, hi = text.removesuffix(" s").partition("..")
    lo, hi = math.floor(Fraction(lo)), math.ceil(Fraction(hi or lo))
    return f"{lo} s" if lo == hi else f"{lo}..{hi} s"


def until_rows(path):
    rows = []
    with open(path, encoding="utf-8") as f:
        for line in f:
            if line.strip() and not line.startswith("#"):
                rows.append(tuple(line.rstrip("\n").split("\t")))
    return rows


def compare_until(row, job, ozen, timeout, changed, nominal):
    label, span, then, mode = row
    if job is None:
        return "differ", f"{label}: no such input"
    if input_touched(job, changed):
        return "changed", None
    _, rundir, argv = job
    _, out = run(ozen, rundir, [*without_estimates(argv), "--estimates", "on"], timeout)
    if out is None:
        return "differ", f"{label}: timed out"
    here = [m for m in map(DIAG.match, out.splitlines()) if m and m.group(4) == span]
    estimated = [m for m in here if m.group(2) == "ASM010"]
    if mode == "record":
        if estimated or not any(m.group(2) == "SCH012" for m in here):
            return "differ", f"{label}: {span}: no SCH012, or an ASM010, with the record checks"
        return "record", None
    if len(estimated) != 1:
        return "differ", f"{label}: {span}: {len(estimated)} ASM010"
    got, want = json.loads(estimated[0].group(5))[1], whole_seconds(then)
    if got == want:
        return "same", None
    _, ir = run(ozen, rundir, ["debug", "ir", *without_estimates(argv[1:]), "--estimates", "on"], timeout)
    for m in (CUT.search(l) for l in ir_lines(ir or "")):
        if m and m.group(1) in nominal and nominal[m.group(1)] != millimetres(m.group(2), m.group(3)):
            return "written", None
    return "differ", f"{label}: {span}: {got}, {want} in the record"


def skip_quoted(text, i):
    if text.startswith('"""', i):
        end = text.find('"""', i + 3)
        return len(text) if end < 0 else end + 3
    i += 1
    while i < len(text) and text[i] not in '"\n':
        i += 2 if text[i] == "\\" else 1
    return i + 1


def skip_comment(text, i):
    if text.startswith("//", i):
        end = text.find("\n", i)
        return len(text) if end < 0 else end
    if text.startswith("/*", i):
        end = text.find("*/", i + 2)
        return len(text) if end < 0 else end + 2
    return None


def closing(text, i):
    depth = 0
    while i < len(text):
        after = skip_comment(text, i)
        if after is not None:
            i = after
            continue
        if text[i] == '"':
            i = skip_quoted(text, i)
            continue
        depth += {"{": 1, "}": -1}.get(text[i], 0)
        i += 1
        if depth == 0:
            return i
    return len(text)


def sections(text):
    found, i, depth = [], 0, 0
    while i < len(text):
        after = skip_comment(text, i)
        if after is not None:
            i = after
        elif text[i] == '"':
            i = skip_quoted(text, i)
        elif WORD.match(text, i):
            m = WORD.match(text, i)
            j = m.end()
            while j < len(text) and text[j] in " \t\r\n":
                j += 1
            if m.group() == "estimates" and depth > 0 and j < len(text) and text[j] == "{":
                end = closing(text, j)
                found.append((i, end))
                i = end
            else:
                i = m.end()
        else:
            depth += {"{": 1, "}": -1}.get(text[i], 0)
            i += 1
    return found


def top_blocks(text):
    found, i, start = [], 0, 0
    while i < len(text):
        after = skip_comment(text, i)
        if after is not None:
            i = after
        elif text[i] == '"':
            i = skip_quoted(text, i)
        elif text[i] == "{":
            start = text.rfind("\n", 0, i) + 1
            end = closing(text, i)
            if end < len(text) and text[end] == "\n":
                end += 1
            found.append((start, end))
            i = end
        else:
            i += 1
    return found


def blanked(text, spans):
    out = list(text)
    for a, b in spans:
        for k in range(a, b):
            if out[k] != "\n":
                out[k] = " "
    return "".join(out)


def position(text, index):
    line = text.count("\n", 0, index) + 1
    return line, index - (text.rfind("\n", 0, index) + 1) + 1


def annotations(text, a, b):
    found, i = [], a
    while True:
        m = ANNOTATION.search(text, i, b)
        if not m:
            return found
        end = m.end()
        if end < b and text[end] == "(":
            end = min(closing_paren(text, end), b)
        found.append((m.start(), end))
        i = end


def closing_paren(text, i):
    depth = 0
    while i < len(text):
        depth += {"(": 1, ")": -1}.get(text[i], 0)
        i += 1
        if depth == 0:
            return i
    return i


def number(x):
    return str(x.numerator) if x.denominator == 1 else format(float(x), "g")


def scaled_time(m):
    lo = Fraction(m.group(1))
    hi = Fraction(m.group(2)) if m.group(2) else lo
    return f"{number(lo * 7)}..{number(hi * 9)}{m.group(3)}{m.group(4)}"


def make_variants(package, out):
    names = sorted(n for n in os.listdir(package) if n.endswith(".ozen")) if os.path.isdir(package) else []
    texts = {n: read_text(os.path.join(package, n)) for n in names}
    found = {n: sections(t) for n, t in texts.items()}
    if not any(found.values()):
        sys.exit(f"check-estimates-layer: no estimates section in {package}")
    broken_done = False
    made = {"empty": {}, "scaled": {}, "broken": {}, "no-nominal": {}, "typo-key": {}}
    for n in names:
        text, spans = texts[n], found[n]
        made["no-nominal"][n] = re.sub(r"^property nominalCutSize = \{[^}]*\}[^\n]*\n?", "", text, flags=re.M)
        made["typo-key"][n] = NOMINAL.sub(lambda m: m.group(0).replace(
            m.group(1), re.sub(r"(\w+):", r"\1Typo:", m.group(1), count=1), 1), text)
        drop = [blk for blk in top_blocks(text) if any(blk[0] <= a < blk[1] for a, _ in spans)]
        empty, last = "", 0
        for a, b in drop:
            empty += text[last:a]
            last = b
        made["empty"][n] = empty + text[last:]
        scaled, broken, last = "", "", 0
        for a, b in spans:
            inner = AT_FIELD.sub("at: 2 mm", text[a:b])
            scaled += text[last:a] + TIME_VALUE.sub(scaled_time, inner)
            piece = text[a:b]
            if not broken_done and AT_FIELD.search(piece):
                piece = AT_FIELD.sub("at: 0 mm", piece, count=1)
                broken_done = True
            broken += text[last:a] + piece
            last = b
        made["scaled"][n] = scaled + text[last:]
        made["broken"][n] = broken + text[last:]
    if not broken_done:
        sys.exit(f"check-estimates-layer: no at field in {package}")
    for kind, files in made.items():
        os.makedirs(os.path.join(out, kind), exist_ok=True)
        for n, text in files.items():
            with open(os.path.join(out, kind, n), "w", encoding="utf-8") as f:
                f.write(text)
    print(f"variants: {len(names)} files in {out}: empty, scaled, broken, no-nominal, typo-key")
    return 0


def json_argv(base):
    out, k = ["check", "--format", "json", "--emit", "ir"], 1
    while k < len(base):
        if base[k] in ("--format", "--emit") and k + 1 < len(base):
            k += 2
            continue
        out.append(base[k])
        k += 1
    return out


def core_lines(text, other_estimated):
    kept = []
    for line in text.splitlines():
        m = DIAG.match(line)
        if not m or own(m.group(2)) or m.group(2) in SCHEDULE or time_code(m.group(2)):
            continue
        if m.group(2) == UNKNOWN_CODE and m.group(4) in other_estimated:
            continue
        kept.append(line)
    return kept


def estimated_spans(text):
    return {m.group(4) for m in map(DIAG.match, text.splitlines()) if m and m.group(2) == "ASM010"}


def lost_times(first, second):
    def nodes(text):
        try:
            return [n for r in json.loads(text).get("ir") or [] for n in r.get("nodes", [])]
        except (ValueError, AttributeError):
            return []
    a, b = nodes(first), nodes(second)
    return sum(1 for x, y in zip(a, b) if not x.get("timeUnknown") and y.get("timeUnknown"))


def diag_difference(first, second, name, irs):
    budget = [lost_times(*irs[::-1]), lost_times(*irs)]
    for k, (one, other) in enumerate(((first, second), (second, first))):
        spans = estimated_spans(other)
        budget[k] -= sum(1 for m in map(DIAG.match, one.splitlines()) if m and m.group(2) == UNKNOWN_CODE
                         and m.group(4) in spans)
    a = counted(core_lines(first, estimated_spans(second)))
    b = counted(core_lines(second, estimated_spans(first)))
    for line in sorted(set(a) | set(b)):
        more = b.get(line, 0) - a.get(line, 0)
        side = 1 if more > 0 else 0
        if more and UNKNOWN.match(line):
            take = min(abs(more), max(budget[side], 0))
            budget[side] -= take
            more -= take if more > 0 else -take
        if more > 0:
            return f"only with {name}: {line}"
        if more < 0:
            return f"only with the program: {line}"
    return None


def masked_ir(value):
    if isinstance(value, dict):
        return {k: "*" if k == "time" else masked_ir(v) for k, v in value.items() if k != "timeUnknown"}
    if isinstance(value, list):
        return [masked_ir(v) for v in value]
    return value


def ir_of(text):
    try:
        return masked_ir(json.loads(text).get("ir"))
    except (ValueError, AttributeError):
        return text


def ir_difference(first, second):
    a, b = ir_of(first), ir_of(second)
    if a == b:
        return None
    if isinstance(a, list) and isinstance(b, list):
        for x, y in zip(a, b):
            if x != y:
                return f"the JSON IR differs: {json.dumps(x)[:300]} / {json.dumps(y)[:300]}"
    return f"the JSON IR differs: {str(a)[:300]} / {str(b)[:300]}"


def compare_variant(job, ozen, other, timeout):
    label, rundir, argv = job
    base = without_estimates(argv)
    outs = [run(p, rundir, [*base, "--estimates", "on"], timeout)[1] for p in (ozen, other)]
    irs = [run(p, rundir, [*json_argv(base), "--estimates", "on"], timeout)[1] for p in (ozen, other)]
    if None in outs or None in irs:
        return f"{label}: timed out"
    problem = diag_difference(*outs, "the variant", irs) or ir_difference(*irs)
    return f"{label}: {problem}" if problem else None


def ozen_files(rundir):
    found = []
    for top, _, files in os.walk(rundir):
        found += [os.path.relpath(os.path.join(top, f), rundir) for f in files if f.endswith(".ozen")]
    return sorted(found)


def blocked(out, texts, spans):
    for m in map(DIAG.match, out.splitlines()):
        where = SPAN.match(m.group(4)) if m else None
        if not where or where.group(1) not in spans:
            continue
        text = texts[where.group(1)]
        line, col = int(where.group(2)), int(where.group(3))
        for a, b in spans[where.group(1)]:
            if not (position(text, a) <= (line, col) < position(text, b)):
                continue
            if m.group(2).startswith("SYN"):
                return True
            if any(position(text, x) <= (line, col) < position(text, y) for x, y in annotations(text, a, b)):
                return True
    return False


def compare_blank(job, ozen, timeout):
    label, rundir, argv = job
    texts = {f: read_bytes(os.path.join(rundir, f)) for f in ozen_files(rundir)}
    spans = {f: s for f, s in ((f, sections(t)) for f, t in texts.items()) if s}
    if not spans:
        return "same", None
    base = without_estimates(argv)
    _, out = run(ozen, rundir, [*base, "--estimates", "on"], timeout)
    if out is None:
        return "differ", f"{label}: timed out"
    if blocked(out, texts, spans):
        return "skipped", None
    _, ir = run(ozen, rundir, [*json_argv(base), "--estimates", "on"], timeout)
    copy = tempfile.mkdtemp(prefix="blank-")
    try:
        there = os.path.join(copy, "in")
        shutil.copytree(rundir, there, symlinks=True)
        for f, s in spans.items():
            with open(os.path.join(there, f), "w", encoding="latin-1") as fh:
                fh.write(blanked(texts[f], s))
        _, out2 = run(ozen, there, [*base, "--estimates", "on"], timeout)
        _, ir2 = run(ozen, there, [*json_argv(base), "--estimates", "on"], timeout)
    finally:
        shutil.rmtree(copy, ignore_errors=True)
    if None in (ir, out2, ir2):
        return "differ", f"{label}: timed out"
    problem = diag_difference(out, out2, "the blanked input", (ir, ir2)) or ir_difference(ir, ir2)
    return ("differ", f"{label}: {problem}") if problem else ("same", None)


def jobs_of(dirs):
    found = []
    for top in dirs:
        for entry in fs.entries(top):
            if os.path.isdir(entry) and os.path.isfile(os.path.join(entry, "expect.yaml")):
                runs, _ = fs.sample_inputs(entry)
                found += runs
                continue
            g = fs.golden_input(entry)
            if g:
                found.append((g[0], g[1], g[2]))
    return found


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ozen")
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 4)
    ap.add_argument("--timeout", type=float, default=30)
    ap.add_argument("--ir-base")
    ap.add_argument("--until-base")
    ap.add_argument("--package", default=os.path.join(HERE, "..", "estimates"))
    ap.add_argument("--since")
    ap.add_argument("--layers", default=os.path.join(HERE, "..", "core", "src", "diag_layers.def"))
    ap.add_argument("--layer-list", default=os.path.join(HERE, "layers.txt"))
    ap.add_argument("--codes", default=os.path.join(HERE, "..", "core", "src", "diag_codes.def"))
    ap.add_argument("--time-codes", default=os.path.join(HERE, "time-codes.txt"))
    ap.add_argument("--variant", help="NAME=OZEN: compare the program with a program built with other estimates data")
    ap.add_argument("--blank-input", action="store_true", help="compare each input with its estimates sections blanked")
    ap.add_argument("--make-variants", metavar="DIR", help="write the packages empty, scaled and broken into DIR")
    ap.add_argument("dirs", nargs="*")
    a = ap.parse_args()
    if a.make_variants:
        return make_variants(a.package, a.make_variants)
    if not a.dirs or not a.ozen:
        ap.error("--ozen and at least one folder are wanted")
    read_layers(a.layers)
    TIME_CODES.update(l.split("#")[0].strip() for l in read_text(a.time_codes).splitlines() if l.split("#")[0].strip())
    if (a.ir_base or a.until_base) and not a.since:
        ap.error("--ir-base and --until-base want --since")
    ozen = os.path.abspath(a.ozen)
    other = None
    if a.variant:
        name, _, path = a.variant.partition("=")
        other = os.path.abspath(path)
        if not name or not os.access(other, os.X_OK) or os.path.isdir(other):
            print(f"check-estimates-layer: not a program: {other}")
            return 2
    jobs = jobs_of(a.dirs)
    layer_mode = not (a.ir_base or a.until_base)
    if layer_mode:
        SCHEDULE.update(schedule_codes(a.layer_list, a.codes))
    with concurrent.futures.ThreadPoolExecutor(max_workers=a.jobs) as pool:
        if a.until_base:
            changed = changed_paths(a.since)
            nominal = nominal_sizes(a.package)
            by_label = {j[0]: j for j in jobs}
            counts = {"same": 0, "differ": 0, "written": 0, "changed": 0, "record": 0}
            rows = until_rows(a.until_base)
            for kind, problem in pool.map(
                    lambda r: compare_until(r, by_label.get(r[0]), ozen, a.timeout, changed, nominal), rows):
                counts[kind] += 1
                if problem:
                    print(problem, file=sys.stderr)
            print(f"until-same: {counts['same']} same, {counts['differ']} differ, {counts['written']} written-size, "
                  f"{counts['changed']} changed inputs, {counts['record']} record checks")
            return 0 if counts["differ"] == 0 and rows else 1
        if a.ir_base:
            changed = changed_paths(a.since)
            base_dir = os.path.abspath(a.ir_base)
            counts = {"same": 0, "differ": 0, "changed": 0}
            for kind, problem in pool.map(lambda j: compare_base(j, ozen, a.timeout, base_dir, changed), jobs):
                counts[kind] += 1
                if problem:
                    print(problem, file=sys.stderr)
            print(f"ir-base: {counts['same']} same, {counts['differ']} differ, {counts['changed']} changed inputs")
            return 0 if counts["differ"] == 0 and counts["same"] > 0 else 1
        if a.blank_input:
            counts = {"same": 0, "differ": 0, "skipped": 0}
            for kind, problem in pool.map(lambda j: compare_blank(j, ozen, a.timeout), jobs):
                counts[kind] += 1
                if problem:
                    print(problem, file=sys.stderr)
            print(f"schedule codes: {', '.join(sorted(SCHEDULE))}")
            print(f"layer: {len(jobs)} inputs, {counts['differ']} differ, {counts['skipped']} skipped")
            return 0 if counts["differ"] == 0 and jobs else 1
        if other:
            problems = [p for p in pool.map(lambda j: compare_variant(j, ozen, other, a.timeout), jobs) if p]
        else:
            problems = [p for p in pool.map(lambda j: compare_layer(j, ozen, a.timeout), jobs) if p]
    for p in problems:
        print(p, file=sys.stderr)
    print(f"schedule codes: {', '.join(sorted(SCHEDULE))}")
    print(f"layer: {len(jobs)} inputs, {len(problems)} differ")
    return 0 if not problems and jobs else 1


if __name__ == "__main__":
    sys.exit(main())
