# SPDX-License-Identifier: MIT OR Apache-2.0
"""The checks of the build area (API, standard library, vocabulary, renderers, platforms) that are more than one command.

Each subcommand ends with `NAME: N items, F failed`; its row in ci/goals.tsv passes on
`^NAME: ([1-9][0-9]*) items, 0 failed$` and picks the lines that start with `FAIL `.
"""
import difflib
import glob
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rulelib  # noqa: E402
from rulelib import read, run, tracked  # noqa: E402

OZ = "build/core-gcc-release/ozen"
FROZEN = ("spec/vocab spec/schema spec/fixtures spec/samples spec/notes tools/vocabcheck tools/fct "
          "tools/std-from-vocab data/mext-fct-2023").split()
EXPORTS = "recipe_build recipe_default_config recipe_free_string "


last_line = rulelib.last_line


def nth_int(line, k=1):
    nums = re.findall(r"[0-9]+", line)
    return int(nums[k - 1]) if len(nums) >= k else None


def counted(r, label, args, pattern, pick="-", want=None, ge=None, nth=1, **kw):
    """r.last, and then the number of the last line (the nth one) must equal want, or be at least ge."""
    out = r.last(label, args, pattern, pick, **kw)
    n = nth_int(last_line(out), nth)
    if want is not None:
        r.eq(label + ": count", want, n)
    if ge is not None:
        r.want(label + ": count >= %d" % ge, n is not None and n >= ge, n)
    return out, n


def last_of(r, label, out, pattern, pick="-", status=0):
    """Like Report.last, for text that is already in hand: the last line fully matches pattern, whose group is >= 1."""
    last = last_line(out)
    m = re.fullmatch(pattern, last)
    n = m.group(1) if m and m.re.groups >= 1 else None
    items = int(n) if n is not None and n.isdigit() else 0
    if status == 0 and items >= 1:
        r._ok("%s: %s" % (label, last), items)
        return True
    r._fail("%s: got '%s', want /%s/%s" % (label, last, pattern, "" if status == 0 else " (exit %d)" % status), items)
    nonempty = [l for l in out.split("\n") if l.strip()]
    picked = [l for l in nonempty if pick != "-" and re.search(pick, l)] or nonempty
    for l in picked[:40]:
        print("      | " + l)
    return False


def lines_match(r, label, pattern, text):
    """want_re: at least one non-empty line, and every one fully matches."""
    lines = [l for l in text.split("\n") if l]
    ok = bool(lines) and all(re.search(pattern, l) for l in lines)
    return r.want(label, ok, lines[-1] if ok else "got '%s', want /%s/" % (";".join(lines), pattern))


def stdout_of(args, **kw):
    return rulelib.stdout(args, **kw)[0]


def golden_entries():
    return len([l for l in stdout_of(["scripts/golden-entries.sh", "tests/golden"]).split("\n") if l])


def write_definitions():
    """ozen debug definitions > build/definitions.json; the status and the parsed document."""
    p = subprocess.run([OZ, "debug", "definitions"], capture_output=True, text=True)
    os.makedirs("build", exist_ok=True)
    with open("build/definitions.json", "w", encoding="utf-8") as fh:
        fh.write(p.stdout)
    try:
        defs = len(json.loads(p.stdout)["definitions"])
    except (ValueError, KeyError, TypeError):
        defs = 0
    return p.returncode, defs, p.stderr


def write_types():
    """the types of an empty program (ozen check --emit types) > build/types.json; the number of kitchen fields."""
    with tempfile.TemporaryDirectory() as tmp:
        empty = os.path.join(tmp, "empty.ozen")
        open(empty, "w", encoding="utf-8").close()
        p = subprocess.run([OZ, "check", "--format", "json", "--emit", "types", empty], capture_output=True, text=True)
    try:
        types = json.loads(p.stdout)["types"]
    except (ValueError, KeyError, TypeError):
        return 0
    with open("build/types.json", "w", encoding="utf-8") as fh:
        json.dump({"types": types}, fh)
    return len(types.get("kitchen") or [])


def definitions(r):
    status, defs, err = write_definitions()
    r.want("debug definitions exits 0", status == 0, err.strip().split("\n")[-1] if err.strip() else "")
    r.ge1("definitions written to build/definitions.json", defs)


def types(r):
    r.ge1("kitchen fields written to build/types.json", write_types())


def std_check(r):
    out, status = run([OZ, "debug", "std-check"])
    r.eq("std-check", "result ok errors=0 warnings=0 infos=0", last_line(out))
    r.want("std-check exits 0", status == 0, "exit %d" % status)
    if last_line(out) != "result ok errors=0 warnings=0 infos=0":
        for l in [l for l in out.split("\n") if re.match(r"^(error|warning|info) [A-Z]{3}[0-9]{3} ", l)][:40]:
            print("      | " + l)
    _, defs, _ = write_definitions()
    r.ge1("definitions std-check examines", defs)


def std_preheat(r):
    out, status = run(["python3", "-B", "scripts/check-std-preheat.py", "--ozen", OZ])
    m = re.search(r"^oven kinds: ([0-9]+), with preheatTime: ([0-9]+)$", out, re.M)
    if not m:
        r.want("oven kinds line", False, last_line(out))
        return
    kinds, with_t = int(m.group(1)), int(m.group(2))
    r.ge1("oven kinds", kinds)
    missing = [l for l in out.split("\n") if l.startswith("no preheatTime: ")]
    if kinds - with_t > len(missing):
        missing += ["(%d oven kinds without preheatTime)" % (kinds - with_t - len(missing))]
    r.none("oven kinds without preheatTime", kinds, missing)
    r.want("check-std-preheat exits 0", status == 0, "exit %d" % status)


def sched_check(r):
    run(["scripts/collect-schedules.sh", OZ, "tests/golden", "build/results/schedules"])
    files = sorted(glob.glob("build/results/schedules/*.json"))
    if not r.ge1("schedules collected", len(files)):
        return
    r.last("schedcheck", ["python3", "-B", "tools/schedcheck/schedcheck.py"] + files,
           r"^schedcheck: ([1-9][0-9]*) schedules, 0 violations$", r"^violation: |Error")


SOURCES = (r"^sources: ([0-9]+) primary, ([0-9]+) guide, ([0-9]+) calculation, ([0-9]+) provisional, 0 missing fields, "
           r"0 quote mismatches, 0 provisional without search, 0 pdf in repo$")


def std_sources(r):
    """The sources of the standard library and of the estimates: at least one value is sourced, primary, guide, calculation or provisional."""
    definitions(r)
    for label, extra in (("sources", []), ("sources of estimates", ["--module", "estimates"])):
        out, status = run(["python3", "-B", "tools/stdcheck/sources.py"] + extra +
                          ["build/definitions.json", "stdlib/sources.ozen", "spec/sources/search-log.yaml"])
        last = last_line(out)
        m = re.fullmatch(SOURCES, last)
        if r.want(label, status == 0 and bool(m) and sum(map(int, m.groups())) >= 1,
                  last if status == 0 else "%s (exit %d)" % (last, status)):
            continue
        lines = [l for l in out.split("\n") if l.strip()]
        picked = [l for l in lines if re.search(r"^(provisional without search|missing field|quote mismatch|reason not in English|unknown kind|guide host): |^no definitions |Error", l)] or lines
        for l in picked[:40]:
            print("      | " + l)


def est_oracle(r):
    counted(r, "oracle", ["python3", "-B", "scripts/es-oracle.py", "--ozen", OZ, "estimates"],
            r"^oracle: ([1-9][0-9]*) cases, 0 differ$", r": want \[", ge=60)


def exported(cmd, skip=None):
    names = set()
    out, _ = run(cmd)
    for line in out.split("\n"):
        parts = line.split()
        if len(parts) == 3 and not (skip and re.search(skip, parts[2])):
            names.add(parts[2])
    return names


def api_exports(r):
    names = exported(["nm", "-g", "--defined-only", "build/core-gcc-release/libozen.a"], r"^ozni_")
    r.eq("exports", EXPORTS, "".join(n + " " for n in sorted(names)))


def api_header(r):
    for cc in ("gcc", "clang"):
        for std in ("c17", "c2x" if cc == "gcc" else "c23"):
            out, status = run([cc, "-std=" + std, "-pedantic-errors", "-Werror", "-fsyntax-only", "-x", "c", "core/include/ozen.h"])
            if not r.want("header %s -std=%s" % (cc, std), status == 0, "" if status == 0 else "exit %d" % status):
                for l in [l for l in out.split("\n") if l.strip()][:40]:
                    print("      | " + l)


def sample_runs():
    n = 0
    for f in glob.glob("samples/*/expect.yaml"):
        n += sum(1 for l in (read(f, "") or "").split("\n") if l.startswith("  - name:"))
    return n


def api_formats(r):
    n = golden_entries() + sample_runs()
    counted(r, "formats", ["python3", "-B", "scripts/check-format-same.py", "--ozen", OZ, "tests/golden", "samples"],
            r"^formats: ([1-9][0-9]*) inputs, 0 differ$", r"^(tests|samples)/", ge=n)


def api_ir_invariant(r):
    counted(r, "ir-invariant", ["python3", "-B", "scripts/check-ir-invariant.py", "--ozen", OZ, "--schema",
                                "schemas/result.schema.json", "tests/golden", "samples"],
            r"^ir-invariant: ([1-9][0-9]*) results, 0 problems$", r"^(tests|samples)/|^no entry ", ge=300)


def api_sarif(r):
    run(["scripts/run-golden.sh", OZ, "tests/golden", "--sarif", "build/results/sarif"])
    r.last("sarif", ["python3", "-B", "tools/jsoncheck/validate.py", "--schema", "schemas/vendor/sarif-2.1.0.json",
                     "build/results/sarif"], r"^sarif: ([1-9][0-9]*) files, 0 invalid$", r"^invalid: ")


def api_schema(r):
    run(["scripts/run-golden.sh", OZ, "tests/golden", "--json", "build/results/json"])
    r.last("json", ["python3", "-B", "tools/jsoncheck/validate.py", "schemas", "build/results/json"],
           r"^json: ([1-9][0-9]*) files, 0 invalid$", r"^invalid: ")
    r.last("schema of the goldens and samples",
           ["python3", "-B", "scripts/check-ir-invariant.py", "--validate-only", "--ozen", OZ, "--schema",
            "schemas/result.schema.json", "tests/golden", "samples"],
           r"^schema: ([1-9][0-9]*) results, 0 invalid$", r"^(tests|samples)/|^no entry ")
    counted(r, "record-origins", ["python3", "-B", "scripts/check-record-origins.py", "--ozen", OZ, "--schema",
                                  "schemas/result.schema.json", "tests/golden/record"],
            r"^record-origins: ([1-9][0-9]*) outputs, 0 problems, 0 enumeration values unseen$", r"^tests/|^unseen ", ge=20)


def api_estimates_layer(r):
    w = tempfile.mkdtemp()
    try:
        steps = [["python3", "-B", "scripts/check-estimates-layer.py", "--make-variants", w + "/v"],
                 ["scripts/build-plain.sh", "HEAD", w + "/new"]]
        steps += [["scripts/build-plain.sh", "--estimates", "%s/v/%s" % (w, v), "HEAD", "%s/%s" % (w, v)]
                  for v in ("empty", "scaled", "broken", "no-properties", "typo-key", "no-names")]
        for s in steps:
            out, status = run(s)
            if status != 0:
                r.want("variants and builds", False, "%s: exit %d: %s" % (" ".join(s[:3]), status, last_line(out)))
                return
        r.want("variants and builds", True, "%d steps" % len(steps))
        broken, _ = run([w + "/broken/ozen", "debug", "std-check"])
        r.eq("EST008 of the broken package", 1, sum(1 for l in broken.split("\n") if " EST008 " in l))
        r.eq("broken package", "result ok errors=0 warnings=1 infos=0", last_line(broken))
        typo, _ = run([w + "/typo-key/ozen", "debug", "std-check"])
        r.eq("EST003 of the typo-key package", 1, sum(1 for l in typo.split("\n") if " EST003 " in l))
        r.eq("typo-key package", "result ok errors=0 warnings=1 infos=0", last_line(typo))
        probe = "tests/golden/estimates/evaporation-uncovered.ozen"
        full, _ = run([w + "/new/ozen", "check", probe])
        r.ge1("EST015 of the package on " + probe, sum(1 for l in full.split("\n") if " EST015 " in l))
        for v in ("no-properties", "no-names"):
            out, _ = run(["%s/%s/ozen" % (w, v), "check", probe])
            r.want("no EST015 without evaporationRate, variant " + v,
                   last_line(out).startswith("result ") and " EST015 " not in out, last_line(out))
        n = sum(1 for _, _, fs in os.walk("tests/golden") for f in fs if f.endswith(".out"))
        r.ge1("golden outputs", n)
        layer = r"^layer: ([1-9][0-9]*) inputs, 0 differ$"
        blank = r"^layer: ([1-9][0-9]*) inputs, 0 differ, [0-9]+ skipped$"
        script = ["python3", "-B", "scripts/check-estimates-layer.py"]
        counted(r, "goldens", script + ["--ozen", OZ, "tests/golden"], layer, r"^tests/", want=n)
        for v in ("empty", "scaled", "no-properties", "typo-key", "no-names"):
            counted(r, "goldens, variant " + v, script + ["--ozen", w + "/new/ozen", "--variant", "%s=%s/%s/ozen" % (v, w, v),
                                                          "tests/golden"], layer, r"^tests/", want=n)
        r.last("goldens, blanked inputs", script + ["--ozen", w + "/new/ozen", "--blank-input", "tests/golden"], blank, r"^tests/")
        _, got = counted(r, "samples", script + ["--ozen", OZ, "samples"], layer, r"^samples/")
        r.want("sample runs >= samples", got is not None and got >= len(glob.glob("samples/**/expect.yaml", recursive=True)), got)
        for v in ("empty", "scaled", "no-properties", "typo-key", "no-names"):
            r.last("samples, variant " + v, script + ["--ozen", w + "/new/ozen", "--variant", "%s=%s/%s/ozen" % (v, w, v),
                                                      "samples"], layer, r"^samples/")
        r.last("samples, blanked inputs", script + ["--ozen", w + "/new/ozen", "--blank-input", "samples"], layer.replace("$", ", [0-9]+ skipped$"), r"^samples/")
    finally:
        shutil.rmtree(w, ignore_errors=True)


def plat_linux(r):
    names = exported(["nm", "-D", "--defined-only", "build/core-gcc-release/libozen.so"], r"^(_init|_fini)$")
    r.eq("dynamic symbols", EXPORTS, "".join(n + " " for n in sorted(names)))


def plat_wasm(r):
    n = golden_entries()
    r.ge1("golden entries", n)
    counted(r, "wasm golden", ["scripts/run-golden.sh", "node build/core-wasm/ozen.js", "tests/golden"],
            r"^golden: ([1-9][0-9]*) passed, 0 failed, 0 timed out$", r"^(FAIL|TIMEOUT) ", want=n)
    native = stdout_of(["scripts/digest.sh", OZ, "tests/golden", "samples"]).strip()
    wasm = stdout_of(["scripts/digest.sh", "node build/core-wasm/ozen.js", "tests/golden", "samples"]).strip()
    r.same("wasm digest", native, wasm)


def artifacts(r, goal):
    a = os.environ.get("OZEN_ARTIFACTS", "")
    if not a:
        r.want("OZEN_ARTIFACTS", False, "unset: %s runs in the platforms job of ci.yml, on the artifacts of its run" % goal)
        return None
    return a


def cat(path):
    return (read(path, "") or "").rstrip("\n")


def plat_ios(r):
    a = artifacts(r, "G-PLAT-IOS")
    if a is None:
        return
    linux = cat(a + "/digest-linux/digest.txt")
    r.ge1("linux digest", len([l for l in linux.split("\n") if l]))
    r.eq("ios digest", linux, cat(a + "/digest-ios/digest.txt"))
    listing, _ = run(["unzip", "-l", a + "/xcframework/Ozen.xcframework.zip"])
    r.eq("xcframework slices", 3, len(set(re.findall(r"(ios-arm64-simulator|ios-arm64|macos-arm64_x86_64)/", listing))))
    lines_match(r, "swift macos", r"^swift: [1-9][0-9]* inputs, 0 mismatches$", cat(a + "/swift-macos/result.txt"))


def plat_android(r):
    a = artifacts(r, "G-PLAT-ANDROID")
    if a is None:
        return
    linux = cat(a + "/digest-linux/digest.txt")
    r.ge1("linux digest", len([l for l in linux.split("\n") if l]))
    r.eq("android digest", linux, cat(a + "/digest-android/digest.txt"))
    abis = sorted(os.path.basename(os.path.dirname(p)) for p in glob.glob(a + "/android-libs/**/libozen.so", recursive=True))
    r.eq("android ABIs", "arm64-v8a armeabi-v7a x86 x86_64 ", "".join(x + " " for x in abis))


NODE_ONLY = (r"""from ['"](node:[^'"]*|fs|path|process|child_process|os)(/[^'"]*)?['"]|import\(['"](node:|fs|path|os)"""
             r"""|require\(|\bprocess\.""")


def rend_browser_safe(r):
    r.grep0("node-only references", NODE_ONLY, "renderers/lib")


def rend_vendor(r):
    files = tracked("renderers/vendor/fluent-bundle")
    r.want("fluent license", "renderers/vendor/fluent-bundle/LICENSE" in files, "%d vendored files" % len(files), of=len(files))


def rend_outputs(r):
    d = "build/rend-outputs"
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    run(["scripts/run-golden.sh", OZ, "tests/golden", "--json", d + "/json"])
    run(["python3", "-B", "tests/samples/check.py", "--ozen", OZ, "--save", d + "/json/samples", "samples"])
    r.last("render-phrases", ["node", "renderers/tools/render-all.mjs", "--langs", "ja,en", "--out", d + "/html", d + "/json"],
           r"^render-phrases: ([1-9][0-9]*) samples × 2 languages, 0 fallbacks, 0 fluent errors, 0 unresolved, 0 identifiers$",
           r"^(fallback|identifier): |Error")
    r.last("html", ["python3", "-B", "tools/htmlcheck/htmlcheck.py", d + "/html"],
           r"^html: ([1-9][0-9]*) files, 0 not well-formed; gantt: [0-9]+ charts, 0 overlaps, 0 out of bounds; "
           r"form: [0-9]+ inputs, 0 without label, 0 quantity without unit$", r"^(not well-formed|gantt): ")
    r.last("selfcontained", ["python3", "-B", "tools/htmlcheck/selfcontained.py", d + "/html"],
           r"^selfcontained: ([1-9][0-9]*) files, 0 external references$", r"^external: ")


CALL = re.compile(r"(?:^|[^.\w])test\(", re.M)


def elements(text):
    """The number of elements of the bracketed list that starts the text, or None when it does not close."""
    depth, n, last, quote, i = 0, 0, "", "", 0
    while i < len(text):
        ch = text[i]
        if quote:
            if ch == "\\":
                i += 1
            elif ch == quote:
                quote = ""
        elif ch in "'\"`":
            quote = ch
        elif ch == "/" and last in ":,([":
            quote = "/"
        elif ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth -= 1
            if depth == 0:
                return n + (last not in ",[")
        elif ch == "," and depth == 1:
            n += 1
        if not ch.isspace():
            last = ch if not quote or ch == quote else last
        i += 1
    return None


def loop_size(expr, src):
    if expr.startswith("["):
        return elements(expr)
    m = re.search(r"^const " + re.escape(expr) + r" = (\[.*?^\]);", src, re.M | re.S)
    return elements(m.group(1)) if m and re.fullmatch(r"\w+", expr) else None


def count_tests(paths):
    """The test( calls the files run, with each top-level loop counted by the size of what it loops over."""
    calls, unknown = 0, []
    for path in paths:
        src = read(path, "")
        lines = src.split("\n")
        i = 0
        while i < len(lines):
            m = re.fullmatch(r"for \(const .+ of (.+)\) \{", lines[i])
            if m:
                j = i + 1
                while j < len(lines) and lines[j] != "}":
                    j += 1
                k = len(CALL.findall("\n".join(lines[i + 1:j])))
                n = loop_size(m.group(1), src)
                if k and n is None:
                    unknown.append("%s:%d" % (path, i + 1))
                calls += k * (n or 0)
                i = j + 1
                continue
            calls += len(CALL.findall(lines[i]))
            i += 1
    return calls, unknown


def rend_tests(r):
    paths = sorted(glob.glob("renderers/test/*.test.mjs"))
    calls, unknown = count_tests(paths)
    r.ge1("test( calls", calls)
    r.none("top-level loops of unknown size", paths, unknown)
    write_definitions()
    out, _ = run(["node", "--test", "--test-reporter=tap", "renderers/test/*.test.mjs"])
    pick = lambda k: next((m.group(1) for m in [re.match(r"^# %s (.*)$" % k, l) for l in out.split("\n")] if m), "")
    summary = "tap: fail %s, skipped %s, todo %s, tests %s" % (pick("fail"), pick("skipped"), pick("todo"), pick("tests"))
    last_of(r, "renderer tests", out + "\n" + summary, r"^tap: fail 0, skipped 0, todo 0, tests ([1-9][0-9]*)$",
                 r"^\s*not ok ")
    if calls:
        r.eq("renderer test count", calls, nth_int(summary, 4))


def vocab_unit(r):
    head = (read("scripts/vocab-frozen.txt", "") or "").split("\n")[0].split()
    ran = int(head[1]) if len(head) >= 4 and head[1].isdigit() else 0
    skips = head[3] if len(head) >= 4 and head[3].isdigit() else "0"
    r.ge1("frozen tests", ran)
    out, _ = run(["python3", "-B", "-m", "unittest", "discover", "-s", "tools", "-t", ".", "-p", "test_*.py"])
    ran_now = next((m.group(1) for m in [re.match(r"^Ran ([0-9]+) tests? in .*", l) for l in out.split("\n")] if m), "")
    lines = [l for l in out.split("\n") if l]
    tail = lines[-1] if lines else ""
    sk = re.search(r"skipped=([0-9]+)", tail)
    state = "OK" if re.match(r"^OK( |$)", tail) else "FAILED"
    summary = "unittest: %s tests ran, %s skipped, %s" % (ran_now, sk.group(1) if sk else "0", state)
    last_of(r, "unittest", out + "\n" + summary, "^unittest: ([1-9][0-9]*) tests ran, %s skipped, OK$" % re.escape(skips),
            r"^(FAIL|ERROR): |^[A-Za-z]+Error: ")
    if ran:
        r.eq("unittest: tests ran", ran, nth_int(summary))


def vocab_check_line(r):
    r.ge1("vocabulary files", len(tracked("spec/vocab")))
    p = subprocess.run(["python3", "-B", "tools/vocabcheck/vocabcheck.py", "check"], capture_output=True, text=True)
    status, last = p.returncode, last_line(p.stdout)
    r.want("check", status == 0 and last.startswith("check: 0 errors, "), last)


def vocab_check(r):
    vocab_check_line(r)
    vocab_unit(r)
    files = tracked(".")
    r.none("pdf in repo", len(files), [f for f in files if f.endswith(".pdf")])


def vocab_check_fast(r):
    vocab_check_line(r)
    staged = subprocess.run(["git", "diff", "--cached", "--name-only", "--"] + FROZEN, capture_output=True, text=True).stdout
    if not staged.strip():
        r.want("unit tests", True, "run when a frozen folder is staged; none is")
        return
    miss = subprocess.run([sys.executable, "-c", "import openpyxl"], capture_output=True).returncode != 0
    if r.want("need: openpyxl", not miss, "a frozen folder is staged, so the unit tests run"):
        vocab_unit(r)


def vocab_frozen(r):
    files = tracked(FROZEN)
    r.ge1("frozen files", len(files))
    listed = subprocess.run(["git", "ls-files", "-s", "--"] + FROZEN, capture_output=True, text=True).stdout
    text = read("scripts/vocab-frozen.txt")
    if text is None:
        r.want("frozen files changed", False, "scripts/vocab-frozen.txt is missing")
        return
    want = text.split("\n", 1)[1] if "\n" in text else ""
    diff = list(difflib.unified_diff(want.split("\n"), listed.split("\n"), "vocab-frozen.txt", "git ls-files -s", lineterm="", n=0))
    r.want("frozen files changed", not diff, "none" if not diff else "%d differing lines: %s" % (len(diff), "; ".join(diff[2:5])),
           of=len(files))


COMMANDS = {
    "definitions": definitions,
    "types": types,
    "std-check": std_check,
    "std-preheat": std_preheat,
    "sched-check": sched_check,
    "std-sources": std_sources,
    "est-oracle": est_oracle,
    "api-exports": api_exports,
    "api-header": api_header,
    "api-formats": api_formats,
    "api-ir-invariant": api_ir_invariant,
    "api-sarif": api_sarif,
    "api-schema": api_schema,
    "api-estimates-layer": api_estimates_layer,
    "plat-linux": plat_linux,
    "plat-wasm": plat_wasm,
    "plat-ios": plat_ios,
    "plat-android": plat_android,
    "rend-browser-safe": rend_browser_safe,
    "rend-vendor": rend_vendor,
    "rend-outputs": rend_outputs,
    "rend-tests": rend_tests,
    "vocab-check": vocab_check,
    "vocab-check-fast": vocab_check_fast,
    "vocab-frozen": vocab_frozen,
}

if __name__ == "__main__":
    sys.exit(rulelib.main(COMMANDS))
