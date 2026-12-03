#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

# Checks that each run of each sample without a `choose` has the schedule it had before: the
# same tasks in the same order at the same times, with the same cooks and waves. The runs and
# their commands are those of tests/samples/check.py, and the schedules before are the files
# <sample>--<run>.json of a folder.

import argparse
import json
import os
import re
import subprocess
import sys
from fractions import Fraction

import yaml

CHOOSE = re.compile(r"\bchoose\b")
WAVE_KEYS = ("after", "gap", "serveAt")
TASK_KEYS = ("kind", "op", "start", "endLo", "endHi", "cook", "unattended", "wave", "uses")
# Not compared: id, food, leaves and targets of a task (deps are compared by position), and
# rules, resources, dishes, holds, schemaVersion, cleanup and level.
SHOWN = 8


def value(v):
    """A value to compare: a time is a fraction, whatever its numerator and denominator."""
    if isinstance(v, dict) and set(v) == {"num", "den"}:
        num, den = v["num"], v["den"]
        if isinstance(num, int) and isinstance(den, int) and den != 0:
            return Fraction(num, den)
    return v


def show(v):
    return str(v) if isinstance(v, Fraction) else json.dumps(v, ensure_ascii=False, sort_keys=True)


def dep_positions(tasks):
    """The deps of each task as positions in the list of tasks, since ids may be renumbered."""
    position = {t.get("id"): i + 1 for i, t in enumerate(tasks)}
    return [sorted({position.get(d, 0) for d in t.get("deps") or []}) for t in tasks]


def differences(before, now):
    found = []
    was_all, now_all = before.get("schedules"), now.get("schedules")
    if not isinstance(was_all, list) or not isinstance(now_all, list):
        return ["no list of schedules"]
    was_names = [s.get("name") for s in was_all]
    now_names = [s.get("name") for s in now_all]
    if was_names != now_names:
        return [f"schedules {show(now_names)}, were {show(was_names)}"]
    for was_item, now_item in zip(was_all, now_all):
        where = f"schedule {was_item.get('name')}"
        was, cur = was_item.get("schedule") or {}, now_item.get("schedule") or {}
        if cur.get("cooks") != was.get("cooks"):
            found.append(f"{where}: cooks {show(cur.get('cooks'))}, was {show(was.get('cooks'))}")
        was_waves, cur_waves = was.get("waves") or [], cur.get("waves") or []
        if len(cur_waves) != len(was_waves):
            found.append(f"{where}: {len(cur_waves)} waves, were {len(was_waves)}")
        for i, (w, c) in enumerate(zip(was_waves, cur_waves), 1):
            for key in WAVE_KEYS:
                if value(c.get(key)) != value(w.get(key)):
                    found.append(f"{where}: wave {i}: {key} {show(value(c.get(key)))}, "
                                 f"was {show(value(w.get(key)))}")
        was_tasks, cur_tasks = was.get("tasks") or [], cur.get("tasks") or []
        if len(cur_tasks) != len(was_tasks):
            found.append(f"{where}: {len(cur_tasks)} tasks, were {len(was_tasks)}")
        was_deps, cur_deps = dep_positions(was_tasks), dep_positions(cur_tasks)
        for i, (w, c) in enumerate(zip(was_tasks, cur_tasks)):
            task = f"{where}: task {i + 1} ({w.get('kind')} {w.get('op')})"
            for key in TASK_KEYS:
                if value(c.get(key)) != value(w.get(key)):
                    found.append(f"{task}: {key} {show(value(c.get(key)))}, was {show(value(w.get(key)))}")
            if cur_deps[i] != was_deps[i]:
                found.append(f"{task}: deps on tasks {cur_deps[i]}, were {was_deps[i]}")
    return found


def has_choose(sample):
    for base, _dirs, names in os.walk(sample):
        for name in names:
            if name.endswith(".ozen"):
                with open(os.path.join(base, name), encoding="utf-8", errors="replace") as f:
                    if CHOOSE.search(f.read()):
                        return True
    return False


def command(ozen, expect, run):
    """The command of tests/samples/check.py for a run, with the schedule as its only output."""
    entry = run.get("entry", expect.get("entry"))
    cmd = [ozen, "check", "--format", "json", "--emit", "schedule"]
    if run.get("kitchen"):
        cmd += ["--kitchen", run["kitchen"]]
    if run.get("options"):
        cmd += ["--options", run["options"]]
    if run.get("cooks") is not None:
        cmd += ["--cooks", str(run["cooks"])]
    if entry:
        cmd += ["--entry", entry]
    cmd += [str(a) for a in run.get("args", [])]
    return cmd


def check_run(ozen, sample, expect, run, before_path):
    """The differences of one run from its schedule before, as a list of texts."""
    try:
        with open(before_path, encoding="utf-8") as f:
            before = json.load(f)
    except OSError:
        return [f"no schedule before: {before_path}"]
    except ValueError:
        return [f"not JSON: {before_path}"]
    try:
        proc = subprocess.run(command(ozen, expect, run), cwd=sample, capture_output=True, timeout=60)
    except (OSError, subprocess.TimeoutExpired) as e:
        return [f"cannot run ozen: {e}"]
    try:
        now = json.loads(proc.stdout.decode("utf-8"))
    except ValueError:
        now = None
    if not isinstance(now, dict) or not isinstance(before, dict):
        detail = proc.stderr.decode("utf-8", "replace").strip()[:200]
        return ["no JSON output" + (f": {detail}" if detail else "")]
    try:
        return differences(before, now)
    except (AttributeError, TypeError) as e:
        return [f"cannot compare: {e}"]


def main(argv):
    parser = argparse.ArgumentParser()
    parser.add_argument("--before", required=True, metavar="DIR")
    parser.add_argument("--ozen", required=True)
    parser.add_argument("dir", metavar="SAMPLES_DIR")
    args = parser.parse_args(argv)
    ozen = os.path.abspath(args.ozen)
    runs, differ = 0, 0
    for name in sorted(os.listdir(args.dir)):
        sample = os.path.join(args.dir, name)
        path = os.path.join(sample, "expect.yaml")
        if not os.path.isfile(path) or has_choose(sample):
            continue
        with open(path, encoding="utf-8") as f:
            expect = yaml.safe_load(f) or {}
        for run in expect.get("runs", []):
            run_name = run.get("name", "run")
            runs += 1
            found = check_run(ozen, sample, expect, run, os.path.join(args.before, f"{name}--{run_name}.json"))
            if found:
                differ += 1
                for text in found[:SHOWN]:
                    sys.stderr.write(f"{name}/{run_name}: {text}\n")
                if len(found) > SHOWN:
                    sys.stderr.write(f"{name}/{run_name}: and {len(found) - SHOWN} more differences\n")
    print(f"schedules: {runs} runs, {differ} differ")
    return 0 if differ == 0 and runs >= 1 else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
