#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail
unset OZEN_GOALS_LOCAL OZEN_MAINTAINER GITHUB_REPOSITORY GITHUB_EVENT_NAME

here=$(cd "$(dirname "$0")" && pwd)
goals="$here/goals.sh"

cases=0
failed=0

new_repo() {
  local dir
  dir=$(mktemp -d)
  git -C "$dir" init -q
  mkdir -p "$dir/plans"
  printf '%s\n' "$dir"
}

expect() {
  local name=$1 repo=$2 id=$3 want_last=$4 want_status=$5 got got_status
  cases=$((cases + 1))
  set +e
  got=$("$goals" --root "$repo" "$id" 2>/dev/null | tail -n 1)
  got_status=$?
  set -e
  if [ "$got" != "$want_last" ] || [ "$got_status" -ne "$want_status" ]; then
    echo "FAIL $name: got '$got' (status $got_status), want '$want_last' (status $want_status)" >&2
    failed=$((failed + 1))
  fi
  rm -rf "$repo"
}

licenses() {
  printf 'Permission is hereby granted, free of charge\nCopyright (c) 2026 atsuki.seo\n' > "$1/LICENSE-MIT"
  printf 'Version 2.0, January 2004\n' > "$1/LICENSE-APACHE"
  printf 'Attribution 4.0 International\n' > "$1/LICENSE-CC-BY-4.0"
  git -C "$1" add LICENSE-MIT LICENSE-APACHE LICENSE-CC-BY-4.0
}

r=$(new_repo); licenses "$r"
expect license-good "$r" G-REPO-LICENSE-TEXT "goal G-REPO-LICENSE-TEXT: pass (5 checks)" 0

r=$(new_repo); licenses "$r"; printf 'Copyright (c) <year> <copyright holders>\n' >> "$r/LICENSE-MIT"
expect license-placeholder "$r" G-REPO-LICENSE-TEXT "goal G-REPO-LICENSE-TEXT: FAIL (1 of 5 checks)" 1

claude_md() {
  printf '%s\n' "$2" > "$1/CLAUDE.md"
}

r=$(new_repo); claude_md "$r" 'Documents under docs/ are written in English, not Japanese.'
expect claudemd-good "$r" G-REPO-CLAUDEMD "goal G-REPO-CLAUDEMD: pass (2 checks)" 0

r=$(new_repo); claude_md "$r" 'Documents are written in English, not Japanese.'
expect claudemd-no-docs-rule "$r" G-REPO-CLAUDEMD "goal G-REPO-CLAUDEMD: FAIL (1 of 2 checks)" 1

r=$(new_repo)
expect claudemd-missing "$r" G-REPO-CLAUDEMD "goal G-REPO-CLAUDEMD: FAIL (2 of 2 checks)" 1

r=$(new_repo); claude_md "$r" 'Documents under docs/ are written in English, not Japanese.'
cases=$((cases + 1))
set +e
got=$("$goals" --root "$r" --summary G-REPO-LICENSE-TEXT G-REPO-CLAUDEMD 2>&1)
got_status=$?
set -e
if [ "$got" != "$(printf 'G-REPO-LICENSE-TEXT fail\nG-REPO-CLAUDEMD pass')" ] || [ "$got_status" -ne 1 ]; then
  echo "FAIL summary: got '$got' (status $got_status)" >&2
  failed=$((failed + 1))
fi
rm -rf "$r"

# The addresses in tracked files (S1659-S1662). LIST, when given, replaces the list of allowed addresses.
noreply_case() {
  local name=$1 global=$2 local_email=$3 actions=$4 file=$5 want=$6 want_status=$7 r home got got_status
  cases=$((cases + 1))
  r=$(new_repo)
  home=$(mktemp -d)
  allowed_list "$r" "${8-}"
  printf '%s\n' "$file" > "$r/notes.txt"
  git -C "$r" add notes.txt
  git -C "$r" -c user.name=t -c user.email=146819854+atsuki-seo@users.noreply.github.com commit -q -m base
  [ -z "$local_email" ] || git -C "$r" config --local user.email "$local_email"
  [ -z "$global" ] || HOME="$home" git config --global user.email "$global"
  set +e
  got=$(HOME="$home" GIT_CONFIG_NOSYSTEM=1 GITHUB_ACTIONS="$actions" "$goals" --root "$r" G-REPO-NOREPLY 2>&1)
  got_status=$?
  set -e
  if ! grep -qE "$want" <<< "$got" || [ "$got_status" -ne "$want_status" ]; then
    echo "FAIL $name: got '$(tr '\n' ';' <<< "$got")' (status $got_status)" >&2
    failed=$((failed + 1))
  fi
  rm -rf "$r" "$home"
}

allowed_list() {
  mkdir -p "$1/scripts"
  if [ -n "$2" ]; then printf '%s\n' "$2" > "$1/scripts/email-allowed.txt"; else cp "$here/email-allowed.txt" "$1/scripts/"; fi
}

nr=146819854+atsuki-seo@users.noreply.github.com
other=me@personal; other=$other.test
noreply_case noreply-no-global "" "$nr" "" "notes" '^ok    addresses in tracked files: 0 found, all allowed$' 0
noreply_case noreply-global-is-noreply "$nr" "$nr" "" "notes $nr" '^ok    addresses in tracked files: 1 found, all allowed$' 0
noreply_case noreply-actions-no-local "" "" true "notes" '^skip  local user.email' 0
noreply_case email-not-allowed "" "$nr" "" "write to $other" "^FAIL  address not allowed: notes.txt:1:$other\$" 1
noreply_case email-allowed "" "$nr" "" "write to t@example.org or noreply@github.com" \
  '^ok    addresses in tracked files: 2 found, all allowed$' 0
noreply_case email-no-global-config "me@example.org" "$nr" "" "write to me@example.org" \
  '^ok    addresses in tracked files: 1 found, all allowed$' 0
noreply_case email-list-no-reason "" "$nr" "" "notes" '^FAIL  lines of scripts/email-allowed.txt: got .*:1: want REGEX<TAB>REASON' 1 \
  '[A-Za-z]+@example\.org'
noreply_case email-list-partial "" "$nr" "" "write to me@example.org" '^FAIL  address not allowed: notes.txt:1:me@example.org$' 1 \
  "$(printf 'example\\.org\ta part of an address')"
noreply_case email-empty-list "" "$nr" "" "notes" '^FAIL  allowed addresses: ' 1 '# REGEX<TAB>REASON'
bad_list=$(printf '(broken\ta line that is no regular expression\n[A-Za-z0-9._%%+-]+@example\\.org\texamples')
noreply_case email-list-bad-regex "" "$nr" "" "notes" \
  '^FAIL  lines of scripts/email-allowed.txt: got .*:1: not an extended regular expression' 1 "$bad_list"
noreply_case email-list-bad-regex-addresses "" "$nr" "" "write to $other" '^FAIL  address' 1 "$bad_list"

noreply_run() {
  local name=$1 r=$2 want=$3 want_status=$4 got got_status
  cases=$((cases + 1))
  set +e
  got=$(HOME=$(mktemp -d) GIT_CONFIG_NOSYSTEM=1 GITHUB_ACTIONS= "$goals" --root "$r" G-REPO-NOREPLY 2>&1)
  got_status=$?
  set -e
  if ! grep -qE "$want" <<< "$got" || [ "$got_status" -ne "$want_status" ]; then
    echo "FAIL $name: got '$(tr '\n' ';' <<< "$got")' (status $got_status)" >&2
    failed=$((failed + 1))
  fi
  rm -rf "$r"
}

r=$(new_repo); git -C "$r" config --local user.email "$nr"
printf 'notes\n' > "$r/notes.txt"; git -C "$r" add notes.txt
git -C "$r" -c user.name=t -c user.email=$nr commit -q -m base
noreply_run email-no-list "$r" '^FAIL  allowed addresses: ' 1

r=$(new_repo); allowed_list "$r" ""; git -C "$r" config --local user.email "$nr"
git -C "$r" -c user.name=t -c user.email=$nr commit -q --allow-empty -m base
noreply_run email-no-files "$r" '^FAIL  tracked files: ' 1

r=$(new_repo); allowed_list "$r" ""; git -C "$r" config --local user.email "$nr"
printf 'notes\n' > "$r/notes.txt"; git -C "$r" add notes.txt
git -C "$r" -c user.name=t -c user.email=$nr commit -q -m base
git -C "$r" -c user.name=t -c user.email="$other" tag -a v1 -m v1
noreply_run tagger-not-allowed "$r" "^FAIL  annotated tags with a tagger not allowed: got '$other ', want ''\$" 1

r=$(new_repo); allowed_list "$r" ""; git -C "$r" config --local user.email "$nr"
printf 'notes\n' > "$r/notes.txt"; git -C "$r" add notes.txt
git -C "$r" -c user.name=t -c user.email=$nr commit -q -m base
git -C "$r" -c user.name=t -c user.email=$nr tag -a v1 -m v1
git -C "$r" tag v2
noreply_run lightweight-tag "$r" "^ok    annotated tags with a tagger not allowed: \$" 0

cases=$((cases + 1))
r=$(new_repo)
git -C "$r" -c user.name=t -c user.email=$nr commit -q --allow-empty -m base
set +e
got=$(HOME=$(mktemp -d) GIT_CONFIG_NOSYSTEM=1 GITHUB_ACTIONS= "$goals" --root "$r" G-REPO-NOREPLY 2>&1)
set -e
if ! grep -q '^FAIL  local user.email' <<< "$got"; then
  echo "FAIL noreply-local-missing: got '$(tr '\n' ';' <<< "$got")'" >&2
  failed=$((failed + 1))
fi
rm -rf "$r"

cases=$((cases + 1))
r=$(new_repo)
git -C "$r" -c user.name=t -c user.email=$nr commit -q --allow-empty -m base
git -C "$r" config --local user.email "$other"
set +e
got=$(HOME=$(mktemp -d) GIT_CONFIG_NOSYSTEM=1 GITHUB_ACTIONS=true "$goals" --root "$r" G-REPO-NOREPLY 2>&1)
set -e
if ! grep -q '^FAIL  local user.email not allowed' <<< "$got"; then
  echo "FAIL noreply-actions-other-local: got '$(tr '\n' ';' <<< "$got")'" >&2
  failed=$((failed + 1))
fi
rm -rf "$r"

tier_case() {
  local name=$1 email=$2 maint=$3 want=$4 r got
  cases=$((cases + 1))
  r=$(new_repo); allowed_list "$r" ""
  git -C "$r" -c user.name=t -c user.email=$nr commit -q --allow-empty -m base
  git -C "$r" config --local user.email "$email"
  set +e
  got=$(HOME=$(mktemp -d) GIT_CONFIG_NOSYSTEM=1 GITHUB_ACTIONS= OZEN_MAINTAINER=$maint "$goals" --root "$r" G-REPO-NOREPLY G-REPO-SEPARATION 2>&1)
  set -e
  if ! grep -qE "$want" <<< "$got"; then
    echo "FAIL $name: got '$(tr '\n' ';' <<< "$got")'" >&2
    failed=$((failed + 1))
  fi
  rm -rf "$r"
}
tier_case contributor-other-noreply 12345+someone@users.noreply.github.com "" '^ok    local user\.email not allowed: $'
tier_case contributor-separation-not-run 12345+someone@users.noreply.github.com "" "^goal G-REPO-SEPARATION: not run \(the maintainer's rule\)$"
tier_case maintainer-other-noreply 12345+someone@users.noreply.github.com 1 '^FAIL  local user\.email of the maintainer: '
tier_case maintainer-own-noreply "$nr" 1 '^ok    local user\.email of the maintainer: '
tier_case maintainer-separation-runs "$nr" 1 '^== G-REPO-SEPARATION$'

ci_repo() {
  local r
  r=$(new_repo); licenses "$r"
  mkdir -p "$r/ci"
  printf 'linux ci.yml push\nwasm ci.yml push\nagents agents.yml push\npublish release.yml tag\n' > "$r/ci/jobs.txt"
  printf 'linux G-REPO-LICENSE-TEXT\n' > "$r/ci/goals.txt"
  git -C "$r" add -A
  git -C "$r" -c user.name=t -c user.email=t@example.org commit -q -m base
  printf '%s\n' "$r"
}

fake_gh() {
  local bin
  bin=$(mktemp -d)
  cat > "$bin/gh" <<'SH'
#!/usr/bin/env bash
case "$1 $2" in
  "run list")
    while [ $# -gt 0 ]; do [ "$1" = --workflow ] && wf=$2; shift; done
    [ "${wf:-}" = "${FAKE_WORKFLOW:-ci.yml}" ] && [ -n "${FAKE_SHA:-}" ] &&
      printf '%s\n' "${FAKE_RUNS:-$FAKE_SHA 42 ${FAKE_CONCLUSION:-success} ${FAKE_EVENT:-push}}" ;;
  "run view") echo "${FAKE_JOBS:-linux success}" ;;
  "run download")
    id=$3
    while [ $# -gt 0 ]; do case $1 in -D) dir=$2 ;; -n) name=$2 ;; esac; shift; done
    [ "$id" = "${FAKE_RESULT_ID:-$id}" ] || exit 1
    mkdir -p "$dir" && printf '%s\n' "$FAKE_RESULTS" > "$dir/${name#goals-}.txt" ;;
esac
SH
  chmod +x "$bin/gh"
  printf '%s\n' "$bin"
}

ci_expect() {
  local name=$1 repo=$2 want_last=$3 want_status=$4 got got_status
  shift 4
  cases=$((cases + 1))
  set +e
  got=$(env -u GITHUB_ACTIONS PATH="$gh_bin:$PATH" FAKE_SHA="$(git -C "$repo" rev-parse HEAD)" "$@" \
    "$goals" --root "$repo" G-REPO-LICENSE-TEXT 2>/dev/null | tail -n 1)
  got_status=$?
  set -e
  if [ "$got" != "$want_last" ] || [ "$got_status" -ne "$want_status" ]; then
    echo "FAIL $name: got '$got' (status $got_status), want '$want_last' (status $want_status)" >&2
    failed=$((failed + 1))
  fi
  rm -rf "$repo"
}

gh_bin=$(fake_gh)

r=$(ci_repo)
ci_expect ci-goal-reads-ci "$r" "goal G-REPO-LICENSE-TEXT: pass (1 checks)" 0 FAKE_RESULTS="G-REPO-LICENSE-TEXT pass"

r=$(ci_repo)
ci_expect ci-goal-failed-in-ci "$r" "goal G-REPO-LICENSE-TEXT: FAIL (1 of 1 checks)" 1 FAKE_RESULTS="G-REPO-LICENSE-TEXT fail"

r=$(ci_repo)
ci_expect ci-goal-job-failed "$r" "goal G-REPO-LICENSE-TEXT: FAIL (1 of 1 checks)" 1 FAKE_RESULTS="G-REPO-LICENSE-TEXT pass" FAKE_JOBS="linux failure"

r=$(ci_repo)
ci_expect ci-goal-no-run "$r" "goal G-REPO-LICENSE-TEXT: FAIL (1 of 1 checks)" 1 FAKE_RESULTS="G-REPO-LICENSE-TEXT pass" FAKE_SHA=

on_job() {
  sed -i "s/^linux /$2 /" "$1/ci/goals.txt"
  git -C "$1" -c user.name=t -c user.email=t@example.org commit -q -am "on $2"
}

r=$(ci_repo); on_job "$r" agents
ci_expect ci-goal-agents "$r" "goal G-REPO-LICENSE-TEXT: pass (1 checks)" 0 FAKE_RESULTS="G-REPO-LICENSE-TEXT pass" \
  FAKE_WORKFLOW=agents.yml FAKE_JOBS="agents success"

r=$(ci_repo); on_job "$r" agents
ci_expect ci-goal-agents-not-push "$r" "goal G-REPO-LICENSE-TEXT: FAIL (1 of 1 checks)" 1 FAKE_RESULTS="G-REPO-LICENSE-TEXT pass" \
  FAKE_WORKFLOW=agents.yml FAKE_JOBS="agents success" FAKE_EVENT=workflow_dispatch

r=$(ci_repo); on_job "$r" agents
ci_expect ci-goal-agents-ci-run "$r" "goal G-REPO-LICENSE-TEXT: FAIL (1 of 1 checks)" 1 FAKE_RESULTS="G-REPO-LICENSE-TEXT pass" \
  FAKE_JOBS="agents success"

r=$(ci_repo); on_job "$r" publish
ci_expect ci-goal-publish "$r" "goal G-REPO-LICENSE-TEXT: pass (1 checks)" 0 FAKE_RESULTS="G-REPO-LICENSE-TEXT pass" \
  FAKE_WORKFLOW=release.yml FAKE_JOBS="publish success" FAKE_SHA=0123456789abcdef0123456789abcdef01234567

r=$(ci_repo); on_job "$r" agents
ci_expect ci-goal-agents-older-commit "$r" "goal G-REPO-LICENSE-TEXT: FAIL (1 of 1 checks)" 1 FAKE_RESULTS="G-REPO-LICENSE-TEXT pass" \
  FAKE_WORKFLOW=agents.yml FAKE_JOBS="agents success" FAKE_SHA="$(git -C "$r" rev-parse HEAD~1)"

r=$(ci_repo); on_job "$r" publish
ci_expect ci-goal-publish-newest "$r" "goal G-REPO-LICENSE-TEXT: pass (1 checks)" 0 FAKE_RESULTS="G-REPO-LICENSE-TEXT pass" \
  FAKE_WORKFLOW=release.yml FAKE_JOBS="publish success" FAKE_RESULT_ID=44 \
  FAKE_RUNS="$(printf 'a 45 failure push\nb 44 success push\nc 43 success push')"

r=$(ci_repo); on_job "$r" publish
ci_expect ci-goal-publish-failed "$r" "goal G-REPO-LICENSE-TEXT: FAIL (1 of 1 checks)" 1 FAKE_RESULTS="G-REPO-LICENSE-TEXT pass" \
  FAKE_WORKFLOW=release.yml FAKE_JOBS="publish success" FAKE_SHA=0123456789abcdef0123456789abcdef01234567 FAKE_CONCLUSION=failure

r=$(ci_repo)
printf 'changed\n' >> "$r/LICENSE-APACHE"
git -C "$r" -c user.name=t -c user.email=t@example.org commit -q -am later
cases=$((cases + 1))
set +e
got=$(env -u GITHUB_ACTIONS PATH="$gh_bin:$PATH" FAKE_SHA="$(git -C "$r" rev-parse HEAD~1)" FAKE_RESULTS="G-REPO-LICENSE-TEXT pass" \
  "$goals" --root "$r" G-REPO-LICENSE-TEXT 2>/dev/null | tail -n 1)
set -e
[ "$got" = "goal G-REPO-LICENSE-TEXT: FAIL (1 of 1 checks)" ] || { echo "FAIL ci-goal-run-behind-head: got '$got'" >&2; failed=$((failed + 1)); }
rm -rf "$r"

r=$(ci_repo)
cases=$((cases + 1))
set +e
got=$(env -u GITHUB_ACTIONS PATH="$gh_bin:$PATH" "$goals" --root "$r" --local G-REPO-LICENSE-TEXT 2>/dev/null | tail -n 1)
set -e
[ "$got" = "goal G-REPO-LICENSE-TEXT: pass (5 checks)" ] || { echo "FAIL ci-goal-local: got '$got'" >&2; failed=$((failed + 1)); }
rm -rf "$r"

r=$(ci_repo)
cases=$((cases + 1))
set +e
got=$(GITHUB_ACTIONS=true "$goals" --root "$r" G-REPO-LICENSE-TEXT 2>/dev/null | tail -n 1)
set -e
[ "$got" = "goal G-REPO-LICENSE-TEXT: pass (5 checks)" ] || { echo "FAIL ci-goal-in-actions: got '$got'" >&2; failed=$((failed + 1)); }
rm -rf "$r"

r=$(ci_repo)
cases=$((cases + 1))
set +e
"$goals" --root "$r" --job linux >/dev/null 2>&1
got_status=$?
set -e
got=$(cat "$r/out/goals/linux.txt" 2>/dev/null || true)
[ "$got" = "G-REPO-LICENSE-TEXT pass" ] && [ "$got_status" -eq 0 ] ||
  { echo "FAIL ci-job-results: got '$got' (status $got_status)" >&2; failed=$((failed + 1)); }
rm -rf "$r"

r=$(ci_repo)
printf 'Copyright (c) <year> <copyright holders>\n' >> "$r/LICENSE-MIT"
cases=$((cases + 1))
set +e
"$goals" --root "$r" --job linux >/dev/null 2>&1
got_status=$?
set -e
got=$(cat "$r/out/goals/linux.txt" 2>/dev/null || true)
[ "$got" = "G-REPO-LICENSE-TEXT fail" ] && [ "$got_status" -eq 1 ] ||
  { echo "FAIL ci-job-results-fail: got '$got' (status $got_status)" >&2; failed=$((failed + 1)); }
rm -rf "$r"

r=$(ci_repo)
cases=$((cases + 1))
set +e
"$goals" --root "$r" --job nojob >/dev/null 2>&1
got_status=$?
set -e
[ "$got_status" -eq 2 ] || { echo "FAIL ci-job-unknown: status $got_status" >&2; failed=$((failed + 1)); }
rm -rf "$r" "$gh_bin"

r=$(ci_repo); mkdir -p "$r/scripts"
printf '# comment\n' > "$r/scripts/lint.txt"
cases=$((cases + 1))
set +e
lint_out=$("$goals" --root "$r" --lint 2>/dev/null)
lint_status=$?
"$goals" --root "$r" --job wasm >/dev/null 2>&1
job_status=$?
set -e
[ -z "$lint_out" ] && [ "$lint_status" -ne 0 ] && [ "$job_status" -ne 0 ] ||
  { echo "FAIL empty-input: lint '$lint_out' (status $lint_status), job wasm (status $job_status)" >&2; failed=$((failed + 1)); }
rm -rf "$r"

r=$(new_repo)
expect unknown-goal "$r" G-NO-SUCH-GOAL "" 2

lint_expect() {
  local name=$1 repo=$2 want=$3 want_status=$4 got got_status
  cases=$((cases + 1))
  set +e
  got=$("$goals" --root "$repo" --summary --lint 2>/dev/null | tr '\n' ' ')
  got_status=$?
  set -e
  if [ "$got" != "$want" ] || [ "$got_status" -ne "$want_status" ]; then
    echo "FAIL $name: got '$got' (status $got_status), want '$want' (status $want_status)" >&2
    failed=$((failed + 1))
  fi
  rm -rf "$repo"
}

r=$(new_repo); licenses "$r"; mkdir -p "$r/scripts"
printf '# comment\nG-REPO-LICENSE-TEXT\n' > "$r/scripts/lint.txt"
lint_expect lint-runs-listed "$r" "G-REPO-LICENSE-TEXT pass " 0

r=$(new_repo); licenses "$r"; mkdir -p "$r/scripts"
printf 'G-REPO-LICENSE-TEXT\n' > "$r/scripts/lint.txt"
printf 'Copyright (c) <year> <copyright holders>\n' >> "$r/LICENSE-MIT"
lint_expect lint-fails "$r" "G-REPO-LICENSE-TEXT fail " 1

r=$(ci_repo); mkdir -p "$r/scripts"
printf 'G-REPO-LICENSE-TEXT\n' > "$r/scripts/lint.txt"
PATH="$(mktemp -d):$PATH" lint_expect lint-runs-locally "$r" "G-REPO-LICENSE-TEXT pass " 0

# Zero counts, want_grep0 and the tool declarations (S1521-S1529, S1533, S1534).
env_expect() {
  local name=$1 repo=$2 id=$3 want_last=$4 want_status=$5 want_line=${6:-} got got_status
  shift 6
  cases=$((cases + 1))
  git -C "$repo" add -A
  set +e
  got=$(env "$@" "$goals" --root "$repo" --local "$id" 2>/dev/null)
  got_status=$?
  set -e
  if [ "$(tail -n 1 <<< "$got")" != "$want_last" ] || [ "$got_status" -ne "$want_status" ] ||
     { [ -n "$want_line" ] && ! grep -qxF -- "$want_line" <<< "$got"; } ||
     { [ -n "$not_line" ] && grep -qxF -- "$not_line" <<< "$got"; }; then
    echo "FAIL $name: got '$(tr '\n' ';' <<< "$got")' (status $got_status), want '$want_last' (status $want_status)${want_line:+ and the line '$want_line'}${not_line:+ without the line '$not_line'}" >&2
    failed=$((failed + 1))
  fi
  not_line=
  rm -rf "$repo"
}
not_line=

fake() {
  mkdir -p "$(dirname "$1/$2")"
  printf '#!/bin/sh\n%s\n' "$3" > "$1/$2"
  chmod +x "$1/$2"
}

# A PATH that holds every command of PATH but the ones named.
path_without() {
  local bin d f b
  bin=$(mktemp -d)
  for d in ${PATH//:/ }; do
    for f in "$d"/*; do
      b=${f##*/}
      [ -x "$f" ] && [ ! -e "$bin/$b" ] || continue
      case " $* " in *" $b "*) continue ;; esac
      ln -s "$f" "$bin/$b"
    done
  done
  printf '%s\n' "$bin"
}

r=$(new_repo); mkdir -p "$r/core" "$r/cli"; echo 'int a;' > "$r/core/a.c"; echo 'int b;' > "$r/cli/b.c"
env_expect grep0-clean "$r" G-CORE-NOINT128 "goal G-CORE-NOINT128: pass (1 checks)" 0 "" X=1

r=$(new_repo); mkdir -p "$r/core"; echo 'int a;' > "$r/core/a.c"
env_expect grep0-unmatched-pathspec "$r" G-CORE-NOINT128 "goal G-CORE-NOINT128: FAIL (1 of 1 checks)" 1 "" X=1

r=$(new_repo); mkdir -p "$r/core" "$r/cli"; echo '__int128 a;' > "$r/core/a.c"; echo 'int b;' > "$r/cli/b.c"
env_expect grep0-match "$r" G-CORE-NOINT128 "goal G-CORE-NOINT128: FAIL (1 of 1 checks)" 1 "" X=1

third_party() {
  mkdir -p "$1/scripts"
  for i in $(seq 1 19); do echo "vendor$i"; done > "$1/scripts/rc-third-party.txt"
  echo "$2" >> "$1/scripts/rc-third-party.txt"
  echo 'plain text' > "$1/notes.txt"
}
r=$(new_repo); third_party "$r" 'vendor20'
env_expect grep0-patterns-clean "$r" G-REPO-NO-THIRD-PARTY "goal G-REPO-NO-THIRD-PARTY: pass (2 checks)" 0 "" X=1

r=$(new_repo); third_party "$r" 'vendor20('
env_expect grep0-broken-pattern "$r" G-REPO-NO-THIRD-PARTY "goal G-REPO-NO-THIRD-PARTY: FAIL (1 of 2 checks)" 1 "" X=1

r=$(new_repo); mkdir -p "$r/tests/golden"
fake "$r" scripts/golden-entries.sh 'exit 0'
fake "$r" scripts/run-golden.sh 'echo "golden: 0 passed, 0 failed, 0 timed out"'
env_expect golden-empty "$r" G-CORE-GOLDEN "goal G-CORE-GOLDEN: FAIL (5 of 5 checks)" 1 "" X=1

r=$(new_repo)
fake "$r" scripts/check-spdx.sh '[ "${1:-}" = --list ] && exit 0; echo "spdx: 0 files checked, 0 missing, 0 wrong"'
env_expect spdx-empty "$r" G-REPO-SPDX "goal G-REPO-SPDX: FAIL (1 of 2 checks)" 1 "" X=1

r=$(new_repo)
mkdir -p "$r/scripts"
printf 'import sys\nprint("empty-parens: %%d sources, 0 found, 0 unlisted exceptions" %% (len([a for a in sys.argv[1:] if not a.startswith("-")]) - 2))\n' > "$r/scripts/check-test-names.py"
env_expect empty-parens-short "$r" G-DOCS-EMPTY-PARENS "goal G-DOCS-EMPTY-PARENS: FAIL (1 of 1 checks)" 1 "" X=1

r=$(new_repo)
mkdir -p "$r/scripts"
printf 'import sys\nif "--empty-parens" in sys.argv:\n    print("empty-parens: 3 sources, 0 found, 0 unlisted exceptions")\nelse:\n    print("names: 0 declarations, 0 bindings, 0 one-letter, 0 unlisted exceptions")\n' > "$r/scripts/check-test-names.py"
env_expect names-empty "$r" G-REPO-TEST-NAMES "goal G-REPO-TEST-NAMES: FAIL (1 of 2 checks)" 1 "" X=1

r=$(new_repo)
mkdir -p "$r/scripts"
printf 'print("severity: 0 examples, 0 mismatched; categories: 0 examples, 0 mismatched")\n' > "$r/scripts/check-severity-table.py"
env_expect severity-empty "$r" G-TYPE-SEVERITY-TABLE "goal G-TYPE-SEVERITY-TABLE: FAIL (1 of 1 checks)" 1 "" X=1

r=$(new_repo); mkdir -p "$r/core/src" "$r/scripts"; cp "$here/check-pure.sh" "$r/scripts/"; echo 'int f(void) { return 0; }' > "$r/core/src/a.c"
env_expect pure-without-libraries "$r" G-CORE-PURE "goal G-CORE-PURE: FAIL (2 of 2 checks)" 1 "" X=1

# G-CORE-PURE over the four configurations (S1908)
pure_repo() {
  local r c
  r=$(new_repo)
  mkdir -p "$r/core/src" "$r/scripts"
  cp "$here/check-pure.sh" "$here/core-libc-allowed.txt" "$r/scripts/"
  echo 'int f(void) { return 0; }' > "$r/core/src/a.c"
  for c in core-gcc-debug-san core-clang-debug-san core-gcc-release core-clang-release; do
    mkdir -p "$r/build/$c"
    gcc -c "$r/core/src/a.c" -o "$r/build/$c/a.o" && ar rcs "$r/build/$c/libozen.a" "$r/build/$c/a.o"
  done
  printf '%s\n' "$r"
}
r=$(pure_repo)
env_expect pure-four-configs-clean "$r" G-CORE-PURE "goal G-CORE-PURE: pass (2 checks)" 0 "" X=1
r=$(pure_repo)
printf '#include <stdio.h>\nvoid *h(void) { return fopen("x", "r"); }\n' > "$r/build/h.c"
gcc -c "$r/build/h.c" -o "$r/build/core-clang-debug-san/h.o" && ar rcs "$r/build/core-clang-debug-san/libozen.a" "$r/build/core-clang-debug-san/h.o"
env_expect pure-four-configs "$r" G-CORE-PURE "goal G-CORE-PURE: FAIL (1 of 2 checks)" 1 \
  "      | disallowed symbol: build/core-clang-debug-san/libozen.a: fopen" X=1
r=$(pure_repo); rm -f "$r/build/core-gcc-debug-san/libozen.a"
env_expect pure-config-missing "$r" G-CORE-PURE "goal G-CORE-PURE: FAIL (1 of 2 checks)" 1 "" X=1

r=$(new_repo); mkdir -p "$r/tests/golden/a/deep"; echo 'x' > "$r/tests/golden/a/one.ozen"; echo 'x' > "$r/tests/golden/a/deep/two.ozen"
fake "$r" build/core-gcc-debug-san/ozen_oom_test 'case "$*" in *deep/two.ozen*) n=0 ;; *) n=1 ;; esac; echo "oom: $# files, 3 points, $n failures"'
env_expect oom-every-depth "$r" G-CORE-OOM "goal G-CORE-OOM: pass (3 checks)" 0 "" X=1

r=$(new_repo); mkdir -p "$r/tests/golden/a"; echo 'x' > "$r/tests/golden/a/one.ozen"
fake "$r" build/core-gcc-debug-san/ozen_oom_test 'case ":$ASAN_OPTIONS:" in *:detect_stack_use_after_return=1:*verbosity=0:*) n=0 ;; *) n=1 ;; esac; echo "oom: $# files, 3 points, $n failures"'
env_expect oom-stack-return "$r" G-CORE-OOM "goal G-CORE-OOM: pass (3 checks)" 0 "" ASAN_OPTIONS=verbosity=0

no_node=$(path_without node)
r=$(new_repo)
env_expect need-tool-missing "$r" G-STD-PHRASES "goal G-STD-PHRASES: FAIL (1 of 1 checks)" 1 "FAIL  need: node missing" PATH="$no_node"
rm -rf "$no_node"

r=$(new_repo); no_yaml=$(mktemp -d); printf 'raise ImportError("hidden")\n' > "$no_yaml/yaml.py"
env_expect need-module-missing "$r" G-STD-LISTS "goal G-STD-LISTS: FAIL (1 of 1 checks)" 1 "FAIL  need: yaml missing" PYTHONPATH="$no_yaml"
rm -rf "$no_yaml"

rend_tests() {
  local r=$1 calls=$2 tests=$3 skipped=$4 i
  mkdir -p "$r/renderers/test" "$r/bin"
  for i in $(seq 1 "$calls"); do echo "test('t$i', () => {});"; done > "$r/renderers/test/a.test.mjs"
  echo "import test from 'node:test';" >> "$r/renderers/test/a.test.mjs"
  printf '#!/bin/sh\n[ -s build/definitions.json ] && f=0 || f=1\nprintf "# tests %s\\n# suites 0\\n# pass %s\\n# fail $f\\n# cancelled 0\\n# skipped %s\\n# todo 0\\n"\n' \
    "$tests" "$tests" "$skipped" > "$r/bin/node"
  chmod +x "$r/bin/node"
  fake "$r" build/core-gcc-release/ozen "echo '{\"definitions\": []}'"
}

r=$(new_repo); rend_tests "$r" 2 2 0
env_expect rend-tests-equal "$r" G-REND-TESTS "goal G-REND-TESTS: pass (4 checks)" 0 "" PATH="$r/bin:$PATH"

r=$(new_repo); rend_tests "$r" 3 2 0
env_expect rend-tests-fewer "$r" G-REND-TESTS "goal G-REND-TESTS: FAIL (1 of 4 checks)" 1 "" PATH="$r/bin:$PATH"

r=$(new_repo); rend_tests "$r" 2 3 0
env_expect rend-tests-more "$r" G-REND-TESTS "goal G-REND-TESTS: FAIL (1 of 4 checks)" 1 "" PATH="$r/bin:$PATH"

r=$(new_repo); rend_tests "$r" 2 2 0; rm "$r/build/core-gcc-release/ozen"
env_expect rend-tests-no-cli "$r" G-REND-TESTS "goal G-REND-TESTS: FAIL (1 of 4 checks)" 1 "" PATH="$r/bin:$PATH"

r=$(new_repo); rend_tests "$r" 0 0 0
env_expect rend-tests-none "$r" G-REND-TESTS "goal G-REND-TESTS: FAIL (2 of 4 checks)" 1 "" PATH="$r/bin:$PATH"

rend_loops() {
  local r=$1 tests=$2
  rend_tests "$r" 1 "$tests" 0
  cat >> "$r/renderers/test/a.test.mjs" <<'JS'
const cases = [
  { lang: 'ja', either: /[a]|b,c/ },
  { lang: 'en', either: 'x, y' },
  { lang: 'fr', either: "[" },
];
for (const lang of ['ja', 'en']) {
  test(`one in ${lang}`, () => {});
  test(`two in ${lang}`, () => { for (const x of [1, 2, 3]) {} });
}
for (const { lang, either } of cases) {
  test(`three in ${lang}`, () => {});
}
JS
}

r=$(new_repo); rend_loops "$r" 8
env_expect rend-tests-loops "$r" G-REND-TESTS "goal G-REND-TESTS: pass (4 checks)" 0 "" PATH="$r/bin:$PATH"

r=$(new_repo); rend_loops "$r" 8; printf 'for (const k of Object.keys({})) {\n  test(k, () => {});\n}\n' >> "$r/renderers/test/a.test.mjs"
env_expect rend-tests-loop-unknown "$r" G-REND-TESTS "goal G-REND-TESTS: FAIL (1 of 4 checks)" 1 "" PATH="$r/bin:$PATH"

r=$(new_repo); rend_tests "$r" 2 2 1
env_expect rend-tests-skipped "$r" G-REND-TESTS "goal G-REND-TESTS: FAIL (1 of 4 checks)" 1 "" PATH="$r/bin:$PATH"

frozen() {
  local r=$1 d
  for d in spec/vocab spec/schema spec/fixtures spec/samples spec/notes tools/vocabcheck tools/fct tools/std-from-vocab data/mext-fct-2023; do
    mkdir -p "$r/$d"
    echo "$d" > "$r/$d/a.txt"
  done
  mkdir -p "$r/scripts"
  git -C "$r" add -A
  { echo 'ran 1 skipped 0'; git -C "$r" ls-files -s; } > "$r/scripts/vocab-frozen.txt"
}

r=$(new_repo); frozen "$r"
env_expect frozen-same "$r" G-VOCAB-FROZEN "goal G-VOCAB-FROZEN: pass (2 checks)" 0 "" X=1

r=$(new_repo); frozen "$r"; echo 'spec/vocaB' > "$r/spec/vocab/a.txt"
env_expect frozen-byte-changed "$r" G-VOCAB-FROZEN "goal G-VOCAB-FROZEN: FAIL (1 of 2 checks)" 1 "" X=1

r=$(new_repo); mkdir -p "$r/scripts"; echo 'ran 1 skipped 0' > "$r/scripts/vocab-frozen.txt"
env_expect frozen-empty "$r" G-VOCAB-FROZEN "goal G-VOCAB-FROZEN: FAIL (1 of 2 checks)" 1 "" X=1

stubs=$(mktemp -d)
for m in yaml jsonschema openpyxl; do : > "$stubs/$m.py"; done

vocab_check() {
  local r=$1 ran=$2 skipped=$3 tests=$4 skips=$5 i
  mkdir -p "$r/scripts" "$r/tools/vocabcheck" "$r/tools/one"
  echo "ran $ran skipped $skipped" > "$r/scripts/vocab-frozen.txt"
  cat > "$r/tools/vocabcheck/vocabcheck.py" <<'PY'
import sys
print({"schema": "schema: 11 files, 0 errors",
       "check": "check: 0 errors, 2 warnings, 0 infos",
       "lists": "lists: 5 listed, 0 missing; values: 3 checked, 0 mismatched; relations: 2 listed, 0 mismatched",
       "sample": "sample: 0 errors; expectations: 4 checked, 0 failed"}[sys.argv[1]])
PY
  echo 'print("sources: 3 primary, 1 provisional, 0 missing fields, 0 quote mismatches, 0 provisional without search, 0 pdf in repo")' > "$r/tools/vocabcheck/sources.py"
  echo 'print("prior-work: 9 elements from 4 sources, 0 unmapped, 0 without page")' > "$r/tools/vocabcheck/priorwork.py"
  : > "$r/tools/__init__.py"
  : > "$r/tools/one/__init__.py"
  {
    echo 'import unittest'
    echo 'class One(unittest.TestCase):'
    for i in $(seq 1 "$tests"); do
      [ "$i" -gt "$skips" ] || echo '    @unittest.skip("absent")'
      echo "    def test_$i(self): pass"
    done
  } > "$r/tools/one/test_one.py"
}

r=$(new_repo); vocab_check "$r" 3 1 3 1
env_expect vocab-check-pass "$r" G-VOCAB-CHECK "goal G-VOCAB-CHECK: pass (9 checks)" 0 "" PYTHONPATH="$stubs"

r=$(new_repo); vocab_check "$r" 3 1 2 1
env_expect vocab-check-ran-less "$r" G-VOCAB-CHECK "goal G-VOCAB-CHECK: FAIL (1 of 9 checks)" 1 "" PYTHONPATH="$stubs"

r=$(new_repo); vocab_check "$r" 0 0 0 0
env_expect vocab-check-ran-zero "$r" G-VOCAB-CHECK "goal G-VOCAB-CHECK: FAIL (2 of 9 checks)" 1 "" PYTHONPATH="$stubs"

r=$(new_repo); vocab_check "$r" 3 1 3 2
env_expect vocab-check-skip-more "$r" G-VOCAB-CHECK "goal G-VOCAB-CHECK: FAIL (1 of 9 checks)" 1 "" PYTHONPATH="$stubs"
r=$(new_repo); mkdir -p "$r/scripts"
echo 'print("site-examples: 5 examples, 0 mismatched, 0 unmapped")' > "$r/scripts/check-site-examples.py"
fake "$r" bin/gh 'exit 1'
fake "$r" bin/node 'exit 0'
env_expect site-gh-fails "$r" G-DOCS-SITE "goal G-DOCS-SITE: pass (1 checks)" 0 "" PATH="$r/bin:$PATH"

r=$(new_repo); mkdir -p "$r/scripts"
echo 'print("oracle: 36 cases, 0 differ")' > "$r/scripts/es-oracle.py"
fake "$r" scripts/test-es-oracle.sh 'echo "test-es-oracle: 9 cases, 1 failed"; exit 1'
env_expect oracle-selftest-fails "$r" G-EST-ORACLE "goal G-EST-ORACLE: pass (2 checks)" 0 "" X=1

r=$(new_repo); mkdir -p "$r/scripts" "$r/tests/golden/a" "$r/samples/s"
: > "$r/tests/golden/a/a.out"; : > "$r/samples/s/expect.yaml"
cat > "$r/scripts/check-estimates-layer.py" <<'PY'
import os, sys
if "--make-variants" in sys.argv:
    os.makedirs(sys.argv[-1], exist_ok=True)
elif "--blank-input" in sys.argv:
    print("layer: 1 inputs, 0 differ, 0 skipped")
else:
    print("schedule codes: MAC001, SCH003, SCH005, SCH006, SCH007, SCH008, SCH009, SCH010, SCH011")
    print("layer: 1 inputs, 0 differ")
PY
fake "$r" scripts/build-plain.sh 'for d; do :; done; mkdir -p "$d"
printf "#!/bin/sh\necho \"a.ozen:1:1: warning EST008 a\"\necho \"result ok errors=0 warnings=1 infos=0\"\n" > "$d/ozen"
chmod +x "$d/ozen"'
fake "$r" scripts/test-check-estimates-layer.sh 'echo "test-check-estimates-layer: 47 cases, 1 failed"; exit 1'
env_expect layer-selftest-fails "$r" G-API-ESTIMATES-LAYER "goal G-API-ESTIMATES-LAYER: pass (13 checks)" 0 "" PYTHONPATH="$stubs"

rend_outputs() {
  local r=$1 inputs=$2
  mkdir -p "$r/tests/golden" "$r/samples" "$r/scripts" "$r/tests/samples" "$r/tools/htmlcheck" "$r/renderers/tools"
  if [ "$inputs" = yes ]; then
    mkdir -p "$r/tests/golden/a" "$r/samples/s"
    : > "$r/tests/golden/a/a.ozen"; : > "$r/samples/s/expect.yaml"
  fi
  : > "$r/renderers/tools/render-all.mjs"
  fake "$r" scripts/run-golden.sh 'out=$4; mkdir -p "$out"; for f in "$2"/*/*.ozen; do [ -f "$f" ] && : > "$out/$(basename "$f" .ozen).json"; done; exit 0'
  cat > "$r/tests/samples/check.py" <<'PY'
import os, sys
out, root = sys.argv[sys.argv.index("--save") + 1], sys.argv[-1]
os.makedirs(out, exist_ok=True)
for name in os.listdir(root):
    open(os.path.join(out, name + ".json"), "w").close()
PY
  cat > "$r/tools/htmlcheck/htmlcheck.py" <<'PY'
import os, sys
n = len([f for f in os.listdir(sys.argv[1]) if f.endswith(".html")]) if os.path.isdir(sys.argv[1]) else 0
print(f"html: {n} files, 0 not well-formed; gantt: 0 charts, 0 overlaps, 0 out of bounds; form: 0 inputs, 0 without label, 0 quantity without unit")
PY
  sed 's/^print.*/print(f"selfcontained: {n} files, 0 external references")/' "$r/tools/htmlcheck/htmlcheck.py" > "$r/tools/htmlcheck/selfcontained.py"
  fake "$r" bin/node 'while [ $# -gt 1 ]; do case $1 in --out) out=$2; shift ;; esac; shift; done
mkdir -p "$out"; n=0
for f in $(find "$1" -name "*.json"); do n=$((n + 1)); : > "$out/$(basename "$f" .json).ja.html"; done
echo "render-phrases: $n samples × 2 languages, 0 fallbacks, 0 fluent errors, 0 unresolved, 0 identifiers"'
}

r=$(new_repo); rend_outputs "$r" yes
env_expect outputs-own-inputs "$r" G-REND-OUTPUTS "goal G-REND-OUTPUTS: pass (3 checks)" 0 "" PATH="$r/bin:$PATH" PYTHONPATH="$stubs"

r=$(new_repo); rend_outputs "$r" no
mkdir -p "$r/build/results/json" "$r/build/results/html"; : > "$r/build/results/json/old.json"; : > "$r/build/results/html/old.ja.html"
env_expect outputs-stale-results "$r" G-REND-OUTPUTS "goal G-REND-OUTPUTS: FAIL (3 of 3 checks)" 1 "" PATH="$r/bin:$PATH" PYTHONPATH="$stubs"

r=$(new_repo); rend_outputs "$r" no
env_expect outputs-none "$r" G-REND-OUTPUTS "goal G-REND-OUTPUTS: FAIL (3 of 3 checks)" 1 "" PATH="$r/bin:$PATH" PYTHONPATH="$stubs"

rm -rf "$stubs"

registry() {
  local r=$1
  mkdir -p "$r/core/src"
  printf 'OZNI_DIAG(SYN001, SYN, badEscape, ERROR)\n' > "$r/core/src/diag_codes.def"
  git -C "$r" add -A && git -C "$r" -c user.name=t -c user.email=$nr commit -q -m codes
  printf 'OZNI_DIAG_LAYER(SYN, CHECK)\nOZNI_DIAG_LAYER(TYP, CHECK)\n' > "$r/core/src/diag_layers.def"
  git -C "$r" add -A && git -C "$r" -c user.name=t -c user.email=$nr commit -q -m layers
}

r=$(new_repo); registry "$r"
env_expect diag-layers-first-commit "$r" G-CORE-DIAG-APPEND "goal G-CORE-DIAG-APPEND: pass (2 checks)" 0 \
  "ok    deleted registry lines: 0 of 2" X=1

r=$(new_repo); registry "$r"; sed -i '/(TYP,/d' "$r/core/src/diag_layers.def"
git -C "$r" -c user.name=t -c user.email=$nr commit -qam "drop a row"
env_expect diag-layers-deleted-line "$r" G-CORE-DIAG-APPEND "goal G-CORE-DIAG-APPEND: FAIL (1 of 2 checks)" 1 \
  "FAIL  deleted registry lines: 1 of 3" X=1

r=$(new_repo); registry "$r"; sed -i 's/ERROR/WARNING/' "$r/core/src/diag_codes.def"
git -C "$r" -c user.name=t -c user.email=$nr commit -qam "change a row"
env_expect diag-codes-changed-line "$r" G-CORE-DIAG-APPEND "goal G-CORE-DIAG-APPEND: FAIL (1 of 2 checks)" 1 \
  "FAIL  deleted registry lines: 1 of 3" X=1

r=$(new_repo); registry "$r"; printf 'OZNI_DIAG_LAYER(LIN, CHECK)\n' >> "$r/core/src/diag_layers.def"
git -C "$r" -c user.name=t -c user.email=$nr commit -qam "add a row"
env_expect diag-layers-appended "$r" G-CORE-DIAG-APPEND "goal G-CORE-DIAG-APPEND: pass (2 checks)" 0 \
  "ok    deleted registry lines: 0 of 3" X=1

separate() {
  local r=$1
  mkdir -p "$r/core/src" "$r/cli/src" "$r/stdlib" "$r/scripts"
  cp "$here/check-estimates-separate.py" "$r/scripts/"
  printf 'int x;\n' > "$r/core/src/sema.c"
  printf 'static void heating(void);\nint hardness;\n' > "$r/core/src/estimate.c"
  printf 'int y;\n  heating(k, c);\n' > "$r/core/src/defcheck.c"
  printf 'int main(void) { return 0; }\n' > "$r/cli/src/main.c"
  printf 'ingredient Rice : Grain {}\n' > "$r/stdlib/a.ozen"
  printf '# FILE<TAB>TEXT<TAB>PLAN<TAB>REASON\ncore/src/defcheck.c\theating(k, c);\tC2\tthe check of the section moves\n' \
    > "$r/scripts/estimates-separate-exceptions.txt"
}

r=$(new_repo); separate "$r"
env_expect separate-pass "$r" G-CORE-ESTIMATES-SEPARATE "goal G-CORE-ESTIMATES-SEPARATE: pass (2 checks)" 0 "" X=1

r=$(new_repo); separate "$r"; printf 'int nominalCutSize;\n' >> "$r/cli/src/main.c"
env_expect separate-cli-match "$r" G-CORE-ESTIMATES-SEPARATE "goal G-CORE-ESTIMATES-SEPARATE: FAIL (1 of 2 checks)" 1 "" X=1

r=$(new_repo); separate "$r"; printf 'core/src/parse.c\theating\tC2\tgone\n' >> "$r/scripts/estimates-separate-exceptions.txt"
env_expect separate-stale "$r" G-CORE-ESTIMATES-SEPARATE "goal G-CORE-ESTIMATES-SEPARATE: FAIL (1 of 2 checks)" 1 "" X=1

r=$(new_repo); separate "$r"; printf '  heating(k, c);\n' >> "$r/core/src/defcheck.c"
env_expect separate-duplicated "$r" G-CORE-ESTIMATES-SEPARATE "goal G-CORE-ESTIMATES-SEPARATE: FAIL (1 of 2 checks)" 1 "" X=1

r=$(new_repo); separate "$r"; tail -n 1 "$r/scripts/estimates-separate-exceptions.txt" >> "$r/scripts/estimates-separate-exceptions.txt"
env_expect separate-listed-twice "$r" G-CORE-ESTIMATES-SEPARATE "goal G-CORE-ESTIMATES-SEPARATE: FAIL (1 of 2 checks)" 1 "" X=1

r=$(new_repo); separate "$r"; sed -i 's/\tC2\t/\tA\t/' "$r/scripts/estimates-separate-exceptions.txt"
env_expect separate-no-plan "$r" G-CORE-ESTIMATES-SEPARATE "goal G-CORE-ESTIMATES-SEPARATE: FAIL (1 of 2 checks)" 1 "" X=1

r=$(new_repo); separate "$r"; sed -i 's/\tC2\t.*/\tC2\t/' "$r/scripts/estimates-separate-exceptions.txt"
env_expect separate-no-reason "$r" G-CORE-ESTIMATES-SEPARATE "goal G-CORE-ESTIMATES-SEPARATE: FAIL (1 of 2 checks)" 1 "" X=1

r=$(new_repo); separate "$r"; printf 'core/src/sema.c\tint x;\tC2\n' >> "$r/scripts/estimates-separate-exceptions.txt"
env_expect separate-three-fields "$r" G-CORE-ESTIMATES-SEPARATE "goal G-CORE-ESTIMATES-SEPARATE: FAIL (1 of 2 checks)" 1 "" X=1

r=$(new_repo); separate "$r"; printf 'enum Hardness { soft, hard }\n' >> "$r/stdlib/a.ozen"
env_expect separate-stdlib "$r" G-CORE-ESTIMATES-SEPARATE "goal G-CORE-ESTIMATES-SEPARATE: FAIL (1 of 2 checks)" 1 "" X=1

structure() {
  git -C "$here/.." archive HEAD -- README.md CONTRIBUTING.md docs/gates.md NOTICE LICENSE-MIT LICENSE-APACHE LICENSE-CC-BY-4.0 \
    scripts/build-core.sh reference site/index.html cli/README.md core/README.md stdlib/README.md estimates/README.md \
    renderers/README.md bindings/README.md spec/README.md site/README.md | tar -x -C "$1"
  mkdir -p "$1/ci"
  printf 'sweep ci.yml schedule\n' > "$1/ci/jobs.txt"
  printf '%s\n' "$2" >> "$1/docs/gates.md"
}

r=$(new_repo); structure "$r" '- `sweep` (schedule): a sweep of every goal'
env_expect structure-job-class "$r" G-DOCS-STRUCTURE "goal G-DOCS-STRUCTURE: pass (28 checks)" 0 "" X=1

r=$(new_repo); structure "$r" 'A sweep of every goal runs on a schedule.'
env_expect structure-job-common-word "$r" G-DOCS-STRUCTURE "goal G-DOCS-STRUCTURE: FAIL (1 of 28 checks)" 1 "" X=1

r=$(new_repo); structure "$r" "$(printf -- '- `sweep`: a sweep of every goal\n\nIt runs on a schedule.')"
env_expect structure-job-without-class "$r" G-DOCS-STRUCTURE "goal G-DOCS-STRUCTURE: FAIL (1 of 28 checks)" 1 "" X=1

artifacts() {
  local a=$1/art
  mkdir -p "$a/digest-linux" "$a/digest-ios" "$a/digest-android" "$a/swift-macos" "$a/xcframework"
  printf 'digest: 12 outputs, abc\n' | tee "$a/digest-linux/digest.txt" "$a/digest-ios/digest.txt" > "$a/digest-android/digest.txt"
  printf 'swift: 3 inputs, 0 mismatches\n' > "$a/swift-macos/result.txt"
  python3 -c 'import sys, zipfile
z = zipfile.ZipFile(sys.argv[1], "w")
for s in ("ios-arm64", "ios-arm64-simulator", "macos-arm64_x86_64"):
    z.writestr("Ozen.xcframework/%s/libozen.a" % s, "")' "$a/xcframework/Ozen.xcframework.zip"
  for abi in arm64-v8a armeabi-v7a x86 x86_64; do
    mkdir -p "$a/android-libs/$abi" && : > "$a/android-libs/$abi/libozen.so"
  done
}

r=$(new_repo); artifacts "$r"
env_expect plat-ios-artifacts "$r" G-PLAT-IOS "goal G-PLAT-IOS: pass (4 checks)" 0 "" OZEN_ARTIFACTS="$r/art"

r=$(new_repo); artifacts "$r"
env_expect plat-ios-unset "$r" G-PLAT-IOS "goal G-PLAT-IOS: FAIL (1 of 1 checks)" 1 "" OZEN_ARTIFACTS=

r=$(new_repo); artifacts "$r"; printf 'digest: 12 outputs, abd\n' > "$r/art/digest-ios/digest.txt"
env_expect plat-ios-digest-differs "$r" G-PLAT-IOS "goal G-PLAT-IOS: FAIL (1 of 4 checks)" 1 "" OZEN_ARTIFACTS="$r/art"

r=$(new_repo); artifacts "$r"; rm "$r/art/digest-linux/digest.txt" "$r/art/digest-ios/digest.txt"
env_expect plat-ios-digests-missing "$r" G-PLAT-IOS "goal G-PLAT-IOS: FAIL (1 of 4 checks)" 1 "" OZEN_ARTIFACTS="$r/art"

r=$(new_repo); artifacts "$r"
env_expect plat-android-artifacts "$r" G-PLAT-ANDROID "goal G-PLAT-ANDROID: pass (3 checks)" 0 "" OZEN_ARTIFACTS="$r/art"

r=$(new_repo); artifacts "$r"; rm "$r/art/digest-linux/digest.txt" "$r/art/digest-android/digest.txt"
env_expect plat-android-digests-missing "$r" G-PLAT-ANDROID "goal G-PLAT-ANDROID: FAIL (1 of 3 checks)" 1 "" OZEN_ARTIFACTS="$r/art"

r=$(new_repo); artifacts "$r"
env_expect plat-android-unset "$r" G-PLAT-ANDROID "goal G-PLAT-ANDROID: FAIL (1 of 1 checks)" 1 "" OZEN_ARTIFACTS=

r=$(new_repo); artifacts "$r"; printf 'digest: 12 outputs, abd\n' > "$r/art/digest-android/digest.txt"
env_expect plat-android-digest-differs "$r" G-PLAT-ANDROID "goal G-PLAT-ANDROID: FAIL (1 of 3 checks)" 1 "" OZEN_ARTIFACTS="$r/art"

tools_ci() {
  local r=$1 j
  mkdir -p "$r/scripts" "$r/ci" "$r/bin"
  cp "$here/check-ci-tools.py" "$r/scripts/"
  printf 'gcc 14.2.0\nxcode 26.0\nndk 27.0\n' > "$r/toolchain.txt"
  printf 'linux ci.yml push\nios ci.yml schedule\nandroid ci.yml schedule\ntools ci.yml push\nagents agents.yml push\n' > "$r/ci/jobs.txt"
  printf '#!/bin/sh\n[ "$1 $2 $3" = "run view 77" ] || exit 1\nprintf "%%s\\n" $FAKE_RAN\n' > "$r/bin/gh"
  chmod +x "$r/bin/gh"
  mkdir -p "$r/art/tools-linux" "$r/art/tools-ios"
  echo 'gcc 14.2.0' > "$r/art/tools-linux/tools.txt"
  echo 'xcode 26.0' > "$r/art/tools-ios/tools.txt"
}

r=$(new_repo); tools_ci "$r"
env_expect tools-ci-ran "$r" G-REPO-TOOLS-CI "goal G-REPO-TOOLS-CI: pass (3 checks)" 0 "" \
  PATH="$r/bin:$PATH" OZEN_ARTIFACTS="$r/art" GITHUB_RUN_ID=77 FAKE_RAN="linux ios agents"

r=$(new_repo); tools_ci "$r"
env_expect tools-ci-schedule-missing "$r" G-REPO-TOOLS-CI "goal G-REPO-TOOLS-CI: FAIL (1 of 3 checks)" 1 "" \
  PATH="$r/bin:$PATH" OZEN_ARTIFACTS="$r/art" GITHUB_RUN_ID=77 FAKE_RAN="linux ios android"

r=$(new_repo); tools_ci "$r"; echo 'gcc 14.1.0' > "$r/art/tools-linux/tools.txt"
env_expect tools-ci-mismatch "$r" G-REPO-TOOLS-CI "goal G-REPO-TOOLS-CI: FAIL (1 of 3 checks)" 1 "" \
  PATH="$r/bin:$PATH" OZEN_ARTIFACTS="$r/art" GITHUB_RUN_ID=77 FAKE_RAN="linux ios"

r=$(new_repo); tools_ci "$r"
env_expect tools-ci-unset "$r" G-REPO-TOOLS-CI "goal G-REPO-TOOLS-CI: FAIL (1 of 1 checks)" 1 "" \
  PATH="$r/bin:$PATH" OZEN_ARTIFACTS= GITHUB_RUN_ID=77 FAKE_RAN="linux ios"

fuzz() {
  local r=$1 line=$2
  fake "$r" bin/cmake "exit 0"
  fake "$r" bin/clang "exit 0"
  fake "$r" scripts/fuzz-core.sh "for t in \${FAKE_TARGETS:-parse typecheck schedule bundle kitchen}; do echo \"fuzz-\$t: $line\"; done"
}

r=$(new_repo); fuzz "$r" '900 execs in $1 s, 3 seeds, 0 crashes, 0 leaks, 0 timeouts'
env_expect fuzz-long "$r" G-CORE-FUZZ "goal G-CORE-FUZZ: pass (4 checks)" 0 "" PATH="$r/bin:$PATH"

r=$(new_repo); fuzz "$r" '900 execs in $1 s, 3 seeds, 0 crashes, 0 leaks, 0 timeouts'
env_expect fuzz-two-targets "$r" G-CORE-FUZZ "goal G-CORE-FUZZ: FAIL (1 of 4 checks)" 1 "" PATH="$r/bin:$PATH" FAKE_TARGETS="parse bundle"

r=$(new_repo); fuzz "$r" '900 execs in 60 s, 3 seeds, 0 crashes, 0 leaks, 0 timeouts'
env_expect fuzz-short "$r" G-CORE-FUZZ "goal G-CORE-FUZZ: FAIL (1 of 4 checks)" 1 "" PATH="$r/bin:$PATH"

r=$(new_repo); fuzz "$r" '900 execs in $1 s, 3 seeds, 1 crashes, 0 leaks, 0 timeouts'
env_expect fuzz-crash "$r" G-CORE-FUZZ "goal G-CORE-FUZZ: FAIL (1 of 4 checks)" 1 "" PATH="$r/bin:$PATH"

std_sources() {
  local r=$1
  mkdir -p "$r/py"
  : > "$r/py/yaml.py"
  fake "$r" build/core-gcc-release/ozen "echo '{}'"
  fake "$r" tools/stdcheck/sources.py 'import os; print(os.environ["FAKE_SOURCES"])'
  sed -i '1s/.*/#!\/usr\/bin\/env python3/' "$r/tools/stdcheck/sources.py"
}

r=$(new_repo); std_sources "$r"
env_expect std-sources-good "$r" G-STD-SOURCES "goal G-STD-SOURCES: pass (2 checks)" 0 "" PYTHONPATH="$r/py" \
  FAKE_SOURCES="sources: 0 primary, 16 provisional, 0 missing fields, 0 quote mismatches, 0 provisional without search, 0 pdf in repo"

r=$(new_repo); std_sources "$r"
env_expect std-sources-empty "$r" G-STD-SOURCES "goal G-STD-SOURCES: FAIL (2 of 2 checks)" 1 "" PYTHONPATH="$r/py" \
  FAKE_SOURCES="sources: 0 primary, 0 provisional, 0 missing fields, 0 quote mismatches, 0 provisional without search, 0 pdf in repo"

r=$(new_repo); std_sources "$r"
env_expect std-sources-missing-field "$r" G-STD-SOURCES "goal G-STD-SOURCES: FAIL (2 of 2 checks)" 1 "" PYTHONPATH="$r/py" \
  FAKE_SOURCES="sources: 5 primary, 1 provisional, 10 missing fields, 0 quote mismatches, 0 provisional without search, 0 pdf in repo"

r=$(new_repo); std_sources "$r"
env_expect std-sources-pdf "$r" G-STD-SOURCES "goal G-STD-SOURCES: FAIL (2 of 2 checks)" 1 "" PYTHONPATH="$r/py" \
  FAKE_SOURCES="sources: 5 primary, 1 provisional, 0 missing fields, 0 quote mismatches, 0 provisional without search, 2 pdf in repo"

core_sources() {
  mkdir -p "$1/core/src" "$1/core/include"
  printf 'int add(int a, int b) { return a + b; }\n' > "$1/core/src/a.c"
  printf 'int add(int a, int b);\n' > "$1/core/src/a.h"
  printf 'int api(void);\n' > "$1/core/include/ozen.h"
}

r=$(new_repo); core_sources "$r"
env_expect nofloat-clean "$r" G-CORE-NOFLOAT "goal G-CORE-NOFLOAT: pass (3 checks)" 0 "" X=1

r=$(new_repo); core_sources "$r"; printf 'double api(void);\n' > "$r/core/include/ozen.h"
env_expect nofloat-header "$r" G-CORE-NOFLOAT "goal G-CORE-NOFLOAT: FAIL (1 of 3 checks)" 1 "" X=1

r=$(new_repo); core_sources "$r"; rm -r "$r/core/include"
env_expect nofloat-no-headers "$r" G-CORE-NOFLOAT "goal G-CORE-NOFLOAT: FAIL (1 of 3 checks)" 1 "" X=1

lint_budget() {
  local r=$1 end=$2 status=$3
  fake "$r" scripts/goals.sh "exit $status"
  mkdir -p "$r/bin"
  printf '#!/bin/sh\nif [ -e "%s/bin/started" ]; then echo %s; else : > "%s/bin/started"; echo 1000000000; fi\n' "$r" "$end" "$r" > "$r/bin/date"
  chmod +x "$r/bin/date"
}

r=$(new_repo); lint_budget "$r" 59000000000 0
env_expect lint-budget-within "$r" G-REPO-LINT-BUDGET "goal G-REPO-LINT-BUDGET: pass (2 checks)" 0 "" PATH="$r/bin:$PATH"

r=$(new_repo); lint_budget "$r" 62000000000 0
env_expect lint-budget-slow "$r" G-REPO-LINT-BUDGET "goal G-REPO-LINT-BUDGET: FAIL (1 of 2 checks)" 1 "" PATH="$r/bin:$PATH"

r=$(new_repo); lint_budget "$r" 2000000000 1
env_expect lint-budget-lint-fails "$r" G-REPO-LINT-BUDGET "goal G-REPO-LINT-BUDGET: FAIL (1 of 2 checks)" 1 "" PATH="$r/bin:$PATH"

english() {
  mkdir -p "$1/scripts"
  printf '#!/bin/sh\n[ $# -eq 0 ] || exit 2\necho "english: %s"\n' "$2" > "$1/scripts/check-english.sh"
  chmod +x "$1/scripts/check-english.sh"
}

r=$(new_repo); english "$r" "3995 files, 103 allowed, 0 findings"
expect english-pass "$r" G-DOCS-ENGLISH "goal G-DOCS-ENGLISH: pass (1 checks)" 0

r=$(new_repo); english "$r" "3995 files, 103 allowed, 1 findings"
expect english-findings "$r" G-DOCS-ENGLISH "goal G-DOCS-ENGLISH: FAIL (1 of 1 checks)" 1

r=$(new_repo); english "$r" "0 files, 0 allowed, 0 findings"
expect english-no-files "$r" G-DOCS-ENGLISH "goal G-DOCS-ENGLISH: FAIL (1 of 1 checks)" 1

selftest_coverage() {
  mkdir -p "$1/scripts"
  printf '#!/bin/sh\necho "selftests: %s"\n' "$2" > "$1/scripts/check-selftests.sh"
  chmod +x "$1/scripts/check-selftests.sh"
}

r=$(new_repo); selftest_coverage "$r" "64 scripts, 0 without test, 0 without empty-input, 0 failed"
expect coverage-pass "$r" G-REPO-SELFTEST-COVERAGE "goal G-REPO-SELFTEST-COVERAGE: pass (1 checks)" 0

r=$(new_repo); selftest_coverage "$r" "64 scripts, 0 without test, 1 without empty-input, 0 failed"
expect coverage-no-empty-input "$r" G-REPO-SELFTEST-COVERAGE "goal G-REPO-SELFTEST-COVERAGE: FAIL (1 of 1 checks)" 1

r=$(new_repo); selftest_coverage "$r" "0 scripts, 0 without test, 0 without empty-input, 0 failed"
expect coverage-no-scripts "$r" G-REPO-SELFTEST-COVERAGE "goal G-REPO-SELFTEST-COVERAGE: FAIL (1 of 1 checks)" 1

r=$(new_repo); selftest_coverage "$r" "64 scripts, 0 without test, 0 without empty-input, 0 failed, 2 skipped"
expect selftest-coverage-skipped "$r" G-REPO-SELFTEST-COVERAGE "goal G-REPO-SELFTEST-COVERAGE: pass (1 checks)" 0

# Goals that count no check (S1611-S1614).
copy_goals() {
  mkdir -p "$1/scripts"
  awk -v f="$2" '/^all_ids\(\) \{/ { print f } { print }' "$goals" > "$1/scripts/goals.sh"
  chmod +x "$1/scripts/goals.sh"
  cp "$here/base-tools.txt" "$1/scripts/base-tools.txt"
}

copy_expect() {
  local name=$1 repo=$2 want_last=$3 want_status=$4 got got_status
  shift 4
  cases=$((cases + 1))
  set +e
  got=$("$repo/scripts/goals.sh" --root "$repo" "$@" 2>/dev/null | tail -n 1)
  got_status=$?
  set -e
  if [ "$got" != "$want_last" ] || [ "$got_status" -ne "$want_status" ]; then
    echo "FAIL $name: got '$got' (status $got_status), want '$want_last' (status $want_status)" >&2
    failed=$((failed + 1))
  fi
  rm -rf "$repo"
}

r=$(new_repo); copy_goals "$r" 'goal_G_X_EMPTY() { :; }'; printf 'G-X-EMPTY\n' > "$r/scripts/lint.txt"
copy_expect escape-e1 "$r" "goal G-X-EMPTY: FAIL (no checks)" 1 --lint

r=$(new_repo); copy_goals "$r" 'goal_G_X_SKIPS() { skip "nothing to check here"; }'
copy_expect only-skips "$r" "goal G-X-SKIPS: FAIL (no checks)" 1 G-X-SKIPS

r=$(new_repo); copy_goals "$r" 'goal_G_X_EMPTY() { :; }'
copy_expect summary-no-checks "$r" "G-X-EMPTY fail" 1 --summary G-X-EMPTY

r=$(new_repo); copy_goals "$r" 'goal_G_X_EMPTY() { :; }'
mkdir -p "$r/ci"; printf 'linux ci.yml push\n' > "$r/ci/jobs.txt"; printf 'linux G-X-EMPTY\n' > "$r/ci/goals.txt"
cases=$((cases + 1))
set +e
"$r/scripts/goals.sh" --root "$r" --job linux >/dev/null 2>&1
got_status=$?
set -e
got=$(cat "$r/out/goals/linux.txt" 2>/dev/null || true)
[ "$got" = "G-X-EMPTY fail" ] && [ "$got_status" -eq 1 ] ||
  { echo "FAIL results-no-checks: got '$got' (status $got_status)" >&2; failed=$((failed + 1)); }
rm -rf "$r"

# The base tools, checked before any goal of --lint and --job (S1648).
r=$(new_repo); copy_goals "$r" 'goal_G_X_ONE() { pass one; }'; printf 'G-X-ONE\n' > "$r/scripts/lint.txt"
printf 'no-such-tool-x\ta tool that no machine has\n' >> "$r/scripts/base-tools.txt"
copy_expect base-tool-missing-lint "$r" "need: base tool no-such-tool-x missing" 1 --lint

r=$(new_repo); copy_goals "$r" 'goal_G_X_ONE() { pass one; }'
mkdir -p "$r/ci"; printf 'linux ci.yml push\n' > "$r/ci/jobs.txt"; printf 'linux G-X-ONE\n' > "$r/ci/goals.txt"
printf 'no-such-tool-x\ta tool that no machine has\n' >> "$r/scripts/base-tools.txt"
copy_expect base-tool-missing-job "$r" "need: base tool no-such-tool-x missing" 1 --job linux

r=$(new_repo); copy_goals "$r" 'goal_G_X_ONE() { pass one; }'; printf 'G-X-ONE\n' > "$r/scripts/lint.txt"
rm "$r/scripts/base-tools.txt"
copy_expect base-tools-missing "$r" "need: $r/scripts/base-tools.txt missing" 1 --lint

r=$(new_repo); copy_goals "$r" 'goal_G_X_ONE() { pass one; }'
printf 'no-such-tool-x\ta tool that no machine has\n' >> "$r/scripts/base-tools.txt"
copy_expect base-tool-missing-goal "$r" "goal G-X-ONE: pass (1 checks)" 0 G-X-ONE

# want_none (S1621-S1623).
none_case() {
  local name=$1 call=$2 want_line=$3 want_status=$4 r got got_status
  cases=$((cases + 1))
  r=$(new_repo); copy_goals "$r" "goal_G_X_NONE() { $call; }"
  set +e
  got=$("$r/scripts/goals.sh" --root "$r" G-X-NONE 2>/dev/null)
  got_status=$?
  set -e
  if ! grep -qxF -- "$want_line" <<< "$got" || [ "$got_status" -ne "$want_status" ]; then
    echo "FAIL $name: got '$(tr '\n' ';' <<< "$got")' (status $got_status), want the line '$want_line' (status $want_status)" >&2
    failed=$((failed + 1))
  fi
  rm -rf "$r"
}
none_case want-none-pass 'want_none "dead links" 12 0' 'ok    dead links: 0 of 12' 0
none_case want-none-examined-0 'want_none "dead links" 0 0' 'FAIL  dead links: examined nothing' 1
none_case want-none-examined-empty 'want_none "dead links" "" 0' 'FAIL  dead links: examined nothing' 1
none_case want-none-examined-text 'want_none "dead links" "no such file" 0' 'FAIL  dead links: examined nothing' 1
none_case want-none-found 'want_none "dead links" 12 3' 'FAIL  dead links: 3 of 12' 1
none_case want-none-found-empty 'want_none "dead links" 12 ""' 'FAIL  dead links:  of 12' 1

# want_last, want_ok and the logs of --job (S1917-S1921).
# lines_case NAME "GOAL-BODY" STATUS DETAILS LINE...: the goal's output holds each LINE and DETAILS detail lines.
lines_case() {
  local name=$1 body=$2 want_status=$3 want_details=$4 r got got_status l d bad=""
  shift 4
  cases=$((cases + 1))
  r=$(new_repo); copy_goals "$r" "goal_G_X_LAST() { $body; }"
  set +e
  got=$("$r/scripts/goals.sh" --root "$r" G-X-LAST 2>/dev/null)
  got_status=$?
  set -e
  for l in "$@"; do grep -qxF -- "$l" <<< "$got" || bad="$bad no line '$l';"; done
  d=$(grep -c '^      | ' <<< "$got" || true)
  [ "$d" = "$want_details" ] || bad="$bad $d detail lines, want $want_details;"
  [ "$got_status" -eq "$want_status" ] || bad="$bad status $got_status, want $want_status;"
  if [ -n "$bad" ]; then
    echo "FAIL $name:$bad got '$(tr '\n' ';' <<< "$got")'" >&2
    failed=$((failed + 1))
  fi
  rm -rf "$r"
}
# the steps of fail_job and the digest of linux in G-REPO-WORKFLOWS (S1944, S1974)
wf_repo() {
  local r
  r=$(new_repo)
  mkdir -p "$r/.github/workflows" "$r/scripts"
  cp "$here/../.github/workflows/ci.yml" "$here/../.github/workflows/release.yml" "$here/../.github/workflows/agents.yml" "$r/.github/workflows/"
  cp "$here/check-release-tag.sh" "$r/scripts/"
  git -C "$r" add -A
  printf '%s\n' "$r"
}
wf_edit() {
  python3 - "$1/.github/workflows/ci.yml" "$2" "$3" <<'PY'
import sys
p, a, b = sys.argv[1:]
s = open(p).read()
open(p, "w").write(s.replace(a, b))
PY
}
r=$(wf_repo)
expect workflows-ok "$r" G-REPO-WORKFLOWS "goal G-REPO-WORKFLOWS: pass (14 checks)" 0
r=$(wf_repo); wf_edit "$r" "        if: \${{ !cancelled() && hashFiles('out/digest/digest.txt') != '' }}
" ""
expect workflows-digest-upload "$r" G-REPO-WORKFLOWS "goal G-REPO-WORKFLOWS: FAIL (1 of 14 checks)" 1
r=$(wf_repo); wf_edit "$r" "github.event_name == 'workflow_dispatch' && inputs.fail_job == 'linux'" "inputs.fail_job == 'linux'"
expect workflows-fail-job-push "$r" G-REPO-WORKFLOWS "goal G-REPO-WORKFLOWS: FAIL (1 of 14 checks)" 1
r=$(wf_repo); wf_edit "$r" "github.event_name == 'workflow_dispatch' && inputs.fail_job == 'checks-build'" "inputs.fail_job == 'checks-build'"
expect workflows-fail-job-checks-push "$r" G-REPO-WORKFLOWS "goal G-REPO-WORKFLOWS: FAIL (1 of 14 checks)" 1
r=$(wf_repo); wf_edit "$r" "group: ci-\${{ github.ref }}-\${{ github.event_name }}-\${{ github.event_name == 'push' && 'push' || github.run_id }}" "group: ci-\${{ github.ref }}-\${{ github.event_name }}"
expect workflows-concurrency "$r" G-REPO-WORKFLOWS "goal G-REPO-WORKFLOWS: FAIL (1 of 14 checks)" 1
rel_edit() {
  python3 - "$1/.github/workflows/release.yml" <<'PY'
import os, sys
p = sys.argv[1]
lines = open(p).read().split("\n")
start = [i for i, l in enumerate(lines) if "check-ci-green.sh --sha" in l]
if start:
    i = start[0] - 1
    step = lines[i:i + 2]
    del lines[i:i + 2]
    where = os.environ["WHERE"]
    if where != "missing":
        key = {"after-release": "gh release create", "after-download": "merge-multiple: true"}[where]
        at = [j for j, l in enumerate(lines) if key in l][0] + 1
        lines[at:at] = step
open(p, "w").write("\n".join(lines))
PY
}
for w in after-release after-download missing; do
  r=$(wf_repo); WHERE=$w rel_edit "$r"
  expect "workflows-publish-order-$w" "$r" G-REPO-WORKFLOWS "goal G-REPO-WORKFLOWS: FAIL (1 of 14 checks)" 1
done

# --push-local (S1932, S1933)
pl_repo() {
  local r
  r=$(new_repo)
  copy_goals "$r" "$1"
  mkdir -p "$r/ci"
  printf 'x ci.yml push\ny ci.yml schedule\ngate ci.yml push\nwasm ci.yml push\n' > "$r/ci/jobs.txt"
  printf '%s\n' "$2" > "$r/ci/goals.txt"
  printf '%s\n' "${3:-G-X-ONE}" > "$r/scripts/lint.txt"
  printf '#!/bin/sh\nmkdir -p "$1/build/$2"\necho "build-configs: $2"\n' > "$r/scripts/build-configs.sh"
  printf '#!/bin/sh\necho "$@ ${OZEN_GOALS_LOCAL:-}" >> "$PL_LOG"\necho "selftests: 1 scripts, 0 without test, 0 without empty-input, 0 failed, 0 skipped"\n' \
    > "$r/scripts/check-selftests.sh"
  chmod +x "$r/scripts/build-configs.sh" "$r/scripts/check-selftests.sh"
  git -C "$r" add -A
  git -C "$r" -c user.name=t -c user.email=t@example.invalid -c core.hooksPath=/dev/null commit -q -m fixture
  printf '%s\n' "$r"
}
pl_case() {
  local name=$1 r=$2 want_status=$3 l bad="" got st
  shift 3
  cases=$((cases + 1))
  : > "$work_pl/log"
  set +e
  got=$(env -u GITHUB_ACTIONS PL_LOG="$work_pl/log" "$r/scripts/goals.sh" --root "$r" --push-local 2>&1)
  st=$?
  set -e
  for l in "$@"; do
    case "$l" in
      !*) grep -qxF -- "${l#!}" <<< "$got" && bad="$bad has '${l#!}';" ;;
      @*) grep -qxF -- "${l#@}" "$work_pl/log" || bad="$bad no log line '${l#@}';" ;;
      *) grep -qxF -- "$l" <<< "$got" || bad="$bad no line '$l';" ;;
    esac
  done
  [ "$st" -eq "$want_status" ] || bad="$bad status $st, want $want_status;"
  [ "$(git -C "$r" worktree list | wc -l)" -eq 1 ] || bad="$bad a worktree is left;"
  if [ -n "$bad" ]; then
    echo "FAIL $name:$bad got '$(tr '\n' ';' <<< "$got")'" >&2
    failed=$((failed + 1))
  fi
  rm -rf "$r"
}
work_pl=$(mktemp -d)
ONE='goal_G_X_ONE() { want_eq "marker" "" "$(cat marker 2>/dev/null)"; }'
TWO='goal_G_X_TWO() { need nosuchtool-x || return; pass two; }'
BAD='goal_G_X_BAD() { fail "bad: wrong"; }'
SCHED='goal_G_X_SCHED() { fail "sched ran"; }'
RANGE='goal_G_X_RANGE() { want_eq "range" "origin/main..HEAD" "${OZEN_PUSH_RANGE:-}"; }'
r=$(pl_repo "$ONE
$SCHED" 'x G-X-ONE
y G-X-SCHED')
echo stale > "$r/marker"
pl_case push-local-worktree "$r" 0 'push-local: 4 goals, 4 passed, 0 failed, 0 not run' '!FAIL G-X-SCHED'
r=$(pl_repo "$ONE
$TWO" 'x G-X-ONE
x G-X-TWO')
pl_case push-local-not-run "$r" 0 'push-local: 4 goals, 4 passed, 0 failed, 1 not run' 'not run: G-X-TWO (need nosuchtool-x)'
r=$(pl_repo "$ONE
$BAD" 'x G-X-ONE
x G-X-BAD')
pl_case push-local-failure "$r" 1 'push-local: 5 goals, 4 passed, 1 failed, 0 not run' 'FAIL G-X-BAD' 'FAIL  bad: wrong'
r=$(pl_repo "$ONE" 'y G-X-ONE')
pl_case push-local-no-goals "$r" 1 'push-local: no push-class goal in ci/goals.txt'
r=$(pl_repo "$ONE" 'x G-X-ONE')
pl_case push-local-gate-selftests "$r" 0 'pass self-tests of gate' 'pass self-tests of wasm' '@--job gate 1' '@--job wasm 1'
r=$(pl_repo "$ONE
$RANGE" 'x G-X-ONE' 'G-X-RANGE')
pl_case push-local-lint-range "$r" 0 'pass lint' 'push-local: 4 goals, 4 passed, 0 failed, 0 not run'
r=$(pl_repo "$ONE
$TWO" 'x G-X-ONE' 'G-X-ONE
# tier 2
G-X-TWO')
sed -i 's/^echo "selftests: 1 scripts/echo "skip: scripts\/x.sh (need foo)" >\&2; echo "selftests: 1 scripts/' "$r/scripts/check-selftests.sh"
git -C "$r" -c user.name=t -c user.email=t@example.invalid -c core.hooksPath=/dev/null commit -q -am "skips"
pl_case push-local-skips-shown "$r" 0 'not run: G-X-TWO in the lint (need nosuchtool-x)' 'not run: self-test scripts/x.sh of gate (need foo)'
rm -rf "$work_pl"
cases=$((cases + 1))
r=$(new_repo)
got=$(GITHUB_ACTIONS=true "$goals" --root "$r" --skip-missing G-REPO-NOREPLY 2>&1; echo "status $?")
if ! grep -qx 'goals: --skip-missing is not for CI' <<< "$got" || ! grep -qx 'status 2' <<< "$got"; then
  echo "FAIL skip-missing-ci: got '$(tr '\n' ';' <<< "$got")'" >&2
  failed=$((failed + 1))
fi
rm -rf "$r"

lines_case want-last-pass "want_last \"sum\" '^sum: [1-9][0-9]* ok\$' '^FAIL ' -- bash -c 'echo a; echo \"sum: 3 ok\" >&2'" 0 0 \
  'ok    sum: sum: 3 ok' 'goal G-X-LAST: pass (1 checks)'
lines_case want-last-pick "want_last \"sum\" '^sum: [1-9][0-9]* ok, 0 failed\$' '^FAIL ' -- printf 'ok a\nFAIL b: wrong\nok c\nsum: 3 ok, 1 failed\n'" 1 1 \
  "FAIL  sum: got 'sum: 3 ok, 1 failed', want /^sum: [1-9][0-9]* ok, 0 failed\$/" '      | FAIL b: wrong'
lines_case want-last-limit "want_last \"sum\" '^sum: ok\$' '^FAIL ' -- bash -c 'seq 1 41 | sed \"s/^/FAIL t/\"; echo \"sum: bad\"'" 1 41 \
  '      | FAIL t1' '      | FAIL t40' '      | ... 1 more'
lines_case want-last-no-pick "want_last \"sum\" '^sum: ok\$' '^FAIL ' -- printf 'one\ntwo\nsum: bad\n'" 1 3 \
  '      | one' '      | two' '      | sum: bad'
lines_case want-last-empty "want_last \"sum\" '^sum: ok\$' '^FAIL ' -- true" 1 1 \
  "FAIL  sum: got '', want /^sum: ok\$/" '      | (no output)'
lines_case want-ok-details "want_ok \"build\" bash -c 'echo \"x.c:3: error: bad\" >&2; exit 2'" 1 1 \
  'FAIL  build: exit 2' '      | x.c:3: error: bad'
has_bin=$(mktemp -d)
printf '#!/bin/sh\nexit 0\n' > "$has_bin/faketool-ok"; printf '#!/bin/sh\nexit 127\n' > "$has_bin/faketool-broken"
chmod +x "$has_bin"/faketool-*
PATH="$has_bin:$PATH" lines_case has-present "has faketool-ok && pass found" 0 0 'ok    found' 'goal G-X-LAST: pass (1 checks)'
PATH="$has_bin:$PATH" lines_case has-missing-no-fail "has nosuchtool-x || pass absent" 0 0 'ok    absent' 'goal G-X-LAST: pass (1 checks)'
PATH="$has_bin:$PATH" lines_case has-broken-tool "has faketool-broken || pass broken" 0 0 'ok    broken' 'goal G-X-LAST: pass (1 checks)'
rm -rf "$has_bin"
lines_case count-is-same "want_last \"sum\" '^sum: [1-9][0-9]* ok\$' '^FAIL ' -- count_is 3 printf 'a\nsum: 3 ok\n'" 0 0 \
  'ok    sum: sum: 3 ok'
lines_case count-is-other "want_last \"sum\" '^sum: [1-9][0-9]* ok\$' '^FAIL ' -- count_is 4 printf 'sum: 3 ok\n'" 1 2 \
  "FAIL  sum: got 'count: got 3, want 4', want /^sum: [1-9][0-9]* ok\$/" '      | sum: 3 ok' '      | count: got 3, want 4'

r=$(new_repo)
copy_goals "$r" "goal_G_X_LAST() { want_last \"sum\" '^sum: ok\$' '^FAIL ' -- printf 'a\nsum: ok\n'; want_ok \"run\" printf 'b\n'; }"
mkdir -p "$r/ci"; printf 'linux ci.yml push\n' > "$r/ci/jobs.txt"; printf 'linux G-X-LAST\n' > "$r/ci/goals.txt"
cases=$((cases + 1))
"$r/scripts/goals.sh" --root "$r" --job linux >/dev/null 2>&1 || true
if [ "$(cat "$r/out/goals/linux/G-X-LAST.1.log" 2>/dev/null)" != "$(printf 'a\nsum: ok')" ] ||
   [ "$(cat "$r/out/goals/linux/G-X-LAST.2.log" 2>/dev/null)" != b ]; then
  echo "FAIL job-logs: out/goals/linux holds '$(ls "$r/out/goals/linux" 2>/dev/null | tr '\n' ' ')'" >&2
  failed=$((failed + 1))
fi
rm -rf "$r"

# The six goals of S1925 name the failed item.
tools_bin() { local r=$1 t; shift; for t in "$@"; do fake "$r" "bin/$t" 'exit 0'; done; }
py_stubs() { mkdir -p "$1/py"; for m in yaml jsonschema openpyxl; do : > "$1/py/$m.py"; done; }

r=$(new_repo); tools_bin "$r" gcc clang cmake node
fake "$r" scripts/check-tools.sh 'echo "mismatch: gcc 16.2.1 (want 13.3.0)" >&2; echo "tools: 8 checked, 1 mismatched"; exit 1'
cases=$((cases + 1))
got=$(env -u GITHUB_ACTIONS PATH="$r/bin:$PATH" "$goals" --root "$r" --local --skip-missing G-REPO-TOOLS 2>&1 | tail -n 1 || true)
if [ "$got" != "goal G-REPO-TOOLS: skipped (need the pinned toolchain of CI)" ]; then
  echo "FAIL tools-push-local: got '$got'" >&2
  failed=$((failed + 1))
fi
rm -rf "$r"

r=$(new_repo); tools_bin "$r" ctest
fake "$r" bin/ctest 'case "$*" in *-N*) echo "Total Tests: 2"; exit 0 ;; esac
printf "1/2 Test #1: unit_a ...   Passed\n2/2 Test #2: unit_b ...   Passed\n\n100%% tests passed out of 2\n\nTotal Test time (real) = 0.01 sec\n"'
env_expect unit-ctest-4 "$r" G-CORE-UNIT "goal G-CORE-UNIT: pass (5 checks)" 0 "ok    unit core-gcc-release: unit: 2 tests, 0 failed, 100% passed" PATH="$r/bin:$PATH"

r=$(new_repo); tools_bin "$r" ctest
fake "$r" bin/ctest 'case "$*" in *-N*) echo "Total Tests: 2"; exit 0 ;; *--version*) exit 0 ;; esac
printf "1/2 Test #1: unit_a ...   Passed\n2/2 Test #2: unit_parse ...***Failed\n\n50%% tests passed, 1 tests failed out of 2\n\nThe following tests FAILED:\n    2 - unit_parse (Failed)\nErrors while running CTest\n"; exit 8'
not_line="      | 1/2 Test #1: unit_a ...   Passed"
env_expect details-unit "$r" G-CORE-UNIT "goal G-CORE-UNIT: FAIL (4 of 5 checks)" 1 "      |     2 - unit_parse (Failed)" PATH="$r/bin:$PATH"

r=$(new_repo)
fake "$r" scripts/check-pure.sh 'echo "disallowed symbol: build/core-gcc-release/libozen.a: fopen" >&2; echo "pure: 1 disallowed symbols, 0 disallowed includes"; exit 1'
not_line="      | pure: 1 disallowed symbols, 0 disallowed includes"
env_expect details-pure "$r" G-CORE-PURE "goal G-CORE-PURE: FAIL (2 of 2 checks)" 1 \
  "      | disallowed symbol: build/core-gcc-release/libozen.a: fopen" X=1

r=$(new_repo); tools_bin "$r" gcc clang cmake ctest nm objdump ar node; py_stubs "$r"
mkdir -p "$r/scripts"; printf 'scripts/a.sh scripts/test-a.sh\nscripts/b.sh scripts/test-b.sh\nscripts/c.sh scripts/test-c.sh\n' > "$r/scripts/selftests.txt"
fake "$r" scripts/check-selftests.sh 'echo "failed: scripts/a.sh -> scripts/test-a.sh" >&2; echo "FAIL one-case: got x" >&2
echo "selftests: 3 scripts, 0 without test, 0 without empty-input, 1 failed"; exit 1'
not_line="      | selftests: 3 scripts, 0 without test, 0 without empty-input, 1 failed"
env_expect details-selftests "$r" G-REPO-SELFTESTS "goal G-REPO-SELFTESTS: FAIL (1 of 2 checks)" 1 \
  "      | failed: scripts/a.sh -> scripts/test-a.sh" PATH="$r/bin:$PATH" PYTHONPATH="$r/py"

no_cmake=$(path_without cmake ctest)
r=$(new_repo); tools_bin "$r" gcc clang nm objdump ar node; py_stubs "$r"
mkdir -p "$r/scripts"; printf 'scripts/a.sh scripts/test-a.sh\nscripts/b.sh scripts/test-b.sh\nscripts/build-x.sh !cmake scripts/test-build-x.sh\n' > "$r/scripts/selftests.txt"
fake "$r" scripts/check-selftests.sh 'echo "skip: scripts/build-x.sh (need cmake)" >&2
echo "selftests: 3 scripts, 0 without test, 0 without empty-input, 0 failed, 1 skipped"'
env_expect selftests-no-cmake "$r" G-REPO-SELFTESTS "goal G-REPO-SELFTESTS: pass (2 checks)" 0 "" PATH="$r/bin:$no_cmake" PYTHONPATH="$r/py"
r=$(new_repo); tools_bin "$r" gcc clang nm objdump ar node; py_stubs "$r"
fake "$r" scripts/check-selftests.sh 'echo "selftests: 2 scripts, 0 without test, 0 without empty-input, 0 failed, 2 skipped"'
env_expect selftests-all-skipped "$r" G-REPO-SELFTESTS "goal G-REPO-SELFTESTS: FAIL (1 of 2 checks)" 1 "" PATH="$r/bin:$no_cmake" PYTHONPATH="$r/py"
r=$(new_repo); tools_bin "$r" gcc clang nm objdump ar node; py_stubs "$r"
mkdir -p "$r/scripts"
printf 'scripts/a.sh !foo scripts/test-a.sh\nscripts/b.sh @gate scripts/test-b.sh\n' > "$r/scripts/selftests.txt"
fake "$r" scripts/check-selftests.sh 'echo "skip: scripts/a.sh (need foo)" >&2
echo "selftests: 2 scripts, 0 without test, 0 without empty-input, 0 failed, 1 skipped"'
env_expect selftests-local-all-skipped "$r" G-REPO-SELFTESTS "goal G-REPO-SELFTESTS: FAIL (1 of 2 checks)" 1 "" PATH="$r/bin:$no_cmake" PYTHONPATH="$r/py"
rm -rf "$no_cmake"

# the list of unit tests (S1931), G-CORE-UNIT without ctest and G-CLI-TESTS without cmake (S1935)
unit_list() {
  local r
  r=$(new_repo)
  mkdir -p "$r/core/tests/unit" "$r/scripts"
  cp "$here/../core/CMakeLists.txt" "$r/core/"
  cp "$here/../core/tests/unit/tests.def" "$r/core/tests/unit/"
  cp "$here/run-unit.sh" "$r/scripts/"
  printf '%s\n' "$r"
}
r=$(unit_list)
expect unit-list-ok "$r" G-CORE-UNIT-LIST "goal G-CORE-UNIT-LIST: pass (1 checks)" 0
r=$(unit_list); printf 'add_test(NAME extra_one COMMAND ozen_unit extra_one)\n' >> "$r/core/CMakeLists.txt"
expect unit-list-extra "$r" G-CORE-UNIT-LIST "goal G-CORE-UNIT-LIST: FAIL (1 of 1 checks)" 1
r=$(unit_list); sed -i '/^add_test(NAME std_check_other_std /d' "$r/core/CMakeLists.txt"
expect unit-list-missing "$r" G-CORE-UNIT-LIST "goal G-CORE-UNIT-LIST: FAIL (1 of 1 checks)" 1
r=$(unit_list); sed -i 's/ozen_unit ${t} ${OZN_GOLDEN_INPUTS})/ozen_unit ${t})/' "$r/core/CMakeLists.txt"
expect unit-list-args "$r" G-CORE-UNIT-LIST "goal G-CORE-UNIT-LIST: FAIL (1 of 1 checks)" 1
r=$(unit_list); sed -i 's/(arena_poison|stack_return)_detects/(arena_poison)_detects/' "$r/core/CMakeLists.txt"
expect unit-list-will-fail "$r" G-CORE-UNIT-LIST "goal G-CORE-UNIT-LIST: FAIL (1 of 1 checks)" 1
r=$(unit_list); printf 'OZN_TEST(new_one)\n' >> "$r/core/tests/unit/tests.def"
expect unit-list-new-test "$r" G-CORE-UNIT-LIST "goal G-CORE-UNIT-LIST: pass (1 checks)" 0

no_ctest=$(path_without ctest)
r=$(new_repo)
fake "$r" scripts/run-unit.sh 'if [ "$1" = --list ]; then printf "a ozen_unit a\nb ozen_unit b\nwill_fail_with_sanitizers x\n"; exit 0; fi
echo "unit: 2 tests, 0 failed"'
env_expect unit-without-ctest "$r" G-CORE-UNIT "goal G-CORE-UNIT: pass (5 checks)" 0 "ok    unit core-clang-release: unit: 2 tests, 0 failed" PATH="$no_ctest"
r=$(new_repo)
fake "$r" scripts/run-unit.sh 'if [ "$1" = --list ]; then printf "a ozen_unit a\nb ozen_unit b\n"; exit 0; fi
case "$1" in *-san) echo "FAIL b"; echo "b: line 9"; echo "unit: 2 tests, 1 failed"; exit 1 ;; esac
echo "unit: 2 tests, 0 failed"'
env_expect unit-without-ctest-fails "$r" G-CORE-UNIT "goal G-CORE-UNIT: FAIL (2 of 5 checks)" 1 "      | b: line 9" PATH="$no_ctest"
rm -rf "$no_ctest"

no_cmake_node=$(path_without cmake node)
r=$(new_repo)
fake "$r" scripts/run-cli-tests.sh 'echo "skip: init-rebuild (need cmake)" >&2; echo "cli: 50 cases, 0 failed, 6 skipped"'
env_expect cli-without-cmake "$r" G-CLI-TESTS "goal G-CLI-TESTS: pass (1 checks)" 0 "" PATH="$no_cmake_node"
rm -rf "$no_cmake_node"

r=$(new_repo); tools_bin "$r" node cmake
fake "$r" scripts/run-cli-tests.sh 'echo "FAIL egg-crack: got x" >&2; echo "cli: 3 cases, 1 failed"; exit 1'
not_line="      | cli: 3 cases, 1 failed"
env_expect details-cli "$r" G-CLI-TESTS "goal G-CLI-TESTS: FAIL (1 of 1 checks)" 1 "      | FAIL egg-crack: got x" PATH="$r/bin:$PATH"

r=$(new_repo); rend_tests "$r" 2 2 0
printf '#!/bin/sh\nprintf "TAP version 13\\nok 1 - a\\nnot ok 2 - renders the menu\\n# tests 2\\n# suites 0\\n# pass 1\\n# fail 1\\n# cancelled 0\\n# skipped 0\\n# todo 0\\n# duration_ms 5\\n"\nexit 1\n' > "$r/bin/node"
not_line="      | ok 1 - a"
env_expect details-rend "$r" G-REND-TESTS "goal G-REND-TESTS: FAIL (1 of 4 checks)" 1 "      | not ok 2 - renders the menu" PATH="$r/bin:$PATH"

r=$(new_repo); mkdir -p "$r/tests/golden/a"; echo 'x' > "$r/tests/golden/a/one.ozen"
fake "$r" build/core-gcc-debug-san/ozen_oom_test 'echo "tests/golden/a/one.ozen: failing allocation 3 of 7: leaked" >&2; echo "oom: 1 files, 8 points, 1 failures"; exit 1'
not_line="      | oom: 1 files, 8 points, 1 failures"
env_expect details-oom "$r" G-CORE-OOM "goal G-CORE-OOM: FAIL (1 of 3 checks)" 1 \
  "      | tests/golden/a/one.ozen: failing allocation 3 of 7: leaked" X=1

# The call check of the core (S1900, S1907).
r=$(new_repo); mkdir -p "$r/scripts"
printf 'print("libc-calls: 3 files, 0 findings")\n' > "$r/scripts/check-libc-calls.py"
env_expect libc-calls-pass "$r" G-CORE-LIBC-CALLS "goal G-CORE-LIBC-CALLS: pass (1 checks)" 0 "" X=1

r=$(new_repo); mkdir -p "$r/scripts"
printf 'import sys\nprint("core/src/a.c:1: strcmp")\nprint("libc-calls: 3 files, 1 findings")\nsys.exit(1)\n' > "$r/scripts/check-libc-calls.py"
env_expect libc-calls-finding "$r" G-CORE-LIBC-CALLS "goal G-CORE-LIBC-CALLS: FAIL (1 of 1 checks)" 1 "" X=1

r=$(new_repo); mkdir -p "$r/scripts"
printf 'print("libc-calls: 0 files, 0 findings")\n' > "$r/scripts/check-libc-calls.py"
env_expect libc-calls-no-files "$r" G-CORE-LIBC-CALLS "goal G-CORE-LIBC-CALLS: FAIL (1 of 1 checks)" 1 "" X=1

# Tier 2 of the lint and its goals (S1909-S1911, S1913, S1915, S1975).
# run_expect NAME REPO STATUS LINE NOT-LINE "GOALS-ARGS" ENV...: LINE is in the output, NOT-LINE is not.
run_expect() {
  local name=$1 repo=$2 want_status=$3 want_line=$4 not_line=$5 args=$6 got got_status
  shift 6
  cases=$((cases + 1))
  git -C "$repo" add -A
  set +e
  # shellcheck disable=SC2086
  got=$(env "$@" "$goals" --root "$repo" $args 2>/dev/null)
  got_status=$?
  set -e
  if [ "$got_status" -ne "$want_status" ] || ! grep -qxF -- "$want_line" <<< "$got" ||
     { [ -n "$not_line" ] && grep -qF -- "$not_line" <<< "$got"; }; then
    echo "FAIL $name: got '$(tr '\n' ';' <<< "$got")' (status $got_status), want the line '$want_line' (status $want_status)${not_line:+ and no '$not_line'}" >&2
    failed=$((failed + 1))
  fi
  rm -rf "$repo"
}
no_clang=$(path_without clang)
r=$(new_repo); licenses "$r"; mkdir -p "$r/scripts"; printf 'G-REPO-LICENSE-TEXT\n# tier 2\nG-API-HEADER\n' > "$r/scripts/lint.txt"
run_expect tier2-skip-local "$r" 0 "goal G-API-HEADER: skipped (need clang)" "" --lint -u GITHUB_ACTIONS PATH="$no_clang"

r=$(new_repo); licenses "$r"; mkdir -p "$r/scripts"; printf 'G-REPO-LICENSE-TEXT\n# tier 2\nG-API-HEADER\n' > "$r/scripts/lint.txt"
run_expect tier2-ci "$r" 0 "tier 2: 1 goals, run by ci/goals.txt" "== G-API-HEADER" --lint GITHUB_ACTIONS=true

nofloat_repo() {
  local r
  r=$(new_repo); mkdir -p "$r/core/src" "$r/core/include"
  printf 'int a(int x) { return x; }\n' > "$r/core/src/a.c"
  printf 'int a(int x);\n' > "$r/core/include/x.h"
  printf 'int b(int x);\n' > "$r/core/src/y.h"
  printf '%s\n' "$r"
}
# The double comes from token pasting, so only the compile sees it, and only in the second file.
r=$(nofloat_repo); printf '#define T(a, b) a##b\nT(dou, ble) b(T(dou, ble) x) { return x * 2; }\n' > "$r/core/src/b.c"
env_expect nofloat-double "$r" G-CORE-NOFLOAT "goal G-CORE-NOFLOAT: FAIL (1 of 3 checks)" 1 "" X=1

r=$(nofloat_repo); printf 'int b(int x) { return x * 2; }\n' > "$r/core/src/b.c"
env_expect nofloat-clean "$r" G-CORE-NOFLOAT "goal G-CORE-NOFLOAT: pass (3 checks)" 0 "" X=1

# vocab_fast REPO: the fixture of vocab_check, committed, with a lint list and the job lists of G-VOCAB-CHECK-FAST.
vocab_fast() {
  vocab_check "$1" 3 1 3 1
  mkdir -p "$1/spec/vocab" "$1/ci"
  echo a > "$1/spec/vocab/a.yaml"
  printf '# tier 2\nG-VOCAB-CHECK-FAST\n' > "$1/scripts/lint.txt"
  printf 'checks ci.yml push\n' > "$1/ci/jobs.txt"
  printf 'checks G-VOCAB-CHECK-FAST\n' > "$1/ci/goals.txt"
  git -C "$1" add -A
  git -C "$1" -c user.name=t -c user.email=t@example.org commit -q -m base
}
stubs=$(mktemp -d)
for m in yaml jsonschema openpyxl; do : > "$stubs/$m.py"; done
r=$(new_repo); vocab_fast "$r"; echo b > "$r/spec/vocab/a.yaml"
run_expect vocab-frozen-staged "$r" 0 "goal G-VOCAB-CHECK-FAST: pass (8 checks)" "" --lint -u GITHUB_ACTIONS PYTHONPATH="$stubs"

r=$(new_repo); vocab_fast "$r"; echo b > "$r/notes.txt"
run_expect vocab-not-staged "$r" 0 "goal G-VOCAB-CHECK-FAST: pass (6 checks)" "unittest" --lint -u GITHUB_ACTIONS PYTHONPATH="$stubs"

r=$(new_repo); vocab_fast "$r"; echo b > "$r/spec/vocab/a.yaml"
run_expect vocab-job "$r" 0 "goal G-VOCAB-CHECK-FAST: pass (6 checks)" "unittest" "--job checks" PYTHONPATH="$stubs"
rm -rf "$stubs"

r=$(new_repo); fake "$r" scripts/check-c23-subset.sh 'echo "c23: 12 allowed probes ok on 2 toolchains, 0 banned uses"'
env_expect c23-two-toolchains "$r" G-CORE-C23-SUBSET "goal G-CORE-C23-SUBSET: pass (1 checks)" 0 "" X=1

r=$(new_repo); fake "$r" scripts/check-c23-subset.sh 'echo "c23: 12 allowed probes ok on 1 toolchains, 0 banned uses"'
env_expect c23-one-toolchain "$r" G-CORE-C23-SUBSET "goal G-CORE-C23-SUBSET: FAIL (1 of 1 checks)" 1 "" X=1

r=$(new_repo); fake "$r" scripts/check-c23-subset.sh 'echo "c23: 12 allowed probes ok on 2 toolchains, 0 banned uses"'
env_expect c23-no-clang "$r" G-CORE-C23-SUBSET "goal G-CORE-C23-SUBSET: FAIL (1 of 1 checks)" 1 "FAIL  need: clang missing" PATH="$no_clang"
rm -rf "$no_clang"

cases=$((cases + 1))
if ! "$goals" --list | grep -qx 'G-REPO-CLAUDEMD'; then
  echo "FAIL list: G-REPO-CLAUDEMD not listed" >&2
  failed=$((failed + 1))
fi

echo "test-goals: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
