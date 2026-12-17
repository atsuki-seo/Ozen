#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

import argparse
import ast
import os
import re
import subprocess
import sys

CLASSES = ("push", "schedule", "tag")
SCHEDULE_IF = ("github.event_name == 'schedule' || github.event_name == 'workflow_dispatch' || "
               "startsWith(github.ref, 'refs/tags/v')")
PLAN_TAG = re.compile(r"(?<![\w-])(plan-start|refresh-start|es-start)(?![\w-])")
REVISION_TAG = re.compile(r"(?<![\w./-])(rewrite-[\w-]+|mixture-[\w-]+|[a-z][a-z0-9]*(?:-[a-z0-9]+)*-(?:start|end))(?![\w-])")
PLAN_PATH = "plans/"
TABLE = "ci/goals.tsv"
OVERVIEW = ".rulesync/rules/overview.md"
IN_PROGRESS = "In progress."
PLAN_ITEM = re.compile(r"^- `(" + re.escape(PLAN_PATH) + r"[^`]+\.md)`:")
PLAN_PREFIX = re.compile(r"`(G-[A-Z0-9]+-)\*`")
SCANNED = ("scripts/", ".githooks/", "ci/")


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



TAG_ASSIGNMENT = re.compile(r"^\s*(?:(?:local|export|readonly|declare)\s+)?\w+=([\"']?)([\w.-]+)\1\s*$")


def strip_comments(text):
    return "\n".join(line for line in text.split("\n") if not line.lstrip().startswith("#"))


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



# ---------------------------------------------------------------- the table

def read_checks(repo):
    """The checks of ci/goals.tsv in order, and the findings of the runner."""
    sys.path.insert(0, repo.path("scripts"))
    import goals as runner
    here = os.getcwd()
    os.chdir(repo.root)
    try:
        return runner.read_table(runner.read_jobs())
    finally:
        os.chdir(here)


def load_table(repo):
    """The goals of ci/goals.tsv in order, each with its gates, tier and tools, and the findings of the runner."""
    checks, findings = read_checks(repo)
    order, by = [], {}
    for c in checks:
        if c.goal not in by:
            order.append(c.goal)
            by[c.goal] = c
    return order, by, findings


def plans_in_progress(repo, findings):
    """The plans of the list of plans whose item ends with IN_PROGRESS, each with its goal prefix."""
    text = repo.read(OVERVIEW)
    if text is None:
        findings.append("%s: missing" % OVERVIEW)
        return {}
    progress = {}
    for line in text.split("\n"):
        m = PLAN_ITEM.match(line)
        if not m or not line.rstrip().endswith(IN_PROGRESS):
            continue
        prefixes = PLAN_PREFIX.findall(line)
        if len(prefixes) != 1:
            findings.append("%s: in progress, names %d goal prefixes, want 1" % (m.group(1), len(prefixes)))
            continue
        progress[m.group(1)] = prefixes[0]
    return progress


RULES_SCRIPT = re.compile(r"(?:^|/)scripts/rules_\w+\.py$")


def cmd_lists(repo):
    order, by, findings = load_table(repo)
    for c in read_checks(repo)[0]:
        at = [k for k, a in enumerate(c.command) if RULES_SCRIPT.search(a)]
        if at and at[0] + 1 < len(c.command):
            want = "^%s: ([1-9][0-9]*) items, 0 failed$" % c.command[at[0] + 1]
            if c.passing != want:
                findings.append("%s:%d: %s: passes on %s, want %s" % (TABLE, c.line, c.goal, c.passing, want))
    jobs = read_jobs(repo, findings)
    classes = {j: cls for _, j, _, cls in jobs}
    progress = plans_in_progress(repo, findings)
    standing = [g for g in order if not any(x.startswith("plan:") for x in by[g].gates)]
    for g in order:
        c = by[g]
        if "lint" in c.gates and c.tools:
            findings.append("%s: gate lint, but it needs %s; a goal that needs a tool is lint2" % (g, ",".join(c.tools)))
        if "lint2" in c.gates:
            if not c.tools:
                findings.append("%s: gate lint2, but it needs no tool; it is lint" % g)
            if not any(classes.get(x) == "push" for x in c.gates):
                findings.append("%s: gate lint2, but no push-class job runs it" % g)
        if "lint" in c.gates and "lint2" in c.gates:
            findings.append("%s: gates lint and lint2" % g)
        for x in c.gates:
            if not x.startswith("plan:"):
                continue
            plan = x[5:]
            if plan not in repo.tracked:
                findings.append("%s: plan file %s is not a tracked file" % (g, plan))
            elif plan not in progress:
                findings.append("%s: plan %s is not in progress in %s" % (g, plan, OVERVIEW))
            elif not g.startswith(progress[plan]):
                findings.append("%s: does not start with %s, the prefix of %s" % (g, progress[plan], plan))
    for plan, prefix in sorted(progress.items()):
        for g in standing:
            if g.startswith(prefix):
                findings.append("%s: the prefix %s* is the prefix of the standing goal %s" % (plan, prefix, g))
    ci_jobs = []
    for g in order:
        for x in by[g].gates:
            if x in classes and x not in ci_jobs:
                ci_jobs.append(x)
    for job in ci_jobs:
        first = [g for g in order if job in by[g].gates]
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
    return len(order), "%d goals" % len(order), findings


PATH_WORD = re.compile(r"[\w.+-]+(?:/[\w.+-]+)+")
MODULE_WORD = re.compile(r"(?<![\w.])(?:tools|scripts|tests)(?:\.\w+)+")


def reached(repo):
    """The tracked files under SCANNED, and the scripts that they name, to any depth."""
    files = {f for f in repo.tracked if f.startswith(SCANNED)}
    queue = sorted(files)
    while queue:
        text = repo.read(queue.pop()) or ""
        named = [m.group(0) for m in PATH_WORD.finditer(text)]
        named += [m.group(0).replace(".", "/") + ".py" for m in MODULE_WORD.finditer(text)]
        for p in named:
            if p in repo.tracked and p not in files and repo.is_script(p):
                files.add(p)
                queue.append(p)
    return files


def cmd_plans(repo):
    """No gate reads a plan or a plan's tag: the table and the files under SCANNED, but the lines excused."""
    findings = []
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
        exceptions.append((i, f, text))
    tags = repo_tags(repo)
    files = sorted(reached(repo) - {"scripts/plan-deps-exceptions.txt"})
    used = set()
    excused = 0
    for f in files:
        seen = set()
        text = repo.read(f) or ""
        if f == TABLE:
            text = "\n".join("\t".join(line.split("\t")[4:]) for line in text.split("\n"))
        for what, line in plan_hits(text, tags):
            by = [i for i, ef, t in exceptions if f == ef and t in line]
            if by:
                used.update(by)
                excused += 1
                continue
            if (what, f) in seen:
                continue
            seen.add((what, f))
            findings.append("%s: %s" % (f, what))
    for i, f, _ in exceptions:
        if i not in used:
            findings.append("stale: scripts/plan-deps-exceptions.txt:%d: no line of %s that holds the text names a plan "
                            "or a tag" % (i, f))
    return len(files), "%d files, %d excused" % (len(files), excused), findings


def job_uses_gh(repo, shell):
    """Whether a run text calls gh, directly or through the goals or the self-tests it runs."""
    if re.search(r"(?:^|[\s;&|(])gh\s", shell, re.M):
        return True
    order, by, _ = load_table(repo)
    for m in re.finditer(r"scripts/goals\.sh --job ([\w-]+)", shell):
        if any(m.group(1) in by[g].gates and "gh" in by[g].tools for g in order):
            return True
    if re.search(r"scripts/goals\.sh --lint", shell):
        if any({"lint", "lint2"} & set(by[g].gates) and "gh" in by[g].tools for g in order):
            return True
    for m in re.finditer(r"scripts/check-selftests\.sh --job ([\w-]+)", shell):
        if any(job == m.group(1) and "gh" in tools for _, tools, job, _ in selftest_lines(repo)):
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
    """The findings of continue-on-error and of swallowed failures in every workflow; returns the count of jobs and
    the count of lines the exceptions excused."""
    exceptions = workflow_exceptions(repo, findings)
    used = set()
    count = 0
    excused = []

    def report(wf, job, line, message):
        for i, ewf, ejob, text in exceptions:
            if ewf == wf and ejob == job and text in line:
                used.add(i)
                excused.append(line)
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
    return count, len(excused)


def cmd_workflows(repo):
    findings = []
    count, excused = swallowed(repo, findings)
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
            if job_uses_gh(repo, shell) and "GH_TOKEN: ${{ github.token }}" not in text:
                findings.append("%s: runs gh without GH_TOKEN: ${{ github.token }}" % job)
    release = Workflow(repo, "release.yml")
    for job in release.jobs:
        shell = "\n".join(line for _, _, line in release.run_lines(job))
        if job_uses_gh(repo, shell) and "GH_TOKEN: ${{ github.token }}" not in "\n".join(release.jobs[job]):
            findings.append("%s: runs gh without GH_TOKEN: ${{ github.token }}" % job)
    jobs_wf = {}
    for _, s in data_lines(repo, "ci/jobs.txt"):
        parts = s.split()
        if len(parts) == 3:
            jobs_wf[parts[0]] = parts[1]
    order, by, _ = load_table(repo)
    goal_jobs = {x for g in order for x in by[g].gates}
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
    return count, "%d jobs, %d excused" % (count, excused), findings




# ---------------------------------------------------------------- rules

COLLECTIONS = (ast.List, ast.Set, ast.Dict, ast.Tuple, ast.ListComp, ast.SetComp, ast.DictComp, ast.GeneratorExp)
COMPREHENSIONS = (ast.ListComp, ast.SetComp, ast.DictComp, ast.GeneratorExp)
COLLECTION_CALLS = ("list", "set", "dict", "tuple", "sorted")


def call_name(node):
    return node.func.id if isinstance(node, ast.Call) and isinstance(node.func, ast.Name) else None


def is_collection(value, names):
    """A list, a set, a dict, a comprehension, a call that makes one, a name of one, or arithmetic on one. The %
    of a string is formatting, whatever its right side."""
    if isinstance(value, COLLECTIONS) or call_name(value) in COLLECTION_CALLS:
        return True
    if isinstance(value, ast.Name):
        return value.id in names
    return isinstance(value, ast.BinOp) and not isinstance(value.op, ast.Mod) and \
        (is_collection(value.left, names) or is_collection(value.right, names))


def bindings(node):
    """The pairs (target, value) of an assignment, a tuple of targets taken element by element."""
    if isinstance(node, ast.Assign):
        pairs = [(t, node.value) for t in node.targets]
    elif isinstance(node, ast.AnnAssign) and node.value is not None:
        pairs = [(node.target, node.value)]
    else:
        return []
    out = []
    while pairs:
        target, value = pairs.pop()
        if isinstance(target, (ast.Tuple, ast.List)) and isinstance(value, (ast.Tuple, ast.List)) and \
                len(target.elts) == len(value.elts):
            pairs += zip(target.elts, value.elts)
        elif isinstance(target, ast.Name):
            out.append((target.id, value))
    return out


def collection_names(func):
    """The names a function and the functions in it bind to a collection (is_collection)."""
    pairs = [p for node in ast.walk(func) for p in bindings(node)]
    names = set()
    while True:
        more = {n for n, v in pairs if is_collection(v, names)} - names
        if not more:
            return names
        names |= more


def len_eq_k(node):
    """len(...) == K with K at least 1, which fails on an empty collection."""
    return (isinstance(node, ast.Compare) and call_name(node.left) == "len" and len(node.ops) == 1 and
            isinstance(node.ops[0], ast.Eq) and isinstance(node.comparators[0], ast.Constant) and
            type(node.comparators[0].value) is int and node.comparators[0].value >= 1)


def len_of_name(node, names):
    """len(NAME) with NAME bound to a collection."""
    return call_name(node) == "len" and len(node.args) == 1 and isinstance(node.args[0], ast.Name) and \
        node.args[0].id in names


def empty_true(node, names):
    """What in a condition is true on an empty collection: all(, a comprehension, not NAME or len(NAME) == 0 of a
    collection, or the negation of what fails on an empty one."""
    if isinstance(node, ast.UnaryOp) and isinstance(node.op, ast.Not):
        operand = node.operand
        if call_name(operand) == "any":
            return "not any("
        if len_eq_k(operand):
            return "not len(...) == K"
        if isinstance(operand, ast.Name) and operand.id in names:
            return "not %s" % operand.id
        if len_of_name(operand, names):
            return "not len(%s)" % operand.args[0].id
    if call_name(node) == "any" or len_eq_k(node):
        return None
    if call_name(node) == "all":
        return "all("
    if isinstance(node, COMPREHENSIONS):
        return "a comprehension"
    if isinstance(node, ast.Compare) and len_of_name(node.left, names) and len(node.ops) == 1 and \
            isinstance(node.ops[0], ast.Eq) and isinstance(node.comparators[0], ast.Constant) and \
            type(node.comparators[0].value) is int and node.comparators[0].value == 0:
        return "len(%s) == 0" % node.left.args[0].id
    for child in ast.iter_child_nodes(node):
        why = empty_true(child, names)
        if why:
            return why
    return None


def cmd_rules(repo):
    """Each want of the checkers whose condition is true on an empty collection states the collection's size (of=)."""
    findings = []
    wants = 0
    for rel in sorted(f for f in repo.tracked if re.fullmatch(r"scripts/rules_\w+\.py", f)):
        try:
            tree = ast.parse(repo.read(rel) or "", rel)
        except SyntaxError as e:
            findings.append("%s:%s: %s" % (rel, e.lineno, e.msg))
            continue
        scope = {}
        for func in reversed([n for n in ast.walk(tree) if isinstance(n, (ast.FunctionDef, ast.AsyncFunctionDef))]):
            for node in ast.walk(func):
                scope[id(node)] = func
        for node in ast.walk(tree):
            if not (isinstance(node, ast.Call) and isinstance(node.func, ast.Attribute) and node.func.attr == "want"):
                continue
            wants += 1
            if any(k.arg == "of" for k in node.keywords):
                continue
            cond = node.args[1] if len(node.args) > 1 else next((k.value for k in node.keywords if k.arg == "cond"), None)
            if cond is None:
                continue
            func = scope.get(id(node))
            why = empty_true(cond, collection_names(func) if func else set())
            if why:
                findings.append("%s:%d: a want over a collection without of= (%s)" % (rel, node.lineno, why))
    return wants, "%d wants" % wants, findings


# ---------------------------------------------------------------- exceptions

# Each list of exceptions, with the goal whose checker reads it. Whether a line is dead depends on what the rule
# examines, so only that checker can tell; this table makes a new list without such a rule a finding.
EXCEPTION_LISTS = {
    "scripts/core-libc-allowed.txt": ("G-CORE-LIBC-CALLS", "scripts/check-libc-calls.py"),
    "scripts/diag-order-exceptions.txt": ("G-CORE-DIAG-APPEND", "scripts/rules_core.py"),
    "scripts/empty-parens-exceptions.txt": ("G-REPO-TEST-NAMES", "scripts/check-test-names.py"),
    "scripts/japanese-allowed.txt": ("G-DOCS-ENGLISH", "scripts/check-english.sh"),
    "scripts/lang-items-allow.txt": ("G-CORE-LANG-ITEMS", "scripts/check-lang-items.py"),
    "scripts/limit-bounds.txt": ("G-CORE-LIMIT-PAIRS", "scripts/check-limit-pairs.py"),
    "scripts/plan-deps-exceptions.txt": ("G-REPO-NO-PLAN-DEPS", "scripts/check-gates.py"),
    "scripts/red-first-exceptions.txt": ("G-REPO-EXCEPTIONS", "scripts/check-red-first.sh"),
    "scripts/safety-sweep-exceptions.txt": ("G-REPO-EXCEPTIONS", "scripts/safety-sweep.py"),
    "scripts/selftest-exceptions.txt": ("G-REPO-SELFTEST-COVERAGE", "scripts/check-selftests.sh"),
    "scripts/test-names-exceptions.txt": ("G-REPO-TEST-NAMES", "scripts/check-test-names.py"),
    "scripts/unknown-exceptions.txt": ("G-CORE-UNKNOWNS", "scripts/check-unknowns.py"),
    "scripts/unread-fields.txt": ("G-CORE-UNREAD-FIELDS", "scripts/rules_core.py"),
    "scripts/workflow-exceptions.txt": ("G-REPO-SETUP", "scripts/check-gates.py"),
}
# The lists that state a policy rather than excuse findings of a rule.
POLICY_LISTS = {
    "scripts/agent-allow.txt": "the agents' permissions",
    "scripts/email-allowed.txt": "the addresses that a commit, a tag or a tracked file may hold",
    "scripts/separation-rules.txt": "the rules of separation, whose third field takes paths out of both sides",
}
LIST_NAME = re.compile(r"scripts/[^/]+-(?:exceptions|allow|allowed)\.txt|scripts/unread-fields\.txt")


def cmd_exceptions(repo):
    """Each list of exceptions is a key of EXCEPTION_LISTS whose goal runs its checker at a gate and whose checker's
    self-test has a case stale-STEM; every other list is a policy of POLICY_LISTS."""
    findings = []
    for f in sorted(repo.tracked):
        if LIST_NAME.fullmatch(f) and f not in EXCEPTION_LISTS and f not in POLICY_LISTS:
            findings.append("%s: neither a key of EXCEPTION_LISTS nor a policy of POLICY_LISTS in "
                            "scripts/check-gates.py" % f)
    for f in sorted(POLICY_LISTS):
        if f not in repo.tracked:
            findings.append("%s: not a tracked file" % f)
    ci_jobs = {s.split()[0] for _, s in data_lines(repo, "ci/jobs.txt")}
    rows = {}
    for _, s in data_lines(repo, TABLE):
        parts = s.split("\t")
        if len(parts) >= 5:
            rows.setdefault(parts[0], []).append((set(parts[1].split(",")), parts[4]))
    tests = {}
    for checker, _, _, cmd in selftest_lines(repo):
        tests.setdefault(checker, []).extend(w for w in cmd.split() if w in repo.tracked)
    lines = 0
    for f, (goal, checker) in sorted(EXCEPTION_LISTS.items()):
        if f not in repo.tracked:
            findings.append("%s: not a tracked file" % f)
        else:
            lines += len(list(data_lines(repo, f)))
        if goal not in rows:
            findings.append("%s: the goal %s has no row in %s" % (f, goal, TABLE))
            continue
        if not any(gates & ({"lint", "lint2"} | ci_jobs) for gates, _ in rows[goal]):
            findings.append("%s: the goal %s has no lint, lint2 or CI gate" % (f, goal))
        if not any(checker in cmd.split() for _, cmd in rows[goal]):
            findings.append("%s: no row of %s runs %s" % (f, goal, checker))
        case = "stale-" + os.path.basename(f)[:-len(".txt")]
        named = re.compile(r"(?<![\w-])%s(?![\w-])" % re.escape(case))
        if not any(named.search(repo.read(t) or "") for t in tests.get(checker, [])):
            findings.append("%s: the self-test of %s has no case %s" % (f, checker, case))
    return len(EXCEPTION_LISTS), "%d lists, %d lines" % (len(EXCEPTION_LISTS), lines), findings


# ---------------------------------------------------------------- the index of ended plans

INDEX = PLAN_PATH + "README.md"
ENDED = "## Ended plans"
ENDED_CELLS = 5
TABLE_SEPARATOR = re.compile(r"^\|(?:\s*:?-+:?\s*\|)+$")
CELL_BAR = re.compile(r"(?<!\\)\|")
ROW_FILE = re.compile(r"`([^`/]+\.md)`")


def cmd_ended(repo):
    """INDEX has one table under ENDED, of ENDED_CELLS cells a row, with no row outside it; no file a row names is
    still a file of PLAN_PATH."""
    lines = repo.lines(INDEX)
    if not lines:
        return 0, "0 plans", ["%s: missing" % INDEX]
    if ENDED not in lines:
        return 0, "0 plans", ["%s: no section %s" % (INDEX, ENDED)]
    findings = []
    start = lines.index(ENDED) + 1
    first = next((i for i in range(start, len(lines)) if lines[i].startswith("|")), None)
    table = []
    if first is None:
        findings.append("%s: no table under %s" % (INDEX, ENDED))
    else:
        end = first
        while end < len(lines) and lines[end].startswith("|"):
            end += 1
        table = list(range(first, end))
    for i, line in enumerate(lines):
        if line.startswith("|") and i not in table:
            findings.append("%s:%d: a row outside the table" % (INDEX, i + 1))
    if len(table) >= 2 and not TABLE_SEPARATOR.match(lines[table[1]]):
        findings.append("%s:%d: not the separator row of the table" % (INDEX, table[1] + 1))
    for i in table:
        cells = len(CELL_BAR.split(lines[i].strip())) - 2
        if cells != ENDED_CELLS:
            findings.append("%s:%d: %d cells, want %d" % (INDEX, i + 1, cells, ENDED_CELLS))
    rows = table[2:]
    for i in rows:
        m = ROW_FILE.search(CELL_BAR.split(lines[i])[1])
        if m and PLAN_PATH + m.group(1) in repo.tracked:
            findings.append("%s:%d: %s is a file of %s, which an ended plan leaves" % (INDEX, i + 1, m.group(1),
                                                                                     PLAN_PATH))
    return len(rows), "%d plans" % len(rows), findings


COMMANDS = {"ended": cmd_ended, "exceptions": cmd_exceptions, "lists": cmd_lists, "plans": cmd_plans,
            "rules": cmd_rules, "workflows": cmd_workflows}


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
    repo = Repo(os.path.abspath(root))
    n, counts, findings = COMMANDS[args.command](repo)
    for f in findings:
        print(f)
    print("%s: %s, %d findings" % (args.command, counts, len(findings)))
    return 0 if n > 0 and not findings else 1


if __name__ == "__main__":
    sys.exit(main())
