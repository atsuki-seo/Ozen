#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

import argparse
import os
import re
import sys

CODE = re.compile(r"^[A-Z]{3}[0-9]{3}$")
SEVERITIES = ("error", "warning", "info")


def cells(line):
    out, cur, code, k = [], "", False, 0
    while k < len(line):
        c = line[k]
        if c == "\\" and k + 1 < len(line) and line[k + 1] == "|":
            cur += "|"
            k += 2
            continue
        if c == "`":
            code = not code
        if c == "|" and not code:
            out.append(cur.strip())
            cur = ""
        else:
            cur += c
        k += 1
    out.append(cur.strip())
    return out[1:-1] if len(out) >= 2 else out


def rows(plan):
    found, inside = [], False
    with open(plan, encoding="utf-8") as f:
        for line in f:
            if line.startswith("### 4.18 "):
                inside = True
                continue
            if inside and line.startswith("#"):
                break
            if inside and line.startswith("| `"):
                parts = cells(line.rstrip("\n"))
                if len(parts) >= 3:
                    found.append((parts[0].strip("`"), parts[2]))
    return found


def expected(column):
    cli = re.fullmatch(r"CLI test `cli/([A-Za-z0-9_.-]+)`", column)
    if cli:
        return ("cli", cli.group(1))
    codes, texts = [], []
    for part in column.split(","):
        part = part.strip()
        text = re.fullmatch(r"text `([^`]+)`(?: on the (\w+) line)?", part)
        if text:
            texts.append((text.group(1), text.group(2)))
            continue
        code = re.match(r"`([^`]+)`(?: \((error|warning|info)\))?", part)
        if code and CODE.match(code.group(1)):
            codes.append((code.group(2), code.group(1)))
            continue
        raise ValueError(f"unreadable expectation: {part}")
    return ("golden", codes, texts)


def has_code(lines, severity, code):
    for line in lines:
        words = line.split()
        if len(words) >= 2 and words[0] in SEVERITIES and words[1] == code:
            if severity is None or words[0] == severity:
                return True
        if f'"code":"{code}"' in line.replace(" ", ""):
            if severity is None or f'"severity":"{severity}"' in line.replace(" ", ""):
                return True
    return False


def has_text(lines, text, word):
    return any(text in line and (word is None or re.search(rf"\b{re.escape(word)}\b", line)) for line in lines)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--plan", required=True)
    parser.add_argument("goldens")
    parser.add_argument("cli")
    args = parser.parse_args()

    table = rows(args.plan)
    goldens = clis = missing = without = 0
    seen = set()
    for name, column in table:
        if name in seen:
            print(f"{name}: listed twice")
            missing += 1
            continue
        seen.add(name)
        try:
            want = expected(column)
        except ValueError as e:
            print(f"{name}: {e}")
            missing += 1
            continue
        if want[0] == "cli":
            clis += 1
            if not os.path.isfile(os.path.join(args.cli, want[1] + ".sh")):
                print(f"{name}: no CLI test {want[1]}.sh")
                missing += 1
            continue
        goldens += 1
        source = os.path.join(args.goldens, name + ".ozen")
        result = os.path.join(args.goldens, name + ".out")
        if not os.path.isfile(source) or not os.path.isfile(result):
            print(f"{name}: no golden")
            missing += 1
            continue
        with open(result, encoding="utf-8", errors="replace") as f:
            lines = f.read().splitlines()
        lacks = [(f"{sev} " if sev else "") + code for sev, code in want[1] if not has_code(lines, sev, code)]
        lacks += [f"text {text}" + (f" on the {word} line" if word else "") for text, word in want[2]
                  if not has_text(lines, text, word)]
        if lacks:
            print(f"{name}: the output lacks {', '.join(lacks)}")
            without += 1
    print(f"silent: {len(table)} rows, {goldens} goldens, {clis} CLI tests, {missing} missing, "
          f"{without} goldens without the codes or texts of their row")
    return 1 if missing or without or not table else 0


if __name__ == "__main__":
    sys.exit(main())
