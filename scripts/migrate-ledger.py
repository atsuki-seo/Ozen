#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

import argparse
import json
import re
import subprocess
import sys
from decimal import Decimal
from pathlib import Path

REWRITES = ["names", "discard", "medium", "absorb", "min-doneness", "raw-edible"]
ORDER = ["discard", "names", "min-doneness", "raw-edible", "medium", "absorb"]
STD_PRELUDE = Path(__file__).resolve().parent.parent / "stdlib" / "prelude.ozen"
RETIRED = {"unusedValue": "unended", "leftoverPart": "unended", "lightlyCookedEgg": "lightlyCooked"}
RETIRED_TOKEN = re.compile(r"(?<![\w.])(" + "|".join(RETIRED) + r")(?!\w)")
ARGS_LINE = re.compile(r"^//[ \t]*args:.*$", re.M)
LEAD_CODES = ("LIN005", "LIN003")
LEAD_LINE = re.compile(r"^(?:error|warning|info) (?:LIN005|LIN003) \S+ (\S+?):(\d+):(\d+)-\d+:\d+ args=(\[.*\]): ", re.M)
MASS_UNITS = {"g": "ml", "kg": "L"}
VOLUME_UNITS = {"ml", "L", "tbsp", "tsp", "gou", "cc", "cup"}
AMOUNT = re.compile(r"(\d+(?:\.\d+)?)(?:\s*\.\.\s*(\d+(?:\.\d+)?))?\s*([A-Za-z]+)(\s+per\s+serving)?")
NAME = re.compile(r"[A-Za-z_]\w*")
NAMED = re.compile(r"([A-Za-z_]\w*)\s*:(?!:)")
LET = re.compile(r"\blet\s+([A-Za-z_]\w*)\s*=(?!=)")
DISCARD_LINE = re.compile(r"discard\(\s*([A-Za-z_]\w*)\s*\)")
DECL = re.compile(r"^([ \t]*)((?:local[ \t]+)?(ingredient|trait|alias|kind|action|recipe|menu)[ \t]+([A-Za-z_]\w*))", re.M)
CONTINUED = ("|>", ",", "=", "+", "*", "/", "&&", "||")
OPENS = {"(": ")", "[": "]", "{": "}"}


def scan(text):
    masked = list(text)
    strings = []
    pos = 0
    size = len(text)

    def blank(start, end):
        for index in range(start, end):
            if masked[index] != "\n":
                masked[index] = " "

    while pos < size:
        if text.startswith("//", pos):
            end = text.find("\n", pos)
            end = size if end < 0 else end
        elif text.startswith("/*", pos):
            end = text.find("*/", pos + 2)
            end = size if end < 0 else end + 2
        elif text.startswith('"""', pos):
            end = text.find('"""', pos + 3)
            end = size if end < 0 else end + 3
        elif text[pos] == '"':
            cur = pos + 1
            while cur < size and text[cur] not in '"\n':
                cur += 2 if text[cur] == "\\" else 1
            end = cur + 1 if cur < size and text[cur] == '"' else min(cur, size)
            strings.append((pos, end))
        else:
            pos += 1
            continue
        blank(pos, end)
        pos = end
    return "".join(masked), strings


def is_angle_open(masked, pos):
    return masked[pos] == "<" and pos > 0 and (masked[pos - 1].isalnum() or masked[pos - 1] == "_") and \
        pos + 1 < len(masked) and masked[pos + 1] not in "=.<"


def is_angle_close(masked, pos):
    return masked[pos] == ">" and masked[pos - 1] != "-" and (pos + 1 >= len(masked) or masked[pos + 1] != "=")


def close_of(masked, pos, angles=False):
    stack = []
    cur = pos
    while cur < len(masked):
        char = masked[cur]
        if char in OPENS:
            stack.append(OPENS[char])
        elif angles and is_angle_open(masked, cur):
            stack.append(">")
        elif char in ")]}" or (angles and char == ">" and is_angle_close(masked, cur)):
            if not stack or stack[-1] != char:
                return -1
            stack.pop()
        if not stack:
            return cur
        cur += 1
    return -1


def split_top(masked, start, end, seps):
    parts = []
    depth = 0
    begin = start
    for cur in range(start, end):
        char = masked[cur]
        if char in OPENS or is_angle_open(masked, cur):
            depth += 1
        elif char in ")]}" or (char == ">" and is_angle_close(masked, cur)):
            depth -= 1
        elif depth == 0 and char in seps:
            parts.append((begin, cur))
            begin = cur + 1
    parts.append((begin, end))
    return parts


def trim(masked, span):
    begin, end = span
    while begin < end and masked[begin].isspace():
        begin += 1
    while end > begin and masked[end - 1].isspace():
        end -= 1
    return begin, end


def items_of(masked, start, end, seps=","):
    return [span for span in (trim(masked, part) for part in split_top(masked, start, end, seps)) if span[0] < span[1]]


def split_pipes(masked, start, end):
    parts = []
    depth = 0
    begin = start
    cur = start
    while cur < end:
        char = masked[cur]
        if char in OPENS:
            depth += 1
        elif char in ")]}":
            depth -= 1
        elif depth == 0 and masked.startswith("|>", cur):
            parts.append(trim(masked, (begin, cur)))
            begin = cur + 2
            cur += 1
        cur += 1
    parts.append(trim(masked, (begin, end)))
    return parts


def cut_annotations(masked, span):
    begin, end = span
    depth = 0
    for cur in range(begin, end):
        char = masked[cur]
        if char in OPENS:
            depth += 1
        elif char in ")]}":
            depth -= 1
        elif depth == 0 and char == "@":
            return trim(masked, (begin, cur))
    return trim(masked, span)


def line_indent(text, pos):
    start = text.rfind("\n", 0, pos) + 1
    return start, re.match(r"[ \t]*", text[start:]).group(0)


def line_end(text, pos):
    end = text.find("\n", pos)
    return len(text) if end < 0 else end


def next_line_continues(masked, pos):
    cur = pos
    while cur < len(masked):
        end = line_end(masked, cur)
        line = masked[cur:end].strip()
        if line:
            return line.startswith("@")
        cur = end + 1
    return False


class Decl:
    def __init__(self, masked, match):
        self.indent = match.group(1)
        self.start = match.start(2)
        self.word = match.group(3)
        self.name = match.group(4)
        self.params = None
        cur = match.end()
        if cur < len(masked) and masked[cur] == "(":
            close = close_of(masked, cur)
            if close >= 0:
                self.params = (cur + 1, close)
                cur = close + 1
        self.after_params = cur
        depth = 0
        self.body = None
        while cur < len(masked):
            char = masked[cur]
            if char in "([":
                depth += 1
            elif char in ")]":
                depth -= 1
            elif depth == 0 and char == "{":
                close = close_of(masked, cur)
                if close >= 0:
                    self.body = (cur, close)
                break
            elif depth == 0 and char in "};":
                break
            elif depth <= 0 and char == "\n" and not next_line_continues(masked, cur + 1):
                break
            cur += 1
        self.header_end = cur
        self.end = self.body[1] + 1 if self.body else len(masked[:cur].rstrip())
        self.header = masked[self.after_params:self.header_end]

    def super_spans(self, masked):
        if self.word == "alias" or not self.header.lstrip().startswith(":"):
            return None, []
        colon = self.after_params + self.header.index(":")
        cut = colon + 1
        depth = 0
        while cut < self.header_end:
            char = masked[cut]
            if char in OPENS or is_angle_open(masked, cut):
                depth += 1
            elif char in ")]}" or (char == ">" and is_angle_close(masked, cut)):
                depth -= 1
            elif depth == 0 and char == "@":
                break
            cut += 1
        return colon, items_of(masked, colon + 1, cut)

    def supers(self, masked):
        found = []
        for begin, end in self.super_spans(masked)[1]:
            match = NAME.match(masked, begin, end)
            if match:
                found.append(match.group(0))
        return found

    def output(self, masked):
        at = self.header.find("->")
        if at < 0:
            return None
        begin = self.after_params + at + 2
        end = begin
        depth = 0
        while end < self.header_end:
            char = masked[end]
            if char in OPENS or is_angle_open(masked, end):
                depth += 1
            elif char in ")]}" or (char == ">" and is_angle_close(masked, end)):
                depth -= 1
            elif depth == 0 and char == "@":
                break
            end += 1
        return trim(masked, (begin, end))


def decls(masked):
    return [Decl(masked, match) for match in DECL.finditer(masked)]


class Member:
    def __init__(self, masked, name, start, value_start, end, block):
        self.name = name
        self.start = start
        self.value_start = value_start
        self.end = trim(masked, (start, end))[1]
        self.block = block


def value_end(masked, start, limit, seps):
    depth = 0
    cur = start
    while cur < limit:
        char = masked[cur]
        if char in OPENS or is_angle_open(masked, cur):
            depth += 1
        elif char in ")]}" or (char == ">" and is_angle_close(masked, cur)):
            depth -= 1
        elif depth <= 0 and char in seps:
            break
        cur += 1
    return cur


def members(masked, block):
    open_pos, close_pos = block
    seps = "\n;" if "\n" in masked[open_pos:close_pos] else "\n;,"
    found = []
    cur = open_pos + 1
    while cur < close_pos:
        if masked[cur].isspace() or masked[cur] in seps:
            cur += 1
            continue
        match = NAME.match(masked, cur, close_pos)
        if not match:
            cur = max(value_end(masked, cur, close_pos, seps), cur + 1)
            continue
        after = match.end()
        while after < close_pos and masked[after] in " \t":
            after += 1
        if after < close_pos and masked[after] == "{":
            close = close_of(masked, after)
            close = close_pos - 1 if close < 0 or close >= close_pos else close
            found.append(Member(masked, match.group(0), cur, after, close + 1, (after, close)))
            cur = close + 1
            continue
        value_start = after + 1 if after < close_pos and masked[after] == ":" else match.end()
        end = value_end(masked, value_start, close_pos, seps)
        found.append(Member(masked, match.group(0), cur, value_start, end, None))
        cur = max(end, cur + 1)
    return found


def member_named(found, name):
    return next((member for member in found if member.name == name), None)


def member_indent(text, masked, block):
    open_pos, close_pos = block
    cur = line_end(masked, open_pos) + 1
    while cur < close_pos:
        end = line_end(masked, cur)
        if masked[cur:min(end, close_pos)].strip():
            return re.match(r"[ \t]*", text[cur:]).group(0)
        cur = end + 1
    return line_indent(text, open_pos)[1] + "  "


def add_entries(text, masked, block, entries):
    open_pos, close_pos = block
    inner = masked[open_pos + 1:close_pos]
    if "\n" not in inner and not inner.strip():
        return open_pos + 1, close_pos, " " + ", ".join(entries) + " "
    last_newline = text.rfind("\n", open_pos, close_pos)
    if last_newline >= 0 and not masked[last_newline + 1:close_pos].strip():
        indent = member_indent(text, masked, block)
        return last_newline, last_newline, "".join(f"\n{indent}{entry}" for entry in entries)
    last = close_pos
    while masked[last - 1] in " \t":
        last -= 1
    return last, last, "".join(f", {entry}" for entry in entries)


def add_block(text, masked, block, name, entries):
    open_pos, close_pos = block
    if "\n" not in masked[open_pos:close_pos]:
        return add_entries(text, masked, block, [f"{name} {{ {', '.join(entries)} }}"])
    indent = member_indent(text, masked, block)
    lines = [f"{indent}{name} {{"] + [f"{indent}  {entry}" for entry in entries] + [f"{indent}}}"]
    return add_entries(text, masked, block, ["\n".join(lines)[len(indent):]])


def removal(text, masked, start, end):
    begin, indent = line_indent(text, start)
    stop = line_end(text, end)
    if begin + len(indent) == start and not masked[end:stop].strip():
        return (begin - 1, stop, "") if begin > 0 else (begin, min(stop + 1, len(text)), "")
    after = end
    while after < len(masked) and masked[after] in " \t":
        after += 1
    if after < len(masked) and masked[after] == ",":
        after += 1
        while after < len(masked) and masked[after] in " \t":
            after += 1
        return start, after, ""
    before = start
    while before > 0 and masked[before - 1] in " \t":
        before -= 1
    if before > 0 and masked[before - 1] == ",":
        return before - 1, end, ""
    return start, end, ""


def item_removal(spans, index):
    if len(spans) == 1:
        return None
    if index > 0:
        return spans[index - 1][1], spans[index][1], ""
    return spans[0][0], spans[1][0], ""


STD_DECLS = []


def std_decls():
    if not STD_DECLS and STD_PRELUDE.exists():
        std_masked = scan(STD_PRELUDE.read_text(encoding="utf-8"))[0]
        STD_DECLS.append((std_masked, decls(std_masked)))
    return STD_DECLS


class Action:
    def __init__(self, masked, decl):
        self.subject = None
        self.subject_type = None
        if decl.params:
            parts = items_of(masked, decl.params[0], decl.params[1])
            if parts:
                name, _, kind = masked[parts[0][0]:parts[0][1]].partition(":")
                head = NAME.match(kind.strip())
                self.subject = name.strip()
                self.subject_type = head.group(0) if head else None
        span = decl.output(masked)
        head = NAME.match(masked, span[0], span[1]) if span else None
        self.preserves = bool(head and self.subject and head.group(0) == self.subject)


class Knowledge:
    def __init__(self, masked):
        self.own = decls(masked)
        self.supers = {}
        self.actions = {}
        self.ingredients = set()
        std_ingredients = set()
        sources = [(std_masked, found, False) for std_masked, found in std_decls()] + [(masked, self.own, True)]
        for source_masked, found, own in sources:
            for decl in found:
                if decl.word in ("ingredient", "trait", "kind", "alias"):
                    self.supers[decl.name] = decl.supers(source_masked)
                if decl.word == "ingredient":
                    self.ingredients.add(decl.name)
                    if not own:
                        std_ingredients.add(decl.name)
                if decl.word == "action":
                    self.actions[decl.name] = Action(source_masked, decl)
        self.own_actions = {decl.name for decl in self.own if decl.word == "action"}
        self.liquids = {name for name in std_ingredients if "Liquid" in self.closure(name)} - {"Water"}

    def closure(self, name):
        seen = set()
        todo = list(self.supers.get(name, []))
        while todo:
            item = todo.pop()
            if item not in seen:
                seen.add(item)
                todo.extend(self.supers.get(item, []))
        return seen


class Context:
    def __init__(self, text, leads, notes):
        self.text = text
        self.masked, self.strings = scan(text)
        self.know = Knowledge(self.masked)
        self.leads = leads
        self.notes = notes

    def note(self, pos, message):
        self.notes.append(f"{self.text.count(chr(10), 0, pos) + 1}: {message}")


def rewrite_names(ctx):
    text = ctx.text
    edits = [(match.start(), match.end(), RETIRED[match.group(1)]) for match in RETIRED_TOKEN.finditer(ctx.masked)]
    for start, end in ctx.strings:
        inner = text[start + 1:end - 1]
        if end - start >= 2 and text[end - 1] == '"' and inner in RETIRED:
            edits.append((start + 1, end - 1, RETIRED[inner]))
    for line in ARGS_LINE.finditer(text):
        if ctx.masked[line.start()] != " ":
            continue
        for token in RETIRED_TOKEN.finditer(line.group(0)):
            edits.append((line.start() + token.start(), line.start() + token.end(), RETIRED[token.group(1)]))
    return edits


def line_starts(text):
    return [0] + [index + 1 for index, char in enumerate(text) if char == "\n"]


def at_column(text, starts, index, column):
    if index >= len(starts):
        return None
    pos = starts[index] + column - 1
    return pos if column >= 1 and pos <= line_end(text, starts[index]) else None


def is_binding(text, masked, pos, name):
    begin = text.rfind("\n", 0, pos) + 1
    before = masked[begin:pos]
    if re.search(r"\blet\s*$", before) or re.search(r"\blet\s*\([\w\s,]*$", before):
        return True
    return re.match(r"\s*:", masked[pos + len(name):]) is not None and \
        (not before.strip() or before.rstrip()[-1:] in "{,")


def find_binding(text, masked, starts, line, column, name):
    for index in range(line - 1, len(starts)):
        pos = at_column(text, starts, index, column)
        if pos is None or not text.startswith(name, pos) or masked[pos] != text[pos]:
            continue
        if (pos > 0 and (text[pos - 1].isalnum() or text[pos - 1] == "_")) or \
                NAME.match(text, pos).group(0) != name or text[max(0, pos - 8):pos] == "discard(":
            continue
        if is_binding(text, masked, pos, name):
            return pos
    return None


def find_expression(text, masked, starts, line, column, expr):
    for index in range(line - 1, len(starts)):
        pos = at_column(text, starts, index, column)
        if pos is None or masked[pos] != text[pos]:
            continue
        if text.startswith("discard(" + expr, pos):
            return None
        if text.startswith(expr, pos):
            return pos, pos + len(expr), f"discard({expr})"
    return None


def enclosing_block(masked, pos):
    found = None
    for match in re.finditer(r"\{", masked[:pos]):
        close = close_of(masked, match.start())
        if close > pos and (found is None or match.start() > found[0]):
            found = (match.start(), close)
    return found


def continues(masked, newline):
    before = masked[:newline].rstrip()
    after = masked[newline + 1:].lstrip()
    return before.endswith(CONTINUED) or after.startswith(("|>", "@", "."))


def statement_end(masked, start):
    depth = 0
    cur = start
    while cur < len(masked):
        char = masked[cur]
        if char in OPENS:
            depth += 1
        elif char in ")]}":
            if depth == 0:
                break
            depth -= 1
        elif char == "\n" and depth == 0 and not continues(masked, cur):
            break
        cur += 1
    return trim(masked, (start, cur))[1]


def statement_of(masked, pos):
    block = enclosing_block(masked, pos)
    if block and re.search(r"\bingredients\s*$", masked[:block[0]]):
        word = re.search(r"\bingredients\s*$", masked[:block[0]])
        return word.start(), block[1] + 1
    begin = masked.rfind("\n", 0, pos) + 1
    lets = list(re.finditer(r"\blet\b", masked[begin:pos]))
    if not lets:
        return None
    start = begin + lets[-1].start()
    return start, statement_end(masked, start)


def following_discards(masked, pos):
    found = set()
    cur = pos + 1
    while cur < len(masked):
        end = line_end(masked, cur)
        match = DISCARD_LINE.fullmatch(masked[cur:end].strip())
        if not match:
            break
        found.add(match.group(1))
        cur = end + 1
    return found


def discard_edit(text, masked, span, names):
    start, end = span
    begin, indent = line_indent(text, start)
    nested = begin + len(indent) != start
    stop = line_end(text, end)
    if not masked[end:stop].strip():
        existing = following_discards(masked, stop) if stop < len(masked) else set()
        fresh = [name for name in names if name not in existing]
        if not fresh:
            return None
        own = indent + ("  " if nested else "")
        return stop, stop, "".join(f"\n{own}discard({name})" for name in fresh)
    after = end
    while after < stop and masked[after] in " \t":
        after += 1
    return end, after, "".join(f"\n{indent}  discard({name})" for name in names) + f"\n{indent}"


def rewrite_discard(ctx):
    text, masked = ctx.text, ctx.masked
    starts = line_starts(text)
    groups = {}
    edits = []
    for line, column, name in sorted(set(ctx.leads())):
        if not NAME.fullmatch(name):
            wrap = find_expression(text, masked, starts, line, column, name)
            if wrap:
                edits.append(wrap)
            continue
        pos = find_binding(text, masked, starts, line, column, name)
        span = statement_of(masked, pos) if pos is not None else None
        if span is None:
            ctx.notes.append(f"{line}: no binding of {name} found for discard")
            continue
        groups.setdefault(span, [])
        if name not in [bound for _, bound in groups[span]]:
            groups[span].append((pos, name))
    for span, bound in groups.items():
        edit = discard_edit(text, masked, span, [name for _, name in sorted(bound)])
        if edit:
            edits.append(edit)
    return edits


def safe_doneness_edit(ctx, match):
    block = enclosing_block(ctx.masked, match.start())
    if block:
        found = members(ctx.masked, block)
        member = next((item for item in found if item.start == match.start()), None)
        if member and member_named(found, "minDoneness"):
            return removal(ctx.text, ctx.masked, member.start, member.end)
    return match.start(), match.end(), "minDoneness"


def rewrite_min_doneness(ctx):
    return [safe_doneness_edit(ctx, match) for match in re.finditer(r"(?<![\w.])safeDoneness\b", ctx.masked)]


def raw_member_edit(ctx, block):
    found = members(ctx.masked, block)
    props = member_named(found, "props")
    if props and props.block:
        if any(member_named(members(ctx.masked, props.block), name) for name in ("minDoneness", "safeDoneness")):
            return None
        return add_entries(ctx.text, ctx.masked, props.block, ["minDoneness: raw"])
    return add_block(ctx.text, ctx.masked, block, "props", ["minDoneness: raw"])


def raw_decl_edit(ctx, decl):
    if decl.body:
        return raw_member_edit(ctx, decl.body)
    indent = decl.indent
    body = f" {{\n{indent}  props {{\n{indent}    minDoneness: raw\n{indent}  }}\n{indent}}}"
    return decl.end, decl.end, body


def supers_edit(ctx, decl):
    colon, spans = decl.super_spans(ctx.masked)
    names = [ctx.masked[begin:end] for begin, end in spans]
    if "RawEdible" not in names:
        return None
    edit = item_removal(spans, names.index("RawEdible"))
    if edit:
        return edit
    start = colon
    while start > 0 and ctx.masked[start - 1] in " \t":
        start -= 1
    return start, spans[0][1], ""


def part_edits(ctx, part):
    found = members(ctx.masked, part.block)
    traits = member_named(found, "traits")
    if traits is None:
        return []
    begin, end = trim(ctx.masked, (traits.value_start, traits.end))
    listed = ctx.masked[begin:begin + 1] == "[" and close_of(ctx.masked, begin) == end - 1
    spans = items_of(ctx.masked, begin + 1, end - 1) if listed else items_of(ctx.masked, begin, end)
    names = [ctx.masked[start:stop] for start, stop in spans]
    if "RawEdible" not in names:
        return []
    edit = item_removal(spans, names.index("RawEdible"))
    edits = [edit or removal(ctx.text, ctx.masked, traits.start, traits.end)]
    added = raw_member_edit(ctx, part.block)
    return edits + ([added] if added else [])


def rewrite_raw_edible(ctx):
    edits = []
    raw_traits = set()
    raw_ingredients = []
    for decl in ctx.know.own:
        if decl.word not in ("ingredient", "trait"):
            continue
        edit = supers_edit(ctx, decl)
        if edit:
            edits.append(edit)
            if decl.word == "trait":
                raw_traits.add(decl.name)
            else:
                raw_ingredients.append(decl)
    for decl in ctx.know.own:
        if decl.word != "ingredient":
            continue
        if decl in raw_ingredients or ctx.know.closure(decl.name) & raw_traits:
            added = raw_decl_edit(ctx, decl)
            if added:
                edits.append(added)
        parts = member_named(members(ctx.masked, decl.body), "parts") if decl.body else None
        if parts and parts.block:
            for part in members(ctx.masked, parts.block):
                if part.block:
                    edits.extend(part_edits(ctx, part))
    return edits


class Entry:
    def __init__(self, text, masked, member):
        begin, end = cut_annotations(masked, (member.value_start, member.end))
        head = re.match(r"[A-Z]\w*", masked[begin:end])
        cur = begin
        if head:
            self.kind = head.group(0)
            cur = begin + head.end()
            if masked[cur:cur + 1] == "<":
                close = close_of(masked, cur, angles=True)
                cur = close + 1 if close >= 0 else end
        else:
            self.kind = member.name[:1].upper() + member.name[1:]
        self.amount = text[cur:end].strip()


class Scope:
    def __init__(self, text, masked, decl):
        self.decl = decl
        self.kind = decl.word
        self.block = None
        self.entries = {}
        found = members(masked, decl.body)
        ingredients = member_named(found, "ingredients")
        if ingredients and ingredients.block:
            self.block = ingredients.block
            for member in members(masked, self.block):
                if member.block is None and member.value_start > member.start + len(member.name):
                    self.entries[member.name] = Entry(text, masked, member)
        open_pos, close_pos = decl.body
        self.lets = [(match.start(), match.group(1), (match.end(), statement_end(masked, match.start())))
                     for match in LET.finditer(masked, open_pos, close_pos)]
        self.used = set(NAME.findall(masked[decl.start:decl.end]))
        self.added = []

    def supply(self, base, amount):
        if self.kind != "recipe":
            return f"buy Water {amount}"
        name = base
        count = 2
        while name in self.used:
            name = f"{base}{count}"
            count += 1
        self.used.add(name)
        self.added.append(f"{name}: Water {amount}")
        return name

    def edit(self, text, masked):
        if not self.added:
            return None
        if self.block:
            return add_entries(text, masked, self.block, self.added)
        open_pos, close_pos = self.decl.body
        indent = member_indent(text, masked, self.decl.body)
        block = [f"\n{indent}ingredients {{"] + [f"\n{indent}  {entry}" for entry in self.added] + [f"\n{indent}}}"]
        stop = line_end(masked, open_pos)
        after = open_pos + 1
        if masked[after:min(stop, close_pos)].strip():
            while masked[after] in " \t":
                after += 1
            return open_pos + 1, after, "".join(block) + f"\n{indent}"
        return open_pos + 1, open_pos + 1, "".join(block)


class Site:
    def __init__(self, masked, match):
        self.word = match.group(1)
        self.start = match.start(1)
        self.end = match.end(1)
        before = masked[:self.start].rstrip()
        self.piped = before.endswith("|>")
        self.pipe_at = len(before) - 2
        after = self.end
        while after < len(masked) and masked[after] in " \t":
            after += 1
        self.parens = None
        self.args = []
        if after < len(masked) and masked[after] == "(":
            close = close_of(masked, after)
            if close >= 0:
                self.parens = (after, close)
                self.args = items_of(masked, after + 1, close)
        named = [NAMED.match(masked, begin, end) for begin, end in self.args]
        self.named = {match.group(1) for match in named if match}
        self.positional = [span for span, match in zip(self.args, named) if not match]

    def readable(self):
        return self.parens is not None or self.piped

    def slot(self):
        index = 0 if self.piped else 1
        return self.positional[index] if len(self.positional) > index else None

    def insert(self, arg):
        if self.piped:
            if self.parens is None:
                return self.end, self.end, f"({arg})"
            if not self.args:
                return self.parens[0] + 1, self.parens[1], arg
            return self.args[0][0], self.args[0][0], f"{arg}, "
        return self.args[0][1], self.args[0][1], f", {arg}"


def chain_head(masked, pipe_at):
    cur = pipe_at
    depth = 0
    while cur > 0:
        char = masked[cur - 1]
        if char in ")]}":
            depth += 1
        elif char in "([{":
            if depth == 0:
                break
            depth -= 1
        elif depth == 0 and char == ",":
            break
        elif depth == 0 and char == "=" and masked[cur - 2:cur] not in (">=", "<=", "==", "!=") and \
                masked[cur:cur + 1] != "=":
            break
        elif depth == 0 and char == "\n" and not continues(masked, cur - 1):
            break
        cur -= 1
    return split_pipes(masked, cur, pipe_at)[0]


def subject_of(masked, site):
    if site.piped:
        return chain_head(masked, site.pipe_at)
    return site.positional[0] if site.positional else None


def trace(ctx, scope, span, depth=0):
    masked = ctx.masked
    begin, end = cut_annotations(masked, span)
    if depth > 30 or begin >= end:
        return None, None
    pipes = split_pipes(masked, begin, end)
    if len(pipes) > 1:
        return trace(ctx, scope, pipes[0], depth + 1)
    expr = masked[begin:end]
    bought = re.match(r"buy\s+([A-Z]\w*)", expr)
    if bought:
        return bought.group(1), None
    if NAME.fullmatch(expr):
        bound = [rhs for pos, name, rhs in scope.lets if name == expr and pos < begin]
        if bound:
            return trace(ctx, scope, bound[-1], depth + 1)
        entry = scope.entries.get(expr)
        return (entry.kind, entry) if entry else (None, None)
    call = re.match(r"([A-Za-z_]\w*)\s*\(", expr)
    if not call or close_of(masked, begin + call.end() - 1) != end - 1:
        return None, None
    action = ctx.know.actions.get(call.group(1))
    if action is None or not action.preserves:
        return None, None
    args = [span for span in items_of(masked, begin + call.end(), end - 1) if not NAMED.match(masked, *span)]
    kind, entry = trace(ctx, scope, args[0], depth + 1) if args else (None, None)
    if kind is None and action.subject_type in ctx.know.ingredients:
        return action.subject_type, None
    return kind, entry


def medium_edits(ctx, site, scope):
    subject = subject_of(ctx.masked, site)
    if subject is None:
        ctx.note(site.start, f"{site.word} left for a hand edit: no subject")
        return []
    kind = trace(ctx, scope, subject)[0]
    if site.word == "boil" and kind == "Water":
        stop = site.parens[1] + 1 if site.parens else site.end
        if site.piped:
            return [(site.start, stop, "boilWater")]
        return [(site.start, stop, f"boilWater({ctx.text[subject[0]:subject[1]]})")]
    if site.word == "boil" and kind in ctx.know.liquids:
        return [(site.start, site.end, "simmer")]
    slot = site.slot()
    if "water" in site.named or (slot and (re.match(r"boilWater\b", ctx.masked[slot[0]:slot[1]])
                                          or trace(ctx, scope, slot)[0] == "Water")):
        return []
    return [site.insert(f"boilWater({scope.supply('boilingWater', '1 L')})")]


def times(number, factor):
    return format((Decimal(number) * Decimal(factor)).normalize(), "f")


def rice_water(amount):
    match = AMOUNT.fullmatch(amount)
    if not match:
        return "400 ml"
    low, high, unit, per = match.groups()
    if unit in MASS_UNITS:
        factor, unit = "1.5", MASS_UNITS[unit]
    elif unit in VOLUME_UNITS:
        factor = "1.2"
    else:
        return "400 ml"
    numbers = [times(low, factor)] + ([times(high, factor)] if high else [])
    return "..".join(numbers) + f" {unit}" + (" per serving" if per else "")


def rice_entry(ctx, scope, subject):
    begin, end = subject
    if ctx.masked[begin] == "[" and close_of(ctx.masked, begin) == end - 1:
        for element in items_of(ctx.masked, begin + 1, end - 1):
            kind, entry = trace(ctx, scope, element)
            if kind == "Rice" and entry:
                return entry
        return None
    return trace(ctx, scope, subject)[1]


def absorb_edits(ctx, site, scope):
    if "water" in site.named or len(site.positional) >= (1 if site.piped else 2):
        return []
    subject = subject_of(ctx.masked, site)
    if subject is None:
        ctx.note(site.start, "cookRice left for a hand edit: no subject")
        return []
    entry = rice_entry(ctx, scope, subject)
    amount = rice_water(entry.amount) if entry else "400 ml"
    return [site.insert(scope.supply("riceWater", amount))]


def call_edits(ctx, words, handle):
    if any(word in ctx.know.own_actions for word in words):
        return []
    pattern = re.compile(r"(?<![\w.])(" + "|".join(words) + r")\b")
    scopes = [Scope(ctx.text, ctx.masked, decl) for decl in ctx.know.own
              if decl.word in ("recipe", "menu") and decl.body]
    edits = []
    for match in pattern.finditer(ctx.masked):
        if re.search(r"\baction\s+$", ctx.masked[:match.start()]):
            continue
        site = Site(ctx.masked, match)
        if not site.readable():
            continue
        scope = next((scope for scope in scopes if scope.decl.body[0] < site.start < scope.decl.body[1]), None)
        if scope is None:
            ctx.note(site.start, f"{site.word} left for a hand edit: outside a recipe or menu")
            continue
        edits.extend(handle(ctx, site, scope))
    return edits + [edit for edit in (scope.edit(ctx.text, ctx.masked) for scope in scopes) if edit]


def rewrite_medium(ctx):
    return call_edits(ctx, ("boil", "parboil"), medium_edits)


def rewrite_absorb(ctx):
    return call_edits(ctx, ("cookRice",), absorb_edits)


PASSES = {
    "names": rewrite_names,
    "discard": rewrite_discard,
    "medium": rewrite_medium,
    "absorb": rewrite_absorb,
    "min-doneness": rewrite_min_doneness,
    "raw-edible": rewrite_raw_edible,
}


def apply(text, edits):
    ordered = sorted(edits, key=lambda edit: (edit[0], edit[1]), reverse=True)
    kept = []
    for edit in ordered:
        if kept and edit[1] > kept[-1][0] and edit[0] < kept[-1][0]:
            continue
        kept.append(edit)
        text = text[:edit[0]] + edit[2] + text[edit[1]:]
    return text


def out_leads(text, rel):
    found = []
    for match in LEAD_LINE.finditer(text):
        if match.group(1) != rel:
            continue
        try:
            args = json.loads(match.group(4))
        except ValueError:
            continue
        if args:
            found.append((int(match.group(2)), int(match.group(3)), str(args[0])))
    return found


def json_leads(path, ozen, cache):
    root = next((folder for folder in path.parents if (folder / "package.ozen").is_file()), None)
    key = root or path
    if key not in cache:
        command = [ozen, "check", "--format", "json"] + ([] if root else [path.name])
        result = subprocess.run(command, cwd=root or path.parent, capture_output=True, text=True)
        data = None
        for chunk in [result.stdout] + result.stdout.splitlines():
            try:
                data = json.loads(chunk)
                break
            except ValueError:
                continue
        cache[key] = data or {}
    data = cache[key]
    rel = path.relative_to(root).as_posix() if root else path.name
    files = data.get("files", [])
    found = []
    for diag in data.get("diagnostics", []):
        span = diag.get("span") or {}
        index = span.get("file")
        if diag.get("code") in LEAD_CODES and isinstance(index, int) and index < len(files) and \
                files[index] == rel and diag.get("args"):
            found.append((span["start"]["line"], span["start"]["column"], str(diag["args"][0])))
    return found


def leads_for(source, ozen, cache):
    path = source.resolve()
    own = path.with_suffix(".out")
    if own.is_file():
        return out_leads(own.read_text(encoding="utf-8", errors="replace"), path.name)
    for folder in path.parents:
        expected = folder / "expected.out"
        if expected.is_file():
            return out_leads(expected.read_text(encoding="utf-8", errors="replace"),
                             path.relative_to(folder).as_posix())
        if (folder / ".git").exists():
            break
    return json_leads(path, ozen, cache) if ozen else []


def migrate(text, chosen, leads, notes):
    for name in ORDER:
        if name not in chosen:
            continue
        ctx = Context(text, leads, notes)
        edits = PASSES[name](ctx)
        if edits:
            text = apply(text, edits)
    return text


def main():
    parser = argparse.ArgumentParser(description="Rewrite .ozen files to the ledger and safety forms of plan 3.")
    parser.add_argument("--only", help="comma-separated rewrites to apply: " + ",".join(REWRITES))
    parser.add_argument("--check", action="store_true", help="report the files that would change; write nothing")
    parser.add_argument("--ozen", help="the ozen binary whose check --format json leads discard where no "
                                       "expected output lies beside a file")
    parser.add_argument("files", nargs="*")
    args = parser.parse_args()
    chosen = REWRITES
    if args.only is not None:
        chosen = [name.strip() for name in args.only.split(",") if name.strip()]
        unknown = [name for name in chosen if name not in REWRITES]
        if unknown or not chosen:
            print(f"migrate-ledger: unknown rewrite: {','.join(unknown) or '(none)'}; known: {','.join(REWRITES)}",
                  file=sys.stderr)
            return 2
    changed = 0
    cache = {}
    for path in args.files:
        source = Path(path)
        try:
            data = source.read_bytes()
        except OSError as error:
            print(f"migrate-ledger: {path}: {error.strerror}", file=sys.stderr)
            return 2
        text = data.decode("utf-8", "surrogateescape")
        notes = []
        result = migrate(text, chosen, lambda: leads_for(source, args.ozen, cache), notes)
        for note in notes:
            print(f"migrate-ledger: {path}:{note}", file=sys.stderr)
        if result == text:
            continue
        changed += 1
        if args.check:
            print(f"would change: {path}")
        else:
            source.write_bytes(result.encode("utf-8", "surrogateescape"))
    print(f"migrate-ledger: {len(args.files)} files, {changed} changed")
    return 1 if args.check and changed else 0


if __name__ == "__main__":
    sys.exit(main())
