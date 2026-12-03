#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0

# Checks that every expected output of a golden that exists at a base tag is accounted for now:
# an output whose bytes differ is a line "PATH REASON" of the list, with a reason of the closed
# list below, and a deleted golden is named in the list of retired tests.

import argparse
import os
import posixpath
import subprocess
import sys

REASONS = (
    "syntax-dump",
    "composite-type",
    "dish-label",
    "choice",
    "conversion",
    "new-diagnostic",
    "entry-dishes",
    "make-trail",
    "registry-list",
    "level",
    "schema-version",
    "input-changed",
)


def git(root, *args, stdin=None):
    proc = subprocess.run(["git", "-C", root, *args], input=stdin, capture_output=True)
    if proc.returncode != 0:
        sys.stderr.write(proc.stderr.decode("utf-8", "replace"))
        sys.stderr.write(f"git {' '.join(args)} failed\n")
        sys.exit(2)
    return proc.stdout


def blobs_at(root, tag, paths):
    """The bytes of each path at the tag, read with one git process."""
    if not paths:
        return {}
    request = "".join(f"{tag}:{p}\n" for p in paths).encode("utf-8")
    out = git(root, "cat-file", "--batch", stdin=request)
    result, pos = {}, 0
    for path in paths:
        end = out.index(b"\n", pos)
        header = out[pos:end].split()
        pos = end + 1
        if len(header) != 3 or header[1] != b"blob":
            sys.stderr.write(f"cannot read {tag}:{path}\n")
            sys.exit(2)
        size = int(header[2])
        result[path] = out[pos:pos + size]
        pos += size + 1
    return result


def read_now(root, path):
    full = os.path.join(root, path)
    if not os.path.isfile(full):
        return None
    with open(full, "rb") as f:
        return f.read()


def files_now(root, folder):
    """The files under a folder of the working tree, as paths from the root."""
    found = set()
    top = os.path.join(root, folder)
    for base, _dirs, names in os.walk(top):
        for name in names:
            rel = os.path.relpath(os.path.join(base, name), root)
            found.add(rel.replace(os.sep, "/"))
    return found


class Golden:
    def __init__(self, name, inputs, folder):
        self.name = name      # cgolden/<path from the golden folder>
        self.inputs = inputs  # the input paths at the tag
        self.folder = folder  # the folder of a folder golden, else None


def goldens_at(tree, golden_dir):
    """Maps each expected output of the tree to its golden, as scripts/golden-entries.sh lists them."""
    paths = set(tree)
    folders = {posixpath.dirname(p) for p in tree if posixpath.basename(p) == "expected.out"}

    def in_folder(path):
        d = posixpath.dirname(path)
        while d and d != golden_dir:
            if d in folders:
                return True
            d = posixpath.dirname(d)
        return False

    result = {}
    for p in tree:
        folder = posixpath.dirname(p)
        if posixpath.basename(p) == "expected.out":
            stem = folder
            inputs = sorted(q for q in tree if q.startswith(folder + "/") and q != p)
        elif p.endswith(".out") and p[:-4] + ".ozen" in paths and not in_folder(p):
            stem, folder = p[:-4], None
            inputs = [stem + ".ozen"]
        else:
            continue
        result[p] = Golden("cgolden/" + posixpath.relpath(stem, golden_dir), inputs, folder)
    return result


def input_changed(root, tag, output, golden):
    if golden.folder is None:
        now = set(golden.inputs)
    else:
        now = files_now(root, golden.folder) - {output}
    if now != set(golden.inputs):
        return True
    before = blobs_at(root, tag, golden.inputs)
    return any(read_now(root, p) != before[p] for p in golden.inputs)


def read_entries(path):
    """The lines of the list as (line number, path, reason or None)."""
    entries = []
    with open(path, encoding="utf-8", errors="replace") as f:
        for number, line in enumerate(f, 1):
            words = line.split()
            if not words or words[0].startswith("#"):
                continue
            entries.append((number, words[0], words[1] if len(words) > 1 else None))
    return entries


def read_retired(path):
    names = set()
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            words = line.split()
            if words and not words[0].startswith("#"):
                names.add(words[0])
    return names


def main(argv):
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", help="the repository (default: the one of the current folder)")
    parser.add_argument("--base", required=True, metavar="TAG")
    parser.add_argument("--list", required=True, metavar="FILE", dest="list_file")
    parser.add_argument("--retired", metavar="FILE", help="default: scripts/retired-tests.txt of the root")
    parser.add_argument("golden_dir", metavar="GOLDEN_DIR", help="a path from the root")
    args = parser.parse_args(argv)

    root = args.root or git(".", "rev-parse", "--show-toplevel").decode("utf-8").rstrip("\n")
    root = os.path.abspath(root)
    golden_dir = args.golden_dir
    if os.path.isabs(golden_dir):
        golden_dir = os.path.relpath(golden_dir, root).replace(os.sep, "/")
    golden_dir = posixpath.normpath(golden_dir)
    tag = args.base

    try:
        entries = read_entries(args.list_file)
        if args.retired:
            retired = read_retired(args.retired)
        else:
            default = os.path.join(root, "scripts", "retired-tests.txt")
            retired = read_retired(default) if os.path.isfile(default) else set()
    except OSError as e:
        sys.stderr.write(f"{e}\n")
        return 2

    listing = git(root, "ls-tree", "-r", "-z", "--name-only", tag, "--", golden_dir)
    tree = [p for p in listing.decode("utf-8", "surrogateescape").split("\0") if p]
    goldens = goldens_at(tree, golden_dir)
    before = blobs_at(root, tag, sorted(goldens))

    problems = 0

    def problem(text):
        nonlocal problems
        problems += 1
        sys.stderr.write(text + "\n")

    if not goldens:
        problem(f"{golden_dir}: no golden at {tag}")

    changed, deleted = set(), set()
    for output in sorted(goldens):
        now = read_now(root, output)
        if now is None:
            deleted.add(output)
            name = goldens[output].name
            if name not in retired:
                problem(f"{output}: the golden was deleted and {name} is not a retired test")
        elif now != before[output]:
            changed.add(output)

    first, listed = {}, set()
    for number, path, reason in entries:
        where = f"{args.list_file}:{number}: {path}"
        if path in first:
            problem(f"{where}: listed twice (first at line {first[path]})")
            continue
        first[path] = number
        if path not in goldens:
            problem(f"{where}: not an expected output of a golden at {tag}")
        elif path in deleted:
            problem(f"{where}: the output was deleted, not changed")
        elif path not in changed:
            problem(f"{where}: the output did not change since {tag}")
        elif reason is None:
            problem(f"{where}: no reason")
        elif reason not in REASONS:
            problem(f"{where}: unknown reason {reason}")
        elif reason == "input-changed" and not input_changed(root, tag, path, goldens[path]):
            problem(f"{where}: input-changed, but the input is the same as at {tag}")
        else:
            listed.add(path)
    for output in sorted(changed):
        if output not in first:
            problem(f"{output}: differs from {tag} and is not listed")

    print(f"accounted: {len(changed)} changed outputs, {len(listed)} listed")
    return 0 if len(changed) == len(listed) and problems == 0 else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
