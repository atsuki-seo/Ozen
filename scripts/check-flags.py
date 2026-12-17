#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

import argparse
import json
import os
import shlex
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rulelib

WARNINGS = ["-Wall", "-Wextra", "-Wpedantic", "-Wconversion", "-Wshadow", "-Wstrict-prototypes", "-Werror"]


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--configs", required=True, help="the list of configurations (NAME<TAB>CC<TAB>STD)")
    ap.add_argument("--extra", action="append", default=[])
    argv = list(sys.argv[1:] if argv is None else argv)
    joined = []
    while argv:
        a = argv.pop(0)
        if a == "--extra" and argv:
            joined.append("--extra=" + argv.pop(0))
        else:
            joined.append(a)
    args = ap.parse_args(joined)
    files = missing = 0
    for name, _, std in rulelib.core_configs(args.configs):
        db = "build/%s/compile_commands.json" % name
        try:
            with open(db, encoding="utf-8") as f:
                entries = json.load(f)
        except (OSError, ValueError) as e:
            missing += 1
            print(f"missing in {db}: {e}", file=sys.stderr)
            continue
        want = WARNINGS + [f"-std={std}"] + args.extra
        for e in entries:
            path = e["file"].replace("\\", "/")
            if "/src/" not in path or not path.endswith(".c"):
                continue
            files += 1
            words = e["arguments"] if "arguments" in e else shlex.split(e["command"])
            lacking = [w for w in want if w not in words]
            if lacking:
                missing += 1
                print(f"missing in {path} ({name}): {' '.join(lacking)}", file=sys.stderr)
    print(f"flags: {files} files, {missing} missing")
    return 0 if files and not missing else 1


if __name__ == "__main__":
    sys.exit(main())
