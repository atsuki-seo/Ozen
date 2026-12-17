#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

import argparse
import glob
import os
import re
import sys

ALLOWED = "scripts/core-libc-allowed.txt"
# A reason that starts with this names a symbol that the compiler emits without a call in the source;
# scripts/check-pure.sh needs it, so it is not a finding when no file calls it.
EMITTED = "emitted:"
KEYWORDS = set("""
auto break case char const continue default do double else enum extern float for goto if inline int long register
restrict return short signed sizeof static struct switch typedef union unsigned void volatile while bool true false
nullptr constexpr alignas alignof static_assert thread_local typeof typeof_unqual _Alignas _Alignof _Atomic _BitInt
_Bool _Complex _Decimal32 _Decimal64 _Decimal128 _Generic _Imaginary _Noreturn _Static_assert _Thread_local
defined __attribute__ __typeof__ __extension__ __asm__ asm _Pragma __has_include __has_c_attribute __has_attribute
__has_builtin
""".split())
# After these words a name and "(" are a call, not a declarator.
CALL_AFTER = {"return", "else", "case", "do", "goto", "sizeof", "alignof", "_Alignof", "typeof", "__typeof__"}
TOKEN = re.compile(r"[A-Za-z_]\w*|\d[\w.]*|->|\S")


def scrub(text):
    """The text with comments, string literals and character literals blanked; newlines and backslashes kept."""
    out = []
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            out.append(" " * (j - i))
            i = j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append(re.sub(r"[^\n]", " ", text[i:j]))
            i = j
        elif c in "\"'":
            j = i + 1
            while j < n and text[j] != c and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            j = min(j + 1, n)
            out.append(c + re.sub(r"[^\n]", " ", text[i + 1:j - 1]) + c)
            i = j
        else:
            out.append(c)
            i += 1
    return "".join(out)


def logical_lines(text):
    """(first line number, [(line number, text)...]) for each line, with continued lines joined."""
    group = []
    for no, line in enumerate(text.split("\n"), 1):
        group.append((no, line[:-1] if line.endswith("\\") else line))
        if not line.endswith("\\"):
            yield group
            group = []
    if group:
        yield group


def tokens(parts):
    return [(no, m.group(0)) for no, line in parts for m in TOKEN.finditer(line)]


class File:
    def __init__(self, rel, text):
        self.rel = rel
        self.code = []
        self.macros = []
        self.defined = set()
        live = []
        for group in logical_lines(scrub(text)):
            head = group[0][1].lstrip()
            if head.startswith("#"):
                m = re.match(r"#\s*(\w+)\s*(.*)$", " ".join(t for _, t in group).strip())
                word, rest = (m.group(1), m.group(2)) if m else ("", "")
                if word in ("if", "ifdef", "ifndef"):
                    live.append(not (word == "if" and rest.strip() == "0"))
                elif word in ("else", "elif") and live:
                    live[-1] = True if not live[-1] else live[-1]
                elif word == "endif" and live:
                    live.pop()
                elif word == "define" and all(live):
                    self.define(group)
                continue
            if all(live):
                self.code += tokens(group)

    def define(self, group):
        toks = tokens(group)
        # toks: "#", "define", NAME, ...
        if len(toks) < 3:
            return
        self.defined.add(toks[2][1])
        body = toks[3:]
        first = group[0][1]
        name_end = re.search(r"define\s+" + re.escape(toks[2][1]), first)
        if body and body[0][1] == "(" and name_end and first[name_end.end():name_end.end() + 1] == "(":
            depth, k = 0, 0
            for k, (_, t) in enumerate(body):
                if t == "(":
                    depth += 1
                elif t == ")":
                    depth -= 1
                    if depth == 0:
                        break
                elif re.match(r"[A-Za-z_]\w*$", t):
                    self.defined.add(t)
            body = body[k + 1:]
        self.macros.append(body)

    def scan(self):
        """(calls, definitions): calls as (line, name); the names this file defines."""
        calls = []
        defined = set(self.defined)
        for body in self.macros:
            calls += self.calls(body, in_macro=True, defined=defined)
        calls += self.calls(self.code, in_macro=False, defined=defined)
        return calls, defined

    def calls(self, toks, in_macro, defined):
        out = []
        depth = 0
        for i, (no, t) in enumerate(toks):
            if t == "{":
                depth += 1
            elif t == "}":
                depth = max(0, depth - 1)
            if i >= 2 and t == ")" and toks[i - 2][1] == "*" and re.match(r"[A-Za-z_]\w*$", toks[i - 1][1]) \
                    and i >= 3 and toks[i - 3][1] == "(":
                defined.add(toks[i - 1][1])
            if not re.match(r"[A-Za-z_]\w*$", t) or t in KEYWORDS or i + 1 >= len(toks) or toks[i + 1][1] != "(":
                continue
            prev = toks[i - 1][1] if i > 0 else None
            if prev in (".", "->"):
                continue
            declarator = prev is not None and not in_macro and (
                (re.match(r"[A-Za-z_]\w*$", prev) and prev not in CALL_AFTER) or (depth == 0 and prev == "*"))
            if not declarator:
                out.append((no, t))
                continue
            close, level = None, 0
            for j in range(i + 1, len(toks)):
                if toks[j][1] == "(":
                    level += 1
                elif toks[j][1] == ")":
                    level -= 1
                    if level == 0:
                        close = j
                        break
            if close is None:
                continue
            nxt = close + 1
            while nxt < len(toks) and toks[nxt][1] == "__attribute__":
                level, nxt = 0, nxt + 1
                while nxt < len(toks):
                    level += {"(": 1, ")": -1}.get(toks[nxt][1], 0)
                    nxt += 1
                    if level == 0:
                        break
            if depth == 0 and nxt < len(toks) and toks[nxt][1] == "{":
                defined.add(t)
                defined.update(x for _, x in toks[i + 2:close] if re.match(r"[A-Za-z_]\w*$", x))
        return out


def read_allowed(root, path, findings):
    rel = os.path.relpath(path, root) if os.path.isabs(path) else path
    try:
        with open(os.path.join(root, path) if not os.path.isabs(path) else path, encoding="utf-8") as f:
            lines = f.read().split("\n")
    except OSError:
        return None
    out = {}
    for i, line in enumerate(lines, 1):
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        parts = line.split("\t")
        if len(parts) != 2 or not re.match(r"[A-Za-z_]\w*$", parts[0]) or not parts[1].strip():
            findings.append("%s:%d: want NAME<TAB>REASON" % (rel, i))
            continue
        out[parts[0]] = (i, parts[1].strip())
    return out or None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default=".")
    ap.add_argument("--allowed", default=ALLOWED)
    args = ap.parse_args()
    root = args.root
    findings = []
    allowed = read_allowed(root, args.allowed, findings)
    if allowed is None:
        print("libc-calls: %s missing or empty" % args.allowed)
        return 1
    rels = []
    for pattern in ("core/src/*.c", "core/src/*.h", "core/src/*.def", "core/include/*.h"):
        rels += sorted(os.path.relpath(p, root) for p in glob.glob(os.path.join(root, pattern)))
    files = []
    for rel in rels:
        with open(os.path.join(root, rel), encoding="utf-8", errors="replace") as f:
            files.append(File(rel, f.read()))
    defined = set()
    calls = []
    for f in files:
        c, d = f.scan()
        defined |= d
        calls += [(f.rel, no, name) for no, name in c]
    called = set()
    excused = 0
    for rel, no, name in calls:
        if name in defined:
            continue
        called.add(name)
        if name in allowed:
            excused += 1
        else:
            findings.append("%s:%d: %s" % (rel, no, name))
    for name, (i, reason) in sorted(allowed.items(), key=lambda kv: kv[1][0]):
        if files and name not in called and not reason.startswith(EMITTED):
            findings.append("%s:%d: %s is called by no file of the core" % (args.allowed, i, name))
    for f in findings:
        print(f)
    print("libc-calls: %d files, %d excused, %d findings" % (len(files), excused, len(findings)))
    return 0 if files and not findings else 1


if __name__ == "__main__":
    sys.exit(main())
