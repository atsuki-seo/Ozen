# SPDX-License-Identifier: MIT OR Apache-2.0
import os
import re
import subprocess
import sys
import unicodedata
from fractions import Fraction
from urllib.parse import urlsplit

import yaml

from common import Defs, fmt, quantity, source_of, take_module, walk_values

REQUIRED = {"primary": ("url", "title", "retrieved", "location", "quote"),
            "guide": ("url", "title", "retrieved", "location", "quote", "publisher"),
            "calculation": ("title", "basis")}
NUMBERS = {"primary": "quote", "guide": "quote", "calculation": "basis"}
KINDS = ("primary", "guide", "calculation", "fct", "provisional")
GUIDE_HOSTS = (".gov", ".edu", ".go.jp", ".ac.jp", ".lg.jp", ".gov.uk", ".ac.uk", ".gc.ca")
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
JAPANESE = re.compile("[\u3000-\u303f\u3040-\u30ff\u31f0-\u31ff\u3400-\u4dbf\u4e00-\u9fff\uf900-\ufaff"
                      "\uff00-\uffef\U00020000-\U0003ffff]")


def node_value(mapping, key):
    return next((v for k, v in mapping.value if k.value == key), None)


def japanese_reasons(text):
    root = yaml.compose(text)
    searches = node_value(root, "searches") if isinstance(root, yaml.MappingNode) else None
    found = []
    for entry in searches.value if isinstance(searches, yaml.SequenceNode) else []:
        if not isinstance(entry, yaml.MappingNode):
            continue
        reason = node_value(entry, "reason")
        if isinstance(reason, yaml.ScalarNode) and JAPANESE.search(reason.value):
            date = node_value(entry, "date")
            found.append((reason.start_mark.line + 1, date.value if isinstance(date, yaml.ScalarNode) else ""))
    return found


def quote_numbers(text):
    text = unicodedata.normalize("NFKC", str(text))
    return {Fraction(n) for n in re.findall(r"[0-9]+(?:\.[0-9]+)?", text)}


def sources(defs):
    out = {}
    for s in defs.of_kind("source"):
        entry = {}
        for m in s["members"]:
            if "field" in m and m["values"]:
                text = m["values"][0]["text"]
                entry[m["field"]] = text[1:-1] if text.startswith('"') else text
        out[s["name"]] = entry
    return out


def main(argv):
    module, args = take_module(argv)
    if len(args) != 3:
        print(f"usage: {argv[0]} [--module NAME] DEFINITIONS SOURCES_OZEN SEARCH_LOG", file=sys.stderr)
        return 2
    defs = Defs(args[0])
    empty = not any(d["module"].startswith(module + ".") for d in defs.all)
    if empty:
        print(f"no definitions in module {module}", file=sys.stderr)
    table = sources(defs)
    covered = set()
    refused = []
    if os.path.exists(args[2]):
        with open(args[2], encoding="utf-8") as f:
            text = f.read()
        for entry in (yaml.safe_load(text) or {}).get("searches") or []:
            if all(entry.get(k) for k in ("date", "queries", "consulted", "reason")):
                covered.update(entry.get("covers") or [])
        refused = japanese_reasons(text)
        for line, date in refused:
            print(f"reason not in English: {line} {date}", file=sys.stderr)
    counts = {"primary": 0, "guide": 0, "calculation": 0}
    provisional = missing = mismatches = unsearched = unknown = hosts = 0
    checked = set()
    for d in defs.all:
        if not d["module"].startswith(module + "."):
            continue
        for path, value in walk_values(d):
            src = source_of(value)
            if src is None:
                continue
            kind = (table.get(src) or {}).get("kind")
            key = fmt(path)
            if kind == "provisional":
                provisional += 1
                if key not in covered:
                    unsearched += 1
                    print(f"provisional without search: {key}", file=sys.stderr)
            elif kind not in KINDS:
                unknown += 1
                print(f"unknown kind: {key} {kind or '-'}", file=sys.stderr)
            elif kind in counts:
                counts[kind] += 1
                entry = table.get(src) or {}
                if src not in checked:
                    checked.add(src)
                    for field in REQUIRED[kind]:
                        if not entry.get(field):
                            missing += 1
                            print(f"missing field: {src}.{field}", file=sys.stderr)
                    host = (urlsplit(entry.get("url", "")).hostname or "").lower()
                    if kind == "guide" and not host.endswith(GUIDE_HOSTS):
                        hosts += 1
                        print(f"guide host: {src} {host or '-'}", file=sys.stderr)
                q = quantity(value["text"])
                nums = quote_numbers(entry.get(NUMBERS[kind], ""))
                if q is None or q[0] not in nums or q[1] not in nums:
                    mismatches += 1
                    print(f"quote mismatch: {key} = {value['text']!r}", file=sys.stderr)
    pdfs = subprocess.run(["git", "ls-files", "*.pdf"], capture_output=True, text=True, cwd=ROOT).stdout.split()
    print(f"sources: {counts['primary']} primary, {counts['guide']} guide, {counts['calculation']} calculation, "
          f"{provisional} provisional, "
          f"{missing} missing fields, {mismatches} quote mismatches, {unsearched} provisional without search, "
          f"{len(pdfs)} pdf in repo")
    return 1 if missing or mismatches or unsearched or pdfs or empty or refused or unknown or hosts else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
