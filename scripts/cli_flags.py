# SPDX-License-Identifier: MIT OR Apache-2.0
import os
import re

PATH = "cli/src/flags.def"
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROW = re.compile(r"^(OZEN_COMMAND|OZEN_COMMAND_SET|OZEN_FLAG|OZEN_RENDERER_ARG)\((.*)\)$", re.M)
CELL = re.compile(r'\s*("[^"]*"|[^,]+)')
FLAG_CELLS = ("flag", "short", "value", "kind", "field", "slot", "repeat", "commands", "hidden", "line")
WIDTH = {"OZEN_COMMAND": 3, "OZEN_COMMAND_SET": 2, "OZEN_FLAG": len(FLAG_CELLS), "OZEN_RENDERER_ARG": 2}


class Registry:
    def __init__(self):
        self.commands = []
        self.flags = []
        self.renderer_args = []
        self.problems = []

    def find(self, name):
        return next((f for f in self.flags if name in (f["flag"], f["short"])), None)


def cell(text):
    text = text.strip()
    if text == "nullptr":
        return None
    if text.startswith('"'):
        return text[1:-1]
    return text


def parse(text):
    reg = Registry()
    ids = {}
    for m in ROW.finditer(text):
        what = m.group(1)
        cells = [cell(c) for c in CELL.findall(m.group(2))]
        if len(cells) != WIDTH[what]:
            reg.problems.append(f"{PATH}: cannot read the row {m.group(0)}")
            continue
        if what == "OZEN_COMMAND":
            ids[cells[0]] = {cells[1]}
            reg.commands.append(cells[1])
        elif what == "OZEN_COMMAND_SET":
            ids[cells[0]] = commands_of(cells[1], ids, reg)
        elif what == "OZEN_RENDERER_ARG":
            reg.renderer_args.append(cells[1])
        else:
            row = dict(zip(FLAG_CELLS, cells))
            row["slot"] = row["slot"] and re.sub(r"^&opt\.", "", row["slot"])
            row["commands"] = commands_of(row["commands"], ids, reg)
            reg.flags.append(row)
    return reg


def commands_of(expression, ids, reg):
    out = set()
    for name in (expression or "").split("|"):
        name = name.strip()
        if name not in ids:
            reg.problems.append(f"{PATH}: {name} is not a command or a set of commands defined above its use")
            continue
        out |= ids[name]
    return frozenset(out)


def read(root=ROOT):
    path = os.path.join(root, PATH)
    if not os.path.isfile(path):
        reg = Registry()
        reg.problems.append(f"{PATH}: no such file")
        return reg
    with open(path, encoding="utf-8") as f:
        return parse(f.read())


def names(reg):
    return {n for f in reg.flags for n in (f["flag"], f["short"]) if n}


def valued(reg):
    return {n for f in reg.flags if f["value"] is not None for n in (f["flag"], f["short"]) if n}
