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
expect spdx-good "$(spdx_repo 3)" spdx 0 '^spdx: 2 checks, 0 failed$'
expect spdx-count-differs "$(spdx_repo 4)" spdx 1 '^spdx: 2 checks, 1 failed$' '^FAIL  spdx --list count'
r=$(spdx_repo 3); sed -i 's/^echo "spdx: .*/echo "spdx: 3 files checked, 1 missing, 0 wrong"; exit 1/' "$r/scripts/check-spdx.sh"
expect spdx-missing-header "$r" spdx 1 '^spdx: 2 checks, 1 failed$' '^FAIL  spdx: '
r=$(new_repo); mkdir -p "$r/scripts"
printf '#!/bin/sh\n[ "${1:-}" = --list ] && exit 0\necho "spdx: 0 files checked, 0 missing, 0 wrong"\n' > "$r/scripts/check-spdx.sh"; chmod +x "$r/scripts/check-spdx.sh"
expect spdx-empty-input "$r" spdx 1 '^spdx: 2 checks, 2 failed$'

# ---- license-text, readme-license, notice ----
licenses() {
  printf 'Permission is hereby granted, free of charge\nCopyright (c) 2026 atsuki.seo\n' > "$1/LICENSE-MIT"
  printf 'Version 2.0, January 2004\n' > "$1/LICENSE-APACHE"
  printf 'Attribution 4.0 International\n' > "$1/LICENSE-CC-BY-4.0"
  commit "$1"
}
r=$(new_repo); licenses "$r"
expect license-good "$r" license-text 0 '^license-text: 5 checks, 0 failed$'
r=$(new_repo); licenses "$r"; printf 'Copyright (c) <year> <copyright holders>\n' >> "$r/LICENSE-MIT"; commit "$r"
expect license-placeholder "$r" license-text 1 '^license-text: 5 checks, 1 failed$' '^FAIL  MIT placeholders'
r=$(new_repo); licenses "$r"; printf 'Apache\n' > "$r/LICENSE-APACHE"; commit "$r"
expect license-apache-version "$r" license-text 1 '^license-text: 5 checks, 1 failed$' '^FAIL  Apache version'
expect license-empty-input "$(new_repo)" license-text 1 '^license-text: 5 checks, 5 failed$'

readme_license() {
  local r; r=$(new_repo)
  {
    echo '| `tools/`, `scripts/`, `spec/vocab/`, `spec/schema/`, `spec/coverage/`, `spec/fixtures/` | MIT OR Apache-2.0 |'
    [ "$1" = nodocs ] || echo '| `docs/`, `plans/`, `spec/samples/` | CC-BY-4.0 |'
    echo 'Recipes you write in Ozen and the schedules and IR the compiler produces are yours; the Ozen licenses do not apply to them.'
  } > "$r/README.md"
  commit "$r"
  printf '%s\n' "$r"
}
expect readme-license-good "$(readme_license ok)" readme-license 0 '^readme-license: 3 checks, 0 failed$'
expect readme-license-no-docs-row "$(readme_license nodocs)" readme-license 1 '^readme-license: 3 checks, 1 failed$' '^FAIL  docs row'
expect readme-license-empty-input "$(new_repo)" readme-license 1 '^readme-license: 3 checks, 3 failed$'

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
expect notice-good "$(notice_repo ok)" notice 0 '^notice: 6 checks, 0 failed$'
expect notice-no-sha "$(notice_repo nosha)" notice 1 '^notice: 6 checks, 1 failed$' '^FAIL  SHA-256'
expect notice-empty-input "$(new_repo)" notice 1 '^notice: 6 checks, 6 failed$'

# ---- no-third-party ----
third_party() {
  local r i; r=$(new_repo); mkdir -p "$r/scripts"
  for i in $(seq 1 19); do echo "vendor$i"; done > "$r/scripts/rc-third-party.txt"
  echo "$1" >> "$r/scripts/rc-third-party.txt"
  echo "$2" > "$r/notes.txt"
  commit "$r"
  printf '%s\n' "$r"
}
expect third-party-clean "$(third_party vendor20 'plain text')" no-third-party 0 '^no-third-party: 2 checks, 0 failed$'
expect third-party-match "$(third_party vendor20 'uses Vendor7 inside')" no-third-party 1 '^no-third-party: 2 checks, 1 failed$' '^FAIL  matches: 1 of'
expect third-party-broken-pattern "$(third_party 'vendor20(' 'plain text')" no-third-party 1 '^no-third-party: 2 checks, 1 failed$' 'do not compile'
expect third-party-few-patterns "$(third_party '' 'plain text')" no-third-party 1 '^no-third-party: 2 checks, 1 failed$' '^FAIL  patterns >= 20'
expect third-party-empty-input "$(new_repo)" no-third-party 1 '^no-third-party: [0-9]+ checks, [1-9][0-9]* failed$'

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
expect agent-good "$(agent_repo ok)" agent-settings 0 '^agent-settings: 4 checks, 0 failed$'
expect agent-no-noreply "$(agent_repo nomail)" agent-settings 1 '^agent-settings: 4 checks, 1 failed$' '^FAIL  noreply in AGENTS.md'
expect agent-allow-differs "$(agent_repo differs)" agent-settings 1 '^agent-settings: 4 checks, 1 failed$' '^FAIL  allow list'
expect agent-allow-writes "$(agent_repo writes)" agent-settings 1 '^agent-settings: 4 checks, 1 failed$' '^FAIL  writing commands'
expect agent-empty-input "$(new_repo)" agent-settings 1 '^agent-settings: [0-9]+ checks, [1-9][0-9]* failed$'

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
expect setup-good "$(setup_repo 'git config core.hooksPath .githooks')" setup 0 '^setup: 3 checks, 0 failed$'
expect setup-installs "$(setup_repo 'sudo apt-get install foo')" setup 1 '^setup: 3 checks, 1 failed$' '^FAIL  install commands'
expect setup-hook-not-executable "$(setup_repo 'true' nopush)" setup 1 '^setup: 3 checks, 1 failed$' '^FAIL  pre-push executable'
expect setup-empty-input "$(new_repo)" setup 1 '^setup: 3 checks, 3 failed$'

# ---- workflows ----
wf_repo() {
  local r; r=$(new_repo)
  mkdir -p "$r/.github/workflows" "$r/scripts"
  cp "$here/../.github/workflows/ci.yml" "$here/../.github/workflows/release.yml" "$here/../.github/workflows/agents.yml" "$r/.github/workflows/"
  cp "$here/check-release-tag.sh" "$r/scripts/"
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
WF='^workflows: [0-9]+ checks, 0 failed$'
WF1='^workflows: [0-9]+ checks, 1 failed$'
expect workflows-good "$(wf_repo)" workflows 0 "$WF"
r=$(wf_repo); wf_edit "$r" ci.yml "        if: \${{ !cancelled() && hashFiles('out/digest/digest.txt') != '' }}
" ""
expect workflows-digest-upload "$r" workflows 1 "$WF1" '^FAIL  linux: the digest is uploaded'
r=$(wf_repo); wf_edit "$r" ci.yml "github.event_name == 'workflow_dispatch' && inputs.fail_job == 'linux'" "inputs.fail_job == 'linux'"
expect workflows-fail-job-push "$r" workflows 1 "$WF1" '^FAIL  a step of fail_job'
r=$(wf_repo); wf_edit "$r" ci.yml "github.event_name == 'workflow_dispatch' && inputs.fail_job == 'checks-build'" "inputs.fail_job == 'checks-build'"
expect workflows-fail-job-checks-push "$r" workflows 1 "$WF1" '^FAIL  a step of fail_job'
r=$(wf_repo); wf_edit "$r" ci.yml "group: ci-\${{ github.ref }}-\${{ github.event_name }}-\${{ github.event_name == 'push' && 'push' || github.run_id }}" "group: ci-\${{ github.ref }}-\${{ github.event_name }}"
expect workflows-concurrency "$r" workflows 1 "$WF1" '^FAIL  ci: concurrency group'
r=$(wf_repo); printf '    paths:\n' >> "$r/.github/workflows/agents.yml"
expect workflows-agents-path-filter "$r" workflows 1 "$WF1" '^FAIL  agents: path filters'
r=$(wf_repo); wf_edit "$r" release.yml "    needs: [linux, macos, wasm]" "    needs: [linux, macos]"
expect workflows-release-needs "$r" workflows 1 "$WF1" '^FAIL  release: publish waits for every build'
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
  expect "workflows-publish-order-$w" "$r" workflows 1 "$WF1" '^FAIL  release: publish waits for the ci.yml run'
done
expect workflows-empty-input "$(new_repo)" workflows 1 '^workflows: [0-9]+ checks, [1-9][0-9]* failed$'

# ---- lint-budget ----
budget_repo() {
  local r; r=$(new_repo); mkdir -p "$r/scripts"
  printf '#!/bin/sh\n%s\n' "$1" > "$r/scripts/goals.sh"; chmod +x "$r/scripts/goals.sh"
  printf '%s\n' "$r"
}
expect lint-budget-within "$(budget_repo 'exit 0')" "lint-budget 60000" 0 '^lint-budget: 2 checks, 0 failed$'
expect lint-budget-slow "$(budget_repo 'sleep 1')" "lint-budget 200" 1 '^lint-budget: 2 checks, 1 failed$' '^FAIL  lint time'
expect lint-budget-lint-fails "$(budget_repo 'exit 1')" "lint-budget 60000" 1 '^lint-budget: 2 checks, 1 failed$' '^FAIL  lint goals'
expect lint-budget-empty-input "$(new_repo)" "lint-budget 60000" 1 '^lint-budget: [0-9]+ checks, [1-9][0-9]* failed$'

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
expect rulesync-good "$(rulesync_repo 'exit 0')" rulesync 0 '^rulesync: 8 checks, 0 failed$'
expect rulesync-check-fails "$(rulesync_repo '[ "$2" = --check ] && exit 1; exit 0')" rulesync 1 '^rulesync: 8 checks, 1 failed$' '^FAIL  generate --check'
expect rulesync-generate-changes "$(rulesync_repo '[ "$2" = --check ] || echo changed >> CLAUDE.md')" rulesync 1 '^rulesync: 8 checks, 1 failed$' '^FAIL  changes after generate'
r=$(rulesync_repo 'exit 0'); echo CODEX.md >> "$r/scripts/agent-outputs.txt"; commit "$r"
expect rulesync-untracked-output "$r" rulesync 1 '^rulesync: 8 checks, 1 failed$' '^FAIL  untracked outputs'
r=$(rulesync_repo 'exit 0'); sed -i 's/"copilot"/"windsurf"/' "$r/rulesync.jsonc"; commit "$r"
expect rulesync-targets "$r" rulesync 1 '^rulesync: 8 checks, 1 failed$' '^FAIL  targets and features'
r=$(rulesync_repo 'exit 0'); echo 'node 22.21.0' > "$r/toolchain.txt"; echo 'rulesync 43.4.2 npx' >> "$r/toolchain.txt"; commit "$r"
expect rulesync-old-node "$r" rulesync 1 '^rulesync: 8 checks, 1 failed$' '^FAIL  node >= 22.22'
r=$(rulesync_repo 'exit 0'); printf -- '---\n---\n' > "$r/.rulesync/rules/overview.md"; commit "$r"
expect rulesync-no-root-rule "$r" rulesync 1 '^rulesync: 8 checks, 1 failed$' '^FAIL  root rule'
expect rulesync-empty-input "$(new_repo)" rulesync 1 '^rulesync: [0-9]+ checks, [1-9][0-9]* failed$'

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
run_release release-good "$ASSETS" "9 success" reference/ai-guide.md 0 '^release-published: 4 checks, 0 failed$'
run_release release-missing-asset "ozen-0.1.0-linux-x86_64.tar.gz SHA256SUMS" "9 success" reference/ai-guide.md 1 '^release-published: 4 checks, 1 failed$' '^FAIL  assets'
run_release release-run-failed "$ASSETS" "9 failure" reference/ai-guide.md 1 '^release-published: 4 checks, 1 failed$' '^FAIL  release run'
run_release release-no-guide "$ASSETS" "9 success" "" 1 '^release-published: 4 checks, 1 failed$' '^FAIL  guide at the tag'
run_release release-empty-input "" "" "" 1 '^release-published: 4 checks, [1-4] failed$'

# ---- version ----
version_repo() {
  local r; r=$(new_repo); mkdir -p "$r/stdlib" "$r/tests/golden/api" "$r/build/core-gcc-release"
  echo 0.1.0 > "$r/VERSION"
  printf 'package std\n  version: "%s"\n' "$1" > "$r/stdlib/package.ozen"
  echo '{"x":1}' > "$r/tests/golden/a.out"
  echo "$2" > "$r/tests/golden/api/sarif-mapping.out"
  printf '#!/bin/sh\necho "ozen %s"\n' "$3" > "$r/build/core-gcc-release/ozen"; chmod +x "$r/build/core-gcc-release/ozen"
  commit "$r"
  printf '%s\n' "$r"
}
expect version-good "$(version_repo 0.1.0 '"version":"{{STD_VERSION}}"' 0.1.0)" version 0 '^version: 5 checks, 0 failed$'
expect version-binary-differs "$(version_repo 0.1.0 '{{STD_VERSION}}' 0.2.0)" version 1 '^version: 5 checks, 1 failed$' '^FAIL  ozen --version'
expect version-stdlib-differs "$(version_repo 0.2.0 '{{STD_VERSION}}' 0.1.0)" version 1 '^version: 5 checks, 1 failed$' '^FAIL  stdlib version'
expect version-literal-in-golden "$(version_repo 0.1.0 '"name":"ozen","version":"0.1.0" {{STD_VERSION}}' 0.1.0)" version 1 '^version: 5 checks, 1 failed$' '^FAIL  literal SARIF'
expect version-no-placeholder "$(version_repo 0.1.0 'none' 0.1.0)" version 1 '^version: 5 checks, 1 failed$' '^FAIL  SARIF placeholder'
expect version-empty-input "$(new_repo)" version 1 '^version: [0-9]+ checks, [1-9][0-9]* failed$'

# ---- tools, selftests ----
tools_repo() {
  local r; r=$(new_repo); mkdir -p "$r/scripts"
  printf '# the pins\ngcc 14.2.0\nclang 17.0.0 linux\nxcode 26.0 ios\n' > "$r/toolchain.txt"
  printf '#!/bin/sh\n%s\n' "$1" > "$r/scripts/check-tools.sh"; chmod +x "$r/scripts/check-tools.sh"
  commit "$r"
  printf '%s\n' "$r"
}
expect tools-good "$(tools_repo 'echo "tools: 2 checked, 0 mismatched"')" tools 0 '^tools: 2 checks, 0 failed$'
expect tools-count-differs "$(tools_repo 'echo "tools: 3 checked, 0 mismatched"')" tools 1 '^tools: 2 checks, 1 failed$' '^FAIL  tools count'
expect tools-mismatch "$(tools_repo 'echo "mismatch: gcc 16 (want 14)" >&2; echo "tools: 2 checked, 1 mismatched"; exit 1')" tools 1 '^tools: 2 checks, 1 failed$' '^      \| mismatch: gcc'
expect tools-empty-input "$(new_repo)" tools 1 '^tools: [0-9]+ checks, [1-9][0-9]* failed$'

selftests_repo() {
  local r; r=$(new_repo); mkdir -p "$r/scripts"
  printf 'scripts/a.sh scripts/test-a.sh\nscripts/b.sh scripts/test-b.sh\nscripts/c.sh @gate scripts/test-c.sh\n# note\n' > "$r/scripts/selftests.txt"
  printf '#!/bin/sh\n%s\n' "$1" > "$r/scripts/check-selftests.sh"; chmod +x "$r/scripts/check-selftests.sh"
  commit "$r"
  printf '%s\n' "$r"
}
expect selftests-good "$(selftests_repo 'echo "selftests: 3 scripts, 0 without test, 0 without empty-input, 0 failed, 1 skipped"')" selftests 0 '^selftests: 2 checks, 0 failed$'
expect selftests-all-skipped "$(selftests_repo 'echo "selftests: 2 scripts, 0 without test, 0 without empty-input, 0 failed, 2 skipped"')" selftests 1 '^selftests: 2 checks, 1 failed$' '^FAIL  self-tests run here'
expect selftests-failing "$(selftests_repo 'echo "failed: scripts/a.sh -> scripts/test-a.sh" >&2; echo "selftests: 3 scripts, 0 without test, 0 without empty-input, 1 failed"; exit 1')" selftests 1 '^selftests: 2 checks, 1 failed$' '^      \| failed: scripts/a.sh'
expect selftests-empty-input "$(new_repo)" selftests 1 '^selftests: [0-9]+ checks, [1-9][0-9]* failed$'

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
r=$(tools_ci); tci tools-ci-ran "$r" "linux ios agents" "$r/art" 0 '^tools-ci: 3 checks, 0 failed$'
r=$(tools_ci); tci tools-ci-job-without-tools "$r" "linux ios android" "$r/art" 1 '^tools-ci: 3 checks, 1 failed$' '^FAIL  jobs that ran without tools-'
r=$(tools_ci); echo 'gcc 14.1.0' > "$r/art/tools-linux/tools.txt"; tci tools-ci-mismatch "$r" "linux ios" "$r/art" 1 '^tools-ci: 3 checks, 1 failed$' '^FAIL  ci-tools'
r=$(tools_ci); tci tools-ci-unset "$r" "linux ios" "" 1 '^tools-ci: 1 checks, 1 failed$' '^FAIL  OZEN_ARTIFACTS'
r=$(tools_ci); tci tools-ci-empty-input "$r" "" "$r/art" 1 '^tools-ci: 3 checks, 2 failed$'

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
NRL='^noreply: 7 checks, 0 failed$'
expect noreply-good "$(nr_repo notes)" noreply 0 "$NRL" '^ok    addresses in tracked files: 0 found, all allowed$'
expect noreply-allowed-addresses "$(nr_repo "write to t@example.org or noreply@github.com or $NR")" noreply 0 "$NRL" '^ok    addresses in tracked files: 3 found, all allowed$'
expect noreply-address-not-allowed "$(nr_repo "write to $OTHER")" noreply 1 '^noreply: 7 checks, 1 failed$' "^FAIL  address not allowed: notes.txt:1:$OTHER\$"
expect noreply-partial-pattern "$(nr_repo 'write to me@example.org' "$(printf 'example\\.org\ta part of an address')")" noreply 1 '^noreply: [0-9]+ checks, [1-9][0-9]* failed$' '^FAIL  address not allowed: notes.txt:1:me@example.org$'
expect noreply-list-no-reason "$(nr_repo notes '[A-Za-z]+@example\.org')" noreply 1 '^noreply: [0-9]+ checks, [1-9][0-9]* failed$' '^FAIL  lines of scripts/email-allowed.txt: 1 of 1'
bad_list=$(printf '(broken\ta line that is no regular expression\n[A-Za-z0-9._%%+-]+@example\\.org\texamples')
expect noreply-list-bad-regex "$(nr_repo notes "$bad_list")" noreply 1 '^noreply: [0-9]+ checks, [1-9][0-9]* failed$' 'not an extended regular expression|^FAIL  addresses in tracked files'
expect noreply-list-no-lines "$(nr_repo notes '# REGEX<TAB>REASON')" noreply 1 '^noreply: [0-9]+ checks, [1-9][0-9]* failed$' '^FAIL  allowed addresses: '
r=$(nr_repo notes); git -C "$r" -c user.name=t -c user.email="$OTHER" commit -q --allow-empty -m other
expect noreply-commit-email-not-allowed "$r" noreply 1 '^noreply: 7 checks, 1 failed$' '^FAIL  commit emails not allowed: 1 of 2'
r=$(nr_repo notes); git -C "$r" -c user.name=t -c user.email="$OTHER" tag -a v1 -m v1
expect noreply-tagger-not-allowed "$r" noreply 1 '^noreply: 7 checks, 1 failed$' "^FAIL  annotated tags with a tagger not allowed: .*$OTHER"
r=$(nr_repo notes); git -C "$r" -c user.name=t -c user.email=$NR tag -a v1 -m v1; git -C "$r" tag v2
expect noreply-lightweight-tag "$r" noreply 0 "$NRL"
r=$(nr_repo notes); git -C "$r" config --local user.email "$OTHER"
expect noreply-local-email-not-allowed "$r" noreply 1 '^noreply: 7 checks, 1 failed$' '^FAIL  local user.email not allowed'
r=$(nr_repo notes); git -C "$r" config --local --unset user.email
expect noreply-local-email-missing "$r" noreply 1 '^noreply: 7 checks, 1 failed$' '^FAIL  local user.email not allowed'
E="HOME=$home GIT_CONFIG_NOSYSTEM=1 GITHUB_ACTIONS=true OZEN_MAINTAINER="
r=$(nr_repo notes); git -C "$r" config --local --unset user.email
expect noreply-actions-no-local-email "$r" noreply 0 '^noreply: 6 checks, 0 failed$' '^skip  local user.email'
r=$(nr_repo notes); git -C "$r" config --local user.email "$OTHER"
expect noreply-actions-other-local-email "$r" noreply 1 '^noreply: 7 checks, 1 failed$' '^FAIL  local user.email not allowed'
E="HOME=$home GIT_CONFIG_NOSYSTEM=1 GITHUB_ACTIONS= OZEN_MAINTAINER="
r=$(nr_repo notes); git -C "$r" config --local user.email 12345+someone@users.noreply.github.com
expect noreply-contributor-other-noreply "$r" noreply 0 "$NRL"
E="HOME=$home GIT_CONFIG_NOSYSTEM=1 GITHUB_ACTIONS= OZEN_MAINTAINER=1"
expect noreply-maintainer-other-noreply "$r" noreply 1 '^noreply: 7 checks, 1 failed$' '^FAIL  local user.email of the maintainer'
expect noreply-maintainer-own-noreply "$(nr_repo notes)" noreply 0 "$NRL" '^ok    local user.email of the maintainer: '
E="HOME=$home GIT_CONFIG_NOSYSTEM=1 GITHUB_ACTIONS= OZEN_MAINTAINER="
r=$(new_repo); git -C "$r" -c user.name=t -c user.email=$NR commit -q --allow-empty -m base
expect noreply-empty-input "$r" noreply 1 '^noreply: [0-9]+ checks, [1-9][0-9]* failed$' '^FAIL  (tracked files|allowed addresses)'
E="X=1"

echo "test-rules-repo: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
