#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0
"""Probe the language-A diagnostics and commands on the built ozen binary."""

import argparse
import json
import os
import subprocess
import sys
import tempfile


A_OZEN = """recipe soup(servings: 2) {
  ingredients {
    water: 200 ml per serving
    onion: 0.5 pcs per serving
  }
  let onionCut = onion |> cut(slice, 3 mm)
  let soup = simer([water, onionCut], 15 min)
}
"""

DOUBLE = """recipe stew {
  ingredients {
    water: 400 ml
  }
  let a = simmer(water, 10 min)
  let b = simmer(water, 5 min)
}
"""


def run(ozen, args, cwd):
    p = subprocess.run([ozen, *args], cwd=cwd, capture_output=True, text=True)
    return p.returncode, p.stdout, p.stderr


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ozen", required=True)
    args = ap.parse_args()
    ozen = os.path.abspath(args.ozen)
    failed = []
    n = 0

    def want(name, ok, detail=""):
        nonlocal n
        n += 1
        if not ok:
            failed.append("%s%s" % (name, (": " + detail) if detail else ""))

    with tempfile.TemporaryDirectory() as work:
        open(os.path.join(work, "a.ozen"), "w", encoding="utf-8").write(A_OZEN)
        open(os.path.join(work, "double.ozen"), "w", encoding="utf-8").write(DOUBLE)

        code, out, err = run(ozen, ["check", "a.ozen"], work)
        want("a exit", code == 1, "exit %d %s" % (code, err.strip()))
        want("a simer candidate", 'args=["simer", "simmer"]' in out, out)
        want("a no unended cascade", "LIN006" not in out, out)
        want("a source mark", "^~~~" in out or "^~~~~" in out, out)

        code, out, err = run(ozen, ["check", "--fixes", "a.ozen"], work)
        want("a pipe fix", 'fixes=["onion |> peel"]' in out, out)

        code, out, err = run(ozen, ["check", "--format", "json", "a.ozen"], work)
        try:
            data = json.loads(out)
        except json.JSONDecodeError:
            data = {}
            want("a json", False, out[:200])
        nam = [d for d in data.get("diagnostics", []) if d.get("code") == "NAM001"]
        want("a json candidate", nam and nam[0].get("args") == ["simer", "simmer"], str(nam))
        typ = [d for d in data.get("diagnostics", []) if d.get("code") == "TYP006"]
        fixes = typ[0].get("fixes") if typ else []
        want(
            "a json fix",
            bool(fixes)
            and isinstance(fixes[0], dict)
            and fixes[0].get("replacement") == "onion |> peel"
            and "span" in fixes[0],
            str(typ),
        )

        code, out, err = run(ozen, ["check", "--format", "json", "double.ozen"], work)
        try:
            data = json.loads(out)
        except json.JSONDecodeError:
            data = {}
        lin = [d for d in data.get("diagnostics", []) if d.get("code") == "LIN001"]
        related = lin[0].get("related") if lin else []
        want(
            "double related",
            bool(related) and related[0].get("kind") == "firstUse",
            str(related),
        )

        code, out, err = run(ozen, ["check", "--deny", "TYP901", "a.ozen"], work)
        want("deny code is unknown name", "NAM017" in out and "TYP901" in out, out)

        open(os.path.join(work, "types.ozen"), "w", encoding="utf-8").write(
            "type HomeOptions : Options {\n  heat: Heat\n  check TYP901 warmEnough: cooks <= 2 else warn\n}\n"
            "recipe soup {\n  ingredients { water: 400 ml }\n  let soup = simmer(water, 10 min)\n}\n"
        )
        code, out, err = run(ozen, ["debug", "definitions", "types.ozen"], work)
        try:
            data = json.loads(out)
        except json.JSONDecodeError:
            data = {}
        home = [d for d in data.get("definitions", []) if d.get("name") == "HomeOptions"]
        members = home[0].get("members") if home else []
        want("type members", any(m.get("field") == "heat" for m in members) and any(m.get("field") == "check" for m in members), str(members))

        code, out, err = run(ozen, ["check", "a.ozen"], work)
        want("check english phrase", "simer is not defined" in out, out)
        code, out, err = run(ozen, ["check", "--lang", "ja", "a.ozen"], work)
        ja_path = next((p for p in (
            os.path.join(os.getcwd(), "phrases", "ja.ftl"),
            os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(ozen))), "phrases", "ja.ftl"),
        ) if os.path.isfile(p)), None)
        ja = open(ja_path, encoding="utf-8").read() if ja_path else ""
        mark = next((ln.split("=", 1)[1].strip() for ln in ja.splitlines() if ln.startswith("diag-undefined =")), "")
        want("check japanese phrase", mark != "" and mark.replace("{ $arg1 }", "simer") in out, out)

        open(os.path.join(work, "syn.ozen"), "w", encoding="utf-8").write(
            "recipe soup {\n  ingredients { water: 400 ml }\n  let soup = boil(water 3 min)\n}\n"
        )
        code, out, err = run(ozen, ["check", "--format", "json", "syn.ozen"], work)
        try:
            data = json.loads(out)
        except json.JSONDecodeError:
            data = {}
        syn = [d for d in data.get("diagnostics", []) if d.get("code") == "SYN003"]
        want("syntax expected token", syn and len(syn[0].get("args") or []) >= 2, str(syn))

        repo = os.path.dirname(os.path.dirname(os.path.dirname(ozen)))
        code, out, err = run(ozen, ["explain", "NAM001"], repo if os.path.isdir(os.path.join(repo, "tests", "golden")) else work)
        want("explain code", code == 0 and "NAM001" in out and "bad example" in out, out)
        code, out, err = run(ozen, ["doc", "cut"], work)
        want("doc cut", code == 0 and "cut" in out, out)
        code, out, err = run(ozen, ["doc", "--format", "json", "Onion"], work)
        try:
            data = json.loads(out)
        except json.JSONDecodeError:
            data = {}
        want("doc json", data.get("name") == "Onion", out[:200])

        open(os.path.join(work, "ok.ozen"), "w", encoding="utf-8").write(
            "recipe soup {\n  ingredients { water: 400 ml }\n  let soup = simmer(water, 10 min)\n}\n"
        )
        code, out, err = run(ozen, ["check", "--format", "json", "--emit", "types", "ok.ozen"], work)
        try:
            data = json.loads(out)
        except json.JSONDecodeError:
            data = {}
        values = data.get("values") or []
        want("value types", any(v.get("name") == "water" and "Water" in (v.get("type") or "") for v in values), str(values))

        open(os.path.join(work, "call.ozen"), "w", encoding="utf-8").write(
            "recipe soup {\n  ingredients { onion: 1 pcs }\n  let sliced = onion |> peel |> cut(slice, 3 mm)\n}\n"
        )
        open(os.path.join(work, "called.ozen"), "w", encoding="utf-8").write(
            "recipe soup {\n  ingredients { onion: 1 pcs }\n  let sliced = cut(peel(onion), slice, 3 mm)\n}\n"
        )
        code, out, err = run(ozen, ["check", "called.ozen"], work)
        want("call form diagnostic", "ASM013" in out, out)
        code, out, err = run(ozen, ["check", "call.ozen"], work)
        want("pipe form silent", "ASM013" not in out, out)
        code, out, err = run(ozen, ["fmt", "called.ozen"], work)
        formatted = open(os.path.join(work, "called.ozen"), encoding="utf-8").read()
        want("fmt pipe", code == 0 and "onion |> peel |> cut(slice, 3 mm)" in formatted, formatted)

        open(os.path.join(work, "hole.ozen"), "w", encoding="utf-8").write(
            "recipe soup {\n  ingredients { onion: 1 pcs }\n  let peeled = onion |> _\n}\n"
        )
        code, out, err = run(ozen, ["check", "hole.ozen"], work)
        want("hole diagnostic", "ASM014" in out and "NAM001" not in out and "peel" in out, out)
        open(os.path.join(work, "before.ozen"), "w", encoding="utf-8").write(
            "recipe soup {\n  ingredients { water: 400 ml }\n  let soup = water |> simmer(10 min)\n}\n"
        )
        open(os.path.join(work, "after.ozen"), "w", encoding="utf-8").write(
            "recipe soup {\n  ingredients { water: 400 ml }\n  let soup = water |> simmer(20 min)\n}\n"
        )
        code, out, err = run(ozen, ["diff", "before.ozen", "after.ozen"], work)
        want("diff steps", code == 0 and "→" in out, out)
        code, out, err = run(ozen, ["new", "recipe", "fresh"], work)
        created = os.path.join(work, "fresh.ozen")
        want("new recipe", code == 0 and os.path.isfile(created), out + err)
        code, out, err = run(ozen, ["check", "fresh.ozen"], work)
        want("new recipe checks", code == 0, out)

    print("language-a: %d probes, %d failed" % (n, len(failed)))
    for line in failed:
        print("FAIL", line)
    return 1 if failed or n < 1 else 0


if __name__ == "__main__":
    sys.exit(main())
