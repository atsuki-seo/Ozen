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
want_re() { :; }
want_eq() { :; }
want_ok() { :; }
want_last() { :; }
need() { :; }
need_py() { :; }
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
  printf '# Goals of the hook.\nG-AA-ONE\nG-REPO-SELFTESTS\n# tier 2\n' > "$dir/scripts/lint.txt"
  printf 'linux G-CORE-BUILD\nlinux G-AA-TWO\n' > "$dir/ci/goals.txt"
  printf 'linux ci.yml push\nfuzz ci.yml schedule\nagents agents.yml push\npublish release.yml tag\n' > "$dir/ci/jobs.txt"
  printf '# GOAL PLAN-FILE\nG-PP-PLAN plans/p.md\n' > "$dir/scripts/plan-goals.txt"
  printf '# TOOL<TAB>REASON\nwc\tcounts the lines of G-AA-TWO\n' > "$dir/scripts/base-tools.txt"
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
  printf '# range-start plans/p.md %s\n' "$(git -C "$dir" rev-parse HEAD)" >> "$dir/scripts/plan-goals.txt"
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

# Tier 2 of the lint (S1909, S1912).
r=$(new_repo); printf 'G-AA-TWO\n' >> "$r/scripts/lint.txt"
expect tier2-marker "$r" lists 0 '^lists: [0-9]+ goals, 0 findings$'

r=$(new_repo); printf '# tier 2\n' >> "$r/scripts/lint.txt"
expect tier2-marker-twice "$r" lists 1 '^scripts/lint.txt: 2 lines "# tier 2", want 1$'

r=$(new_repo); swap_line "$r/scripts/lint.txt" '# tier 2' ''
expect tier2-marker-missing "$r" lists 1 '^scripts/lint.txt: 0 lines "# tier 2", want 1$'

r=$(new_repo); swap_line "$r/scripts/lint.txt" G-AA-ONE $'G-AA-ONE\nG-AA-TWO'; swap_line "$r/ci/goals.txt" 'linux G-AA-TWO' ''
expect tier1-needs-tool "$r" lists 1 '^G-AA-TWO: tier 1 of scripts/lint.txt, but it calls need or need_py$'

r=$(new_repo); swap_line "$r/scripts/lint.txt" G-AA-ONE ''; printf 'G-AA-ONE\n' >> "$r/scripts/lint.txt"
printf 'linux G-AA-ONE\n' >> "$r/ci/goals.txt"
expect tier2-no-need "$r" lists 1 '^G-AA-ONE: tier 2 of scripts/lint.txt, but it calls neither need nor need_py$'

r=$(new_repo); printf 'G-AA-TWO\n' >> "$r/scripts/lint.txt"; swap_line "$r/ci/goals.txt" 'linux G-AA-TWO' ''
expect tier2-not-in-ci "$r" lists 1 '^G-AA-TWO: tier 2 of scripts/lint.txt, but in no push-class job of ci/goals.txt$'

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
# Adds base tools to the list of a fixture repository: base REPO TOOL...
base() { local r=$1; shift; printf '%s\tused by the case\n' "$@" >> "$r/scripts/base-tools.txt"; }
ONE_RUN="  want_re \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' \"\$(scripts/one.sh)\""
PY_RUN="  want_re \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' \"\$(python3 -B scripts/one.py)\""

r=$(new_repo); swap_line "$r/scripts/goals.sh" '  need node' ''
expect node-undeclared "$r" need 1 '^G-AA-TWO: uses node without need'

r=$(new_repo); printf 'import yaml\nprint("one: 1 files, 0 skipped")\n' > "$r/scripts/one.py"
swap_line "$r/scripts/goals.sh" "  want_re \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' \"\$(scripts/one.sh)\"" \
  "  want_re \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' \"\$(python3 -B scripts/one.py)\""
expect yaml-undeclared "$r" need 1 '^G-AA-ONE: imports yaml without need_py \(scripts/one.py\)'

r=$(new_repo); printf 'import yaml\n' > "$r/scripts/one.py"; base "$r" python3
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

r=$(new_repo); base "$r" mktemp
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

r=$(new_repo); printf 'TOOLS = ["node", "gh"]\nprint(TOOLS)\n' > "$r/scripts/one.py"; base "$r" python3
swap_line "$r/scripts/goals.sh" "  want_re \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' \"\$(scripts/one.sh)\"" \
  "  want_re \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' \"\$(python3 -B scripts/one.py)\""
expect python-names-not-calls "$r" need 0 '^need: [0-9]+ goals, 0 findings$'

r=$(new_repo); printf '#!/bin/sh\nchrome=${BROWSER:-google-chrome}\n"$chrome" --version\necho "one: 1 files, 0 skipped"\n' > "$r/scripts/one.sh"
expect tool-as-default-value "$r" need 1 '^G-AA-ONE: uses google-chrome without need \(scripts/one.sh\)'

# need: calls to any depth and command words (S1641-S1647)
WORD_JQ='neither a base tool nor a declared tool'
r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE_RUN" '  want_ok "outer" bash scripts/outer-x.sh'
printf '#!/bin/sh\nnode x.mjs\n' > "$r/scripts/outer-x.sh"
expect escape-e9 "$r" need 1 '^G-AA-ONE: uses node without need \(scripts/outer-x.sh\)$'

r=$(new_repo); base "$r" grep
printf '#!/bin/sh\ngrep -c x scripts/data-x.sh\n' > "$r/scripts/one.sh"
printf '#!/bin/sh\nnode x.mjs\n' > "$r/scripts/data-x.sh"
expect path-read-as-data "$r" need 0 '^need: [0-9]+ goals, 0 findings$'

r=$(new_repo); base "$r" bash
printf '#!/bin/sh\nbash scripts/two-x.sh\n' > "$r/scripts/one.sh"
printf '#!/bin/sh\nscripts/three-x.sh --all\n' > "$r/scripts/two-x.sh"
printf '#!/bin/sh\nnode x.mjs\n' > "$r/scripts/three-x.sh"
expect three-levels "$r" need 1 '^G-AA-ONE: uses node without need \(scripts/three-x.sh\)$'

r=$(new_repo); base "$r" dirname bash; mkdir -p "$r/scripts/sub"
printf '#!/bin/sh\nhere=$(dirname "$0")\nbash "$here/sub/x.sh"\n' > "$r/scripts/one.sh"
printf '#!/bin/sh\nnode x.mjs\n' > "$r/scripts/sub/x.sh"
expect here-relative "$r" need 1 '^G-AA-ONE: uses node without need \(scripts/sub/x.sh\)$'

r=$(new_repo); printf '#!/bin/sh\necho "run jq on it" '"'"'jq .'"'"'\n' > "$r/scripts/one.sh"
expect words-quoted "$r" need 0 '^need: [0-9]+ goals, 0 findings$'

r=$(new_repo); base "$r" cat; printf '#!/bin/sh\ncat <<'"'"'EOF'"'"'\njq .\nEOF\n' > "$r/scripts/one.sh"
expect words-heredoc "$r" need 0 '^need: [0-9]+ goals, 0 findings$'

r=$(new_repo); printf '#!/bin/sh\nLC_ALL=C jq .\n' > "$r/scripts/one.sh"
expect words-assignment "$r" need 1 "^G-AA-ONE: uses jq, $WORD_JQ \\(scripts/one.sh\\)\$"

r=$(new_repo); printf '#!/bin/sh\nif true; then jq .; fi\n' > "$r/scripts/one.sh"
expect words-after-then "$r" need 1 "^G-AA-ONE: uses jq, $WORD_JQ \\(scripts/one.sh\\)\$"

r=$(new_repo); base "$r" env; printf '#!/bin/sh\nenv -u HOME LC_ALL=C jq .\n' > "$r/scripts/one.sh"
expect words-env "$r" need 1 "^G-AA-ONE: uses jq, $WORD_JQ \\(scripts/one.sh\\)\$"

r=$(new_repo); base "$r" timeout; printf '#!/bin/sh\ntimeout -k 1 5 jq .\n' > "$r/scripts/one.sh"
expect words-timeout "$r" need 1 "^G-AA-ONE: uses jq, $WORD_JQ \\(scripts/one.sh\\)\$"

r=$(new_repo); base "$r" xargs; printf '#!/bin/sh\necho x | xargs -n 1 jq .\n' > "$r/scripts/one.sh"
expect words-xargs "$r" need 1 "^G-AA-ONE: uses jq, $WORD_JQ \\(scripts/one.sh\\)\$"

r=$(new_repo); base "$r" sh; printf '#!/bin/sh\nsh -c '"'"'jq .'"'"'\n' > "$r/scripts/one.sh"
expect words-sh-c "$r" need 1 "^G-AA-ONE: uses jq, $WORD_JQ \\(scripts/one.sh\\)\$"

r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE_RUN" '  want_ok "jq" jq . x.json'
expect words-want-ok "$r" need 1 "^G-AA-ONE: uses jq, $WORD_JQ \\(scripts/goals.sh\\)\$"

r=$(new_repo); printf '#!/bin/sh\ntool=jq\n"$tool" .\n$tool .\n' > "$r/scripts/one.sh"
expect words-dollar "$r" need 0 '^need: [0-9]+ goals, 0 findings$'

r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE_RUN" '  want_eq "jq" 1 "$(jq length x.json)"'
expect escape-e8 "$r" need 1 "^G-AA-ONE: uses jq, $WORD_JQ \\(scripts/goals.sh\\)\$"

r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE_RUN" '  want_eq "helper" 1 "$(count_x)"'
printf 'count_x() {\n  echo 1\n}\n' >> "$r/scripts/goals.sh"
expect goals-helper-ok "$r" need 0 '^need: [0-9]+ goals, 0 findings$'

py_case() {
  local name=$1 r
  r=$(new_repo); base "$r" python3; swap_line "$r/scripts/goals.sh" "$ONE_RUN" "$PY_RUN"
  printf '%s\n' "$2" > "$r/scripts/one.py"
  expect "$name" "$r" need 1 "^G-AA-ONE: uses jq, $WORD_JQ \\(scripts/one.py\\)\$"
}
py_case py-subprocess-jq 'import subprocess
subprocess.run(["jq", ".", "x.json"], check=True)'
py_case py-os-system-jq 'import os
os.system("jq . x.json")'
py_case py-shell-true-jq 'import subprocess
subprocess.run("jq . x.json", shell=True, check=True)'

mjs_case() {
  local name=$1 r
  r=$(new_repo); swap_line "$r/scripts/goals.sh" '  want_eq "two" 1 "$(node x.mjs | wc -l)"' '  want_eq "two" 1 "$(node scripts/two.mjs | wc -l)"'
  printf '%s\n' "$2" > "$r/scripts/two.mjs"
  expect "$name" "$r" need 1 "^G-AA-TWO: uses jq, $WORD_JQ \\(scripts/two.mjs\\)\$"
}
mjs_case mjs-spawn-jq 'import { spawnSync } from "node:child_process";
spawnSync("jq", [".", "x.json"]);'
mjs_case mjs-execsync-jq 'import { execSync } from "node:child_process";
execSync("jq . x.json");'

r=$(new_repo); printf '# TOOL<TAB>REASON\nwc\n' > "$r/scripts/base-tools.txt"
expect base-no-reason "$r" need 1 '^scripts/base-tools.txt:2: want TOOL<TAB>REASON$'
r=$(new_repo); printf 'node\ta tool of the fixed list\n' >> "$r/scripts/base-tools.txt"
expect base-fixed-tool "$r" need 1 '^scripts/base-tools.txt:3: node is a tool of the fixed list$'
r=$(new_repo); printf 'sed\tused by no goal\n' >> "$r/scripts/base-tools.txt"
expect base-unused "$r" need 1 '^scripts/base-tools.txt:3: no source uses sed$'

r=$(new_repo); base "$r" python3
printf '#!/bin/sh\npython3 -B scripts/mod-x.py\n' > "$r/scripts/one.sh"
printf 'import yaml\n' > "$r/scripts/mod-x.py"
expect module-two-levels "$r" need 1 '^G-AA-ONE: imports yaml without need_py \(scripts/mod-x.py\)$'

# need and nonempty: the forms of the coverage audit (S1617-S1620, S1629, S1641-S1643)
r=$(new_repo); swap_line "$r/$OV" "$P_ITEM" '- `plans/p.md`: a plan; goals `G-REPO-*`, from the tag `p-start`. In progress: its goals are in scripts/plan-goals.txt.'
expect escape-e4-lint-prefix "$r" lists 1 '^plans/p.md: the prefix G-REPO-\* is the prefix of the standing goal G-REPO-SELFTESTS$'

r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE" "  local p='^one: [0-9]+ files, '
  want_re \"one\" \"\${p}[1-9][0-9]* skipped\\\$\" \"\$(scripts/one.sh)\""
expect pattern-expansion-before-count "$r" nonempty 1 '^G-AA-ONE: want_re "one": the pattern is not a literal'
r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE" "  local p='^one: '
  want_re \"one\" \"\${p}[1-9][0-9]* files, [0-9]+ skipped\\\$\" \"\$(scripts/one.sh)\""
expect pattern-expansion-no-count "$r" nonempty 0 '^nonempty: [0-9]+ goals, 0 findings$'

zero_case wc-tr 1 '^G-CORE-BUILD: want_eq "build": a count compared with 0' \
  '  want_eq "build" 0 "$(grep -rl x no/such | wc -l | tr -d " ")"'
zero_case want-re-zero 1 '^G-CORE-BUILD: want_re "build": a count matched with 0; use want_grep0 or want_none$' \
  "  want_re \"build\" '^0\$' \"\$(grep -rl x no/such | wc -l)\""
zero_case grep-c-e-file 0 '^nonempty: [0-9]+ goals, 0 findings$' \
  '  want_eq "build" 0 "$(grep -c -e x .github/workflows/agents.yml)"'

need_one() {
  local name=$1 want_status=$2 want_line=$3 r
  r=$(new_repo)
  printf '#!/bin/sh\n%s\n' "$4" > "$r/scripts/one.sh"
  [ -z "${5-}" ] || base "$r" $5
  expect "$name" "$r" need "$want_status" "$want_line"
}
need_one words-nice 1 "^G-AA-ONE: uses jq, $WORD_JQ \\(scripts/one.sh\\)\$" 'nice -n 5 jq .' nice
need_one words-command 1 "^G-AA-ONE: uses jq, $WORD_JQ \\(scripts/one.sh\\)\$" 'command jq .'
need_one words-exec 1 "^G-AA-ONE: uses jq, $WORD_JQ \\(scripts/one.sh\\)\$" 'exec jq .'
need_one words-bang 1 "^G-AA-ONE: uses jq, $WORD_JQ \\(scripts/one.sh\\)\$" '! jq .'
need_one words-backtick 1 "^G-AA-ONE: uses jq, $WORD_JQ \\(scripts/one.sh\\)\$" 'x=`jq .`'
need_one words-and 1 "^G-AA-ONE: uses jq, $WORD_JQ \\(scripts/one.sh\\)\$" 'true && jq .'
need_one words-do 1 "^G-AA-ONE: uses jq, $WORD_JQ \\(scripts/one.sh\\)\$" 'for f in a; do jq .; done'
need_one words-else 1 "^G-AA-ONE: uses jq, $WORD_JQ \\(scripts/one.sh\\)\$" 'if false; then :; else jq .; fi'

r=$(new_repo); base "$r" bash; mkdir -p "$r/scripts/sub"
printf '#!/bin/sh\nhere=$(dirname "$0")\nbash "${here}/sub/x.sh"\n' > "$r/scripts/one.sh"; base "$r" dirname
printf '#!/bin/sh\nnode x.mjs\n' > "$r/scripts/sub/x.sh"
expect here-braces "$r" need 1 '^G-AA-ONE: uses node without need \(scripts/sub/x.sh\)$'

for form in 'dot:. scripts/lib-x.sh' 'source:source scripts/lib-x.sh' 'stdin:bash < scripts/lib-x.sh'; do
  r=$(new_repo); base "$r" bash
  printf '#!/bin/sh\n%s\n' "${form#*:}" > "$r/scripts/one.sh"
  printf 'node x.mjs\n' > "$r/scripts/lib-x.sh"
  expect "sourced-${form%%:*}" "$r" need 1 '^G-AA-ONE: uses node without need \(scripts/lib-x.sh\)$'
done

r=$(new_repo); base "$r" python3
printf '#!/bin/sh\npython3 -m scripts.mod_x\n' > "$r/scripts/one.sh"
printf 'import yaml\n' > "$r/scripts/mod_x.py"
expect module-m "$r" need 1 '^G-AA-ONE: imports yaml without need_py \(scripts/mod_x.py\)$'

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
      - run: gh release view v1
EOF
expect release-no-gh-token "$r" workflows 0 '^workflows: [0-9]+ jobs, 0 findings$'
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

# nonempty: summary lines, want_last and empty lists (S1922, S1955, S1961); need reads want_last (S1962)
SUMMARY='^G-AA-ONE: want_re "one": a summary line only; use want_last$'
r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE" "  want_re \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' \"\$(scripts/one.sh 2>&1 | tail -n 1)\""
expect summary-tail "$r" nonempty 1 "$SUMMARY"
r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE" "  want_re \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' \"\$(scripts/one.sh | tail -1)\""
expect summary-tail-1 "$r" nonempty 1 "$SUMMARY"
r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE" '  local o
  o=$(scripts/one.sh 2>/dev/null | tail -n 1)
  want_eq "one" "one: 1 files, 0 skipped" "$o"'
expect summary-tail-var "$r" nonempty 1 '^G-AA-ONE: want_eq "one": a summary line only; use want_last$'
r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE" "  want_re \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' \"\$(scripts/one.sh | grep -E '^one: ')\""
expect summary-grep "$r" nonempty 1 "$SUMMARY"
r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE" '  one_summary'
cat >> "$r/scripts/goals.sh" <<'SH'
one_summary() {
  want_re "one" '^one: [1-9][0-9]* files, [0-9]+ skipped$' "$(scripts/one.sh 2>&1 | tail -n 1)"
}
SH
expect summary-helper "$r" nonempty 1 "$SUMMARY"
r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE" '  local o
  o=$(scripts/one.sh 2>/dev/null | tail -n 1)
  want_ge1 "one" "$(sed -nE "s/^one: ([0-9]+) files.*/\\1/p" <<< "$o")"'
expect summary-ge1-var "$r" nonempty 1 '^G-AA-ONE: want_ge1 "one": a summary line only; use want_last$'
r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE" '  want_none "one" 9 "$(scripts/one.sh | tail -n 1 | grep -oE "[0-9]+ skipped")"'
expect summary-none "$r" nonempty 1 '^G-AA-ONE: want_none "one": a summary line only; use want_last$'
r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE" '  local ran
  ran=$(scripts/one.sh | grep -xFf <(awk "{ print \$1 }" scripts/one.txt))
  want_ge1 "one" "$(grep -c . <<< "$ran")"'
expect summary-grep-list "$r" nonempty 0 '^nonempty: [0-9]+ goals, 0 findings$'
r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE" "  want_last \"one\" '^one: [1-9][0-9]* files, [0-9]+ skipped\$' '^FAIL ' -- scripts/one.sh"
expect want-last-ok "$r" nonempty 0 '^nonempty: [0-9]+ goals, 0 findings$'
r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE" "  want_last \"one\" '^one: [0-9]+ files\$' '^FAIL ' -- scripts/one.sh"
expect want-last-zero-count "$r" nonempty 1 '^G-AA-ONE: want_last "one": the first count is \[0-9\]\+'
r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE" "  local re='^one: [1-9][0-9]* files\$'
  want_last \"one\" \"\$re\" '^FAIL ' -- scripts/one.sh"
expect want-last-nonliteral "$r" nonempty 1 '^G-AA-ONE: want_last "one": the pattern is not a literal'
r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE" "  want_last \"one\" '^one: [0-9]+ files\$' '^FAIL ' -- scripts/one.sh"
printf 'G-AA-ONE\tone\tthe count of files is 0 on a machine without the tool\n' > "$r/scripts/zero-count-exceptions.txt"
expect want-last-exception-used "$r" nonempty 0 '^nonempty: [0-9]+ goals, 0 findings$'
EMPTY='^G-CORE-BUILD: an empty list compared with ""; use want_grep0 or want_none$'
zero_case empty-list-grep-rl 1 "$EMPTY" '  want_eq "fixme" "" "$(grep -rl FIXME no/such/dir)"'
zero_case empty-list-find 1 "$EMPTY" "  want_eq \"c files\" '' \"\$(find no/such -name '*.c')\""
zero_case empty-list-guarded 0 '^nonempty: [0-9]+ goals, 0 findings$' '  [ -d no/such ] || { fail "no/such missing"; return; }
  want_eq "c files" "" "$(find no/such -name "*.c")"'
r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE" "  want_last \"outer\" '^outer: ok\$' '^FAIL ' -- bash scripts/outer-x.sh"
printf '#!/bin/sh\nnode x.mjs\n' > "$r/scripts/outer-x.sh"
expect need-sees-want-last "$r" need 1 '^G-AA-ONE: uses node without need \(scripts/outer-x.sh\)$'
r=$(new_repo); swap_line "$r/scripts/goals.sh" "$ONE" "  want_last \"outer\" '^outer: [1-9][0-9]* ok\$' '^FAIL ' -- count_is 3 bash scripts/outer-x.sh"
printf '#!/bin/sh\nnode x.mjs\n' > "$r/scripts/outer-x.sh"
expect need-sees-count-is "$r" need 1 '^G-AA-ONE: uses node without need \(scripts/outer-x.sh\)$'

# plans: every tag but v* and the new positions (S1948); range-start lines of lists (S1950)
tagged_repo() {
  local r
  r=$(new_repo)
  git -C "$r" tag "$1"
  printf '#!/bin/sh\n%s\n' "$2" > "$r/scripts/one.sh"
  printf '%s\n' "$r"
}
r=$(tagged_repo baseline 'git rev-list baseline..HEAD | wc -l')
expect tag-any-name "$r" plans 1 '^G-AA-ONE: .*baseline \(scripts/one.sh\)'
r=$(tagged_repo baseline 'scripts/build-plain.sh fb-start "$w"')
expect tag-build-plain "$r" plans 1 '^G-AA-ONE: .*fb-start \(scripts/one.sh\)'
r=$(tagged_repo baseline 'git show baseline:VERSION')
expect tag-git-show "$r" plans 1 '^G-AA-ONE: .*baseline \(scripts/one.sh\)'
r=$(tagged_repo baseline 'git worktree add "$w" baseline')
expect tag-worktree-add "$r" plans 1 '^G-AA-ONE: .*baseline \(scripts/one.sh\)'
r=$(tagged_repo v1.0.0 'git show v1.0.0:VERSION')
expect tag-v-ok "$r" plans 0 '^plans: [0-9]+ goals, 0 findings$'
r=$(tagged_repo baseline 'git show baseline:VERSION')
printf 'scripts/one.sh\tbaseline:VERSION\tthe case of an exception\n' > "$r/scripts/plan-deps-exceptions.txt"
expect tag-exception-used "$r" plans 0 '^plans: [0-9]+ goals, 0 findings$'

r=$(new_repo)
expect range-start-ok "$r" lists 0 '^lists: [0-9]+ goals, 0 findings$'
r=$(new_repo); sed -i 's/^# range-start plans\/p.md .*/# range-start plans\/p.md 1234567/' "$r/scripts/plan-goals.txt"
expect range-start-malformed "$r" lists 1 '^scripts/plan-goals.txt:[0-9]+: want # range-start PLAN-FILE SHA$'
r=$(new_repo); sed -i 's/^# range-start plans\/p.md .*/# range-start plans\/p.md 0123456789abcdef0123456789abcdef01234567/' "$r/scripts/plan-goals.txt"
expect range-start-unknown "$r" lists 1 '^scripts/plan-goals.txt:[0-9]+: 0123456789abcdef0123456789abcdef01234567 is not a commit of HEAD$'
r=$(new_repo); sed -i '/^# range-start /d' "$r/scripts/plan-goals.txt"
expect range-start-missing "$r" lists 1 '^plans/p.md: in progress, but scripts/plan-goals.txt has no line # range-start plans/p.md SHA$'

# has and the !TOOL field of scripts/selftests.txt (S1963, S1926)
has_repo() {
  local r
  r=$(new_repo)
  swap_line "$r/scripts/goals.sh" 'need_py() { :; }' 'need_py() { :; }
has() { :; }'
  swap_line "$r/scripts/goals.sh" '  need node' ''
  swap_line "$r/scripts/goals.sh" '  want_eq "two" 1 "$(node x.mjs | wc -l)"' "  if has node; then want_eq \"two\" 1 \"\$($1 | wc -l)\"; fi"
  printf '%s\n' "$r"
}
r=$(has_repo 'node x.mjs')
expect need-has-optional "$r" need 0 '^need: [0-9]+ goals, 0 findings$'
r=$(has_repo 'cmake --version')
expect need-has-other-tool "$r" need 1 '^G-AA-TWO: uses cmake without need'
r=$(new_repo)
printf 'scripts/one.sh scripts/test-one.sh\nscripts/two.sh @fuzz scripts/test-two.sh\nscripts/three.sh !node scripts/test-three.sh\n' > "$r/scripts/selftests.txt"
printf '#!/bin/sh\necho three\n' > "$r/scripts/three.sh"; printf '#!/bin/sh\nnode x.mjs\n' > "$r/scripts/test-three.sh"
expect need-selftest-tool-field "$r" need 0 '^need: [0-9]+ goals, 0 findings$'
r=$(new_repo)
printf 'scripts/one.sh scripts/test-one.sh\nscripts/two.sh @fuzz scripts/test-two.sh\nscripts/three.sh !node scripts/test-three.sh\n' > "$r/scripts/selftests.txt"
printf '#!/bin/sh\necho three\n' > "$r/scripts/three.sh"; printf '#!/bin/sh\ncmake --version\n' > "$r/scripts/test-three.sh"
expect need-selftest-tool-other "$r" need 1 '^G-REPO-SELFTESTS: uses cmake without need \(scripts/test-three.sh\)$'
r=$(new_repo)
printf 'scripts/one.sh scripts/test-one.sh\nscripts/two.sh @fuzz scripts/test-two.sh\nscripts/three.sh !node fast scripts/test-three.sh\n' > "$r/scripts/selftests.txt"
printf '#!/bin/sh\necho three\n' > "$r/scripts/three.sh"; printf '#!/bin/sh\nnode x.mjs\n' > "$r/scripts/test-three.sh"
expect need-selftest-fast-field "$r" need 0 '^need: [0-9]+ goals, 0 findings$'
r=$(new_repo)
printf 'scripts/one.sh scripts/test-one.sh\nscripts/two.sh !node @fuzz scripts/test-two.sh\nscripts/three.sh !node @linux scripts/test-two.sh\n' > "$r/scripts/selftests.txt"
printf '#!/bin/sh\necho three\n' > "$r/scripts/three.sh"
expect workflows-tool-and-job "$r" workflows 1 '^linux: 0 steps run scripts/check-selftests.sh --job linux, want 1$'

# the steps after a failed goals step or a failed upstream job (S1942, S1943, S1965)
PLAT_IF="\${{ !cancelled() && (github.event_name == 'schedule' || github.event_name == 'workflow_dispatch' || startsWith(github.ref, 'refs/tags/v')) }}"
plat_repo() {
  local r
  r=$(new_repo)
  printf 'goal_G_ZZ_PLAT() {\n  want_eq "plat" ok "$(echo ok)"\n}\n' >> "$r/scripts/goals.sh"
  printf 'platforms ci.yml schedule\n' >> "$r/ci/jobs.txt"
  printf 'platforms G-ZZ-PLAT\n' >> "$r/ci/goals.txt"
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
printf 'goal_G_ZZ_AG() {\n  want_eq "ag" ok "$(echo ok)"\n}\n' >> "$r/scripts/goals.sh"
printf 'agents G-ZZ-AG\n' >> "$r/ci/goals.txt"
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

# empty-input: a goals.sh without goals, and workflows without jobs
r=$(new_repo); : > "$r/scripts/goals.sh"
expect empty-input "$r" lists 1 '^lists: 0 goals, '

r=$(new_repo); : > "$r/scripts/goals.sh"
expect empty-input-nonempty "$r" nonempty 1 '^nonempty: 0 goals, '

r=$(new_repo); for f in "$r"/.github/workflows/*.yml; do : > "$f"; done
expect empty-input-workflows "$r" workflows 1 '^workflows: 0 jobs, '

echo "test-check-gates: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
