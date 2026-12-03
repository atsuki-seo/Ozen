#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0
"""Rewrite .ozen files from the forms of 0.2.0 to the forms of 0.3.

usage: migrate-0.3.py --step STEP [--style STYLE] [--std FILE] [--skip PREFIX]... [--check] FILE...

Steps:
  actions  x: T<...> becomes x: Food<...>, and an output -> T<...> names the parameter.
  takes    uses ... for D becomes uses ... and takes D; an action without a duration gets takes time
           (when it has a parameter time: Time) or takes 0 s.
           --style same keeps every line where it is (for tests whose outputs show positions);
           --style lines puts takes on a line of its own.
  options  kitchen NAME : Options { ... } becomes options NAME { ... }, its field people becomes diners,
           and the type Person becomes Diner.
"""

import argparse
import re
import sys

def depths(text, start=0):
    """Yield (index, char, depth before the char) and skip strings. `<` opens only as the start of type
    arguments, and `>` closes only what such a `<` opened."""
    depth, angles, i = 0, [], start
    while i < len(text):
        ch = text[i]
        if ch == '"':
            end = text.find('"', i + 1)
            i = len(text) if end < 0 else end + 1
            continue
        before = depth
        nxt = text[i + 1] if i + 1 < len(text) else ""
        prev = text[i - 1] if i > 0 else ""
        if ch in "([":
            depth += 1
        elif ch in ")]":
            depth -= 1
        elif ch == "<" and (prev.isalnum() or prev == "_") and nxt not in ".= ":
            angles.append(depth)
            depth += 1
        elif ch == ">" and angles and nxt != "=" and prev != "-" and angles[-1] == depth - 1:
            angles.pop()
            depth -= 1
        else:
            yield i, ch, before
            i += 1
            continue
        yield i, ch, min(before, depth)
        i += 1


def split_top(text, sep=","):
    parts, last = [], 0
    for i, ch, depth in depths(text):
        if ch == sep and depth == 0:
            parts.append(text[last:i])
            last = i + 1
    parts.append(text[last:])
    return parts


def close_of(text, start):
    """Index of the bracket that closes the one at text[start]."""
    for i, ch, depth in depths(text, start):
        if i > start and depth == 0 and ch in ")]>":
            return i
    return -1


def food_traits(sources):
    parents, ingredient_parents = {}, set()
    for text in sources:
        for m in re.finditer(r"^\s*(?:local\s+)?(trait|ingredient)\s+(\w+)\s*(?::\s*([^{\n]*))?", text, re.M):
            names = [n.strip() for n in (m.group(3) or "").split(",") if n.strip()]
            if m.group(1) == "trait":
                parents[m.group(2)] = names
            else:
                ingredient_parents.update(names)
    found, todo = set(), list(ingredient_parents)
    while todo:
        name = todo.pop()
        if name in found or name not in parents:
            continue
        found.add(name)
        todo.extend(parents[name])
    return found


TYPE_HEAD = re.compile(r"(\s*)(\[?)(\w+)")


def rewrite_param(param, traits, bound):
    m = re.match(r"(\s*)(\w+)(\s*:\s*)(.*)$", param, re.S)
    if not m:
        return param
    lead, name, colon, rest = m.groups()
    t = TYPE_HEAD.match(rest)
    if not t:
        return param
    space, bracket, head = t.groups()
    after = rest[t.end():]
    if len(head) == 1:
        if not bracket:
            bound.setdefault(head, name)
        return f"{lead}{name}{colon}{space}{bracket}Food{after}"
    if not bracket and head in traits and not after.lstrip().startswith("<"):
        return f"{lead}{name}{colon}{space}Food<{head}>{after}"
    return param


def rewrite_output(output, bound):
    def one(text):
        t = TYPE_HEAD.match(text)
        if not t or t.group(2) or len(t.group(3)) != 1 or t.group(3) not in bound:
            return text
        return f"{t.group(1)}{bound[t.group(3)]}{text[t.end():]}"

    stripped = output.lstrip()
    if stripped.startswith("("):
        lead = output[: len(output) - len(stripped)]
        end = close_of(stripped, 0)
        inner = ",".join(one(p) for p in split_top(stripped[1:end]))
        return f"{lead}({inner}){stripped[end + 1:]}"
    return one(output)


ACTION = re.compile(r"^([ \t]*(?:local[ \t]+)?action[ \t]+\w+[ \t]*)\(", re.M)
ARROW = re.compile(r"([ \t]*->)")


def step_actions(text, traits):
    out, pos = "", 0
    for m in ACTION.finditer(text):
        if m.start() < pos:
            continue
        open_at = m.end() - 1
        end = close_of(text, open_at)
        if end < 0:
            continue
        bound = {}
        params = ",".join(rewrite_param(p, traits, bound) for p in split_top(text[open_at + 1:end]))
        out += text[pos:open_at] + "(" + params + ")"
        pos = end + 1
        arrow = ARROW.match(text, pos)
        if not arrow:
            continue
        pos = arrow.end()
        stop = len(text)
        for i, ch, depth in depths(text, pos):
            if depth == 0 and ch in "{@\n":
                stop = i
                break
        out += arrow.group(1) + rewrite_output(text[pos:stop], bound)
        pos = stop
    return out + text[pos:]


HEADER = re.compile(r"^([ \t]*)(?:local[ \t]+)?(extend[ \t]+)?action[ \t]+(\w+)", re.M)
NO_DURATION = ("clean", "wipe")


def statements(block):
    """Split the inside of a block into (text, separator) at depth 0; a nested block stays in its statement."""
    out, last, depth = [], 0, 0
    i = 0
    while i < len(block):
        ch = block[i]
        if ch == '"':
            end = block.find('"', i + 1)
            i = len(block) if end < 0 else end + 1
            continue
        if ch == "/" and block.startswith("//", i):
            end = block.find("\n", i)
            i = len(block) if end < 0 else end
            continue
        if ch in "{([":
            depth += 1
        elif ch in "})]":
            depth -= 1
        elif depth == 0 and ch in ";\n":
            out.append((block[last:i], ch))
            last = i + 1
        i += 1
    out.append((block[last:], ""))
    return out


def brace_end(text, start):
    depth = 0
    i = start
    while i < len(text):
        ch = text[i]
        if ch == '"':
            end = text.find('"', i + 1)
            i = len(text) if end < 0 else end + 1
            continue
        if ch == "/" and text.startswith("//", i):
            end = text.find("\n", i)
            i = len(text) if end < 0 else end
            continue
        if ch == "{":
            depth += 1
        elif ch == "}":
            depth -= 1
            if depth == 0:
                return i
        i += 1
    return -1


def split_annotations(text):
    """Split 'EXPR @a @b(c)' into the expression and its annotations."""
    for i, ch, depth in depths(text):
        if ch == "@" and depth == 0:
            return text[:i].rstrip(), " " + text[i:].strip()
    return text.rstrip(), ""


def for_at(stmt):
    for i, ch, depth in depths(stmt):
        if depth == 0 and stmt.startswith(" for ", i):
            return i
    return -1


def fix_block(block, default, need, variant_need, style, indent):
    """Rewrite the statements of an action or of a variant.

    Returns the new block, whether it has a duration of its own, and whether it has variants that all have one.
    """
    parts = statements(block)
    has = any(re.match(r"\s*takes\b", s) for s, _ in parts)
    out, last_uses, variants, variants_have = [], -1, 0, True
    for stmt, sep in parts:
        v = re.match(r"(\s*variant[ \t]+\w+[^{\n]*)\{", stmt)
        if v:
            end = brace_end(stmt, v.end() - 1)
            vindent = re.match(r"[ \t]*", stmt.lstrip("\n")).group(0)
            inner, vhas, _, _ = fix_block(stmt[v.end():end], default, variant_need, False, style, vindent)
            variants += 1
            variants_have = variants_have and vhas
            out.append([stmt[:v.end()] + inner + stmt[end:], sep])
            continue
        if not re.match(r"\s*uses\b", stmt):
            out.append([stmt, sep])
            continue
        comment = ""
        cut = stmt.find("//")
        if cut >= 0:
            stmt, comment = stmt[:cut].rstrip(), " " + stmt[cut:]
        lead = re.match(r"\s*", stmt).group(0)
        tail = stmt[len(stmt.rstrip()):] if not comment else ""
        stmt = stmt.rstrip()
        at = for_at(stmt)
        if at >= 0:
            expr, notes = split_annotations(stmt[at + 5:])
            out.append([stmt[:at].rstrip(), None])
            out.append([f"takes {expr.strip()}{notes}{comment}{tail}", sep, lead])
            has = True
        else:
            body, notes = split_annotations(stmt)
            if notes and not has:
                out.append([body, None])
                out.append([f"takes {default}{notes}{comment}{tail}", sep, lead])
                has = True
            else:
                out.append([stmt + comment + tail, sep])
        last_uses = len(out) - 1
    if need and not has:
        if last_uses >= 0:
            lead = re.match(r"\s*", out[last_uses][0]).group(0)
            sep = out[last_uses][1]
            out[last_uses][1] = None
            out.insert(last_uses + 1, [f"takes {default}", sep, lead])
        elif "\n" in block:
            out.insert(1, [f"takes {default}", "\n", indent + "  "])
        elif block.strip():
            out.insert(0, [f" takes {default}", None])
        else:
            out = [[f" takes {default} ", ""]]
        has = True
    text = ""
    for k, item in enumerate(out):
        stmt, sep = item[0], item[1]
        own_line = style == "lines" and "\n" in block
        if len(item) == 3 and (own_line or text.endswith("\n")):
            stmt = item[2].lstrip("\n") + stmt
        if sep is None:
            sep = "\n" if own_line and len(out[k + 1]) == 3 else "; "
        text += stmt + sep
    return text, has, variants, variants > 0 and variants_have


def has_time(head):
    return bool(re.search(r"\btime\s*:\s*Time\b", head.split("->")[0]))


def action_times(text):
    times = {}
    for m in HEADER.finditer(text):
        if not m.group(2):
            end = text.find("\n", m.end())
            times[m.group(3)] = has_time(text[m.end(): end if end >= 0 else len(text)])
    return times


def step_takes(text, style, std_times):
    times = dict(std_times)
    times.update(action_times(text))
    out, pos = "", 0
    for m in HEADER.finditer(text):
        if m.start() < pos:
            continue
        indent, name = m.group(1), m.group(3)
        default = "time" if times.get(name) else "0 s"
        i = m.end()
        if text[i:].lstrip(" \t").startswith("("):
            i = close_of(text, text.index("(", i)) + 1
        stop, brace = len(text), -1
        for j, ch, depth in depths(text, i):
            if depth == 0 and ch == "{":
                brace = j
                break
            if depth == 0 and ch == "\n" and text[j:].lstrip()[:1] not in ("@", "{"):
                stop = j
                break
        if brace < 0:
            if m.group(2) or name in NO_DURATION:
                continue
            body = f" {{ takes {default} }}" if style == "same" else f" {{\n{indent}  takes {default}\n{indent}}}"
            out += text[pos:stop].rstrip() + body
            pos = stop
            continue
        end = brace_end(text, brace)
        if end < 0:
            continue
        block = text[brace + 1:end]
        exempt = name in NO_DURATION or bool(re.search(r"^\s*(combine\s*:\s*true|steps\s*\{)", block, re.M))
        new, has, variants, variants_have = fix_block(block, default, False, False, style, indent)
        if not exempt and not has and not variants_have:
            new, _, _, _ = fix_block(block, default, variants == 0, variants > 0, style, indent)
        out += text[pos:brace + 1] + new
        pos = end
    return out + text[pos:]


def mask(text):
    """Return the text with the insides of strings and comments replaced by spaces, at the same length."""
    out, i = [], 0
    while i < len(text):
        if text.startswith('"""', i):
            end = text.find('"""', i + 3)
            end = len(text) if end < 0 else end + 3
        elif text[i] == '"':
            end = text.find('"', i + 1)
            line = text.find("\n", i)
            end = (len(text) if line < 0 else line) if end < 0 or 0 <= line < end else end + 1
        elif text.startswith("//", i):
            end = text.find("\n", i)
            end = len(text) if end < 0 else end
        else:
            out.append(text[i])
            i += 1
            continue
        out.append(re.sub(r"[^\n]", " ", text[i:end]))
        i = end
    return "".join(out)


OPTIONS_HEAD = re.compile(r"^((?:local[ \t]+)?)kitchen([ \t]+[A-Za-z_]\w*)[ \t]*:[ \t]*Options\b(?=\s*\{)", re.M)
OPTIONS_TYPE = re.compile(r"^type[ \t]+Options\b(?=\s*\{)", re.M)
PEOPLE_FIELD = re.compile(r"(?<![\w.])people(?=[ \t]*:)")


def step_options(text):
    masked = mask(text)
    edits = []
    for head in (OPTIONS_HEAD, OPTIONS_TYPE):
        for m in head.finditer(masked):
            brace = masked.index("{", m.end())
            end = brace_end(masked, brace)
            if end < 0:
                continue
            if head is OPTIONS_HEAD:
                edits.append((m.start(), m.end(), f"{m.group(1)}options{m.group(2)}"))
            depth = 0
            for i in range(brace + 1, end):
                if masked[i] in "{([":
                    depth += 1
                elif masked[i] in "})]":
                    depth -= 1
                elif depth == 0:
                    f = PEOPLE_FIELD.match(masked, i)
                    if f:
                        edits.append((f.start(), f.end(), "diners"))
    for m in re.finditer(r"(?<![\w.])Person\b", masked):
        edits.append((m.start(), m.end(), "Diner"))
    out, pos = "", 0
    for start, end, new in sorted(edits):
        out += text[pos:start] + new
        pos = end
    return out + text[pos:]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--step", required=True, choices=["actions", "takes", "options"])
    ap.add_argument("--style", default="same", choices=["same", "lines"])
    ap.add_argument("--std", default="stdlib/prelude.ozen")
    ap.add_argument("--skip", action="append", default=[])
    ap.add_argument("--check", action="store_true", help="print the files that would change, and write nothing")
    ap.add_argument("files", nargs="+")
    args = ap.parse_args()

    std = open(args.std, encoding="utf-8").read()
    std_times = action_times(std)
    changed = 0
    for path in args.files:
        if any(path.startswith(prefix) for prefix in args.skip):
            continue
        text = open(path, encoding="utf-8", errors="surrogateescape").read()
        if args.step == "actions":
            new = step_actions(text, food_traits([std, text]))
        elif args.step == "takes":
            new = step_takes(text, args.style, std_times)
        else:
            new = step_options(text)
        if new == text:
            continue
        changed += 1
        if args.check:
            print(path)
        else:
            open(path, "w", encoding="utf-8", errors="surrogateescape").write(new)
    print(f"migrate: step {args.step}, {changed} files {'would change' if args.check else 'rewritten'}", file=sys.stderr)


if __name__ == "__main__":
    main()
