#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0

git init -q "$work/r"
mkdir -p "$work/r/docs"
printf 'one\ntwo\n' > "$work/r/docs/a.md"
printf 'TODO here\n' > "$work/r/docs/b.txt"
git -C "$work/r" add -A

cat > "$work/r/rules_t.py" <<PY
import re, sys
sys.path.insert(0, "$here")
import rulelib

def ok(r):
    r.eq("eq", "x", "x")
    r.ge1("ge1", 3)
    r.none("none", ["a", "b"], [])
    r.grep0("grep0", r"TODO", "docs/*.md")
    r.same("same", "a\nb", "a\nb")
    r.want("want", True, "yes")

def bad_eq(r): r.eq("eq", "x", "y")
def bad_ge1(r): r.ge1("ge1", 0)
def none_empty(r): r.none("none", [], [])
def none_found(r): r.none("none", ["a"], ["a:1: x"])
def grep_found(r): r.grep0("grep0", r"TODO", "docs")
def grep_no_files(r): r.grep0("grep0", r"TODO", "nothing/*")
def grep_exclude_gone(r): r.grep0("grep0", r"NOPE", "docs", exclude=("docs/gone.txt",))
def eq_zero(r): r.eq("count", 0, 0)
def same_empty(r): r.same("same", "", "")
def nothing(r): pass
def last_ok(r): r.last("last", ["printf", "x\\nn: 2 items\\n"], r"n: ([0-9]+) items")
def last_zero(r): r.last("last", ["printf", "n: 0 items\\n"], r"n: ([0-9]+) items")
def last_exit(r): r.last("last", ["sh", "-c", "echo 'n: 2 items'; exit 1"], r"n: ([0-9]+) items")
def exits_ok(r):
    r.exits0("true", ["true"])
    r.want("want", True)
def exits_bad(r): r.exits0("false", ["false"])
def exits_only(r): r.exits0("true", ["true"])
def want_of_zero(r): r.want("w", True, of=0)
def want_of(r): r.want("w", True, of=3)
def items_sum(r):
    r.none("none", ["a", "b", "c"], [])
    r.grep0("grep0", r"NOPE", "docs")

sys.exit(rulelib.main({k: v for k, v in globals().items() if callable(v) and k not in ("rulelib",)}))
PY

expect() {
  local name=$1 want_status=$2 want_last=$3 sub=$4 got st
  cases=$((cases + 1))
  set +e
  got=$(cd "$work/r" && python3 -B rules_t.py "$sub" 2>&1)
  st=$?
  set -e
  if [ "$st" -ne "$want_status" ] || [ "$(tail -n 1 <<< "$got")" != "$want_last" ]; then
    echo "FAIL $name: status $st, got '$(tr '\n' ';' <<< "$got")'" >&2
    failed=$((failed + 1))
  fi
}

expect report-lines 0 "ok: 9 items, 0 failed" ok
expect bad-eq 1 "bad_eq: 1 items, 1 failed" bad_eq
expect bad-ge1 1 "bad_ge1: 0 items, 1 failed" bad_ge1
expect none-empty 1 "none_empty: 0 items, 1 failed" none_empty
expect none-found 1 "none_found: 1 items, 1 failed" none_found
expect grep0-found 1 "grep_found: 2 items, 1 failed" grep_found
expect grep0-no-files 1 "grep_no_files: 0 items, 1 failed" grep_no_files
expect grep0-exclude-gone 1 "grep_exclude_gone: 2 items, 1 failed" grep_exclude_gone
expect eq-zero 1 "eq_zero: 0 items, 1 failed" eq_zero
expect same-empty 1 "same_empty: 1 items, 1 failed" same_empty
expect empty-input 1 "nothing: 0 items, 0 failed" nothing
expect last-ok 0 "last_ok: 2 items, 0 failed" last_ok
expect last-zero 1 "last_zero: 0 items, 1 failed" last_zero
expect last-exit 1 "last_exit: 2 items, 1 failed" last_exit
expect exits0-ok 0 "exits_ok: 1 items, 0 failed" exits_ok
expect exits0-bad 1 "exits_bad: 0 items, 1 failed" exits_bad
expect exits0-only 1 "exits_only: 0 items, 0 failed" exits_only
expect want-of-zero 1 "want_of_zero: 0 items, 1 failed" want_of_zero
expect want-of 0 "want_of: 3 items, 0 failed" want_of
expect items-sum 0 "items_sum: 5 items, 0 failed" items_sum

cases=$((cases + 1))
out=$(cd "$work/r" && python3 -B rules_t.py none_found 2>&1 || true)
if ! grep -qxF '      | a:1: x' <<< "$out"; then
  echo "FAIL details: the found line was not printed: $(tr '\n' ';' <<< "$out")" >&2
  failed=$((failed + 1))
fi
cases=$((cases + 1))
out=$(cd "$work/r" && python3 -B rules_t.py eq_zero 2>&1 || true)
if ! grep -q 'use none or grep0' <<< "$out"; then
  echo "FAIL eq-zero-message: $(tr '\n' ';' <<< "$out")" >&2
  failed=$((failed + 1))
fi
cases=$((cases + 1))
out=$(cd "$work/r" && python3 -B rules_t.py want_of_zero 2>&1 || true)
if ! grep -qxF 'FAIL  w: examined nothing' <<< "$out"; then
  echo "FAIL want-of-zero-message: $(tr '\n' ';' <<< "$out")" >&2
  failed=$((failed + 1))
fi
cases=$((cases + 1))
if (cd "$work/r" && python3 -B rules_t.py no-such >/dev/null 2>&1); then
  echo "FAIL unknown-subcommand: exit 0" >&2
  failed=$((failed + 1))
fi

echo "test-rulelib: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
