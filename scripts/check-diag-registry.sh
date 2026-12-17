#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
registry="$root/core/src/diag_codes.def"
names="$root/core/tests/diag-names.txt"
retired="$root/core/src/diag_retired.def"
outputs="$root/tests/golden"
layers="$root/core/src/diag_layers.def"
while [ $# -gt 0 ]; do
  case "$1" in
    --registry) registry="$2"; shift 2 ;;
    --names) names="$2"; shift 2 ;;
    --retired) retired="$2"; shift 2 ;;
    --outputs) outputs="$2"; shift 2 ;;
    --layers) layers="$2"; shift 2 ;;
    *) echo "usage: $0 [--registry FILE] [--names FILE] [--retired FILE] [--outputs DIR] [--layers FILE]" >&2; exit 2 ;;
  esac
done

exec python3 -B - "$registry" "$names" "$outputs" "$layers" "$retired" <<'PY'
import os
import re
import sys

registry, names_path, outputs, layers_path, retired_path = sys.argv[1:6]
cats = set(re.findall(r"^\s*OZNI_DIAG_LAYER\(\s*([A-Z]{3})\s*,", open(layers_path, encoding="utf-8").read(), re.M))
entries = []
for line in open(registry, encoding="utf-8"):
    m = re.match(r"^\s*OZ[PN]I_DIAG\(\s*([^,\s]+)\s*,\s*([^,\s]+)\s*,\s*([^,)\s]+)\s*(?:,\s*[A-Z]+\s*)?\)", line)
    if m:
        entries.append(m.groups())
retired = re.findall(r"^\s*OZNI_DIAG_RETIRED\(\s*([^)\s]+)\s*\)", open(retired_path, encoding="utf-8").read(), re.M) \
    if os.path.exists(retired_path) else []
listed = [l.strip() for l in open(names_path, encoding="utf-8") if l.strip() and not l.startswith("#")] \
    if os.path.exists(names_path) else []
texts = []
for d, _, files in os.walk(outputs):
    for f in files:
        if f.endswith(".out"):
            texts.append(open(os.path.join(d, f), encoding="utf-8", errors="replace").read())
blob = "\n".join(texts)
codes = [e[0] for e in entries]
full = [f"{e[1]}:{e[2]}" for e in entries]
dup_codes = len(codes) - len(set(codes))
plain = [e[2] for e in entries]
dup_names = len(plain) - len(set(plain))
for n in sorted({n for n in plain if plain.count(n) > 1}):
    print(f"shared name: {n} " + " ".join(e[0] for e in entries if e[2] == n), file=sys.stderr)
bad = 0
for code, cat, _ in entries:
    if not re.fullmatch(r"[A-Z]{3}[0-9]{3}", code) or cat not in cats or not code.startswith(cat):
        bad += 1
        print(f"bad code: {code} {cat}", file=sys.stderr)
unlisted = sorted(set(full) ^ set(listed))
for n in unlisted:
    print(f"unlisted: {n}", file=sys.stderr)
for code in retired:
    if retired.count(code) > 1 or code not in codes:
        bad += 1
        print(f"bad retired code: {code}", file=sys.stderr)
unused = 0
for code, cat, name in entries:
    shown = re.search(rf"\b{re.escape(code)} {re.escape(name)}\b", blob)
    if code in retired:
        if shown:
            bad += 1
            print(f"retired but shown: {code} {cat}:{name}", file=sys.stderr)
    elif not shown:
        unused += 1
        print(f"unused: {code} {cat}:{name}", file=sys.stderr)
print(f"diag: {len(entries)} codes, {dup_codes} duplicate codes, {dup_names} duplicate names, "
      f"{bad} bad codes, {len(unlisted)} unlisted, {unused} unused")
sys.exit(0 if not (dup_codes or dup_names or bad or unlisted or unused) and entries else 1)
PY
