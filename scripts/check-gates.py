#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

import argparse
import os
import re
import subprocess
import sys

TOOLS = ["node", "npx", "cmake", "ctest", "gh", "gcc", "clang", "swiftc", "javac", "java", "emcc", "emcmake",
         "nm", "objdump", "unzip", "google-chrome", "adb", "xcodebuild", "xcrun"]
MODULES = ["yaml", "jsonschema", "openpyxl"]
CLASSES = ("push", "schedule", "tag")
SCHEDULE_IF = ("github.event_name == 'schedule' || github.event_name == 'workflow_dispatch' || "
               "startsWith(github.ref, 'refs/tags/v')")
SCRIPT_PATH = r"((?:scripts|tools|bindings|renderers/tools|tests/samples|tests/props|\.githooks)/[\w./-]*\w)"
CALLED = re.compile(r"(?:^|[;&|(`]|\$\(|\bthen\b|\bdo\b|\belse\b)\s*[\"']?(?:(?:bash|sh|python3|node|exec)(?:\s+-[A-Za-z]+)*\s+[\"']?)?"
                    + SCRIPT_PATH + r"(?![\w./-])", re.M)
PLAN_TAG = re.compile(r"(?<![\w-])(plan-start|refresh-start|es-start)(?![\w-])")
REVISION_TAG = re.compile(r"(?<![\w./-])(rewrite-[\w-]+|mixture-[\w-]+|[a-z][a-z0-9]*(?:-[a-z0-9]+)*-(?:start|end))(?![\w-])")
PLAN_PATH = "plans/"


class Repo:
    def __init__(self, root):
        self.root = root
        out = subprocess.run(["git", "-C", root, "ls-files", "-s", "-z"], capture_output=True, text=True)
        self.modes = {}
        for entry in out.stdout.split("\0"):
            if entry:
                meta, path = entry.split("\t", 1)
                self.modes[path] = meta.split()[0]
        self.tracked = set(self.modes)

    def is_script(self, rel):
        return rel in self.tracked and (rel.endswith((".sh", ".py", ".mjs")) or self.modes[rel] == "100755")

    def path(self, rel):
        return os.path.join(self.root, rel)

    def read(self, rel):
        try:
            with open(self.path(rel), encoding="utf-8", errors="replace") as f:
                return f.read()
        except OSError:
            return None

    def lines(self, rel):
        text = self.read(rel)
        return [] if text is None else text.split("\n")


def data_lines(repo, rel):
    for i, line in enumerate(repo.lines(rel), 1):
        s = line.strip()
        if s and not s.startswith("#"):
            yield i, s


class Goals:
    def __init__(self, repo):
        self.functions = {}
        self.assignments = {}
        name = None
        body = []
        for line in repo.lines("scripts/goals.sh"):
            if name is None:
                m = re.match(r"^([A-Za-z_][\w-]*)\(\)\s*\{\s*$", line)
                if m:
                    name, body = m.group(1), []
                    continue
                m = re.match(r"^([A-Za-z_]\w*)=(.*)$", line)
                if m:
                    self.assignments[m.group(1)] = m.group(2)
            elif re.match(r"^\}\s*$", line):
                self.functions[name] = body
                name = None
            else:
                body.append(line)
        self.goals = {f[len("goal_"):].replace("_", "-"): f for f in self.functions if f.startswith("goal_G_")}

    def body(self, goal):
        return self.functions[self.goals[goal]]

    def helpers(self, goal):
        seen = []
        todo = [self.goals[goal]]
        while todo:
            text = "\n".join(self.functions[todo.pop()])
            for f in self.functions:
                if f.startswith("goal_") or f in seen:
                    continue
                if re.search(r"(?<![\w-])" + re.escape(f) + r"(?![\w-])", text):
                    seen.append(f)
                    todo.append(f)
        return seen

    def text(self, goal):
        parts = ["\n".join(self.body(goal))]
        parts += ["\n".join(self.functions[h]) for h in self.helpers(goal)]
        return "\n".join(parts)


def plan_goals(repo):
    out = {}
    for _, s in data_lines(repo, "scripts/plan-goals.txt"):
        out[s.split()[0]] = s
    return out


def standing(repo, goals):
    exempt = plan_goals(repo)
    return [g for g in sorted(goals.goals) if g not in exempt]


def strip_comments(text):
    return "\n".join(line for line in text.split("\n") if not line.lstrip().startswith("#"))


def called_scripts(repo, text, base=None):
    found = []
    for m in CALLED.finditer(strip_comments(text)):
        p = m.group(1)
        if repo.is_script(p) and p not in found:
            found.append(p)
    if base is not None:
        for m in re.finditer(r"\$(?:here|\{here\})/([\w./-]*\w)", text):
            p = os.path.normpath(os.path.join(base, m.group(1)))
            if repo.is_script(p) and p not in found:
                found.append(p)
    for m in re.finditer(r"-m\s+(\w+(?:\.\w+)+)", text):
        parts = m.group(1).split(".")
        while len(parts) > 1:
            p = "/".join(parts) + ".py"
            if repo.is_script(p):
                if p not in found:
                    found.append(p)
                break
            parts.pop()
    return found


def selftest_commands(repo):
    out = []
    for _, s in data_lines(repo, "scripts/selftests.txt"):
        parts = s.split(None, 1)
        if len(parts) < 2 or parts[1].startswith("@"):
            continue
        out.append(parts[1])
    return out


def goal_sources(repo, goals, goal):
    text = goals.text(goal)
    sources = [(None, text)]
    seen = set()

    def add_scripts(t, base=None):
        for p in called_scripts(repo, t, base):
            if p not in seen and p != "scripts/goals.sh":
                seen.add(p)
                sources.append((p, repo.read(p) or ""))

    add_scripts(text)
    if goal == "G-REPO-SELFTESTS":
        for cmd in selftest_commands(repo):
            sources.append(("scripts/selftests.txt", cmd))
            before = set(seen)
            add_scripts(cmd)
            for p in sorted(seen - before):
                add_scripts(repo.read(p) or "", os.path.dirname(p))
    return sources


# ---------------------------------------------------------------- workflows

class Workflow:
    def __init__(self, repo, name):
        self.name = name
        self.lines = repo.lines(".github/workflows/" + name)
        self.exists = repo.read(".github/workflows/" + name) is not None
        self.jobs = {}
        self.on = []
        self.top = []
        section = None
        job = None
        for line in self.lines:
            if re.match(r"^\S", line):
                section = line.split(":")[0].strip()
                job = None
                self.top.append(line)
                continue
            if section == "on":
                self.on.append(line)
            elif section == "permissions":
                self.top.append(line)
            elif section == "jobs":
                m = re.match(r"^  ([\w-]+):\s*$", line)
                if m:
                    job = m.group(1)
                    self.jobs[job] = []
                elif job is not None:
                    self.jobs[job].append(line)

    def triggers(self):
        return [m.group(1) for m in (re.match(r"^  ([\w-]+):", line) for line in self.on) if m]

    def pushes_main(self):
        text = "\n".join(self.on)
        m = re.search(r"^  push:\s*\n((?:    .*\n?)*)", text, re.M)
        return bool(m and re.search(r"branches:\s*\[\s*'?main'?\s*\]|branches:\s*\n\s*- '?main'?", m.group(1)))

    def only_v_tags(self):
        if self.triggers() != ["push"]:
            return False
        text = "\n".join(self.on)
        return bool(re.search(r"tags:\s*\[\s*'v\*'\s*\]", text)) and "branches" not in text

    def job_if(self, job):
        for line in self.jobs[job]:
            m = re.match(r"^    if:\s*(.*?)\s*$", line)
            if m:
                return m.group(1)
        return None

    def steps(self, job):
        steps = []
        for line in self.jobs[job]:
            if re.match(r"^      - ", line):
                steps.append([line])
            elif steps and (line.startswith("        ") or not line.strip()):
                steps[-1].append(line)
        return ["\n".join(s) for s in steps]


def read_jobs(repo, findings):
    jobs = []
    seen = set()
    for i, s in data_lines(repo, "ci/jobs.txt"):
        parts = s.split()
        where = "ci/jobs.txt:%d:" % i
        if len(parts) != 3:
            findings.append("%s want JOB WORKFLOW CLASS, got %d fields" % (where, len(parts)))
            continue
        job, wf, cls = parts
        if cls not in CLASSES:
            findings.append("%s class %s is not one of %s" % (where, cls, ", ".join(CLASSES)))
        if repo.read(".github/workflows/" + wf) is None:
            findings.append("%s workflow %s is not in .github/workflows/" % (where, wf))
        if job in seen:
            findings.append("%s job %s is repeated" % (where, job))
        seen.add(job)
        jobs.append((i, job, wf, cls))
    return jobs


def cmd_lists(repo):
    findings = []
    goals = Goals(repo)
    known = set(goals.goals)
    where = {}
    lint = [s for _, s in data_lines(repo, "scripts/lint.txt") if s.startswith("G-")]
    for g in lint:
        where.setdefault(g, []).append("scripts/lint.txt")
    ci_lines = []
    for i, s in data_lines(repo, "ci/goals.txt"):
        parts = s.split()
        if len(parts) != 2:
            findings.append("ci/goals.txt:%d: want JOB GOAL, got %d fields" % (i, len(parts)))
            continue
        ci_lines.append((i, parts[0], parts[1]))
        where.setdefault(parts[1], []).append("ci/goals.txt")
    for i, s in data_lines(repo, "scripts/plan-goals.txt"):
        parts = s.split()
        if len(parts) != 2:
            findings.append("scripts/plan-goals.txt:%d: want GOAL PLAN-FILE, got %d fields" % (i, len(parts)))
            continue
        g, plan = parts
        where.setdefault(g, []).append("scripts/plan-goals.txt")
        if not plan.startswith(PLAN_PATH) or plan not in repo.tracked:
            findings.append("%s: plan file %s is not a tracked file under %s" % (g, plan, PLAN_PATH))
    for g in sorted(where):
        if g not in known:
            findings.append("%s: not a goal of scripts/goals.sh (%s)" % (g, ", ".join(where[g])))
    for g in sorted(known):
        n = len(where.get(g, []))
        if n == 0:
            findings.append("%s: in no list" % g)
        elif n > 1:
            findings.append("%s: in %d lists (%s)" % (g, n, ", ".join(where[g])))

    jobs = read_jobs(repo, findings)
    job_names = {j for _, j, _, _ in jobs}
    ci_jobs = []
    for i, job, g in ci_lines:
        if job not in job_names:
            findings.append("ci/goals.txt:%d: job %s is not in ci/jobs.txt" % (i, job))
        if job not in ci_jobs:
            ci_jobs.append(job)
    for job in ci_jobs:
        first = [g for _, j, g in ci_lines if j == job]
        if "G-CORE-BUILD" in first and first[0] != "G-CORE-BUILD":
            findings.append("G-CORE-BUILD: not the first goal of job %s" % job)

    workflows = {}
    for _, job, wf, cls in jobs:
        if wf not in workflows:
            workflows[wf] = Workflow(repo, wf)
        w = workflows[wf]
        if job not in w.jobs:
            findings.append("ci/jobs.txt:%d: job %s is not a job of %s" % ([i for i, j, _, _ in jobs if j == job][0], job, wf))
            continue
        cond = w.job_if(job)
        if cls == "push":
            if not w.pushes_main():
                findings.append("%s: class push, but %s does not start on a push to main" % (job, wf))
            if cond is not None and cond != "${{ !cancelled() }}":
                findings.append("%s: class push, but the job has if: %s" % (job, cond))
        elif cls == "schedule":
            if cond != SCHEDULE_IF:
                findings.append("%s: class schedule, but the job has if: %s" % (job, cond))
        elif cls == "tag":
            if not w.only_v_tags():
                findings.append("%s: class tag, but %s starts on more than a push of v* tags" % (job, wf))
        if job in ci_jobs:
            text = "\n".join(w.jobs[job])
            if not re.search(r"scripts/goals\.sh --job %s(?![\w-])" % re.escape(job), text):
                findings.append("%s: no step runs scripts/goals.sh --job %s" % (job, job))
            if not re.search(r"name:\s*goals-%s\s*$" % re.escape(job), text, re.M):
                findings.append("%s: no artifact goals-%s" % (job, job))
    for wf in ("ci.yml", "agents.yml"):
        w = workflows.get(wf) or Workflow(repo, wf)
        for job in w.jobs:
            if not any(j == job and f == wf for _, j, f, _ in jobs):
                findings.append("%s: job %s is not in ci/jobs.txt" % (wf, job))
    return len(goals.goals), "goals", findings


# ---------------------------------------------------------------- nonempty

def statements(body):
    out = []
    cur = ""
    depth = 0
    for line in body:
        cur = cur + "\n" + line if cur else line
        bare = re.sub(r"'[^']*'", "", line)
        depth += bare.count("(") - bare.count(")")
        if line.rstrip().endswith("\\") or depth > 0:
            continue
        out.append(cur)
        cur = ""
        depth = 0
    if cur:
        out.append(cur)
    return out


def first_count(pattern):
    for m in re.finditer(r"\[1-9\]\[0-9\][*+]|\[0-9\]\+", pattern):
        tok = m.group(0)
        if tok.startswith("[1-9]"):
            return tok
        before = pattern[:m.start()]
        after = pattern[m.end():]
        if before.endswith("[1-9]") or before.endswith("\\.") or after.startswith("\\.") or after.startswith("."):
            continue
        return tok
    return None


def grep_counted(st):
    for m in re.finditer(r"git grep", st):
        w = re.search(r"\|\s*wc -l", st[m.end():])
        if not w:
            continue
        seg = st[m.end():m.end() + w.start()]
        if re.search(r"&&|\|\||(?<!\\)\n|\bdone\b", seg):
            continue
        return True
    return False


def zero_exceptions(repo, findings):
    out = {}
    for i, line in enumerate(repo.lines("scripts/zero-count-exceptions.txt"), 1):
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        parts = line.split("\t")
        if len(parts) != 3 or not parts[2].strip():
            findings.append("scripts/zero-count-exceptions.txt:%d: want GOAL<TAB>LABEL<TAB>REASON" % i)
            continue
        out[(parts[0], parts[1])] = i
    return out


def cmd_nonempty(repo):
    findings = []
    goals = Goals(repo)
    exc = zero_exceptions(repo, findings)
    used = set()
    names = standing(repo, goals)
    for g in names:
        for st in statements(goals.body(g)):
            for m in re.finditer(r"want_re\s+\"([^\"]*)\"\s+(?:'([^']*)'|\"((?:[^\"\\]|\\.)*)\")", st):
                label, pattern = m.group(1), m.group(2) if m.group(2) is not None else m.group(3)
                if first_count(pattern) == "[0-9]+":
                    if (g, label) in exc:
                        used.add((g, label))
                    else:
                        findings.append('%s: want_re "%s": the first count is [0-9]+' % (g, label))
            m = re.match(r"\s*want_eq\s+\"([^\"]*)\"\s+0\s", st)
            if m and grep_counted(st):
                findings.append('%s: want_eq "%s": git grep | wc -l compared with 0; use want_grep0' % (g, m.group(1)))
    for key, i in sorted(exc.items(), key=lambda kv: kv[1]):
        if key not in used:
            findings.append("scripts/zero-count-exceptions.txt:%d: %s %s is not a [0-9]+ count of a goal" % (i, key[0], key[1]))
    return len(names), "goals", findings


# ---------------------------------------------------------------- need

def shell_uses(text, tool):
    pat = r"(?:(?<=:-)|(?<![\w./-]))" + re.escape(tool) + r"(?![\w.:/=-])"
    return re.search(pat, strip_comments(text)) is not None


def literal_uses(text, tool):
    call = r"(?:subprocess\.\w+|Popen|check_output|check_call|spawn\w*|exec\w*|which)\(\s*\[?\s*[\"']"
    return re.search(call + re.escape(tool) + r"[\"'\s]", strip_comments(text)) is not None


def uses_tool(origin, text, tool):
    if origin is not None and origin.endswith((".py", ".mjs")):
        return literal_uses(text, tool)
    return shell_uses(text, tool)


def imports(text, module):
    return re.search(r"^\s*(?:import|from)\s+" + module + r"\b", text, re.M) is not None


def declared(body, word):
    out = set()
    for line in body:
        m = re.match(r"^\s*" + word + r"\s+([^;#]*)", line)
        if m:
            out.update(m.group(1).split())
    return out


def fakes(text):
    out = set()
    for t in TOOLS:
        if re.search(r"(?:>|ln\s+-s\S*\s+\S+)\s*[\"']?[^\s\"'<>]*/" + re.escape(t) + r"[\"']?(?=\s|$)", text, re.M):
            out.add(t)
    return out


def need_exceptions(repo, findings):
    out = {}
    for i, line in enumerate(repo.lines("scripts/need-exceptions.txt"), 1):
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        parts = line.split("\t")
        if len(parts) != 3 or parts[1] not in TOOLS + MODULES or not parts[2].strip():
            findings.append("scripts/need-exceptions.txt:%d: want GOAL<TAB>TOOL<TAB>REASON with a tool of the list" % i)
            continue
        out[(parts[0], parts[1])] = i
    return out


def cmd_need(repo):
    findings = []
    goals = Goals(repo)
    exc = need_exceptions(repo, findings)
    used = set()
    names = standing(repo, goals)
    for g in names:
        body = goals.body(g)
        tools = declared(body, "need")
        mods = declared(body, "need_py")
        missing_tools = {}
        missing_mods = {}
        faked = set()
        for origin, text in goal_sources(repo, goals, g):
            if origin is None:
                text = "\n".join(line for line in text.split("\n") if not re.match(r"^\s*need(_py)?\s", line))
            if origin is not None and os.path.basename(origin).startswith("test-"):
                faked |= fakes(text)
            for t in TOOLS:
                if t not in tools and t not in missing_tools and uses_tool(origin, text, t):
                    missing_tools[t] = origin
            for mod in MODULES:
                if mod not in mods and mod not in missing_mods and imports(text, mod):
                    missing_mods[mod] = origin
        for t in faked:
            missing_tools.pop(t, None)
        for what, origin in sorted(missing_tools.items()) + sorted(missing_mods.items()):
            if (g, what) in exc:
                used.add((g, what))
                continue
            verb = "imports %s without need_py" if what in MODULES else "uses %s without need"
            findings.append("%s: %s%s" % (g, verb % what, " (%s)" % origin if origin else ""))
    for key, i in sorted(exc.items(), key=lambda kv: kv[1]):
        if key not in used:
            findings.append("scripts/need-exceptions.txt:%d: %s does not use %s without a declaration" % (i, key[0], key[1]))
    return len(names), "goals", findings


# ---------------------------------------------------------------- plans

TAG_ASSIGNMENT = re.compile(r"^\s*(?:(?:local|export|readonly|declare)\s+)?\w+=([\"']?)([\w.-]+)\1\s*$")


def plan_hits(text):
    hits = []
    for line in strip_comments(text).split("\n"):
        if PLAN_PATH in line:
            hits.append((PLAN_PATH, line))
        m = TAG_ASSIGNMENT.match(line)
        if m and REVISION_TAG.fullmatch(m.group(2)) and not PLAN_TAG.fullmatch(m.group(2)):
            hits.append((m.group(2), line))
        for m in PLAN_TAG.finditer(line):
            hits.append((m.group(1), line))
        for m in REVISION_TAG.finditer(line):
            if PLAN_TAG.fullmatch(m.group(1)):
                continue
            near = line[max(0, m.start() - 2):m.start()] + line[m.end():m.end() + 2]
            if re.search(r"\.\.|\^|~|:", near) or re.search(r"(?<![\w-])git\s", line):
                hits.append((m.group(1), line))
    return hits


def cmd_plans(repo):
    findings = []
    goals = Goals(repo)
    exceptions = []
    for i, line in enumerate(repo.lines("scripts/plan-deps-exceptions.txt"), 1):
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        parts = line.split("\t")
        if len(parts) != 3 or not parts[1] or not parts[2].strip():
            findings.append("scripts/plan-deps-exceptions.txt:%d: want FILE<TAB>TEXT<TAB>REASON" % i)
            continue
        f, text, reason = parts
        if not any(text in l for l in repo.lines(f)):
            findings.append("scripts/plan-deps-exceptions.txt:%d: matches no line of %s" % (i, f))
            continue
        exceptions.append((f, text))

    def excused(origin, line):
        f = origin or "scripts/goals.sh"
        return any(f == ef and t in line for ef, t in exceptions)

    plan_vars = {v for v, val in goals.assignments.items() if plan_hits(val) or plan_hits(v + "=" + val)}
    names = standing(repo, goals)
    for g in names:
        seen = set()
        for origin, text in goal_sources(repo, goals, g):
            if origin == "scripts/selftests.txt":
                origin_file = "scripts/selftests.txt"
            else:
                origin_file = origin
            for what, line in plan_hits(text):
                if excused(origin_file, line):
                    continue
                key = (what, origin_file)
                if key in seen:
                    continue
                seen.add(key)
                findings.append("%s: %s%s" % (g, what, " (%s)" % origin_file if origin_file else ""))
            if origin is None:
                for v in sorted(plan_vars):
                    if re.search(r"\$\{?" + v + r"\b", text):
                        findings.append("%s: variable %s holds a plan or a plan's tag (%s)" % (g, v, goals.assignments[v]))
    return len(names), "goals", findings


# ---------------------------------------------------------------- workflows

def job_uses_gh(repo, goals, text):
    if shell_uses(text, "gh"):
        return True
    scripts = called_scripts(repo, text)
    if any(shell_uses(repo.read(p) or "", "gh") for p in scripts if p != "scripts/goals.sh"):
        return True
    for m in re.finditer(r"scripts/goals\.sh --job ([\w-]+)", text):
        for _, s in data_lines(repo, "ci/goals.txt"):
            parts = s.split()
            if len(parts) == 2 and parts[0] == m.group(1) and parts[1] in goals.goals:
                for origin, t in goal_sources(repo, goals, parts[1]):
                    if uses_tool(origin, t, "gh"):
                        return True
    if re.search(r"scripts/goals\.sh --lint", text):
        for _, g in data_lines(repo, "scripts/lint.txt"):
            if g in goals.goals and any(uses_tool(o, t, "gh") for o, t in goal_sources(repo, goals, g)):
                return True
    return False


def cmd_workflows(repo):
    findings = []
    goals = Goals(repo)
    count = 0
    flows = {wf: Workflow(repo, wf) for wf in ("ci.yml", "agents.yml")}
    for wf, w in flows.items():
        if w.exists and not re.search(r"^\s+actions:\s*read\s*$", "\n".join(w.top), re.M):
            findings.append("%s: no permission actions: read" % wf)
        for job in w.jobs:
            count += 1
            steps = w.steps(job)
            clean = [i for i, s in enumerate(steps) if "scripts/check-clean-tree.sh" in s]
            if len(clean) != 1:
                findings.append("%s: %d clean-tree steps, want 1" % (job, len(clean)))
            else:
                if clean[0] != len(steps) - 1:
                    findings.append("%s: the clean-tree step is not the last" % job)
                if not re.search(r"^\s+if:\s*\$\{\{ always\(\) \}\}\s*$", steps[clean[0]], re.M):
                    findings.append("%s: the clean-tree step has no if: ${{ always() }}" % job)
            text = "\n".join(w.jobs[job])
            if wf == "ci.yml" and "run-id" in text:
                findings.append("%s: passes run-id; download only artifacts of the same run" % job)
            if job_uses_gh(repo, goals, text) and "GH_TOKEN: ${{ github.token }}" not in text:
                findings.append("%s: runs gh without GH_TOKEN: ${{ github.token }}" % job)
    jobs_wf = {}
    for _, s in data_lines(repo, "ci/jobs.txt"):
        parts = s.split()
        if len(parts) == 3:
            jobs_wf[parts[0]] = parts[1]
    for _, s in data_lines(repo, "scripts/selftests.txt"):
        parts = s.split()
        if len(parts) >= 2 and parts[1].startswith("@"):
            job = parts[1][1:]
            wf = jobs_wf.get(job, "ci.yml")
            w = flows.get(wf) or Workflow(repo, wf)
            steps = w.steps(job) if job in w.jobs else []
            n = sum(1 for st in steps if re.search(r"scripts/check-selftests\.sh --job %s(?![\w-])" % re.escape(job), st))
            if n != 1:
                findings.append("%s: %d steps run scripts/check-selftests.sh --job %s, want 1" % (job, n, job))
    findings = list(dict.fromkeys(findings))
    return count, "jobs", findings


COMMANDS = {"lists": cmd_lists, "nonempty": cmd_nonempty, "need": cmd_need, "plans": cmd_plans,
            "workflows": cmd_workflows}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default=None)
    ap.add_argument("command", choices=sorted(COMMANDS))
    args = ap.parse_args()
    root = args.root
    if root is None:
        out = subprocess.run(["git", "rev-parse", "--show-toplevel"], capture_output=True, text=True)
        if out.returncode != 0:
            print("check-gates: not in a git repository", file=sys.stderr)
            return 2
        root = out.stdout.strip()
    repo = Repo(root)
    n, what, findings = COMMANDS[args.command](repo)
    for f in findings:
        print(f)
    print("%s: %d %s, %d findings" % (args.command, n, what, len(findings)))
    return 0 if n > 0 and not findings else 1


if __name__ == "__main__":
    sys.exit(main())
