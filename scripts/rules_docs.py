# SPDX-License-Identifier: MIT OR Apache-2.0
import concurrent.futures
import glob
import json
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cli_flags  # noqa: E402
import rulelib  # noqa: E402

OZ = "build/core-gcc-release/ozen"
DOCS = ["README.md", "CONTRIBUTING.md", "cli/README.md", "core/README.md", "stdlib/README.md", "estimates/README.md",
        "renderers/README.md", "bindings/README.md", "spec/README.md", "site/README.md"]
RD_RENDER = "<!-- run: ozen render --kind recipe --lang en soup.ozen -->"


text_lines = rulelib.lines
matching = rulelib.matching


def section(heading, path="README.md"):
    out, fenced, inside = [], False, False
    for line in text_lines(path):
        if line.startswith("```"):
            fenced = not fenced
        if not fenced and line == heading:
            inside = True
            continue
        if inside and not fenced and line.startswith("## "):
            break
        if inside:
            out.append(line)
    return out


def block(marker, path="README.md"):
    out, seen, text = [], False, False
    for line in text_lines(path):
        if not seen:
            seen = line == marker
            continue
        if not text:
            text = line == "```text"
            continue
        if line == "```":
            break
        out.append(line)
    return out


def ozen_example(path="README.md"):
    out, inside = [], False
    for line in text_lines(path):
        if line == "```ozen":
            inside = True
            continue
        if inside and line == "```":
            inside = False
        if inside:
            out.append(line)
    return out


def ozen_check(ozen, args, cwd=None):
    out, _ = rulelib.run([ozen] + args, cwd=cwd)
    return out


def ozen_stdout(ozen, args, cwd=None):
    try:
        return subprocess.run([ozen] + args, capture_output=True, text=True, cwd=cwd).stdout
    except OSError:
        return ""


def claudemd(r):
    text = rulelib.read("CLAUDE.md", "")
    r.ge1("docs/ rule", rulelib.count("docs/", text))
    r.ge1("Japanese rule", rulelib.count("japanese|\u65e5\u672c\u8a9e", text, re.M | re.I))


def anchors(path):
    """The anchors of the headings of a Markdown file outside its fences, as GitHub makes them."""
    out, fenced = set(), False
    for line in text_lines(path):
        if line.lstrip().startswith(("```", "~~~")):
            fenced = not fenced
        elif not fenced and re.match(r"#{1,6} ", line):
            a = re.sub(r"[^a-z0-9 _-]", "", line.lstrip("#").strip().lower()).replace(" ", "-")
            n = 0
            while (a if n == 0 else "%s-%d" % (a, n)) in out:
                n += 1
            out.add(a if n == 0 else "%s-%d" % (a, n))
    return out


def links(r):
    found = []
    for f in DOCS + rulelib.tracked(["docs/*.md", "reference/*.md"]):
        for line in text_lines(f):
            for m in re.findall(r"\]\([^)]+\)", line):
                target = re.sub(r" .*$", "", re.sub(r"\)$", "", re.sub(r"^\]\(", "", m)))
                p, _, anchor = target.partition("#")
                if (p or anchor) and not re.match(r"(https?:|mailto:)", p):
                    found.append((f, p, anchor))
    dead = []
    for f, p, anchor in found:
        x = os.path.relpath(os.path.realpath(os.path.join(os.path.dirname(f), p))) if p else f
        ignored = subprocess.run(["git", "check-ignore", "-q", x], capture_output=True).returncode == 0
        if not os.path.exists(x) or ignored:
            dead.append("%s: %s" % (f, p))
        elif anchor and (not x.endswith(".md") or anchor not in anchors(x)):
            dead.append("%s: %s#%s: no such heading" % (f, p, anchor))
    r.none("dead links", len(found), dead)


def references_into(r, label, pattern, lines):
    r.none(label, len(lines), [l for l in lines if re.search(pattern, l)])


def structure(r):
    readme = text_lines("README.md")
    headings, fenced = [], False
    for l in readme:
        if l.startswith("```"):
            fenced = not fenced
        elif not fenced and l.startswith("## "):
            headings.append(l[3:])
    r.eq("README headings", "Build Documentation License ", "".join(h + " " for h in headings))
    references_into(r, "README links into the docs and plans folders",
                    r"\]\((https://github\.com/atsuki-seo/Ozen/(blob|tree)/[^/)]+/|\./|\.\./|/)?(docs|plans)(/|\)|#)", readme)
    references_into(r, "design and plan file names in README",
                    r"docs/concept\.md|plans/ozen-[a-z-]+\.md", readme)
    references_into(r, "repository URLs into the docs and plans folders in README",
                    r"atsuki-seo/Ozen/(blob|tree)/[^/ )>]+/(docs|plans)\b", readme)
    references_into(r, "reference links into the docs and plans folders in README",
                    r"^ *\[[^]]+\]: *(\./|/)?(docs|plans)(/| |$)", readme)

    b = section("## Build")
    r.ge1("build command", sum("scripts/build-core.sh --only core-gcc-release" in l for l in b))
    r.ge1("build config listed", sum(l.split("\t")[0] == "core-gcc-release" for l in text_lines("scripts/core-configs.txt")))
    r.ge1("toolchain link", sum("](toolchain.txt)" in l for l in b))

    d = "\n".join(section("## Documentation"))
    docs = DOCS[1:]
    r.none("documents without a link from README", len(docs), [p for p in docs if "](%s)" % p not in d])
    r.ge1("introduction page link", sum("](https://atsuki-seo.github.io/Ozen/)" in l for l in d.split("\n")))
    r.none("documents without a title", len(docs), [p for p in docs if not (text_lines(p) or [""])[0].startswith("# ")])

    lic = "\n".join(section("## License"))
    lics = ["LICENSE-MIT", "LICENSE-APACHE", "LICENSE-CC-BY-4.0", "NOTICE"]
    r.none("license file links missing", len(lics), [p for p in lics if "](%s)" % p not in lic])
    notice = text_lines("NOTICE")
    r.ge1("Fluent in NOTICE", sum("Fluent" in l for l in notice))
    r.ge1("SARIF in NOTICE", sum("SARIF" in l for l in notice))

    jobs = [l.split(None, 2) for l in text_lines("ci/jobs.txt") if not re.match(r"[ \t]*(#|$)", l)]
    gates = text_lines("docs/gates.md")
    missing = []
    for parts in jobs:
        j, c = parts[0], parts[2] if len(parts) > 2 else ""
        word = re.compile(r"(?<!\w)%s(?!\w)" % re.escape(c))
        if not any("`%s`" % j in l and word.search(l) for l in gates):
            missing.append(j)
    r.none("CI jobs missing from docs/gates.md", len(jobs), missing)

    r.eq("ozen blocks in README", 1, sum(l == "```ozen" for l in readme))
    r.eq("recipe soup in README", 1, sum(l.startswith("recipe soup") for l in readme))
    r.eq("render run line in README", 1, sum(l == RD_RENDER for l in readme))
    ex = next((i for i, l in enumerate(readme) if l == "```ozen"), None)
    build = [i for i, l in enumerate(readme) if l == "## Build"]
    r.want("example before Build", ex is not None and len(build) == 1 and ex < build[0], "before")
    shown = block(RD_RENDER)
    r.want("render lines", len(shown) >= 5, len(shown))
    r.same("renderers example differs from the README", "\n".join(shown), "\n".join(block(RD_RENDER, "renderers/README.md")))
    r.same("renderers recipe differs from the README", "\n".join(ozen_example()), "\n".join(ozen_example("renderers/README.md")))
    runs = [("cli/README.md", "ozen debug schedule --entry lunch -k kitchen.ozen soup.ozen"),
            ("cli/README.md", "ozen bundle --entry soup"),
            ("renderers/README.md", "ozen render --kind recipe --lang en soup.ozen")]
    bad = []
    for p, run in runs:
        ls = text_lines(p)
        if not (sum(l == "<!-- run: %s -->" % run for l in ls) == 1 and any("`%s`" % run in l for l in ls)):
            bad.append("%s: %s" % (p, run))
    r.none("run lines missing", len(runs), bad)

    names = sorted(os.listdir("reference")) if os.path.isdir("reference") else []
    r.eq("reference names", "README.md ai-guide.md diagnostics.md estimates.md language.md std.md ",
         "".join(n + " " for n in names))
    r.eq("guide markers", 2, len(matching("reference/language.md", r"^<!-- ai-guide:(begin|end) -->$")))
    site = text_lines("site/index.html")
    r.eq("site: reference link", 1, sum("https://github.com/atsuki-seo/Ozen/tree/main/reference\"" in l for l in site))
    r.eq("site: releases link", 1, sum("https://github.com/atsuki-seo/Ozen/releases" in l for l in site))
    r.eq("site: link texts", 2, len({m for l in site for m in re.findall(r">(?:Reference|Releases)</a>", l)}))


def retired_codes():
    return {m.group(1) for m in (re.match(r"\s*OZNI_DIAG_RETIRED\(([A-Z0-9]+)\)", l)
                                 for l in rulelib.lines("core/src/diag_retired.def")) if m}


def reference(r, ozen=OZ):
    entries = ""
    try:
        defs = json.loads(ozen_stdout(ozen, ["debug", "definitions"]))["definitions"]
        entries = sum(1 for d in defs if d["kind"] == "action" and d["module"].startswith("std.") and not d["local"])
    except (ValueError, KeyError, OSError):
        pass
    r.want("std entries", entries != "" and entries == len(matching("reference/std.md", r"^## `")), entries)
    codes = [re.match(r"OZNI_DIAG\((\w+)", l).group(1) for l in matching("core/src/diag_codes.def", r"^OZNI_DIAG\(")]
    r.ge1("diagnostic codes", len(codes))
    retired = retired_codes()
    headings = [l.split()[1] for l in matching("reference/diagnostics.md", r"^## [A-Z]{3}[0-9]{3} ")]
    r.want("diagnostic entries", sorted(c for c in codes if c not in retired) == sorted(headings),
           "%d codes, %d retired, %d headings" % (len(codes), len(retired), len(headings)), of=len(codes))
    size = os.path.getsize("reference/ai-guide.md") if os.path.exists("reference/ai-guide.md") else None
    r.want("guide size", size is not None and size <= 65536, "ok")
    printed = ozen_stdout(ozen, ["debug", "fields"]).split("\n")
    r.ge1("fields printed", len([l for l in printed if l.strip()]))
    fields = sorted({l.split()[1] if len(l.split()) > 1 else "" for l in printed if l.strip()})
    language = "\n".join(text_lines("reference/language.md"))
    r.none("fields missing in the reference", len(fields), [f or "(a line without a field)" for f in fields
                                                            if not f or "`%s`" % f not in language])


def reference_names(r):
    text = "\n".join("\n".join(text_lines("reference/" + f)) for f in sorted(os.listdir("reference"))
                     if f.endswith(".md")) if os.path.isdir("reference") else ""
    modes = []
    for line in matching("cli/src/main.c", r'^\s*"\s*ozen debug '):
        modes += re.match(r'^\s*"\s*ozen debug ([^ \\"]+)', line).group(1).split("|")
    r.none("debug modes missing in the reference", len(modes),
           [m for m in modes if not re.search(r"^\| `%s[ `]|`ozen debug %s[ `]" % (re.escape(m), re.escape(m)), text, re.M)])
    builtins = [re.match(r"OZNI_BUILTIN\((\w+)", l).group(1) for l in matching("core/src/builtins.def", r"^OZNI_BUILTIN\(")]
    r.none("built-in functions missing in the reference", len(builtins), [b for b in builtins if "`%s(" % b not in text])
    annotations = [re.match(r'OZNI_ANNOTATION\("(\w+)"', l).group(1)
                   for l in matching("core/src/annotations.def", r'^OZNI_ANNOTATION\("')]
    r.none("annotations missing in the reference", len(annotations),
           [a for a in annotations if not re.search(r"`@%s[`(]" % re.escape(a), text)])
    r.ge1("the form of a check in the reference", text.count("`check CODE name: CONDITION else warn`"))


def no_old_forms(r):
    pathspec = ["*.ozen", "README.md", "cli/README.md", "reference/*.md", "docs/concept.md", "site/index.html"]
    exclude = [":!tests/golden/removed", ":!tests/golden/silent", ":!tests/golden/people/diner-type.ozen",
               ":!tests/golden/people/allergy-undefined-record-fields.ozen"]
    empty = [p for p in pathspec if not rulelib.tracked([p] + exclude)] + [x for x in exclude if not rulelib.tracked(x[2:])]
    r.none("old forms: pathspecs that match no tracked file", len(pathspec) + len(exclude), empty)
    r.grep0("old forms", r": T[<,)]|-> T\b|uses [^\\n]* for |kitchen [A-Za-z]+ *: *Options|(^|[^A-Za-z])Person \{|people: \[",
            pathspec + exclude)


def current_syntax(r, ozen=OZ):
    files = rulelib.tracked(["*.ozen", ":!tests/golden/removed", ":!tests/golden/silent"])
    r.ge1("files outside the tests of removed syntax", len(files))
    with concurrent.futures.ThreadPoolExecutor(8) as pool:
        outs = list(pool.map(lambda f: ozen_check(ozen, ["check", f]), files))
    r.none("files that give SYN018", len(files), [f for f, o in zip(files, outs) if " SYN018 " in o])
    out = r.last("annotations", ["scripts/check-annotations.sh", ozen],
                 r"annotations: ([1-9][0-9]*) files, [0-9]+ checked, 0 with NAM022", pick=r"^(NAM022|no result): |^no \.ozen file ")
    last = [l for l in out.split("\n") if l.strip()][-1:] or [""]
    n = re.findall(r"[0-9]+", last[0])[:1] or [""]
    r.eq("every file checked", "annotations: %s files, %s checked, 0 with NAM022" % (n[0], n[0]), last[0])


def std_only(r):
    r.grep0("declarations in samples", r"^\s*(local\s+)?(ingredient|action|unit|kind|vessel|dirt|trait)\s", "samples")


def unused(r, ozen=OZ):
    samples = sorted(p for p in os.listdir("samples") if os.path.isdir("samples/" + p)) if os.path.isdir("samples") else []
    outs = [ozen_stdout(os.path.abspath(ozen), ["check", "--format", "json"], cwd="samples/" + s) for s in samples]
    text = "\n".join(outs)
    checked = sum('"schemaVersion"' in l for l in text.split("\n"))
    r.ge1("samples", len(samples))
    r.want("samples checked", checked == len(samples), checked)
    r.none("unended in samples", checked, ['"name":"unended"'] * text.count('"name":"unended"'))


def std_min_doneness(path="stdlib/prelude.ozen"):
    values, name = {}, None
    for line in text_lines(path) if os.path.exists(path) else []:
        start = re.match(r"^ingredient ([A-Z][A-Za-z0-9]*)\b", line)
        if start:
            name = start.group(1)
        elif line.startswith("}"):
            name = None
        written = re.match(r"^\s+minDoneness: ([a-z]+)\s*$", line)
        if name is not None and written and name not in values:
            values[name] = written.group(1)
    return values


def min_doneness_table(r):
    table = {}
    for line in section("## Safe doneness", "stdlib/README.md") if os.path.exists("stdlib/README.md") else []:
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        value = re.fullmatch(r"`([a-z]+)`", cells[1]) if line.startswith("| `") and len(cells) >= 2 else None
        for ingredient in re.findall(r"`([A-Z][A-Za-z0-9]*)`", cells[0]) if value else []:
            table[ingredient] = value.group(1)
    std = std_min_doneness()
    r.ge1("rows of the table of stdlib/README.md", len(table))
    r.none("ingredients of the table that the std does not define with minDoneness", len(table),
           sorted(n for n in table if n not in std))
    r.none("values of the table that differ from the std", len(table),
           sorted("%s: table %s, std %s" % (n, v, std[n]) for n, v in table.items() if n in std and std[n] != v))
    r.none("ingredients of the std missing from the table", len(std), sorted(n for n in std if n not in table))


HAZARD_TOKEN = re.compile(r"(?:extend\s+ingredient\s+([A-Z][A-Za-z0-9]*)|([A-Za-z_][A-Za-z0-9_]*))\s*\{|\}|([A-Za-z_][A-Za-z0-9_]*)\s*:")


def std_hazard_ingredients(paths):
    """The ingredients of the std whose traits, written or through a trait's ancestors, include Hazard."""
    parents, ingredients = {}, {}
    for path in paths:
        for line in text_lines(path):
            m = re.match(r"^(trait|ingredient)\s+([A-Z][A-Za-z0-9]*)(?:<[^>]*>)?\s*(?::\s*([^{]*))?", line)
            if m:
                named = re.findall(r"[A-Z][A-Za-z0-9]*", re.sub(r"<[^>]*>", "", m.group(3) or ""))
                (parents if m.group(1) == "trait" else ingredients)[m.group(2)] = named

    def hazard(name, seen):
        if name == "Hazard":
            return True
        seen.add(name)
        return any(hazard(p, seen) for p in parents.get(name, []) if p not in seen)

    return sorted(n for n, traits in ingredients.items() if any(hazard(t, set()) for t in traits))


def estimates_heating(paths):
    """The ingredients an extend ingredient of the estimates gives a heating section with an action and a field."""
    found = set()
    for path in paths:
        text = open(path, encoding="utf-8").read()
        text = re.sub(r"//[^\n]*", "", re.sub(r'"(?:[^"\\\n]|\\.)*"', '""', text))
        stack = []
        for m in HAZARD_TOKEN.finditer(text):
            if m.group(0) == "}":
                stack = stack[:-1]
            elif m.group(1) or m.group(2):
                stack.append(("extend", m.group(1)) if m.group(1) else m.group(2))
            elif len(stack) == 4 and stack[0][0] == "extend" and stack[1:3] == ["estimates", "heating"]:
                found.add(stack[0][1])
    return found


def hazard_heating(r):
    std = std_hazard_ingredients(sorted(glob.glob("stdlib/*.ozen")))
    data = estimates_heating(sorted(glob.glob("estimates/*.ozen")))
    r.ge1("ingredients of stdlib/ with Hazard", len(std))
    r.none("ingredients of stdlib/ with Hazard and no heating section of the estimates with an action and a field",
           len(std), [n for n in std if n not in data])


CHECK_LINE = re.compile(r"\bcheck ([A-Z]{3}[0-9]{3}) ([A-Za-z][A-Za-z0-9]*):")


def check_lines(paths):
    for path in paths:
        for i, line in enumerate(text_lines(path), 1):
            for m in CHECK_LINE.finditer(line):
                yield path, i, m.group(1), m.group(2)


def std_check_codes(r):
    std = list(check_lines(rulelib.tracked("stdlib/*.ozen")))
    code_of = {name: code for _, _, code, name in std}
    name_of = {code: name for _, _, code, name in std}
    r.ge1("checks of the std", len(std))
    docs = rulelib.tracked(["docs/concept.md", "reference/*.md", "site/index.html"] + DOCS)
    wrong = []
    for path, i, code, name in check_lines(docs):
        if name in code_of and code_of[name] != code:
            wrong.append("%s:%d: check %s %s: the std's %s is %s" % (path, i, code, name, name, code_of[name]))
        elif code in name_of and name_of[code] != name:
            wrong.append("%s:%d: check %s %s: the std's %s is %s" % (path, i, code, name, code, name_of[code]))
    r.none("check lines whose code or name differs from the std's", docs, wrong)


def estimates_docs(r):
    """reference/estimates.md has one row for each live code of EST, with its name, and none for another code; each
    property of the estimates' package is named in reference/estimates.md and estimates/README.md."""
    retired = retired_codes()
    live = {m.group(1): m.group(2) for m in (re.match(r"\s*OZNI_DIAG\((EST[0-9]{3}),\s*EST,\s*([A-Za-z0-9_]+),", l)
                                              for l in rulelib.lines("core/src/diag_codes.def"))
            if m and m.group(1) not in retired}
    reference = rulelib.read("reference/estimates.md", "")
    rows = re.findall(r"^\| `(EST[0-9]{3})` \| `([A-Za-z0-9_]+)` \|", reference, re.M)
    r.ge1("live codes of EST", len(live))
    r.none("live codes of EST without one row of reference/estimates.md with their name", len(live),
           sorted("%s %s: rows %s" % (c, n, ", ".join(rn for rc, rn in rows if rc == c) or "none")
                  for c, n in live.items() if [rn for rc, rn in rows if rc == c] != [n]))
    r.none("rows of reference/estimates.md that name no live code of EST", len(rows),
           sorted("%s %s" % (c, n) for c, n in rows if c not in live))
    props = re.findall(r"^property ([A-Za-z][A-Za-z0-9]*)\b", rulelib.read("estimates/prelude.ozen", ""), re.M)
    readme = rulelib.read("estimates/README.md", "")
    r.none("properties of estimates/prelude.ozen missing from reference/estimates.md or estimates/README.md",
           len(props), ["%s: %s" % (p, path) for p in props
                        for path, text in (("reference/estimates.md", reference), ("estimates/README.md", readme))
                        if not re.search(r"\b%s\b" % p, text)])


def flag_rows(path=cli_flags.PATH):
    """The (flag, value) of each row of the flag registry that the usage lists among the options, value None when the
    row takes none."""
    return [(f["flag"], f["value"]) for f in cli_flags.parse(rulelib.read(path, "")).flags
            if f["hidden"] == "USAGE_LISTED"]


def annotation_targets(path="core/src/annotations.def"):
    """The descriptions of the targets by name, and the targets of each annotation by name."""
    text = rulelib.read(path, "")
    described = dict(re.findall(r'^OZNI_TARGET\((\w+), "([^"]+)"\)', text, re.M))
    targets = {m.group(1): set(re.findall(r"\bON_(\w+)", m.group(2)))
               for m in re.finditer(r'^OZNI_ANNOTATION\("(\w+)"(.*?)(?=^OZNI_|\Z)', text, re.M | re.S)}
    return described, targets


def one_place_names(r):
    """The names the code holds are the names the documents give: the reserved words of core/src/lex.c are the
    backticked words of the section "Reserved words" of reference/language.md, both ways; cli/README.md names each flag
    listed by cli/src/flags.def and each value of core/src/emit.def on one line with its JSON key; renderers/README.md names each
    value of --kind; each @name of reference/language.md is a built-in annotation or a property of the std, the
    estimates or an example of the file; and a row of its table of annotations names no target the annotation lacks."""
    lex = rulelib.read("core/src/lex.c", "")
    body = lex.split("reserved[] = {", 1)[1].split("};", 1)[0] if "reserved[] = {" in lex else ""
    reserved = re.findall(r'"([^"]+)"', body)
    words = [w for l in section("## Reserved words", "reference/language.md") for w in re.findall(r"`([a-z]+)`", l)]
    r.none("reserved words of core/src/lex.c missing from reference/language.md", len(reserved),
           [w for w in reserved if w not in words])
    r.none("words of reference/language.md's reserved words that core/src/lex.c does not reserve", len(words),
           [w for w in words if w not in reserved])

    cli = rulelib.read("cli/README.md", "")
    rows = flag_rows()
    r.none("flags of cli/src/flags.def missing from cli/README.md", len(rows),
           [f for f, _ in rows if not re.search(r"(?<![\w-])%s(?![\w-])" % re.escape(f), cli)])
    emits = re.findall(r'^OZNI_EMIT\((\w+), *[0-9]+, *"([^"]+)"\)', rulelib.read("core/src/emit.def", ""), re.M)
    r.none("values of --emit without a line of cli/README.md that names their JSON key", len(emits),
           ["%s (%s)" % (v, k) for v, k in emits
            if not any("`%s`" % v in l and "`%s`" % k in l for l in cli.split("\n"))])
    kinds = [k for f, v in rows if f == "--kind" and v for k in v.split("|")]
    renderers = rulelib.read("renderers/README.md", "")
    r.none("values of --kind missing from renderers/README.md", len(kinds),
           [k for k in kinds if "`%s`" % k not in renderers])

    language = rulelib.read("reference/language.md", "")
    described, targets = annotation_targets()
    examples = "\n".join(re.findall(r"^```ozen\n(.*?)^```$", language, re.M | re.S))
    sources = "\n".join(rulelib.read(f, "") for f in rulelib.tracked(["stdlib/*.ozen", "estimates/*.ozen"]))
    defined = set(targets) | set(re.findall(r"^\s*property\s+([A-Za-z]\w*)", sources + "\n" + examples, re.M))
    named = sorted(set(re.findall(r"(?<![\w@.-])@([a-z][A-Za-z]*)\b", language)))
    r.none("annotations of reference/language.md that are neither built in nor a property", len(named),
           ["@" + a for a in named if a not in defined])
    table = [l.split("|") for l in language.split("\n") if l.startswith("| `@")]
    wrong = []
    for cells in table:
        attached = cells[2].replace("`", "").lower() if len(cells) > 2 else ""
        found = set()
        for name, text in sorted(described.items(), key=lambda d: -len(d[1])):
            rx = re.compile(r"(?<![a-z])%s(?![a-z])" % re.escape(text))
            if rx.search(attached):
                found.add(name)
                attached = rx.sub(" ", attached)
        for a in re.findall(r"`@([a-z][A-Za-z]*)", cells[1]):
            on = targets.get(a, set())
            wrong += ["@%s: %s" % (a, described[t]) for t in sorted(found) if "ANY" not in on and t not in on]
    r.none("targets that a row of reference/language.md's annotations names and core/src/annotations.def does not "
           "allow", len(table), wrong)


CODE = re.compile(r"(?<![A-Za-z0-9])[A-Z]{3}[0-9]{3}(?![0-9])")
TABLE_DELIMITER = re.compile(r"\s*\|?\s*:?-+:?\s*(\|\s*:?-+:?\s*)+\|?\s*")


def one_place_concept(r, path="docs/concept.md"):
    """The concept holds reasons and checked examples only: no table; no fence but a line that is exactly ```ozen or
    ```text (check-readme-example.sh reads no other); each ozen block followed by a text block before the next
    heading; no diagnostic code outside a text block. estimates/README.md names no diagnostic code."""
    lines = text_lines(path)
    tables, fences, unrun, codes = [], [], [], []
    kind, opener, pending = None, None, None
    for i, line in enumerate(lines, 1):
        where = "%s:%d: %s" % (path, i, line)
        if line.lstrip().startswith(("```", "~~~")):
            if line != line.lstrip() or line.startswith("~~~"):
                fences.append(where)
            if kind is None:
                kind, opener = line.strip()[3:] or "bare", where
                if line not in ("```ozen", "```text"):
                    fences.append(where)
            else:
                if kind == "ozen":
                    pending = pending or opener
                elif kind == "text":
                    pending = None
                kind = None
            continue
        if kind is None and re.match(r"#{1,6} ", line) and pending:
            unrun.append(pending)
            pending = None
        if kind is None and (re.match(r"\s*\|", line) or TABLE_DELIMITER.fullmatch(line)):
            tables.append(where)
        if kind != "text" and CODE.search(line):
            codes.append(where)
    if kind == "ozen":
        pending = pending or opener
    if pending:
        unrun.append(pending)
    r.none("tables in %s" % path, len(lines), tables)
    r.none("fences of %s that are not exactly ```ozen or ```text" % path, len(lines), fences)
    r.none("ozen blocks of %s with no text block before the next heading" % path, len(lines), unrun)
    r.none("diagnostic codes outside the text blocks of %s" % path, len(lines), codes)
    readme = text_lines("estimates/README.md")
    r.none("diagnostic codes in estimates/README.md", len(readme),
           ["estimates/README.md:%d: %s" % (i, l) for i, l in enumerate(readme, 1) if CODE.search(l)])


COMMANDS = {
    "claudemd": claudemd,
    "links": links,
    "structure": structure,
    "reference": reference,
    "reference-names": reference_names,
    "no-old-forms": no_old_forms,
    "current-syntax": current_syntax,
    "std-only": std_only,
    "unused": unused,
    "min-doneness-table": min_doneness_table,
    "hazard-heating": hazard_heating,
    "std-check-codes": std_check_codes,
    "estimates-docs": estimates_docs,
    "one-place-names": one_place_names,
    "one-place-concept": one_place_concept,
}

if __name__ == "__main__":
    sys.exit(rulelib.main(COMMANDS))
