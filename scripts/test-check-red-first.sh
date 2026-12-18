#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-red-first.sh"
list=scripts/red-first-exceptions.txt
why="cannot fail first because the parser alone already gives this output"

cases=0
failed=0

new_repo() {
  local dir
  dir=$(mktemp -d)
  git -C "$dir" init -q
  git -C "$dir" config user.email test@example.invalid
  git -C "$dir" config user.name test
  git -C "$dir" commit -q --allow-empty -m base
  git -C "$dir" tag base
  printf '%s\n' "$dir"
}

commit_file() {
  mkdir -p "$(dirname "$1/$2")"
  case "$2" in
    *.test.mjs)
      cat > "$1/$2" <<JS
import { test } from "node:test";
import { existsSync, readFileSync } from "node:fs";
test("impl", () => {
  const got = existsSync("lib/impl.txt") ? readFileSync("lib/impl.txt", "utf8").trim() : "";
  if (got !== "$3") throw new Error("got " + got);
});
JS
      ;;
    *) printf '%s\n' "$3" > "$1/$2" ;;
  esac
  git -C "$1" add "$2"
  git -C "$1" commit -q -m "add $2"
}

append_line() {
  mkdir -p "$(dirname "$1/$2")"
  printf '%s\n' "$3" >> "$1/$2"
  git -C "$1" add "$2"
  git -C "$1" commit -q -m "add a line to $2"
}

sha_of() { git -C "$1" rev-parse "$2"; }

write_list() {
  local repo=$1
  shift
  mkdir -p "$repo/scripts"
  { echo "# SHA cannot fail first because REASON"; printf '%s\n' "$@"; } > "$repo/$list"
}

# expect NAME REPO WANT_LAST WANT_STATUS WANT_LINE ARGS...: WANT_LINE (or -) is a line the output must hold.
expect() {
  local name=$1 repo=$2 want_last=$3 want_status=$4 want_line=$5 out got got_status
  shift 5
  cases=$((cases + 1))
  set +e
  out=$(cd "$repo" && PATH="$repo/fake-bin:$PATH" "$checker" "$@" 2>&1)
  got_status=$?
  set -e
  got=$(tail -n 1 <<< "$out")
  if [ "$got" != "$want_last" ] || [ "$got_status" -ne "$want_status" ] ||
     { [ "$want_line" != - ] && ! grep -qxF -- "$want_line" <<< "$out"; }; then
    echo "FAIL $name: got '$got' (status $got_status), want '$want_last' (status $want_status) and '$want_line': $(tr '\n' ';' <<< "$out")" >&2
    failed=$((failed + 1))
  fi
  rm -rf "$repo"
}

fake_build() {
  mkdir -p "$1/scripts"
  printf '#!/bin/sh\nexit 0\n' > "$1/scripts/build-core.sh"
  chmod +x "$1/scripts/build-core.sh"
  git -C "$1" add scripts/build-core.sh
  git -C "$1" commit -q -m "fake build"
}

r=$(new_repo)
commit_file "$r" renderers/test/undefined-trait.test.mjs ok
commit_file "$r" lib/impl.txt ok
expect expectation-first "$r" "red-first: 2 commits, 1 with expectations, 0 excused, 0 not red, 0 stale" 0 - base..HEAD

r=$(new_repo)
commit_file "$r" lib/impl.txt ok
commit_file "$r" renderers/test/undefined-trait.test.mjs ok
expect implementation-first "$r" "red-first: 2 commits, 1 with expectations, 0 excused, 1 not red, 0 stale" 1 - base..HEAD

r=$(new_repo)
expect empty-input "$r" "red-first: 0 commits, 0 with expectations, 0 excused, 0 not red, 0 stale" 1 - HEAD..HEAD

# S22, S23: an excused commit is counted, and its test is not run.
r=$(new_repo)
commit_file "$r" lib/impl.txt ok
commit_file "$r" renderers/test/undefined-trait.test.mjs ok
commit_file "$r" renderers/test/other-trait.test.mjs no
commit_file "$r" lib/impl.txt no
write_list "$r" "$(sha_of "$r" HEAD~2) $why"
expect excused-count "$r" "red-first: 4 commits, 1 with expectations, 1 excused, 0 not red, 0 stale" 0 - base..HEAD

# S86: the range starts at the newest v* tag when it is newer than the newest green run.
r=$(new_repo)
commit_file "$r" lib/other.txt green
green=$(sha_of "$r" HEAD)
commit_file "$r" renderers/test/undefined-trait.test.mjs ok
git -C "$r" tag v0.1.0
commit_file "$r" lib/impl.txt ok
mkdir -p "$r/fake-bin"
printf '#!/bin/sh\necho %s\n' "$green" > "$r/fake-bin/gh"
chmod +x "$r/fake-bin/gh"
expect since-success-after-tag "$r" "red-first: 1 commits, 0 with expectations, 0 excused, 0 not red, 0 stale" 0 - --since-success

# S86: the range starts at the newest green run when it is newer than the newest v* tag.
r=$(new_repo)
git -C "$r" tag v0.1.0
commit_file "$r" lib/other.txt green
green=$(sha_of "$r" HEAD)
commit_file "$r" renderers/test/undefined-trait.test.mjs ok
commit_file "$r" lib/impl.txt ok
mkdir -p "$r/fake-bin"
printf '#!/bin/sh\necho %s\n' "$green" > "$r/fake-bin/gh"
chmod +x "$r/fake-bin/gh"
expect since-success-after-run "$r" "red-first: 2 commits, 1 with expectations, 0 excused, 0 not red, 0 stale" 0 - --since-success

# S86: only push runs are read; the fake gh knows a green run only when asked for push runs.
r=$(new_repo)
commit_file "$r" lib/other.txt green
green=$(sha_of "$r" HEAD)
commit_file "$r" renderers/test/undefined-trait.test.mjs ok
commit_file "$r" lib/impl.txt ok
mkdir -p "$r/fake-bin"
printf '#!/bin/sh\ncase " $* " in *" --event push "*) echo %s ;; esac\n' "$green" > "$r/fake-bin/gh"
chmod +x "$r/fake-bin/gh"
expect since-success-push-runs "$r" "red-first: 2 commits, 1 with expectations, 0 excused, 0 not red, 0 stale" 0 - --since-success

# S106: a runner that cannot run the new test (here a usage error everywhere) is not counted as red.
r=$(new_repo)
fake_build "$r"
printf '#!/bin/sh\necho "usage: run-cli-tests.sh OZEN DIR" >&2\nexit 2\n' > "$r/scripts/run-cli-tests.sh"
chmod +x "$r/scripts/run-cli-tests.sh"
git -C "$r" add scripts/run-cli-tests.sh
git -C "$r" commit -q -m "fake runner"
commit_file "$r" tests/cli/new-case.sh 'exit 1'
commit_file "$r" lib/impl.txt ok
expect cannot-run-at-commit "$r" "red-first: 4 commits, 1 with expectations, 0 excused, 0 not red, 0 stale" 1 \
  "cannot run: cli tests/cli/new-case.sh at $(git -C "$r" rev-parse --short HEAD)" base..HEAD

# S106: a new test that a later commit of the range removes is reported gone, neither run nor counted.
r=$(new_repo)
commit_file "$r" renderers/test/undefined-trait.test.mjs ok
commit_file "$r" lib/impl.txt ok
git -C "$r" rm -q renderers/test/undefined-trait.test.mjs
git -C "$r" commit -q -m "remove the test"
expect removed-later-in-range "$r" "red-first: 3 commits, 1 with expectations, 0 excused, 0 not red, 0 stale" 0 \
  "gone: rtest renderers/test/undefined-trait.test.mjs at $(git -C "$r" rev-parse --short HEAD)" base..HEAD

# A rename adds no expectation: the test was already red at the commit that added it.
r=$(new_repo)
commit_file "$r" renderers/test/undefined-trait.test.mjs ok
commit_file "$r" lib/impl.txt ok
git -C "$r" mv renderers/test/undefined-trait.test.mjs renderers/test/renamed-trait.test.mjs
git -C "$r" commit -q -m "rename the test"
expect renamed-later-in-range "$r" "red-first: 3 commits, 1 with expectations, 0 excused, 0 not red, 0 stale" 0 \
  "gone: rtest renderers/test/undefined-trait.test.mjs at $(git -C "$r" rev-parse --short HEAD)" base..HEAD

# S107: the kind sample runs tests/samples/check.py on a folder that holds the new sample alone.
r=$(new_repo)
fake_build "$r"
mkdir -p "$r/tests/samples"
cat > "$r/tests/samples/check.py" <<'PY'
import argparse
import os
import sys

parser = argparse.ArgumentParser()
parser.add_argument("--ozen", required=True)
parser.add_argument("dir")
args = parser.parse_args()
names = sorted(n for n in os.listdir(args.dir) if os.path.isfile(os.path.join(args.dir, n, "expect.yaml")))
bad = [n for n in names if open(os.path.join(args.dir, n, "expect.yaml")).read().strip() != "ok"
       or not os.path.exists("lib/impl.txt")]
print(f"samples: {len(names)} samples, {len(names)} expectations, {len(bad)} failed")
sys.exit(0 if names and not bad else 1)
PY
git -C "$r" add tests/samples/check.py
git -C "$r" commit -q -m "fake sample check"
commit_file "$r" samples/old/expect.yaml broken
git -C "$r" tag start
commit_file "$r" samples/new/expect.yaml ok
commit_file "$r" lib/impl.txt ok
expect sample-alone "$r" "red-first: 2 commits, 1 with expectations, 0 excused, 0 not red, 0 stale" 0 - start..HEAD

# S61: a line of the case table is a test of its own, run through the driver with a table of that line alone. The
# fake driver passes a table whose every case line has the ARGS of lib/impl.txt.
table=tests/cli/flag-cases.tsv
fake_matrix() {
  fake_build "$1"
  mkdir -p "$1/tests/cli"
  cat > "$1/tests/cli/flag-matrix.sh" <<'SH'
#!/usr/bin/env bash
table=${2:-$(dirname "$0")/flag-cases.tsv}
want=$(cat lib/impl.txt 2>/dev/null)
while IFS=$'\t' read -r _ _ args _; do
  case "$args" in n/a*) continue ;; esac
  [ "$args" = "$want" ] || exit 1
done < "$table"
SH
  git -C "$1" add tests/cli/flag-matrix.sh
  git -C "$1" commit -q -m "fake matrix"
}
line_ok=$'--x\tunknown\tok\t2\tcli: x'
shown_ok="$table:--x unknown ok 2 cli: x"

r=$(new_repo)
fake_matrix "$r"
git -C "$r" tag start
commit_file "$r" lib/impl.txt ok
append_line "$r" "$table" "$line_ok"
expect table-line-green "$r" "red-first: 2 commits, 1 with expectations, 0 excused, 1 not red, 0 stale" 1 \
  "not red: $(git -C "$r" log -1 --format=%h) add a line to $table: $shown_ok" start..HEAD

# S61: only the lines the commit adds run; an older line the implementation does not pass is not run with them.
r=$(new_repo)
fake_matrix "$r"
append_line "$r" "$table" $'--old\tunknown\told\t2\tcli: old'
git -C "$r" tag start
append_line "$r" "$table" "$line_ok"
commit_file "$r" lib/impl.txt ok
expect table-line-alone "$r" "red-first: 2 commits, 1 with expectations, 0 excused, 0 not red, 0 stale" 0 - start..HEAD

# S61: an n/a line is not a case and is not run.
r=$(new_repo)
fake_matrix "$r"
git -C "$r" tag start
commit_file "$r" lib/impl.txt ok
append_line "$r" "$table" $'--x\tunread\tn/a: a switch has no value'
expect table-na-line "$r" "red-first: 2 commits, 0 with expectations, 0 excused, 0 not red, 0 stale" 0 - start..HEAD

# S61: lines moved within the table are not new.
r=$(new_repo)
fake_matrix "$r"
commit_file "$r" lib/impl.txt ok
append_line "$r" "$table" "$line_ok"
append_line "$r" "$table" $'--y\tunknown\tok\t2\tcli: y'
git -C "$r" tag start
printf '%s\n' $'--y\tunknown\tok\t2\tcli: y' "$line_ok" > "$r/$table"
git -C "$r" commit -q -am "move the lines"
expect table-line-moved "$r" "red-first: 1 commits, 0 with expectations, 0 excused, 0 not red, 0 stale" 0 - start..HEAD

# S61: a new line that a later commit of the range removes is gone, neither run nor counted.
r=$(new_repo)
fake_matrix "$r"
git -C "$r" tag start
append_line "$r" "$table" "$line_ok"
commit_file "$r" lib/impl.txt ok
: > "$r/$table"
git -C "$r" commit -q -am "remove the line"
expect table-line-gone "$r" "red-first: 3 commits, 1 with expectations, 0 excused, 0 not red, 0 stale" 0 \
  "gone: table $shown_ok at $(git -C "$r" rev-parse --short HEAD)" start..HEAD

# S21: a line whose commit is an ancestor of the newest v* tag is stale.
r=$(new_repo)
commit_file "$r" renderers/test/undefined-trait.test.mjs ok
old=$(sha_of "$r" HEAD)
commit_file "$r" lib/impl.txt ok
git -C "$r" tag v0.1.0
commit_file "$r" lib/other.txt later
write_list "$r" "$old $why"
expect stale-red-first-exceptions "$r" "red-first-exceptions: 1 files, 1 lines, 0 refused, 1 stale" 1 \
  "stale: $list:2: $old is an ancestor of v0.1.0" --lint

# S21: of two tags, the newest by version (v0.10.0 after v0.9.0) is the one read.
r=$(new_repo)
git -C "$r" tag v0.9.0
commit_file "$r" renderers/test/undefined-trait.test.mjs ok
old=$(sha_of "$r" HEAD)
commit_file "$r" lib/impl.txt ok
git -C "$r" tag v0.10.0
commit_file "$r" lib/other.txt later
write_list "$r" "$old $why"
expect stale-red-first-exceptions-newest-tag "$r" "red-first-exceptions: 1 files, 1 lines, 0 refused, 1 stale" 1 \
  "stale: $list:2: $old is an ancestor of v0.10.0" --lint

# S21: a tag at HEAD itself (the release commit, while its CI runs) makes no line stale.
r=$(new_repo)
commit_file "$r" renderers/test/undefined-trait.test.mjs ok
old=$(sha_of "$r" HEAD)
commit_file "$r" lib/impl.txt ok
git -C "$r" tag v0.1.0
write_list "$r" "$old $why"
expect stale-red-first-exceptions-tag-at-head "$r" "red-first-exceptions: 1 files, 1 lines, 0 refused, 0 stale" 0 - --lint

# S85: a line whose commit adds no expectation is stale.
r=$(new_repo)
commit_file "$r" lib/impl.txt ok
write_list "$r" "$(sha_of "$r" HEAD) $why"
expect stale-no-expectation "$r" "red-first-exceptions: 1 files, 1 lines, 0 refused, 1 stale" 1 \
  "stale: $list:2: $(sha_of "$r" HEAD) adds no expectation" --lint

# S19: the form of a line.
want_form="$list:2: want SHA cannot fail first because REASON (40 hexadecimal digits, 6 words or more)"
r=$(new_repo)
commit_file "$r" renderers/test/undefined-trait.test.mjs ok
write_list "$r" "$(sha_of "$r" HEAD) golden"
expect lint-form-kind-word "$r" "red-first-exceptions: 1 files, 1 lines, 1 refused, 0 stale" 1 "$want_form" --lint

r=$(new_repo)
commit_file "$r" renderers/test/undefined-trait.test.mjs ok
write_list "$r" "$(git -C "$r" rev-parse --short=12 HEAD) $why"
expect lint-short-sha "$r" "red-first-exceptions: 1 files, 1 lines, 1 refused, 0 stale" 1 "$want_form" --lint

r=$(new_repo)
commit_file "$r" renderers/test/undefined-trait.test.mjs ok
write_list "$r" "$(sha_of "$r" HEAD) cannot fail first because one two three four five"
expect lint-five-words "$r" "red-first-exceptions: 1 files, 1 lines, 1 refused, 0 stale" 1 "$want_form" --lint

r=$(new_repo)
commit_file "$r" renderers/test/undefined-trait.test.mjs ok
write_list "$r" "$(sha_of "$r" HEAD) cannot fail first because one two three four five six"
expect lint-six-words "$r" "red-first-exceptions: 1 files, 1 lines, 0 refused, 0 stale" 0 - --lint

# S20: the SHA resolves, is in HEAD's history, and is written once.
r=$(new_repo)
write_list "$r" "0123456789abcdef0123456789abcdef01234567 $why"
expect lint-unknown-sha "$r" "red-first-exceptions: 1 files, 1 lines, 1 refused, 0 stale" 1 \
  "$list:2: no commit 0123456789abcdef0123456789abcdef01234567" --lint

r=$(new_repo)
git -C "$r" checkout -q -b side
commit_file "$r" renderers/test/undefined-trait.test.mjs ok
side=$(sha_of "$r" HEAD)
git -C "$r" checkout -q -
write_list "$r" "$side $why"
expect lint-not-in-history "$r" "red-first-exceptions: 1 files, 1 lines, 1 refused, 0 stale" 1 \
  "$list:2: not in HEAD's history: $side" --lint

r=$(new_repo)
commit_file "$r" renderers/test/undefined-trait.test.mjs ok
write_list "$r" "$(sha_of "$r" HEAD) $why" "$(sha_of "$r" HEAD) $why"
expect lint-twice "$r" "red-first-exceptions: 1 files, 2 lines, 1 refused, 0 stale" 1 \
  "$list:3: $(sha_of "$r" HEAD) written twice (line 2)" --lint

r=$(new_repo)
commit_file "$r" renderers/test/undefined-trait.test.mjs ok
git -C "$r" tag v0.1.0
commit_file "$r" renderers/test/other-trait.test.mjs ok
commit_file "$r" tests/cli/new-case.sh 'exit 0'
write_list "$r" "$(sha_of "$r" HEAD~1) $why" "" "$(sha_of "$r" HEAD) $why"
expect lint-ok "$r" "red-first-exceptions: 1 files, 2 lines, 0 refused, 0 stale" 0 - --lint

r=$(new_repo)
write_list "$r"
expect lint-empty-list "$r" "red-first-exceptions: 1 files, 0 lines, 0 refused, 0 stale" 0 - --lint

echo "test-check-red-first: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
