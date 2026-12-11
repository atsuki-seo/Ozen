#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

import argparse
import os
import re
import subprocess
import sys

TOOLS = ["node", "npx", "cmake", "ctest", "gh", "gcc", "clang", "swiftc", "swift", "javac", "java", "emcc", "emcmake",
         "nm", "objdump", "ar", "unzip", "google-chrome", "adb", "xcodebuild", "xcrun"]
MODULES = ["yaml", "jsonschema", "openpyxl"]
CLASSES = ("push", "schedule", "tag")
SCHEDULE_IF = ("github.event_name == 'schedule' || github.event_name == 'workflow_dispatch' || "
               "startsWith(github.ref, 'refs/tags/v')")
PLAN_TAG = re.compile(r"(?<![\w-])(plan-start|refresh-start|es-start)(?![\w-])")
REVISION_TAG = re.compile(r"(?<![\w./-])(rewrite-[\w-]+|mixture-[\w-]+|[a-z][a-z0-9]*(?:-[a-z0-9]+)*-(?:start|end))(?![\w-])")
PLAN_PATH = "plans/"
TIER2 = "# tier 2"
OVERVIEW = ".rulesync/rules/overview.md"
IN_PROGRESS = "In progress: its goals are in scripts/plan-goals.txt."
ENDED = "Every plan below has ended"
PLAN_ITEM = re.compile(r"^- `(" + re.escape(PLAN_PATH) + r"[^`]+\.md)`:")
PLAN_PREFIX = re.compile(r"`(G-[A-Z0-9]+-)\*`")
BASE_TOOLS = "scripts/base-tools.txt"
BUILT = "build/"
PY_LIST = re.compile(r"(?:subprocess\.\w+|Popen|check_output|check_call)\(\s*\[\s*([\"'])([^\"']+)\1"
                     r"(?:\s*,\s*([\"'])([^\"']+)\3)?")
PY_STRING = re.compile(r"os\.system\(\s*([\"'])(.+?)\1|subprocess\.\w+\(\s*([\"'])(.+?)\3[^)\n]*shell\s*=\s*True")
JS_CALL = re.compile(r"(?:(?<![.\w])|(?<=child_process\.))(spawn\w*|execFile\w*|execSync|exec)\(\s*([\"'`])([^\"'`]+)\2")
PY_MODULE = re.compile(r"[\"']-m[\"']\s*,\s*[\"'](\w+(?:\.\w+)+)[\"']")
HERE = re.compile(r"^\"?\$(?:here|\{here\})/([\w./-]*\w)\"?$")
FAKE = re.compile(r"(?:>|ln\s+-s\S*\s+\S+)\s*[\"']?[^\s\"'<>]*/([\w.+-]+)[\"']?(?=\s|$)", re.M)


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


def source_kind(origin, text):
    if origin is None or origin == "scripts/selftests.txt":
        return "sh"
    if origin.endswith(".py"):
        return "py"
    if origin.endswith((".mjs", ".js")):
        return "js"
    first = text.split("\n", 1)[0]
    if first.startswith("#!") and "python" in first:
        return "py"
    if first.startswith("#!") and "node" in first:
        return "js"
    return "sh"


class Source:
    """The command words, the calls and the functions of one source of a goal."""

    def __init__(self, origin, text):
        self.origin = origin
        self.text = text
        self.words = []
        self.calls = []
        self.functions = set()
        kind = source_kind(origin, text)
        if kind == "sh":
            self.add_shell(text)
        elif kind == "py":
            for m in PY_LIST.finditer(text):
                self.words.append(repr_word(m.group(2)))
                self.calls.append(("path", m.group(2)))
                if m.group(4) and m.group(2) in INTERPRETERS:
                    self.calls.append(("path", m.group(4)))
            for m in PY_STRING.finditer(text):
                self.add_shell(m.group(2) or m.group(4))
            self.calls += [("module", m.group(1)) for m in PY_MODULE.finditer(text)]
        else:
            for m in JS_CALL.finditer(text):
                if m.group(1).startswith(("spawn", "execFile")):
                    self.words.append(repr_word(m.group(3)))
                    self.calls.append(("path", m.group(3)))
                else:
                    self.add_shell(m.group(3))
        self.fakes = set(FAKE.findall(text))

    def add_shell(self, text):
        scan = Scan(text)
        self.words += scan.words
        self.calls += scan.calls
        self.functions |= scan.functions


def repr_word(text):
    return "'" + text.replace("'", "'\\''") + "'"


def called(repo, source):
    """The tracked scripts that a source calls."""
    base = os.path.dirname(source.origin) if source.origin not in (None, "scripts/selftests.txt") else None
    out = []
    for kind, word in source.calls:
        if kind == "module":
            parts = word.split(".")
            while len(parts) > 1 and not repo.is_script("/".join(parts) + ".py"):
                parts.pop()
            path = "/".join(parts) + ".py" if len(parts) > 1 else None
        else:
            m = HERE.match(word)
            lit = literal(word)
            if m and base is not None:
                path = os.path.normpath(os.path.join(base, m.group(1)))
            elif lit:
                path = os.path.normpath(lit)
            else:
                path = None
        if path and repo.is_script(path) and path not in out:
            out.append(path)
    return out


def sources_from(repo, roots):
    """The sources given and the scripts they call, to any depth; scripts/goals.sh itself is not one."""
    todo = [Source(o, t) for o, t in roots]
    out = []
    seen = set()
    while todo:
        source = todo.pop(0)
        out.append(source)
        for path in called(repo, source):
            if path not in seen and path != "scripts/goals.sh":
                seen.add(path)
                todo.append(Source(path, repo.read(path) or ""))
    return out


def selftest_lines(repo):
    out = []
    for _, s in data_lines(repo, "scripts/selftests.txt"):
        parts = s.split()
        if len(parts) < 2:
            continue
        checker, rest = parts[0], parts[1:]
        tools = set()
        if rest and rest[0].startswith("!"):
            tools = set(rest.pop(0)[1:].split(","))
        job = rest.pop(0)[1:] if rest and rest[0].startswith("@") else None
        if rest and rest[0] == "fast":
            rest.pop(0)
        out.append((checker, tools, job, " ".join(rest)))
    return out


def selftest_commands(repo):
    return [(cmd, tools) for _, tools, job, cmd in selftest_lines(repo) if job is None and cmd]


def goal_sources(repo, goals, goal):
    roots = [(None, goals.text(goal))]
    if goal == "G-REPO-SELFTESTS":
        roots += [("scripts/selftests.txt", cmd) for cmd, _ in selftest_commands(repo)]
    return [(src.origin, src.text) for src in sources_from(repo, roots)]


# ---------------------------------------------------------------- workflows

WORKFLOWS = ".github/workflows/"
WORKFLOW_EXCEPTIONS = "scripts/workflow-exceptions.txt"
SWALLOW = re.compile(r"\|\|\s*(?:true|:|exit\s+0|echo)(?![\w-])"
                     r"|\bset\s+(?:\+[A-Za-z]*e[A-Za-z]*(?![\w-])|\+o\s+(?:pipefail|errexit)\b)")
CONTINUE = re.compile(r"^(?:    |        |      - )continue-on-error:\s*(.*?)\s*$")
SHELL_DEFAULT = re.compile(r"^defaults:\n(?:  .*\n)*?  run:\n(?:    .*\n)*?    shell:\s*bash\s*$", re.M)
CALL_IF = ("${{ !cancelled() }}", "${{ always() }}")
AFTER_FAILURE = re.compile(r"^(?:\$\{\{\s*)?(?:always\(\)|!cancelled\(\))(?:\s*&&.*?)?(?:\s*\}\})?$")
CALL_HOLDS = re.compile(r"(?:^|[;&|(\s])(?:exit|trap|return)(?:\s|;|$)|^(?:if|while|until|for|case|select|then|do|else|elif)\b"
                        r"|(?:\|\||&&|\||\\)\s*$")
SHELL_KEY = re.compile(r"^\s+shell:\s*(.*?)\s*$")


def strip_yaml_comment(line):
    quote = None
    for i, c in enumerate(line):
        if quote:
            if c == quote:
                quote = None
        elif c in "'\"":
            quote = c
        elif c == "#" and (i == 0 or line[i - 1] in " \t"):
            return line[:i].rstrip()
    return line


def workflow_names(repo):
    return sorted(p[len(WORKFLOWS):] for p in repo.tracked
                  if p.startswith(WORKFLOWS) and p.endswith((".yml", ".yaml")) and "/" not in p[len(WORKFLOWS):])


def step_lines(step):
    lines = step.split("\n")
    lines[0] = "        " + lines[0][8:]
    return lines


def step_name(step):
    m = re.match(r"^      - (?:name|uses):\s*(.*?)\s*$", step.split("\n")[0])
    return m.group(1) if m else "?"


def step_if(step):
    for line in step_lines(step):
        m = re.match(r"^        if:\s*(.*?)\s*$", line)
        if m:
            return m.group(1)
    return None


class Workflow:
    def __init__(self, repo, name):
        self.name = name
        self.lines = [strip_yaml_comment(line) for line in repo.lines(WORKFLOWS + name)]
        self.exists = repo.read(WORKFLOWS + name) is not None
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

    def run_texts(self, job):
        """(step, [(line of the file, shell line)...]) for each run: text of a job, folded as YAML folds it."""
        out = []
        for step in self.steps(job):
            lines = step_lines(step)
            k = 0
            while k < len(lines):
                m = re.match(r"^        run:\s*(.*)$", lines[k])
                k += 1
                if not m:
                    continue
                value = m.group(1)
                block = []
                while k < len(lines) and (lines[k].startswith("         ") or not lines[k].strip()):
                    block.append(lines[k].strip())
                    k += 1
                if value.startswith("|"):
                    text = [(line, line) for line in block if line]
                else:
                    folded = value.startswith(">")
                    parts = [value] if value and not folded else []
                    text = []
                    for line in block + [""]:
                        if line:
                            parts.append(line)
                        elif parts:
                            joined = " ".join(parts)
                            text.append((joined if folded else "run: " + joined, joined))
                            parts = []
                out.append((step, text))
        return out

    def run_lines(self, job):
        """(step, line of the file, shell line) for each line of the run: texts of a job."""
        return [(step, line, shell) for step, text in self.run_texts(job) for line, shell in text]

    def unread(self, job):
        """The lines under steps: of a job that are in no step."""
        out = []
        inside = False
        for line in self.jobs[job]:
            if re.match(r"^    [\w-]+:", line):
                inside = re.match(r"^    steps:\s*$", line) is not None
            elif inside and line.strip() and not line.startswith("      "):
                out.append(line.strip())
        return out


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


def plans_in_progress(repo, findings):
    """The plans in progress of the list of plans, each with its goal prefix."""
    text = repo.read(OVERVIEW)
    if text is None:
        findings.append("%s: missing" % OVERVIEW)
        return {}
    items = [(m.group(1), line) for line in text.split("\n") for m in [PLAN_ITEM.match(line)] if m]
    if not items:
        findings.append("%s: no list of plans" % OVERVIEW)
        return {}
    progress = {}
    for plan, line in items:
        if not line.rstrip().endswith(IN_PROGRESS):
            continue
        prefixes = PLAN_PREFIX.findall(line)
        if len(prefixes) != 1:
            findings.append("%s: in progress, names %d goal prefixes, want 1" % (plan, len(prefixes)))
            continue
        progress[plan] = prefixes[0]
    if progress and ENDED in text:
        findings.append('%s: says "%s", but %s is in progress' % (OVERVIEW, ENDED, ", ".join(sorted(progress))))
    if not progress and ENDED not in text:
        findings.append('%s: no plan is in progress, and the sentence "%s" is missing' % (OVERVIEW, ENDED))
    return progress


def cmd_lists(repo):
    findings = []
    goals = Goals(repo)
    known = set(goals.goals)
    where = {}
    lint = [s for _, s in data_lines(repo, "scripts/lint.txt") if s.startswith("G-")]
    for g in lint:
        where.setdefault(g, []).append("scripts/lint.txt")
    raw = [line.strip() for line in repo.lines("scripts/lint.txt")]
    if raw.count(TIER2) != 1:
        findings.append('scripts/lint.txt: %d lines "%s", want 1' % (raw.count(TIER2), TIER2))
    tier2 = set()
    if TIER2 in raw:
        tier2 = {line for line in raw[raw.index(TIER2) + 1:] if line.startswith("G-")}
    ci_lines = []
    for i, s in data_lines(repo, "ci/goals.txt"):
        parts = s.split()
        if len(parts) != 2:
            findings.append("ci/goals.txt:%d: want JOB GOAL, got %d fields" % (i, len(parts)))
            continue
        ci_lines.append((i, parts[0], parts[1]))
        where.setdefault(parts[1], []).append("ci/goals.txt")
    progress = plans_in_progress(repo, findings)
    for i, s in data_lines(repo, "scripts/plan-goals.txt"):
        parts = s.split()
        if len(parts) != 2:
            findings.append("scripts/plan-goals.txt:%d: want GOAL PLAN-FILE, got %d fields" % (i, len(parts)))
            continue
        g, plan = parts
        where.setdefault(g, []).append("scripts/plan-goals.txt")
        if not plan.startswith(PLAN_PATH) or plan not in repo.tracked:
            findings.append("%s: plan file %s is not a tracked file under %s" % (g, plan, PLAN_PATH))
        elif plan not in progress:
            findings.append("%s: plan %s is not in progress" % (g, plan))
        elif not g.startswith(progress[plan]):
            findings.append("%s: does not start with %s, the prefix of %s" % (g, progress[plan], plan))
    starts = {}
    for i, line in enumerate(repo.lines("scripts/plan-goals.txt"), 1):
        parts = line.split()
        if parts[:2] != ["#", "range-start"]:
            continue
        if len(parts) != 4 or not re.fullmatch(r"[0-9a-f]{40}", parts[3]):
            findings.append("scripts/plan-goals.txt:%d: want # range-start PLAN-FILE SHA" % i)
            continue
        if subprocess.run(["git", "-C", repo.root, "merge-base", "--is-ancestor", parts[3], "HEAD"],
                          capture_output=True).returncode != 0:
            findings.append("scripts/plan-goals.txt:%d: %s is not a commit of HEAD" % (i, parts[3]))
        starts[parts[2]] = parts[3]
    for plan in sorted(progress):
        if plan not in starts:
            findings.append("%s: in progress, but scripts/plan-goals.txt has no line # range-start %s SHA" % (plan, plan))
    standing_goals = lint + [g for _, _, g in ci_lines]
    for plan, prefix in sorted(progress.items()):
        for g in standing_goals:
            if g.startswith(prefix):
                findings.append("%s: the prefix %s* is the prefix of the standing goal %s" % (plan, prefix, g))
    for g in sorted(where):
        if g not in known:
            findings.append("%s: not a goal of scripts/goals.sh (%s)" % (g, ", ".join(where[g])))
    for g in sorted(known):
        n = len(where.get(g, []))
        if n == 0:
            findings.append("%s: in no list" % g)
        elif n > 1 and not (g in tier2 and sorted(where[g]) == ["ci/goals.txt", "scripts/lint.txt"]):
            findings.append("%s: in %d lists (%s)" % (g, n, ", ".join(where[g])))
    for g in lint:
        if g not in known:
            continue
        calls = any(literal(name) in ("need", "need_py") for name, _, _ in Scan(goals.text(g)).commands)
        if g in tier2 and not calls:
            findings.append("%s: tier 2 of scripts/lint.txt, but it calls neither need nor need_py" % g)
        elif g not in tier2 and calls:
            findings.append("%s: tier 1 of scripts/lint.txt, but it calls need or need_py" % g)

    jobs = read_jobs(repo, findings)
    job_names = {j for _, j, _, _ in jobs}
    ci_jobs = []
    for i, job, g in ci_lines:
        if job not in job_names:
            findings.append("ci/goals.txt:%d: job %s is not in ci/jobs.txt" % (i, job))
        if job not in ci_jobs:
            ci_jobs.append(job)
    push_jobs = {j for _, j, _, cls in jobs if cls == "push"}
    for g in sorted(tier2):
        if not any(cg == g and j in push_jobs for _, j, cg in ci_lines):
            findings.append("%s: tier 2 of scripts/lint.txt, but in no push-class job of ci/goals.txt" % g)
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
            if cond != SCHEDULE_IF and not (job == "platforms" and cond == "${{ !cancelled() && (%s) }}" % SCHEDULE_IF):
                findings.append("%s: class schedule, but the job has if: %s" % (job, cond))
        elif cls == "tag":
            if not w.only_v_tags():
                findings.append("%s: class tag, but %s starts on more than a push of v* tags" % (job, wf))
        for script, required in (("scripts/goals.sh", job in ci_jobs), ("scripts/check-selftests.sh", False)):
            call = "%s --job %s" % (script, job)
            found = 0
            for step, text in w.run_texts(job):
                shells = [shell for _, shell in text]
                at = [i for i, shell in enumerate(shells) if re.search(re.escape(call) + r"(?![\w-])", shell)]
                for i in at:
                    found += 1
                    if not re.fullmatch(r"(?:bash\s+)?" + re.escape(call), shells[i].strip()):
                        findings.append("%s: the call of %s is not a bare line: %s" % (job, call, shells[i].strip()))
                    if i != len(shells) - 1:
                        findings.append("%s: the call of %s is not the last line of its run text" % (job, call))
                    cond = step_if(step)
                    if cond is not None and cond not in CALL_IF:
                        findings.append("%s: the step of %s has if: %s" % (job, call, cond))
                if at:
                    for i, shell in enumerate(shells):
                        if i not in at and CALL_HOLDS.search(shell):
                            findings.append("%s: the run text of %s holds: %s" % (job, call, shell))
            if required and not found:
                findings.append("%s: no step runs %s" % (job, call))
        if job in ci_jobs:
            text = "\n".join(w.jobs[job])
            if not re.search(r"name:\s*goals-%s\s*$" % re.escape(job), text, re.M):
                findings.append("%s: no artifact goals-%s" % (job, job))
    for wf in ("ci.yml", "agents.yml"):
        w = workflows.get(wf) or Workflow(repo, wf)
        for job in w.jobs:
            if not any(j == job and f == wf for _, j, f, _ in jobs):
                findings.append("%s: job %s is not in ci/jobs.txt" % (wf, job))
    findings = list(dict.fromkeys(findings))
    return len(goals.goals), "goals", findings


# ---------------------------------------------------------------- shell texts

SHELL_BUILTINS = set("""
alias bg bind break builtin caller cd command compgen complete compopt continue declare dirs disown echo enable
eval exec exit export false fc fg getopts hash help history jobs kill let local logout mapfile popd printf pushd
pwd read readarray readonly return set shift shopt source suspend test times trap true type typeset ulimit umask
unalias unset wait . : [
""".split())
SHELL_KEYWORDS = set("if then else elif fi case esac for select while until do done function in time coproc ! { } [[ ]]".split())
OPERATORS = [";;&", ";;", ";&", "||", "&&", "|&", "<<<", "<<-", "<<", "<>", "<&", ">&", ">>", ">|", "&>>", "&>",
             "|", "&", ";", "(", ")", "<", ">"]
REDIRECTS = {"<<<", "<>", "<&", ">&", ">>", ">|", "&>>", "&>", "<", ">", "<<", "<<-"}
SEPARATORS = {"\n", ";", "&", "|", "||", "&&", "|&", "(", ")"}
INTERPRETERS = {"bash", "sh", "python3", "node", "exec", ".", "source"}
PREFIX_COMMANDS = {
    "command": set(), "time": set(), "nice": {"-n", "--adjustment"},
    "env": {"-u", "--unset", "-C", "--chdir", "-S", "--split-string"},
    "timeout": {"-s", "--signal", "-k", "--kill-after"}, "count_is": set(),
    "xargs": {"-I", "-P", "-n", "-d", "-L", "-s", "-E", "-a", "--max-procs", "--max-args", "--delimiter", "--arg-file"},
}
ASSIGNMENT = re.compile(r"^[A-Za-z_]\w*(?:\[[^]]*\])?\+?=")


def literal(word):
    """The text of a shell word without its quotes, or None when it holds an expansion."""
    out = []
    i = 0
    n = len(word)
    while i < n:
        c = word[i]
        if c == "\\" and i + 1 < n:
            out.append(word[i + 1])
            i += 2
        elif c == "'":
            j = word.find("'", i + 1)
            if j < 0:
                return None
            out.append(word[i + 1:j])
            i = j + 1
        elif c == '"':
            j = i + 1
            while j < n and word[j] != '"':
                if word[j] == "\\" and j + 1 < n and word[j + 1] in '$`"\\':
                    out.append(word[j + 1])
                    j += 2
                    continue
                if word[j] in "$`":
                    return None
                out.append(word[j])
                j += 1
            i = j + 1
        elif c in "$`":
            return None
        else:
            out.append(c)
            i += 1
    return "".join(out)


class Scan:
    """Reads a shell text: its simple commands, command words, functions and assignments.

    The reader knows a subset of bash; the text inside here-documents, single quotes and comments is not read
    as commands, and the commands inside $(...), `...`, <(...) and literal sh -c strings are."""

    def __init__(self, text):
        self.words = []
        self.commands = []
        self.functions = set()
        self.assignments = []
        self.calls = []
        self.depth = 0
        self.run(text)

    def run(self, text):
        tokens = []
        self.lex(text, 0, tokens, False)
        self.parse(tokens)

    def lex(self, s, i, tokens, closing):
        heredocs = []
        n = len(s)
        parens = 0
        cases = 0
        while i < n:
            c = s[i]
            if c == "\\" and s.startswith("\\\n", i):
                i += 2
            elif c in " \t":
                i += 1
            elif c == "\n":
                tokens.append(("OP", "\n"))
                i += 1
                for delim, strip in heredocs:
                    while i < n:
                        j = s.find("\n", i)
                        line = s[i:] if j < 0 else s[i:j]
                        i = n if j < 0 else j + 1
                        if (line.lstrip("\t") if strip else line) == delim:
                            break
                heredocs = []
            elif c == "#":
                j = s.find("\n", i)
                i = n if j < 0 else j
            elif s.startswith("((", i) and (not tokens or tokens[-1][0] == "OP"):
                i = self.skip_parens(s, i)
                tokens.append(("W", "((...))"))
            else:
                op = next((o for o in OPERATORS if s.startswith(o, i)), None)
                if op in ("<", ">") and s.startswith("(", i + 1):
                    op = None
                if op is None:
                    word, i = self.read_word(s, i)
                    if re.fullmatch(r"\d+", word) and i < n and s[i] in "<>":
                        continue
                    if word == "case":
                        cases += 1
                    elif word == "esac":
                        cases -= 1
                    tokens.append(("W", word))
                    continue
                if closing and op == ")":
                    if parens == 0 and cases == 0:
                        return i + 1
                    if parens > 0:
                        parens -= 1
                elif op == "(":
                    parens += 1
                i += len(op)
                tokens.append(("OP", op))
                if op in ("<<", "<<-"):
                    while i < n and s[i] in " \t":
                        i += 1
                    word, i = self.read_word(s, i)
                    heredocs.append((re.sub(r"[\"'\\]", "", word), op == "<<-"))
                    tokens.append(("W", word))
        return i

    def skip_parens(self, s, i):
        depth = 0
        n = len(s)
        while i < n:
            c = s[i]
            if c == "\\":
                i += 2
                continue
            if c in "'\"":
                j = s.find(c, i + 1)
                i = n if j < 0 else j + 1
                continue
            if c == "(":
                depth += 1
            elif c == ")":
                depth -= 1
                if depth == 0:
                    return i + 1
            i += 1
        return i

    def skip_braces(self, s, i):
        depth = 0
        n = len(s)
        while i < n:
            c = s[i]
            if c == "\\":
                i += 2
                continue
            if c == "{":
                depth += 1
            elif c == "}":
                depth -= 1
                if depth == 0:
                    return i + 1
            i += 1
        return i

    def nested(self, s, i):
        inner = []
        end = self.lex(s, i, inner, True)
        self.depth += 1
        self.parse(inner)
        self.depth -= 1
        return end

    def backtick(self, s, i):
        n = len(s)
        j = i
        while j < n and s[j] != "`":
            j += 2 if s[j] == "\\" else 1
        self.depth += 1
        self.run(s[i:j])
        self.depth -= 1
        return j + 1

    def dollar(self, s, i):
        """s[i] is '$'; returns the index after the expansion, reading the commands of a substitution."""
        if s.startswith("$((", i):
            return self.skip_parens(s, i + 1)
        if s.startswith("$(", i):
            return self.nested(s, i + 2)
        if s.startswith("${", i):
            return self.skip_braces(s, i + 1)
        return i + 1

    def read_word(self, s, i):
        n = len(s)
        start = i
        while i < n:
            c = s[i]
            if c == "\\":
                i += 2
            elif c in " \t\n;&|()":
                if c == "(" and re.fullmatch(r"[A-Za-z_]\w*\+?=", s[start:i]):
                    i = self.skip_parens(s, i)
                    continue
                break
            elif c in "<>":
                if s.startswith("(", i + 1):
                    i = self.nested(s, i + 2)
                    continue
                break
            elif c == "'":
                j = s.find("'", i + 1)
                i = n if j < 0 else j + 1
            elif s.startswith("$'", i):
                j = i + 2
                while j < n and s[j] != "'":
                    j += 2 if s[j] == "\\" else 1
                i = j + 1
            elif c == '"':
                i += 1
                while i < n and s[i] != '"':
                    if s[i] == "\\":
                        i += 2
                    elif s[i] == "`":
                        i = self.backtick(s, i + 1)
                    elif s[i] == "$":
                        i = self.dollar(s, i)
                    else:
                        i += 1
                i += 1
            elif c == "`":
                i = self.backtick(s, i + 1)
            elif c == "$":
                i = self.dollar(s, i)
            else:
                i += 1
        return s[start:i], i

    def parse(self, tokens):
        state = "cmd"
        prefix = None
        cases = 0
        cur = None
        k = 0
        n = len(tokens)
        while k < n:
            kind, w = tokens[k]
            k += 1
            if kind == "OP":
                if w in REDIRECTS:
                    if w == "<" and cur is not None and literal(cur[0]) in ("bash", "sh") and k < n and tokens[k][0] == "W":
                        self.calls.append(("path", tokens[k][1]))
                    k += 1 if k < n and tokens[k][0] == "W" else 0
                elif w in (";;", ";&", ";;&"):
                    state = "case_pat" if cases else "cmd"
                    cur = None
                elif state == "case_pat":
                    if w == ")":
                        state = "cmd"
                elif state in ("for_words", "cond"):
                    pass
                elif w in SEPARATORS:
                    state = "cmd"
                    cur = None
                continue
            if state == "for_words":
                if w == "do":
                    state = "cmd"
                continue
            if state in ("case_word", "case_in"):
                state = "case_pat" if state == "case_in" and w == "in" else "case_in"
                continue
            if state == "case_pat":
                if w == "esac":
                    cases -= 1
                    state = "args"
                continue
            if state == "cond":
                if w == "]]":
                    state = "args"
                continue
            if state == "funcname":
                self.functions.add(w)
                if tokens[k:k + 2] == [("OP", "("), ("OP", ")")]:
                    k += 2
                state = "cmd"
                continue
            if cur is not None and state != "cmd":
                cur[1].append(w)
            if state == "label":
                state = "cmd"
                cur = None
                continue
            if state == "last":
                if literal(w) == "--":
                    state = "cmd"
                    cur = None
                continue
            if state == "prefix":
                name, opts, waiting = prefix
                if w.startswith("-") and len(w) > 1:
                    if w in opts and k < n:
                        k += 1
                    continue
                if name == "env" and ASSIGNMENT.match(w):
                    continue
                if waiting:
                    prefix = (name, opts, False)
                    continue
                cur[1].pop()
                state = "cmd"
            elif state == "interp":
                if w.startswith("-") and len(w) > 1:
                    if prefix in ("bash", "sh") and not w.startswith("--") and "c" in w[1:]:
                        if k < n and tokens[k][0] == "W":
                            text = literal(tokens[k][1])
                            if text is not None:
                                self.depth += 1
                                self.run(text)
                                self.depth -= 1
                        state = "args"
                    elif prefix in ("python3", "node") and w in ("-c", "-e", "-m"):
                        if w == "-m" and k < n:
                            self.calls.append(("module", tokens[k][1]))
                        state = "args"
                    elif w == "-o" and prefix in ("bash", "sh"):
                        k += 1
                    continue
                if w == "-":
                    state = "args"
                    continue
                if prefix != "exec":
                    self.calls.append(("path", w))
                    state = "args"
                    continue
                cur[1].pop()
                state = "cmd"
            if state != "cmd":
                continue
            if ASSIGNMENT.match(w):
                self.assignments.append(w)
                continue
            if w in ("if", "then", "else", "elif", "do", "while", "until", "!", "{", "time", "coproc"):
                continue
            if w in ("fi", "done", "}", "((...))"):
                state = "args"
            elif w == "esac":
                cases -= 1
                state = "args"
            elif w == "case":
                cases += 1
                state = "case_word"
            elif w in ("for", "select"):
                state = "for_words"
            elif w == "function":
                state = "funcname"
            elif w == "[[":
                state = "cond"
            elif tokens[k:k + 2] == [("OP", "("), ("OP", ")")]:
                self.functions.add(w)
                k += 2
            else:
                self.words.append(w)
                self.calls.append(("path", w))
                cur = (w, [], self.depth == 0)
                self.commands.append(cur)
                base = literal(w)
                if base in PREFIX_COMMANDS:
                    prefix = (base, PREFIX_COMMANDS[base], base in ("timeout", "count_is"))
                    state = "prefix"
                elif base == "want_ok":
                    state = "label"
                elif base == "want_last":
                    state = "last"
                elif base in INTERPRETERS:
                    prefix = base
                    state = "interp"
                else:
                    state = "args"

    def assigned(self):
        """Every NAME=VALUE of the text, bare or after local, declare, typeset, readonly or export."""
        out = list(self.assignments)
        for name, args, _ in self.commands:
            if literal(name) in ("local", "declare", "typeset", "readonly", "export"):
                out += [a for a in args if ASSIGNMENT.match(a)]
        return out


# ---------------------------------------------------------------- nonempty

EXPANSION = re.compile(r"\$(?:\{[^}]*\}|\([^)]*\)|[A-Za-z_]\w*|[0-9@*#?$!-])|`[^`]*`")
POSITIONAL = re.compile(r"\$(?:\{?[0-9@*]\}?)")
COUNT_FILTERS = ("tr", "sed", "xargs")
ZERO_PATTERN = re.compile(r"\^?\s*0\$?")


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


def substitution(word):
    """The command text of a word that is one command substitution, $(...) or "$(...)", else None."""
    w = word[1:-1] if len(word) >= 2 and word[0] == word[-1] == '"' else word
    if not w.startswith("$(") or w.startswith("$(("):
        return None
    end = Scan("").lex(w, 2, [], True)
    return w[2:end - 1] if end == len(w) else None


def grep_options(args):
    count = given = from_file = recursive = names = False
    operands = []
    rest = iter(args)
    options = True
    for a in rest:
        t = literal(a)
        t = a if t is None else t
        if options and t == "--":
            options = False
        elif options and t.startswith("--"):
            count = count or t == "--count"
            recursive = recursive or t in ("--recursive", "--dereference-recursive")
            names = names or t in ("--files-with-matches", "--files-without-match")
            if t in ("--regexp", "--file"):
                given = True
                from_file = from_file or t == "--file"
                next(rest, None)
            elif t.startswith(("--regexp=", "--file=")):
                given = True
                from_file = from_file or t.startswith("--file=")
        elif options and t.startswith("-") and len(t) > 1:
            for j, ch in enumerate(t[1:]):
                count = count or ch == "c"
                recursive = recursive or ch in "rR"
                names = names or ch in "lL"
                if ch in "efmABCdD":
                    given = given or ch in "ef"
                    from_file = from_file or ch == "f"
                    if j == len(t) - 2:
                        next(rest, None)
                    break
        else:
            operands.append(a)
    return count, from_file, recursive, names, operands if given else operands[1:]


def grep_reads_input(args):
    count, _, _, _, files = grep_options(args)
    return count and not files


def ends_in_count(text):
    """Whether a command text ends in wc -l, or in a grep -c that reads its input, before any tr, sed or xargs."""
    top = [c for c in Scan(text).commands if c[2]]
    while top and literal(top[-1][0]) in COUNT_FILTERS:
        top.pop()
    if not top:
        return False
    name, args, _ = top[-1]
    name = literal(name)
    if name == "wc":
        return any(literal(a) in ("-l", "--lines") for a in args)
    return name == "grep" and grep_reads_input(args)


def top_commands(text):
    top = [c for c in Scan(text).commands if c[2]]
    while top and literal(top[-1][0]) in COUNT_FILTERS:
        top.pop()
    return top


def summary_line(text):
    top = [c for c in Scan(text).commands if c[2]]
    if not top:
        return False
    name, args, _ = top[-1]
    name = literal(name)
    lits = [literal(a) for a in args]
    if name == "tail":
        return "-1" in lits or "-n1" in lits or any(a == "-n" and b == "1" for a, b in zip(lits, lits[1:]))
    if name == "grep":
        count, from_file, _, _, files = grep_options(args)
        return not count and not from_file and not files
    return False


def listed_folder(text):
    for name, args, _ in top_commands(text):
        name = literal(name)
        words = [a for a in args if not (literal(a) or "").startswith("-")]
        if name == "grep":
            _, _, recursive, names, files = grep_options(args)
            if recursive and names and files:
                return files[-1]
        elif name == "find" and words:
            return words[0]
        elif name == "ls" and words:
            return words[-1]
    return None


def compared_texts(word, scan):
    texts = [substitution(word)]
    m = re.fullmatch(r'"?\$\{?([A-Za-z_]\w*)\}?"?', word)
    if m:
        texts += [substitution(v.split("=", 1)[1]) for v in scan.assigned()
                  if v.split("=", 1)[0].rstrip("+") == m.group(1)]
    return [t for t in texts if t is not None]


def read_texts(word, scan):
    names = {m.group(1) for m in re.finditer(r"\$\{?([A-Za-z_]\w*)", word)}
    return compared_texts(word, scan) + [t for t in (substitution(v.split("=", 1)[1]) for v in scan.assigned()
                                                     if v.split("=", 1)[0].rstrip("+") in names) if t is not None]


def guarded(folder, text):
    lit = literal(folder)
    name = re.escape(lit if lit is not None else folder)
    return re.search(r"-d\s+[\"']?" + name + r"[\"']?(?=[\s\]])", text) is not None


def display(word):
    return word[1:-1] if len(word) >= 2 and word[0] == word[-1] and word[0] in "'\"" else word


def pattern_text(word):
    """The literal text of a want_re pattern that is one quoted word, with its expansions left out; None when the
    word is not one quoted word. The second value says whether the word holds an expansion."""
    if re.fullmatch(r"'[^']*'", word):
        return word[1:-1], False
    if not re.fullmatch(r'"(?:[^"\\]|\\.)*"', word):
        return None, False
    body = word[1:-1].replace("\\$", "\0")
    expanded = EXPANSION.search(body) is not None
    return EXPANSION.sub("", body).replace("\0", "$").replace('\\"', '"').replace("\\\\", "\\"), expanded


def counts_before(word, count, scan):
    """Whether a variable that the pattern expands before its first count is assigned a [0-9] class in the function."""
    body = word[1:-1] if word[:1] == '"' else word
    at = body.find(count)
    for m in EXPANSION.finditer(body):
        if at >= 0 and m.start() >= at:
            break
        name = re.match(r"\$\{?([A-Za-z_]\w*)", m.group(0))
        if name and any(v.split("=", 1)[0].rstrip("+") == name.group(1) and "[0-9]" in v.split("=", 1)[1]
                        for v in scan.assigned()):
            return True
    return False


def parameters(scan):
    """The names that a function assigns from its own positional parameters."""
    out = set()
    for a in scan.assigned():
        name, value = a.split("=", 1)
        if POSITIONAL.search(value):
            out.add(name.rstrip("+"))
    return out


def cmd_nonempty(repo):
    findings = []
    goals = Goals(repo)
    exc = zero_exceptions(repo, findings)
    used = set()
    names = standing(repo, goals)
    scans = {}
    for g in names:
        for fn in [goals.goals[g]] + goals.helpers(g):
            if fn not in scans:
                scans[fn] = Scan("\n".join(goals.functions[fn]))
            scan = scans[fn]
            helper = fn != goals.goals[g]
            fn_text = "\n".join(goals.functions[fn])
            for name, args, _ in scan.commands:
                name = literal(name)
                sides = {"want_re": args[2:3], "want_eq": args[1:3], "want_ge1": args[1:2], "want_none": args[1:3]}.get(name, [])
                if any(summary_line(t) for w in sides for t in read_texts(w, scan)):
                    findings.append('%s: %s "%s": a summary line only; use want_last' % (g, name, display(args[0])))
                if name == "want_eq" and len(args) >= 3 and "" in (literal(args[1]), literal(args[2])):
                    other = args[2] if literal(args[1]) == "" else args[1]
                    folders = [f for f in map(listed_folder, compared_texts(other, scan)) if f is not None]
                    if any(not guarded(f, fn_text) for f in folders):
                        findings.append('%s: an empty list compared with ""; use want_grep0 or want_none' % g)
                if name in ("want_re", "want_last") and len(args) >= 2:
                    label = display(args[0])
                    text, expanded = pattern_text(args[1])
                    params = parameters(scan) if helper else set()
                    if helper and (POSITIONAL.search(args[1]) or any(re.search(r"\$\{?%s\b" % re.escape(p), args[1]) for p in params)):
                        text = None
                    count = None if text is None else first_count(text)
                    if text is not None and ZERO_PATTERN.fullmatch(text):
                        if name == "want_re" and len(args) >= 3 and any(t is not None and ends_in_count(t) for t in [substitution(args[2])]):
                            findings.append('%s: %s "%s": a count matched with 0; use want_grep0 or want_none'
                                            % (g, name, label))
                        continue
                    if text is None or (expanded and count is None) or \
                            (count is not None and counts_before(args[1], count, scan)):
                        findings.append('%s: %s "%s": the pattern is not a literal' % (g, name, label))
                    elif count == "[0-9]+":
                        if (g, label) in exc:
                            used.add((g, label))
                        else:
                            findings.append('%s: %s "%s": the first count is [0-9]+' % (g, name, label))
                elif name == "want_eq" and len(args) >= 3:
                    a, b = args[1], args[2]
                    other = b if literal(a) == "0" else a if literal(b) == "0" else None
                    if other is None:
                        continue
                    if any(ends_in_count(t) for t in compared_texts(other, scan)):
                        findings.append('%s: want_eq "%s": a count compared with 0; use want_grep0 or want_none'
                                        % (g, display(args[0])))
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


def base_tools(repo, findings):
    out = {}
    for i, s in data_lines(repo, BASE_TOOLS):
        parts = s.split("\t")
        if len(parts) != 2 or not parts[0].strip() or not parts[1].strip():
            findings.append("%s:%d: want TOOL<TAB>REASON" % (BASE_TOOLS, i))
            continue
        if parts[0] in TOOLS:
            findings.append("%s:%d: %s is a tool of the fixed list" % (BASE_TOOLS, i, parts[0]))
            continue
        out[parts[0]] = i
    return out


def unknown_command(repo, word, functions, fakes, base):
    """The command of a word when it is neither a builtin, a function, a tracked file, a tool nor a base tool."""
    lit = literal(word)
    if not lit or lit in SHELL_BUILTINS or lit in SHELL_KEYWORDS or lit in functions or lit in fakes:
        return None
    path = os.path.normpath(lit)
    if lit in TOOLS or lit in base or path in repo.tracked or path.startswith(BUILT):
        return None
    return lit


def cmd_need(repo):
    findings = []
    goals = Goals(repo)
    exc = need_exceptions(repo, findings)
    base = base_tools(repo, findings)
    helpers = Scan(repo.read("scripts/goals.sh") or "").functions
    used = set()
    words = set()
    names = standing(repo, goals)
    for g in names:
        body = goals.body(g)
        tools = declared(body, "need") | {m.group(1) for line in body
                                           for m in re.finditer(r"(?<![\w-])has\s+([\w.+-]+)", line)}
        mods = declared(body, "need_py")
        missing_tools = {}
        missing_mods = {}
        unknown = {}
        faked = set()
        groups = [([(None, goals.text(g))], set())]
        if g == "G-REPO-SELFTESTS":
            groups += [([("scripts/selftests.txt", cmd)], guard) for cmd, guard in selftest_commands(repo)]
        for roots, guard in groups:
            for src in sources_from(repo, roots):
                origin, text = src.origin, src.text
                functions = src.functions | (helpers if origin is None else set())
                for w in src.words:
                    lit = literal(w)
                    if lit:
                        words.add(lit)
                    c = unknown_command(repo, w, functions, src.fakes, base)
                    if c is not None and c not in unknown and c not in guard:
                        unknown[c] = origin or "scripts/goals.sh"
                if origin is None:
                    text = "\n".join(line for line in text.split("\n") if not re.match(r"^\s*need(_py)?\s", line))
                if origin is not None and os.path.basename(origin).startswith("test-"):
                    faked |= fakes(text)
                for t in TOOLS:
                    if t not in tools and t not in guard and t not in missing_tools and uses_tool(origin, text, t):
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
        for c, origin in sorted(unknown.items()):
            findings.append("%s: uses %s, neither a base tool nor a declared tool (%s)" % (g, c, origin))
    for key, i in sorted(exc.items(), key=lambda kv: kv[1]):
        if key not in used:
            findings.append("scripts/need-exceptions.txt:%d: %s does not use %s without a declaration" % (i, key[0], key[1]))
    for t, i in sorted(base.items(), key=lambda kv: kv[1]):
        if t not in words:
            findings.append("%s:%d: no source uses %s" % (BASE_TOOLS, i, t))
    return len(names), "goals", findings


# ---------------------------------------------------------------- plans

TAG_ASSIGNMENT = re.compile(r"^\s*(?:(?:local|export|readonly|declare)\s+)?\w+=([\"']?)([\w.-]+)\1\s*$")


def repo_tags(repo):
    out = subprocess.run(["git", "-C", repo.root, "tag", "-l"], capture_output=True, text=True)
    names = [t for t in out.stdout.split() if not t.startswith("v")]
    if not names:
        return None
    return re.compile(r"(?<![\w./-])(" + "|".join(map(re.escape, sorted(names, key=len, reverse=True))) + r")(?![\w-])")


def plan_hits(text, tags=None):
    hits = []
    for line in strip_comments(text).split("\n"):
        if PLAN_PATH in line:
            hits.append((PLAN_PATH, line))
        m = TAG_ASSIGNMENT.match(line)
        if m and not PLAN_TAG.fullmatch(m.group(2)) and \
                (REVISION_TAG.fullmatch(m.group(2)) or (tags is not None and tags.fullmatch(m.group(2)))):
            hits.append((m.group(2), line))
        for m in PLAN_TAG.finditer(line):
            hits.append((m.group(1), line))
        found = set()
        for pattern in [REVISION_TAG] + ([tags] if tags is not None else []):
            for m in pattern.finditer(line):
                if PLAN_TAG.fullmatch(m.group(1)) or (m.start(), m.group(1)) in found:
                    continue
                near = line[max(0, m.start() - 2):m.start()] + line[m.end():m.end() + 2]
                if re.search(r"\.\.|\^|~|:", near) or re.search(r"(?<![\w-])git\s", line) or \
                        re.search(r"build-plain\.sh\s", line[:m.start()]):
                    found.add((m.start(), m.group(1)))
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

    tags = repo_tags(repo)
    plan_vars = {v for v, val in goals.assignments.items() if plan_hits(val, tags) or plan_hits(v + "=" + val, tags)}
    names = standing(repo, goals)
    for g in names:
        seen = set()
        for origin, text in goal_sources(repo, goals, g):
            if origin == "scripts/selftests.txt":
                origin_file = "scripts/selftests.txt"
            else:
                origin_file = origin
            for what, line in plan_hits(text, tags):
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
    if any(uses_tool(src.origin, src.text, "gh") for src in sources_from(repo, [("scripts/selftests.txt", text)])):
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


def workflow_exceptions(repo, findings):
    out = []
    for i, s in data_lines(repo, WORKFLOW_EXCEPTIONS):
        parts = s.split("\t")
        if len(parts) != 4 or not all(p.strip() for p in parts):
            findings.append("%s:%d: want WORKFLOW<TAB>JOB<TAB>TEXT<TAB>REASON" % (WORKFLOW_EXCEPTIONS, i))
            continue
        out.append((i, parts[0], parts[1], parts[2]))
    return out


def swallowed(repo, findings):
    """The findings of continue-on-error and of swallowed failures in every workflow; returns the count of jobs."""
    exceptions = workflow_exceptions(repo, findings)
    used = set()
    count = 0

    def report(wf, job, line, message):
        for i, ewf, ejob, text in exceptions:
            if ewf == wf and ejob == job and text in line:
                used.add(i)
                return
        findings.append(message)

    for wf in workflow_names(repo):
        w = Workflow(repo, wf)
        if any(re.match(r"^jobs:\s*$", line) for line in w.lines) and not w.jobs:
            findings.append("%s: no job read under jobs:; indent each job by 2 spaces and each step by 6" % wf)
        for job in w.jobs:
            count += 1
            for line in w.unread(job):
                findings.append("%s: %s: a line under steps: is not in a step: %s" % (wf, job, line))
            for line in w.jobs[job]:
                m = CONTINUE.match(line)
                if m and m.group(1) != "false":
                    report(wf, job, line, "%s: %s: continue-on-error: %s" % (wf, job, m.group(1)))
            for _, line, shell in w.run_lines(job):
                if SWALLOW.search(shell):
                    report(wf, job, line, "%s: %s: swallows a failure: %s" % (wf, job, line))
    for i, _, _, _ in exceptions:
        if i not in used:
            findings.append("%s:%d: allows nothing" % (WORKFLOW_EXCEPTIONS, i))
    return count


def cmd_workflows(repo):
    findings = []
    goals = Goals(repo)
    count = swallowed(repo, findings)
    listed = []
    for _, s in data_lines(repo, "ci/jobs.txt"):
        parts = s.split()
        if len(parts) == 3 and parts[1] not in listed:
            listed.append(parts[1])
    for wf in listed:
        w = Workflow(repo, wf)
        if w.exists and not SHELL_DEFAULT.search("\n".join(w.lines)):
            findings.append("%s: no defaults: run: shell: bash" % wf)
        for job in w.jobs:
            for line in w.jobs[job]:
                m = SHELL_KEY.match(line)
                if m and m.group(1) != "bash":
                    findings.append("%s: %s: shell: %s" % (wf, job, m.group(1)))
    flows = {wf: Workflow(repo, wf) for wf in ("ci.yml", "agents.yml")}
    for wf, w in flows.items():
        if w.exists and not re.search(r"^\s+actions:\s*read\s*$", "\n".join(w.top), re.M):
            findings.append("%s: no permission actions: read" % wf)
        for job in w.jobs:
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
            shell = "\n".join(line for _, _, line in w.run_lines(job))
            if job_uses_gh(repo, goals, shell) and "GH_TOKEN: ${{ github.token }}" not in text:
                findings.append("%s: runs gh without GH_TOKEN: ${{ github.token }}" % job)
    release = Workflow(repo, "release.yml")
    for job in release.jobs:
        shell = "\n".join(line for _, _, line in release.run_lines(job))
        if job_uses_gh(repo, goals, shell) and "GH_TOKEN: ${{ github.token }}" not in "\n".join(release.jobs[job]):
            findings.append("%s: runs gh without GH_TOKEN: ${{ github.token }}" % job)
    jobs_wf = {}
    for _, s in data_lines(repo, "ci/jobs.txt"):
        parts = s.split()
        if len(parts) == 3:
            jobs_wf[parts[0]] = parts[1]
    goal_jobs = {s.split()[0] for _, s in data_lines(repo, "ci/goals.txt") if len(s.split()) == 2}
    for wf, w in flows.items():
        for job in w.jobs:
            steps = w.steps(job)
            if job == "platforms":
                if len(steps) < 2 or "scripts/check-needs.py" not in steps[1]:
                    findings.append("platforms: the first step after the checkout does not run scripts/check-needs.py")
                else:
                    for i in range(2, len(steps)):
                        cond = step_if(steps[i])
                        if cond is None or not AFTER_FAILURE.match(cond):
                            findings.append("platforms: step %d (%s) after the check of needs has no if: %s or %s"
                                            % (i + 1, step_name(steps[i]), CALL_IF[0], CALL_IF[1]))
            if job not in goal_jobs:
                continue
            at = [i for i, st in enumerate(steps) if re.search(r"scripts/goals\.sh --job %s(?![\w-])" % re.escape(job), st)]
            if not at:
                continue
            if step_if(steps[at[0]]) not in CALL_IF:
                findings.append("%s: the goals step has no if: %s or %s" % (job, CALL_IF[0], CALL_IF[1]))
            for i in range(at[0] + 1, len(steps)):
                cond = step_if(steps[i])
                if cond is None or not AFTER_FAILURE.match(cond):
                    findings.append("%s: step %d (%s) after the goals step has no if: %s or %s"
                                    % (job, i + 1, step_name(steps[i]), CALL_IF[0], CALL_IF[1]))
    for _, _, job, _ in selftest_lines(repo):
        if job is not None:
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
