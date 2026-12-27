#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail
unset OZEN_MAINTAINER GITHUB_REPOSITORY GITHUB_EVENT_NAME

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0
E="X=1"
NR=146819854+atsuki-seo@users.noreply.github.com
OTHER=me@personal; OTHER=$OTHER.test

new_repo() {
  local d
  d=$(mktemp -d -p "$work")
  git -C "$d" init -q
  printf '%s\n' "$d"
}

commit() {
  git -C "$1" add -A
  git -C "$1" -c user.name=t -c user.email=$NR -c core.hooksPath=/dev/null commit -q --allow-empty -m "${2:-base}"
}

# expect NAME REPO "SUBCOMMAND [ARG...]" STATUS LAST-LINE-REGEX [OUTPUT-REGEX]
expect() {
  local name=$1 repo=$2 sub=$3 want_status=$4 want_last=$5 want_grep=${6-} got st bad=""
  cases=$((cases + 1))
  set +e
  # shellcheck disable=SC2086
  got=$(cd "$repo" && env $E python3 -B "$here/rules_repo.py" $sub 2>&1)
  st=$?
  set -e
  [ "$st" -eq "$want_status" ] || bad="$bad status $st, want $want_status;"
  grep -qE -- "$want_last" <<< "$(tail -n 1 <<< "$got")" || bad="$bad last line not /$want_last/;"
  if [ -n "$want_grep" ] && ! grep -qE -- "$want_grep" <<< "$got"; then bad="$bad output lacks /$want_grep/;"; fi
  if [ -n "$bad" ]; then
    echo "FAIL $name:$bad got '$(tr '\n' ';' <<< "$got")'" >&2
    failed=$((failed + 1))
  fi
}

# ---- spdx ----
spdx_repo() {
  local r; r=$(new_repo); mkdir -p "$r/scripts"
  printf '#!/bin/sh\nif [ "${1:-}" = --list ]; then printf "a\\nb\\nc\\n"; exit 0; fi\necho "spdx: %s files checked, 0 missing, 0 wrong"\n' "$1" > "$r/scripts/check-spdx.sh"
  chmod +x "$r/scripts/check-spdx.sh"
  printf '%s\n' "$r"
}
expect spdx-good "$(spdx_repo 3)" spdx 0 '^spdx: 4 items, 0 failed$'
expect spdx-count-differs "$(spdx_repo 4)" spdx 1 '^spdx: 5 items, 1 failed$' '^FAIL  spdx --list count'
r=$(spdx_repo 3); sed -i 's/^echo "spdx: .*/echo "spdx: 3 files checked, 1 missing, 0 wrong"; exit 1/' "$r/scripts/check-spdx.sh"
expect spdx-missing-header "$r" spdx 1 '^spdx: 1 items, 1 failed$' '^FAIL  spdx: '
r=$(new_repo); mkdir -p "$r/scripts"
printf '#!/bin/sh\n[ "${1:-}" = --list ] && exit 0\necho "spdx: 0 files checked, 0 missing, 0 wrong"\n' > "$r/scripts/check-spdx.sh"; chmod +x "$r/scripts/check-spdx.sh"
expect spdx-empty-input "$r" spdx 1 '^spdx: 1 items, 2 failed$'

# ---- license-text, readme-license, notice ----
licenses() {
  printf 'Permission is hereby granted, free of charge\nCopyright (c) 2026 atsuki.seo\n' > "$1/LICENSE-MIT"
  printf 'Version 2.0, January 2004\n' > "$1/LICENSE-APACHE"
  printf 'Attribution 4.0 International\n' > "$1/LICENSE-CC-BY-4.0"
  commit "$1"
}
r=$(new_repo); licenses "$r"
expect license-good "$r" license-text 0 '^license-text: 5 items, 0 failed$'
r=$(new_repo); licenses "$r"; printf 'Copyright (c) <year> <copyright holders>\n' >> "$r/LICENSE-MIT"; commit "$r"
expect license-placeholder "$r" license-text 1 '^license-text: 5 items, 1 failed$' '^FAIL  MIT placeholders'
r=$(new_repo); licenses "$r"; printf 'Apache\n' > "$r/LICENSE-APACHE"; commit "$r"
expect license-apache-version "$r" license-text 1 '^license-text: 4 items, 1 failed$' '^FAIL  Apache version'
expect license-empty-input "$(new_repo)" license-text 1 '^license-text: 0 items, 5 failed$'

readme_license() {
  local r; r=$(new_repo)
  {
    echo '| `tools/`, `scripts/`, `spec/coverage/` | MIT OR Apache-2.0 |'
    [ "$1" = nodocs ] || echo '| `docs/`, `plans/` | CC-BY-4.0 |'
    echo 'Recipes you write in Ozen and the schedules and IR the compiler produces are yours; the Ozen licenses do not apply to them.'
  } > "$r/README.md"
  commit "$r"
  printf '%s\n' "$r"
}
expect readme-license-good "$(readme_license ok)" readme-license 0 '^readme-license: 3 items, 0 failed$'
expect readme-license-no-docs-row "$(readme_license nodocs)" readme-license 1 '^readme-license: 2 items, 1 failed$' '^FAIL  docs row'
expect readme-license-empty-input "$(new_repo)" readme-license 1 '^readme-license: 0 items, 3 failed$'

notice_repo() {
  local r; r=$(new_repo); mkdir -p "$r/data/mext-fct-2023"
  printf '日本食品標準成分表（八訂）増補2023年から引用\n' > "$r/NOTICE"
  {
    printf '日本食品標準成分表（八訂）増補2023年から引用\n- Source URL: https://www.mext.go.jp/a_menu/syokuhinseibun/mext_01110.html\n'
    printf -- '- Retrieved: 2026-01-02\n- File: data.xlsx\n'
    [ "$1" = nosha ] || printf -- '- SHA-256: %s\n' "$(printf '0%.0s' $(seq 1 64))"
  } > "$r/data/mext-fct-2023/README.md"
  commit "$r"
  printf '%s\n' "$r"
}
expect notice-good "$(notice_repo ok)" notice 0 '^notice: 6 items, 0 failed$'
expect notice-no-sha "$(notice_repo nosha)" notice 1 '^notice: 5 items, 1 failed$' '^FAIL  SHA-256'
expect notice-empty-input "$(new_repo)" notice 1 '^notice: 0 items, 6 failed$'

# ---- no-third-party ----
third_party() {
  local r i; r=$(new_repo); mkdir -p "$r/scripts"
  for i in $(seq 1 19); do echo "vendor$i"; done > "$r/scripts/rc-third-party.txt"
  echo "$1" >> "$r/scripts/rc-third-party.txt"
  echo "$2" > "$r/notes.txt"
  commit "$r"
  printf '%s\n' "$r"
}
expect third-party-clean "$(third_party vendor20 'plain text')" no-third-party 0 '^no-third-party: 2 items, 0 failed$'
expect third-party-match "$(third_party vendor20 'uses Vendor7 inside')" no-third-party 1 '^no-third-party: 2 items, 1 failed$' '^FAIL  matches: 1 of'
expect third-party-broken-pattern "$(third_party 'vendor20(' 'plain text')" no-third-party 1 '^no-third-party: 2 items, 1 failed$' 'do not compile'
expect third-party-few-patterns "$(third_party '' 'plain text')" no-third-party 1 '^no-third-party: 2 items, 1 failed$' '^FAIL  patterns >= 20'
expect third-party-empty-input "$(new_repo)" no-third-party 1 '^no-third-party: [0-9]+ items, [1-9][0-9]* failed$'

# ---- public ----
PERSONAL=/fixture-hom; PERSONAL=${PERSONAL}e/someone
# public_repo PATTERN TEXT [MESSAGE]: a list of PATTERN and a second pattern, a file of TEXT, one commit of MESSAGE.
public_repo() {
  local r; r=$(new_repo); mkdir -p "$r/scripts"
  {
    printf '# REGEX<TAB>REASON\n'
    [ -z "$1" ] || printf '%s\tthe fixture home folder\n' "$1"
    printf 'fixture-revie[w]\tthe fixture review folder\n'
  } > "$r/scripts/personal-patterns.txt"
  printf '%s\n' "$2" > "$r/notes.txt"
  commit "$r" "${3:-base}"
  printf '%s\n' "$r"
}
expect public-clean "$(public_repo '/fixture-hom[e]/' 'plain text')" public 0 '^public: [1-9][0-9]* items, 0 failed$'
expect public-file "$(public_repo '/fixture-hom[e]/' "see $PERSONAL/notes")" public 1 '^public: [1-9][0-9]* items, 1 failed$' \
  "^      \| notes.txt:1:see $PERSONAL/notes\$"
r=$(public_repo '/fixture-hom[e]/' 'plain text'); commit "$r" "copied from $PERSONAL"
E="OZEN_PUSH_RANGE=HEAD~1..HEAD"
expect public-message "$r" public 1 '^public: [1-9][0-9]* items, 1 failed$' "^      \| [0-9a-f]+ copied from $PERSONAL\$"
commit "$r" later; E="OZEN_PUSH_RANGE=HEAD~2..HEAD"
expect public-message-older "$r" public 1 '^public: [1-9][0-9]* items, 1 failed$' "^      \| [0-9a-f]+ copied from $PERSONAL\$"
E="X=1"
expect public-self "$(public_repo '/fixture-home/' 'plain text')" public 1 '^public: [1-9][0-9]* items, 1 failed$' \
  '^      \| scripts/personal-patterns.txt:2:/fixture-home/'
r=$(new_repo); mkdir -p "$r/scripts"; : > "$r/scripts/personal-patterns.txt"; printf 'plain text\n' > "$r/notes.txt"; commit "$r"
expect public-empty-list "$r" public 1 '^public: [0-9]+ items, [1-9][0-9]* failed$' '^FAIL  lines of scripts/personal-patterns.txt: examined nothing$'
expect public-bad-regex "$(public_repo '/fixture-hom[z-a]/' 'plain text')" public 1 '^public: [1-9][0-9]* items, 1 failed$' \
  '^      \| scripts/personal-patterns.txt:2: does not compile'
expect public-outside-subset "$(public_repo '/fixture-hom.*/' 'plain text')" public 1 '^public: [1-9][0-9]* items, 1 failed$' \
  '^      \| scripts/personal-patterns.txt:2: not literal characters and bracket expressions'

# ---- agent-settings ----
agent_repo() {
  local r; r=$(new_repo); mkdir -p "$r/.claude" "$r/scripts"
  echo "commits use $NR" > "$r/CLAUDE.md"
  [ "$1" = nomail ] && echo "nothing" > "$r/AGENTS.md" || echo "commits use $NR" > "$r/AGENTS.md"
  printf '{"permissions": {"allow": ["Bash(ls:*)", "Bash(cat:*)"]}}\n' > "$r/.claude/settings.json"
  printf 'Bash(cat:*)\nBash(ls:*)\n' > "$r/scripts/agent-allow.txt"
  case "$1" in
    differs) printf 'Bash(cat:*)\n' > "$r/scripts/agent-allow.txt" ;;
    writes) printf '{"permissions": {"allow": ["Bash(git push:*)"]}}\n' > "$r/.claude/settings.json"; printf 'Bash(git push:*)\n' > "$r/scripts/agent-allow.txt" ;;
  esac
  commit "$r"
  printf '%s\n' "$r"
}
expect agent-good "$(agent_repo ok)" agent-settings 0 '^agent-settings: 5 items, 0 failed$'
expect agent-allow-writes "$(agent_repo writes)" agent-settings 1 '^agent-settings: 4 items, 1 failed$' '^FAIL  writing commands'
expect agent-empty-input "$(new_repo)" agent-settings 1 '^agent-settings: [0-9]+ items, [1-9][0-9]* failed$'

# ---- setup ----
setup_repo() {
  local r; r=$(new_repo); mkdir -p "$r/scripts" "$r/.githooks"
  echo "$1" > "$r/scripts/setup.sh"
  echo '#!/bin/sh' > "$r/.githooks/pre-commit"; cp "$r/.githooks/pre-commit" "$r/.githooks/pre-push"
  git -C "$r" add -A
  git -C "$r" update-index --chmod=+x .githooks/pre-commit
  [ "${2-}" = nopush ] || git -C "$r" update-index --chmod=+x .githooks/pre-push
  git -C "$r" -c user.name=t -c user.email=$NR -c core.hooksPath=/dev/null commit -q -m base
  printf '%s\n' "$r"
}
expect setup-good "$(setup_repo 'git config core.hooksPath .githooks')" setup 0 '^setup: 3 items, 0 failed$'
expect setup-installs "$(setup_repo 'sudo apt-get install foo')" setup 1 '^setup: 3 items, 1 failed$' '^FAIL  install commands'
expect setup-empty-input "$(new_repo)" setup 1 '^setup: 2 items, 3 failed$'

# ---- workflows ----
wf_repo() {
  local r; r=$(new_repo)
  mkdir -p "$r/.github/workflows" "$r/scripts" "$r/ci"
  cp "$here/../.github/workflows/ci.yml" "$here/../.github/workflows/release.yml" "$here/../.github/workflows/agents.yml" "$r/.github/workflows/"
  cp "$here/../ci/goals.tsv" "$r/ci/"
  cp "$here/check-release-tag.sh" "$r/scripts/"
  touch "$r/scripts/goals.py" "$r/scripts/check-selftests.sh" "$r/scripts/run-cli-tests.sh" "$r/scripts/rules_repo.py" \
    "$r/scripts/test-x.sh"
  git -C "$r" add -A
  printf '%s\n' "$r"
}
wf_edit() {
  python3 - "$1/.github/workflows/$2" "$3" "$4" <<'PY'
import sys
p, a, b = sys.argv[1:]
s = open(p).read()
if a not in s:
    sys.exit("the text to edit is not in the file: " + a)
open(p, "w").write(s.replace(a, b))
PY
}
expect workflows-good "$(wf_repo)" workflows 0 '^workflows: [0-9]+ items, 0 failed$'
r=$(wf_repo); wf_edit "$r" agents.yml "          ref: \${{ github.event.pull_request.head.sha || github.sha }}" ""
expect workflows-pr-merge-checkout "$r" workflows 1 '^workflows: [0-9]+ items, 1 failed$' '^FAIL  agents: pull request head'
r=$(wf_repo); wf_edit "$r" ci.yml "group: ci-\${{ github.ref }}-\${{ github.event_name }}-\${{ github.event_name == 'push' && 'push' || github.run_id }}" "group: ci-\${{ github.ref }}-\${{ github.event_name }}"
expect workflows-concurrency "$r" workflows 1 '^workflows: [0-9]+ items, 1 failed$' '^FAIL  ci: concurrency group'
r=$(wf_repo); wf_edit "$r" ci.yml "OZEN_OOM_SHARD: 2/2" "OZEN_OOM_SHARD: 1/2"
expect workflows-oom-shard-lost "$r" workflows 1 '^workflows: [0-9]+ items, 1 failed$' '^FAIL  oom: '
r=$(wf_repo); wf_edit "$r" ci.yml "OZEN_OOM_SHARD: 1/2" "OZEN_OOM_SHARD: 1/3"; wf_edit "$r" ci.yml "OZEN_OOM_SHARD: 2/2" "OZEN_OOM_SHARD: 2/3"
expect workflows-oom-shard-count "$r" workflows 1 '^workflows: [0-9]+ items, 1 failed$' '^FAIL  oom: '
r=$(wf_repo); sed -i 's/^\(G-CORE-OOM\t\)oom-1,oom-2\t/\1oom-1\t/' "$r/ci/goals.tsv"
expect workflows-oom-gates "$r" workflows 1 '^workflows: [0-9]+ items, 1 failed$' '^FAIL  oom: '
r=$(wf_repo); wf_edit "$r" agents.yml "run: bash scripts/goals.sh --lint" "run: @LINT@"
wf_edit "$r" agents.yml "run: bash scripts/goals.sh --job agents" "run: bash scripts/goals.sh --lint"; wf_edit "$r" agents.yml "run: @LINT@" "run: bash scripts/goals.sh --job agents"
expect workflows-lint-after-job "$r" workflows 1 '^workflows: [0-9]+ items, 1 failed$' '^FAIL  agents: one lint step'
r=$(wf_repo); wf_edit "$r" agents.yml "      GH_TOKEN: \${{ github.token }}" "      GH_TOKEN: \${{ github.token }}
      OZEN_CI_SKIPS_OK: 1"
expect workflows-skips-ok "$r" workflows 1 '^workflows: [0-9]+ items, 1 failed$' '^      \| \.github/workflows/agents\.yml:[0-9]+: +OZEN_CI_SKIPS_OK: 1$'
r=$(wf_repo); printf '#!/bin/sh\nOZEN_CI_SKIPS_OK=1 scripts/check-selftests.sh\n' > "$r/scripts/run-x.sh"; git -C "$r" add -A
expect workflows-skips-ok-script "$r" workflows 1 '^workflows: [0-9]+ items, 1 failed$' '^      \| scripts/run-x\.sh:2:OZEN_CI_SKIPS_OK=1 '
r=$(wf_repo); printf '#!/bin/sh\n[ "${OZEN_CI_SKIPS_OK:-}" = 1 ]\n' > "$r/scripts/check-selftests.sh"; git -C "$r" add -A
expect workflows-skips-ok-allowed "$r" workflows 0 '^workflows: [0-9]+ items, 0 failed$'
r=$(wf_repo); rm "$r/scripts/run-cli-tests.sh"; git -C "$r" add -A
expect workflows-skips-ok-stale-exclude "$r" workflows 1 '^workflows: [0-9]+ items, 1 failed$' \
  '^      \| exclude scripts/run-cli-tests\.sh matches no file$'
r=$(wf_repo); wf_edit "$r" agents.yml "      - uses: actions/upload-artifact@v4" "      - run: bash scripts/check-schedule-age.sh
      - uses: actions/upload-artifact@v4"
expect workflows-schedule-step "$r" workflows 1 '^workflows: [0-9]+ items, 1 failed$' \
  '^      \| \.github/workflows/agents\.yml:[0-9]+:.*check-schedule-age\.sh$'
r=$(wf_repo); sed -i 's/^\(G-REPO-SCHEDULE-AGE\tagents\t\)maintainer\t/\1all\t/' "$r/ci/goals.tsv"
expect workflows-schedule-tier "$r" workflows 1 '^workflows: [0-9]+ items, 1 failed$' '^FAIL  G-REPO-SCHEDULE-AGE: '
r=$(wf_repo); sed -i '/^G-REPO-SCHEDULE-AGE\t/d' "$r/ci/goals.tsv"
expect workflows-schedule-no-row "$r" workflows 1 '^workflows: [0-9]+ items, 1 failed$' '^FAIL  G-REPO-SCHEDULE-AGE: '
expect workflows-empty-input "$(new_repo)" workflows 1 '^workflows: [0-9]+ items, [1-9][0-9]* failed$'
# job_set REPO WORKFLOW JOB KEY VALUE: sets the job's top-level key (none removes it); publish's wait is the key wait.
job_set() {
  python3 - "$1/.github/workflows/$2" "$3" "$4" "$5" <<'PY'
import re, sys
p, job, key, value = sys.argv[1:]
s = open(p).read()
if key == "wait":
    s, n = re.subn(r"(check-ci-green\.sh .*--wait )[0-9]+", r"\g<1>" + value, s)
    if n != 1:
        sys.exit("no single wait in " + p)
    open(p, "w").write(s)
    sys.exit()
m = re.search(r"^  %s:\n((?:    .*\n|\s*\n)*)" % re.escape(job), s, re.M)
if not m:
    sys.exit("no job %s in %s" % (job, p))
body = re.sub(r"^    %s: .*\n" % re.escape(key), "", m.group(1), flags=re.M)
if value != "none":
    body = "    %s: %s\n" % (key, value) + body
open(p, "w").write(s[:m.start(1)] + body + s[m.end(1):])
PY
}
wait_repo() { # WAIT PUBLISH-TIMEOUT
  local r; r=$(wf_repo)
  job_set "$r" release.yml publish wait "$1"; job_set "$r" release.yml publish timeout-minutes "$2"
  printf '%s\n' "$r"
}
W="^ok    release: publish's --wait"
expect wait-ok "$(wait_repo 7800 140)" workflows 0 '^workflows: [0-9]+ items, 0 failed$' "$W 7800 >= 60 x 120 \+ 600 .*tools\$"
r=$(wait_repo 7800 140); job_set "$r" ci.yml tools timeout-minutes 30
expect wait-short "$r" workflows 1 '^workflows: [0-9]+ items, 1 failed$' "^FAIL  release: publish's --wait 7800 >= 60 x 135 \+ 600 "
expect publish-timeout-short "$(wait_repo 7800 139)" workflows 1 '^workflows: [0-9]+ items, 1 failed$' "^FAIL  release: publish's timeout-minutes 139 "
expect publish-timeout-none "$(wait_repo 7800 none)" workflows 1 '^workflows: [0-9]+ items, 1 failed$' "^FAIL  release: publish's timeout-minutes None "
r=$(wait_repo 28500 485); job_set "$r" ci.yml tools timeout-minutes none
expect wait-no-timeout "$r" workflows 0 '^workflows: [0-9]+ items, 0 failed$' "$W 28500 >= 60 x 465 \+ 600 "
r=$(wait_repo 7800 140); job_set "$r" ci.yml gate timeout-minutes 600; job_set "$r" ci.yml gate if "github.event_name == 'schedule'"
expect wait-tag-if "$r" workflows 0 '^workflows: [0-9]+ items, 0 failed$' "$W 7800 >= 60 x 120 \+ 600 "
r=$(wait_repo 7800 140); job_set "$r" ci.yml gate timeout-minutes 600; job_set "$r" ci.yml gate if "\${{ !cancelled() && startsWith(github.ref, 'refs/tags/v') }}"
expect wait-tag-if-runs "$r" workflows 1 '^workflows: [0-9]+ items, 1 failed$' "^FAIL  release: publish's --wait 7800 >= 60 x 615 \+ 600 "
r=$(wait_repo 7800 140); job_set "$r" ci.yml gate if "github.actor == 'someone'"
expect wait-if-unread "$r" workflows 1 '^workflows: [0-9]+ items, 1 failed$' "^FAIL  ci: the if of gate, read on a v\* tag: "

# ---- lint-budget ----
budget_repo() { # LINT-TIME-CONTENT (@HEAD: the commit's SHA; none: no file); its goals.sh leaves a mark if run
  local r; r=$(new_repo); mkdir -p "$r/scripts"
  printf '#!/bin/sh\ntouch ran\nexit 1\n' > "$r/scripts/goals.sh"; chmod +x "$r/scripts/goals.sh"
  commit "$r"
  mkdir -p "$r/out/goals"
  [ "$1" = none ] || printf '%s\n' "${1//@HEAD/$(git -C "$r" rev-parse HEAD)}" > "$r/out/goals/lint-time.txt"
  printf '%s\n' "$r"
}
r=$(budget_repo $'@HEAD\nlint: 2 goals, 500 ms')
expect lint-budget-file "$r" "lint-budget 20000" 0 '^lint-budget: 4 items, 0 failed$' '^ok    lint time <= 20000 ms \(500 ms\)$'
cases=$((cases + 1))
if [ -e "$r/ran" ]; then echo "FAIL lint-budget-no-lint: lint-budget ran the lint" >&2; failed=$((failed + 1)); fi
expect lint-budget-over "$(budget_repo $'@HEAD\nlint: 2 goals, 500 ms')" "lint-budget 400" 1 '^lint-budget: 4 items, 1 failed$' '^FAIL  lint time <= 400 ms \(500 ms\)$'
expect lint-budget-missing "$(budget_repo none)" "lint-budget 20000" 1 '^lint-budget: 0 items, 1 failed$' '^FAIL  out/goals/lint-time.txt: missing'
expect lint-budget-stale "$(budget_repo $'0123456789012345678901234567890123456789\nlint: 2 goals, 500 ms')" "lint-budget 20000" 1 \
  '^lint-budget: 4 items, 1 failed$' '^FAIL  out/goals/lint-time.txt names HEAD: 0123456789012345678901234567890123456789$'
expect lint-budget-no-goals "$(budget_repo $'@HEAD\nlint: 0 goals, 500 ms')" "lint-budget 20000" 1 '^lint-budget: 2 items, 1 failed$' '^FAIL  lint goals: examined nothing$'
expect lint-budget-unreadable "$(budget_repo $'@HEAD\nlint goals')" "lint-budget 20000" 1 '^lint-budget: 1 items, 1 failed$' "^FAIL  lint line: 'lint goals'$"
expect lint-budget-empty-input "$(new_repo)" "lint-budget 20000" 1 '^lint-budget: [0-9]+ items, [1-9][0-9]* failed$'

# ---- rulesync ----
rulesync_repo() {
  local r; r=$(new_repo); mkdir -p "$r/scripts" "$r/.rulesync/rules"
  printf 'CLAUDE.md\nAGENTS.md\n' > "$r/scripts/agent-outputs.txt"
  echo a > "$r/CLAUDE.md"; echo a > "$r/AGENTS.md"
  printf '// SPDX\n{\n  "targets": ["claudecode", "agentsmd", "codexcli", "cursor", "copilot"],\n  "features": ["rules", "permissions"]\n}\n' > "$r/rulesync.jsonc"
  printf -- '---\nroot: true\n---\n' > "$r/.rulesync/rules/overview.md"
  printf 'node 24.22.2\nrulesync 43.4.2 npx\n' > "$r/toolchain.txt"
  printf '#!/bin/sh\n%s\n' "$1" > "$r/scripts/rulesync.sh"; chmod +x "$r/scripts/rulesync.sh"
  commit "$r"
  printf '%s\n' "$r"
}
expect rulesync-good "$(rulesync_repo 'exit 0')" rulesync 0 '^rulesync: 9 items, 0 failed$'
expect rulesync-check-fails "$(rulesync_repo '[ "$2" = --check ] && exit 1; exit 0')" rulesync 1 '^rulesync: 9 items, 1 failed$' '^FAIL  generate --check'
expect rulesync-empty-input "$(new_repo)" rulesync 1 '^rulesync: [0-9]+ items, [1-9][0-9]* failed$'

# ---- release-published ----
mkdir -p "$work/bin" "$work/dl/pkg/ozen-0.1.0/bin"
printf '#!/bin/sh\necho "ozen 0.1.0"\n' > "$work/dl/pkg/ozen-0.1.0/bin/ozen"; chmod +x "$work/dl/pkg/ozen-0.1.0/bin/ozen"
tar czf "$work/dl/ozen-0.1.0-linux-x86_64.tar.gz" -C "$work/dl/pkg" ozen-0.1.0
echo mac > "$work/dl/ozen-0.1.0-macos-universal.tar.gz"; echo wasm > "$work/dl/ozen-0.1.0-wasm.zip"
(cd "$work/dl" && sha256sum ozen-0.1.0-linux-x86_64.tar.gz ozen-0.1.0-macos-universal.tar.gz ozen-0.1.0-wasm.zip > SHA256SUMS)
cat > "$work/bin/gh" <<'SH'
#!/bin/sh
case "$1 $2" in
  "release view") printf '%s\n' $FAKE_ASSETS ;;
  "release download") cp "$FAKE_DL"/ozen-* "$FAKE_DL"/SHA256SUMS "$5/" ;;
  "run list") echo "$FAKE_RUN" ;;
  "api repos/atsuki-seo/Ozen/contents/reference/ai-guide.md?ref=v0.1.0") echo "$FAKE_GUIDE" ;;
  *) exit 1 ;;
esac
SH
chmod +x "$work/bin/gh"
ASSETS="ozen-0.1.0-linux-x86_64.tar.gz ozen-0.1.0-macos-universal.tar.gz ozen-0.1.0-wasm.zip SHA256SUMS"
release_repo() {
  local r; r=$(new_repo)
  echo 0.1.0 > "$r/VERSION"
  commit "$r"
  git -C "$r" tag v0.1.0
  printf '%s\n' "$r"
}
# run_release NAME ASSETS RUN GUIDE STATUS LAST [OUTPUT-REGEX]
run_release() {
  local name=$1 r
  r=$(release_repo)
  PATH="$work/bin:$PATH" FAKE_DL="$work/dl" FAKE_ASSETS=$2 FAKE_RUN=$3 FAKE_GUIDE=$4 expect "$name" "$r" release-published "$5" "$6" "${7-}"
}
run_release release-good "$ASSETS" "9 success" reference/ai-guide.md 0 '^release-published: 4 items, 0 failed$'
run_release release-missing-asset "ozen-0.1.0-linux-x86_64.tar.gz SHA256SUMS" "9 success" reference/ai-guide.md 1 '^release-published: 4 items, 1 failed$' '^FAIL  assets'
run_release release-run-failed "$ASSETS" "9 failure" reference/ai-guide.md 1 '^release-published: 4 items, 1 failed$' '^FAIL  release run'
run_release release-no-guide "$ASSETS" "9 success" "" 1 '^release-published: 4 items, 1 failed$' '^FAIL  guide at the tag'
run_release release-empty-input "" "" "" 1 '^release-published: [0-9]+ items, [1-4] failed$'

# ---- version ----
# version_repo STD SARIF-OUT BINARY [ESTIMATES-OUT [BUNDLE-HEADER-LINE]]
version_repo() {
  local r; r=$(new_repo); mkdir -p "$r/stdlib" "$r/tests/golden/api" "$r/tests/golden/bundle/head" "$r/build/core-gcc-release"
  echo 0.1.0 > "$r/VERSION"
  printf 'package std\n  version: "%s"\n' "$1" > "$r/stdlib/package.ozen"
  echo '{"x":1}' > "$r/tests/golden/a.out"
  printf '%s\n' "${4-estimates version={{ESTIMATES_VERSION}} sources=}" > "$r/tests/golden/es.out"
  printf 'bundle {\n  std: "{{STD_VERSION}}"\n%s\n}\n' "${5-  estimates: \"{{ESTIMATES_VERSION}}\"}" \
    > "$r/tests/golden/bundle/head/expected.out"
  printf 'bundle {\n  std: "0.1.0"\n  estimates: "0.1.0"\n}\n' > "$r/tests/golden/bundle/input.ozen"
  echo "$2" > "$r/tests/golden/api/sarif-mapping.out"
  printf '#!/bin/sh\necho "ozen %s"\n' "$3" > "$r/build/core-gcc-release/ozen"; chmod +x "$r/build/core-gcc-release/ozen"
  commit "$r"
  printf '%s\n' "$r"
}
expect version-good "$(version_repo 0.1.0 '"version":"{{STD_VERSION}}"' 0.1.0)" version 0 '^version: 17 items, 0 failed$'
expect version-binary-differs "$(version_repo 0.1.0 '{{STD_VERSION}}' 0.2.0)" version 1 '^version: 17 items, 1 failed$' '^FAIL  ozen --version'
expect version-stdlib-differs "$(version_repo 0.2.0 '{{STD_VERSION}}' 0.1.0)" version 1 '^version: 16 items, 1 failed$' '^FAIL  stdlib version'
expect version-literal-in-golden "$(version_repo 0.1.0 '"name":"ozen","version":"0.1.0" {{STD_VERSION}}' 0.1.0)" version 1 '^version: 17 items, 1 failed$' '^FAIL  literal SARIF'
expect version-no-placeholder "$(version_repo 0.1.0 'none' 0.1.0)" version 1 '^version: 17 items, 1 failed$' '^FAIL  SARIF placeholder'
ES_JSON='{"estimates":{"on":true,"version":"{{ESTIMATES_VERSION}}","sources":[]}}'
expect estimates-placeholder-in-json "$(version_repo 0.1.0 '{{STD_VERSION}}' 0.1.0 "$ES_JSON")" version 0 '^version: 17 items, 0 failed$'
expect estimates-literal-in-golden "$(version_repo 0.1.0 '{{STD_VERSION}}' 0.1.0 'estimates version=0.1.0 sources=provisional')" \
  version 1 '^version: 17 items, 1 failed$' '^FAIL  literal estimates version'
expect estimates-literal-in-json "$(version_repo 0.1.0 '{{STD_VERSION}}' 0.1.0 "${ES_JSON/'{{ESTIMATES_VERSION}}'/0.1.0}")" \
  version 1 '^version: 17 items, 1 failed$' '^FAIL  literal estimates version'
expect estimates-literal-in-bundle-header "$(version_repo 0.1.0 '{{STD_VERSION}}' 0.1.0 x '  estimates: "0.1.0"')" \
  version 1 '^version: 17 items, 1 failed$' '^FAIL  literal estimates version'
expect version-empty-input "$(new_repo)" version 1 '^version: [0-9]+ items, [1-9][0-9]* failed$'

# ---- est-version ----
# est_repo TAG: a commit of VERSION 0.1.0, estimates 0.1.0 and two definition files, tagged TAG unless it is empty.
est_repo() {
  local r; r=$(new_repo); mkdir -p "$r/estimates"
  echo 0.1.0 > "$r/VERSION"
  printf 'package estimates {\n  version: "0.1.0"\n}\n' > "$r/estimates/package.ozen"
  printf 'source cdc { kind: primary, url: "https://example.org/a" }\n' > "$r/estimates/sources.ozen"
  printf '// the wait\nproperty waitLimit = 2 h @source(cdc)\n' > "$r/estimates/prelude.ozen"
  printf 'ingredient Egg {\n  done: 3..5 min @source(provisional)\n}\n' > "$r/estimates/ingredients.ozen"
  commit "$r"
  [ -z "$1" ] || git -C "$r" tag "$1"
  printf '%s\n' "$r"
}
# est_change REPO VERSION ESTIMATES-VERSION EDIT: a second commit; EDIT is def (a definition), note (a comment and a
# source), new (a new definition file) or none.
est_change() {
  echo "$2" > "$1/VERSION"
  sed -i "s/version: \"[^\"]*\"/version: \"$3\"/" "$1/estimates/package.ozen"
  case $4 in
    def) sed -i 's/2 h/3 h/' "$1/estimates/prelude.ozen" ;;
    note) printf '/* the wait, by the\n   guide */\n// the wait\nproperty waitLimit =   2 h @source(other, location: "page (3)")\n' \
      > "$1/estimates/prelude.ozen" ;;
    new) printf 'property riseTime = 4..8 min/L @source(provisional)\n' > "$1/estimates/rise.ozen" ;;
  esac
  commit "$1" change
}
r=$(est_repo v0.1.0); est_change "$r" 0.1.0 0.1.0 def
expect est-version-no-release "$r" est-version 0 '^est-version: 2 items, 0 failed$' '^ok    .*no release prepared'
r=$(est_repo v0.1.0); est_change "$r" 0.2.0 0.2.0 def
expect est-version-raised "$r" est-version 0 '^est-version: 2 items, 0 failed$'
r=$(est_repo v0.1.0); est_change "$r" 0.2.0 0.1.0 def
expect est-version-not-raised "$r" est-version 1 '^est-version: 2 items, 1 failed$' '^FAIL  .*estimates/prelude\.ozen'
r=$(est_repo v0.1.0); est_change "$r" 0.2.0 0.2.0 none
expect est-version-raised-alone "$r" est-version 1 '^est-version: 2 items, 1 failed$' '^FAIL  .*0\.2\.0'
r=$(est_repo v0.1.0); est_change "$r" 0.2.0 0.1.0 note
expect est-version-comment-only "$r" est-version 0 '^est-version: 2 items, 0 failed$'
r=$(est_repo v0.1.0); est_change "$r" 0.2.0 0.1.0 new
expect est-version-new-file "$r" est-version 1 '^est-version: 3 items, 1 failed$' '^FAIL  .*estimates/rise\.ozen'
r=$(est_repo ""); est_change "$r" 0.9.0 0.9.0 none; git -C "$r" tag v0.9.0
est_change "$r" 0.10.0 0.10.0 def; git -C "$r" tag v0.10.0; est_change "$r" 0.10.0 0.10.0 none
expect est-version-two-digit "$r" est-version 0 '^est-version: 2 items, 0 failed$' '^ok    .*VERSION 0\.10\.0 is v0\.10\.0.s, no release prepared'
r=$(est_repo ""); est_change "$r" 0.9.0 0.9.0 none; git -C "$r" tag v0.9.0; est_change "$r" 0.10.0 0.10.0 def
expect est-version-two-digit-raised "$r" est-version 0 '^est-version: 2 items, 0 failed$' '^ok    estimates version raised with its definitions'
r=$(est_repo ""); est_change "$r" 0.2.0 0.2.0 def
expect est-version-no-tag "$r" est-version 1 '^est-version: 1 items, 1 failed$' '^FAIL  .*no v\* tag; fetch the tags'

# ---- tools, selftests ----
tools_repo() {
  local r; r=$(new_repo); mkdir -p "$r/scripts"
  printf '# the pins\ngcc 14.2.0\nclang 17.0.0 linux\nxcode 26.0 ios\n' > "$r/toolchain.txt"
  printf '#!/bin/sh\n%s\n' "$1" > "$r/scripts/check-tools.sh"; chmod +x "$r/scripts/check-tools.sh"
  commit "$r"
  printf '%s\n' "$r"
}
expect tools-good "$(tools_repo 'echo "tools: 2 checked, 0 mismatched"')" tools 0 '^tools: 3 items, 0 failed$'
expect tools-count-differs "$(tools_repo 'echo "tools: 3 checked, 0 mismatched"')" tools 1 '^tools: 4 items, 1 failed$' '^FAIL  tools count'
expect tools-empty-input "$(new_repo)" tools 1 '^tools: [0-9]+ items, [1-9][0-9]* failed$'

selftests_repo() {
  local r; r=$(new_repo); mkdir -p "$r/scripts"
  printf 'scripts/a.sh scripts/test-a.sh\nscripts/b.sh scripts/test-b.sh\nscripts/c.sh @gate scripts/test-c.sh\n# note\n' > "$r/scripts/selftests.txt"
  printf '#!/bin/sh\n%s\n' "$1" > "$r/scripts/check-selftests.sh"; chmod +x "$r/scripts/check-selftests.sh"
  commit "$r"
  printf '%s\n' "$r"
}
expect selftests-good "$(selftests_repo 'echo "selftests: 3 scripts, 0 without test, 0 without empty-input, 2 excused, 0 failed, 1 skipped"')" selftests 0 '^selftests: 4 items, 0 failed$'
expect selftests-failing "$(selftests_repo 'echo "failed: scripts/a.sh -> scripts/test-a.sh" >&2; echo "selftests: 3 scripts, 0 without test, 0 without empty-input, 2 excused, 1 failed"; exit 1')" selftests 1 '^selftests: 2 items, 1 failed$' '^      \| failed: scripts/a.sh'
expect selftests-empty-input "$(new_repo)" selftests 1 '^selftests: [0-9]+ items, [1-9][0-9]* failed$'

# ---- tools-ci ----
tools_ci() {
  local r; r=$(new_repo)
  mkdir -p "$r/scripts" "$r/ci" "$r/art/tools-linux" "$r/art/tools-ios"
  cp "$here/check-ci-tools.py" "$r/scripts/"
  printf 'gcc 14.2.0\nxcode 26.0\nndk 27.0\n' > "$r/toolchain.txt"
  printf 'linux ci.yml push\nios ci.yml schedule\nandroid ci.yml schedule\ntools ci.yml push\nagents agents.yml push\n' > "$r/ci/jobs.txt"
  echo 'gcc 14.2.0' > "$r/art/tools-linux/tools.txt"
  echo 'xcode 26.0' > "$r/art/tools-ios/tools.txt"
  commit "$r"
  printf '%s\n' "$r"
}
cat > "$work/bin/gh" <<'SH'
#!/bin/sh
[ "$1 $2 $3" = "run view 77" ] || exit 1
printf "%s\n" $FAKE_RAN
SH
tci() {
  local name=$1 r=$2 ran=$3 art=$4 status=$5 last=$6 grep=${7-}
  PATH="$work/bin:$PATH" FAKE_RAN=$ran OZEN_ARTIFACTS=$art GITHUB_RUN_ID=77 expect "$name" "$r" tools-ci "$status" "$last" "$grep"
}
r=$(tools_ci); tci tools-ci-ran "$r" "linux ios agents" "$r/art" 0 '^tools-ci: 6 items, 0 failed$'
r=$(tools_ci); echo 'gcc 14.1.0' > "$r/art/tools-linux/tools.txt"; tci tools-ci-mismatch "$r" "linux ios" "$r/art" 1 '^tools-ci: 4 items, 1 failed$' '^FAIL  ci-tools'
r=$(tools_ci); tci tools-ci-empty-input "$r" "" "$r/art" 1 '^tools-ci: 2 items, 2 failed$'

# ---- noreply ----
home=$(mktemp -d -p "$work")
E="HOME=$home GIT_CONFIG_NOSYSTEM=1 GITHUB_ACTIONS= OZEN_MAINTAINER="
nr_repo() { # NOTES-CONTENT [LIST-CONTENT]; the list defaults to the real one
  local r; r=$(new_repo); mkdir -p "$r/scripts"
  if [ -n "${2-}" ]; then printf '%s\n' "$2" > "$r/scripts/email-allowed.txt"; else cp "$here/email-allowed.txt" "$r/scripts/"; fi
  printf '%s\n' "$1" > "$r/notes.txt"
  commit "$r"
  git -C "$r" config --local user.email "$NR"
  printf '%s\n' "$r"
}
NRL='^noreply: 17 items, 0 failed$'
expect noreply-good "$(nr_repo notes)" noreply 0 "$NRL" '^ok    addresses in tracked files: 0 found, all allowed$'
expect noreply-allowed-addresses "$(nr_repo "write to t@example.org or noreply@github.com or $NR")" noreply 0 "$NRL" '^ok    addresses in tracked files: 3 found, all allowed$'
expect noreply-address-not-allowed "$(nr_repo "write to $OTHER")" noreply 1 '^noreply: 17 items, 1 failed$' "^FAIL  address not allowed: notes.txt:1:$OTHER\$"
expect noreply-partial-pattern "$(nr_repo 'write to me@example.org' "$(printf 'example\\.org\ta part of an address')")" noreply 1 '^noreply: [0-9]+ items, [1-9][0-9]* failed$' '^FAIL  address not allowed: notes.txt:1:me@example.org$'
expect noreply-list-no-reason "$(nr_repo notes '[A-Za-z]+@example\.org')" noreply 1 '^noreply: [0-9]+ items, [1-9][0-9]* failed$' '^FAIL  lines of scripts/email-allowed.txt: 1 of 1'
bad_list=$(printf '(broken\ta line that is no regular expression\n[A-Za-z0-9._%%+-]+@example\\.org\texamples')
expect noreply-list-bad-regex "$(nr_repo notes "$bad_list")" noreply 1 '^noreply: [0-9]+ items, [1-9][0-9]* failed$' 'not an extended regular expression|^FAIL  addresses in tracked files'
expect noreply-list-no-lines "$(nr_repo notes '# REGEX<TAB>REASON')" noreply 1 '^noreply: [0-9]+ items, [1-9][0-9]* failed$' '^FAIL  allowed addresses: '
r=$(nr_repo notes); git -C "$r" -c user.name=t -c user.email="$OTHER" commit -q --allow-empty -m other
expect noreply-commit-email-not-allowed "$r" noreply 1 '^noreply: 18 items, 1 failed$' '^FAIL  commit emails not allowed: 1 of 2'
r=$(nr_repo notes); git -C "$r" -c user.name=t -c user.email="$OTHER" tag -a v1 -m v1
expect noreply-tagger-not-allowed "$r" noreply 1 '^noreply: 18 items, 1 failed$' "^FAIL  annotated tags with a tagger not allowed: .*$OTHER"
r=$(nr_repo notes); git -C "$r" -c user.name=t -c user.email=$NR tag -a v1 -m v1; git -C "$r" tag v2
expect noreply-lightweight-tag "$r" noreply 0 '^noreply: 18 items, 0 failed$'
r=$(nr_repo notes); git -C "$r" config --local user.email "$OTHER"
expect noreply-local-email-not-allowed "$r" noreply 1 '^noreply: 17 items, 1 failed$' '^FAIL  local user.email not allowed'
r=$(nr_repo notes); git -C "$r" config --local --unset user.email
expect noreply-local-email-missing "$r" noreply 1 '^noreply: 17 items, 1 failed$' '^FAIL  local user.email not allowed'
E="HOME=$home GIT_CONFIG_NOSYSTEM=1 GITHUB_ACTIONS=true OZEN_MAINTAINER="
r=$(nr_repo notes); git -C "$r" config --local --unset user.email
expect noreply-actions-no-local-email "$r" noreply 0 '^noreply: 16 items, 0 failed$' '^skip  local user.email'
r=$(nr_repo notes); git -C "$r" config --local user.email "$OTHER"
expect noreply-actions-other-local-email "$r" noreply 1 '^noreply: 17 items, 1 failed$' '^FAIL  local user.email not allowed'
E="HOME=$home GIT_CONFIG_NOSYSTEM=1 GITHUB_ACTIONS= OZEN_MAINTAINER="
r=$(nr_repo notes); git -C "$r" config --local user.email 12345+someone@users.noreply.github.com
expect noreply-contributor-other-noreply "$r" noreply 0 "$NRL"
E="HOME=$home GIT_CONFIG_NOSYSTEM=1 GITHUB_ACTIONS= OZEN_MAINTAINER=1"
expect noreply-maintainer-other-noreply "$r" noreply 1 '^noreply: 17 items, 1 failed$' '^FAIL  local user.email of the maintainer'
expect noreply-maintainer-own-noreply "$(nr_repo notes)" noreply 0 "$NRL" '^ok    local user.email of the maintainer: '
E="HOME=$home GIT_CONFIG_NOSYSTEM=1 GITHUB_ACTIONS=true CI=true GITHUB_REPOSITORY=atsuki-seo/Ozen GITHUB_EVENT_NAME=push OZEN_CI_SKIPS_OK=1 OZEN_MAINTAINER=0"
r=$(nr_repo notes); git -C "$r" config --local user.email 12345+someone@users.noreply.github.com
expect noreply-simulated-ci "$r" noreply 0 "$NRL" '^ok    local user\.email not allowed: 0 of 1$'
E="HOME=$home GIT_CONFIG_NOSYSTEM=1 GITHUB_ACTIONS= OZEN_MAINTAINER="
r=$(nr_repo notes); git -C "$r" -c user.name=t -c user.email='206951365+cursor[bot]@users.noreply.github.com' commit -q --allow-empty -m bot
expect noreply-github-app-bot "$r" noreply 0 '^noreply: 18 items, 0 failed$'
r=$(new_repo); git -C "$r" -c user.name=t -c user.email=$NR commit -q --allow-empty -m base
expect noreply-empty-input "$r" noreply 1 '^noreply: [0-9]+ items, [1-9][0-9]* failed$' '^FAIL  (tracked files|allowed addresses)'
E="X=1"

echo "test-rules-repo: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
