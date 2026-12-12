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
for sub in lists plans workflows; do
  r=$(new_repo)
  expect "baseline-$sub" "$r" "$sub" 0 "^$sub: [1-9][0-9]* (goals|jobs|files), 0 findings$"
done

# lists: the gates of the table
r=$(new_repo); swap_line "$r/ci/goals.tsv" "$ONE_ROW" "$(row G-AA-ONE lint all node scripts/one.sh '^one: ([1-9][0-9]*) files, [0-9]+ skipped$' -)"
expect lint-needs-tool "$r" lists 1 '^G-AA-ONE: gate lint, but it needs node; a goal that needs a tool is lint2$'
r=$(new_repo); swap_line "$r/ci/goals.tsv" "$TWO_ROW" "$(row G-AA-TWO lint2,linux all - 'node x.mjs' '^two: ([1-9][0-9]*) ok$' -)"
expect lint2-no-tool "$r" lists 1 '^G-AA-TWO: gate lint2, but it needs no tool; it is lint$'
r=$(new_repo); swap_line "$r/ci/goals.tsv" "$TWO_ROW" "$(row G-AA-TWO lint2,fuzz all node 'node x.mjs' '^two: ([1-9][0-9]*) ok$' -)"
expect lint2-not-in-push "$r" lists 1 '^G-AA-TWO: gate lint2, but no push-class job runs it$'
r=$(new_repo); swap_line "$r/ci/goals.tsv" "$ONE_ROW" "$(row G-AA-ONE lint,lint2 all - scripts/one.sh '^one: ([1-9][0-9]*) files, [0-9]+ skipped$' -)"
expect lint-and-lint2 "$r" lists 1 '^G-AA-ONE: gates lint and lint2$'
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
r=$(new_repo); sed -i 's/goals `G-PP-\*`/goals `G-PP-*` and `G-QQ-*`/' "$r/.rulesync/rules/overview.md"
expect plan-two-prefixes "$r" lists 1 '^plans/p.md: in progress, names 2 goal prefixes, want 1$'
r=$(new_repo); sed -i 's/goals `G-PP-\*`/goals `G-CORE-*`/' "$r/.rulesync/rules/overview.md"
expect standing-prefix "$r" lists 1 '^plans/p.md: the prefix G-CORE-\* is the prefix of the standing goal G-CORE-BUILD$'
r=$(new_repo); rm "$r/.rulesync/rules/overview.md"
expect no-overview "$r" lists 1 '^\.rulesync/rules/overview\.md: missing$'

# lists: the jobs and their workflows

r=$(new_repo); swap_line "$r/ci/jobs.txt" 'fuzz ci.yml schedule' 'fuzz ci.yml'
expect jobs-two-fields "$r" lists 1 '^ci/jobs.txt:2:'

r=$(new_repo); swap_line "$r/ci/jobs.txt" 'fuzz ci.yml schedule' 'fuzz ci.yml weekly'
expect jobs-unknown-class "$r" lists 1 '^ci/jobs.txt:2: .*class weekly'

r=$(new_repo); printf 'fuzz ci.yml schedule\n' >> "$r/ci/jobs.txt"
expect jobs-repeated "$r" lists 1 '^ci/jobs.txt:5: .*repeated'

r=$(new_repo); swap_line "$r/ci/jobs.txt" 'fuzz ci.yml schedule' 'fuzz other.yml schedule'
expect jobs-unknown-workflow "$r" lists 1 '^ci/jobs.txt:2: .*other.yml'

r=$(new_repo); printf 'lint ci.yml push\n' >> "$r/ci/jobs.txt"
expect job-not-in-workflow "$r" lists 1 '^ci/jobs.txt:5: job lint is not a job of ci.yml'

r=$(new_repo); swap_line "$r/.github/workflows/ci.yml" '        run: bash scripts/goals.sh --job linux' '        run: bash scripts/goals.sh --lint'
expect no-job-step "$r" lists 1 '^linux: no step runs scripts/goals.sh --job linux'

r=$(new_repo); swap_line "$r/.github/workflows/ci.yml" '          name: goals-linux' '          name: goals'
expect no-artifact "$r" lists 1 '^linux: no artifact goals-linux'

r=$(new_repo)
swap_line "$r/.github/workflows/ci.yml" '    runs-on: ubuntu-24.04' "    if: github.event_name == 'schedule' || github.event_name == 'workflow_dispatch' || startsWith(github.ref, 'refs/tags/v')
    runs-on: ubuntu-24.04"
expect push-job-schedule-if "$r" lists 1 '^linux: class push'

r=$(new_repo)
swap_line "$r/.github/workflows/ci.yml" "    if: github.event_name == 'schedule' || github.event_name == 'workflow_dispatch' || startsWith(github.ref, 'refs/tags/v')" "    if: github.event_name == 'workflow_dispatch'"
expect schedule-job-other-if "$r" lists 1 '^fuzz: class schedule'

r=$(new_repo)
swap_line "$r/.github/workflows/ci.yml" '      - name: Run the goals of this job' "      - name: Ok
        run: 'true'
      - name: Run the goals of this job"
swap_line "$r/.github/workflows/ci.yml" '    runs-on: ubuntu-24.04' '    if: ${{ !cancelled() }}
    runs-on: ubuntu-24.04'
expect push-job-not-cancelled "$r" lists 0 '^lists: [0-9]+ goals, 0 findings$'

r=$(new_repo); swap_line "$r/ci/jobs.txt" 'publish release.yml tag' 'publish release.yml push'
expect push-job-without-push "$r" lists 1 '^publish: class push'

r=$(new_repo)
swap_line "$r/.github/workflows/release.yml" "    tags: ['v*']" "    tags: ['v*']
  workflow_dispatch:"
expect tag-job-other-trigger "$r" lists 1 '^publish: class tag'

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
r=$(new_repo); printf '#!/bin/sh\nbase=fb-start\ngit rev-list "$base"..HEAD | wc -l\n' > "$r/scripts/one.sh"
expect tag-variable-in-script "$r" plans 1 '^scripts/one.sh: fb-start$'
r=$(new_repo); printf '#!/bin/sh\ncat ../plans/p.md > /dev/null\necho "one: 1 cases, 0 failed"\n' > "$r/scripts/test-one.sh"
expect plan-path-in-selftest "$r" plans 1 '^scripts/test-one.sh: plans/$'
r=$(new_repo); swap_line "$r/ci/goals.tsv" "$ONE_ROW" "$(row G-AA-ONE lint all - 'grep -c x plans/p.md' '^([1-9][0-9]*)$' -)"
expect plan-path-in-table "$r" plans 1 '^ci/goals.tsv: plans/$'
r=$(new_repo); printf '#!/bin/sh\ngrep -cF "| plans/ |" README.md\n' > "$r/scripts/one.sh"
printf 'scripts/one.sh\t"| plans/ |"\ttext\n' >> "$r/scripts/plan-deps-exceptions.txt"
expect text-exception "$r" plans 0 '^plans: [0-9]+ files, 0 findings$'
r=$(new_repo); printf 'scripts/one.sh\t"| plans/ |"\ttext\n' >> "$r/scripts/plan-deps-exceptions.txt"
expect stale-exception "$r" plans 1 '^scripts/plan-deps-exceptions.txt:2: matches no line'
r=$(new_repo); printf '#!/bin/sh\ngrep -cF "| plans/ |" README.md\n' > "$r/scripts/one.sh"
printf 'scripts/one.sh\t"| plans/ |"\t\n' >> "$r/scripts/plan-deps-exceptions.txt"
expect exception-without-reason "$r" plans 1 '^scripts/plan-deps-exceptions.txt:2: '
tagged_repo() {
  local r
  r=$(new_repo)
  git -C "$r" tag "$1"
  printf '#!/bin/sh\n%s\n' "$2" > "$r/scripts/one.sh"
  printf '%s\n' "$r"
}
r=$(tagged_repo baseline 'git rev-list baseline..HEAD | wc -l')
expect tag-any-name "$r" plans 1 '^scripts/one.sh: baseline$'
r=$(tagged_repo baseline 'scripts/build-plain.sh fb-start "$w"')
expect tag-build-plain "$r" plans 1 '^scripts/one.sh: fb-start$'
r=$(tagged_repo baseline 'git show baseline:VERSION')
expect tag-git-show "$r" plans 1 '^scripts/one.sh: baseline$'
r=$(tagged_repo baseline 'git worktree add "$w" baseline')
expect tag-worktree-add "$r" plans 1 '^scripts/one.sh: baseline$'
r=$(tagged_repo v1.0.0 'git show v1.0.0:VERSION')
expect tag-v-ok "$r" plans 0 '^plans: [0-9]+ files, 0 findings$'
r=$(tagged_repo baseline 'git show baseline:VERSION')
printf 'scripts/one.sh\tbaseline:VERSION\tthe case of an exception\n' >> "$r/scripts/plan-deps-exceptions.txt"
expect tag-exception-used "$r" plans 0 '^plans: [0-9]+ files, 0 findings$'

# workflows (S1566, S1574, S1608, S1609)
r=$(new_repo)
swap_line "$r/.github/workflows/ci.yml" '      - name: Run the self-tests of this job' '      - name: Check that the working tree is clean
        if: ${{ always() }}
        run: bash scripts/check-clean-tree.sh
      - name: Run the self-tests of this job'
python3 - "$r/.github/workflows/agents.yml" <<'EOF'
import sys
p = sys.argv[1]
t = open(p).read().replace("      - name: Check that the working tree is clean\n        if: ${{ always() }}\n        run: bash scripts/check-clean-tree.sh\n", "")
open(p, "w").write(t)
EOF
expect clean-tree-twice-and-missing "$r" workflows 1 '^fuzz: 2 clean-tree steps'

r=$(new_repo)
python3 - "$r/.github/workflows/agents.yml" <<'EOF'
import sys
p = sys.argv[1]
t = open(p).read().replace("      - name: Check that the working tree is clean\n        if: ${{ always() }}\n        run: bash scripts/check-clean-tree.sh\n", "")
open(p, "w").write(t)
EOF
expect clean-tree-missing "$r" workflows 1 '^agents: 0 clean-tree steps'

r=$(new_repo)
cat >> "$r/.github/workflows/agents.yml" <<'EOF'
      - name: Later
        run: 'true'
EOF
expect clean-tree-not-last "$r" workflows 1 '^agents: the clean-tree step is not the last'

r=$(new_repo)
python3 - "$r/.github/workflows/agents.yml" <<'EOF'
import sys
p = sys.argv[1]
t = open(p).read().replace("        if: ${{ always() }}\n", "")
open(p, "w").write(t)
EOF
expect clean-tree-without-always "$r" workflows 1 '^agents: the clean-tree step has no if: \$\{\{ always\(\) \}\}'

r=$(new_repo); swap_line "$r/.github/workflows/ci.yml" '        run: bash scripts/check-selftests.sh --job fuzz' "        run: 'true'"
expect selftest-job-without-step "$r" workflows 1 '^fuzz: 0 steps run scripts/check-selftests.sh --job fuzz'

r=$(new_repo)
swap_line "$r/.github/workflows/ci.yml" '      - name: Run the self-tests of this job' '      - uses: actions/download-artifact@v4
        with:
          run-id: 12345
      - name: Run the self-tests of this job'
expect run-id "$r" workflows 1 '^fuzz: passes run-id'

r=$(new_repo)
cat >> "$r/.github/workflows/ci.yml" <<'EOF'
  platforms:
    runs-on: ubuntu-24.04
    steps:
      - uses: actions/download-artifact@v4
        with:
          name: digest-ios
          run-id: 12345
      - name: Check that the working tree is clean
        if: ${{ always() }}
        run: bash scripts/check-clean-tree.sh
EOF
expect run-id-in-platforms "$r" workflows 1 '^platforms: passes run-id'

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

r=$(new_repo); cat >> "$r/.github/workflows/release.yml" <<'EOF'
      - name: Build
        run: make || true
EOF
expect release-read "$r" workflows 1 '^release.yml: publish: swallows a failure: run: make \|\| true$'

r=$(new_repo); cat > "$r/.github/workflows/other.yml" <<'EOF'
name: other
on:
  push:
    branches: [main]
jobs:
  build:
    runs-on: ubuntu-24.04
    steps:
      - run: make || true
EOF
expect other-workflow-read "$r" workflows 1 '^other.yml: build: swallows a failure'

run_case escape-e6 workflows 1 '^ci.yml: linux: continue-on-error: true$' "$GOALS_RUN
        continue-on-error: true"
r=$(new_repo); swap_line "$r/$CI" '          name: goals-linux' '          name: goals-linux
        continue-on-error: ${{ true }}'
expect continue-on-error-step "$r" workflows 1 '^ci.yml: linux: continue-on-error: \$\{\{ true \}\}$'
r=$(new_repo); swap_line "$r/$CI" '  linux:' '  linux:
    continue-on-error: true'
expect continue-on-error-job "$r" workflows 1 '^ci.yml: linux: continue-on-error: true$'
run_case continue-on-error-false workflows 0 '^workflows: [0-9]+ jobs, 0 findings$' "$GOALS_RUN
        continue-on-error: false"

run_case escape-e5 workflows 1 '^ci.yml: linux: swallows a failure: run: bash scripts/goals.sh --job linux \|\| true$' \
  '        run: bash scripts/goals.sh --job linux || true'
run_case or-colon workflows 1 '^ci.yml: linux: swallows a failure' '        run: bash scripts/goals.sh --job linux || :'
run_case or-exit-0 workflows 1 '^ci.yml: linux: swallows a failure' '        run: bash scripts/goals.sh --job linux || exit 0'
run_case or-echo workflows 1 '^ci.yml: linux: swallows a failure' '        run: bash scripts/goals.sh --job linux || echo failed'
run_case set-plus-e workflows 1 '^ci.yml: linux: swallows a failure: set \+e$' '        run: |
          set +e
          bash scripts/goals.sh --job linux'
run_case set-plus-pipefail workflows 1 '^ci.yml: linux: swallows a failure: set \+o pipefail$' '        run: |
          set +o pipefail
          bash scripts/goals.sh --job linux'
run_case or-exit-1-block workflows 0 '^workflows: [0-9]+ jobs, 0 findings$' '        run: |
          bash scripts/goals.sh --job linux
          make || { cat build.log; exit 1; }'
run_case comment-true workflows 0 '^workflows: [0-9]+ jobs, 0 findings$' '        run: bash scripts/goals.sh --job linux # or: make || true'

run_case escape-e7 lists 1 '^linux: no step runs scripts/goals.sh --job linux$' '        run: echo skipped  # was: scripts/goals.sh --job linux'
run_case goals-list-flag lists 1 '^linux: the call of scripts/goals.sh --job linux is not a bare line: bash scripts/goals.sh --job linux --list$' \
  '        run: bash scripts/goals.sh --job linux --list'
run_case goals-echo lists 1 '^linux: the call of scripts/goals.sh --job linux is not a bare line: echo scripts/goals.sh --job linux$' \
  '        run: echo scripts/goals.sh --job linux'
run_case goals-pipe lists 1 '^linux: the call of scripts/goals.sh --job linux is not a bare line' \
  '        run: bash scripts/goals.sh --job linux | tee out.log'
r=$(new_repo); swap_line "$r/$CI" "$FUZZ_RUN" '        run: echo bash scripts/check-selftests.sh --job fuzz'
expect selftests-echo "$r" lists 1 '^fuzz: the call of scripts/check-selftests.sh --job fuzz is not a bare line'
run_case goals-block-line lists 0 '^lists: [0-9]+ goals, 0 findings$' '        run: |
          echo start
          bash scripts/goals.sh --job linux'
r=$(new_repo); swap_line "$r/$CI" '        if: ${{ !cancelled() }}' '        if: false'
expect goals-if-false "$r" lists 1 '^linux: the step of scripts/goals.sh --job linux has if: false$'
r=$(new_repo)
expect goals-if-not-cancelled "$r" lists 0 '^lists: [0-9]+ goals, 0 findings$'

r=$(new_repo); python3 - "$r/.github/workflows/agents.yml" <<'EOF'
import sys
p = sys.argv[1]
open(p, "w").write(open(p).read().replace("defaults:\n  run:\n    shell: bash\n", ""))
EOF
expect no-shell-default "$r" workflows 1 '^agents.yml: no defaults: run: shell: bash$'

r=$(new_repo); swap_line "$r/$CI" "$GOALS_RUN" '        run: bash scripts/goals.sh --job linux || true'
printf '# WORKFLOW<TAB>JOB<TAB>TEXT<TAB>REASON\nci.yml\tlinux\t--job linux || true\tthe case of an allowed line\n' > "$r/scripts/workflow-exceptions.txt"
expect workflow-exception-used "$r" workflows 0 '^workflows: [0-9]+ jobs, 0 findings$'
r=$(new_repo); printf 'ci.yml\tlinux\t|| true\ta line that allows nothing\n' > "$r/scripts/workflow-exceptions.txt"
expect workflow-exception-unused "$r" workflows 1 '^scripts/workflow-exceptions.txt:1: allows nothing$'
r=$(new_repo); swap_line "$r/$CI" "$GOALS_RUN" '        run: bash scripts/goals.sh --job linux || true'
printf 'ci.yml\tlinux\t|| true\t\n' > "$r/scripts/workflow-exceptions.txt"
expect workflow-exception-no-reason "$r" workflows 1 '^scripts/workflow-exceptions.txt:1: want WORKFLOW<TAB>JOB<TAB>TEXT<TAB>REASON$'

r=$(new_repo); cat >> "$r/.github/workflows/release.yml" <<'EOF'
  linux:
    runs-on: ubuntu-24.04
    steps:
      - run: make
EOF
expect release-no-clean-tree "$r" workflows 0 '^workflows: [0-9]+ jobs, 0 findings$'
r=$(new_repo); cat >> "$r/.github/workflows/release.yml" <<'EOF'
  macos:
    runs-on: macos-26
    steps:
      - run: make
EOF
expect release-jobs-not-listed "$r" lists 0 '^lists: [0-9]+ goals, 0 findings$'

# workflows and lists: the forms of the coverage audit (S1632-S1639)
run_case goals-folded-list lists 1 '^linux: the call of scripts/goals.sh --job linux is not a bare line: bash scripts/goals.sh --job linux --list$' \
  '        run: >
          bash scripts/goals.sh --job linux
          --list'
run_case goals-plain-continuation lists 1 '^linux: the call of scripts/goals.sh --job linux is not a bare line: bash scripts/goals.sh --job linux --list$' \
  '        run: bash scripts/goals.sh --job linux
          --list'
run_case or-true-continuation workflows 1 '^ci.yml: linux: swallows a failure: run: bash scripts/goals.sh --job linux \|\| true$' \
  '        run: bash scripts/goals.sh --job linux
          || true'
run_case goals-after-exit lists 1 '^linux: the run text of scripts/goals.sh --job linux holds: exit 0$' '        run: |
          exit 0
          bash scripts/goals.sh --job linux'
run_case goals-after-or lists 1 '^linux: the run text of scripts/goals.sh --job linux holds: true \|\|$' '        run: |
          true ||
          bash scripts/goals.sh --job linux'
run_case goals-in-if lists 1 '^linux: the call of scripts/goals.sh --job linux is not the last line of its run text$' '        run: |
          if
          bash scripts/goals.sh --job linux
          then :; fi'
run_case goals-after-trap lists 1 "^linux: the run text of scripts/goals.sh --job linux holds: trap 'exit 0' EXIT\$" "        run: |
          trap 'exit 0' EXIT
          bash scripts/goals.sh --job linux"
run_case step-shell-override workflows 1 '^ci.yml: linux: shell: bash \{0\}$' "$GOALS_RUN
        shell: bash {0}"
r=$(new_repo); swap_line "$r/$CI" '  linux:' '  linux:
    defaults:
      run:
        shell: sh'
expect job-shell-override "$r" workflows 1 '^ci.yml: linux: shell: sh$'

r=$(new_repo); cat > "$r/.github/workflows/other.yml" <<'YML'
name: other
on:
  push:
    branches: [main]
jobs:
    build:
        runs-on: ubuntu-24.04
        steps:
            - run: make || true
YML
expect other-workflow-indent-4 "$r" workflows 1 '^other.yml: no job read under jobs:; indent each job by 2 spaces and each step by 6$'
r=$(new_repo); cat > "$r/.github/workflows/other.yml" <<'YML'
name: other
on:
  push:
    branches: [main]
jobs:
  build:
    runs-on: ubuntu-24.04
    steps:
    - run: make || true
YML
expect steps-not-indented "$r" workflows 1 '^other.yml: build: a line under steps: is not in a step: - run: make \|\| true$'
r=$(new_repo); cat > "$r/.github/workflows/other.yaml" <<'YML'
name: other
on:
  push:
    branches: [main]
jobs:
  build:
    runs-on: ubuntu-24.04
    steps:
      - run: make || true
YML
expect other-workflow-yaml "$r" workflows 1 '^other.yaml: build: swallows a failure'
run_case set-plus-errexit workflows 1 '^ci.yml: linux: swallows a failure: set \+o errexit$' '        run: |
          set +o errexit
          bash scripts/goals.sh --job linux'
run_case comment-quoted-hash workflows 1 '^ci.yml: linux: swallows a failure' \
  '        run: bash scripts/goals.sh --job linux; echo "a # b" || true'

r=$(new_repo); swap_line "$r/$CI" "$FUZZ_RUN" '        run: bash scripts/check-selftests.sh --job fuzz || true'
printf 'ci.yml\tlinux\t|| true\tthe case of another job\n' > "$r/scripts/workflow-exceptions.txt"
expect workflow-exception-other-job "$r" workflows 1 '^ci.yml: fuzz: swallows a failure'
r=$(new_repo); swap_line "$r/$CI" "$GOALS_RUN" '        run: |
          make || :
          bash scripts/goals.sh --job linux || true'
printf 'ci.yml\tlinux\t--job linux || true\tthe case of another line\n' > "$r/scripts/workflow-exceptions.txt"
expect workflow-exception-other-line "$r" workflows 1 '^ci.yml: linux: swallows a failure: make \|\| :$'


# the steps after a failed goals step or a failed upstream job (S1942, S1943, S1965)
PLAT_IF="\${{ !cancelled() && (github.event_name == 'schedule' || github.event_name == 'workflow_dispatch' || startsWith(github.ref, 'refs/tags/v')) }}"
plat_repo() {
  local r
  r=$(new_repo)
  printf 'platforms ci.yml schedule\n' >> "$r/ci/jobs.txt"
  row G-ZZ-PLAT platforms all - scripts/one.sh '^one: ([1-9][0-9]*) files, [0-9]+ skipped$' - >> "$r/ci/goals.tsv"
  cat >> "$r/.github/workflows/ci.yml" <<EOF
  platforms:
    needs: [linux, fuzz]
    if: $PLAT_IF
    runs-on: ubuntu-24.04
    steps:
      - uses: actions/checkout@v4
      - name: Name the failed jobs that this job needs
        env:
          NEEDS: \${{ toJSON(needs) }}
        run: python3 -B scripts/check-needs.py
      - uses: actions/download-artifact@v4
        if: \${{ !cancelled() }}
        with:
          pattern: digest-*
      - name: Run the goals of this job
        if: \${{ !cancelled() }}
        run: bash scripts/goals.sh --job platforms
      - uses: actions/upload-artifact@v4
        if: always()
        with:
          name: goals-platforms
          path: out/goals
      - name: Check that the job left the tree clean
        if: \${{ always() }}
        run: bash scripts/check-clean-tree.sh
EOF
  printf '%s\n' "$r"
}
r=$(plat_repo)
expect platforms-ok "$r" workflows 0 '^workflows: [0-9]+ jobs, 0 findings$'
r=$(plat_repo)
expect platforms-if-not-cancelled "$r" lists 0 '^lists: [0-9]+ goals, 0 findings$'
r=$(plat_repo); sed -i "s/^    if: \\\${{ !cancelled() \&\& (/    if: \${{ always() \&\& (/" "$r/$CI"
expect platforms-if-other "$r" lists 1 '^platforms: class schedule, but the job has if: \$\{\{ always\(\) && '
r=$(plat_repo); swap_line "$r/$CI" '      - uses: actions/download-artifact@v4' '      - uses: actions/download-artifact@v4
        if: success()'
sed -i '/^        if: success()$/{n;/^        if: \${{ !cancelled() }}$/d}' "$r/$CI"
expect platforms-no-not-cancelled "$r" workflows 1 '^platforms: step 3 \(actions/download-artifact@v4\) after the check of needs has no if: '
r=$(plat_repo); swap_line "$r/$CI" '        run: python3 -B scripts/check-needs.py' '        run: echo skipped'
expect platforms-needs-step "$r" workflows 1 '^platforms: the first step after the checkout does not run scripts/check-needs.py$'
r=$(new_repo); swap_line "$r/$CI" '        if: ${{ !cancelled() }}' ''
expect goals-step-no-condition "$r" workflows 1 '^linux: the goals step has no if: \$\{\{ !cancelled\(\) \}\} or \$\{\{ always\(\) \}\}$'
r=$(new_repo); swap_line "$r/$CI" '        if: always()' ''
expect later-step-no-condition "$r" workflows 1 '^linux: step 3 \(actions/upload-artifact@v4\) after the goals step has no if: '
r=$(new_repo)
row G-ZZ-AG agents all - scripts/one.sh '^one: ([1-9][0-9]*) files, [0-9]+ skipped$' - >> "$r/ci/goals.tsv"
swap_line "$r/.github/workflows/agents.yml" '        run: bash scripts/goals.sh --lint' '        run: bash scripts/goals.sh --lint
      - name: Run the goals of this job
        run: bash scripts/goals.sh --job agents
      - uses: actions/upload-artifact@v4
        if: always()
        with:
          name: goals-agents
          path: out/goals'
expect agents-job-step "$r" workflows 1 '^agents: the goals step has no if: '

# gh in release.yml needs GH_TOKEN (S1970)
r=$(new_repo); cat >> "$r/.github/workflows/release.yml" <<'EOF'
      - name: Look at the release
        run: gh release view v1
EOF
expect release-gh-no-token "$r" workflows 1 '^publish: runs gh without GH_TOKEN'
r=$(new_repo); swap_line "$r/.github/workflows/release.yml" '    runs-on: ubuntu-24.04' '    runs-on: ubuntu-24.04
    env:
      GH_TOKEN: ${{ github.token }}'
cat >> "$r/.github/workflows/release.yml" <<'EOF'
      - name: Look at the release
        run: gh release view v1
EOF
expect release-job-token "$r" workflows 0 '^workflows: [0-9]+ jobs, 0 findings$'


# empty-input: an empty table, and workflows without jobs
r=$(new_repo); : > "$r/ci/goals.tsv"
expect empty-input "$r" lists 1 '^lists: 0 goals, '
r=$(new_repo); for f in "$r"/.github/workflows/*.yml; do : > "$f"; done
expect empty-input-workflows "$r" workflows 1 '^workflows: 0 jobs, '

echo "test-check-gates: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
