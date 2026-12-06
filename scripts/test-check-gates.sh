#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-gates.py"

cases=0
failed=0

new_repo() {
  local dir
  dir=$(mktemp -d)
  git -C "$dir" init -q
  mkdir -p "$dir/scripts" "$dir/ci" "$dir/plans" "$dir/.github/workflows"
  cat > "$dir/scripts/goals.sh" <<'EOF'
#!/usr/bin/env bash
NOREPLY=someone@example.invalid
goal_G_AA_ONE() {
  want_re "one" '^one: [1-9][0-9]* files, [0-9]+ skipped$' "$(scripts/one.sh)"
}
goal_G_AA_TWO() {
  need node
  want_eq "two" 1 "$(node x.mjs | wc -l)"
}
goal_G_CORE_BUILD() {
  want_eq "build" ok "$(echo ok)"
}
goal_G_PP_PLAN() {
  want_eq "plan" 1 "$(grep -c x plans/p.md)"
}
goal_G_REPO_SELFTESTS() {
  want_re "selftests" '^selftests: [1-9][0-9]* scripts$' "$(scripts/check-selftests.sh)"
}
EOF
  printf '#!/bin/sh\necho "one: 1 files, 0 skipped"\n' > "$dir/scripts/one.sh"
  printf '#!/bin/sh\necho "one: 1 cases, 0 failed"\n' > "$dir/scripts/test-one.sh"
  printf '#!/bin/sh\necho "two: 1 cases, 0 failed"\n' > "$dir/scripts/test-two.sh"
  printf '#!/bin/sh\necho "selftests: 2 scripts"\n' > "$dir/scripts/check-selftests.sh"
  printf 'scripts/one.sh scripts/test-one.sh\nscripts/two.sh @fuzz scripts/test-two.sh\n' > "$dir/scripts/selftests.txt"
  printf '# Goals of the hook.\nG-AA-ONE\nG-REPO-SELFTESTS\n' > "$dir/scripts/lint.txt"
  printf 'linux G-CORE-BUILD\nlinux G-AA-TWO\n' > "$dir/ci/goals.txt"
  printf 'linux ci.yml push\nfuzz ci.yml schedule\nagents agents.yml push\npublish release.yml tag\n' > "$dir/ci/jobs.txt"
  printf '# GOAL PLAN-FILE\nG-PP-PLAN plans/p.md\n' > "$dir/scripts/plan-goals.txt"
  printf '# A plan\nx\n' > "$dir/plans/p.md"
  printf '# An old plan\nx\n' > "$dir/plans/q.md"
  mkdir -p "$dir/.rulesync/rules"
  cat > "$dir/.rulesync/rules/overview.md" <<'EOF'
# Notes

## Plans

Each plan names its goals in its section 5. A plan in progress lists its goals in scripts/plan-goals.txt.

- `plans/q.md`: an old plan; goals `G-QQ-*`, from the tag `q-start`.
- `plans/p.md`: a plan; goals `G-PP-*`, from the tag `p-start`. In progress: its goals are in scripts/plan-goals.txt.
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
jobs:
  linux:
    runs-on: ubuntu-24.04
    steps:
      - uses: actions/checkout@v4
      - name: Run the goals of this job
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
jobs:
  publish:
    runs-on: ubuntu-24.04
    steps:
      - uses: actions/checkout@v4
EOF
  git -C "$dir" add -A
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
for sub in lists nonempty need plans workflows; do
  r=$(new_repo)
  expect "baseline-$sub" "$r" "$sub" 0 "^$sub: [1-9][0-9]* (goals|jobs), 0 findings$"
done

# lists (S1509-S1515, S1602)
r=$(new_repo); printf 'fuzz G-AA-ONE\n' >> "$r/ci/goals.txt"
expect two-lists "$r" lists 1 '^G-AA-ONE: in 2 lists'

r=$(new_repo); swap_line "$r/scripts/lint.txt" G-AA-ONE ''
expect no-list "$r" lists 1 '^G-AA-ONE: in no list'

r=$(new_repo); printf 'G-AA-GONE\n' >> "$r/scripts/lint.txt"
expect unknown-goal "$r" lists 1 '^G-AA-GONE: not a goal'

r=$(new_repo); swap_line "$r/scripts/plan-goals.txt" 'G-PP-PLAN plans/p.md' 'G-PP-PLAN plans/missing.md'
expect plan-file-missing "$r" lists 1 '^G-PP-PLAN: plan file plans/missing.md'

r=$(new_repo); printf 'G-PP-PLAN\n' > "$r/scripts/plan-goals.txt"
expect plan-line-one-field "$r" lists 1 '^scripts/plan-goals.txt:1:'

r=$(new_repo); printf 'wasm G-AA-TWO\n' > "$r/ci/goals.txt"; printf 'linux G-CORE-BUILD\n' >> "$r/ci/goals.txt"
expect job-not-in-jobs "$r" lists 1 '^ci/goals.txt:1: job wasm is not in ci/jobs.txt'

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

r=$(new_repo); printf 'linux G-AA-TWO\nlinux G-CORE-BUILD\n' > "$r/ci/goals.txt"
expect build-not-first "$r" lists 1 '^G-CORE-BUILD: not the first goal of job linux'

# lists: plans in progress (S1625-S1631)
OV=.rulesync/rules/overview.md
P_ITEM='- `plans/p.md`: a plan; goals `G-PP-*`, from the tag `p-start`. In progress: its goals are in scripts/plan-goals.txt.'
Q_ITEM='- `plans/q.md`: an old plan; goals `G-QQ-*`, from the tag `q-start`.'

r=$(new_repo)
expect plan-in-progress "$r" lists 0 '^lists: [0-9]+ goals, 0 findings$'

r=$(new_repo); swap_line "$r/scripts/lint.txt" G-AA-ONE ''; printf 'G-AA-ONE plans/q.md\n' >> "$r/scripts/plan-goals.txt"
expect escape-e4 "$r" lists 1 '^G-AA-ONE: plan plans/q.md is not in progress$'

r=$(new_repo); swap_line "$r/$OV" "$P_ITEM" '- `plans/p.md`: a plan; goals `G-ZZ-*`, from the tag `p-start`. In progress: its goals are in scripts/plan-goals.txt.'
expect plan-wrong-prefix "$r" lists 1 '^G-PP-PLAN: does not start with G-ZZ-, the prefix of plans/p.md$'

r=$(new_repo); swap_line "$r/$OV" "$P_ITEM" '- `plans/p.md`: a plan, from the tag `p-start`. In progress: its goals are in scripts/plan-goals.txt.'
expect plan-no-prefix "$r" lists 1 '^plans/p.md: in progress, names 0 goal prefixes, want 1$'

r=$(new_repo); swap_line "$r/$OV" "$P_ITEM" '- `plans/p.md`: a plan; goals `G-PP-*` and `G-PQ-*`. In progress: its goals are in scripts/plan-goals.txt.'
expect plan-two-prefixes "$r" lists 1 '^plans/p.md: in progress, names 2 goal prefixes, want 1$'

r=$(new_repo); swap_line "$r/$OV" "$P_ITEM" '- `plans/p.md`: a plan; goals `G-CORE-*`, from the tag `p-start`. In progress: its goals are in scripts/plan-goals.txt.'
expect escape-e4-standing-prefix "$r" lists 1 '^plans/p.md: the prefix G-CORE-\* is the prefix of the standing goal G-CORE-BUILD$'

r=$(new_repo); swap_line "$r/$OV" 'Each plan names its goals in its section 5. A plan in progress lists its goals in scripts/plan-goals.txt.' \
  'Each plan names its goals in its section 5. Every plan below has ended.'
expect ended-and-in-progress "$r" lists 1 '^\.rulesync/rules/overview\.md: says "Every plan below has ended", but plans/p.md is in progress$'

r=$(new_repo); swap_line "$r/$OV" "$P_ITEM" '- `plans/p.md`: a plan; goals `G-PP-*`, from the tag `p-start`.'
printf '# GOAL PLAN-FILE\n' > "$r/scripts/plan-goals.txt"; printf 'G-PP-PLAN\n' >> "$r/scripts/lint.txt"
expect none-and-not-ended "$r" lists 1 '^\.rulesync/rules/overview\.md: no plan is in progress, and the sentence "Every plan below has ended" is missing$'

r=$(new_repo); rm "$r/$OV"
expect no-overview "$r" lists 1 '^\.rulesync/rules/overview\.md: missing$'

r=$(new_repo); swap_line "$r/$OV" "$P_ITEM" ''; swap_line "$r/$OV" "$Q_ITEM" ''
expect overview-no-list "$r" lists 1 '^\.rulesync/rules/overview\.md: no list of plans$'

# nonempty (S1520, S1523)
r=$(new_repo); swap_line "$r/scripts/goals.sh" "  want_re \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' \"\$(scripts/one.sh)\"" \
  "  want_re \"one\" '^one: [0-9]+ files, [0-9]+ skipped\$' \"\$(scripts/one.sh)\""
expect zero-first-count "$r" nonempty 1 '^G-AA-ONE: want_re "one": the first count is \[0-9\]\+'

r=$(new_repo); swap_line "$r/scripts/goals.sh" "  want_re \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' \"\$(scripts/one.sh)\"" \
  "  want_re \"one\" '^one: [0-9]+ files, [0-9]+ skipped\$' \"\$(scripts/one.sh)\""
printf 'G-AA-ONE\tone\tthe count of files is 0 on a machine without the tool\n' > "$r/scripts/zero-count-exceptions.txt"
expect zero-first-count-excepted "$r" nonempty 0 '^nonempty: [0-9]+ goals, 0 findings$'

r=$(new_repo); swap_line "$r/scripts/goals.sh" "  want_re \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' \"\$(scripts/one.sh)\"" \
  "  want_re \"one \$t\" \"^\$t: [0-9]+ files, [0-9]+ skipped\\\$\" \"\$(scripts/one.sh)\""
expect zero-first-count-double-quoted "$r" nonempty 1 '^G-AA-ONE: want_re "one \$t": the first count is \[0-9\]\+'

r=$(new_repo); swap_line "$r/scripts/goals.sh" "  want_re \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' \"\$(scripts/one.sh)\"" \
  "  want_re \"one\" '^one: [0-9]+ files, [0-9]+ skipped\$' \"\$(scripts/one.sh)\""
printf 'G-AA-ONE\tone\t\n' > "$r/scripts/zero-count-exceptions.txt"
expect zero-count-exception-no-reason "$r" nonempty 1 '^scripts/zero-count-exceptions.txt:1: want GOAL<TAB>LABEL<TAB>REASON'

r=$(new_repo); printf 'G-AA-TWO\tone\tno such label\n' > "$r/scripts/zero-count-exceptions.txt"
expect zero-count-exception-stale "$r" nonempty 1 '^scripts/zero-count-exceptions.txt:1: '

r=$(new_repo); swap_line "$r/scripts/goals.sh" "  want_re \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' \"\$(scripts/one.sh)\"" \
  "  want_re \"version\" '^[0-9]+\\.[0-9]+\\.[0-9]+ npx\$' \"\$(scripts/one.sh)\""
expect version-not-a-count "$r" nonempty 0 '^nonempty: [0-9]+ goals, 0 findings$'

r=$(new_repo); swap_line "$r/scripts/goals.sh" '  want_eq "build" ok "$(echo ok)"' '  want_eq "old forms" 0 \
    "$(git grep -nE "old|older" -- "*.ozen" \
         ":!tests" | wc -l)"'
expect bare-grep-count "$r" nonempty 1 '^G-CORE-BUILD: want_eq "old forms": a count compared with 0; use want_grep0 or want_none$'

r=$(new_repo); swap_line "$r/scripts/goals.sh" '  want_eq "build" ok "$(echo ok)"' '  want_eq "retired names" 0 \
    "$(for n in a b; do
         git grep -qw -- "$n" -- "*.c" && echo "$n"
       done | wc -l)"'
expect grep-in-loop-counted "$r" nonempty 1 '^G-CORE-BUILD: want_eq "retired names": a count compared with 0'

r=$(new_repo); swap_line "$r/scripts/goals.sh" '  want_eq "build" ok "$(echo ok)"' '  want_grep0 "old forms" -nE "old" -- "*.ozen"'
expect grep0-allowed "$r" nonempty 0 '^nonempty: [0-9]+ goals, 0 findings$'

# nonempty: helpers, hidden patterns and counts compared with 0 (S1616-S1620)
ONE="  want_re \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' \"\$(scripts/one.sh)\""
BUILD='  want_eq "build" ok "$(echo ok)"'
zero_case() {
  local name=$1 want_status=$2 want_line=$3 r
  r=$(new_repo); swap_line "$r/scripts/goals.sh" "$BUILD" "$4"
  expect "$name" "$r" nonempty "$want_status" "$want_line"
}

r=$(new_repo); swap_line "$r/scripts/goals.sh" "$BUILD" '  count_x'
cat >> "$r/scripts/goals.sh" <<'SH'
count_x() {
  want_eq "x files" 0 "$(find no/such -name x | wc -l)"
}
SH
expect helper-wc "$r" nonempty 1 '^G-CORE-BUILD: want_eq "x files": a count compared with 0'

r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE" "  local re='^one: [0-9]+ files\$'
  want_re \"one\" \"\$re\" \"\$(scripts/one.sh)\""
expect escape-e2 "$r" nonempty 1 '^G-AA-ONE: want_re "one": the pattern is not a literal'

r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE" "  local re='^one: [0-9]+ files\$'
  want_re \"one\" \$re \"\$(scripts/one.sh)\""
expect pattern-unquoted "$r" nonempty 1 '^G-AA-ONE: want_re "one": the pattern is not a literal'

r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE" "  local t=one
  want_re \"one \$t\" \"^\$t: [1-9][0-9]* files, [0-9]+ skipped\\\$\" \"\$(scripts/one.sh)\""
expect pattern-partial-expansion "$r" nonempty 0 '^nonempty: [0-9]+ goals, 0 findings$'

r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE" "  local n='[0-9]+'
  want_re \"one\" \"^one: \$n files\\\$\" \"\$(scripts/one.sh)\""
expect pattern-expansion-hides-count "$r" nonempty 1 '^G-AA-ONE: want_re "one": the pattern is not a literal'

r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE" "  want_re \"one\" \"^one: [1-9][0-9]* files\\\$\" \"\$(scripts/one.sh)\"
  want_re \"two\" '^two: ok\$' \"\$(scripts/one.sh)\""
expect literal-with-anchor "$r" nonempty 0 '^nonempty: [0-9]+ goals, 0 findings$'

r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE" "  check_count \"one\" '^one: [1-9][0-9]* files\$' \"\$(scripts/one.sh)\""
cat >> "$r/scripts/goals.sh" <<'SH'
check_count() {
  want_re "$1" "$2" "$3"
}
SH
expect helper-wraps-want-re "$r" nonempty 1 '^G-AA-ONE: want_re "\$1": the pattern is not a literal'

zero_case escape-e3 1 '^G-CORE-BUILD: want_eq "bad": a count compared with 0; use want_grep0 or want_none$' \
  '  want_eq "bad" 0 "$(grep -rl FIXME no/such/dir 2>/dev/null | wc -l)"'
zero_case wc-find 1 '^G-CORE-BUILD: want_eq "c files": a count compared with 0' \
  "  want_eq \"c files\" 0 \"\$(find no/such -name '*.c' | wc -l)\""
zero_case wc-loop 1 '^G-CORE-BUILD: want_eq "jobs missing": a count compared with 0' '  want_eq "jobs missing" 0 \
    "$(while read -r j _ c; do
         case "$j" in '"''"'|'"'#'"'*) continue ;; esac
         grep -sF -- "$j" CONTRIBUTING.md | grep -qw -- "$c" || echo "$j"
       done < ci/jobs.txt | wc -l)"'
zero_case wc-variable 1 '^G-CORE-BUILD: want_eq "files": a count compared with 0' '  local n
  n=$(ls no/such | wc -l)
  want_eq "files" 0 "$n"'
zero_case zero-quoted 1 '^G-CORE-BUILD: want_eq "files": a count compared with 0' \
  '  want_eq "files" "0" "$(ls no/such | wc -l)"'
zero_case zero-swapped 1 '^G-CORE-BUILD: want_eq "files": a count compared with 0' \
  "  want_eq 'files' \"\$(ls no/such | wc -l)\" '0'"
zero_case grep-c-pipe 1 '^G-CORE-BUILD: want_eq "errors": a count compared with 0' \
  '  want_eq "errors" 0 "$(cat no/such.def | grep -cvE ", (WARNING|INFO)\)$")"'
zero_case grep-c-file 0 '^nonempty: [0-9]+ goals, 0 findings$' \
  '  want_eq "paths" 0 "$(grep -cE "paths(-ignore)?:" .github/workflows/agents.yml 2>/dev/null)"'

# need (S1535)
r=$(new_repo); swap_line "$r/scripts/goals.sh" '  need node' ''
expect node-undeclared "$r" need 1 '^G-AA-TWO: uses node without need'

r=$(new_repo); printf 'import yaml\nprint("one: 1 files, 0 skipped")\n' > "$r/scripts/one.py"
swap_line "$r/scripts/goals.sh" "  want_re \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' \"\$(scripts/one.sh)\"" \
  "  want_re \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' \"\$(python3 -B scripts/one.py)\""
expect yaml-undeclared "$r" need 1 '^G-AA-ONE: imports yaml without need_py \(scripts/one.py\)'

r=$(new_repo); printf 'import yaml\n' > "$r/scripts/one.py"
swap_line "$r/scripts/goals.sh" "  want_re \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' \"\$(scripts/one.sh)\"" \
  "  need_py yaml
  want_re \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' \"\$(python3 -B scripts/one.py)\""
expect yaml-declared "$r" need 0 '^need: [0-9]+ goals, 0 findings$'

r=$(new_repo); printf '#!/bin/sh\ngh run list --limit 1 > /dev/null\necho "two: 1 cases, 0 failed"\n' > "$r/scripts/test-one.sh"
expect selftest-tool-undeclared "$r" need 1 '^G-REPO-SELFTESTS: uses gh without need \(scripts/test-one.sh\)'

r=$(new_repo); printf '#!/bin/sh\n# This script needs no node at all.\necho "one: 1 files, 0 skipped"\n' > "$r/scripts/one.sh"
expect tool-in-comment "$r" need 0 '^need: [0-9]+ goals, 0 findings$'

r=$(new_repo); swap_line "$r/scripts/goals.sh" '  need node' ''
printf 'G-AA-TWO\tnode\tthe probe of another platform\n' > "$r/scripts/need-exceptions.txt"
expect need-excepted "$r" need 0 '^need: [0-9]+ goals, 0 findings$'

r=$(new_repo); printf 'G-AA-ONE\tnode\tno such use\n' > "$r/scripts/need-exceptions.txt"
expect need-exception-stale "$r" need 1 '^scripts/need-exceptions.txt:1: G-AA-ONE does not use node'

r=$(new_repo); printf 'G-AA-ONE\tnodejs\tnot a tool of the list\n' > "$r/scripts/need-exceptions.txt"
expect need-exception-unknown-tool "$r" need 1 '^scripts/need-exceptions.txt:1: '

r=$(new_repo)
cat > "$r/scripts/test-one.sh" <<'SH'
#!/bin/sh
bin=$(mktemp -d)
printf '#!/bin/sh\necho run\n' > "$bin/gh"
PATH="$bin:$PATH" gh run list
echo "one: 1 cases, 0 failed"
SH
expect selftest-fake-tool "$r" need 0 '^need: [0-9]+ goals, 0 findings$'

r=$(new_repo); printf 'import subprocess\nsubprocess.run(["objdump", "-h", "lib.a"])\n' > "$r/scripts/one.py"
swap_line "$r/scripts/goals.sh" "  want_re \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' \"\$(scripts/one.sh)\"" \
  "  want_re \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' \"\$(python3 -B scripts/one.py)\""
expect python-call-undeclared "$r" need 1 '^G-AA-ONE: uses objdump without need \(scripts/one.py\)'

r=$(new_repo); printf 'TOOLS = ["node", "gh"]\nprint(TOOLS)\n' > "$r/scripts/one.py"
swap_line "$r/scripts/goals.sh" "  want_re \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' \"\$(scripts/one.sh)\"" \
  "  want_re \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' \"\$(python3 -B scripts/one.py)\""
expect python-names-not-calls "$r" need 0 '^need: [0-9]+ goals, 0 findings$'

r=$(new_repo); printf '#!/bin/sh\nchrome=${BROWSER:-google-chrome}\n"$chrome" --version\necho "one: 1 files, 0 skipped"\n' > "$r/scripts/one.sh"
expect tool-as-default-value "$r" need 1 '^G-AA-ONE: uses google-chrome without need \(scripts/one.sh\)'

# plans (S1537-S1539)
r=$(new_repo); swap_line "$r/scripts/goals.sh" '  want_eq "build" ok "$(echo ok)"' '  want_eq "build" 1 "$(grep -c ok plans/p.md)"'
expect plan-path-in-goal "$r" plans 1 '^G-CORE-BUILD: plans/'

r=$(new_repo); printf '#!/bin/sh\ngit rev-list fb-start..HEAD | wc -l\n' > "$r/scripts/one.sh"
expect tag-range-in-script "$r" plans 1 '^G-AA-ONE: .*fb-start \(scripts/one.sh\)'

r=$(new_repo); swap_line "$r/scripts/goals.sh" 'NOREPLY=someone@example.invalid' 'NOREPLY=someone@example.invalid
GR=gr-start..HEAD'
swap_line "$r/scripts/goals.sh" '  want_eq "build" ok "$(echo ok)"' '  want_eq "build" 1 "$(git rev-list --count "$GR")"'
expect plan-variable "$r" plans 1 '^G-CORE-BUILD: variable GR'

r=$(new_repo); swap_line "$r/scripts/goals.sh" 'NOREPLY=someone@example.invalid' 'NOREPLY=someone@example.invalid
BASE=fb-start'
swap_line "$r/scripts/goals.sh" '  want_eq "build" ok "$(echo ok)"' '  want_eq "build" 1 "$(git rev-list --count "$BASE"..HEAD)"'
expect plan-variable-bare-tag "$r" plans 1 '^G-CORE-BUILD: variable BASE'

r=$(new_repo); printf '#!/bin/sh
base=fb-start
git rev-list "$base"..HEAD | wc -l
' > "$r/scripts/one.sh"
expect tag-variable-in-script "$r" plans 1 '^G-AA-ONE: .*fb-start \(scripts/one.sh\)'

r=$(new_repo); printf '#!/bin/sh\ncat ../plans/p.md > /dev/null\necho "one: 1 cases, 0 failed"\n' > "$r/scripts/test-one.sh"
expect plan-path-in-selftest "$r" plans 1 '^G-REPO-SELFTESTS: plans/ \(scripts/test-one.sh\)'

r=$(new_repo); swap_line "$r/scripts/goals.sh" '  want_eq "build" ok "$(echo ok)"' '  want_eq "plan row" 1 "$(grep -cF "| plans/ |" README.md)"'
printf 'scripts/goals.sh\t"| plans/ |"\ttext\n' > "$r/scripts/plan-deps-exceptions.txt"
expect text-exception "$r" plans 0 '^plans: [0-9]+ goals, 0 findings$'

r=$(new_repo); printf 'scripts/goals.sh\t"| plans/ |"\ttext\n' > "$r/scripts/plan-deps-exceptions.txt"
expect stale-exception "$r" plans 1 '^scripts/plan-deps-exceptions.txt:1: matches no line'

r=$(new_repo); swap_line "$r/scripts/goals.sh" '  want_eq "build" ok "$(echo ok)"' '  want_eq "plan row" 1 "$(grep -cF "| plans/ |" README.md)"'
printf 'scripts/goals.sh\t"| plans/ |"\t\n' > "$r/scripts/plan-deps-exceptions.txt"
expect exception-without-reason "$r" plans 1 '^scripts/plan-deps-exceptions.txt:1: '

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

# empty-input: a goals.sh without goals, and workflows without jobs
r=$(new_repo); : > "$r/scripts/goals.sh"
expect empty-input "$r" lists 1 '^lists: 0 goals, '

r=$(new_repo); : > "$r/scripts/goals.sh"
expect empty-input-nonempty "$r" nonempty 1 '^nonempty: 0 goals, '

r=$(new_repo); : > "$r/.github/workflows/ci.yml"; : > "$r/.github/workflows/agents.yml"
expect empty-input-workflows "$r" workflows 1 '^workflows: 0 jobs, '

echo "test-check-gates: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
