#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0
T=$'\t'

mkdir -p "$work/bin"
cat > "$work/bin/say" <<'SH'
#!/bin/sh
# say STATUS LINE...: prints each LINE and exits with STATUS
st=$1; shift
for l in "$@"; do printf '%s\n' "$l"; done
exit "$st"
SH
cat > "$work/bin/broken" <<'SH'
#!/bin/sh
exit 3
SH
cat > "$work/bin/gh" <<'SH'
#!/bin/sh
case "$1 $2" in
  "run list") cat "$FAKE_GH/runs.json" ;;
  "run view") cat "$FAKE_GH/view.json" ;;
  "run download") mkdir -p "$7" && cp "$FAKE_GH/results.txt" "$7/${5#goals-}.txt" ;;
  *) exit 2 ;;
esac
SH
chmod +x "$work/bin/"*
export PATH="$work/bin:$PATH" FAKE_GH="$work/gh"
mkdir -p "$work/gh"
unset GITHUB_ACTIONS OZEN_MAINTAINER OZEN_GOALS_LOCAL GITHUB_REPOSITORY GITHUB_EVENT_NAME CI OZEN_CI_SKIPS_OK OZEN_SIMULATE_CI

new_repo() {
  local r
  r=$(mktemp -d "$work/r.XXXX")
  git init -q "$r"
  mkdir -p "$r/scripts" "$r/ci" "$r/.github/workflows"
  cp "$here/goals.py" "$r/scripts/"
  printf 'git\tused by every gate\n' > "$r/scripts/base-tools.txt"
  printf 'checks ci.yml push\nlinux ci.yml push\noom-1 ci.yml push\noom-2 ci.yml push\n' > "$r/ci/jobs.txt"
  printf 'on:\n  push:\n    paths-ignore:\n      - plans/**\n' > "$r/.github/workflows/ci.yml"
  printf '%s\n' "$@" > "$r/ci/goals.tsv"
  git -C "$r" add -A
  git -C "$r" -c user.name=t -c user.email=t@example.org commit -q -m base
  printf '%s\n' "$r"
}

row() { local IFS=$T; printf '%s' "$*"; }
OK="say 0 'a: 3 items, 0 bad'"
OKRE='^a: ([0-9]+) items, 0 bad$'

# expect NAME REPO WANT-STATUS LINE-REGEX ARGS...
expect() {
  local name=$1 r=$2 want=$3 re=$4 got st
  shift 4
  cases=$((cases + 1))
  set +e
  got=$(cd "$r" && python3 -B scripts/goals.py "$@" 2>&1)
  st=$?
  set -e
  if [ "$st" -ne "$want" ] || ! grep -qE -- "$re" <<< "$got"; then
    echo "FAIL $name: status $st (want $want), no line /$re/ in: $(tr '\n' ';' <<< "$got")" >&2
    failed=$((failed + 1))
  fi
}

r=$(new_repo "# a comment" "" "$(row G-A-ONE lint all - "$OK" "$OKRE" -)" "$(row G-A-TWO checks all - "$OK" "$OKRE" -)")
expect table-ok "$r" 0 '^goal G-A-ONE: pass \(1 checks\)$' G-A-ONE
expect list "$r" 0 '^G-A-TWO$' --list
expect lint-set "$r" 0 '^goal G-A-ONE: pass' --lint
cases=$((cases + 1))
if (cd "$r" && python3 -B scripts/goals.py --lint) | grep -q 'G-A-TWO'; then
  echo "FAIL lint-set-only: --lint ran a goal of a CI job" >&2; failed=$((failed + 1))
fi
expect job-results "$r" 0 '^goal G-A-TWO: pass' --job checks
cases=$((cases + 1))
if [ "$(cat "$r/out/goals/checks.txt")" != "G-A-TWO pass" ] || [ ! -s "$r/out/goals/checks/G-A-TWO.1.log" ]; then
  echo "FAIL job-logs: results '$(cat "$r/out/goals/checks.txt")', logs $(ls "$r/out/goals/checks")" >&2; failed=$((failed + 1))
fi
expect unknown-goal "$r" 2 '^unknown goal: G-NONE$' G-NONE
expect unknown-job "$r" 2 '^unknown CI job: sweep$' --job sweep

r=$(new_repo "$(row G-A-ONE lint all - "$OK" "$OKRE")")
expect table-fields "$r" 1 'ci/goals.tsv:1: want 7 fields, got 6' G-A-ONE
r=$(new_repo "$(row G-A-ONE sweep all - "$OK" "$OKRE" -)")
expect table-gate "$r" 1 "unknown gate 'sweep'" G-A-ONE
r=$(new_repo "$(row G-A-ONE lint some - "$OK" "$OKRE" -)")
expect table-tier "$r" 1 "unknown tier 'some'" G-A-ONE
r=$(new_repo "$(row G-A-ONE lint all - "$OK" '^a: [0-9]+ items$' -)")
expect table-group "$r" 1 'has 0 groups, want 1' G-A-ONE
r=$(new_repo "$(row G-A-ONE lint all - "$OK" '^a: (([0-9]+)) items$' -)")
expect table-groups "$r" 1 'has 2 groups, want 1' G-A-ONE
r=$(new_repo "$(row G-A-ONE lint all - "$OK" "$OKRE" -)" "$(row G-A-ONE checks all - "$OK" "$OKRE" -)")
expect table-disagree "$r" 1 'G-A-ONE: gates, tier or tools differ from line 1' G-A-ONE
r=$(new_repo "$(row G-A-ONE lint all - "sh -c 'echo a: 1 items, 0 bad'" "$OKRE" -)")
expect shell-refused "$r" 1 'a shell command line' G-A-ONE
r=$(new_repo "$(row G-A-ONE plan:plans/p.md all - "$OK" "$OKRE" -)")
expect plan-gate "$r" 0 '^goal G-A-ONE: pass' G-A-ONE

r=$(new_repo "$(row G-A-ONE lint all - "say 1 'lint ran'" "$OKRE" -)" \
  "$(row G-A-PRE lint,prepush all - "$OK" "$OKRE" -)" "$(row G-A-TWO checks all - "say 1 'job ran'" "$OKRE" -)")
expect prepush-gate "$r" 0 '^goal G-A-PRE: pass \(1 checks\)$' --prepush
cases=$((cases + 1))
if ! out=$(cd "$r" && python3 -B scripts/goals.py --prepush 2>&1) || grep -qE '^goal G-A-(ONE|TWO)' <<< "$out"; then
  echo "FAIL prepush-gate-only: --prepush failed or ran a goal without the gate prepush" >&2; failed=$((failed + 1))
fi
expect prepush-named "$r" 1 '^goal G-A-ONE: FAIL' --prepush G-A-ONE
r=$(new_repo "$(row G-A-ONE lint all - "$OK" "$OKRE" -)")
expect prepush-none "$r" 1 '^goals: no goal has the gate prepush$' --prepush

r=$(new_repo "$(row G-A-ZERO lint all - "say 0 'a: 0 items, 0 bad'" "$OKRE" -)")
expect zero-count "$r" 1 'it examined nothing' G-A-ZERO
r=$(new_repo "$(row G-A-EXIT lint all - "say 1 'a: 3 items, 0 bad'" "$OKRE" -)")
expect exit-1 "$r" 1 '\(exit 1\)$' G-A-EXIT
r=$(new_repo "$(row G-A-LAST lint all - "say 0 'a: 3 items, 0 bad' 'later'" "$OKRE" -)")
expect last-line "$r" 1 "got 'later'" G-A-LAST
r=$(new_repo "$(row G-A-NONE lint all - "say 0" "$OKRE" -)")
expect empty-output "$r" 1 "got ''" G-A-NONE
expect empty-output-details "$r" 1 '^      \| \(no output\)$' G-A-NONE
r=$(new_repo "$(row G-A-PICK lint all - "say 0 noise 'bad: x' 'a: 3 items, 1 bad'" "$OKRE" '^bad: ')")
expect details-picked "$r" 1 '^      \| bad: x$' G-A-PICK
cases=$((cases + 1))
if (cd "$r" && python3 -B scripts/goals.py G-A-PICK) | grep -q '| noise'; then
  echo "FAIL pick-lines: an unpicked line was printed" >&2; failed=$((failed + 1))
fi
r=$(new_repo "$(row G-A-PICK lint all - "say 0 noise 'a: 3 items, 1 bad'" "$OKRE" -)")
expect pick-none "$r" 1 '^      \| noise$' G-A-PICK
lines=$(for i in $(seq 1 45); do printf "'bad: %d' " "$i"; done)
r=$(new_repo "$(row G-A-MORE lint all - "say 0 $lines" "$OKRE" '^bad: ')")
expect details-more "$r" 1 '^      \| \.\.\. 5 more$' G-A-MORE

r=$(new_repo "$(row G-A-TWO lint all - "$OK" "$OKRE" -)" "$(row G-A-TWO lint all - "say 0 'a: 1 items, 2 bad'" "$OKRE" -)")
expect goal-fail "$r" 1 '^goal G-A-TWO: FAIL \(1 of 2 checks\)$' G-A-TWO
r=$(new_repo "$(row G-A-TWO lint all - "$OK" "$OKRE" -)" "$(row G-A-TWO lint all - "$OK" "$OKRE" -)")
expect goal-pass "$r" 0 '^goal G-A-TWO: pass \(2 checks\)$' G-A-TWO

r=$(new_repo "$(row G-A-NEED lint all no-such-tool "$OK" "$OKRE" -)")
expect need-missing "$r" 1 '^FAIL  need: no-such-tool missing$' G-A-NEED
expect skip-missing "$r" 1 '^goal G-A-NEED: skipped \(need no-such-tool\)$' --skip-missing G-A-NEED
r=$(new_repo "$(row G-A-NEED lint all broken "$OK" "$OKRE" -)")
expect tool-not-running "$r" 1 '^FAIL  need: broken missing$' G-A-NEED
r=$(new_repo "$(row G-A-MOD lint all py:no_such_module_x "$OK" "$OKRE" -)")
expect tools-module "$r" 1 '^FAIL  need: py:no_such_module_x missing$' G-A-MOD
r=$(new_repo "$(row G-A-FILE lint all file:build/x "$OK" "$OKRE" -)")
expect tools-file "$r" 1 '^FAIL  need: file:build/x missing$' G-A-FILE
r=$(new_repo "$(row G-A-ENV lint all env:OZ_TEST_X "$OK" "$OKRE" -)")
expect tools-env-unset "$r" 1 '^FAIL  need: env:OZ_TEST_X missing$' G-A-ENV
cases=$((cases + 1))
got=$(cd "$r" && OZ_TEST_X=1 python3 -B scripts/goals.py G-A-ENV 2>&1 || true)
if ! grep -qx 'goal G-A-ENV: pass (1 checks)' <<< "$got"; then echo "FAIL tools-env-set: $got" >&2; failed=$((failed + 1)); fi
r=$(new_repo "$(row G-A-PIN lint all pinned "$OK" "$OKRE" -)")
printf '#!/bin/sh\necho "tools: 3 checked, 1 mismatched"\n' > "$r/scripts/check-tools.sh"; chmod +x "$r/scripts/check-tools.sh"
expect tools-pinned-differs "$r" 1 '^goal G-A-PIN: skipped \(need pinned\)$' --skip-missing G-A-PIN
printf '#!/bin/sh\necho "tools: 3 checked, 0 mismatched"\n' > "$r/scripts/check-tools.sh"
expect tools-pinned "$r" 0 '^goal G-A-PIN: pass' G-A-PIN
r=$(new_repo "$(row G-A-ONE lint all - "$OK" "$OKRE" -)" "$(row G-A-T2 lint2,checks all no-such-tool "$OK" "$OKRE" -)")
expect lint2-skip "$r" 0 '^goal G-A-T2: skipped \(need no-such-tool\)$' --lint
cases=$((cases + 1))
got=$(cd "$r" && GITHUB_ACTIONS=true python3 -B scripts/goals.py --skip-missing G-A-ONE 2>&1 || true)
if ! grep -q 'not for CI' <<< "$got"; then echo "FAIL ci-skip-refused: $got" >&2; failed=$((failed + 1)); fi
cases=$((cases + 1))
got=$(cd "$r" && GITHUB_ACTIONS=true python3 -B scripts/goals.py --lint 2>&1 || true)
if ! grep -qx 'tier 2: 1 goals, run by their jobs' <<< "$got" || grep -q 'G-A-T2: ' <<< "$got"; then
  echo "FAIL ci-tier2-left: $(tr '\n' ';' <<< "$got")" >&2; failed=$((failed + 1))
fi
r=$(new_repo "$(row G-A-T2 lint2 all no-such-tool "$OK" "$OKRE" -)")
expect all-skipped "$r" 1 '^goals: no goal passed$' --lint

r=$(new_repo "$(row G-A-M lint maintainer - "$OK" "$OKRE" -)" "$(row G-A-ONE lint all - "$OK" "$OKRE" -)")
expect maintainer-not-run "$r" 0 "^goal G-A-M: not run \(the maintainer's rule\)$" G-A-M G-A-ONE
cases=$((cases + 1))
got=$(cd "$r" && OZEN_MAINTAINER=1 python3 -B scripts/goals.py G-A-M 2>&1 || true)
if ! grep -qx 'goal G-A-M: pass (1 checks)' <<< "$got"; then echo "FAIL maintainer-runs: $got" >&2; failed=$((failed + 1)); fi
cases=$((cases + 1))
got=$(cd "$r" && GITHUB_ACTIONS=true GITHUB_REPOSITORY=atsuki-seo/Ozen GITHUB_EVENT_NAME=pull_request \
  python3 -B scripts/goals.py G-A-M G-A-ONE 2>&1 || true)
if ! grep -q 'not run' <<< "$got"; then echo "FAIL maintainer-pull-request: $got" >&2; failed=$((failed + 1)); fi
r=$(new_repo "$(row G-A-M lint maintainer - "$OK" "$OKRE" -)")
expect no-goal "$r" 1 '^goals: no goal passed$' G-A-M

r=$(new_repo "$(row G-A-CI checks all - "say 1 'never run here'" "$OKRE" -)")
head=$(git -C "$r" rev-parse HEAD)
printf '[{"databaseId": 7, "headSha": "%s", "status": "completed", "conclusion": "success", "event": "push"}]\n' "$head" > "$work/gh/runs.json"
printf '{"jobs": [{"name": "checks", "conclusion": "success"}]}\n' > "$work/gh/view.json"
printf 'G-A-CI pass\n' > "$work/gh/results.txt"
expect ci-result-read "$r" 0 '^ok    G-A-CI in CI job checks, run 7$' G-A-CI
expect ci-result-local "$r" 1 'never run here' --local G-A-CI
r=$(new_repo "$(row G-A-SPLIT oom-1,oom-2 all - "say 1 'never run here'" "$OKRE" -)")
printf '[{"databaseId": 7, "headSha": "%s", "status": "completed", "conclusion": "success", "event": "push"}]\n' \
  "$(git -C "$r" rev-parse HEAD)" > "$work/gh/runs.json"
printf 'G-A-SPLIT pass\n' > "$work/gh/results.txt"
printf '{"jobs": [{"name": "oom-1", "conclusion": "success"}, {"name": "oom-2", "conclusion": "success"}]}\n' > "$work/gh/view.json"
expect ci-result-every-job "$r" 0 '^ok    G-A-SPLIT in CI job oom-2, run 7$' G-A-SPLIT
printf '{"jobs": [{"name": "oom-1", "conclusion": "success"}, {"name": "oom-2", "conclusion": "failure"}]}\n' > "$work/gh/view.json"
expect ci-result-one-job-failed "$r" 1 '^FAIL  G-A-SPLIT runs in CI job oom-2, and no successful run' G-A-SPLIT
printf '[]\n' > "$work/gh/runs.json"
r=$(new_repo "$(row G-A-CI checks all - "say 1 'never run here'" "$OKRE" -)")
expect ci-result-none "$r" 1 'no successful run of it covers HEAD \(gh workflow run ci.yml, or --local\)$' G-A-CI

r=$(new_repo "$(row G-A-ONE lint all - "$OK" "$OKRE" -)")
rm "$r/scripts/base-tools.txt"
expect base-tool-file "$r" 1 'base-tools.txt missing' --lint
r=$(new_repo "$(row G-A-ONE lint all - "$OK" "$OKRE" -)")
printf 'no-such-base-tool\tx\n' > "$r/scripts/base-tools.txt"
expect base-tool-missing "$r" 1 '^need: base tool no-such-base-tool missing$' --lint

last_of() { (cd "$1" && shift && python3 -B scripts/goals.py "$@" 2>&1 | tail -n 1) || true; }
r=$(new_repo "$(row G-A-ONE lint all - "$OK" "$OKRE" -)" "$(row G-A-TWO checks all - "$OK" "$OKRE" -)")
got=$(last_of "$r" --lint)
cases=$((cases + 1))
if ! grep -qxE 'lint: 1 goals, [0-9]+ ms' <<< "$got"; then echo "FAIL lint-time-line: last line '$got'" >&2; failed=$((failed + 1)); fi
cases=$((cases + 1))
want="$(git -C "$r" rev-parse HEAD)"$'\n'"$got"
if [ "$(cat "$r/out/goals/lint-time.txt" 2>/dev/null)" != "$want" ]; then
  echo "FAIL lint-time-file: got '$(tr '\n' ';' 2>/dev/null < "$r/out/goals/lint-time.txt")', want '$(tr '\n' ';' <<< "$want")'" >&2
  failed=$((failed + 1))
fi
r=$(new_repo "$(row G-A-ONE lint all - "$OK" "$OKRE" -)" "$(row G-A-T2 lint2,checks all git "$OK" "$OKRE" -)" \
  "$(row G-A-T3 lint2,checks all no-such-tool "$OK" "$OKRE" -)" "$(row G-A-M lint maintainer - "$OK" "$OKRE" -)")
got=$(last_of "$r" --lint)
cases=$((cases + 1))
if ! grep -qxE 'lint: 2 goals, [0-9]+ ms' <<< "$got"; then echo "FAIL lint-time-lint2: last line '$got'" >&2; failed=$((failed + 1)); fi
got=$(GITHUB_ACTIONS=true last_of "$r" --lint)
cases=$((cases + 1))
if ! grep -qxE 'lint: 1 goals, [0-9]+ ms' <<< "$got"; then echo "FAIL lint-time-ci: last line '$got'" >&2; failed=$((failed + 1)); fi

# pl_repo ROW...: a repository where --push-local runs, with a lint goal, fake builds and fake self-tests
pl_repo() {
  local r
  r=$(new_repo "$(row G-A-LINT lint all - "$OK" "$OKRE" -)" "$@")
  cp "$here/goals.sh" "$r/scripts/"
  printf '#!/bin/sh\nexit 0\n' > "$r/scripts/build-configs.sh"
  cp "$here/core-configs.txt" "$r/scripts/"
  printf '#!/bin/sh\n. scripts/ci-env.sh\necho "skip: env $ENV" >&2\necho "selftests: 1 scripts, 0 without test, 0 without empty-input, 0 failed, 1 skipped"\n' \
    > "$r/scripts/check-selftests.sh"
  printf 'ENV="GA=${GITHUB_ACTIONS:-} CI=${CI:-} R=${GITHUB_REPOSITORY:-} E=${GITHUB_EVENT_NAME:-} OK=${OZEN_CI_SKIPS_OK:-} M=${OZEN_MAINTAINER:-} S=${OZEN_SIMULATE_CI:-}"\n' \
    > "$r/scripts/ci-env.sh"
  printf '#!/bin/sh\n. scripts/ci-env.sh\necho "env: $ENV"\necho "a: 1 items, 0 bad"\n[ "${GITHUB_ACTIONS:-}" != true ]\n' > "$r/scripts/not-in-ci.sh"
  printf '#!/bin/sh\n[ "$(head -n 1 out/goals/lint-time.txt 2>/dev/null)" = "$(git rev-parse HEAD)" ] || exit 1\necho "a: 1 items, 0 bad"\n' \
    > "$r/scripts/read-time.sh"
  chmod +x "$r/scripts/"*.sh
  printf 'fuzz ci.yml schedule\n' >> "$r/ci/jobs.txt"
  git -C "$r" add -A
  git -C "$r" -c user.name=t -c user.email=t@example.org commit -q -m scripts
  printf '%s\n' "$r"
}
r=$(pl_repo "$(row G-A-BUDGET checks all - scripts/read-time.sh "$OKRE" -)")
GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1 expect push-local-lint-budget "$r" 0 '^pass G-A-BUDGET$' --push-local
CIVARS='GA=true CI=true R=atsuki-seo/Ozen E=push OK=1 M=0 S='
r=$(pl_repo "$(row G-A-CIENV checks all - scripts/not-in-ci.sh "$OKRE" -)")
GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1 expect push-local-ci-env "$r" 1 '^FAIL G-A-CIENV$' --push-local
GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1 expect push-local-ci-vars "$r" 1 "^      \| env: $CIVARS\$" --push-local
GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1 expect push-local-selftest-vars "$r" 1 "^not run: self-test env of gate $CIVARS\$" --push-local
r=$(pl_repo "$(row G-A-TWO checks all - "$OK" "$OKRE" -)")
printf '#!/bin/sh\n[ "${GITHUB_ACTIONS:-}" != true ] || exit 1\necho "selftests: 1 scripts, 0 failed"\n' > "$r/scripts/check-selftests.sh"
git -C "$r" -c user.name=t -c user.email=t@example.org commit -q -am selftests
GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1 expect push-local-selftest-ci-fails "$r" 1 '^FAIL self-tests of gate$' --push-local
r=$(pl_repo "$(row G-A-M checks maintainer - "$OK" "$OKRE" -)")
GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1 expect push-local-contributor "$r" 0 "^not run: G-A-M \(the maintainer's rule\)\$" --push-local
r=$(pl_repo "$(row G-A-TWO checks all - "$OK" "$OKRE" -)" "$(row G-A-ML lint maintainer - "$OK" "$OKRE" -)")
GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1 expect push-local-lint-maintainer "$r" 0 "^not run: G-A-ML in the lint \(the maintainer's rule\)\$" --push-local
r=$(pl_repo "$(row G-A-NEED checks all no-such-tool "$OK" "$OKRE" -)")
GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1 expect push-local-skip "$r" 0 '^not run: G-A-NEED \(need no-such-tool\)$' --push-local
r=$(pl_repo "$(row G-A-TWO checks all - "$OK" "$OKRE" -)" "$(row G-A-T2 lint2,fuzz all git "say 1 'lint2 ran'" "$OKRE" -)")
GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1 expect push-local-lint2 "$r" 1 '^      \| lint2 ran$' --push-local
# The configurations built are those of the list, each with its compiler.
r=$(pl_repo "$(row G-A-TWO checks all - "$OK" "$OKRE" -)")
printf 'core-x-release\tno-such-cc\tc2x\ncore-y-release\tgit\tc2x\n' > "$r/scripts/core-configs.txt"
git -C "$r" -c user.name=t -c user.email=t@example.org commit -q -am configs
GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1 expect push-local-configs-cc "$r" 0 '^not run: build core-x-release \(need no-such-cc\)$' --push-local
GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1 expect push-local-configs-built "$r" 0 '^built core-y-release$' --push-local
printf '# none\n' > "$r/scripts/core-configs.txt"
git -C "$r" -c user.name=t -c user.email=t@example.org commit -q -am none
GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1 expect push-local-configs-empty "$r" 1 '^FAIL build: scripts/core-configs.txt: no configuration$' --push-local
# G-CORE-SPEED runs after the other goals and the self-tests, with none of them running beside it.
marks=$(mktemp -p "$work")
r=$(pl_repo "$(row G-CORE-SPEED checks all - "scripts/mark.sh speed" "$OKRE" -)" \
  "$(row G-A-SLOW checks all - "scripts/mark.sh slow" "$OKRE" -)")
printf '#!/bin/sh\necho "start $1" >> %s\nsleep 0.3\necho "end $1" >> %s\necho "a: 1 items, 0 bad"\n' "$marks" "$marks" \
  > "$r/scripts/mark.sh"
printf '#!/bin/sh\nscripts/mark.sh "selftests $2" >/dev/null\necho "selftests: 1 scripts, 0 failed"\n' > "$r/scripts/check-selftests.sh"
chmod +x "$r/scripts/mark.sh" "$r/scripts/check-selftests.sh"
git -C "$r" add -A
git -C "$r" -c user.name=t -c user.email=t@example.org commit -q -m marks
(cd "$r" && GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1 python3 -B scripts/goals.py --push-local >/dev/null 2>&1) || true
cases=$((cases + 1))
if [ "$(tail -n 2 "$marks" | tr '\n' ';')" != "start speed;end speed;" ]; then
  echo "FAIL push-local-speed-alone: the marks end '$(tr '\n' ';' < "$marks")'" >&2; failed=$((failed + 1))
fi

r=$(new_repo "")
expect empty-input "$r" 1 'ci/goals.tsv: no checks' --list

echo "test-goals: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
