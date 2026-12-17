# SPDX-License-Identifier: MIT OR Apache-2.0
import argparse
import os
import re
import shlex
import shutil
import subprocess
import sys
import concurrent.futures
import json
import tempfile
import time

TABLE = "ci/goals.tsv"
JOBS = "ci/jobs.txt"
TIERS = ("all", "maintainer")
CONFIGS = "scripts/core-configs.txt"
DETAIL_LINES = int(os.environ.get("OZEN_DETAIL_LINES", "40"))
LINT_TIME = "out/goals/lint-time.txt"
CI_VARIABLES = {"GITHUB_ACTIONS": "true", "CI": "true", "GITHUB_REPOSITORY": "atsuki-seo/Ozen",
                "GITHUB_EVENT_NAME": "push", "OZEN_CI_SKIPS_OK": "1"}


class Check:
    def __init__(self, line, goal, gates, tier, tools, command, passing, pick):
        self.line, self.goal, self.gates, self.tier, self.tools = line, goal, gates, tier, tools
        self.command, self.passing, self.pick = command, passing, pick


def read_jobs():
    jobs = {}
    try:
        for raw in open(JOBS, encoding="utf-8"):
            parts = raw.split()
            if parts and not parts[0].startswith("#") and len(parts) >= 3:
                jobs[parts[0]] = (parts[1], parts[2])
    except OSError:
        pass
    return jobs


def read_table(jobs):
    """The checks of the table in order, and the findings that make every command fail."""
    checks, findings = [], []
    try:
        text = open(TABLE, encoding="utf-8").read()
    except OSError:
        return [], ["%s: missing" % TABLE]
    for i, raw in enumerate(text.split("\n"), 1):
        if not raw.strip() or raw.startswith("#"):
            continue
        f = raw.split("\t")
        where = "%s:%d" % (TABLE, i)
        if len(f) != 7:
            findings.append("%s: want 7 fields, got %d" % (where, len(f)))
            continue
        goal, gates, tier, tools, command, passing, pick = f
        if not re.fullmatch(r"G-[A-Z0-9]+(-[A-Z0-9]+)*", goal):
            findings.append("%s: %r is not a goal ID" % (where, goal))
        gate_list = gates.split(",")
        for g in gate_list:
            if g in ("lint", "lint2", "prepush") or g in jobs:
                continue
            if g.startswith("plan:plans/") and g.endswith(".md"):
                continue
            findings.append("%s: %s: unknown gate %r" % (where, goal, g))
        if tier not in TIERS:
            findings.append("%s: %s: unknown tier %r" % (where, goal, tier))
        tool_list = [] if tools == "-" else tools.split(",")
        if any(not t for t in tool_list):
            findings.append("%s: %s: an empty tool" % (where, goal))
        try:
            argv = shlex.split(command)
        except ValueError as e:
            findings.append("%s: %s: command: %s" % (where, goal, e))
            argv = []
        if not argv:
            findings.append("%s: %s: no command" % (where, goal))
        elif os.path.basename(argv[0]) in ("sh", "bash", "dash", "zsh") and "-c" in argv[1:]:
            findings.append("%s: %s: a shell command line; put it in a script" % (where, goal))
        try:
            rx = re.compile(passing)
            if rx.groups != 1:
                findings.append("%s: %s: the pass pattern has %d groups, want 1 (the count examined)" % (where, goal, rx.groups))
        except re.error as e:
            findings.append("%s: %s: pass pattern: %s" % (where, goal, e))
        if pick != "-":
            try:
                re.compile(pick)
            except re.error as e:
                findings.append("%s: %s: pick pattern: %s" % (where, goal, e))
        checks.append(Check(i, goal, gate_list, tier, tool_list, argv, passing, pick))
    first = {}
    for c in checks:
        key = (tuple(c.gates), c.tier, tuple(c.tools))
        if c.goal in first and first[c.goal][1] != key:
            findings.append("%s:%d: %s: gates, tier or tools differ from line %d" % (TABLE, c.line, c.goal, first[c.goal][0]))
        first.setdefault(c.goal, (c.line, key))
    if not checks and not findings:
        findings.append("%s: no checks" % TABLE)
    return checks, findings


def goals_of(checks):
    order, by = [], {}
    for c in checks:
        if c.goal not in by:
            order.append(c.goal)
            by[c.goal] = []
        by[c.goal].append(c)
    return order, by


def in_ci():
    return os.environ.get("GITHUB_ACTIONS") == "true"


def maintainer():
    given = os.environ.get("OZEN_MAINTAINER")
    if given in ("0", "1"):
        return given == "1"
    out = subprocess.run(["git", "config", "--bool", "ozen.maintainer"], capture_output=True, text=True)
    if out.stdout.strip() == "true":
        return True
    return in_ci() and os.environ.get("GITHUB_REPOSITORY") == "atsuki-seo/Ozen" and \
        os.environ.get("GITHUB_EVENT_NAME") != "pull_request"


def ci_env(base, is_maintainer):
    """The environment of a check run as CI runs it, for --push-local: CI's variables, with the tier the runner
    decided, so that a contributor's clone stays a contributor's."""
    env = dict(base, OZEN_MAINTAINER="1" if is_maintainer else "0", **CI_VARIABLES)
    env.pop("OZEN_SIMULATE_CI", None)
    return env


def read_configs(path):
    """The (NAME, CC) of each configuration of the list, and what is wrong with the list, if anything."""
    configs = []
    try:
        lines = open(path, encoding="utf-8").read().splitlines()
    except OSError as e:
        return [], "%s: %s" % (CONFIGS, e.strerror)
    for i, raw in enumerate(lines, 1):
        if not raw.strip() or raw.startswith("#"):
            continue
        f = raw.split("\t")
        if len(f) != 3 or not all(f):
            return [], "%s:%d: want NAME<TAB>CC<TAB>STD" % (CONFIGS, i)
        configs.append((f[0], f[1]))
    return configs, "" if configs else "%s: no configuration" % CONFIGS


def tool_present(t):
    if t.startswith("py:"):
        return subprocess.run([sys.executable, "-c", "import " + t[3:]], capture_output=True).returncode == 0
    if t.startswith("file:"):
        return os.path.exists(t[5:])
    if t.startswith("env:"):
        return bool(os.environ.get(t[4:]))
    if t == "pinned":
        p = subprocess.run(["scripts/check-tools.sh"], capture_output=True, text=True)
        lines = [l for l in p.stdout.split("\n") if l.strip()]
        return p.returncode == 0 and bool(lines) and re.fullmatch(r"tools: [1-9][0-9]* checked, 0 mismatched", lines[-1]) is not None
    if shutil.which(t) is None:
        return False
    for flag in ("--version", "-version", "-v"):
        try:
            if subprocess.run([t, flag], capture_output=True, stdin=subprocess.DEVNULL, timeout=60).returncode == 0:
                return True
        except (OSError, subprocess.TimeoutExpired):
            pass
    return False


def details(text, pick):
    lines = [l for l in text.split("\n") if l != ""]
    if not lines:
        print("      | (no output)")
        return
    chosen = [l for l in lines if pick != "-" and re.search(pick, l)]
    if not chosen:
        chosen = lines
    for l in chosen[:DETAIL_LINES]:
        print("      | " + l)
    if len(chosen) > DETAIL_LINES:
        print("      | ... %d more" % (len(chosen) - DETAIL_LINES))


class Runner:
    def __init__(self, opts, checks, jobs):
        self.opts, self.jobs = opts, jobs
        self.order, self.by = goals_of(checks)
        self.local = opts.local or bool(opts.job) or opts.lint or os.environ.get("OZEN_GOALS_LOCAL") == "1"
        self.maintainer = maintainer()
        self.env = ci_env(os.environ, self.maintainer) if os.environ.get("OZEN_SIMULATE_CI") == "1" else None

    def run_check(self, c, n, logdir):
        try:
            p = subprocess.run(c.command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                               errors="replace", stdin=subprocess.DEVNULL, env=self.env)
            out, status = p.stdout, p.returncode
        except OSError as e:
            out, status = "%s: %s" % (c.command[0], e), 127
        if logdir:
            with open(os.path.join(logdir, "%s.%d.log" % (c.goal, n)), "w", encoding="utf-8") as fh:
                fh.write(out)
        nonempty = [l for l in out.split("\n") if l.strip()]
        last = nonempty[-1] if nonempty else ""
        m = re.fullmatch(c.passing, last)
        counted = None
        if m and m.group(1) is not None and m.group(1).isdigit():
            counted = int(m.group(1))
        if status == 0 and m and counted is not None and counted >= 1:
            print("ok    %s: %s" % (c.goal, last))
            return True
        why = "got '%s', want /%s/" % (last, c.passing)
        if m and (counted is None or counted < 1):
            why = "got '%s': it examined nothing" % last
        if status != 0:
            why += " (exit %d)" % status
        print("FAIL  %s: %s" % (c.goal, why))
        details(out, c.pick)
        return False

    def ci_jobs_of(self, goal):
        return [g for g in self.by[goal][0].gates if g in self.jobs]

    def run_goal(self, goal, skip_missing, logdir):
        """'pass', 'fail', 'skip:TOOLS' or 'maintainer', with the lines of the goal printed."""
        checks = self.by[goal]
        head = checks[0]
        if head.tier == "maintainer" and not self.maintainer:
            return "maintainer"
        if not self.local and not in_ci():
            jobs = self.ci_jobs_of(goal)
            if jobs:
                failed = sum(self.ci_result(goal, job) != "pass" for job in jobs)
                return "pass" if failed == 0 else "fail:%d" % failed
        missing = [t for t in head.tools if not tool_present(t)]
        if missing:
            if skip_missing:
                return "skip:" + " ".join(missing)
            for t in missing:
                print("FAIL  need: %s missing" % t)
            return "fail:%d" % len(checks)
        failed = sum(0 if self.run_check(c, n, logdir) else 1 for n, c in enumerate(checks, 1))
        return "pass" if failed == 0 else "fail:%d" % failed

    def ci_result(self, goal, job):
        run = job_run(job, self.jobs)
        if not run:
            print("FAIL  %s runs in CI job %s, and no successful run of it covers HEAD (gh workflow run ci.yml, or --local)"
                  % (goal, job))
            return "fail:1"
        results = artifact(run, "goals-" + job)
        got = ""
        try:
            for line in open(os.path.join(results, job + ".txt"), encoding="utf-8"):
                if line.split()[:1] == [goal]:
                    got = line.strip()
        except OSError:
            pass
        if got == goal + " pass":
            print("ok    %s in CI job %s, run %s" % (goal, job, run))
            return "pass"
        print("FAIL  %s in CI job %s, run %s: got '%s'" % (goal, job, run, got))
        return "fail:1"


def base_tools_present(here):
    path = os.path.join(here, "base-tools.txt")
    if not os.path.isfile(path):
        print("need: %s missing" % path)
        return False
    ok = True
    for raw in open(path, encoding="utf-8"):
        if raw.startswith("#") or not raw.strip():
            continue
        t = raw.split("\t")[0].strip()
        if shutil.which(t) is None:
            print("need: base tool %s missing" % t)
            ok = False
    return ok


def run_ids(runner, ids, opts, tier2=(), results=None, logdir=None):
    """The exit status, and the number of goals that ran (passed or failed)."""
    status = 0
    passed = 0
    ran = 0
    left = 0
    for goal in ids:
        skip_missing = opts.skip_missing
        if goal in tier2:
            if in_ci():
                left += 1
                continue
            skip_missing = True
        if not opts.summary:
            print("== " + goal)
        if opts.summary:
            saved = sys.stdout
            sys.stdout = open(os.devnull, "w")
        try:
            st = runner.run_goal(goal, skip_missing, logdir)
        finally:
            if opts.summary:
                sys.stdout.close()
                sys.stdout = saved
        n = len(runner.by[goal])
        if st == "maintainer":
            print("%s maintainer" % goal if opts.summary else "goal %s: not run (the maintainer's rule)" % goal)
            if results:
                results.write("%s maintainer\n" % goal)
            continue
        if st.startswith("skip:"):
            print("%s skipped" % goal if opts.summary else "goal %s: skipped (need %s)" % (goal, st[5:]))
            continue
        ran += 1
        if st == "pass":
            passed += 1
            print("%s pass" % goal if opts.summary else "goal %s: pass (%d checks)" % (goal, n))
        else:
            status = 1
            failed = st.split(":")[1] if ":" in st else str(n)
            print("%s fail" % goal if opts.summary else "goal %s: FAIL (%s of %d checks)" % (goal, failed, n))
        if results:
            results.write("%s %s\n" % (goal, "pass" if st == "pass" else "fail"))
    if tier2 and in_ci():
        print("tier 2: %d goals, run by their jobs" % left)
    if passed == 0 and status == 0 and not (tier2 and in_ci() and left):
        print("goals: no goal passed")
        status = 1
    return status, ran


def write_lint_time(ran, ms):
    """The lint's last line, kept with HEAD's SHA for G-REPO-LINT-BUDGET, which reads it instead of running the lint."""
    line = "lint: %d goals, %d ms" % (ran, ms)
    head = subprocess.run(["git", "rev-parse", "HEAD"], capture_output=True, text=True).stdout.strip()
    os.makedirs(os.path.dirname(LINT_TIME), exist_ok=True)
    with open(LINT_TIME, "w", encoding="utf-8") as fh:
        fh.write("%s\n%s\n" % (head, line))
    print(line)


def gh_json(args):
    p = subprocess.run(["gh"] + args, capture_output=True, text=True)
    if p.returncode != 0:
        return None
    try:
        return json.loads(p.stdout)
    except ValueError:
        return None


def ci_ignored():
    out, on = [], False
    for raw in open(".github/workflows/ci.yml", encoding="utf-8"):
        line = raw.rstrip("\n")
        if line == "    paths-ignore:":
            on = True
        elif on and line.startswith("      - "):
            out.append(":(exclude,glob)" + line[8:])
        elif not line.lstrip().startswith("#"):
            on = False
    return out


def ci_covering():
    """HEAD and its ancestors back to the newest commit that a CI run of HEAD would not skip."""
    base = subprocess.run(["git", "log", "-1", "--format=%H", "HEAD", "--", "."] + ci_ignored(),
                          capture_output=True, text=True).stdout.strip()
    if not base:
        return []
    shas = subprocess.run(["git", "rev-list", base + "..HEAD"], capture_output=True, text=True).stdout.split()
    return shas + [base]


def job_run(job, jobs):
    """The newest successful run of the workflow of JOB that covers HEAD and whose JOB succeeded."""
    wf = jobs.get(job, ("", ""))[0]
    if not wf:
        return ""
    runs = gh_json(["run", "list", "--workflow", wf, "-L", "200", "--json", "databaseId,headSha,status,conclusion,event"])
    if not runs:
        return ""
    done = [r for r in runs if r.get("status") == "completed"]
    if wf == "agents.yml":
        head = subprocess.run(["git", "rev-parse", "HEAD"], capture_output=True, text=True).stdout.strip()
        ids = [r["databaseId"] for r in done if r["headSha"] == head and r["conclusion"] == "success" and r["event"] == "push"]
    elif wf == "release.yml":
        ids = [r["databaseId"] for r in done if r["conclusion"] == "success"][:1]
    else:
        ids = [r["databaseId"] for sha in ci_covering() for r in done if r["headSha"] == sha]
    for rid in ids:
        view = gh_json(["run", "view", str(rid), "--json", "jobs"]) or {}
        if any(j.get("name") == job and j.get("conclusion") == "success" for j in view.get("jobs", [])):
            return str(rid)
    return ""


def artifact(run, name):
    d = os.path.join("build", "ci", run, name)
    if not os.path.isdir(d):
        if subprocess.run(["gh", "run", "download", run, "-n", name, "-D", d], capture_output=True).returncode != 0:
            shutil.rmtree(d, ignore_errors=True)
    return d


def push_local(runner, opts, here):
    """The push class here: the four builds in a worktree of HEAD, the lint with the push range, which writes the
    lint's time that G-REPO-LINT-BUDGET reads, then each push-class goal and the self-tests of the gate and wasm
    jobs, and last G-CORE-SPEED alone, so that nothing shares its CPUs while it times. Each check and self-test runs with CI's variables; the child runners get only OZEN_SIMULATE_CI, so their
    own choices (the tier, --skip-missing, the lint2 goals) stay this machine's."""
    goals = [g for g in runner.order
             if any(runner.jobs.get(x, ("", ""))[1] == "push" for x in runner.by[g][0].gates if x in runner.jobs)]
    if not goals:
        print("push-local: no push-class goal in %s" % TABLE)
        return 1
    w = tempfile.mkdtemp()
    t = os.path.join(w, "tree")
    logs = os.path.join(w, "logs")
    os.makedirs(logs)
    if subprocess.run(["git", "worktree", "add", "-q", "--detach", t, "HEAD"]).returncode != 0:
        print("push-local: cannot add a worktree of HEAD")
        shutil.rmtree(w, ignore_errors=True)
        return 1
    n = p = f = 0
    notrun = []
    env = dict(os.environ, OZEN_GOALS_LOCAL="1", OZEN_SIMULATE_CI="1")

    def report(name, st, log):
        nonlocal n, p, f
        if st == "pass":
            n += 1
            p += 1
            print("pass " + name)
        elif st == "maintainer":
            notrun.append("not run: %s (the maintainer's rule)" % name)
        elif st.startswith("skip:"):
            notrun.append("not run: %s (need %s)" % (name, st[5:]))
        else:
            n += 1
            f += 1
            print("FAIL " + name)
            shown = [l for l in open(log, encoding="utf-8", errors="replace").read().split("\n")
                     if re.match(r"^(FAIL|      \| |need: |failed: |skip: )", l)]
            for l in shown[:40]:
                print(l)

    def goal_status(goal, log):
        last = ""
        for l in open(log, encoding="utf-8", errors="replace"):
            if l.startswith("goal %s: " % goal):
                last = l.strip()
        if last.startswith("goal %s: pass " % goal):
            return "pass"
        if last == "goal %s: not run (the maintainer's rule)" % goal:
            return "maintainer"
        m = re.match(r"goal \S+: skipped \(need (.*)\)$", last)
        return "skip:" + m.group(1) if m else "fail"

    def run_one(goal):
        log = os.path.join(logs, goal + ".log")
        with open(log, "w") as fh:
            subprocess.run([os.path.join(t, "scripts", "goals.sh"), "--root", t, "--local", "--skip-missing", goal],
                           cwd=t, stdout=fh, stderr=subprocess.STDOUT, env=env)
        return goal, log

    try:
        configs, bad = read_configs(os.path.join(t, CONFIGS))
        if bad:
            n += 1
            f += 1
            print("FAIL build: %s" % bad)
        for c, cc in configs:
            if not tool_present(cc):
                notrun.append("not run: build %s (need %s)" % (c, cc))
                continue
            log = os.path.join(logs, "build-%s.log" % c)
            with open(log, "w") as fh:
                ok = subprocess.run(["scripts/build-configs.sh", t, c], cwd=t, stdout=fh, stderr=subprocess.STDOUT).returncode == 0
            if ok:
                print("built " + c)
            else:
                n += 1
                f += 1
                print("FAIL build " + c)
                for l in open(log, encoding="utf-8", errors="replace").read().split("\n")[-20:]:
                    print("      | " + l)
        log = os.path.join(logs, "lint.log")
        with open(log, "w") as fh:
            st = subprocess.run(["scripts/goals.sh", "--root", t, "--lint"], cwd=t, stdout=fh, stderr=subprocess.STDOUT,
                                env=dict(env, OZEN_PUSH_RANGE="origin/main..HEAD")).returncode
        report("lint", "pass" if st == 0 else "fail", log)
        for l in open(log, encoding="utf-8", errors="replace"):
            m = re.match(r"^goal (G-[A-Z0-9-]+): (?:skipped \((need .*)\)|not run \((the maintainer's rule)\))$",
                         l.strip())
            if m:
                notrun.append("not run: %s in the lint (%s)" % (m.group(1), m.group(2) or m.group(3)))
        if "G-CORE-BUILD" in goals:
            g, log = run_one("G-CORE-BUILD")
            report(g, goal_status(g, log), log)
        rest = [g for g in goals if g not in ("G-CORE-BUILD", "G-CORE-SPEED")]
        with concurrent.futures.ThreadPoolExecutor(max_workers=max(1, opts.j)) as pool:
            done = list(pool.map(run_one, rest))
        for g, log in done:
            report(g, goal_status(g, log), log)
        for job in ("gate", "wasm"):
            log = os.path.join(logs, "selftests-%s.log" % job)
            with open(log, "w") as fh:
                st = subprocess.run(["scripts/check-selftests.sh", "--job", job], cwd=t, stdout=fh,
                                    stderr=subprocess.STDOUT, env=ci_env(env, runner.maintainer)).returncode
            report("self-tests of " + job, "pass" if st == 0 else "fail", log)
            for l in open(log, encoding="utf-8", errors="replace"):
                parts = l.split(None, 2)
                if parts[:1] == ["skip:"] and len(parts) == 3:
                    notrun.append("not run: self-test %s of %s %s" % (parts[1], job, parts[2].strip()))
        if "G-CORE-SPEED" in goals:
            g, log = run_one("G-CORE-SPEED")
            report(g, goal_status(g, log), log)
    finally:
        subprocess.run(["git", "worktree", "remove", "--force", t], capture_output=True)
        shutil.rmtree(w, ignore_errors=True)
    print("push-local: %d goals, %d passed, %d failed, %d not run" % (n, p, f, len(notrun)))
    for line in notrun:
        print(line)
    return 0 if f == 0 and n >= 1 else 1


def main(argv=None):
    start = time.monotonic()
    ap = argparse.ArgumentParser(prog="scripts/goals.sh")
    ap.add_argument("--root")
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--summary", action="store_true")
    ap.add_argument("--local", action="store_true")
    ap.add_argument("--job")
    ap.add_argument("--lint", action="store_true")
    ap.add_argument("--push-local", action="store_true")
    ap.add_argument("--prepush", action="store_true")
    ap.add_argument("-j", type=int, default=8)
    ap.add_argument("--skip-missing", action="store_true")
    ap.add_argument("ids", nargs="*")
    opts = ap.parse_args(argv)
    here = os.path.dirname(os.path.abspath(__file__))
    sys.path.insert(0, here)
    if opts.skip_missing and in_ci():
        print("goals: --skip-missing is not for CI")
        return 2
    root = opts.root or subprocess.run(["git", "rev-parse", "--show-toplevel"], capture_output=True,
                                       text=True).stdout.strip()
    try:
        os.chdir(root)
    except OSError:
        print("goals: no folder %s" % root)
        return 2
    jobs = read_jobs()
    checks, findings = read_table(jobs)
    if findings:
        for f in findings:
            print(f)
        return 1
    runner = Runner(opts, checks, jobs)
    if opts.list:
        print("\n".join(runner.order))
        return 0
    if opts.push_local:
        return push_local(runner, opts, here)
    results = None
    logdir = None
    tier2 = ()
    if opts.job:
        if opts.job not in jobs:
            print("unknown CI job: %s" % opts.job, file=sys.stderr)
            return 2
        ids = [g for g in runner.order if opts.job in runner.by[g][0].gates]
        logdir = os.path.join("out", "goals", opts.job)
        shutil.rmtree(logdir, ignore_errors=True)
        os.makedirs(logdir)
        results = open(os.path.join("out", "goals", opts.job + ".txt"), "w", encoding="utf-8")
    elif opts.lint:
        ids = [g for g in runner.order if {"lint", "lint2"} & set(runner.by[g][0].gates)]
        tier2 = {g for g in ids if "lint2" in runner.by[g][0].gates}
    else:
        ids = opts.ids
        if opts.prepush:
            rows = [g for g in runner.order if "prepush" in runner.by[g][0].gates]
            if not rows:
                print("goals: no goal has the gate prepush")
                return 1
            ids = rows + [g for g in dict.fromkeys(ids) if g not in rows]
        unknown = [g for g in ids if g not in runner.by]
        if unknown:
            print("unknown goal: %s" % " ".join(unknown), file=sys.stderr)
            return 2
    if not ids:
        ap.print_usage(sys.stderr)
        return 2
    if runner.local:
        os.environ["OZEN_GOALS_LOCAL"] = "1"
    if (opts.job or opts.lint) and not base_tools_present(here):
        return 1
    sys.stdout.flush()
    try:
        status, ran = run_ids(runner, ids, opts, tier2, results, logdir)
    finally:
        if results:
            results.close()
    if opts.lint:
        write_lint_time(ran, int((time.monotonic() - start) * 1000))
    return status


if __name__ == "__main__":
    sys.stdout.reconfigure(line_buffering=True)
    sys.exit(main())
