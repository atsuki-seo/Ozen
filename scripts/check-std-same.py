#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

import argparse
import json
import subprocess
import sys

FOOD = "Food"
COMPOSITES = ("Mixture", "Assembly")


def fail(message):
    print(f"check-std-same: {message}", file=sys.stderr)
    sys.exit(2)


def is_type_variable(name):
    return len(name) == 1 and "A" <= name <= "Z"


def alts_key(node):
    return json.dumps(node.get("alts") or [], sort_keys=True, ensure_ascii=False)


def text_of(value):
    if isinstance(value, dict):
        return value.get("text")
    return value


def annotations_of(node):
    if not isinstance(node, dict):
        return set()
    found = set()
    for a in node.get("annotations") or []:
        args = ", ".join(str(x) for x in a.get("args") or [])
        found.add("@" + a["name"] + (f"({args})" if args else ""))
    return found


def mentions_food(node):
    if "name" in node:
        return is_type_variable(node["name"]) or node["name"] == FOOD
    return any(mentions_food(i) for i in node.get("items") or [])


def type_key(node):
    if "name" in node:
        name = node["name"]
        return ("named", FOOD if is_type_variable(name) else name, alts_key(node))
    if mentions_food(node):
        return ("form", node.get("form"), tuple(type_key(i) for i in node.get("items") or []))
    return ("text", node.get("text"))


def output_key(node, params):
    if node is None:
        return None
    if "name" not in node:
        items = node.get("items") or []
        if not items:
            return ("text", node.get("text"))
        return ("form", node.get("form"), tuple(output_key(i, params) for i in items))
    name = node["name"]
    alts = alts_key(node)
    if any(p["name"] == name for p in params):
        return ("param", name, alts)
    typed = [p["name"] for p in params if p["type"].get("name") == name]
    if is_type_variable(name):
        return ("param", typed[0], alts) if typed else ("variable", name, alts)
    if typed and node.get("alts"):
        return ("param", typed[0], alts)
    return ("type", name, alts)


def has_takes(members):
    return any("takes" in m or has_takes(m.get("members") or []) for m in members)


def read_scope(members, implicit_time, in_variant):
    scope = {"uses": [], "durations": [], "notes": set(), "fields": {}, "steps": [], "variants": [], "other": []}
    for m in members:
        if "uses" in m:
            for u in m["uses"]:
                scope["uses"].append(((u.get("name", u.get("text")), alts_key(u)), u.get("text")))
            if m.get("for") is not None:
                scope["durations"].append(text_of(m["for"]))
                scope["notes"] |= annotations_of(m["for"])
            scope["notes"] |= annotations_of(m)
        elif "takes" in m:
            if m["takes"] is not None:
                scope["durations"].append(text_of(m["takes"]))
                scope["notes"] |= annotations_of(m["takes"])
            scope["notes"] |= annotations_of(m)
        elif "variant" in m:
            inner = read_scope(m.get("members") or [], implicit_time, True)
            scope["variants"].append((m["variant"], annotations_of(m), inner))
        elif "steps" in m:
            if not in_variant:
                scope["steps"].append(text_of(m["steps"]))
        elif "field" in m:
            texts = [text_of(v) for v in m.get("values") or []]
            scope["fields"].setdefault(m["field"], []).append(texts)
        else:
            scope["other"].append(json.dumps(m, sort_keys=True, ensure_ascii=False))
    if not scope["durations"] and implicit_time:
        scope["durations"] = ["time"]
    return scope


def show(value):
    if value is None or value == []:
        return "none"
    if isinstance(value, (list, tuple, set)):
        return "[" + ", ".join(str(v) for v in (sorted(value) if isinstance(value, set) else value)) + "]"
    return str(value)


def compare_scope(report, where, before, now):
    def differ(what, b, n, b_shown=None, n_shown=None):
        if b != n:
            report(f"{where}{what} differ: before {show(b if b_shown is None else b_shown)}, "
                   f"now {show(n if n_shown is None else n_shown)}")

    differ("uses", [k for k, _ in before["uses"]], [k for k, _ in now["uses"]],
           [t for _, t in before["uses"]], [t for _, t in now["uses"]])
    differ("durations", before["durations"], now["durations"])
    differ("annotations of uses and takes", before["notes"], now["notes"])
    for field in sorted(set(before["fields"]) | set(now["fields"])):
        differ(f"values of {field}", before["fields"].get(field), now["fields"].get(field))
    differ("steps", before["steps"], now["steps"])
    differ("other members", before["other"], now["other"])
    b_names = [name for name, _, _ in before["variants"]]
    n_names = [name for name, _, _ in now["variants"]]
    differ("variants", b_names, n_names)
    n_by_name = {name: (notes, inner) for name, notes, inner in now["variants"]}
    for name, notes, inner in before["variants"]:
        if name in n_by_name:
            n_notes, n_inner = n_by_name[name]
            if notes != n_notes:
                report(f"{where}annotations of variant {name} differ: before {show(notes)}, now {show(n_notes)}")
            compare_scope(report, f"{where}variant {name}: ", inner, n_inner)


def compare_action(report, before, now, before_implicit, now_implicit):
    b_params = before.get("params") or []
    n_params = now.get("params") or []
    b_names = [p["name"] for p in b_params]
    n_names = [p["name"] for p in n_params]
    if b_names != n_names:
        report(f"parameters differ: before {show(b_names)}, now {show(n_names)}")
    else:
        for b, n in zip(b_params, n_params):
            if type_key(b["type"]) != type_key(n["type"]):
                report(f"type of parameter {b['name']} differs: before {b['type'].get('text')}, "
                       f"now {n['type'].get('text')}")
            if text_of(b.get("default")) != text_of(n.get("default")):
                report(f"default of parameter {b['name']} differs: before {show(text_of(b.get('default')))}, "
                       f"now {show(text_of(n.get('default')))}")
    b_out = before.get("output")
    n_out = now.get("output")
    if output_key(b_out, b_params) != output_key(n_out, n_params):
        report(f"output differs: before {show(text_of(b_out))}, now {show(text_of(n_out))}")
    if annotations_of(before) != annotations_of(now):
        report(f"annotations of the action differ: before {show(annotations_of(before))}, "
               f"now {show(annotations_of(now))}")
    compare_scope(
        report,
        "",
        read_scope(before.get("members") or [], before_implicit and "time" in b_names, False),
        read_scope(now.get("members") or [], now_implicit and "time" in n_names, False),
    )


def is_std(definition):
    return str(definition.get("module", "")).startswith("std.")


def definitions_of(document, origin):
    if not isinstance(document, dict) or not isinstance(document.get("definitions"), list):
        fail(f"{origin}: no list 'definitions'")
    return [d for d in document["definitions"] if is_std(d)]


def actions_of(definitions):
    return [d for d in definitions if d.get("kind") == "action"]


def composite_axes(definitions):
    for name in COMPOSITES:
        found = [d for d in definitions if d.get("kind") == "ingredient" and d.get("name") == name]
        if not found:
            yield f"{name}: no such ingredient in the current definitions"
        for d in found:
            axes = [text_of(v) for m in d.get("members") or [] if m.get("field") == "axes"
                    for v in m.get("values") or []]
            if axes:
                yield f"{name}: declares the axes {show(axes)}"


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--before", required=True, metavar="FILE")
    parser.add_argument("--ozen", required=True, metavar="OZEN")
    parser.add_argument("--composite-axes", action="store_true")
    args = parser.parse_args()

    try:
        with open(args.before, encoding="utf-8") as f:
            before_doc = json.load(f)
    except (OSError, ValueError) as e:
        fail(f"{args.before}: {e}")
    try:
        run = subprocess.run([args.ozen, "debug", "definitions"], stdout=subprocess.PIPE, check=False)
    except OSError as e:
        fail(f"{args.ozen}: {e}")
    if run.returncode != 0:
        fail(f"{args.ozen} debug definitions: exit status {run.returncode}")
    try:
        now_doc = json.loads(run.stdout.decode("utf-8"))
    except ValueError as e:
        fail(f"{args.ozen} debug definitions: {e}")

    before_defs = definitions_of(before_doc, args.before)
    now_defs = definitions_of(now_doc, f"{args.ozen} debug definitions")
    before_actions = actions_of(before_defs)
    now_actions = actions_of(now_defs)

    differences = []

    def reporter(name):
        return lambda message: differences.append(f"{name}: {message}")

    # Before `takes` exists, a parameter named `time` is the duration of an action that states none.
    # Once any action writes `takes`, the name has no meaning, so a missing `takes time` must show.
    before_implicit = not any(has_takes(a.get("members") or []) for a in before_actions)
    now_implicit = not any(has_takes(a.get("members") or []) for a in now_actions)

    now_by_name = {}
    for a in now_actions:
        now_by_name.setdefault(a["name"], []).append(a)
    seen = set()
    for a in before_actions:
        name = a["name"]
        report = reporter(name)
        if name in seen:
            report("defined more than once in the definitions before")
            continue
        seen.add(name)
        matches = now_by_name.get(name, [])
        if not matches:
            report("missing from the current definitions")
        elif len(matches) > 1:
            report("defined more than once in the current definitions")
        else:
            compare_action(report, a, matches[0], before_implicit, now_implicit)
    for name in now_by_name:
        if name not in seen:
            reporter(name)("not in the definitions before")

    if args.composite_axes:
        differences.extend(composite_axes(now_defs))

    for line in differences:
        print(line, file=sys.stderr)
    print(f"std-same: {len(before_actions)} actions, {len(differences)} differences")
    return 0 if not differences else 1


if __name__ == "__main__":
    sys.exit(main())
