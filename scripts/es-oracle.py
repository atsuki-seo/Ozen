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

UNITS = {"s": 1, "min": 60, "h": 3600, "mm": 1, "cm": 10, "min/L": Fraction(60, 1000), "s/L": Fraction(1, 1000),
         "ml/min": Fraction(1, 60), "L/min": Fraction(1000, 60), "ml/s": 1}
MODEL = ("heatUp", "at", "soften")
VALUE = re.compile(r"^(-?\d+(?:\.\d+)?)(?:\.\.(-?\d+(?:\.\d+)?))? ([\w/]+)$")
ASM010 = re.compile(r"^info ASM010 estimatedDuration \S+?:(\d+):\d+-\d+:\d+ args=(\[.*\]): ")
EST013 = re.compile(r"^warning EST013 shortHeating \S+?:(\d+):\d+-\d+:\d+ args=(\[.*\]): ")
EST001 = re.compile(r"^warning EST001 unevenAddition \S+?:(\d+):\d+-\d+:\d+ args=(\[.*\]): ")
EST014 = re.compile(r"^warning EST014 hazardWait \S+?:(\d+):\d+-\d+:\d+ args=(\[.*\]): ")
EST015 = re.compile(r"^warning EST015 liquidBoilsAway \S+?:(\d+):\d+-\d+:\d+ args=(\[.*\]): ")
EST016 = re.compile(r"^info EST016 heatingNotJudged \S+?:(\d+):\d+-\d+:\d+ args=(\[.*\]): ")
SOURCES = re.compile(r"^estimates version=\S* sources=(\S*)$")

CUTS = [
    ("", None),
    ("cut(dice, 7 mm)", "7 mm"),
    ("cut(dice, 10 mm)", "10 mm"),
    ("cut(roughChop, 10 mm)", "10 mm"),
    ("cut(roughChop, 3 mm)", "3 mm"),
    ("cut(dice, size: 15 mm)", "15 mm"),
    ("cut(roughChop)", "default"),
    ("cut(rollCut)", "default"),
    ("cut(dice)", "default"),
    ("cut(roughChop, 20 mm) |> cut(dice)", "default"),
    ("cut(rollCut, 10 mm) |> cut(biteSize)", "default"),
]
DEFAULT_CUT = "3 mm"
STAGE_CUT = "cut(roughChop, 20 mm)"
WATER = 500
OIL = 100
POTS = {
    "plain": ("onion: 1 pcs", ""),
    "even": (f"onion: {WATER} g", ""),
    "heavy": (f"onion: {WATER + 1} g", ""),
    "oil": ("onion: 1 pcs", f", oil: {OIL} ml"),
}
RISE = re.compile(r"^property riseTime = \{([^}]*)\}", re.M)
EVAPORATION = re.compile(r"^property evaporationRate = \{([^}]*)\}", re.M)
BOIL_CUT = "cut(slice, 3 mm)"
WATER_TO_BOIL = 4186 * 80
LATENT_HEAT = 2257
HEATED = re.compile(r"^action (\w+)\(.*\bheat: Heat\b.*\) ->", re.M)
LIMIT = re.compile(r"^property waitLimit = ([^\n]*)$", re.M)
HAZARD = re.compile(r"^ingredient (\w+)\s*:[^{\n]*\bHazard\b", re.M)
INGREDIENT = re.compile(r"^ingredient (\w+)\b[^\n]*\{\n(.*?)^\}", re.M | re.S)
SIZE = re.compile(r"^\s*size:\s*([^\n]+)$", re.M)
HEATS = ("low", "medium", "high")
DONENESS = re.compile(r"^axis doneness : ordered \{([^}]*)\}", re.M)
TIMED = re.compile(r"^action (\w+)\(x: Food\b[^\n]*\btime: Time\b[^\n]*\) -> x<doneness: (\w+)\b", re.M)
INITIAL = re.compile(r"^\s*initial:\s*\{([^}]*)\}", re.M)
AXES = re.compile(r"^\s*axes:\s*([^\n]+)$", re.M)
NOT_JUDGED_TIME = "60 s"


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


def rise_times(folder, pattern=RISE):
    rates = {}
    for path in sorted(glob.glob(os.path.join(folder, "*.ozen"))):
        with open(path, encoding="utf-8") as f:
            m = pattern.search(strip(f.read()))
        for part in re.split(r",\s*", m.group(1).strip()) if m else ():
            key, _, val = part.partition(":")
            rates[key.strip()] = amount(val)
    return rates


def wait_limit(folder):
    for path in sorted(glob.glob(os.path.join(folder, "*.ozen"))):
        with open(path, encoding="utf-8") as f:
            m = LIMIT.search(strip(f.read()))
        if m:
            return amount(m.group(1))
    return None


def hazards(std):
    names = set()
    for path in glob.glob(os.path.join(std, "*.ozen")):
        with open(path, encoding="utf-8") as f:
            names |= set(HAZARD.findall(f.read()))
    return names


def sizes(std):
    out = {}
    for path in glob.glob(os.path.join(std, "*.ozen")):
        with open(path, encoding="utf-8") as f:
            for name, body in INGREDIENT.findall(strip(f.read())):
                m = SIZE.search(body)
                if m:
                    out[name] = amount(m.group(1))
    return out


def std_text(std):
    text = ""
    for path in sorted(glob.glob(os.path.join(std, "*.ozen"))):
        with open(path, encoding="utf-8") as f:
            text += strip(f.read()) + "\n"
    return text


def not_judged(sections, std):
    """EST016 for each std ingredient with a doneness axis and each std timed action that raises its doneness: a step
    written with a time gives [action, ingredient, value] when the package has no time for the action and the value
    the action takes it to (the value itself, or done by the model), and nothing when it has one."""
    text = std_text(std)
    m = DONENESS.search(text)
    order = [v.strip() for v in m.group(1).split(",")] if m else []
    actions = TIMED.findall(text)
    out = []
    for name, body in INGREDIENT.findall(text):
        axes = AXES.search(body)
        if not axes or "doneness" not in [a.strip() for a in axes.group(1).split(",")]:
            continue
        initial = INITIAL.search(body)
        start = {k.strip(): v.strip() for k, _, v in (p.partition(":") for p in initial.group(1).split(","))} \
            if initial else {}
        now = start.get("doneness", order[0] if order else "")
        for action, value in actions:
            if value not in order or now not in order or order.index(value) <= order.index(now):
                continue
            fields = [f for n, a, f, _ in sections if n == name and a == action]
            timed = any(value in f or value == "done" and all(k in f for k in MODEL) for f in fields)
            out.append((name, action, value, None if timed else [action, name, value]))
    return out


def data_faults(sections, rates, size, evaporation=None):
    faults = []
    heats = [h for h in HEATS if h in rates]
    for a, b in zip(heats, heats[1:]):
        for end, i in (("lower", 0), ("upper", 1)):
            if rates[a][i] < rates[b][i]:
                faults.append(f"riseTime: the {end} end of {a} is below the {end} end of {b}")
    evaporation = evaporation or {}
    heats = [h for h in HEATS if h in evaporation]
    for a, b in zip(heats, heats[1:]):
        for end, i in (("lower", 0), ("upper", 1)):
            if evaporation[a][i] > evaporation[b][i]:
                faults.append(f"evaporationRate: the {end} end of {a} is above the {end} end of {b}")
    for heat in heats:
        if heat in rates and evaporation[heat][1] >= boiled_off(rates[heat][0]):
            faults.append(f"evaporationRate: the upper end of {heat} is not below the "
                          f"{float(boiled_off(rates[heat][0]) * 60):.1f} ml/min that riseTime's power evaporates")
    for name, action, fields, _ in sections:
        for stage, (lo, _) in fields.items():
            if stage not in MODEL and lo <= 0:
                faults.append(f"{name}: the lower end of {action}.{stage} is not above 0")
        for end, i in (("lower", 0), ("upper", 1)) if "par" in fields and "done" in fields else ():
            if fields["par"][i] >= fields["done"][i]:
                faults.append(f"{name}: the {end} end of {action}.par is not below that of {action}.done")
    for name in sorted({name for name, _, _, thickness in sections if thickness}):
        thickness = next(t for n, _, _, t in sections if n == name and t)
        if name in size and thickness[1] > size[name][1]:
            faults.append(f"{name}: the upper end of thickness is above the upper end of the std's size")
    return faults


def boiled_off(rise):
    return Fraction(WATER_TO_BOIL) / (rise * 1000) / LATENT_HEAT


def boil_away(rates, rises, heat, raw, pot="plain"):
    lo, hi = Fraction(WATER) / rates[heat][1], Fraction(WATER) / rates[heat][0]
    liquid = WATER + (OIL if pot == "oil" else 0)
    if raw and heat in rises:
        lo, hi = lo + liquid * rises[heat][0], hi + liquid * rises[heat][1]
    return lo, hi


def boils(rates, rises):
    out = []
    for heat in HEATS:
        if heat not in rates or not 0 < rates[heat][0] <= rates[heat][1]:
            continue
        for raw in (True, False):
            lo, hi = boil_away(rates, rises, heat, raw)
            end = math.ceil(hi)
            out.append((heat, raw, end + 1, ["simmer", f"{end + 1} s", minutes(lo, hi)], "plain"))
            out.append((heat, raw, end, None, "plain"))
        lo, hi = boil_away(rates, rises, heat, True)
        end = math.ceil(hi)
        out.append((heat, True, end + 1, ["simmer", f"{end + 1} s", minutes(lo, hi)], "even"))
        out.append((heat, True, end + 1, None, "heavy"))
        lo, hi = boil_away(rates, rises, heat, True, "oil")
        end = math.ceil(hi)
        out.append((heat, True, end + 1, ["simmer", f"{end + 1} s", minutes(lo, hi)], "oil"))
        out.append((heat, True, end, None, "oil"))
    return out


def heated_actions(std):
    names = set()
    for path in glob.glob(os.path.join(std, "*.ozen")):
        with open(path, encoding="utf-8") as f:
            names |= set(HEATED.findall(f.read()))
    return names


def package(folder):
    sections = []
    for path in sorted(glob.glob(os.path.join(folder, "*.ozen"))):
        with open(path, encoding="utf-8") as f:
            text = f.read()
        for header, body in tree(text).items():
            words = (header or "").split()
            if len(words) != 3 or words[:2] != ["extend", "ingredient"]:
                continue
            estimates = body.get("estimates", {})
            whole = amount(estimates["thickness"]) if "thickness" in estimates else None
            for action, fields in estimates.get("heating", {}).items():
                sections.append((words[2], action, {k: amount(v) for k, v in fields.items()}, whole))
    return sections


def whole(lo, hi):
    lo, hi = math.floor(lo), math.ceil(hi)
    return f"{lo} s" if lo == hi else f"{lo}..{hi} s"


def minutes(lo, hi):
    lo, hi = math.floor(lo), math.ceil(hi)
    lo = lo - lo % 60 if lo >= 60 else lo
    hi = hi + (60 - hi % 60) % 60 if hi >= 60 else hi
    return f"{lo} s" if lo == hi else f"{lo}..{hi} s"


def modeled(fields, thick):
    up, at, soften = fields["heatUp"], fields["at"][0], fields["soften"]
    return up[0] * (thick[0] / at) ** 2 + soften[0], up[1] * (thick[1] / at) ** 2 + soften[1]


def leaf_times(fields, thickness):
    times = []
    for stage, (lo, hi) in fields.items():
        if stage in MODEL:
            continue
        times.append(("", stage, lo, hi))
        times.append((STAGE_CUT, stage, lo, hi))
    if all(k in fields for k in MODEL):
        at = fields["at"][0]
        for text, size in CUTS:
            if size is None:
                thick = thickness or (at, at)
            else:
                thick = (amount(DEFAULT_CUT if size == "default" else size)[0],) * 2
            times.append((text, "done", *modeled(fields, thick)))
    return times


def cases(sections, rates=None, heated=()):
    out = []
    for name, action, fields, thickness in sections:
        for cut, stage, lo, hi in leaf_times(fields, thickness):
            out.append((name, action, cut, stage, whole(lo, hi), None))
            for heat, (rlo, rhi) in sorted((rates or {}).items()) if action in heated and not cut else ():
                out.append((name, action, cut, stage, whole(lo + WATER * rlo, hi + WATER * rhi), heat))
    return out


def written(found):
    out = []
    for name, action, cut, stage, want, heat in found:
        lo = int(want.split("..")[0].split()[0])
        if heat or lo < 3:
            continue
        for time, short in ((f"{lo - 1} s", True), (f"{lo} s", False), (f"1..{lo - 1} s", True),
                            (f"{lo - 1}..{lo} s", False), (f"{lo - 1}.5 s", False)):
            out.append((name, action, cut, stage, time, [action, name, time, want] if short else None))
    return out


def waits(limit, names):
    if limit is None:
        return []
    lo, hi = math.floor(limit[0]), math.floor(limit[1])
    runs = [[hi + 1], [hi], [hi // 2, hi - hi // 2 + 1], [hi // 2, hi - hi // 2]] + ([[lo + 1]] if lo < hi else [])
    out = []
    for name in sorted(names):
        for times in runs:
            total = sum(times)
            out.append((name, times, [name, f"{total} s", whole(*limit)] if total > limit[1] else None))
    return out


def orders(sections):
    leaves = {}
    for name, action, fields, thickness in sections:
        for cut, stage, lo, hi in leaf_times(fields, thickness):
            if stage == "done" and all((n, a, b) != (name, lo, hi) for n, _, a, b in leaves.get(action, [])):
                leaves.setdefault(action, []).append((name, cut, lo, hi))
    out = []
    for action, found in leaves.items():
        for i, (hname, hcut, _, hhi) in enumerate(found):
            for j, (rname, rcut, rlo, _) in enumerate(found):
                if i != j:
                    out.append((action, hname, hcut, rname, rcut, hhi < rlo))
            for rname, raction, fields, thickness in sections:
                if raction != action or not all(k in fields for k in MODEL) or hhi <= fields["soften"][0]:
                    continue
                size = fields["at"][0] * math.sqrt((hhi - fields["soften"][0]) / fields["heatUp"][0])
                if thickness and size >= thickness[0]:
                    continue
                for tenth in (math.floor(size * 10), math.floor(size * 10) + 1):
                    cut = Fraction(tenth, 10)
                    rlo = modeled(fields, (cut, cut))[0]
                    out.append((action, hname, hcut, rname, f"cut(dice, {float(cut):g} mm)", hhi < rlo))
    return out


def prep(name, action):
    if name == "Egg":
        return [] if action == "boil" else ["crack"]
    return ["peel"]


def food_of(var, name, action, cut):
    return " |> ".join([var, *prep(name, action), *([cut] if cut else [])])


def program(found, timed=(), pairs=(), waited=(), boiled=(), unjudged=()):
    lines, at, wat, oat, rat, bat, nat = [], {}, {}, {}, {}, {}, {}
    for k, (name, action, value, _) in enumerate(unjudged):
        var = name[0].lower() + name[1:]
        lines += [f"recipe unjudged{k} {{", f"  ingredients {{ {var}: 1 pcs }}",
                  f"  let out = {food_of(var, name, action, '')} |> {action}(time: {NOT_JUDGED_TIME}, "
                  f"until: doneness >= {value})", "}"]
        nat[len(lines) - 1] = k
    for k, (heat, raw, time, _, pot) in enumerate(boiled):
        onion, oil = POTS[pot]
        food = f"[onion |> peel |> {BOIL_CUT}, water{', oil' if oil else ''}]"
        lines += [f"recipe boil{k} {{", f"  ingredients {{ {onion}, water: {WATER} ml{oil} }}"]
        if not raw:
            lines.append(f"  let base = {food} |> simmer(time: 20 min)")
            food = "base"
        lines += [f"  let out = {food} |> simmer(time: {time} s, heat: {heat}, lid: uncovered)", "}"]
        bat[len(lines) - 1] = k
    for k, (name, times, _) in enumerate(waited):
        prev = name[0].lower() + name[1:]
        lines += [f"recipe wait{k} {{", f"  ingredients {{ {prev}: 1 pcs }}"]
        for j, t in enumerate(times):
            lines.append(f"  let w{j} = {prev} |> rest(time: {t} s)")
            rat[len(lines)] = k
            prev = f"w{j}"
        lines.append("}")
    for k, (action, hname, hcut, rname, rcut, _) in enumerate(pairs):
        hvar = hname[0].lower() + hname[1:]
        rvar = rname[0].lower() + rname[1:] + "2"
        lines += [f"recipe order{k} {{", f"  ingredients {{ {hvar}: {hname} 1 pcs, {rvar}: {rname} 1 pcs }}",
                  f"  let first = {food_of(hvar, hname, action, hcut)} |> {action}(time: 1 s)",
                  f"  let out = [first, {food_of(rvar, rname, action, rcut)}] |> {action}(time: 1 s)", "}"]
        oat[len(lines) - 1] = k
    for k, (name, action, cut, stage, time, _) in enumerate(timed):
        var = name[0].lower() + name[1:]
        food = " |> ".join([var, *prep(name, action), *([cut] if cut else [])])
        until = "" if stage == "done" else f", until: doneness >= {stage}"
        lines += [f"recipe timed{k} {{", f"  ingredients {{ {var}: 1 pcs }}",
                  f"  let out = {food} |> {action}(time: {time}{until})", "}"]
        wat[len(lines) - 1] = k
    for k, (name, action, cut, stage, _, heat) in enumerate(found):
        var = name[0].lower() + name[1:]
        food = " |> ".join([var, *prep(name, action), *([cut] if cut else [])])
        if heat:
            line = f"[{food}, water] |> {action}(until: doneness >= {stage}, heat: {heat})"
            have = f"{var}: 1 pcs, water: {WATER} ml"
        else:
            line = f"{food} |> {action}(until: doneness >= {stage})"
            have = f"{var}: 1 pcs"
        lines += [f"recipe case{k} {{", f"  ingredients {{ {have} }}", f"  let out = {line}", "}"]
        at[len(lines) - 1] = k
    return "\n".join(lines) + "\n", at, wat, oat, rat, bat, nat


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ozen", required=True)
    ap.add_argument("--std", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "stdlib"))
    ap.add_argument("package")
    a = ap.parse_args()
    sections = package(a.package)
    evaporation = rise_times(a.package, EVAPORATION)
    faults = data_faults(sections, rise_times(a.package), sizes(a.std), evaporation)
    found = cases(sections, rise_times(a.package), heated_actions(a.std))
    timed = written(found)
    pairs = orders(sections)
    waited = waits(wait_limit(a.package), hazards(a.std))
    boiled = boils(evaporation, rise_times(a.package))
    unjudged = not_judged(sections, a.std)
    text, at, wat, oat, rat, bat, nat = program(found, timed, pairs, waited, boiled, unjudged)
    with tempfile.TemporaryDirectory() as tmp:
        with open(os.path.join(tmp, "oracle.ozen"), "w", encoding="utf-8") as f:
            f.write(text)
        out = subprocess.run([os.path.abspath(a.ozen), "check", "oracle.ozen"], cwd=tmp, capture_output=True,
                             text=True).stdout
    got, short, uneven, long, away, unsure = {}, {}, {}, {}, {}, {}
    for line in out.splitlines():
        m = ASM010.match(line)
        if m and int(m.group(1)) in at:
            got.setdefault(at[int(m.group(1))], []).append(json.loads(m.group(2)))
        m = EST013.match(line)
        if m and int(m.group(1)) in wat:
            short.setdefault(wat[int(m.group(1))], []).append(json.loads(m.group(2)))
        m = EST001.match(line)
        if m and int(m.group(1)) in oat:
            uneven.setdefault(oat[int(m.group(1))], []).append(json.loads(m.group(2)))
        m = EST014.match(line)
        if m and int(m.group(1)) in rat:
            long.setdefault(rat[int(m.group(1))], []).append((int(m.group(1)), json.loads(m.group(2))))
        m = EST015.match(line)
        if m and int(m.group(1)) in bat:
            away.setdefault(bat[int(m.group(1))], []).append(json.loads(m.group(2)))
        m = EST016.match(line)
        if m and int(m.group(1)) in nat:
            unsure.setdefault(nat[int(m.group(1))], []).append(json.loads(m.group(2)))
    differ = 0
    for k, (name, action, cut, stage, want, heat) in enumerate(found):
        args = got.get(k, [])
        if args != [[action, want, "heating"]]:
            differ += 1
            label = f"{name} {action} {cut or 'uncut'} until {stage}" + (f" with water, heat {heat}" if heat else "")
            print(f"{label}: want {json.dumps([action, want, 'heating'])}, got {json.dumps(args)}", file=sys.stderr)
    for k, (name, action, cut, stage, time, want) in enumerate(timed):
        args = short.get(k, [])
        if args != ([want] if want else []):
            differ += 1
            label = f"{name} {action} {cut or 'uncut'} to {stage} for {time}"
            print(f"{label}: want {json.dumps([want] if want else [])}, got {json.dumps(args)}", file=sys.stderr)
    for k, (action, hname, hcut, rname, rcut, want) in enumerate(pairs):
        args = uneven.get(k, [])
        if args != ([[hname, rname]] if want else []):
            differ += 1
            label = f"{hname} {hcut or 'uncut'} heated, {rname} {rcut or 'uncut'} raw, by {action}"
            print(f"{label}: want {json.dumps([[hname, rname]] if want else [])}, got {json.dumps(args)}",
                  file=sys.stderr)
    last = {}
    for line, k in rat.items():
        last[k] = max(last.get(k, 0), line)
    for k, (name, times, want) in enumerate(waited):
        args = [a if line == last[k] else ["at an earlier step", *a] for line, a in long.get(k, [])]
        if args != ([want] if want else []):
            differ += 1
            label = f"{name} rested " + " then ".join(f"{t} s" for t in times)
            print(f"{label}: want {json.dumps([want] if want else [])}, got {json.dumps(args)}", file=sys.stderr)
    for k, (heat, raw, time, want, pot) in enumerate(boiled):
        args = away.get(k, [])
        if args != ([want] if want else []):
            differ += 1
            onion, oil = POTS[pot]
            label = (f"Onion {BOIL_CUT} {'raw' if raw else 'simmered'} in water, uncovered at {heat} for {time} s"
                     + ("" if pot == "plain" else f" ({onion}{oil})"))
            print(f"{label}: want {json.dumps([want] if want else [])}, got {json.dumps(args)}", file=sys.stderr)
    for k, (name, action, value, want) in enumerate(unjudged):
        args = unsure.get(k, [])
        if args != ([want] if want else []):
            differ += 1
            label = f"{name} {action} for {NOT_JUDGED_TIME} to {value}"
            print(f"{label}: want {json.dumps([want] if want else [])}, got {json.dumps(args)}", file=sys.stderr)
    for line in out.splitlines():
        m = SOURCES.match(line)
        if m and "unsourced" in m.group(1).split(","):
            differ += 1
            print(f"sources: want no unsourced, got {m.group(1)}", file=sys.stderr)
    for fault in faults:
        differ += 1
        print(f"data: {fault}", file=sys.stderr)
    print(f"oracle: {len(found) + len(timed) + len(pairs) + len(waited) + len(boiled) + len(unjudged)} cases, "
          f"{differ} differ")
    return 0 if differ == 0 and found else 1


if __name__ == "__main__":
    sys.exit(main())
