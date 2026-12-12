# SPDX-License-Identifier: MIT OR Apache-2.0
import fnmatch
import os
import re
import subprocess
import sys


class Report:
    def __init__(self, name):
        self.name = name
        self.checks = 0
        self.fails = 0

    def _ok(self, text):
        self.checks += 1
        print("ok    " + text)

    def _fail(self, text):
        self.checks += 1
        self.fails += 1
        print("FAIL  " + text)

    def want(self, label, cond, detail=""):
        if cond:
            self._ok("%s%s" % (label, ": " + str(detail) if detail != "" else ""))
        else:
            self._fail("%s%s" % (label, ": " + str(detail) if detail != "" else ""))
        return bool(cond)

    def eq(self, label, want, got):
        if want == 0 or want == "0":
            raise ValueError("%s: eq with a wanted 0; use none or grep0, which fail when nothing was examined" % label)
        if str(got) == str(want):
            self._ok("%s: %s" % (label, got))
            return True
        self._fail("%s: got '%s', want '%s'" % (label, got, want))
        return False

    def same(self, label, want, got):
        """Two texts that must be equal; neither may be empty."""
        if want == "" or got == "":
            self._fail("%s: nothing to compare (want '%s', got '%s')" % (label, want, got))
            return False
        if want == got:
            self._ok("%s: %s" % (label, got.split("\n")[0]))
            return True
        self._fail("%s: got '%s', want '%s'" % (label, got, want))
        return False

    def ge1(self, label, n):
        try:
            ok = int(n) >= 1
        except (TypeError, ValueError):
            ok = False
        if ok:
            self._ok("%s: %s" % (label, n))
        else:
            self._fail("%s: got '%s', want >= 1" % (label, n))
        return ok

    def none(self, label, examined, found):
        examined = examined if isinstance(examined, int) else len(examined)
        found = list(found)
        if examined < 1:
            self._fail("%s: examined nothing" % label)
            return False
        if not found:
            self._ok("%s: 0 of %d" % (label, examined))
            return True
        self._fail("%s: %d of %d" % (label, len(found), examined))
        for f in found[:40]:
            print("      | %s" % f)
        if len(found) > 40:
            print("      | ... %d more" % (len(found) - 40))
        return False

    def grep0(self, label, pattern, pathspec, flags=0, exclude=()):
        """No line of the tracked files of pathspec matches pattern; fails when pathspec matches no tracked file."""
        files = [f for f in tracked(pathspec) if not any(fnmatch.fnmatch(f, x) for x in exclude)]
        found = []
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

    def finish(self):
        print("%s: %d checks, %d failed" % (self.name, self.checks, self.fails))
        return 0 if self.fails == 0 and self.checks > 0 else 1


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
    text = read(path)
    return [] if text is None else text.split("\n")


def run(args, **kw):
    """Output (stdout and stderr) and exit status of a command run without a shell."""
    p = subprocess.run(args, capture_output=True, text=True, **kw)
    return p.stdout + p.stderr, p.returncode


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
