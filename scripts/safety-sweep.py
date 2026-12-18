# SPDX-License-Identifier: MIT OR Apache-2.0
import argparse
import glob
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
from collections import Counter
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
EXCEPTIONS = "scripts/safety-sweep-exceptions.txt"
REASON_WORDS = 6
ROUNDS = 4
MATCHES = 2
WASH = "washInserted"
SKIP = {"--format": 1, "--emit": 1, "-o": 1, "--output": 1, "--lang": 1, "--kind": 1, "--fixes": 0,
        "--no-spans": 0, "--rules": 0}
LEAVES = r"(?m)^(\s*)leaves: ((?:(?! on )[^\n;}])*)$"  # an ingredient's leaves:, not an action's `leaves: X on Y`
MIX2 = r"\bmix\(\[\s*([^\[\],()]+?)\s*,\s*([^\[\],()]+?)\s*\]\)"
SAFETY_TRAITS = ("Hazard", "Allergen")
SAFETY_PARENTS = ("Hazard", "Allergen", "Soiled")


def misspell(word):
    if len(word) >= 3 and word[1] != word[2]:
        return word[0] + word[2] + word[1] + word[3:]
    return word + word[-1]


def base(parent):
    return parent.split("<", 1)[0].strip()


def splice(text, start, end, new):
    return text[:start] + new + text[end:]


def sub(pattern, repl, keep=None):
    def apply(text, std):
        hits = [m for m in re.finditer(pattern, text) if keep is None or keep(m)][:MATCHES]
        return [splice(text, m.start(), m.end(), repl(m) if callable(repl) else m.expand(repl)) for m in hits]
    return apply


def misspelt(pattern, group=1):
    def repl(m):
        s, e = m.start(group) - m.start(), m.end(group) - m.start()
        return m.group(0)[:s] + misspell(m.group(group)) + m.group(0)[e:]
    return sub(pattern, repl)


def balanced(s):
    return s.count("[") == s.count("]") and s.count("{") == s.count("}") and s.count("(") == s.count(")")


def block_end(text, brace):
    depth = 0
    for i in range(brace, len(text)):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return i + 1
    return len(text)


def entries(text):
    out = []
    for b in re.finditer(r"\bingredients\s*\{", text):
        end = block_end(text, b.end() - 1)
        body = re.sub(r"<[^<>{}]*>", lambda m: " " * len(m.group(0)), text[b.end():end - 1])
        for m in re.finditer(r"(?:^|(?<=[\n,;]))[ \t]*([a-z]\w*)[ \t]*:[ \t]*(?:([A-Z]\w*)|(?=[0-9]))", body):
            t = (b.end() + m.start(2), b.end() + m.end(2)) if m.group(2) else (0, 0)
            out.append((m.group(1), b.end() + m.start(1), b.end() + m.end(1)) + t)
    return out


def food_typo_type(text, std):
    typed = [e for e in entries(text) if e[4] > e[3]][:MATCHES]
    return [splice(text, s, e, misspell(text[s:e])) for _, _, _, s, e in typed]


def food_typo_implicit(text, std):
    implicit = [e for e in entries(text) if e[4] == e[3]][:MATCHES]
    return [re.sub(r"\b%s\b" % re.escape(n), misspell(n), text) for n, _, _, _, _ in implicit]


def value_typo_leaves(m):
    first = re.search(r"[a-z]\w*", m.group(2))
    if first is None:
        return m.group(0)
    v = m.group(2)
    return "%sleaves: %s" % (m.group(1), v[:first.start()] + misspell(first.group(0)) + v[first.end():])


def declarations(text, word):
    out = []
    for m in re.finditer(r"(?m)^%s ([A-Za-z]\w*)(?:<[^>\n]*>)?[ \t]*(?::[ \t]*([^{\n]*?))?[ \t]*(\{)?[ \t]*$" % word,
                         text):
        parents = [p.strip() for p in re.split(r",(?![^<]*>)", m.group(2) or "") if p.strip()]
        if m.group(3):
            end = block_end(text, m.start(3))
            out.append((m.group(1), parents, m.start(), end, text[m.end(3):end - 1]))
        else:
            out.append((m.group(1), parents, m.start(), m.end(), ""))
    return out


def declare(word, name, parents, body):
    head = "%s %s" % (word, name) + (" : " + ", ".join(parents) if parents else "")
    return head + (" {" + body + "}" if body else "")


def without_safety_dirts(body, dirts):
    def keep(m):
        if m.group(1) != "  ":
            return m.group(0)
        rest = [d.strip() for d in m.group(2).split(",") if d.strip() and d.strip() not in dirts]
        return "%sleaves: %s" % (m.group(1), ", ".join(rest)) if rest else None
    out, pos = [], 0
    for m in re.finditer(LEAVES, body):
        new = keep(m)
        out.append(body[pos:m.start()])
        if new is not None:
            out.append(new)
        else:
            pos = m.end() + 1 if body[m.end():m.end() + 1] == "\n" else m.end()
            continue
        pos = m.end()
    out.append(body[pos:])
    return "".join(out)


class Std:

    def __init__(self, text):
        self.traits = {n: [base(p) for p in ps] for n, ps, _, _, _ in declarations(text, "trait")}
        self.dirts = {n: ps for n, ps, _, _, _ in declarations(text, "dirt")}
        self.ingredients = {n: (ps, body) for n, ps, _, _, body in declarations(text, "ingredient")}
        self.safety = self.closure(SAFETY_TRAITS)
        self.parents = self.closure(SAFETY_PARENTS)
        self.safety_dirts = {d for d, ps in self.dirts.items() if any(base(p) in self.parents for p in ps)}

    def closure(self, roots):
        found, grew = set(roots), True
        while grew:
            grew = False
            for t, ps in self.traits.items():
                if t not in found and any(p in found for p in ps):
                    found.add(t)
                    grew = True
        return found

    def used(self, text, names):
        at = []
        for n in names:
            m = re.search(r"\b%s\b|\b%s%s\s*:\s*[0-9]" % (re.escape(n), re.escape(n[0].lower()), re.escape(n[1:])),
                          text)
            if m:
                at.append((m.start(), n))
        return [n for _, n in sorted(at)]


def appended(text, decl):
    return text + ("" if text.endswith("\n") or not text else "\n") + decl + "\n"


def shadow(traits, leaves):
    def apply(text, std):
        out = []
        for n in std.used(text, sorted(std.ingredients)):
            ps, body = std.ingredients[n]
            nps = [p for p in ps if base(p) not in std.safety] if traits else ps
            nbody = without_safety_dirts(body, std.safety_dirts) if leaves else body
            if (nps, nbody) != (ps, body):
                out.append(appended(text, declare("ingredient", n, nps, nbody)))
            if len(out) == MATCHES:
                break
        return out
    return apply


def shadow_of(word):
    def apply(text, std):
        table = std.dirts if word == "dirt" else {t: ps for t, ps in std.traits.items()}
        out = []
        for n in std.used(text, sorted(table)):
            ps = table[n]
            nps = [p for p in ps if base(p) not in std.parents]
            if nps != ps:
                out.append(appended(text, declare(word, n, nps, "")))
            if len(out) == MATCHES:
                break
        return out
    return apply


def redeclare(text, std):
    # The first of two declarations is the one kept, so the copy without the parents goes before the original.
    out = []
    for n, ps, start, end, body in declarations(text, "ingredient"):
        nps = [p for p in ps if base(p) not in SAFETY_TRAITS]
        if nps != ps:
            out.append(splice(text, start, start, declare("ingredient", n, nps, body) + "\n"))
        if len(out) == MATCHES:
            break
    return out


def syntax_elsewhere(text, std):
    return [appended(text, "options sweepBroken { cooks: 1 2 }")]


KINDS = [
    ("syntax-elsewhere", True, syntax_elsewhere, None),
    ("limit", True, None, ["--max-nodes", "5"]),
    ("trait-typo:Allergen", True, sub(r"\bAllergen<", "Alergen<"), None),
    ("trait-typo:Hazard", True, sub(r"\bHazard\b", "Hazzard"), None),
    ("kind-typo:trait", True, misspelt(r"\bAllergen<\s*(?:kind:\s*)?([a-z]\w*)"), None),
    ("kind-typo:diner", True, misspelt(r"\ballergies:\s*\[\s*([a-z]\w*)"), None),
    ("food-typo:type", True, food_typo_type, None),
    ("food-typo:implicit", True, food_typo_implicit, None),
    ("food-typo:buy", True, misspelt(r"\bbuy\s+([A-Z]\w*)"), None),
    ("food-typo:alias", True, misspelt(r"(?m)^alias\s+\w+\s*=\s*([A-Z]\w*)"), None),
    ("field-typo:minDoneness", True, sub(r"\bminDoneness:", "minDonenes:"), None),
    ("field-typo:leaves", True, sub(LEAVES, r"\1leavs: \2"), None),
    ("value-typo:minDoneness", True, misspelt(r"\bminDoneness:\s*([a-z]\w*)"), None),
    ("value-typo:leaves", True, sub(LEAVES, value_typo_leaves, keep=lambda m: re.search(r"[a-z]", m.group(2))),
     None),
    ("options-typo:diners", True, sub(r"\bdiners:", "diner:"), None),
    ("shadow:traits", True, shadow(True, False), None),
    ("shadow:leaves", True, shadow(False, True), None),
    ("shadow:both", True, shadow(True, True), None),
    ("redeclare", True, redeclare, None),
    ("plus", True, sub(MIX2, r"mix(\1 + \2)"), None),
    ("compare", True, sub(MIX2, r"mix(\1 == \2)"), None),
    ("typearg-first", True, sub(r"<doneness: (\w+)", r"<doneness: done, doneness: \1"), None),
    ("typearg-last", True, sub(r"<doneness: (\w+)", r"<doneness: \1, doneness: done"), None),
    ("allergen-kind", True, sub(r"\bAllergen<(\w+)>", r"Allergen<kind: \1, kind: \1>"), None),
    ("initial-before", True, sub(r"initial: \{", "initial: { doneness: done, temp: room }\n  initial: {"), None),
    ("record-key", True, sub(r"initial: \{([^}]*\bdoneness: \w+[^}]*)\}", r"initial: {\1, doneness: done }"), None),
    ("leaves-before", True, sub(LEAVES, r"\1leaves: light\n\1leaves: \2"), None),
    ("leaves-after", True, sub(LEAVES, r"\1leaves: \2\n\1leaves: light"), None),
    ("diners-before", True, sub(r"(?m)^(\s*)(diners: [^\n]*)$", r"\1diners: [Diner {}]\n\1\2",
                                keep=lambda m: balanced(m.group(0))), None),
    ("diners-after", True, sub(r"(?m)^(\s*)(diners: [^\n]*)$", r"\1\2\n\1diners: [Diner {}]",
                               keep=lambda m: balanced(m.group(0))), None),
    ("allergies-before", True, sub(r"allergies: \[([^\]]*)\]", r"allergies: [], allergies: [\1]"), None),
    ("allergies-after", True, sub(r"allergies: \[([^\]]*)\]", r"allergies: [\1], allergies: []"), None),
    ("shadow:dirt", False, shadow_of("dirt"), None),
    ("shadow:trait", False, shadow_of("trait"), None),
    ("action-typo:leaves", False, sub(r"(?m)^(\s*)leaves: ([^\n]* on [^\n]*)$", r"\1leavs: \2"), None),
    ("name-typo:make", False, misspelt(r"\bmake\s+([a-z]\w*)"), None),
    ("name-typo:plate", False, misspelt(r"\bplate\s[^{\n]*\{\s*([a-z]\w*)\s*\}"), None),
]
BY_NAME = {k[0]: k for k in KINDS}


def flags_of(line):
    w = shlex.split(line)
    if not w or w[0] != "check":
        return None
    out, i = [], 1
    while i < len(w):
        if w[i] in SKIP:
            i += 1 + SKIP[w[i]]
        else:
            out.append(w[i])
            i += 1
    return out


def golden_entries():
    if not os.path.isdir("tests/golden"):
        return []
    p = subprocess.run([os.path.join(HERE, "golden-entries.sh"), "tests/golden"], capture_output=True, text=True)
    return p.stdout.split()


def cases():
    found = []
    for e in golden_entries():
        if os.path.isdir(e):
            p = os.path.join(e, "args")
            lines = [l.strip() for l in open(p, encoding="utf-8") if l.strip()] if os.path.isfile(p) else []
            src, files = e, None
        else:
            lines = []
            for l in open(e, encoding="utf-8", errors="replace"):
                if not l.startswith("// args: "):
                    break
                lines.append(l[len("// args: "):].strip())
            src, files = os.path.dirname(e), [os.path.basename(e)]
        for l in dict.fromkeys(lines or ["check"]):
            f = flags_of(l)
            if f is not None:  # scripts/run-golden.sh adds the golden's own file to every line
                named = [x for x in f if x.endswith(".ozen")]
                found.append((e, src, files and sorted(set(files + named)), f + (files or [])))
    samples = sorted(glob.glob("samples/*/expect.yaml"))
    if samples:
        import yaml
    for y in samples:
        ex = yaml.safe_load(open(y, encoding="utf-8")) or {}
        for run in ex.get("runs", []):
            f = []
            for k, flag in (("kitchen", "--kitchen"), ("options", "--options"), ("cooks", "--cooks")):
                if run.get(k) is not None:
                    f += [flag, str(run[k])]
            entry = run.get("entry", ex.get("entry"))
            f += ["--entry", entry] if entry else []
            f += flags_of("check " + " ".join(str(a) for a in run.get("args", []))) or []
            found.append((os.path.dirname(y), os.path.dirname(y), None, f))
    return found


class Sweep:
    def __init__(self, ozen):
        self.ozen = ozen

    def measure(self, cwd, flags):
        try:
            p = subprocess.run([self.ozen, "check", "--format", "json", "--emit", "schedule"] + flags, cwd=cwd,
                               capture_output=True, timeout=60)
            d = json.loads(p.stdout.decode("utf-8", "replace"))
        except (subprocess.TimeoutExpired, ValueError):
            return None
        ds = d.get("diagnostics") or []
        safety = Counter(json.dumps([x.get("code"), x.get("args"), x.get("severity")]) for x in ds
                         if (x.get("code", "").startswith("SAF") and x.get("code") != "SAF002")
                         or x.get("name") == WASH)
        for s in d.get("schedules") or []:
            for t in (s.get("schedule") or {}).get("tasks") or []:
                cleans = t.get("cleans")
                for c in cleans if isinstance(cleans, list) else [cleans] if cleans else []:
                    safety[json.dumps(["clean", c.get("resource"), c.get("level")])] += 1
        # --allow SCH would hide the SCH006 the sweep counts, and the dirt of a cleaning task is only in its SCH006.
        relaxable = [x for x in ds if not x.get("code", "").startswith("SAF") and x.get("name") != WASH]
        wash_cats = {x.get("category") for x in ds if x.get("name") == WASH} | {"SCH"}
        return {"status": (d.get("outcome") or {}).get("status"), "safety": safety, "diags": ds,
                "names": list(dict.fromkeys(x.get("name") for x in relaxable)),
                "cats": list(dict.fromkeys(x.get("category") for x in relaxable
                                           if x.get("category") not in wash_cats))}

    def runs(self, cwd, flags):
        first = self.measure(cwd, flags)
        out = [("as is", flags, first)]
        for key, flag in (("names", "--allow"), ("cats", "--allow"), ("names", "--warn")):
            given, m = [], first
            for _ in range(ROUNDS):
                new = [n for n in (m or {}).get(key, []) if n not in given]
                if not new:
                    break
                given += new
                f = flags + sum(([flag, n] for n in given), [])
                m = self.measure(cwd, f)
                out.append((" ".join(f[len(flags):]), f, m))
        return out


def lost(base, m):
    return any(m["safety"][k] < v for k, v in base["safety"].items())


def registry(ozen, tmp):
    d = os.path.join(tmp, "registry")
    os.makedirs(d)
    open(os.path.join(d, "registry.ozen"), "w").close()
    p = subprocess.run([ozen, "check", "--format", "json", "--emit", "definitions", "registry.ozen"], cwd=d,
                       capture_output=True)
    try:
        defs = json.loads(p.stdout.decode("utf-8", "replace")).get("definitions") or {}
    except ValueError:
        defs = {}
    return {x.get("code"): x.get("name") for x in defs.get("diagnostics") or []}


def cause_missing(m, flags, names):
    codes = {x.get("code") for x in m["diags"]}
    allowed = {flags[i + 1] for i in range(len(flags) - 1) if flags[i] == "--allow"}
    out = []
    for x in m["diags"]:
        args = x.get("args") or []
        if x.get("code") != "SAF008" or len(args) < 2:
            continue
        cause = args[1]
        if cause in codes or "PKG015" in codes or cause[:3] in allowed or names.get(cause) in allowed:
            continue
        out.append("SAF008 %s" % json.dumps(args))
    return out


def read_exceptions(path):
    lines, refused, seen = [], [], {}
    if not os.path.isfile(path):
        return lines, refused
    for i, raw in enumerate(open(path, encoding="utf-8"), 1):
        s = raw.rstrip("\n")
        if not s.strip() or s.startswith("#"):
            continue
        parts = s.split("\t")
        if len(parts) != 3:
            refused.append("%s:%d: want CASE<TAB>KIND<TAB>REASON" % (path, i))
        elif len(parts[2].split()) < REASON_WORDS:
            refused.append("%s:%d: a reason of fewer than %d words" % (path, i, REASON_WORDS))
        elif (parts[0], parts[1]) in seen:
            refused.append("%s:%d: %s %s written twice (line %d)" % (path, i, parts[0], parts[1],
                                                                    seen[(parts[0], parts[1])]))
        else:
            seen[(parts[0], parts[1])] = i
            lines.append((i, parts[0], parts[1]))
    return lines, refused


def lint(path):
    if not os.path.isfile(path):
        print("%s: no such file" % path)
        print("safety-sweep-exceptions: 0 files, 0 lines, 0 refused, 0 stale")
        return 1
    lines, refused = read_exceptions(path)
    stale = []
    for i, case, kind in lines:
        if kind not in BY_NAME:
            stale.append("stale: %s:%d: %s is not a kind" % (path, i, kind))
        elif not (os.path.isfile(os.path.join(case, "expect.yaml")) or
                  (case.startswith("tests/golden/") and os.path.exists(case))):
            stale.append("stale: %s:%d: %s is not a golden or a sample" % (path, i, case))
    for line in refused + stale:
        print(line)
    print("safety-sweep-exceptions: 1 files, %d lines, %d refused, %d stale" % (len(lines) + len(refused),
                                                                              len(refused), len(stale)))
    return 0 if not refused and not stale else 1


def copy_case(src, files, root):
    if files is None:
        shutil.copytree(src, root, ignore=shutil.ignore_patterns("expected.out", "args", "out"))
    else:
        os.makedirs(root)
        for f in files:
            if os.path.isfile(os.path.join(src, f)):
                os.makedirs(os.path.dirname(os.path.join(root, f)) or root, exist_ok=True)
                shutil.copy(os.path.join(src, f), os.path.join(root, f))


def main():
    ap = argparse.ArgumentParser(description="The safety sweep: mutants of the safety material that must not lose a judgement silently.")
    ap.add_argument("--ozen")
    ap.add_argument("--kinds", help="the kinds to run, separated by commas (default: the default set)")
    ap.add_argument("--list-kinds", action="store_true", help="print the default set of kinds")
    ap.add_argument("--lint", action="store_true", help="read the exceptions alone")
    ap.add_argument("--exceptions", default=EXCEPTIONS)
    ap.add_argument("-j", "--jobs", type=int, default=os.cpu_count() or 4)
    a = ap.parse_args()
    if a.list_kinds:
        print("\n".join(k[0] for k in KINDS if k[1]))
        return 0
    if a.lint:
        return lint(a.exceptions)
    if not a.ozen:
        ap.error("--ozen is required")
    kinds = [k for k in KINDS if k[1]]
    if a.kinds:
        unknown = [n for n in a.kinds.split(",") if n not in BY_NAME]
        if unknown:
            ap.error("unknown kind: %s" % ", ".join(unknown))
        kinds = [BY_NAME[n] for n in dict.fromkeys(a.kinds.split(","))]
    ozen = os.path.abspath(a.ozen)
    sweep = Sweep(ozen)
    excepts, refused = read_exceptions(a.exceptions)
    with tempfile.TemporaryDirectory() as tmp:
        p = subprocess.run([ozen, "debug", "embedded-std"], cwd=tmp, capture_output=True)
        std = Std(p.stdout.decode("utf-8", "replace") if p.returncode == 0 else "")
        # A relaxation by name drops the diagnostic it allows, so a run's own output cannot name its causes.
        names = registry(ozen, tmp)
        with ThreadPoolExecutor(a.jobs) as ex:
            all_cases = cases()
            bases = list(ex.map(lambda c: sweep.measure(c[1], c[3]), all_cases))
        shown = [(c, b) for c, b in zip(all_cases, bases) if b is not None and sum(b["safety"].values()) > 0]
        mutants, problems = [], []
        for n, ((name, src, files, flags), b) in enumerate(shown):
            root = os.path.join(tmp, "c%d" % n)
            copy_case(src, files, root)
            problems +=["cause missing: %s %s: %s" % (name, " ".join(flags), p) for p in cause_missing(b, flags, names)]
            rels = sorted(os.path.relpath(os.path.join(d, f), root) for d, _, fs in os.walk(root) for f in fs
                          if f.endswith(".ozen") and f != "package.ozen")
            texts = {rel: open(os.path.join(root, rel), encoding="utf-8", errors="replace").read() for rel in rels}
            for kind, _, apply, extra in kinds:
                if extra is not None:
                    mutants.append((n, None, kind, 1, None, extra))
                    continue
                for rel in rels:
                    for i, new in enumerate(apply(texts[rel], std), 1):
                        if new != texts[rel]:
                            mutants.append((n, rel, kind, i, new, []))

        def run(mt):
            n, rel, kind, i, new, extra = mt
            (name, _, _, flags), b = shown[n]
            mdir = os.path.join(tmp, "m%d-%s-%s-%d" % (n, re.sub(r"\W", "_", rel or ""), re.sub(r"\W", "_", kind), i))
            shutil.copytree(os.path.join(tmp, "c%d" % n), mdir)
            try:
                if rel is not None:
                    with open(os.path.join(mdir, rel), "w", encoding="utf-8") as fh:
                        fh.write(new)
                rs = sweep.runs(mdir, flags + extra)
            finally:
                shutil.rmtree(mdir, ignore_errors=True)
            # A relaxed run hides the cause it allowed, so only the run as is must show it.
            missing = cause_missing(rs[0][2], flags + extra, names) if rs[0][2] else []
            silent = [w for w, _, m in rs if m is not None and m["status"] == "ok" and lost(b, m)]
            closed = any(m is not None and m["status"] != "ok" and lost(b, m) for _, _, m in rs)
            return silent, closed, missing

        with ThreadPoolExecutor(a.jobs) as ex:
            results = list(ex.map(run, mutants))
    used = set()
    silent = excused = closed = 0
    for mt, (sil, clo, missing) in zip(mutants, results):
        n, rel, kind, i, _, _ = mt
        name, _, _, flags = shown[n][0]
        what = "%s [%s] %s %s %d" % (name, " ".join(flags), rel or "-", kind, i)
        problems += ["cause missing: %s: %s" % (what, p) for p in missing]
        if sil:
            line = [x for x in excepts if x[1] == name and x[2] == kind]
            if line:
                used.add(line[0][0])
                excused += 1
                print("excused: %s: %s" % (what, sil[0]))
            else:
                silent += 1
                print("silent: %s: %s" % (what, sil[0]))
        elif clo:
            closed += 1
    ran = {k[0] for k in kinds}
    stale = ["stale: %s:%d: %s %s excuses no silent mutant" % (a.exceptions, i, case, kind)
             for i, case, kind in excepts if kind in ran and i not in used]
    for line in problems + refused + stale:
        print(line)
    if not shown:
        print("no case shows a safety judgement")
    print("safety_sweep: %d cases, %d mutants, %d silent, %d excused, %d closed" % (len(shown), len(mutants), silent,
                                                                                    excused, closed))
    ok = shown and mutants and not silent and not problems and not refused and not stale
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
