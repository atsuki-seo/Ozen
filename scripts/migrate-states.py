#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

import argparse
import re
import sys
from pathlib import Path

REWRITES = ["axes", "types", "allergen", "toss", "conversion", "options", "temp", "waits"]
ORDER = ["conversion", "allergen", "axes", "temp", "types", "toss", "options", "waits"]
STD_PRELUDE = Path(__file__).resolve().parent.parent / "stdlib" / "prelude.ozen"
STD_AXES = {
    "shape": ":{whole,peeled,inShell,cracked,beaten,cut(style:CutStyle,size:Length),pureed}",
    "prep": ":set{washed,soaked(time:Time),salted,marinated(with:Sauce)}",
    "temp": ":level{frozen,chilled,room,warm,hot,boiling}",
}
SHAPE_VALUES = {
    "whole": ("form", "whole"),
    "peeled": ("skin", "removed"),
    "inShell": ("shell", "intact"),
    "cracked": ("shell", "open"),
    "beaten": ("form", "blended"),
    "pureed": ("form", "blended"),
    "cut": ("form", "pieces"),
}
PREP_VALUES = {
    "washed": ("surface", "wet"),
    "soaked": ("hydration", "soaked"),
    "salted": ("surface", "coated"),
    "marinated": ("surface", "coated"),
}
ALIASES = {
    "CookedRice": ("Rice", "doneness: done"),
    "WhippedCream": ("Cream", "form: foam"),
}
NAME = re.compile(r"[A-Za-z_]\w*")
DECL = re.compile(r"^([ \t]*)((?:local[ \t]+)?(ingredient|trait|alias|kind|action|options|axis)[ \t]+([A-Za-z_]\w*))", re.M)
ATOM = re.compile(r"(\s*)(shape|prep)\b(\s*)(:|!=|>=|<=|has\b)(\s*)([A-Za-z_]\w*)")
ANGLE = re.compile(r"[A-Za-z_]\w*<(?![=.<])")
UNTIL = re.compile(r"\buntil\s*:")
FIELD = re.compile(r"([A-Za-z_]\w*)[ \t]*:")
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


def next_line_continues(masked, pos):
    cur = pos
    while cur < len(masked):
        line_end = masked.find("\n", cur)
        line_end = len(masked) if line_end < 0 else line_end
        line = masked[cur:line_end].strip()
        if line:
            return line.startswith("@")
        cur = line_end + 1
    return False


class Decl:
    def __init__(self, masked, match):
        self.indent = match.group(1)
        self.start = match.start(2)
        self.word = match.group(3)
        self.name = match.group(4)
        self.params = None
        cur = match.end()
        if self.word in ("action", "trait") and cur < len(masked) and masked[cur] == "(":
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

    def supers(self, masked):
        mark = "=" if self.word == "alias" else ":"
        if not self.header.lstrip().startswith(mark):
            return []
        begin = self.after_params + self.header.index(mark) + 1
        return heads(masked, begin, self.header_end, "" if self.word == "alias" else ",")

    def output(self, masked):
        text = self.header
        at = text.find("->")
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
        while begin < end and masked[begin].isspace():
            begin += 1
        while end > begin and masked[end - 1].isspace():
            end -= 1
        return begin, end


def heads(masked, start, end, seps):
    cut = start
    depth = 0
    while cut < end:
        char = masked[cut]
        if char in OPENS or is_angle_open(masked, cut):
            depth += 1
        elif char in ")]}" or (char == ">" and is_angle_close(masked, cut)):
            depth -= 1
        elif depth == 0 and char == "@":
            break
        cut += 1
    found = []
    for begin, stop in split_top(masked, start, cut, seps or "\0"):
        match = NAME.match(masked[begin:stop].strip())
        if match:
            found.append(match.group(0))
    return found


def decls(masked):
    return [Decl(masked, match) for match in DECL.finditer(masked)]


def fields(masked, body):
    open_pos, close_pos = body
    found = {}
    depth = 0
    member_start = True
    cur = open_pos + 1
    while cur < close_pos:
        char = masked[cur]
        if member_start and depth == 0 and not char.isspace():
            member_start = False
            match = FIELD.match(masked, cur)
            if match and match.end() <= close_pos:
                value_start = match.end()
                end = value_start
                inner = 0
                while end < close_pos:
                    step = masked[end]
                    if step in OPENS:
                        inner += 1
                    elif step in ")]}":
                        inner -= 1
                    elif inner == 0 and step in "\n;":
                        break
                    end += 1
                found.setdefault(match.group(1), (cur, value_start, end))
                cur = end
                continue
        if char in OPENS:
            depth += 1
        elif char in ")]}":
            depth -= 1
        elif depth == 0 and char in "\n;":
            member_start = True
        cur += 1
    return found


def field_on(text, masked, body, name):
    if body is None:
        return False
    found = fields(masked, body).get(name)
    return found is not None and text[found[1]:found[2]].split("@")[0].strip() != "false"


def items_span(masked, value_start, value_end):
    end = value_end
    at = masked.find("@", value_start, value_end)
    if at >= 0:
        end = at
    begin = value_start
    while begin < end and masked[begin].isspace():
        begin += 1
    while end > begin and masked[end - 1].isspace():
        end -= 1
    return begin, end


def parse_items(text):
    text = text.strip()
    if text.startswith("[") and text.endswith("]"):
        text = text[1:-1]
    return [item.strip() for item in text.split(",") if item.strip()]


def format_items(items):
    return ", ".join(items) if items else "[]"


def parse_record(text, masked, begin, end):
    if begin >= end or masked[begin] != "{" or close_of(masked, begin) != end - 1:
        return None
    entries = []
    for part_start, part_end in split_top(masked, begin + 1, end - 1, ",;\n"):
        part = text[part_start:part_end].strip()
        if not part:
            continue
        key, colon, value = part.partition(":")
        if not colon:
            return None
        entries.append((key.strip(), value.strip()))
    return entries


def format_record(entries):
    return "{ " + ", ".join(f"{key}: {value}" for key, value in entries) + " }" if entries else "{}"


STD_DECLS = []


def std_decls():
    if not STD_DECLS and STD_PRELUDE.exists():
        std_masked = scan(STD_PRELUDE.read_text(encoding="utf-8"))[0]
        STD_DECLS.append((std_masked, decls(std_masked)))
    return STD_DECLS


class Knowledge:
    def __init__(self, text, masked):
        self.supers = {}
        self.ingredients = set()
        self.aliases = set()
        self.own_axes = {}
        sources = [(std_masked, found, False) for std_masked, found in std_decls()] + [(masked, decls(masked), True)]
        for source_masked, found, own in sources:
            for decl in found:
                if decl.word in ("ingredient", "trait", "kind", "alias"):
                    self.supers[decl.name] = decl.supers(source_masked)
                if decl.word == "ingredient":
                    self.ingredients.add(decl.name)
                if decl.word == "alias":
                    self.aliases.add(decl.name)
                if own and decl.word == "axis":
                    self.own_axes[decl.name] = re.sub(r"\s+", "", source_masked[decl.after_params:decl.end])
        self.foods = {"Food"} | self.ingredients | self.aliases
        for name in self.ingredients | self.aliases:
            self.foods |= self.closure(name)

    def closure(self, name):
        seen = set()
        todo = list(self.supers.get(name, []))
        while todo:
            item = todo.pop()
            if item not in seen:
                seen.add(item)
                todo.extend(self.supers.get(item, []))
        return seen

    def user_axis(self, axis):
        return axis in self.own_axes and self.own_axes[axis] != STD_AXES.get(axis)

    def food_params(self, masked, decl):
        if decl.params is None:
            return [], False
        foods = []
        listed = False
        for begin, end in split_top(masked, decl.params[0], decl.params[1], ","):
            name, colon, kind = masked[begin:end].partition(":")
            if not colon:
                continue
            kind = kind.strip()
            in_list = kind.startswith("[")
            match = NAME.match(kind.lstrip("[ "))
            head = match.group(0) if match else ""
            if head in self.foods:
                foods.append(name.strip())
                listed = listed or in_list
        return foods, listed


def apply(text, edits):
    for start, end, new in sorted(edits, reverse=True):
        text = text[:start] + new + text[end:]
    return text


def map_atom(axis, op, head):
    if axis == "shape":
        new_axis, new_head = SHAPE_VALUES.get(head, ("form", head))
        return new_axis, op, new_head
    new_axis, new_head = PREP_VALUES.get(head, ("surface", head))
    if new_axis == "hydration" and op == "has":
        op = ":"
    return new_axis, op, new_head


def ingredient_edits(text, masked, decl, axes_items, init_entries):
    edits = []
    found = fields(masked, decl.body) if decl.body else {}
    lines_out = []
    axes = found.get("axes")
    initial = found.get("initial")
    one_line = decl.body is not None and "\n" not in masked[decl.body[0]:decl.body[1]]
    if axes and axes_items is not None:
        begin, end = items_span(masked, axes[1], axes[2])
        if parse_items(text[begin:end]) != axes_items:
            edits.append((begin, end, format_items(axes_items)))
    if initial and init_entries:
        begin, end = items_span(masked, initial[1], initial[2])
        edits.append((begin, end, format_record(init_entries)))
    elif initial and init_entries is not None:
        edits.append(field_removal(masked, initial))
    if not axes and axes_items:
        lines_out.append("axes: " + format_items(axes_items))
    if not initial and init_entries:
        lines_out.append("initial: " + format_record(init_entries))
    if not lines_out:
        return edits
    if decl.body is None:
        edits.append((decl.end, decl.end, " { " + "; ".join(lines_out) + " }"))
    elif axes and len(lines_out) == 1 and not one_line:
        line_end = masked.find("\n", axes[2])
        line_end = len(masked) if line_end < 0 else line_end
        line_start = masked.rfind("\n", 0, axes[0]) + 1
        edits.append((line_end, line_end, "\n" + text[line_start:axes[0]] + lines_out[0]))
    elif axes and len(lines_out) == 1:
        end = len(masked[:axes[2]].rstrip())
        edits.append((end, end, "; " + lines_out[0]))
    elif one_line:
        open_pos, close_pos = decl.body
        inner = masked[open_pos + 1:close_pos].strip()
        joined = "; ".join(lines_out)
        if inner:
            begin = open_pos + 1
            while masked[begin].isspace():
                begin += 1
            edits.append((begin, begin, joined + "; "))
        else:
            edits.append((open_pos, close_pos + 1, "{ " + joined + " }"))
    else:
        open_pos = decl.body[0]
        line_end = masked.find("\n", open_pos)
        indent = member_indent(text, masked, decl)
        edits.append((line_end + 1, line_end + 1, "".join(indent + line + "\n" for line in lines_out)))
    return edits


def field_removal(masked, found):
    start, _, end = found
    line_start = masked.rfind("\n", 0, start) + 1
    line_end = masked.find("\n", end)
    line_end = len(masked) if line_end < 0 else line_end
    if not masked[line_start:start].strip() and not masked[end:line_end].strip():
        return line_start, min(line_end + 1, len(masked)), ""
    if masked[end:end + 1] == ";":
        end += 1
    while end < len(masked) and masked[end] in " \t":
        end += 1
    return start, end, ""


def member_indent(text, masked, decl):
    open_pos, close_pos = decl.body
    cur = masked.find("\n", open_pos) + 1
    while 0 < cur < close_pos:
        line_end = masked.find("\n", cur)
        line_end = close_pos if line_end < 0 else min(line_end, close_pos)
        line = masked[cur:line_end]
        if line.strip():
            return text[cur:cur + len(line) - len(line.lstrip())]
        cur = line_end + 1
    return decl.indent + "  "


def ingredient_state(text, masked, decl):
    found = fields(masked, decl.body) if decl.body else {}
    items = None
    entries = []
    raw_initial = False
    if "axes" in found:
        begin, end = items_span(masked, found["axes"][1], found["axes"][2])
        items = parse_items(text[begin:end])
    if "initial" in found:
        begin, end = items_span(masked, found["initial"][1], found["initial"][2])
        entries = parse_record(text, masked, begin, end)
        if entries is None:
            raw_initial = True
            entries = []
    return items, entries, raw_initial


def rewrite_axes(text, masked, strings, know):
    edits = []
    for decl in decls(masked):
        if decl.word != "ingredient" or field_on(text, masked, decl.body, "structural"):
            continue
        items, entries, raw_initial = ingredient_state(text, masked, decl)
        old_items = list(items) if items is not None else None
        old_entries = list(entries)
        items = items or []
        traits = know.closure(decl.name) | set(decl.supers(masked))
        if decl.name == "Water":
            dropped = {"doneness"} | {axis for axis in ("shape", "prep") if not know.user_axis(axis)}
            items = [item for item in items if item not in dropped]
            entries = [entry for entry in entries if entry[0] not in dropped]
        else:
            form_group = ["form"] + (["skin"] if "Peelable" in traits else [])
            new_entries = []
            for key, value in entries:
                if key == "shape" and not know.user_axis("shape"):
                    match = NAME.match(value)
                    head = match.group(0) if match else value
                    axis, _, new_head = map_atom("shape", ":", head)
                    if axis not in form_group:
                        form_group.append(axis)
                    if (axis, new_head) == ("shell", "intact"):
                        continue
                    new_entries.append((axis, new_head + value[len(head):]))
                else:
                    new_entries.append((key, value))
            entries = new_entries
            surface_group = ["surface"] + (["hydration"] if "prep" in items and not know.user_axis("prep") else [])
            new_items = []
            for item in items:
                if item == "shape" and not know.user_axis("shape"):
                    group = form_group
                elif item == "prep" and not know.user_axis("prep"):
                    group = form_group + surface_group
                else:
                    group = [item]
                new_items.extend(axis for axis in group if axis not in new_items)
            new_items.extend(axis for axis in form_group + surface_group if axis not in new_items)
            items = new_items
            if "Noodle" in traits and not any(key == "form" for key, _ in entries):
                entries.append(("form", "clumped"))
        new_items = items if (old_items is not None or items) and items != old_items else old_items
        new_entries = entries if entries != old_entries and not raw_initial else None
        if new_items == old_items and new_entries is None:
            continue
        edits.extend(ingredient_edits(text, masked, decl, new_items, new_entries))
    return edits


def rewrite_temp(text, masked, strings, know):
    if know.user_axis("temp"):
        return []
    edits = []
    for decl in decls(masked):
        if decl.word != "ingredient" or field_on(text, masked, decl.body, "structural"):
            continue
        items, entries, raw_initial = ingredient_state(text, masked, decl)
        traits = know.closure(decl.name) | set(decl.supers(masked))
        value = "chilled" if "Refrigerated" in traits else "frozen" if "Frozen" in traits else "room"
        new_items = None
        new_entries = None
        if "temp" not in (items or []):
            new_items = (items or []) + ["temp"]
        if not raw_initial and not any(key == "temp" for key, _ in entries):
            new_entries = entries + [("temp", value)]
        if new_items is None and new_entries is None:
            continue
        edits.extend(ingredient_edits(text, masked, decl, new_items, new_entries))
    return edits


def atom_edits(text, masked, begin, end, know):
    match = ATOM.match(masked, begin, end)
    if not match or match.end() > end or know.user_axis(match.group(2)):
        return []
    axis, op, head = map_atom(match.group(2), match.group(4), match.group(6))
    if match.group(6) == "salted" and not masked[match.end():end].startswith("("):
        head = "coated(Salt)"
    if op == ":" and match.group(4) == "has":
        new = f"{axis}: {head}"
    else:
        new = f"{axis}{match.group(3)}{op}{match.group(5)}{head}"
    return [(match.start(2), match.end(6), new)]


def rewrite_types(text, masked, strings, know):
    edits = []
    for match in ANGLE.finditer(masked):
        open_pos = match.end() - 1
        close = close_of(masked, open_pos, angles=True)
        if close < 0:
            continue
        for begin, end in split_top(masked, open_pos + 1, close, ",|"):
            edits.extend(atom_edits(text, masked, begin, end, know))
    for match in UNTIL.finditer(masked):
        end = match.end()
        depth = 0
        while end < len(masked):
            char = masked[end]
            if char in OPENS:
                depth += 1
            elif char in ")]}":
                if depth == 0:
                    break
                depth -= 1
            elif depth == 0 and char in ",\n;":
                break
            end += 1
        edits.extend(atom_edits(text, masked, match.end(), end, know))
    return edits


def rewrite_allergen(text, masked, strings, know):
    edits = []
    for match in re.finditer(r"\bAllergen[ \t]*\(", masked):
        open_pos = match.end() - 1
        close = close_of(masked, open_pos)
        if close >= 0:
            edits.append((open_pos, open_pos + 1, "<"))
            edits.append((close, close + 1, ">"))
    return edits


def rewrite_toss(text, masked, strings, know):
    if any(decl.word == "action" and decl.name == "toss" for decl in decls(masked)):
        return []
    edits = []
    for match in re.finditer(r"\btoss\b", masked):
        after = masked[match.end():].lstrip()
        before = masked[:match.start()].rstrip()
        if after.startswith("(") or before.endswith("|>"):
            edits.append((match.start(), match.end(), "mix"))
    return edits


def rewrite_options(text, masked, strings, know):
    edits = []
    for decl in decls(masked):
        if decl.word != "options" or decl.body is None:
            continue
        for name, (_, value_start, value_end) in fields(masked, decl.body).items():
            if name not in ("allow", "warn", "deny"):
                continue
            for begin, end in strings:
                inner = text[begin + 1:end - 1]
                if value_start <= begin and end <= value_end and NAME.fullmatch(inner) and text[end - 1] == '"':
                    edits.append((begin, end, inner))
    return edits


def rewrite_conversion(text, masked, strings, know):
    edits = []
    for decl in decls(masked):
        if decl.word == "ingredient" and decl.name in ALIASES:
            base, state = ALIASES[decl.name]
            edits.append((decl.start, decl.end, f"alias {decl.name} = {base}<{state}>"))
            continue
        if decl.word != "action":
            continue
        span = decl.output(masked)
        if span is None or masked[span[0]:span[1]] not in ALIASES:
            continue
        if field_on(text, masked, decl.body, "structural") or field_on(text, masked, decl.body, "combine"):
            continue
        foods, listed = know.food_params(masked, decl)
        if len(foods) != 1 or listed:
            continue
        edits.append((span[0], span[1], f"{foods[0]}<{ALIASES[masked[span[0]:span[1]]][1]}>"))
    return edits


def rewrite_waits(text, masked, strings, know):
    edits = []
    for decl in decls(masked):
        if decl.word != "action" or decl.params is None:
            continue
        span = decl.output(masked)
        if span is None:
            continue
        output = masked[span[0]:span[1]]
        foods, listed = know.food_params(masked, decl)
        params = [masked[begin:end].partition(":")[0].strip()
                  for begin, end in split_top(masked, decl.params[0], decl.params[1], ",")]
        if output not in params or len(foods) >= 2 or listed:
            continue
        if decl.body is not None:
            found = fields(masked, decl.body)
            if "waits" in found or any(field_on(text, masked, decl.body, mark)
                                       for mark in ("joins", "combine", "structural")):
                continue
            body = masked[decl.body[0]:decl.body[1]]
            if re.search(r"^[ \t;{]*uses\b[^\n;]*\bVessel\b", body, re.M) or \
                    re.search(r"[;{][ \t]*uses\b[^\n;]*\bVessel\b", body):
                continue
            edits.append(waits_edit(text, masked, decl))
        else:
            edits.append((decl.end, decl.end, " { waits: true }"))
    return edits


def waits_edit(text, masked, decl):
    open_pos, close_pos = decl.body
    inner = masked[open_pos + 1:close_pos]
    if "\n" not in inner:
        if inner.strip():
            end = close_pos
            while masked[end - 1].isspace():
                end -= 1
            return end, end, "; waits: true"
        return open_pos, close_pos + 1, "{ waits: true }"
    line_start = masked.rfind("\n", 0, close_pos) + 1
    if masked[line_start:close_pos].strip():
        end = close_pos
        while masked[end - 1].isspace():
            end -= 1
        return end, end, "\n" + member_indent(text, masked, decl) + "waits: true"
    return line_start, line_start, member_indent(text, masked, decl) + "waits: true\n"


PASSES = {
    "axes": rewrite_axes,
    "types": rewrite_types,
    "allergen": rewrite_allergen,
    "toss": rewrite_toss,
    "conversion": rewrite_conversion,
    "options": rewrite_options,
    "temp": rewrite_temp,
    "waits": rewrite_waits,
}


def migrate(text, chosen):
    for name in ORDER:
        if name not in chosen:
            continue
        masked, strings = scan(text)
        edits = PASSES[name](text, masked, strings, Knowledge(text, masked))
        if edits:
            text = apply(text, edits)
    return text


def main():
    parser = argparse.ArgumentParser(description="Rewrite .ozen files from the old vocabulary of states to the new.")
    parser.add_argument("--only", help="comma-separated rewrites to apply: " + ",".join(REWRITES))
    parser.add_argument("--check", action="store_true", help="report the files that would change; write nothing")
    parser.add_argument("files", nargs="*")
    args = parser.parse_args()
    chosen = REWRITES
    if args.only is not None:
        chosen = [name.strip() for name in args.only.split(",") if name.strip()]
        unknown = [name for name in chosen if name not in REWRITES]
        if unknown or not chosen:
            print(f"migrate-states: unknown rewrite: {','.join(unknown) or '(none)'}; known: {','.join(REWRITES)}",
                  file=sys.stderr)
            return 2
    changed = 0
    for path in args.files:
        source = Path(path)
        try:
            data = source.read_bytes()
        except OSError as error:
            print(f"migrate-states: {path}: {error.strerror}", file=sys.stderr)
            return 2
        text = data.decode("utf-8", "surrogateescape")
        result = migrate(text, chosen)
        if result == text:
            continue
        changed += 1
        if args.check:
            print(f"would change: {path}")
        else:
            source.write_bytes(result.encode("utf-8", "surrogateescape"))
    print(f"migrate-states: {len(args.files)} files, {changed} changed")
    return 1 if args.check and changed else 0


if __name__ == "__main__":
    sys.exit(main())
