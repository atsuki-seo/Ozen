#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

import argparse
import glob
import json
import math
import os
import re
import subprocess
import sys
import tempfile
from fractions import Fraction

UNITS = {"s": 1, "min": 60, "h": 3600, "mm": 1, "cm": 10}
MODEL = ("heatUp", "at", "soften")
VALUE = re.compile(r"^(-?\d+(?:\.\d+)?)(?:\.\.(-?\d+(?:\.\d+)?))? (\w+)$")
ASM010 = re.compile(r"^info ASM010 estimatedDuration \S+?:(\d+):\d+-\d+:\d+ args=(\[.*\]): ")

CUTS = [
    ("", None),
    ("cut(dice, 7 mm)", "7 mm"),
    ("cut(dice, 10 mm)", "10 mm"),
    ("cut(roughChop, 10 mm)", "10 mm"),
    ("cut(roughChop, 3 mm)", "3 mm"),
    ("cut(dice, size: 15 mm)", "15 mm"),
    ("cut(roughChop)", "roughChop"),
    ("cut(rollCut)", "rollCut"),
    ("cut(dice)", "default"),
    ("cut(roughChop, 20 mm) |> cut(dice)", "default"),
    ("cut(rollCut, 10 mm) |> cut(biteSize)", "biteSize"),
]
DEFAULT_CUT = "3 mm"


def strip(text):
    text = re.sub(r"//[^\n]*", "", text)
    return re.sub(r"@\w+(\([^)]*\))?", "", text)


def tree(text):
    tokens = re.findall(r"\{|\}|[^{}\n]+", strip(text))
    root, stack, header = {}, [], None
    node = root
    for tok in tokens:
        tok = tok.strip()
        if not tok:
            continue
        if tok == "{":
            child = {}
            node.setdefault(header, child)
            stack.append(node)
            node, header = node[header], None
        elif tok == "}":
            node = stack.pop()
        elif ":" in tok and not tok.endswith("="):
            for part in re.split(r",\s*(?=\w+:)", tok):
                key, _, val = part.partition(":")
                node[key.strip()] = val.strip()
        else:
            header = tok
    return root


def amount(text):
    m = VALUE.match(text.strip())
    if not m or m.group(3) not in UNITS:
        raise ValueError(f"not an amount: {text!r}")
    k = UNITS[m.group(3)]
    lo = Fraction(m.group(1)) * k
    hi = Fraction(m.group(2)) * k if m.group(2) else lo
    return lo, hi


def package(folder):
    sections, nominal = [], {}
    for path in sorted(glob.glob(os.path.join(folder, "*.ozen"))):
        with open(path, encoding="utf-8") as f:
            text = f.read()
        m = re.search(r"property nominalCutSize\s*=\s*\{([^}]*)\}", strip(text))
        if m:
            for part in m.group(1).split(","):
                key, _, val = part.partition(":")
                nominal[key.strip()] = amount(val)[0]
        for header, body in tree(text).items():
            words = (header or "").split()
            if len(words) != 3 or words[:2] != ["extend", "ingredient"]:
                continue
            heating = body.get("estimates", {}).get("heating", {})
            for action, fields in heating.items():
                sections.append((words[2], action, {k: amount(v) for k, v in fields.items()}))
    return sections, nominal


def whole(lo, hi):
    lo, hi = math.floor(lo), math.ceil(hi)
    return f"{lo} s" if lo == hi else f"{lo}..{hi} s"


def cases(sections, nominal):
    out = []
    for name, action, fields in sections:
        for stage, (lo, hi) in fields.items():
            if stage in MODEL or stage == "direct":
                continue
            out.append((name, action, "", stage, whole(lo, hi)))
        if not all(k in fields for k in MODEL):
            continue
        up, at, soften = fields["heatUp"], fields["at"][0], fields["soften"]
        for text, size in CUTS:
            if size is None:
                thick = at
            elif size == "default":
                thick = amount(DEFAULT_CUT)[0]
            elif size in nominal:
                thick = nominal[size]
            elif size[0].isdigit():
                thick = amount(size)[0]
            else:
                thick = amount(DEFAULT_CUT)[0]
            r2 = (thick / at) ** 2
            out.append((name, action, text, "done", whole(up[0] * r2 + soften[0], up[1] * r2 + soften[1])))
    return out


def prep(name, action):
    if name == "Egg":
        return [] if action == "boil" else ["crack"]
    return ["peel"]


def program(found):
    lines, at = [], {}
    for k, (name, action, cut, stage, _) in enumerate(found):
        var = name[0].lower() + name[1:]
        steps = [var, *prep(name, action), *([cut] if cut else []), f"{action}(until: doneness >= {stage})"]
        lines += [f"recipe case{k} {{", f"  ingredients {{ {var}: 1 pcs }}", f"  let out = {' |> '.join(steps)}", "}"]
        at[len(lines) - 1] = k
    return "\n".join(lines) + "\n", at


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ozen", required=True)
    ap.add_argument("package")
    a = ap.parse_args()
    sections, nominal = package(a.package)
    found = cases(sections, nominal)
    text, at = program(found)
    with tempfile.TemporaryDirectory() as tmp:
        with open(os.path.join(tmp, "oracle.ozen"), "w", encoding="utf-8") as f:
            f.write(text)
        out = subprocess.run([os.path.abspath(a.ozen), "check", "oracle.ozen"], cwd=tmp, capture_output=True,
                             text=True).stdout
    got = {}
    for line in out.splitlines():
        m = ASM010.match(line)
        if m and int(m.group(1)) in at:
            got.setdefault(at[int(m.group(1))], []).append(json.loads(m.group(2)))
    differ = 0
    for k, (name, action, cut, stage, want) in enumerate(found):
        args = got.get(k, [])
        if args != [[action, want, "heating"]]:
            differ += 1
            label = f"{name} {action} {cut or 'uncut'} until {stage}"
            print(f"{label}: want {json.dumps([action, want, 'heating'])}, got {json.dumps(args)}", file=sys.stderr)
    print(f"oracle: {len(found)} cases, {differ} differ")
    return 0 if differ == 0 and found else 1


if __name__ == "__main__":
    sys.exit(main())
