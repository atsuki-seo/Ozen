# SPDX-License-Identifier: MIT OR Apache-2.0
"""The checks of the repository's own rules: publishing, licenses, agents, setup, workflows, release, versions, tools.

Each subcommand takes a Report, runs from the repository root, and ends with `NAME: N items, F failed`.
"""
import glob
import json
import os
import re
import shutil
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rulelib  # noqa: E402
from goals import maintainer  # noqa: E402

NOREPLY = "146819854+atsuki-seo@users.noreply.github.com"
EMAIL_LIST = "scripts/email-allowed.txt"
EMAIL_RX = re.compile(r"[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}")


text_lines = rulelib.lines
hits = rulelib.count_lines


def sh(args, **kw):
    return rulelib.stdout(args, **kw)[:2]


def git_out(*args):
    return sh(["git"] + list(args))[0]



def spdx(r):
    out = r.last("spdx", ["scripts/check-spdx.sh"],
                 r"spdx: ([1-9][0-9]*) files checked, 0 missing, 0 wrong", pick=r"^(missing|wrong): |^no files ")
    m = re.search(r"^spdx: ([0-9]+) files checked", out, re.M)
    listed = len([l for l in sh(["scripts/check-spdx.sh", "--list"])[0].split("\n") if l])
    if m and listed:
        r.eq("spdx --list count", listed, m.group(1))
    else:
        r.want("spdx --list count", False, "listed %d, checked %s" % (listed, m.group(1) if m else "none"))


def noreply(r):
    entries, problems, bad_regex, examined = [], [], False, 0
    for n, line in enumerate(text_lines(EMAIL_LIST), 1):
        if line.startswith("#") or line == "":
            continue
        examined += 1
        f = line.split("\t")
        if len(f) != 2 or f[0] == "" or f[1] == "":
            problems.append("%s:%d: want REGEX<TAB>REASON" % (EMAIL_LIST, n))
        if len(f) == 2:
            try:
                entries.append(re.compile(r"(?:%s)" % f[0]))
            except re.error:
                bad_regex = True
                problems.append("%s:%d: not an extended regular expression" % (EMAIL_LIST, n))

    def allowed(addr):
        return any(rx.fullmatch(addr) for rx in entries)

    emails = sorted(set(l for l in git_out("log", "--all", "--format=%ae%n%ce").split("\n")[:-1]))
    r.none("commit emails not allowed", len(emails), [e for e in emails if not allowed(e)])
    local = git_out("config", "--local", "user.email").strip()
    if local == "" and os.environ.get("GITHUB_ACTIONS") == "true":
        print("skip  local user.email: none on GitHub Actions")
    elif maintainer():
        r.eq("local user.email of the maintainer", NOREPLY, local)
    else:
        r.none("local user.email not allowed", 1, [] if allowed(local or "none") else [local or "none"])
    tags = set()
    for l in git_out("for-each-ref", "refs/tags", "--format=%(objecttype) %(refname:short) %(taggeremail)").split("\n"):
        f = l.split(" ")
        if len(f) >= 3 and f[0] == "tag":
            tags.add(f[2].strip("<>"))
    bad_tags = sorted(t for t in tags if not allowed(t))
    if tags:
        r.want("annotated tags with a tagger not allowed", not bad_tags, " ".join(bad_tags) if bad_tags else "%d taggers" % len(tags),
               of=len(tags))
    r.ge1("tracked files", len(rulelib.tracked(".")))
    r.ge1("allowed addresses", examined)
    r.none("lines of " + EMAIL_LIST, examined, problems)
    found = []
    for f in rulelib.tracked("."):
        try:
            with open(f, "rb") as fh:
                data = fh.read()
        except OSError:
            continue
        if b"\0" in data:
            continue
        for i, line in enumerate(data.decode("utf-8", "replace").split("\n"), 1):
            for m in EMAIL_RX.finditer(line):
                found.append((f, i, m.group(0)))
    if bad_regex:
        r.want("addresses in tracked files", False, "the match against %s failed" % EMAIL_LIST)
    else:
        bad = [x for x in found if not allowed(x[2])]
        for f, i, a in bad:
            r.want("address not allowed: %s:%d:%s" % (f, i, a), False)
        if not bad:
            r.want("addresses in tracked files", True, "%d found, all allowed" % len(found))


def no_third_party(r):
    pats = [l for l in text_lines("scripts/rc-third-party.txt") if l != ""]
    r.want("patterns >= 20 (%d)" % len(pats), len(pats) >= 20)
    try:
        re.compile("|".join("(?:%s)" % p for p in pats) or "(?!)", re.I)
    except re.error as e:
        r.want("matches", False, "the patterns do not compile: %s" % e)
        return
    r.grep0("matches", "|".join("(?:%s)" % p for p in pats) or "(?!)", ".", re.I, exclude=["scripts/rc-third-party.txt"])


PERSONAL_LIST = "scripts/personal-patterns.txt"
# grep -E and Python's re read these two forms alike, so the list means the same to both of its readers.
PERSONAL_FORM = re.compile(r"(?:[^\]\[\\.()*+?{}|^$]|\[[^\]\[\\^]+\])+")


def push_range_messages(spec):
    """The commit messages of OZEN_PUSH_RANGE, (short SHA, line) each; the range's end alone when its start is not an
    ancestor, as for the first push of a branch."""
    start, _, end = spec.partition("..")
    if not end or re.fullmatch("0+", start) or sh(["git", "merge-base", "--is-ancestor", start, end])[1] != 0:
        args = ["-1", end or spec]
    else:
        args = [spec]
    out, status = sh(["git", "log", "--format=%x01%h%n%B"] + args)
    if status != 0:
        return None
    lines, sha = [], None
    for line in out.split("\n"):
        if line.startswith("\x01"):
            sha = line[1:]
            lines.append((sha, None))
        elif sha and line:
            lines.append((sha, line))
    return lines


def public(r):
    rows = [(n, l) for n, l in enumerate(text_lines(PERSONAL_LIST), 1) if l and not l.startswith("#")]
    problems, pats = [], []
    for n, line in rows:
        f = line.split("\t")
        where = "%s:%d" % (PERSONAL_LIST, n)
        if len(f) != 2 or f[0] == "" or f[1] == "":
            problems.append("%s: want REGEX<TAB>REASON" % where)
        elif not PERSONAL_FORM.fullmatch(f[0]):
            problems.append("%s: not literal characters and bracket expressions: %s" % (where, f[0]))
        else:
            try:
                pats.append(re.compile(f[0]))
            except re.error as e:
                problems.append("%s: does not compile: %s" % (where, e))
    if not r.none("lines of " + PERSONAL_LIST, len(rows), problems):
        return
    listed = text_lines(PERSONAL_LIST)
    r.none("lines of the list that a pattern matches", len(listed),
           ["%s:%d:%s" % (PERSONAL_LIST, n, l) for n, l in enumerate(listed, 1) if any(p.search(l) for p in pats)])
    r.grep0("tracked files with a personal path", "|".join("(?:%s)" % p.pattern for p in pats), ".",
            exclude=[PERSONAL_LIST])
    spec = os.environ.get("OZEN_PUSH_RANGE", "")
    if spec:
        lines = push_range_messages(spec)
        if lines is None:
            r.want("commit messages of " + spec, False, "not a range")
            return
        r.none("commit messages of " + spec, len([x for x in lines if x[1] is None]),
               ["%s %s" % x for x in lines if x[1] is not None and any(p.search(x[1]) for p in pats)])



def license_text(r):
    r.ge1("MIT permission", hits("LICENSE-MIT", re.escape("Permission is hereby granted, free of charge")))
    r.ge1("MIT copyright", hits("LICENSE-MIT", r"Copyright \(c\) 2026 atsuki.seo"))
    r.grep0("MIT placeholders", r"<year>|<copyright holders>", "LICENSE-MIT")
    r.ge1("Apache version", hits("LICENSE-APACHE", re.escape("Version 2.0, January 2004")))
    r.ge1("CC BY title", hits("LICENSE-CC-BY-4.0", re.escape("Attribution 4.0 International")))


def readme_license(r):
    r.ge1("code row", hits("README.md", re.escape(
        "| `tools/`, `scripts/`, `spec/coverage/` | MIT OR Apache-2.0 |")))
    r.ge1("docs row", hits("README.md", re.escape("| `docs/`, `plans/` | CC-BY-4.0 |")))
    r.ge1("output sentence", hits("README.md", re.escape(
        "Recipes you write in Ozen and the schedules and IR the compiler produces are yours; the Ozen licenses do not apply to them.")))


def notice(r):
    p = "data/mext-fct-2023/README.md"
    attribution = re.escape("日本食品標準成分表（八訂）増補2023年から引用")
    r.ge1("NOTICE attribution", hits("NOTICE", attribution))
    r.ge1("README attribution", hits(p, attribution))
    r.ge1("Source URL", hits(p, r"^- Source URL: https://www\.mext\.go\.jp/"))
    r.ge1("Retrieved", hits(p, r"^- Retrieved: 20[0-9]{2}-[0-9]{2}-[0-9]{2}$"))
    r.ge1("File", hits(p, r"^- File: [^ ]+\.xlsx$"))
    r.ge1("SHA-256", hits(p, r"^- SHA-256: [0-9a-f]{64}$"))



def agent_settings(r):
    r.ge1("noreply in AGENTS.md", hits("AGENTS.md", re.escape(NOREPLY)))
    try:
        have = sorted(json.loads(rulelib.read(".claude/settings.json", ""))["permissions"]["allow"])
    except (ValueError, KeyError, TypeError) as e:
        have = None
        r.want("allow list", False, "cannot read permissions.allow of .claude/settings.json: %s" % e)
    allow = text_lines("scripts/agent-allow.txt")
    if have is not None:
        r.want("allow list", have == sorted(allow) and have, "%d entries" % len(have))
    rx = re.compile(r"git (push|commit|tag|reset)|(^| )rm |>")
    r.none("writing commands in the allow list", len(allow), [l for l in allow if rx.search(l)])


def setup(r):
    r.grep0("install commands in setup.sh",
            r"\b(sudo|apt(-get)?|brew install|pip3? install|python3? -m pip|npm (install|i|ci)|curl|wget)\b", "scripts/setup.sh")
    for h in ("pre-commit", "pre-push"):
        mode = git_out("ls-files", "-s", ".githooks/" + h)
        r.want("%s executable in git" % h, mode.startswith("100755 "), mode.split(" ")[0])



TAG_CONTEXT = {"github.event_name": "push", "github.ref": "refs/tags/v0.0.0"}
IF_TOKEN = re.compile(r"\s*(?:('(?:[^']|'')*')|(&&|\|\||==|!=|!|\(|\)|,)|([A-Za-z_][\w.]*))")
IF_FUNCS = {"startsWith": lambda a, b: str(a).lower().startswith(str(b).lower()),
            "endsWith": lambda a, b: str(a).lower().endswith(str(b).lower()),
            "contains": lambda a, b: str(b).lower() in str(a).lower(),
            "cancelled": lambda: False, "always": lambda: True, "success": lambda: True, "failure": lambda: False}


def runs_on_tag(cond):
    """Whether a job's if: lets it run on a push of a v* tag; None when the expression is beyond this reader."""
    if cond is None or cond is True:
        return True
    text = str(cond).strip()
    m = re.fullmatch(r"\$\{\{(.*)\}\}", text, re.S)
    text = (m.group(1) if m else text).strip()
    py, pos = [], 0
    while pos < len(text):
        t = IF_TOKEN.match(text, pos)
        if not t:
            return None
        pos = t.end()
        lit, op, name = t.groups()
        if lit is not None:
            py.append(repr(lit[1:-1].replace("''", "'")))
        elif op:
            py.append({"&&": " and ", "||": " or ", "!": " not "}.get(op, op))
        elif name in ("true", "false"):
            py.append(name.capitalize())
        elif name in TAG_CONTEXT:
            py.append(repr(TAG_CONTEXT[name]))
        elif name in IF_FUNCS:
            py.append(name)
        else:
            return None
    try:
        return bool(eval("".join(py), {"__builtins__": {}}, dict(IF_FUNCS)))
    except Exception:
        return None


def tag_chain(jobs):
    """The longest chain of timeout-minutes (GitHub's 360 when unset), following needs, over the jobs that run on a
    v* tag, as (minutes, the jobs of the chain)."""
    on_tag = {j for j, job in jobs.items() if runs_on_tag((job or {}).get("if")) is not False}
    memo = {}

    def walk(j):
        if j not in memo:
            needs = (jobs[j] or {}).get("needs") or []
            best = max((walk(n) for n in ([needs] if isinstance(needs, str) else needs) if n in on_tag), default=(0, []))
            memo[j] = (int((jobs[j] or {}).get("timeout-minutes", 360)) + best[0], best[1] + [j])
        return memo[j]
    return max((walk(j) for j in sorted(on_tag)), default=(0, []))


def workflows(r):
    import yaml
    a, f, c = ".github/workflows/agents.yml", ".github/workflows/release.yml", ".github/workflows/ci.yml"
    r.eq("agents: push trigger", 1, hits(a, r"^  push:"))
    r.eq("agents: pull request trigger", 1, hits(a, r"^  pull_request:"))
    r.grep0("agents: path filters", r"paths(-ignore)?:", a)
    r.eq("agents: full history", 1, hits(a, r"fetch-depth: 0"))
    r.eq("agents: pull request head", 1, hits(a, re.escape("ref: ${{ github.event.pull_request.head.sha || github.sha }}")))
    r.eq("agents: noreply step", 1, hits(a, r"goals\.sh G-REPO-NOREPLY"))
    r.eq("agents: lint and job steps", 2, hits(a, r"goals\.sh --lint$|goals\.sh --job agents$"))
    r.grep0("agents: a step runs check-schedule-age.sh, which the goal G-REPO-SCHEDULE-AGE runs", r"check-schedule-age\.sh", a)
    age = [l.split("\t")[1:5] for l in text_lines("ci/goals.tsv") if l.startswith("G-REPO-SCHEDULE-AGE\t")]
    r.want("G-REPO-SCHEDULE-AGE: one row, gate agents, tier maintainer, tool gh, scripts/check-schedule-age.sh",
           age == [["agents", "maintainer", "gh", "scripts/check-schedule-age.sh"]], age)
    r.eq("agents: push range", 1, hits(a, re.escape("OZEN_PUSH_RANGE: ${{ github.event.pull_request.base.sha || github.event.before }}..${{ github.event.pull_request.head.sha || github.sha }}")))
    r.grep0("agents: generate check step", r"generate --check", a)
    r.grep0("ci: lint step", r"goals\.sh --lint", c)
    r.grep0("OZEN_CI_SKIPS_OK outside the runner, the two scripts that read it and the self-tests", r"OZEN_CI_SKIPS_OK",
            [".github/workflows", "scripts", "ci", ".githooks"],
            exclude=["scripts/goals.py", "scripts/check-selftests.sh", "scripts/run-cli-tests.sh", "scripts/rules_repo.py",
                     "scripts/test-*.sh"])

    def steps(jobs, j):
        return [yaml.safe_dump(st) for st in (jobs.get(j) or {}).get("steps") or []]

    def raw(jobs, j):
        return (jobs.get(j) or {}).get("steps") or []

    d = yaml.safe_load(rulelib.read(c, ""))
    rel = yaml.safe_load(rulelib.read(f, ""))
    ag = yaml.safe_load(rulelib.read(a, ""))
    agents = raw(ag.get("jobs") or {}, "agents")
    lint = [i for i, st in enumerate(agents) if str(st.get("run", "")).strip() == "bash scripts/goals.sh --lint"]
    job = [i for i, st in enumerate(agents) if str(st.get("run", "")).strip() == "bash scripts/goals.sh --job agents"]
    r.want("agents: one lint step, before the job's goals, which read its time from out/goals/lint-time.txt",
           len(lint) == 1 and len(job) == 1 and lint[0] < job[0], "lint %s, job %s" % (lint, job))
    on = d.get("on", d.get(True)) or {}
    push = on.get("push") or {}
    jobs = d.get("jobs") or {}
    r.want("ci: triggers", set(on) == {"push", "pull_request", "schedule", "workflow_dispatch"})
    pr = on.get("pull_request") or {}
    r.want("ci: pull requests into main", pr.get("branches") == ["main"] and pr.get("paths-ignore") == ["plans/**"])
    r.want("ci: push to main and v* tags", push.get("branches") == ["main"] and push.get("tags") == ["v*"])
    r.want("ci: paths-ignore", push.get("paths-ignore") == ["plans/**"])
    r.want("ci: schedule", on.get("schedule") == [{"cron": "0 3 * * 1"}])
    conc = d.get("concurrency") or {}
    r.want("ci: concurrency group", conc.get("group") == "ci-${{ github.ref }}-${{ github.event_name }}-${{ github.event_name == 'push' && 'push' || github.run_id }}"
           and conc.get("cancel-in-progress") is True)
    r.want("ci: actions: read", (d.get("permissions") or {}).get("actions") == "read")
    r.want("linux: digest-linux", any("digest-linux" in s for s in steps(jobs, "linux")))
    up = [st for st in raw(jobs, "linux") if (st.get("with") or {}).get("name") == "digest-linux"]
    r.want("linux: the digest is uploaded whenever its file exists",
           len(up) == 1 and "!cancelled()" in str(up[0].get("if", "")) and "hashFiles('out/digest/digest.txt')" in str(up[0].get("if", "")))
    inp = (((on.get("workflow_dispatch") or {}).get("inputs") or {}).get("fail_job")) or {}
    r.want("ci: input fail_job", inp.get("options") == ["none", "linux", "checks-build"] and inp.get("default") == "none")
    r.want("ci: run-name names fail_job", "fail_job=" in str(d.get("run-name", "")))
    gated = [(j, st) for j in jobs for st in raw(jobs, j) if "inputs.fail_job" in str(st.get("if", ""))]
    r.none("a step of fail_job runs on workflow_dispatch only", len(gated),
           [j for j, st in gated if "github.event_name == 'workflow_dispatch'" not in str(st.get("if", ""))])
    lx = raw(jobs, "linux")
    r.want("linux: the step of fail_job=linux follows the checkout", len(lx) > 1 and "inputs.fail_job == 'linux'" in str(lx[1].get("if", "")))
    ck = raw(jobs, "checks")
    fail_at = [i for i, st in enumerate(ck) if "inputs.fail_job == 'checks-build'" in str(st.get("if", ""))]
    build_at = [i for i, st in enumerate(ck) if "build-core.sh" in str(st.get("run", ""))]
    r.want("checks: the step of fail_job=checks-build comes before the build", len(fail_at) == 1 and bool(build_at) and fail_at[0] < build_at[0])
    chk = "".join(steps(jobs, "checks"))
    needles = ("fetch-depth: 0", "core-gcc-release", "core-clang-release", "goals.sh --job checks")
    r.want("checks: history, builds and goals", all(w in chk for w in needles), of=len(needles))
    r.want("fuzz: timeout-minutes 90", (jobs.get("fuzz") or {}).get("timeout-minutes") == 90)
    r.want("platforms: needs", set((jobs.get("platforms") or {}).get("needs") or []) == {"linux", "ios", "android"})
    r.want("tools: needs every other job", set((jobs.get("tools") or {}).get("needs") or []) == set(jobs) - {"tools"})
    r.want("tools: if", (jobs.get("tools") or {}).get("if") == "${{ !cancelled() }}")
    oom = sorted((j for j in jobs if re.fullmatch(r"oom-[0-9]+", j)), key=lambda j: int(j[4:]))
    shards = [((jobs.get(j) or {}).get("env") or {}).get("OZEN_OOM_SHARD") for j in oom]
    gates = [l.split("\t")[1] for l in text_lines("ci/goals.tsv") if l.startswith("G-CORE-OOM\t")]
    n = len(oom)
    r.want("oom: the jobs oom-1 to oom-N run the shards 1/N to N/N of G-CORE-OOM, and are its gates",
           n >= 1 and oom == ["oom-%d" % k for k in range(1, n + 1)]
           and shards == ["%d/%d" % (k, n) for k in range(1, n + 1)] and bool(gates)
           and all(g.split(",") == oom for g in gates),
           "jobs %s, shards %s, gates %s" % (",".join(oom) or "none", ",".join(map(str, shards)) or "none",
                                             " ".join(gates) or "none"), of=n)
    for j in ("platforms", "tools"):
        r.want(j + ": OZEN_ARTIFACTS", "OZEN_ARTIFACTS" in ((jobs.get(j) or {}).get("env") or {}))
    r.want("android: emulator log under out/", "emulator.log" not in "".join(steps(jobs, "android")).replace("out/emulator.log", ""))
    r.want("release: only v* tags", rel.get("on", rel.get(True)) == {"push": {"tags": ["v*"]}})
    pub = steps(rel.get("jobs") or {}, "publish")
    pub_raw = raw(rel.get("jobs") or {}, "publish")
    made = [i for i, s in enumerate(pub) if "gh release create" in s]
    tag = [i for i, st in enumerate(pub_raw) if "check-release-tag.sh" in str(st.get("run", ""))]
    wait_run = re.compile(r'bash scripts/check-ci-green\.sh --sha "\$GITHUB_SHA" --ref "\$GITHUB_REF" --wait ([0-9]+)')
    waits = [(i, int(m.group(1))) for i, st in enumerate(pub_raw) for m in [wait_run.fullmatch(str(st.get("run", "")).strip())] if m]
    wait = [i for i, _ in waits]
    got = [i for i, st in enumerate(pub_raw) if "download-artifact" in str(st.get("uses", ""))]
    r.want("release: publish waits for the ci.yml run of the tag after the tag check, before the download and the release",
           len(wait) == 1 and bool(tag) and bool(made) and bool(got) and tag[0] < wait[0] < min(got[0], made[0]))
    for j, job in jobs.items():
        if "if" in (job or {}):
            r.want("ci: the if of %s, read on a v* tag" % j, runs_on_tag(job["if"]) is not None, job["if"])
    chain, path = tag_chain(jobs)
    secs = waits[0][1] if len(waits) == 1 else None
    r.want("release: publish's --wait %s >= 60 x %d + 600 for the longest chain of timeout-minutes of ci.yml's jobs on a v* tag"
           % (secs, chain), secs is not None and chain >= 1 and secs >= 60 * chain + 600, " -> ".join(path))
    tm = ((rel.get("jobs") or {}).get("publish") or {}).get("timeout-minutes")
    r.want("release: publish's timeout-minutes %s >= the wait / 60 + 10" % tm,
           secs is not None and isinstance(tm, int) and 60 * tm >= secs + 600)
    ran = [i for i, s in enumerate(pub) if "goals.sh --job publish" in s]
    r.want("release: --job publish after the release", len(made) == 1 and len(ran) == 1 and made[0] < ran[0])
    r.want("release: goals-publish", bool(ran) and any("goals-publish" in s for s in pub[ran[0]:]))
    uploads = [(name, j, st["with"]) for name, wf in (("ci", d), ("release", rel), ("agents", ag))
               for j, job in (wf.get("jobs") or {}).items() for st in (job or {}).get("steps") or []
               if str((st.get("with") or {}).get("name", "")).startswith("goals-")]
    r.none("goals uploads hold out/goals", len(uploads), ["%s: %s: %s" % (n, j, w["name"]) for n, j, w in uploads if w.get("path") != "out/goals"])
    out, status = rulelib.run(["scripts/check-release-tag.sh", "--workflow-first-step", f])
    out_lines = [l for l in out.split("\n") if l.strip()]
    r.want("release: first steps", status == 0 and bool(out_lines) and all(re.fullmatch(r"ok [A-Za-z0-9_-]+", l) for l in out_lines),
           out_lines[-1] if out_lines else "no output", of=len(out_lines))
    r.eq("release: contents: write", 1, hits(f, r"^  contents: write"))
    r.grep0("release: other secrets", r"secrets(?!(?-i:\.GITHUB_TOKEN)\b)(\.[a-z0-9_]+|\[[^]]*\])", f, re.I)
    needs = [m.group(1) for l in text_lines(f) for m in [re.match(r"^    needs: (.*)$", l)] if m]
    r.eq("release: publish waits for every build", "[linux, macos, wasm]", "\n".join(needs))


def lint_budget(r, limit_ms):
    """The time of the lint's one run of this commit, which the lint writes to out/goals/lint-time.txt."""
    path = "out/goals/lint-time.txt"
    text = rulelib.lines(path)
    if not text:
        r.want("%s: missing; scripts/goals.sh --lint writes it" % path, False, of=0)
        return
    m = re.fullmatch(r"lint: ([0-9]+) goals, ([0-9]+) ms", text[1] if len(text) > 1 else "")
    if not m:
        r.want("lint line", False, "'%s'" % (text[1] if len(text) > 1 else ""))
        return
    r.want("%s names HEAD" % path, text[0] == git_out("rev-parse", "HEAD").strip(), text[0])
    r.want("lint goals", True, "%s goals" % m.group(1), of=int(m.group(1)))
    r.want("lint time <= %s ms (%s ms)" % (limit_ms, m.group(2)), int(m.group(2)) <= int(limit_ms))



def rulesync(r):
    outputs = [l for l in text_lines("scripts/agent-outputs.txt") if l != ""]
    r.exits0("generate --check", ["scripts/rulesync.sh", "generate", "--check"])
    sh(["scripts/rulesync.sh", "generate"])
    changed = [l for l in git_out("status", "--porcelain", "--untracked-files=no").split("\n") if l]
    r.none("changes after generate", len(outputs), changed)
    try:
        cfg = json.loads(re.sub(r"(?m)^\s*//.*$", "", rulelib.read("rulesync.jsonc", "")))
        targets = cfg["targets"]
        if not isinstance(targets, dict):
            got = "targets not object form"
        else:
            got = sorted(targets.keys())
        r.eq("targets keys", ["agentsmd", "claudecode", "codexcli", "copilot", "cursor"], got if isinstance(got, list) else [])
        claude = targets.get("claudecode", {}) if isinstance(targets, dict) else {}
        r.want("claudecode includeRoot false", claude.get("rules", {}).get("includeRoot") is False,
               str(claude.get("rules", {})))
        r.eq("cursor features", ["permissions"], targets.get("cursor") if isinstance(targets, dict) else None)
    except (ValueError, KeyError, TypeError) as e:
        r.want("rulesync.jsonc readable", False, str(e))
    r.eq("rule files", 1, len(os.listdir(".rulesync/rules")) if os.path.isdir(".rulesync/rules") else 0)
    r.eq("root rule", 1, hits(".rulesync/rules/overview.md", r"^root: true"))
    untracked = [p for p in outputs if sh(["git", "ls-files", "--error-unmatch", p])[1] != 0]
    r.none("untracked outputs", len(outputs), untracked)
    rows = [l.split() for l in text_lines("toolchain.txt") if l.split()[:1] == ["rulesync"]]
    pins = ["%s %s" % (x[1], x[2]) if len(x) >= 3 else "" for x in rows]
    r.want("rulesync line in toolchain.txt", bool(pins) and all(re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+ npx", p) for p in pins), "; ".join(pins),
           of=len(pins))
    node = [l.split() for l in text_lines("toolchain.txt") if l.split()[:1] == ["node"]]
    ok = False
    if node and len(node[0]) >= 2:
        v = re.match(r"([0-9]+)\.([0-9]+)", node[0][1])
        ok = bool(v) and (int(v.group(1)) > 22 or (int(v.group(1)) == 22 and int(v.group(2)) >= 22))
    r.want("node >= 22.22 for rulesync", ok, node[0][1] if node and len(node[0]) >= 2 else "no node line")



def release_published(r):
    v = (rulelib.read("VERSION", "") or "").rstrip("\n")
    t = "v" + v
    names = sh(["gh", "release", "view", t, "--json", "assets", "--jq", ".assets[].name"])[0].split("\n")
    want_names = re.compile(r"ozen-%s-(linux-x86_64\.tar\.gz|macos-universal\.tar\.gz|wasm\.zip)|SHA256SUMS" % re.escape(v))
    r.eq("assets", 4, sum(1 for n in names if want_names.fullmatch(n)))
    d = "build/release-published"
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    got = "download failed"
    if sh(["gh", "release", "download", t, "-D", d])[1] == 0:
        sums, st = sh(["sha256sum", "-c", "SHA256SUMS"], cwd=d, env=dict(os.environ, LC_ALL="C"))
        n_ok = sum(1 for l in sums.split("\n") if l.endswith(": OK")) if st == 0 else "sha256sum exit %d" % st
        if sh(["tar", "xzf", "ozen-%s-linux-x86_64.tar.gz" % v], cwd=d)[1] == 0:
            ver = sh([os.path.join("ozen-" + v, "bin", "ozen"), "--version"], cwd=d)[0].rstrip("\n")
            got = "%d\n%s" % (n_ok, ver)
        else:
            got = "%d\nunpack failed" % n_ok
    r.eq("downloaded archives", "3\nozen " + v, got)
    sha = git_out("rev-list", "-n", "1", t).strip()
    p = subprocess.run(["gh", "run", "list", "--workflow", "release.yml", "--commit", sha, "--json", "databaseId,conclusion",
                        "--jq", '.[0] | (.databaseId | tostring) + " " + .conclusion'], capture_output=True, text=True)
    run = (p.stdout + p.stderr).rstrip("\n")
    me = os.environ.get("GITHUB_RUN_ID", "")
    # The publish job runs inside this release run, which is still in progress there.
    if me and run.split(" ")[0] == me:
        run = me + " success"
    r.eq("release run", "success", run.split(" ", 1)[1] if " " in run else run)
    p = subprocess.run(["gh", "api", "repos/atsuki-seo/Ozen/contents/reference/ai-guide.md?ref=" + t, "--jq", ".path"],
                       capture_output=True, text=True)
    r.eq("guide at the tag", "reference/ai-guide.md", (p.stdout + p.stderr).rstrip("\n"))



def version(r):
    v = (rulelib.read("VERSION", "") or "").rstrip("\n")
    out, _ = rulelib.run(["build/core-gcc-release/ozen", "--version"])
    r.eq("ozen --version", "ozen " + v, out.rstrip("\n"))
    r.ge1("stdlib version", hits("stdlib/package.ozen", r'^ *version: *"%s"' % re.escape(v)))
    r.grep0("literal ozenVersion in golden outputs", r'"ozenVersion":"[0-9]', "tests/golden")
    r.grep0("literal SARIF tool version in golden outputs", r'"name":"ozen","version":"[0-9]', "tests/golden")
    r.eq("SARIF placeholder", 1, hits("tests/golden/api/sarif-mapping.out", re.escape("{{STD_VERSION}}")))
    r.grep0("literal estimates version in golden outputs and bundle headers",
            r'estimates version=[0-9]|"estimates":\{[^}]*"version":"[0-9]|^ *estimates: *"[0-9]', "tests/golden/*.out")


EST_NOT_DEFINITIONS = ("estimates/package.ozen", "estimates/sources.ozen")
EST_VERSION_RX = re.compile(r'^ *version: *"([0-9]+)\.([0-9]+)\.([0-9]+)"', re.M)


def est_definitions(text):
    out, i, n = [], 0, len(text)
    while i < n:
        c = text[i]
        if c == '"':
            j = i + 1
            while j < n and text[j] != '"':
                j += 2 if text[j] == "\\" else 1
            out.append(text[i:j + 1])
            i = j + 1
        elif text.startswith("//", i):
            j = text.find("\n", i)
            i = n if j < 0 else j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            i = n if j < 0 else j + 2
        elif re.match(r"@source\s*\(", text[i:i + 64]):
            i = text.index("(", i)
            depth = 0
            while i < n:
                if text[i] == '"':
                    i += 1
                    while i < n and text[i] != '"':
                        i += 2 if text[i] == "\\" else 1
                elif text[i] == "(":
                    depth += 1
                elif text[i] == ")":
                    depth -= 1
                    if depth == 0:
                        break
                i += 1
            i += 1
        elif c.isspace():
            while i < n and text[i].isspace():
                i += 1
            out.append(" ")
        else:
            out.append(c)
            i += 1
    return re.sub(r" +", " ", "".join(out)).strip()


def est_version(r):
    tags = git_out("tag", "--merged", "HEAD", "--list", "v*", "--sort=-v:refname").split()
    if not tags:
        r.want("v* tag in HEAD's history", False, "no v* tag; fetch the tags")
        return
    tag = tags[0]

    def defs(paths):
        return [p for p in paths if os.path.dirname(p) == "estimates" and p.endswith(".ozen")
                and p not in EST_NOT_DEFINITIONS]
    here = defs(rulelib.tracked("estimates"))
    there = defs(git_out("ls-tree", "--name-only", tag, "estimates/").split("\n"))
    version = (rulelib.read("VERSION", "") or "").strip()
    if version == tag[1:]:
        r.want("release", True, "VERSION %s is %s's, no release prepared" % (version, tag), of=len(here))
        return
    names = sorted(set(here) | set(there))
    changed = [p for p in names if est_definitions(rulelib.read(p, "") if p in here else "")
               != est_definitions(git_out("show", "%s:%s" % (tag, p)) if p in there else "")]
    m_here = EST_VERSION_RX.search(rulelib.read("estimates/package.ozen", "") or "")
    m_tag = EST_VERSION_RX.search(git_out("show", tag + ":estimates/package.ozen"))
    if not m_here or not m_tag:
        r.want("estimates version", False, "no version in estimates/package.ozen %s" % ("here" if not m_here else "at " + tag),
               of=len(names))
        return
    v_here = tuple(int(x) for x in m_here.groups())
    v_tag = tuple(int(x) for x in m_tag.groups())
    shown = "VERSION %s after %s, estimates %s after %s" % (version, tag, ".".join(map(str, v_here)), ".".join(map(str, v_tag)))
    if changed:
        r.want("estimates version raised with its definitions", v_here > v_tag,
               "%s; changed: %s" % (shown, " ".join(changed)), of=len(names))
    else:
        r.want("estimates version kept with its definitions", v_here == v_tag, shown + "; no definition changed",
               of=len(names))


def tools(r):
    out = r.last("tools", ["scripts/check-tools.sh"], r"tools: ([1-9][0-9]*) checked, 0 mismatched", pick=r"^(mismatch|no such file): ")
    rows = [l.split() for l in text_lines("toolchain.txt") if l.strip() and not l.lstrip().startswith("#")]
    n = sum(1 for f in rows if len(f) < 3 or f[2] == "linux")
    m = re.search(r"^tools: ([0-9]+) checked", out, re.M)
    if n >= 1 and m:
        r.eq("tools count", n, m.group(1))
    else:
        r.want("tools count", False, "rows %d, checked %s" % (n, m.group(1) if m else "none"))


def selftests(r):
    out = r.last("selftests", ["scripts/check-selftests.sh"],
                 r"selftests: ([1-9][0-9]*) scripts, 0 without test, 0 without empty-input, [0-9]+ excused, 0 failed(?:, [0-9]+ skipped)?",
                 pick=r"^(stale|failed|without test|without empty-input|listed but missing|test missing|not executable|unknown CI job|not run in CI): |^scripts/[a-z.-]+:[0-9]+: |^FAIL ")
    last = out.strip().split("\n")[-1] if out.strip() else ""
    m = re.search(r", ([0-9]+) skipped$", last)
    skipped = int(m.group(1)) if m else 0
    n = sum(1 for l in text_lines("scripts/selftests.txt") if not l.lstrip().startswith("#") and len(l.split()) >= 2 and not re.search(r" @[a-z]", l))
    r.ge1("self-tests run here", n - skipped)


def tools_ci(r):
    a = os.environ.get("OZEN_ARTIFACTS", "")
    if not a:
        r.want("OZEN_ARTIFACTS", False, "unset: G-REPO-TOOLS-CI runs in the tools job of ci.yml, on the artifacts of its run")
        return
    names = sh(["gh", "run", "view", os.environ.get("GITHUB_RUN_ID", ""), "--json", "jobs", "-q",
                '.jobs[] | select(.status == "completed" and .conclusion != "skipped") | .name'])[0].split("\n")
    in_ci = set()
    for l in text_lines("ci/jobs.txt"):
        f = l.split()
        if len(f) >= 2 and f[1] == "ci.yml" and f[0] != "tools":
            in_ci.add(f[0])
    ran = [n for n in names if n in in_ci]
    r.ge1("jobs of ci.yml that ran", len(ran))
    r.none("jobs that ran without tools-*", len(ran),
           [j for j in ran if not (os.path.isfile("%s/tools-%s/tools.txt" % (a, j)) and os.path.getsize("%s/tools-%s/tools.txt" % (a, j)) > 0)])
    r.last("ci-tools", ["python3", "-B", "scripts/check-ci-tools.py", "toolchain.txt"] + sorted(glob.glob(a + "/tools-*/tools.txt")),
           r"ci-tools: ([1-9][0-9]*) jobs, 0 mismatched", pick=r"^mismatch: ")


COMMANDS = {
    "spdx": spdx,
    "noreply": noreply,
    "no-third-party": no_third_party,
    "public": public,
    "license-text": license_text,
    "readme-license": readme_license,
    "notice": notice,
    "agent-settings": agent_settings,
    "setup": setup,
    "workflows": workflows,
    "lint-budget": lint_budget,
    "rulesync": rulesync,
    "release-published": release_published,
    "version": version,
    "est-version": est_version,
    "tools": tools,
    "selftests": selftests,
    "tools-ci": tools_ci,
}

if __name__ == "__main__":
    sys.exit(rulelib.main(COMMANDS))
