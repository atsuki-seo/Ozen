# SPDX-License-Identifier: MIT OR Apache-2.0
import os
import re

PATH = "cli/src/flags.def"
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROW = re.compile(r"^(OZEN_COMMAND|OZEN_COMMAND_SET|OZEN_FORMAT|OZEN_FLAG|OZEN_FORM|OZEN_RENDERER_ARG)\((.*)\)$", re.M)
CELL = re.compile(r'\s*("[^"]*"|[^,]+)')
FLAG_CELLS = ("flag", "short", "value", "kind", "field", "slot", "repeat", "commands", "hidden", "line")
WIDTH = {"OZEN_COMMAND": 3, "OZEN_COMMAND_SET": 2, "OZEN_FORMAT": 3, "OZEN_FLAG": len(FLAG_CELLS), "OZEN_FORM": 4,
         "OZEN_RENDERER_ARG": 2}
FORMAT_FLAG = "--format"
DEFAULT_FORMAT = "text"


class Registry:
    def __init__(self):
        self.commands = []
        self.formats = []
        self.flags = []
        self.forms = []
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
        elif what == "OZEN_FORMAT":
            ids[cells[0]] = {cells[1]}
            reg.formats.append(cells[1])
        elif what == "OZEN_RENDERER_ARG":
            reg.renderer_args.append(cells[1])
        elif what == "OZEN_FORM":
            if reg.find(cells[0]) is None:
                reg.problems.append(f"{PATH}: the form {m.group(0)} names no flag row above it")
            reg.forms.append({"flag": cells[0], "commands": commands_of(cells[1], ids, reg),
                              "formats": commands_of(cells[2], ids, reg), "message": cells[3]})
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
            reg.problems.append(f"{PATH}: {name} is not a command, a set of commands or a format defined above its use")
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


def reads(reg, row, command, fmt):
    """Whether COMMAND reads the flag of ROW in a run whose format is FMT (for --format, the value it is given)."""
    if command not in row["commands"]:
        return False
    return all(fmt in form["formats"] for form in reg.forms if form["flag"] == row["flag"] and command in form["commands"])


def command_of(reg, argv):
    """The registry command that ARGV begins with, or None."""
    for n in (2, 1):
        if len(argv) >= n and " ".join(argv[:n]) in reg.commands:
            return " ".join(argv[:n])
    return None


def kept(reg, command, words):
    """WORDS, the arguments after a command, without the flags (and their values) that COMMAND does not read in the
    format they ask for; positional arguments and flags the registry lacks are kept."""
    fmt = next((words[k + 1] for k in range(len(words) - 1) if words[k] == FORMAT_FLAG), DEFAULT_FORMAT)
    out, k = [], 0
    while k < len(words):
        row = reg.find(words[k])
        width = 2 if row is not None and row["value"] is not None and k + 1 < len(words) else 1
        if row is None or reads(reg, row, command, words[k + 1] if row["flag"] == FORMAT_FLAG and width == 2 else fmt):
            out += words[k:k + width]
        k += width
    return out


def kept_argv(reg, argv):
    """ARGV, a command and its arguments, without the flags its command does not read (kept()); ARGV whole when it
    begins with no registry command."""
    command = command_of(reg, argv)
    if command is None:
        return list(argv)
    n = len(command.split())
    return [*argv[:n], *kept(reg, command, argv[n:])]
