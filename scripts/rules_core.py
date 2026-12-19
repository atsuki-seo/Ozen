# SPDX-License-Identifier: MIT OR Apache-2.0
import concurrent.futures
import glob
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rulelib


def ccfgs():
    return [c[0] for c in rulelib.core_configs()]


# GCC has no compile-time switch for the stack-use-after-return check, so the runtime option turns it on for
# both sanitizer builds.
os.environ["ASAN_OPTIONS"] = "detect_stack_use_after_return=1" + \
    (":" + os.environ["ASAN_OPTIONS"] if os.environ.get("ASAN_OPTIONS") else "")


stdout_of = rulelib.stdout
run_any = rulelib.run


def nonempty(text):
    return [l for l in text.split("\n") if l.strip()]


def last_count(out, pattern):
    """The one group of the last non-empty line of out when it fully matches pattern, else None."""
    lines = nonempty(out)
    m = re.fullmatch(pattern, lines[-1]) if lines else None
    return m.group(1) if m else None


def arena_access(r):
    r.grep0("arena structs outside arena.c", r"struct ozni_arena[a-z_]*\s*\{", "core", exclude=("core/src/arena.c",))
    text = rulelib.read("core/src/arena.h", "")
    r.eq("index static_assert", 1, text.count("static_assert(sizeof(ozni_index) == 4"))


def determinism(r):
    # G-CORE-GOLDEN compares every run of tests/golden with its expected output in all four configurations, so
    # those inputs are already the same in all four; the samples have no expected output.
    jobs = str(os.cpu_count() or 1)
    digests = []
    for c in ccfgs():
        for _ in range(2):
            out, st, err = stdout_of(["scripts/digest.sh", "build/%s/ozen" % c, "samples", "--jobs", jobs])
            if st != 0:
                r.want("digest of %s" % c, False, "exit %d: %s" % (st, err.strip()[:200]))
            digests += [l for l in out.split("\n") if l != ""]
    r.eq("digests", 1, len(set(digests)))


def diag_append(r):
    files = ["core/src/diag_codes.def", "core/src/diag_layers.def"]
    out, st = run_any(["git", "rev-list", "--count", "HEAD", "--"] + files)
    commits = int(out.strip()) if st == 0 and out.strip().isdigit() else 0
    log, st2 = run_any(["git", "log", "--format=", "-p", "HEAD", "--"] + files)
    deleted = [l for l in log.split("\n") if re.match(r"-[^-]", l)] if st2 == 0 else ["git log failed: " + log[:200]]
    r.none("deleted registry lines", commits, deleted)
    r.ge1("registry commits", commits)
    order_out, st3 = run_any(["git", "log", "--format=%H", "HEAD", "--", files[0]])
    shas = order_out.split() if st3 == 0 else []
    excused = {l.split()[0] for l in rulelib.lines("scripts/diag-order-exceptions.txt") if l.strip() and l[0] != "#"}
    found, used = [], set()
    for sha in shas:
        parents, _ = run_any(["git", "rev-parse", sha + "^@"])
        for parent in parents.split():
            old, new = registry_codes(parent, files[0]), registry_codes(sha, files[0])
            for cat in sorted(c for c in old if new.get(c, [])[:len(old[c])] != old[c]):
                if sha in excused:
                    used.add(sha)
                else:
                    found.append("%s %s: %s -> %s" % (sha, cat, " ".join(old[cat]), " ".join(new.get(cat, []))))
    found += ["%s is excused in scripts/diag-order-exceptions.txt but inserts no code" % x for x in sorted(excused - used)]
    r.none("codes inserted before a later code of their category, %d excused" % len(used), shas, found)


def registry_codes(rev, path):
    """The codes of each category of the registry at rev, in the order of the file."""
    text, st = run_any(["git", "show", "%s:%s" % (rev, path)])
    codes = {}
    for m in re.finditer(r"^\s*OZNI_DIAG\(([A-Z]{3}[0-9]{3}),\s*([A-Z]+),", text if st == 0 else "", re.M):
        codes.setdefault(m.group(2), []).append(m.group(1))
    return codes


DIAG_PASS = r"diag: ([1-9][0-9]*) codes, 0 duplicate codes, 0 duplicate names, 0 bad codes, 0 unlisted, 0 unused"
DIAG_FINDING = r"(bad code|unlisted|shared name|bad retired code|retired but shown|unused): "


def diag_registry(r):
    out, st, err = stdout_of(["scripts/check-diag-registry.sh"])
    got = last_count(out, r"diag: ([0-9]+) codes, .*")
    findings = [l for l in nonempty(out + "\n" + err) if re.match(DIAG_FINDING, l)]
    if st != 0 or last_count(out, DIAG_PASS) is None:
        findings.append("exit %d, last line '%s'" % (st, rulelib.last_line(out + "\n" + err)))
    r.none("findings of scripts/check-diag-registry.sh", int(got or 0), findings)
    defs = [l for l in rulelib.lines("core/src/diag_codes.def") if l.strip()]
    bad = [l for l in defs if re.match(r"OZNI_DIAG\([A-Z0-9]+, EST,", l) and not re.search(r", (WARNING|INFO)\)$", l)]
    r.none("EST codes that are errors", defs, bad)
    names = [l for l in rulelib.lines("core/tests/diag-names.txt") if not re.match(r"\s*(#|$)", l)]
    if names:
        r.eq("diag codes = names", len(names), got if got is not None else "none")
    else:
        r.want("diag codes = names", False, "no names listed")
    retired = [m.group(1) for m in (re.match(r"\s*OZNI_DIAG_RETIRED\(([A-Z0-9]+)\)", l)
                                    for l in rulelib.lines("core/src/diag_retired.def")) if m]
    named = []
    for c in retired:
        m = re.search(r"^\s*OZNI_DIAG\(%s, *([A-Z]+), *([A-Za-z0-9_]+)" % re.escape(c), "\n".join(defs), re.M)
        if m:
            symbol = "OZNI_D_%s_%s" % (m.group(1), m.group(2))
            _, found = run_any(["git", "grep", "-qw", "--", symbol, "--", "core/src/*.c", "cli/src/*.c"])
            if found == 0:
                named.append(c)
    r.none("retired codes named in the code", len(retired), named)
    live = {m.group(1) for m in (re.match(r"\s*OZNI_DIAG\(([A-Z]{3}[0-9]{3}),", l) for l in defs) if m} - set(retired)
    timed = [m.group(1) for m in (re.match(r"\s*OZNI_DIAG_TIME\(([A-Z0-9]+)\)", l)
                                  for l in rulelib.lines("core/src/diag_times.def")) if m]
    r.none("time codes that are not live codes", len(timed), [c for c in timed if c not in live])


def estimates_separate(r):
    r.grep0("model data in stdlib/", r"^\s*(?:heating \{|hardness:)|\b(?:riseTime|evaporationRate|waitLimit)\b", "stdlib")


def fuzz(r, budget="600"):
    out, st = run_any(["scripts/fuzz-core.sh", budget])
    fuzz_lines = [l for l in out.split("\n") if l.startswith("fuzz-")]
    r.want("fuzz-core status", st == 0, st)
    r.eq("fuzz targets", 5, len(fuzz_lines))
    rx = re.compile(r"fuzz-[a-z]+: [1-9][0-9]* execs in ([0-9]+) s, [1-9][0-9]* seeds, 0 crashes, 0 leaks, 0 timeouts")
    lines = nonempty(out)
    bad = [l for l in lines if not (rx.fullmatch(l) and int(rx.fullmatch(l).group(1)) >= int(budget))]
    r.want("fuzz-core", lines and not bad, lines[-1] if not bad and lines else "got '%s'" % ";".join(bad or lines),
           of=len(lines))
    artifacts = os.listdir("build/fuzz-core/artifacts") if os.path.isdir("build/fuzz-core/artifacts") else []
    r.none("fuzz artifacts", len(fuzz_lines), artifacts)


def golden(r):
    out, st = run_any(["scripts/golden-entries.sh", "tests/golden"])
    n = len(nonempty(out)) if st == 0 else 0
    r.ge1("golden entries", n)
    for c in ccfgs():
        out = r.last("golden %s" % c, ["scripts/run-golden.sh", "build/%s/ozen" % c, "tests/golden"],
                     r"golden: ([1-9][0-9]*) passed, 0 failed, 0 timed out", pick=r"^(FAIL|TIMEOUT) ")
        if n:
            r.eq("golden %s entries" % c, n, last_count(out, r"golden: ([0-9]+) passed.*") or "none")


# The headers of C23 and of POSIX. A header of ours with one of these names hides the system's in every file
# compiled with core/src as an include folder: the Android NDK's fortified <unistd.h> then lacked SSIZE_MAX.
SYSTEM_HEADERS = frozenset("""
assert.h complex.h ctype.h errno.h fenv.h float.h inttypes.h iso646.h limits.h locale.h math.h setjmp.h signal.h
stdalign.h stdarg.h stdatomic.h stdbit.h stdbool.h stdckdint.h stddef.h stdint.h stdio.h stdlib.h stdnoreturn.h
string.h tgmath.h threads.h time.h uchar.h wchar.h wctype.h
aio.h arpa/inet.h cpio.h dirent.h dlfcn.h fcntl.h fmtmsg.h fnmatch.h ftw.h glob.h grp.h iconv.h langinfo.h
libgen.h monetary.h mqueue.h ndbm.h net/if.h netdb.h netinet/in.h netinet/tcp.h nl_types.h poll.h pthread.h
pwd.h regex.h sched.h search.h semaphore.h spawn.h strings.h sys/ipc.h sys/mman.h sys/msg.h sys/resource.h
sys/select.h sys/sem.h sys/shm.h sys/socket.h sys/stat.h sys/statvfs.h sys/time.h sys/times.h sys/types.h
sys/uio.h sys/un.h sys/utsname.h sys/wait.h syslog.h tar.h termios.h unistd.h utmpx.h wordexp.h
""".split())


INTERNAL = "core" + "/src"
INCLUDE_FLAG = re.compile(r"(?:-I|-iquote|-isystem|-idirafter)\s*([^\s;),\]]+)")
CMAKE_INCLUDES = re.compile(r"\b(target_include_directories|include_directories)\(([^()]*)\)")
CMAKE_SCOPES = {"PUBLIC", "PRIVATE", "INTERFACE"}
CMAKE_KEYWORDS = CMAKE_SCOPES | {"SYSTEM", "BEFORE", "AFTER"}
INCLUDE_OWNERS = ("cli/CMakeLists.txt", "core/CMakeLists.txt", "scripts/build-configs.sh", "scripts/build-plain.sh")


def cmake_folder(item, folder):
    """The repository path of an include folder that a CMake file of folder names."""
    for var in ("${CMAKE_CURRENT_SOURCE_DIR}", "${CMAKE_CURRENT_LIST_DIR}"):
        item = item.replace(var, folder)
    for var in ("${CMAKE_SOURCE_DIR}", "${PROJECT_SOURCE_DIR}"):
        item = item.replace(var, "core")
    if not item.startswith(("/", "$")):
        item = os.path.join(folder, item)
    return os.path.normpath(item)


def cmake_calls(text):
    """The (command, words) of each include_directories and target_include_directories call."""
    text = re.sub(r"#[^\n]*", "", text)
    return [(m.group(1), [w.strip("\"'") for w in m.group(2).split()]) for m in CMAKE_INCLUDES.finditer(text)]


def function_lines(text, name):
    """The first and last line of the top-level Python function name, or None."""
    m = re.search(r"^def %s\(" % re.escape(name), text, re.M)
    if not m:
        return None
    end = re.compile(r"^\S", re.M).search(text, m.end())
    return text.count("\n", 0, m.start()) + 1, text.count("\n", 0, end.start()) if end else text.count("\n") + 1


def includes(r):
    """ozen_lib gives its users no include folder but core/include, and no tracked build file passes core/src as an
    include folder but the ones that build the core's own parts."""
    core = rulelib.read("core/CMakeLists.txt", "")
    lib = re.search(r"\badd_library\(\s*ozen_lib\b", core)
    r.want("ozen_lib in core/CMakeLists.txt", lib, "found" if lib else "none")
    if lib:
        folders, scope = [], None
        for command, words in cmake_calls(core):
            if command != "target_include_directories" or words[:1] != ["ozen_lib"]:
                continue
            for w in words[1:]:
                if w in CMAKE_SCOPES:
                    scope = w
                elif w not in CMAKE_KEYWORDS:
                    folders.append((scope, w))
        r.none("include folders of ozen_lib that its users get, other than core/include", len(folders),
               ["%s %s" % (s, w) for s, w in folders
                if s in ("PUBLIC", "INTERFACE") and cmake_folder(w, "core") != "core/include"])
    files = rulelib.tracked("*CMakeLists.txt", "*.cmake", "scripts", "bindings", ".github/workflows")
    found = []
    for f in files:
        if f in INCLUDE_OWNERS:
            continue
        text = rulelib.read(f, "")
        excused = function_lines(text, "nofloat") if f == "scripts/rules_core.py" else None
        for i, line in enumerate(text.split("\n"), 1):
            if excused and excused[0] <= i <= excused[1]:
                continue
            if any(re.search(r"(?:^|/)%s/?$" % INTERNAL, re.sub(r"[\"']", "", flag)) for flag in INCLUDE_FLAG.findall(line)):
                found.append("%s:%d:%s" % (f, i, line))
        if f.endswith(("CMakeLists.txt", ".cmake")):
            found += ["%s: %s" % (f, w) for _, words in cmake_calls(text) for w in words
                      if w not in CMAKE_KEYWORDS and cmake_folder(w, os.path.dirname(f)) == INTERNAL]
    r.none("tracked build files that pass core/src as an include folder, but %s and nofloat"
           % ", ".join(INCLUDE_OWNERS), files, found)


def header_names(r):
    headers = rulelib.tracked("*.h")
    hidden = [p for p in headers if any(p == h or p.endswith("/" + h) for h in SYSTEM_HEADERS)]
    r.none("headers named like a system header", headers, hidden)


def lang_items(r):
    lines = rulelib.lines("scripts/lang-items-allow.txt")
    r.none("allow lines without a reason", lines,
           [l for l in lines if not re.match(r"[A-Za-z]+( +[\w.-]+\.(c|h|def))* +# .+", l)])
    # A row's constant comes from a .def that the C files include, where GCC does not report it unused: a row with the
    # owner _ is read as ITEM(NAME), a value as ITEM_OF(OWNER, NAME) or ITEM_OWNER(OWNER, NAME).
    rows = [m.groups() for m in (re.match(r"OZNI_LANG\((\w+),\s*\w+,\s*(\w+),", l)
                                 for l in rulelib.lines("core/src/estimate_items.def")) if m]
    code = "\n".join(rulelib.read(p, "") for p in sorted(glob.glob("core/src/*.[ch]")))

    def is_read(name, owner):
        if owner == "_":
            return re.search(r"\bITEM\(\s*%s\s*\)" % re.escape(name), code)
        return re.search(r"\bITEM_(?:OF|OWNER)\(\s*%s\s*,\s*%s\s*\)" % (re.escape(owner), re.escape(name)), code)

    r.none("rows of core/src/estimate_items.def that no file of core/src reads with ITEM, ITEM_OF or ITEM_OWNER",
           [n for n, _ in rows], [n for n, o in rows if not is_read(n, o)])


def nofloat(r):
    inc = ["-Icore/include", "-Icore/src"]
    sources = sorted(glob.glob("core/src/*.c"))

    def compile_one(f):
        _, st = run_any(["gcc", "-std=c2x", "-O0", "-mgeneral-regs-only"] + inc + ["-c", f, "-o", "/dev/null"])
        return f if st != 0 else None

    # -O0 keeps every float type that the source names, and compiles in a fraction of the -O2 time.
    with concurrent.futures.ThreadPoolExecutor(8) as ex:
        failed = [f for f in ex.map(compile_one, sources) if f]
    r.want("nofloat compile", sources and not failed, "%d files%s" % (len(sources), ", failed: " + " ".join(failed) if failed else ""),
           of=len(sources))
    files, missing = [], []
    for pat in ("core/src/*.c", "core/src/*.h", "core/include/*.h"):
        hit = sorted(glob.glob(pat))
        files += hit
        if not hit:
            missing.append(pat)
    r.none("token files missing", len(files) + len(missing), missing)

    def tokens(f):
        out, _, _ = stdout_of(["gcc", "-x", "c", "-fpreprocessed", "-dD", "-E", "-P", f])
        return ["%s: %s" % (f, l) for l in out.split("\n") if re.search(r"\b(float|double)\b", l)]

    found = [x for f in files for x in tokens(f)]
    r.none("float/double tokens", files, found)


def noint128(r):
    r.grep0("int128", r"\b(?:__int128|__uint128_t|_BitInt)\b", ["core", "cli"])


def oom(r):
    files = sorted(os.path.join(d, f) for d, _, fs in os.walk("tests/golden") for f in fs if f.endswith(".ozen"))
    r.ge1("inputs", len(files))
    asked = os.environ.get("OZEN_OOM_JOBS", "")
    if asked and not (asked.isdigit() and int(asked) >= 1):
        r.want("OZEN_OOM_JOBS", False, "got '%s', want a number of at least 1" % asked)
        return
    shard = os.environ.get("OZEN_OOM_SHARD", "")
    m = re.fullmatch(r"([1-9][0-9]*)/([1-9][0-9]*)", shard)
    if shard and not (m and int(m.group(1)) <= int(m.group(2))):
        r.want("OZEN_OOM_SHARD", False, "got '%s', want K/N with 1 <= K <= N" % shard)
        return
    if m:
        files = files[int(m.group(1)) - 1::int(m.group(2))]
    if not files:
        r.want("oom", False, "no inputs" + (" in shard " + shard if shard else ""))
        return
    # sched_getaffinity reads the CPUs a container allows, where os.cpu_count() reads the host's.
    jobs = min(int(asked) if asked else len(os.sched_getaffinity(0)), len(files))
    shares = [files[i::jobs] for i in range(jobs)]
    with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
        runs = list(pool.map(lambda share: run_any(["build/core-gcc-debug-san/ozen_oom_test"] + share), shares))
    rx = re.compile(r"oom: ([0-9]+) files, ([0-9]+) points, ([0-9]+) failures")
    sums, bad, short = [0, 0, 0], [], []
    for k, (share, (out, status)) in enumerate(zip(shares, runs), 1):
        m = rx.fullmatch(rulelib.last_line(out))
        if status != 0 or not m or m.group(3) != "0":
            bad.append((k, out, status))
        if m:
            sums = [s + int(g) for s, g in zip(sums, m.groups())]
            if int(m.group(1)) != len(share):
                short.append("process %d ran %s of %d" % (k, m.group(1), len(share)))
        else:
            short.append("process %d ran none of %d" % (k, len(share)))
    summary = "%s%d processes: oom: %d files, %d points, %d failures" % (
        "shard %s, " % shard if shard else "", jobs, sums[0], sums[1], sums[2])
    r.want("oom", not bad and sums[0] >= 1, summary, of=jobs)
    for k, out, status in bad:
        lines = nonempty(out)
        print("      | process %d of %d: exit %d, '%s'" % (k, jobs, status, rulelib.last_line(out)))
        picked = [l for l in lines if re.search(r": failing allocation |: the run without failures |^cannot read ", l)]
        for l in (picked or lines)[:40]:
            print("      | " + l)
    r.eq("files run", len(files), "; ".join(short) if short else sums[0])


def pure(r):
    ok = "pure: 0 disallowed symbols, 0 disallowed includes"
    cfgs = ccfgs()
    variants = (("pure", [], [c for c in cfgs if c.endswith("-release")]),
                ("pure with sanitizers", ["--san"], [c for c in cfgs if c.endswith("-debug-san")]))
    for label, flags, cfgs in variants:
        libs = ["build/%s/libozen.a" % c for c in cfgs]
        out, st = run_any(["scripts/check-pure.sh"] + flags + ["core/src"] + libs)
        lines = nonempty(out)
        last = lines[-1] if lines else ""
        bad = [] if st == 0 and last == ok else [last or "no output (exit %d)" % st]
        r.none(label, libs, bad)
        for l in lines:
            if re.match(r"disallowed (symbol|include): |pure: library ", l) and bad:
                print("      | " + l)


def function_bodies(path, literals=False):
    raw = rulelib.read(path, "") or ""
    token = re.compile(r"/\*.*?\*/|//[^\n]*|'(?:\\.|[^'\\\n])+'|\"(?:\\.|[^\"\\\n])*\"", re.S)
    text = token.sub(lambda m: re.sub(r"[^\n]", " ", m.group(0)), raw)
    kept = token.sub(lambda m: m.group(0) if m.group(0)[0] in "'\"" else re.sub(r"[^\n]", " ", m.group(0)), raw)
    bodies = {}
    for m in re.finditer(r"^(?:static\s+|inline\s+)*[A-Za-z_][\w \t*]*?\b([A-Za-z_]\w*)\s*\([^;{}]*\)\s*\{", text, re.M):
        depth, end = 1, m.end()
        while end < len(text) and depth:
            depth += {"{": 1, "}": -1}.get(text[end], 0)
            end += 1
        bodies.setdefault(m.group(1), []).append((kept if literals else text)[m.end():end])
    return bodies


def defined_functions(path):
    return set(function_bodies(path))


def value_arg_names():
    names = set()
    for path in sorted(glob.glob("stdlib/*.ozen")):
        for decl in re.finditer(r"^axis\b[^{\n]*\{([^}\n]*)\}", rulelib.read(path, "") or "", re.M):
            for params in re.findall(r"\w+\s*\(([^)]*)\)", decl.group(1)):
                names.update(re.findall(r"([A-Za-z_]\w*)\s*:", params))
    return sorted(names)


def string_literals(path):
    text = rulelib.read(path, "") or ""
    token = re.compile(r"/\*.*?\*/|//[^\n]*|'(?:\\.|[^'\\\n])+'|\"((?:\\.|[^\"\\\n])*)\"", re.S)
    return [(text.count("\n", 0, m.start()) + 1, m.group(1), text[text.rfind("\n", 0, m.start()) + 1:m.start()])
            for m in token.finditer(text) if m.group(1) is not None]


def check_files():
    rows = [l.split("\t") for l in rulelib.lines("scripts/layers.txt") if l.strip() and not l.startswith("#")]
    return sorted(row[0] for row in rows if len(row) == 2 and row[1] == "check" and
                  row[0].startswith("core/src/") and row[0].endswith(".c"))


def defined_elsewhere(names, home):
    # keys.c and plan.c have statics named as functions of the states (same_place, same_args): only the files of
    # struct sema count.
    files = [path for path in check_files() if path != home and
             re.search(r'^#include "sema_int\.h"', rulelib.read(path, "") or "", re.M)]
    return ["%s: %s" % (path, n) for path in files for n in sorted(defined_functions(path)) if n in names]


def state(r):
    rows = [l.split() for l in rulelib.lines("scripts/state-functions.txt") if l.strip() and not l.startswith("#")]
    names = [row[0] for row in rows]
    matchers = [row[0] for row in rows if row[1:] == ["matcher"]]
    parts = [row[0] for row in rows if row[1:] == ["part"]]
    files = check_files()
    r.want("core/src/state.c is a file of the check in scripts/layers.txt", "core/src/state.c" in files)
    bodies = {path: function_bodies(path) for path in files}
    in_state = set(function_bodies("core/src/state.c"))
    r.none("listed functions not defined in core/src/state.c", names, [n for n in names if n not in in_state])
    r.none("listed functions defined in another file of the check of the entries", names,
           defined_elsewhere(names, "core/src/state.c"))
    args = value_arg_names()
    # the name a food's property is read by is a field of fields.def, which may share a value argument's name ("size")
    prop = re.compile(r"\bozni_sema_food_prop\s*\([^;\"]*$")
    named = ["%s:%d: \"%s\"" % (path, line, text) for path in files
             for line, text, before in string_literals(path) if text in args and not prop.search(before)]
    r.none("value arguments named by a literal", args, named)
    r.eq("matchers in the list", 1, len(matchers))
    calls = ["%s: %s calls %s" % (path, fn, part) for path in sorted(bodies) for fn, texts in sorted(bodies[path].items())
             if fn not in matchers and fn not in parts
             for part in parts if any(re.search(r"\b%s\s*\(" % re.escape(part), text) for text in texts)]
    r.none("functions that call a part of the matcher", parts, calls)


def ledger(r):
    rows = [l.split() for l in rulelib.lines("scripts/ledger-functions.txt") if l.strip() and not l.startswith("#")]
    names = [row[0] for row in rows]
    files = check_files()
    r.want("core/src/ledger.c is a file of the check in scripts/layers.txt", "core/src/ledger.c" in files)
    in_ledger = defined_functions("core/src/ledger.c")
    r.none("listed functions not defined in core/src/ledger.c", names, [n for n in names if n not in in_ledger])
    r.none("listed functions defined in another file of the check of the entries", names,
           defined_elsewhere(names, "core/src/ledger.c"))
    volumes = [row[0] for row in rows if row[1:] == ["volume"]]
    masses = [row[0] for row in rows if row[1:] == ["mass"]]
    r.eq("functions marked volume", 1, len(volumes))
    r.eq("functions marked mass", 1, len(masses))
    bodies = [(path, fn, body) for path in files
              for fn, texts in sorted(function_bodies(path, literals=True).items()) for body in texts]
    convert = ["%s: %s" % (path, fn) for path, fn, body in bodies if fn not in volumes + masses
               and re.search(r"(?:\b|_)density\b", body) and re.search(r"\bLANG\(Volume\)", body)]
    r.none("functions that convert with density beside LANG(Volume), not marked volume or mass", len(bodies), convert)
    edibility = [row[0] for row in rows if row[1:] == ["edibility"]]
    defaults = [row[0] for row in rows if row[1:] == ["default"]]
    r.eq("functions marked default", 1, len(defaults))
    hazard = ["%s: %s" % (path, fn) for path, fn, body in bodies if fn in edibility and re.search(r"\bLANG\(Hazard\)", body)]
    r.none("functions marked edibility that name LANG(Hazard)", edibility, hazard)


def std_embed(r):
    for label, sub, folder in (("embedded std = stdlib", "embedded-std", "stdlib"),
                               ("embedded estimates = estimates", "embedded-estimates", "estimates")):
        a, sa, ea = stdout_of(["build/core-gcc-release/ozen", "debug", sub])
        b, sb, eb = stdout_of(["scripts/concat-std.sh", folder])
        if sa != 0 or sb != 0:
            r.want(label, False, "exit %d and %d: %s" % (sa, sb, (ea + eb).strip()[:200]))
        else:
            r.want(label, a == b, "differs" if a != b else "", of=rulelib.count(r"^// file: ", b))


def ctest_summary(out):
    for line in out.split("\n"):
        m = re.fullmatch(r"([0-9]+)% tests passed, ([0-9]+) tests failed out of ([0-9]+)", line)
        if m:
            return "unit: %s tests, %s failed, %s%% passed" % (m.group(3), m.group(2), m.group(1))
        m = re.fullmatch(r"([0-9]+)% tests passed out of ([0-9]+)", line)
        if m:
            return "unit: %s tests, 0 failed, %s%% passed" % (m.group(2), m.group(1))
    return ""


def unit(r):
    use_ctest = run_any(["ctest", "--version"])[1] == 0
    if use_ctest:
        out, _ = run_any(["ctest", "--test-dir", "build/core-gcc-debug-san", "-N"])
        m = re.search(r"^Total Tests: ([0-9]+)$", out, re.M)
        n = int(m.group(1)) if m else 0
        r.ge1("unit tests", n)
        pat = r"unit: ([1-9][0-9]*) tests, 0 failed, 100% passed"
        for c in ccfgs():
            out, _ = run_any(["ctest", "--test-dir", "build/" + c, "--output-on-failure"])
            summary = ctest_summary(out)
            got = last_count(summary, pat)
            r.want("unit %s" % c, got == str(n) and got is not None, summary or "no summary")
            if got != str(n):
                for l in nonempty(out):
                    if re.search(r"\*\*\*|^\s+[0-9]+ - ", l):
                        print("      | " + l)
        return
    out, _ = run_any(["scripts/run-unit.sh", "--list"])
    n = len([l for l in nonempty(out) if not l.startswith("will_fail_with_sanitizers ")])
    r.ge1("unit tests", n)
    for c in ccfgs():
        out = r.last("unit %s" % c, ["scripts/run-unit.sh", "build/" + c], r"unit: ([1-9][0-9]*) tests, 0 failed")
        if n:
            r.eq("unit %s tests" % c, n, last_count(out, r"unit: ([0-9]+) tests.*") or "none")


def unit_list(r):
    out, st = run_any(["scripts/run-unit.sh", "--list"])
    if st != 0:
        r.want("unit list", False, "scripts/run-unit.sh --list failed: " + out[:200])
        return

    def words(text):
        text = text.replace("${CMAKE_CURRENT_SOURCE_DIR}/", "core/").replace("$<TARGET_FILE:ozen_lib>", "libozen.a")
        return " ".join(text.replace("${OZN_GOLDEN_INPUTS}", "tests/golden/**/*.ozen").split())

    names = re.findall(r"^OZN_TEST\(([a-z0-9_]+)\)$", rulelib.read("core/tests/unit/tests.def", ""), re.M)
    listed, will_fail, body, depth = {}, set(), [], 0
    for line in rulelib.lines("core/CMakeLists.txt"):
        s = line.strip()
        if depth == 0 and s.startswith("foreach(l IN LISTS OZN_UNIT_LINES)"):
            depth = 1
            continue
        if depth:
            if s.startswith("endforeach("):
                depth = 0
                continue
            body.append(s)
            continue
        m = re.match(r"add_test\(NAME (\S+) COMMAND (.*)\)$", s)
        if m:
            listed[m.group(1)] = words(m.group(2))
    for t in names:
        stack = [True]
        for s in body:
            m = re.match(r'if\(t STREQUAL "([^"]*)"\)$', s)
            n = re.match(r'if\(t MATCHES "([^"]*)" AND OZN_SANITIZE\)$', s)
            if m or n:
                stack.append(stack[-1] and (t == m.group(1) if m else re.search(n.group(1), t) is not None))
            elif s.startswith("if("):
                stack.append(False)
            elif s == "else()":
                stack[-1] = stack[-2] and not stack[-1]
            elif s == "endif()":
                stack.pop()
            elif stack[-1]:
                m = re.match(r"add_test\(NAME \$\{t\} COMMAND (.*)\)$", s)
                if m:
                    listed[t] = words(m.group(1).replace("${t}", t))
                if re.match(r"set_tests_properties\(\$\{t\} PROPERTIES WILL_FAIL TRUE\)$", s):
                    will_fail.add(t)
    runner, runner_fail = {}, set()
    for line in out.split("\n"):
        if line.startswith("will_fail_with_sanitizers "):
            runner_fail = set(line.split()[1:])
        elif line.strip():
            name, _, rest = line.partition(" ")
            runner[name] = " ".join(rest.split())
    differ = []
    for t in sorted(set(listed) | set(runner)):
        if t not in runner:
            differ.append("only in core/CMakeLists.txt: %s" % t)
        elif t not in listed:
            differ.append("only in scripts/run-unit.sh: %s" % t)
        elif listed[t] != runner[t]:
            differ.append("differs: %s: core/CMakeLists.txt '%s', scripts/run-unit.sh '%s'" % (t, listed[t], runner[t]))
    if will_fail != runner_fail:
        differ.append("differs: WILL_FAIL with sanitizers: core/CMakeLists.txt %s, scripts/run-unit.sh %s"
                      % (sorted(will_fail), sorted(runner_fail)))
    for path in sorted(glob.glob("core/tests/unit/*.c")):
        differ += ["%s: test_%s is not a line of core/tests/unit/tests.def" % (path, t)
                   for t in re.findall(r"^void test_([a-z0-9_]+)\(void\)", rulelib.read(path, ""), re.M)
                   if t not in names]
    r.none("unit list", len(listed), differ)


def bundle_stable(r):
    ozen = "build/core-gcc-release/ozen"
    os.makedirs("build", exist_ok=True)
    outs = []
    for n in ("b1", "b2"):
        path = "build/%s.ozen" % n
        text, st = run_any([ozen, "bundle", "samples/menuD", "--output", path])
        if st != 0:
            r.want("bundle %s" % n, False, "exit %d: %s" % (st, text.strip()[:200]))
            return
        outs.append(rulelib.read(path, ""))
    r.want("bundle twice identical", outs[0] == outs[1], "differs" if outs[0] != outs[1] else "", of=len([o for o in outs if o]))


SPEED_FACTOR, SPEED_SLACK, SPEED_RUNS = 1.5, 0.01, 5
SPEED_COMMANDS = (("build of samples/T1", "samples/T1", ["build"]),
                  ("check of output-contains", ".", ["check", "tests/golden/menus/output-contains.ozen"]))
# One simmer of more than 64 items is MAC005, and 160 chains in pots of 40 run out of the scheduler's fuel, so 80
# chains in two pots is the largest recipe of this shape whose check succeeds.
SPEED_CHAINS, SPEED_POT = 80, 40


def chains_recipe(n=SPEED_CHAINS, pot=SPEED_POT):
    """A recipe of n chains of a peeled and sliced onion, simmered in pots of pot, the pots simmered together."""
    out = ["recipe big(servings: 4) {", "  ingredients {"]
    out += ["    onion%d: Onion 0.5 pcs per serving" % i for i in range(n)]
    out.append("  }")
    out += ["  let s%d = onion%d |> peel |> cut(slice, 3 mm)" % (i, i) for i in range(n)]
    pots = [range(k, min(k + pot, n)) for k in range(0, n, pot)]
    out += ["  let g%d = simmer([%s], 20 min)" % (j, ", ".join("s%d" % i for i in p)) for j, p in enumerate(pots)]
    out.append("  let all = simmer([%s], 5 min)" % ", ".join("g%d" % j for j in range(len(pots))))
    out.append("}")
    return "\n".join(out) + "\n"


def previous_tag():
    """The newest v* tag in the history of HEAD that is not at HEAD, or None."""
    merged, st, _ = stdout_of(["git", "tag", "--merged", "HEAD", "--list", "v*", "--sort=-v:refname"])
    at_head, st2, _ = stdout_of(["git", "tag", "--points-at", "HEAD", "--list", "v*"])
    if st != 0 or st2 != 0:
        return None
    return next((t for t in merged.split() if t not in at_head.split()), None)


def best_time(ozen, cwd, args):
    """The best time of SPEED_RUNS runs, and the set of their exit statuses."""
    times, statuses = [], set()
    for _ in range(SPEED_RUNS):
        start = time.perf_counter()
        p = subprocess.run([ozen] + args, cwd=cwd, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                           stderr=subprocess.DEVNULL)
        times.append(time.perf_counter() - start)
        statuses.add(p.returncode)
    return min(times), statuses


def speed(r):
    tag = previous_tag()
    if tag is None:
        r.want("a v* tag in the history of HEAD, not at HEAD", False, "none")
        return
    w = tempfile.mkdtemp()
    trees = []
    try:
        sides = {}
        for name, rev in ((tag, tag), ("HEAD", "HEAD")):
            tree, out = os.path.join(w, name + "-tree"), os.path.join(w, name + "-build")
            _, st, err = stdout_of(["git", "worktree", "add", "-q", "--detach", tree, rev])
            if st != 0:
                r.want("a worktree of %s" % rev, False, err.strip()[:200])
                return
            trees.append(tree)
            log, st = run_any(["scripts/build-plain.sh", rev, out])
            if st != 0:
                r.want("build-plain.sh %s" % rev, False, "exit %d: %s" % (st, log.strip()[-200:]))
                return
            sides[name] = (os.path.join(out, "ozen"), tree)
        chains = os.path.join(w, "chains-%d.ozen" % SPEED_CHAINS)
        with open(chains, "w", encoding="utf-8") as fh:
            fh.write(chains_recipe())
        commands = [(label, cwd, args, False) for label, cwd, args in SPEED_COMMANDS]
        commands.append(("check of the recipe of %d chains" % SPEED_CHAINS, ".", ["check", chains], True))
        for label, cwd, args, exit0 in commands:
            t_tag, s_tag = best_time(sides[tag][0], os.path.join(sides[tag][1], cwd), args)
            t_head, s_head = best_time(sides["HEAD"][0], os.path.join(sides["HEAD"][1], cwd), args)
            limit = SPEED_FACTOR * t_tag + SPEED_SLACK
            r.want(label, t_head <= limit and s_head == s_tag and (not exit0 or s_head == {0}),
                   "HEAD %.3f s, %s %.3f s, at most %.3f s; exit %s and %s"
                   % (t_head, tag, t_tag, limit, "/".join(map(str, sorted(s_head))), "/".join(map(str, sorted(s_tag)))))
    finally:
        for tree in trees:
            run_any(["git", "worktree", "remove", "--force", tree])
        shutil.rmtree(w, ignore_errors=True)


HELD_KINDS = ("Field", "Section", "Marker", "Uses", "Takes", "Variant", "Steps")
DUPLICATE = re.compile(r'^error NAM014 duplicateArgument .* args=\["[^"]*", "([^"]+)"\]')


def duplicate_keys(golden):
    """The second arguments of the error lines NAM014 of a golden's expected output, None when it has none."""
    text = rulelib.read(golden + ".out")
    if text is None:
        text = rulelib.read(os.path.join(golden, "expected.out"))
    if text is None:
        return None
    return {m.group(1) for m in map(DUPLICATE.match, text.split("\n")) if m}


def duplicates(r):
    """Each keyed place of the registry has a golden of tests/golden/duplicates/ that writes its key twice and
    expects duplicateArgument, and each node kind of core/src/ast.h is a keyed place, unkeyed with a reason, or a
    child the field tables hold."""
    fields = []
    for path in ("core/src/fields.def", "core/src/estimate_fields.def"):
        for line in rulelib.matching(path, r"^OZNI_FIELD\("):
            m = re.match(r'OZNI_FIELD\("([^"]+)", "([^"]+)", \w+, "[^"]*", "[^"]*", (\w+)(?:, \w+)?\)$', line)
            fields.append((m.group(1), m.group(2), m.group(3)) if m else (None, line, None))
    keys = [re.match(r'OZNI_KEYS\("([a-z-]+)", (\w+), (\w+), [A-Z_]+, [A-Z_]+\)$', l)
            for l in rulelib.matching("core/src/keys.def", r"^OZNI_KEYS\(")]
    unkeyed = [re.match(r'OZNI_UNKEYED\((\w+), "([^"]+)"\)$', l)
               for l in rulelib.matching("core/src/keys.def", r"^OZNI_UNKEYED\(")]
    marks = [re.match(r'OZNI_ANNOTATION\("(\w+)", [A-Z]+, ([A-Z_]+),', l)
             for l in rulelib.matching("core/src/annotations.def", r"^OZNI_ANNOTATION\(")]
    m = re.search(r"#define OZNI_NODE_KINDS\(X\)(.*?)\n\n", rulelib.read("core/src/ast.h", ""), re.S)
    kinds = re.findall(r"X\((\w+)\)", m.group(1)) if m else []
    r.ge1("rows of the registry", len(fields) + len(keys) + len(unkeyed) + len(marks))
    r.ge1("node kinds of core/src/ast.h", len(kinds))

    r.none("rows of the field tables without ONCE or EACH", len(fields),
           [f[1] for f in fields if f[2] not in ("ONCE", "EACH")])
    owners = sorted({f[0] for f in fields if f[0]})
    missing = []
    for owner in owners:
        golden = "tests/golden/duplicates/fields-" + owner.replace(".", "-")
        got = duplicate_keys(golden)
        if got is None:
            missing.append("%s: no golden %s" % (owner, golden))
            continue
        missing += ["%s.%s: no NAM014 naming it in %s" % (owner, name, golden)
                    for o, name, _ in fields if o == owner and name not in got]
    r.none("fields without a golden that writes them twice", len(fields), missing)

    r.none("rows of core/src/keys.def of another form", len(keys) + len(unkeyed),
           ["a row of keys.def" for x in keys + unkeyed if x is None])
    keys = [x for x in keys if x]
    unkeyed = [x for x in unkeyed if x]
    missing = []
    for name in sorted({x.group(1) for x in keys}):
        got = duplicate_keys("tests/golden/duplicates/" + name)
        if got is None:
            missing.append("%s: no golden tests/golden/duplicates/%s" % (name, name))
        elif not got:
            missing.append("%s: tests/golden/duplicates/%s has no error NAM014" % (name, name))
    r.none("rows of core/src/keys.def without a golden", len(keys), missing)

    named = {k for x in keys for k in (x.group(2), x.group(3))} | {x.group(1) for x in unkeyed}
    r.none("node kinds neither keyed, unkeyed nor held by the field tables", len(kinds),
           [k for k in kinds if k not in named and k not in HELD_KINDS])
    r.none("rows of core/src/keys.def naming a kind core/src/ast.h lacks", len(named),
           sorted(k for k in named if k not in kinds))

    r.none("annotations without ONCE, GROUP_SERVING, GROUP_VESSEL or BY", len(marks),
           [x.group(1) if x else "a row of annotations.def" for x in marks
            if not x or x.group(2) not in ("ONCE", "GROUP_SERVING", "GROUP_VESSEL", "BY")])
    got = duplicate_keys("tests/golden/duplicates/annotations")
    once = [x.group(1) for x in marks if x and x.group(2) in ("ONCE", "GROUP_SERVING", "GROUP_VESSEL")]
    r.none("annotations taken once without a NAM014 in tests/golden/duplicates/annotations", len(once),
           ["no golden tests/golden/duplicates/annotations"] if got is None else [a for a in once if a not in got])


DECLARATION = re.compile(r"^(\w+) (\w+)(?:\s*:\s*([^{]*))?")


def allergen_dirt(r):
    """No declaration of the std or the estimates package names in leaves: a dirt with the trait Allergen or a
    descendant of it, since a food with Allergen<k> leaves the dirt allergen without writing it."""
    decls = []
    for f in rulelib.tracked("stdlib/*.ozen", "estimates/*.ozen"):
        for i, line in enumerate(rulelib.lines(f), 1):
            m = DECLARATION.match(line)
            if m:
                parents = [re.sub(r"<.*", "", p).strip() for p in (m.group(3) or "").split(",")]
                decls.append({"kind": m.group(1), "name": m.group(2), "parents": parents, "leaves": []})
            elif decls and re.match(r"\s+leaves:", line):
                items = line.split(":", 1)[1].split(",")
                decls[-1]["leaves"] += [("%s:%d" % (f, i), x.split()[0]) for x in items if x.split()]
    allergen = {"Allergen"}
    grown = True
    while grown:
        more = {d["name"] for d in decls if d["kind"] == "trait" and allergen & set(d["parents"])}
        grown = not more <= allergen
        allergen |= more
    dirts = {d["name"] for d in decls if d["kind"] == "dirt" and allergen & set(d["parents"])}
    r.none("declarations of stdlib/ and estimates/ whose leaves: name a dirt with the trait Allergen", len(decls),
           ["%s: %s %s leaves %s" % (at, d["kind"], d["name"], name)
            for d in decls for at, name in d["leaves"] if name in dirts])


FIELD_ACCESSORS = ("field_first", "field_on", "field_names", "dish_field", "kind_prop", "child_named", "ref_child",
                   "written_doneness", "same_members", "field_string", "un_field", "ozni_sema_section_field",
                   "ozni_sema_child_section", "ozni_sema_food_prop", "ozni_sema_part_prop")
FIELD_COMPARISONS = ("str_is", "str_eq", "ozni_strcmp")
COMMENT = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|/\*.*?\*/|//[^\n]*', re.S)


def call_args(text, start):
    """The arguments of the call whose parenthesis opens at start, as (offset, text), split at its own commas."""
    args, depth, at, i = [], 0, start + 1, start
    while i < len(text):
        ch = text[i]
        if ch in "\"'":
            i += 1
            while i < len(text) and text[i] != ch:
                i += 2 if text[i] == "\\" else 1
        elif ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth -= 1
            if depth == 0:
                args.append((at, text[at:i]))
                return args
        elif ch == "," and depth == 1:
            args.append((at, text[at:i]))
            at = i + 1
        i += 1
    return args


def field_names(r):
    names = set()
    for d in ("core/src/fields.def", "core/src/estimate_fields.def"):
        names |= {m.group(1) for m in (re.match(r'OZNI_FIELD\("[^"]*", "([^"]*)"', l)
                                       for l in (rulelib.read(d, "") or "").split("\n")) if m}
    r.ge1("names of the field tables", len(names))
    rows = [l.split("\t") for l in rulelib.lines("scripts/layers.txt") if l.strip() and not l.startswith("#")]
    # lex.c and parse.c compare the grammar's keywords, some of which are fields' names (uses, takes).
    files = sorted(row[0] for row in rows if len(row) == 2 and row[1] in ("check", "analysis", "schedule", "driver")
                   and row[0].startswith("core/src/") and row[0].endswith(".c")
                   and row[0] not in ("core/src/lex.c", "core/src/parse.c"))
    call = re.compile(r"\b(%s)\s*\(" % "|".join(FIELD_ACCESSORS + FIELD_COMPARISONS))
    found = []
    for path in files:
        text = COMMENT.sub(lambda m: m.group(0) if m.group(0)[0] in "\"'" else re.sub(r"[^\n]", " ", m.group(0)),
                          rulelib.read(path, "") or "")
        for m in call.finditer(text):
            for at, arg in call_args(text, m.end() - 1):
                lit = re.fullmatch(r'\s*"(\w+)"\s*', arg)
                if lit and lit.group(1) in names:
                    found.append('%s:%d: %s("%s")' % (path, text.count("\n", 0, at + arg.index('"')) + 1, m.group(1),
                                                         lit.group(1)))
    r.none("field names written as literals in calls of the field accessors and the comparisons", len(files), found)


def unread_fields(r):
    rows = []
    for d in ("core/src/fields.def", "core/src/estimate_fields.def"):
        for line in (rulelib.read(d, "") or "").split("\n"):
            m = re.match(r'\s*OZNI_FIELD\("([^"]*)",\s*"([^"]*)"', line)
            if m:
                rows.append((m.group(1), m.group(2)))
    listed = {}
    for line in (rulelib.read("scripts/unread-fields.txt", "") or "").split("\n"):
        if not line.strip() or line.startswith("#"):
            continue
        parts = line.split("\t")
        listed[(parts[0], parts[1] if len(parts) > 1 else "")] = len(parts) == 3 and parts[2].strip() != ""
    out, _ = run_any(["git", "ls-files", "--", "core/src/*.c", "core/src/*.h"])
    code = ""
    for f in nonempty(out):
        code += re.sub(r"/\*.*?\*/|//[^\n]*", "", rulelib.read(f, "") or "", flags=re.S)
    # An accessor reads a field by its name, so a row is read when its name is a literal or the identifier of a row of
    # that name is named (OZNI_F_ID, FIELD(ID) or EST_FIELD(ID)).
    named = set(re.findall(r"(?:OZNI_F_|FIELD\()(\w+)", code))
    names = {row[1] for row in rows if row[0].replace(".", "_") + "_" + row[1] in named}
    read = {row for row in rows if '"%s"' % row[1] in code or row[1] in names}
    r.ge1("rows of the field tables", len(rows))
    r.none("unread fields not listed, %d excused" % len([row for row in rows if row not in read and listed.get(row)]),
           len(rows), ["%s.%s" % row for row in rows if row not in read and not listed.get(row)])
    r.none("listed fields that are read or not fields", len(listed),
           ["%s.%s" % k for k in listed if k in read or k not in rows])


FUNCTION_HEAD = re.compile(r"^(?:static\s+|inline\s+)*[A-Za-z_][\w \t*]*?\b([A-Za-z_]\w*)\s*\(([^;{}]*)\)\s*\{", re.M)
C_WORDS = {"return", "else", "goto", "case", "sizeof", "do", "if", "while", "for", "switch"}


def code_of(path, keep='\''):
    return COMMENT.sub(lambda m: m.group(0) if m.group(0)[0] in keep else re.sub(r"[^\n]", " ", m.group(0)),
                       rulelib.read(path, "") or "")


def c_functions(text):
    out = []
    for m in FUNCTION_HEAD.finditer(text):
        depth, end = 1, m.end()
        while end < len(text) and depth:
            depth += {"{": 1, "}": -1}.get(text[end], 0)
            end += 1
        out.append((m.group(1), m.group(2), m.end() - 1, end))
    return out


def shape_of(params, body):
    names = [re.findall(r"\w+", p)[-1] for p in params.split(",") if re.findall(r"\w+", p)]
    for m in re.finditer(r"(?:^|[;{}(,])\s*(?:const\s+)?([A-Za-z_]\w*)(?:\s*\*+\s*|\s+)([A-Za-z_]\w*)\s*(?==|;|\[|,)",
                         body):
        if m.group(1) not in C_WORDS:
            names.append(m.group(2))
    order = {}
    tokens = re.findall(r"[A-Za-z_]\w*|\d+|\S", body)
    for t in tokens:
        if t in names and t not in order:
            order[t] = "$%d" % len(order)
    return [order.get(t, t) for t in tokens]


def writers(r):
    rows = [l.split("\t") for l in rulelib.lines("scripts/layers.txt") if l.strip() and not l.startswith("#")]
    outputs = sorted(row[0] for row in rows if len(row) == 2 and row[1] == "output" and row[0].endswith(".c"))
    defined = [(path, code_of(path, "'\""), f) for path in outputs for f in c_functions(code_of(path, ""))]
    one = [(text, f) for _, text, f in defined if f[0] == "ozni_out_json_name"]
    r.ge1("definitions of ozni_out_json_name in the output layer", len(one))
    others = [(path, text, f) for path, text, f in defined if f[0] != "ozni_out_json_name"]
    copies = []
    if one:
        text, f = one[0]
        want = shape_of(f[1], text[f[2] + 1:f[3] - 1])
        copies = ["%s:%d: %s has the body of ozni_out_json_name" % (path, t.count("\n", 0, g[2]) + 1, g[0])
                  for path, t, g in others if shape_of(g[1], t[g[2] + 1:g[3] - 1]) == want]
    r.none("functions of the output layer that write a name as JSON again", len(others), copies)
    out, _ = run_any(["git", "ls-files", "--", "core/src/*.c", "core/src/*.h"])
    files = [p for p in nonempty(out) if p != "core/src/buf.c"]
    digit = re.compile(r"'0'\s*\+\s*([A-Za-z_]\w*)\s*%\s*10\b")
    loops = []
    for path in files:
        text = code_of(path)
        spans = [(f[2], f[3]) for f in c_functions(code_of(path, ""))]
        for m in digit.finditer(text):
            s, e = next(((s, e) for s, e in spans if s <= m.start() < e), (0, len(text)))
            if re.search(r"\b%s\s*/=\s*10\b" % re.escape(m.group(1)), text[s:e]):
                loops.append("%s:%d: the digits of %s" % (path, text.count("\n", 0, m.start()) + 1, m.group(1)))
    escapes = []
    for path in files:
        text = code_of(path, "'\"")
        for m in COMMENT.finditer(text):
            lit = m.group(0)
            if lit[0] == '"':
                units = re.findall(r"\\.|[^\\]", lit[1:-1])
                writes = any(u == "\\\\" and (n in ('\\"', "\\\\") or n in "nrtbfu")
                             for u, n in zip(units, units[1:]))
            else:
                before = text[max(0, m.start() - 8):m.start()]
                writes = lit == "'\\\\'" and not re.search(r"(?:[=!]=|\bcase)\s*$", before)
            if writes:
                escapes.append("%s:%d: the escape %s written by hand" % (path, text.count("\n", 0, m.start()) + 1, lit))
    r.none("integers written as decimal digits or string escapes by hand outside core/src/buf.c", len(files),
           loops + escapes)


C_DECLARATOR = re.compile(r"\b([A-Za-z_]\w*)(\s*\*[\s*]*|\s+)([A-Za-z_]\w*)\s*((?:\[[^\]\[;{}]*\]\s*)*)(?=[=,;)\[])")
MORE_DECLARATOR = re.compile(r",\s*\**\s*([A-Za-z_]\w*)\s*((?:\[[^\]\[;{}]*\]\s*)+)")
NOT_TYPES = {"return", "else", "case", "sizeof", "goto", "do", "if", "while", "for", "switch"}
BOUND_MOST = 8


def c_arrays(text):
    """The (offset, type, name, bounds) of each declarator of an array in text, a parameter's included."""
    found = []
    for m in C_DECLARATOR.finditer(text):
        if m.group(1) in NOT_TYPES:
            continue
        if m.group(4):
            found.append((m.start(3), m.group(1), m.group(3), re.findall(r"\[([^\]]*)\]", m.group(4))))
        depth, i, last = 0, m.end(), ""
        while i < len(text) and (depth or not (text[i] in ";)" or (text[i] == "{" and last != "="))):
            depth += {"(": 1, "{": 1, ")": -1, "}": -1}.get(text[i], 0)
            last = text[i] if not text[i].isspace() else last
            n = MORE_DECLARATOR.match(text, i) if text[i] == "," and depth == 0 else None
            if n:
                found.append((n.start(1), m.group(1), n.group(1), re.findall(r"\[([^\]]*)\]", n.group(2))))
            i += 1
    return found


def bounds(r):
    files = rulelib.tracked("core/src/*.c", "core/src/*.h")
    arrays, found = 0, []
    for path in sorted(files):
        text = re.sub(r"^[ \t]*#.*$", lambda m: " " * len(m.group(0)), code_of(path, ""), flags=re.M)
        for at, kind, name, dims in c_arrays(text):
            arrays += 1
            literals = [int(x, 0) for d in dims for x in re.findall(r"\b(0[xX][0-9a-fA-F]+|[0-9]+)[uUlL]*\b", d)]
            if any(v > BOUND_MOST for v in literals):
                found.append("%s:%d: %s %s%s" % (path, text.count("\n", 0, at) + 1, kind, name,
                                                  "".join("[%s]" % d.strip() for d in dims)))
    r.none("arrays of core/src bounded by a literal above %d, the digits written OZNI_U64_DIGITS" % BOUND_MOST, arrays,
           found)


SIZE_CAP = 2500


def size(r):
    files = rulelib.tracked("core/src/*.c", "cli/src/*.c")
    counts, spans = {}, []
    for path in sorted(files):
        text = rulelib.read(path, "") or ""
        counts[path] = text.count("\n") + (text != "" and not text.endswith("\n"))
        code = code_of(path, "")
        spans += [(code.count("\n", f[2], f[3]) + 1, f[0], path) for f in c_functions(code)]
    if counts:
        path = max(counts, key=counts.get)
        print("info  the longest file: %s, %d lines" % (path, counts[path]))
    if spans:
        n, name, path = max(spans, key=lambda s: s[0])
        print("info  the longest function: %s of %s, %d lines" % (name, path, n))
    over = ["%s: %d lines" % (path, n) for path, n in counts.items() if n > SIZE_CAP]
    r.none(".c files of core/src and cli/src over %d lines" % SIZE_CAP, len(files), over)


COMMANDS = {
    "arena-access": arena_access, "determinism": determinism, "diag-append": diag_append,
    "diag-registry": diag_registry, "estimates-separate": estimates_separate, "fuzz": fuzz, "golden": golden, "header-names": header_names, "includes": includes,
    "lang-items": lang_items, "ledger": ledger, "nofloat": nofloat, "noint128": noint128, "oom": oom, "pure": pure, "state": state, "speed": speed, "std-embed": std_embed, "unit": unit, "unit-list": unit_list, "bundle-stable": bundle_stable,
    "unread-fields": unread_fields, "field-names": field_names, "writers": writers, "bounds": bounds, "size": size, "duplicates": duplicates, "allergen-dirt": allergen_dirt,
}

if __name__ == "__main__":
    sys.exit(rulelib.main(COMMANDS))
