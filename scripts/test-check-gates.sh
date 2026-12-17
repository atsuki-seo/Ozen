#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-gates.py"
T=$'\t'

cases=0
failed=0

row() { local IFS=$T; printf '%s\n' "$*"; }
ONE_ROW=$(row G-AA-ONE lint all - scripts/one.sh '^one: ([1-9][0-9]*) files, [0-9]+ skipped$' -)
TWO_ROW=$(row G-AA-TWO lint2,linux all node 'node x.mjs' '^two: ([1-9][0-9]*) ok$' -)
BUILD_ROW=$(row G-CORE-BUILD linux all - scripts/build.sh '^build: ([1-9][0-9]*) ok$' -)
PLAN_ROW=$(row G-PP-PLAN plan:plans/p.md all - scripts/one.sh '^one: ([1-9][0-9]*) files, [0-9]+ skipped$' -)

new_repo() {
  local dir
  dir=$(mktemp -d)
  git -C "$dir" init -q
  mkdir -p "$dir/scripts" "$dir/ci" "$dir/plans" "$dir/.github/workflows"
  cp "$here/goals.py" "$dir/scripts/"
  printf '%s\n' "$BUILD_ROW" "$ONE_ROW" "$TWO_ROW" "$PLAN_ROW" > "$dir/ci/goals.tsv"
  printf '#!/bin/sh\necho "one: 1 files, 0 skipped"\n' > "$dir/scripts/one.sh"
  printf '#!/bin/sh\necho "build: 1 ok"\n' > "$dir/scripts/build.sh"
  printf '#!/bin/sh\necho "one: 1 cases, 0 failed"\n' > "$dir/scripts/test-one.sh"
  printf '#!/bin/sh\necho "two: 1 cases, 0 failed"\n' > "$dir/scripts/test-two.sh"
  printf 'scripts/one.sh scripts/test-one.sh\nscripts/two.sh @fuzz scripts/test-two.sh\n' > "$dir/scripts/selftests.txt"
  printf 'linux ci.yml push\nfuzz ci.yml schedule\nagents agents.yml push\npublish release.yml tag\n' > "$dir/ci/jobs.txt"
  printf 'scripts/goals.py\tif g.startswith("plan:plans/") and g.endswith(".md"):\tthe form of a plan gate\n' > "$dir/scripts/plan-deps-exceptions.txt"
  printf '# A plan\nx\n' > "$dir/plans/p.md"
  printf '# An old plan\nx\n' > "$dir/plans/q.md"
  mkdir -p "$dir/.rulesync/rules"
  cat > "$dir/.rulesync/rules/overview.md" <<'EOF'
# Notes

## Plans

- `plans/q.md`: an old plan; goals `G-QQ-*`, from the tag `q-start`.
- `plans/p.md`: a plan; goals `G-PP-*`. In progress.
EOF
  cat > "$dir/.github/workflows/ci.yml" <<'EOF'
name: ci
on:
  push:
    branches: [main]
    tags: ['v*']
  workflow_dispatch:
  schedule:
    - cron: '17 3 * * 1'
permissions:
  contents: read
  actions: read
defaults:
  run:
    shell: bash
jobs:
  linux:
    runs-on: ubuntu-24.04
    steps:
      - uses: actions/checkout@v4
      - name: Run the goals of this job
        if: ${{ !cancelled() }}
        run: bash scripts/goals.sh --job linux
      - uses: actions/upload-artifact@v4
        if: always()
        with:
          name: goals-linux
          path: out/goals
      - name: Check that the working tree is clean
        if: ${{ always() }}
        run: bash scripts/check-clean-tree.sh
  fuzz:
    if: github.event_name == 'schedule' || github.event_name == 'workflow_dispatch' || startsWith(github.ref, 'refs/tags/v')
    runs-on: ubuntu-24.04
    steps:
      - uses: actions/checkout@v4
      - name: Run the self-tests of this job
        run: bash scripts/check-selftests.sh --job fuzz
      - name: Check that the working tree is clean
        if: ${{ always() }}
        run: bash scripts/check-clean-tree.sh
EOF
  cat > "$dir/.github/workflows/agents.yml" <<'EOF'
name: agents
on:
  push:
    branches: [main]
permissions:
  contents: read
  actions: read
defaults:
  run:
    shell: bash
jobs:
  agents:
    runs-on: ubuntu-24.04
    steps:
      - uses: actions/checkout@v4
      - name: Run the lint goals
        run: bash scripts/goals.sh --lint
      - name: Check that the working tree is clean
        if: ${{ always() }}
        run: bash scripts/check-clean-tree.sh
EOF
  cat > "$dir/.github/workflows/release.yml" <<'EOF'
name: release
on:
  push:
    tags: ['v*']
defaults:
  run:
    shell: bash
jobs:
  publish:
    runs-on: ubuntu-24.04
    steps:
      - uses: actions/checkout@v4
EOF
  git -C "$dir" add -A
  git -C "$dir" -c user.name=t -c user.email=someone@example.invalid -c core.hooksPath=/dev/null commit -q -m fixture
  printf '%s\n' "$dir"
}

track() { git -C "$1" add -A; }

# Replaces the first line of FILE that equals OLD with NEW (NEW may be empty to delete the line).
swap_line() {
  local file=$1 old=$2 new=$3
  python3 - "$file" "$old" "$new" <<'EOF'
import sys
path, old, new = sys.argv[1:]
lines = open(path).read().split("\n")
i = lines.index(old)
if new == "":
    del lines[i]
else:
    lines[i:i + 1] = new.split("\n")
open(path, "w").write("\n".join(lines))
EOF
}

expect() {
  local name=$1 repo=$2 sub=$3 want_status=$4 want_line=$5 out got_status
  cases=$((cases + 1))
  track "$repo"
  set +e
  out=$(python3 -B "$checker" --root "$repo" "$sub" 2>&1)
  got_status=$?
  set -e
  if [ "$got_status" -ne "$want_status" ] || ! grep -qE -- "$want_line" <<< "$out"; then
    echo "FAIL $name: status $got_status (want $want_status), want a line /$want_line/ in:" >&2
    sed 's/^/  /' <<< "$out" >&2
    failed=$((failed + 1))
  fi
  rm -rf "$repo"
}

# The fixture itself passes every subcommand.
r=$(new_repo)
expect baseline-lists "$r" lists 0 '^lists: [1-9][0-9]* goals, 0 findings$'
r=$(new_repo)
expect baseline-plans "$r" plans 0 '^plans: [1-9][0-9]* files, 1 excused, 0 findings$'
r=$(new_repo)
expect baseline-workflows "$r" workflows 0 '^workflows: [1-9][0-9]* jobs, 0 excused, 0 findings$'

# lists: the gates of the table
r=$(new_repo); swap_line "$r/ci/goals.tsv" "$ONE_ROW" "$(row G-AA-ONE lint all node scripts/one.sh '^one: ([1-9][0-9]*) files, [0-9]+ skipped$' -)"
expect lint-needs-tool "$r" lists 1 '^G-AA-ONE: gate lint, but it needs node; a goal that needs a tool is lint2$'
r=$(new_repo); swap_line "$r/ci/goals.tsv" "$TWO_ROW" "$(row G-AA-TWO lint2,linux all - 'node x.mjs' '^two: ([1-9][0-9]*) ok$' -)"
expect lint2-no-tool "$r" lists 1 '^G-AA-TWO: gate lint2, but it needs no tool; it is lint$'
r=$(new_repo); swap_line "$r/ci/goals.tsv" "$TWO_ROW" "$(row G-AA-TWO lint2,fuzz all node 'node x.mjs' '^two: ([1-9][0-9]*) ok$' -)"
expect lint2-not-in-push "$r" lists 1 '^G-AA-TWO: gate lint2, but no push-class job runs it$'
r=$(new_repo); swap_line "$r/ci/goals.tsv" "$ONE_ROW" "$(row G-AA-ONE wasm all - scripts/one.sh '^one: ([1-9][0-9]*) files, [0-9]+ skipped$' -)"
expect job-not-in-jobs "$r" lists 1 "^ci/goals.tsv:2: G-AA-ONE: unknown gate 'wasm'$"
r=$(new_repo); printf '%s\n' "$TWO_ROW" "$BUILD_ROW" "$ONE_ROW" "$PLAN_ROW" > "$r/ci/goals.tsv"
expect build-not-first "$r" lists 1 '^G-CORE-BUILD: not the first goal of job linux'

# lists: plans in progress
r=$(new_repo); swap_line "$r/ci/goals.tsv" "$PLAN_ROW" "$(row G-PP-PLAN plan:plans/missing.md all - scripts/one.sh '^one: ([1-9][0-9]*) files, [0-9]+ skipped$' -)"
expect plan-file-missing "$r" lists 1 '^G-PP-PLAN: plan file plans/missing.md is not a tracked file$'
r=$(new_repo); swap_line "$r/ci/goals.tsv" "$PLAN_ROW" "$(row G-PP-PLAN plan:plans/q.md all - scripts/one.sh '^one: ([1-9][0-9]*) files, [0-9]+ skipped$' -)"
expect plan-not-in-progress "$r" lists 1 '^G-PP-PLAN: plan plans/q.md is not in progress in '
r=$(new_repo); sed -i 's/goals `G-PP-\*`/goals `G-ZZ-*`/' "$r/.rulesync/rules/overview.md"
expect plan-wrong-prefix "$r" lists 1 '^G-PP-PLAN: does not start with G-ZZ-, the prefix of plans/p.md$'
r=$(new_repo); sed -i 's/goals `G-PP-\*`/goals/' "$r/.rulesync/rules/overview.md"
expect plan-no-prefix "$r" lists 1 '^plans/p.md: in progress, names 0 goal prefixes, want 1$'
r=$(new_repo); sed -i 's/goals `G-PP-\*`/goals `G-CORE-*`/' "$r/.rulesync/rules/overview.md"
expect standing-prefix "$r" lists 1 '^plans/p.md: the prefix G-CORE-\* is the prefix of the standing goal G-CORE-BUILD$'

# lists: the jobs and their workflows

r=$(new_repo); printf 'lint ci.yml push\n' >> "$r/ci/jobs.txt"
expect job-not-in-workflow "$r" lists 1 '^ci/jobs.txt:5: job lint is not a job of ci.yml'

r=$(new_repo); swap_line "$r/.github/workflows/ci.yml" '        run: bash scripts/goals.sh --job linux' '        run: bash scripts/goals.sh --lint'
expect no-job-step "$r" lists 1 '^linux: no step runs scripts/goals.sh --job linux'

r=$(new_repo); swap_line "$r/.github/workflows/ci.yml" '          name: goals-linux' '          name: goals'
expect no-artifact "$r" lists 1 '^linux: no artifact goals-linux'

# A goal of the gate job, whose steps run only its self-tests.
r=$(new_repo); printf 'gate ci.yml push\n' >> "$r/ci/jobs.txt"
row G-CORE-SPEED gate all gcc 'python3 -B scripts/rules_core.py speed' '^speed: ([1-9][0-9]*) items, 0 failed$' '^FAIL ' >> "$r/ci/goals.tsv"
cat >> "$r/.github/workflows/ci.yml" <<'EOF'
  gate:
    runs-on: ubuntu-24.04
    steps:
      - uses: actions/checkout@v4
      - name: Run the self-tests of this job
        run: bash scripts/check-selftests.sh --job gate
      - name: Check that the working tree is clean
        if: ${{ always() }}
        run: bash scripts/check-clean-tree.sh
EOF
expect gate-job-without-goals "$r" lists 1 '^gate: no step runs scripts/goals.sh --job gate$'

r=$(new_repo)
swap_line "$r/.github/workflows/ci.yml" '    runs-on: ubuntu-24.04' "    if: github.event_name == 'schedule' || github.event_name == 'workflow_dispatch' || startsWith(github.ref, 'refs/tags/v')
    runs-on: ubuntu-24.04"
expect push-job-schedule-if "$r" lists 1 '^linux: class push'

r=$(new_repo)
cat >> "$r/.github/workflows/agents.yml" <<'EOF'
  rules:
    runs-on: ubuntu-24.04
    steps:
      - name: Check that the working tree is clean
        if: ${{ always() }}
        run: bash scripts/check-clean-tree.sh
EOF
expect agents-job-unlisted "$r" lists 1 '^agents.yml: job rules is not in ci/jobs.txt'

# plans: no gate reads a plan or a plan's tag
r=$(new_repo); printf '#!/bin/sh\ngrep -c ok plans/p.md\n' > "$r/scripts/build.sh"
expect plan-path-in-script "$r" plans 1 '^scripts/build.sh: plans/$'
r=$(new_repo); printf '#!/bin/sh\ngit rev-list fb-start..HEAD | wc -l\n' > "$r/scripts/one.sh"
expect tag-range-in-script "$r" plans 1 '^scripts/one.sh: fb-start$'
r=$(new_repo); swap_line "$r/ci/goals.tsv" "$ONE_ROW" "$(row G-AA-ONE lint all - 'grep -c x plans/p.md' '^([1-9][0-9]*)$' -)"
expect plan-path-in-table "$r" plans 1 '^ci/goals.tsv: plans/$'
r=$(new_repo); mkdir -p "$r/tools/x"; printf 'import sys\nPLAN = "plans/p.md"\n' > "$r/tools/x/lists.py"
printf '#!/bin/sh\npython3 -m tools.x.lists\n' > "$r/scripts/build.sh"
expect plan-path-in-named-tool "$r" plans 1 '^tools/x/lists.py: plans/$'
r=$(new_repo); printf '#!/bin/sh\ngrep -cF "| plans/ |" README.md\n' > "$r/scripts/one.sh"
printf 'scripts/one.sh\t"| plans/ |"\ttext\n' >> "$r/scripts/plan-deps-exceptions.txt"
expect text-exception "$r" plans 0 '^plans: [0-9]+ files, 2 excused, 0 findings$'
r=$(new_repo); printf 'scripts/one.sh\t"| plans/ |"\ttext\n' >> "$r/scripts/plan-deps-exceptions.txt"
expect stale-exception "$r" plans 1 '^scripts/plan-deps-exceptions.txt:2: matches no line'
tagged_repo() {
  local r
  r=$(new_repo)
  git -C "$r" tag "$1"
  printf '#!/bin/sh\n%s\n' "$2" > "$r/scripts/one.sh"
  printf '%s\n' "$r"
}
r=$(tagged_repo baseline 'git rev-list baseline..HEAD | wc -l')
expect tag-any-name "$r" plans 1 '^scripts/one.sh: baseline$'
r=$(tagged_repo v1.0.0 'git show v1.0.0:VERSION')
expect tag-v-ok "$r" plans 0 '^plans: [0-9]+ files, 1 excused, 0 findings$'
r=$(tagged_repo baseline 'git show baseline:VERSION')
printf 'scripts/one.sh\tbaseline:VERSION\tthe case of an exception\n' >> "$r/scripts/plan-deps-exceptions.txt"
expect tag-exception-used "$r" plans 0 '^plans: [0-9]+ files, 2 excused, 0 findings$'
# A line whose text is in its file, but on no line that would be a finding without it, is stale.
r=$(new_repo); printf 'scripts/one.sh\techo "one\tthe summary of the fixture checker\n' >> "$r/scripts/plan-deps-exceptions.txt"
expect stale-plan-deps-exceptions "$r" plans 1 '^stale: scripts/plan-deps-exceptions.txt:2: no line of scripts/one.sh that holds the text names a plan or a tag$'
r=$(new_repo); printf 'See plans/p.md.\n' > "$r/README.md"
printf 'README.md\tplans/p.md\ta file that no gate reads\n' >> "$r/scripts/plan-deps-exceptions.txt"
expect stale-plan-deps-exceptions-unread "$r" plans 1 '^stale: scripts/plan-deps-exceptions.txt:2: no line of README.md that holds the text names a plan or a tag$'

# workflows (S1566, S1574, S1608, S1609)

r=$(new_repo)
python3 - "$r/.github/workflows/agents.yml" <<'EOF'
import sys
p = sys.argv[1]
t = open(p).read().replace("      - name: Check that the working tree is clean\n        if: ${{ always() }}\n        run: bash scripts/check-clean-tree.sh\n", "")
open(p, "w").write(t)
EOF
expect clean-tree-missing "$r" workflows 1 '^agents: 0 clean-tree steps'

r=$(new_repo); swap_line "$r/.github/workflows/ci.yml" '        run: bash scripts/check-selftests.sh --job fuzz' '        run: gh run list --limit 1'
expect gh-without-token "$r" workflows 1 '^fuzz: runs gh without GH_TOKEN'

r=$(new_repo); swap_line "$r/.github/workflows/agents.yml" '  actions: read' ''
expect no-actions-read "$r" workflows 1 '^agents.yml: no permission actions: read'

# workflows and lists: swallowed failures and the goals steps (S1632-S1640)
CI=.github/workflows/ci.yml
GOALS_RUN='        run: bash scripts/goals.sh --job linux'
FUZZ_RUN='        run: bash scripts/check-selftests.sh --job fuzz'
run_case() {
  local name=$1 sub=$2 want_status=$3 want_line=$4 r
  r=$(new_repo); swap_line "$r/$CI" "$GOALS_RUN" "$5"
  expect "$name" "$r" "$sub" "$want_status" "$want_line"
}

r=$(new_repo); swap_line "$r/$CI" '  linux:' '  linux:
    continue-on-error: true'
expect continue-on-error-job "$r" workflows 1 '^ci.yml: linux: continue-on-error: true$'

run_case escape-e5 workflows 1 '^ci.yml: linux: swallows a failure: run: bash scripts/goals.sh --job linux \|\| true$' \
  '        run: bash scripts/goals.sh --job linux || true'
run_case set-plus-e workflows 1 '^ci.yml: linux: swallows a failure: set \+e$' '        run: |
          set +e
          bash scripts/goals.sh --job linux'

run_case escape-e7 lists 1 '^linux: no step runs scripts/goals.sh --job linux$' '        run: echo skipped  # was: scripts/goals.sh --job linux'
run_case goals-pipe lists 1 '^linux: the call of scripts/goals.sh --job linux is not a bare line' \
  '        run: bash scripts/goals.sh --job linux | tee out.log'
r=$(new_repo); swap_line "$r/$CI" '        if: ${{ !cancelled() }}' '        if: false'
expect goals-if-false "$r" lists 1 '^linux: the step of scripts/goals.sh --job linux has if: false$'

r=$(new_repo); swap_line "$r/$CI" "$GOALS_RUN" '        run: bash scripts/goals.sh --job linux || true'
printf '# WORKFLOW<TAB>JOB<TAB>TEXT<TAB>REASON\nci.yml\tlinux\t--job linux || true\tthe case of an allowed line\n' > "$r/scripts/workflow-exceptions.txt"
expect workflow-exception-used "$r" workflows 0 '^workflows: [0-9]+ jobs, 1 excused, 0 findings$'
r=$(new_repo); printf 'ci.yml\tlinux\t|| true\ta line that allows nothing\n' > "$r/scripts/workflow-exceptions.txt"
expect stale-workflow-exceptions "$r" workflows 1 '^scripts/workflow-exceptions.txt:1: allows nothing$'

# the steps after a failed goals step or a failed upstream job (S1942, S1943, S1965)
r=$(new_repo); swap_line "$r/$CI" '        if: ${{ !cancelled() }}' ''
expect goals-step-no-condition "$r" workflows 1 '^linux: the goals step has no if: \$\{\{ !cancelled\(\) \}\} or \$\{\{ always\(\) \}\}$'
r=$(new_repo); swap_line "$r/$CI" '        if: always()' ''
expect later-step-no-condition "$r" workflows 1 '^linux: step 3 \(actions/upload-artifact@v4\) after the goals step has no if: '

# gh in release.yml needs GH_TOKEN (S1970)
r=$(new_repo); cat >> "$r/.github/workflows/release.yml" <<'EOF'
      - name: Look at the release
        run: gh release view v1
EOF
expect release-gh-no-token "$r" workflows 1 '^publish: runs gh without GH_TOKEN'

# lists: every row of a checker of rules_*.py passes on its count of items
r=$(new_repo); printf '%s\n' "$(row G-AA-RULES lint all - 'python3 -B scripts/rules_x.py one' '^one: ([1-9][0-9]*) checks, 0 failed$' '^FAIL ')" >> "$r/ci/goals.tsv"
expect lists-checks-pattern "$r" lists 1 '^ci/goals.tsv:5: G-AA-RULES: passes on \^one: \(\[1-9\]\[0-9\]\*\) checks, 0 failed\$, want \^one: \(\[1-9\]\[0-9\]\*\) items, 0 failed\$$'
r=$(new_repo); printf '%s\n' "$(row G-AA-RULES lint all - 'python3 -B scripts/rules_x.py one' '^one: ([1-9][0-9]*) items, 0 failed$' '^FAIL ')" >> "$r/ci/goals.tsv"
expect lists-items-pattern "$r" lists 0 '^lists: [1-9][0-9]* goals, 0 findings$'

# rules: a want whose condition is true on an empty collection states its size
rules_repo() {
  local r
  r=$(new_repo)
  printf 'import rulelib\n\n\ndef one(r, xs):\n    %s\n' "$1" > "$r/scripts/rules_x.py"
  printf '%s\n' "$r"
}
FINDING='^scripts/rules_x.py:5: a want over a collection without of= '
expect rules-want-all "$(rules_repo 'r.want("x", all(x > 0 for x in xs))')" rules 1 "$FINDING\\(all\\(\\)$"
expect rules-want-comprehension "$(rules_repo 'r.want("x", sorted(x for x in xs) == sorted(xs))')" rules 1 "$FINDING\\(a comprehension\\)$"
r=$(new_repo); printf 'def one(r, xs):\n    bad = [x for x in xs if x < 0]\n    r.want("x", not bad)\n' > "$r/scripts/rules_x.py"
expect rules-want-indirect "$r" rules 1 '^scripts/rules_x.py:3: a want over a collection without of= \(not bad\)$'
r=$(new_repo); printf 'def one(r, xs):\n    bad = [x for x in xs if x < 0]\n    r.want("x", not bad, of=len(xs))\n    r.want("y", all(x > 0 for x in xs), of=len(xs))\n' > "$r/scripts/rules_x.py"
expect rules-want-of "$r" rules 0 '^rules: 2 wants, 0 findings$'
r=$(new_repo); printf 'def one(r, n):\n    done = n > 1\n    r.want("x", n == 3)\n    r.want("y", not done)\n' > "$r/scripts/rules_x.py"
expect rules-want-plain "$r" rules 0 '^rules: 2 wants, 0 findings$'
r=$(new_repo); printf 'def one(r, xs):\n    r.want("x", any(x > 0 for x in xs))\n    r.want("y", len([x for x in xs if x]) == 1)\n' > "$r/scripts/rules_x.py"
expect rules-want-any-len "$r" rules 0 '^rules: 2 wants, 0 findings$'
r=$(new_repo); printf 'def one(r, xs):\n    r.want("y", len([x for x in xs if x]) == 0)\n' > "$r/scripts/rules_x.py"
expect rules-want-len-zero "$r" rules 1 '^scripts/rules_x.py:2: a want over a collection without of= \(a comprehension\)$'
# not NAME finds NAME bound to a collection by any form of binding in its function or an enclosing one
rules_bound() {
  local r
  r=$(new_repo)
  printf 'def one(r, xs):\n    %s\n    r.want("x", %s)\n' "$1" "$2" > "$r/scripts/rules_x.py"
  printf '%s\n' "$r"
}
BOUND='^scripts/rules_x.py:3: a want over a collection without of= '
expect rules-want-tuple "$(rules_bound 'bad, other = [], []' 'not bad')" rules 1 "$BOUND\\(not bad\\)$"
expect rules-want-annotated "$(rules_bound 'bad: list = []' 'not bad')" rules 1 "$BOUND\\(not bad\\)$"
expect rules-want-binop "$(rules_bound 'bad = [x for x in xs if x < 0] + []' 'not bad')" rules 1 "$BOUND\\(not bad\\)$"
expect rules-want-binop-set "$(rules_bound 'bad = set(xs) - {1}' 'not bad')" rules 1 "$BOUND\\(not bad\\)$"
r=$(new_repo); printf 'def one(r, xs):\n    bad = [x for x in xs if x < 0]\n\n    def inner():\n        r.want("x", not bad)\n' > "$r/scripts/rules_x.py"
expect rules-want-nested "$r" rules 1 '^scripts/rules_x.py:5: a want over a collection without of= \(not bad\)$'
# the negation of what fails on an empty collection is true on it
r=$(new_repo); printf 'def one(r, xs):\n    r.want("x", not any(x < 0 for x in xs))\n' > "$r/scripts/rules_x.py"
expect rules-want-not-any "$r" rules 1 '^scripts/rules_x.py:2: a want over a collection without of= \(not any\(\)$'
expect rules-want-not-len-eq "$(rules_bound 'bad = 1' 'not len(xs) == 1')" rules 1 "$BOUND\\(not len\\(\\.\\.\\.\\) == K\\)$"
expect rules-want-len-zero-name "$(rules_bound 'bad = [x for x in xs if x < 0]' 'len(bad) == 0')" rules 1 "$BOUND\\(len\\(bad\\) == 0\\)$"
expect rules-want-not-len "$(rules_bound 'bad = [x for x in xs if x < 0]' 'not len(bad)')" rules 1 "$BOUND\\(not len\\(bad\\)\\)$"
expect rules-want-format "$(rules_bound 'msg = "%s" % (xs,)' 'not msg')" rules 0 '^rules: 1 wants, 0 findings$'
r=$(new_repo)
expect rules-empty-input "$r" rules 1 '^rules: 0 wants, 0 findings$'

# exceptions: each exception list is a key of the table in check-gates.py, whose goal has a gate and whose
# checker's self-test has a case stale-STEM; the other lists are named policies.
exc_repo() {
  local r
  r=$(new_repo)
  python3 - "$checker" "$r" <<'EOF'
import importlib.util, os, sys
spec = importlib.util.spec_from_file_location("gates", sys.argv[1])
gates = importlib.util.module_from_spec(spec)
spec.loader.exec_module(gates)
root = sys.argv[2]
tests = {}
with open(os.path.join(root, "ci/goals.tsv"), "a") as table, open(os.path.join(root, "scripts/selftests.txt"), "a") as st:
    for path, (goal, checker) in sorted(gates.EXCEPTION_LISTS.items()):
        full = os.path.join(root, path)
        if not os.path.exists(full):
            open(full, "w").write("# A list of the fixture\nx\tthe line of the fixture\n")
        table.write("\t".join([goal, "lint", "all", "-", "python3 -B " + checker, "^x: ([1-9][0-9]*) items$", "-"]) + "\n")
        stem = os.path.basename(path)[:-len(".txt")]
        if checker not in tests:
            tests[checker] = "scripts/test-fixture-%d.sh" % len(tests)
            st.write("%s %s\n" % (checker, tests[checker]))
        with open(os.path.join(root, tests[checker]), "a") as t:
            t.write("expect stale-%s\n" % stem)
    for path in gates.POLICY_LISTS:
        open(os.path.join(root, path), "w").write("x\n")
EOF
  printf '%s\n' "$r"
}
KEYS=$(python3 -c '
import importlib.util, sys
spec = importlib.util.spec_from_file_location("gates", sys.argv[1]); g = importlib.util.module_from_spec(spec)
spec.loader.exec_module(g); print(len(g.EXCEPTION_LISTS))' "$checker" 2>/dev/null || echo none)
expect exceptions-ok "$(exc_repo)" exceptions 0 "^exceptions: $KEYS lists, $KEYS lines, 0 findings$"
r=$(exc_repo); printf 'y\tone more line\n# a comment\n\n' >> "$r/scripts/limit-bounds.txt"
expect exceptions-count "$r" exceptions 0 "^exceptions: $KEYS lists, $((KEYS + 1)) lines, 0 findings$"
r=$(exc_repo); printf 'x\tnew\n' > "$r/scripts/new-exceptions.txt"
expect exceptions-unlisted "$r" exceptions 1 '^scripts/new-exceptions.txt: neither a key of EXCEPTION_LISTS nor a policy of POLICY_LISTS in scripts/check-gates.py$'
r=$(exc_repo); printf 'x\tnew\n' > "$r/scripts/new-allow.txt"
expect exceptions-unlisted-allow "$r" exceptions 1 '^scripts/new-allow.txt: neither a key of EXCEPTION_LISTS nor a policy '
r=$(exc_repo); printf 'x\tnew\n' > "$r/scripts/new-allowed.txt"
expect exceptions-unlisted-allowed "$r" exceptions 1 '^scripts/new-allowed.txt: neither a key of EXCEPTION_LISTS nor a policy '
r=$(exc_repo); sed -i '/^G-CORE-LIMIT-PAIRS\t/d' "$r/ci/goals.tsv"
expect exceptions-no-goal "$r" exceptions 1 '^scripts/limit-bounds.txt: the goal G-CORE-LIMIT-PAIRS has no row in ci/goals.tsv$'
r=$(exc_repo); sed -i 's/^\(G-CORE-LIMIT-PAIRS\t\)lint\t/\1plan:plans\/p.md\t/' "$r/ci/goals.tsv"
expect exceptions-no-gate "$r" exceptions 1 '^scripts/limit-bounds.txt: the goal G-CORE-LIMIT-PAIRS has no lint, lint2 or CI gate$'
r=$(exc_repo); sed -i 's/^\(G-CORE-LIMIT-PAIRS\t[^\t]*\t[^\t]*\t[^\t]*\t\)[^\t]*/\1python3 -B scripts\/other.py/' "$r/ci/goals.tsv"
expect exceptions-other-checker "$r" exceptions 1 '^scripts/limit-bounds.txt: no row of G-CORE-LIMIT-PAIRS runs scripts/check-limit-pairs.py$'
r=$(exc_repo); sed -i '/stale-limit-bounds/d' "$r"/scripts/test-fixture-*.sh
expect exceptions-no-stale-case "$r" exceptions 1 '^scripts/limit-bounds.txt: the self-test of scripts/check-limit-pairs.py has no case stale-limit-bounds$'
r=$(exc_repo); rm "$r/scripts/limit-bounds.txt"
expect exceptions-missing-list "$r" exceptions 1 '^scripts/limit-bounds.txt: not a tracked file$'
r=$(exc_repo); rm "$r/scripts/separation-rules.txt"
expect exceptions-missing-policy "$r" exceptions 1 '^scripts/separation-rules.txt: not a tracked file$'
r=$(new_repo); rm "$r/scripts/plan-deps-exceptions.txt"
expect empty-input-exceptions "$r" exceptions 1 '^exceptions: [0-9]+ lists, 0 lines, [1-9][0-9]* findings$'

# ended: plans/README.md has one table under ## Ended plans, five cells a row, naming no file of plans/
ended_repo() {
  local r
  r=$(new_repo)
  cat > "$r/plans/README.md" <<'EOF'
# Plans

An ended plan leaves this folder.

## Ended plans

A note above the table.

| File | Goals | Range start | Range end | What it did |
| --- | --- | --- | --- | --- |
| `old.md` | `G-OO-*` | `aaaaaaaa` | `bbbbbbbb` | The old plan |
| `older.md` | `G-OL-*` | `cccccccc` | `dddddddd` | The older plan |
EOF
  printf '%s\n' "$r"
}
expect ended-ok "$(ended_repo)" ended 0 '^ended: 2 plans, 0 findings$'
r=$(ended_repo); printf '\nA note after the table.\n| `new.md` | `G-NN-*` | `eeeeeeee` | `ffffffff` | The new plan |\n' >> "$r/plans/README.md"
expect ended-row-outside "$r" ended 1 '^plans/README.md:15: a row outside the table$'
r=$(ended_repo); sed -i '12c\| `older.md` | `G-OL-*` | `cccccccc` | The older plan |' "$r/plans/README.md"
expect ended-cells "$r" ended 1 '^plans/README.md:12: 4 cells, want 5$'
r=$(ended_repo); sed -i '12s/`older.md`/`q.md`/' "$r/plans/README.md"
expect ended-file-present "$r" ended 1 '^plans/README.md:12: q.md is a file of plans/, which an ended plan leaves$'
r=$(ended_repo); printf '%s\n' '| `esc.md` | `G-EE-*` | `eeeeeeee` | `ffffffff` | The plan of `a\|b` |' >> "$r/plans/README.md"
expect ended-escaped-bar "$r" ended 0 '^ended: 3 plans, 0 findings$'
r=$(ended_repo); sed -i '5,$d' "$r/plans/README.md"
expect empty-input-ended "$r" ended 1 '^ended: 0 plans, '

# empty-input: an empty table, and workflows without jobs
r=$(new_repo); : > "$r/ci/goals.tsv"
expect empty-input "$r" lists 1 '^lists: 0 goals, '
r=$(new_repo); for f in "$r"/.github/workflows/*.yml; do : > "$f"; done
expect empty-input-workflows "$r" workflows 1 '^workflows: 0 jobs, '

echo "test-check-gates: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
