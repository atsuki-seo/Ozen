# SPDX-License-Identifier: MIT OR Apache-2.0
import fnmatch
import os
import re
import subprocess
import sys


class Report:
    def __init__(self, name):
        self.name = name
        self.items = 0
        self.fails = 0

    def _ok(self, text, items):
        self.items += items
        print("ok    " + text)

    def _fail(self, text, items=0):
        self.items += items
        self.fails += 1
        print("FAIL  " + text)

    def want(self, label, cond, detail="", of=1):
        """cond holds over the of items it examined; a condition that is true on an empty collection gives of."""
        if of < 1:
            self._fail("%s: examined nothing" % label)
            return False
        text = "%s%s" % (label, ": " + str(detail) if detail != "" else "")
        if cond:
            self._ok(text, of)
        else:
            self._fail(text, of)
        return bool(cond)

    def eq(self, label, want, got):
        if want == 0 or want == "0":
            raise ValueError("%s: eq with a wanted 0; use none or grep0, which fail when nothing was examined" % label)
        if str(got) == str(want):
            self._ok("%s: %s" % (label, got), 1)
            return True
        self._fail("%s: got '%s', want '%s'" % (label, got, want), 1)
        return False

    def same(self, label, want, got):
        """Two texts that must be equal; neither may be empty."""
        if want == "" or got == "":
            self._fail("%s: nothing to compare (want '%s', got '%s')" % (label, want, got), 1)
            return False
        if want == got:
            self._ok("%s: %s" % (label, got.split("\n")[0]), 1)
            return True
        self._fail("%s: got '%s', want '%s'" % (label, got, want), 1)
        return False

    def ge1(self, label, n):
        try:
            n_int = int(n)
        except (TypeError, ValueError):
            n_int = 0
        if n_int >= 1:
            self._ok("%s: %s" % (label, n), n_int)
            return True
        self._fail("%s: got '%s', want >= 1" % (label, n))
        return False

    def none(self, label, examined, found):
        examined = examined if isinstance(examined, int) else len(examined)
        found = list(found)
        if examined < 1:
            self._fail("%s: examined nothing" % label)
            return False
        if not found:
            self._ok("%s: 0 of %d" % (label, examined), examined)
            return True
        self._fail("%s: %d of %d" % (label, len(found), examined), examined)
        for f in found[:40]:
            print("      | %s" % f)
        if len(found) > 40:
            print("      | ... %d more" % (len(found) - 40))
        return False

    def grep0(self, label, pattern, pathspec, flags=0, exclude=()):
        """No line of the tracked files of pathspec matches pattern; fails when pathspec matches no tracked file."""
        all_files = tracked(pathspec)
        files = [f for f in all_files if not any(fnmatch.fnmatch(f, x) for x in exclude)]
        found = ["exclude %s matches no file" % x for x in exclude if not any(fnmatch.fnmatch(f, x) for f in all_files)]
        rx = re.compile(pattern, flags)
        for f in files:
            try:
                with open(f, encoding="utf-8", errors="replace") as fh:
                    for i, line in enumerate(fh, 1):
                        if rx.search(line):
                            found.append("%s:%d:%s" % (f, i, line.rstrip("\n")))
            except (IsADirectoryError, FileNotFoundError):
                continue
        return self.none(label, files, found)

    def last(self, label, args, pattern, pick="-", **kw):
        """A command run without a shell passes when it exits 0 and its last non-empty line fully matches pattern,
        whose one group is a count of at least 1; the count is the items. Returns the output."""
        out, status = run(args, **kw)
        nonempty = [l for l in out.split("\n") if l.strip()]
        last = last_line(out)
        m = re.fullmatch(pattern, last)
        n = m.group(1) if m and m.re.groups >= 1 else None
        items = int(n) if n is not None and n.isdigit() else 0
        if status == 0 and items >= 1:
            self._ok("%s: %s" % (label, last), items)
        else:
            self._fail("%s: got '%s', want /%s/%s" % (label, last, pattern, "" if status == 0 else " (exit %d)" % status),
                       items)
            picked = [l for l in nonempty if pick != "-" and re.search(pick, l)] or nonempty
            for l in picked[:40]:
                print("      | " + l)
        return out

    def exits0(self, label, args, **kw):
        """A command exits 0; it examines no item, so a subcommand also needs a primitive that counts."""
        out, status = run(args, **kw)
        if status == 0:
            self._ok(label, 0)
        else:
            self._fail("%s: exit %d" % (label, status))
            for l in [l for l in out.split("\n") if l.strip()][:40]:
                print("      | " + l)
        return status == 0

    def finish(self):
        print("%s: %d items, %d failed" % (self.name, self.items, self.fails))
        return 0 if self.fails == 0 and self.items > 0 else 1


def tracked(*pathspec):
    specs = []
    for p in pathspec:
        specs.extend(p if isinstance(p, (list, tuple)) else [p])
    out = subprocess.run(["git", "ls-files", "-z", "--"] + specs, capture_output=True, text=True)
    return [f for f in out.stdout.split("\0") if f and os.path.isfile(f)]


def read(path, default=None):
    try:
        with open(path, encoding="utf-8") as fh:
            return fh.read()
    except OSError:
        return default


def lines(path):
    """The lines of a file, without the empty one that a final newline leaves; none when it is missing."""
    text = read(path)
    return [] if text is None else text.splitlines()


def core_configs(path="scripts/core-configs.txt"):
    """The (NAME, CC, STD) of each configuration of the list; stops the program on a line of another form or on none."""
    rows = []
    for i, l in enumerate(lines(path), 1):
        if not l.strip() or l.startswith("#"):
            continue
        f = l.split("\t")
        if len(f) != 3 or not all(f):
            sys.exit("%s:%d: want NAME<TAB>CC<TAB>STD" % (path, i))
        rows.append(tuple(f))
    if not rows:
        sys.exit("%s: no configuration" % path)
    return rows


def matching(path, pattern, flags=0):
    rx = re.compile(pattern, flags)
    return [l for l in lines(path) if rx.search(l)]


def count_lines(path, pattern, flags=0):
    return len(matching(path, pattern, flags))


def last_line(out):
    nonempty = [l for l in out.split("\n") if l.strip()]
    return nonempty[-1] if nonempty else ""


def run(args, **kw):
    """Output (stdout and stderr) and exit status of a command run without a shell; a missing command is 127."""
    kw.setdefault("stdin", subprocess.DEVNULL)
    try:
        p = subprocess.run(args, capture_output=True, text=True, errors="replace", **kw)
    except OSError as e:
        return str(e), 127
    return p.stdout + p.stderr, p.returncode


def stdout(args, **kw):
    """Standard output, exit status and standard error of a command run without a shell; a missing command is 127."""
    kw.setdefault("stdin", subprocess.DEVNULL)
    try:
        p = subprocess.run(args, capture_output=True, text=True, errors="replace", **kw)
    except OSError as e:
        return "", 127, str(e)
    return p.stdout, p.returncode, p.stderr


def count(pattern, text, flags=re.M):
    return len(re.findall(pattern, text, flags))


def main(commands, argv=None):
    """Runs the subcommand named by the first argument; each takes a Report and the rest of the arguments."""
    argv = sys.argv[1:] if argv is None else argv
    if not argv or argv[0] not in commands:
        print("usage: %s %s [ARG...]" % (os.path.basename(sys.argv[0]), "|".join(sorted(commands))), file=sys.stderr)
        return 2
    report = Report(argv[0])
    try:
        commands[argv[0]](report, *argv[1:])
    except Exception as e:  # a checker that crashes still ends with its summary line, which then fails
        report._fail("%s: %s: %s" % (argv[0], type(e).__name__, e))
    return report.finish()
