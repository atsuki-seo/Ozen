#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

usage() {
  echo "usage: $0 [--root DIR] [--summary] [--local] --list | --lint | --job JOB | --push-local [-j N] | GOAL-ID..." >&2
  exit 2
}

root=""
ids=()
list_only=0
summary=0
local_run=${OZEN_GOALS_LOCAL:-0}
job=""
lint=0
push_local=0
push_jobs=8
skip_all=0
while [ $# -gt 0 ]; do
  case "$1" in
    --root) [ $# -ge 2 ] || usage; root="$2"; shift 2 ;;
    --list) list_only=1; shift ;;
    --summary) summary=1; shift ;;
    --local) local_run=1; shift ;;
    --job) [ $# -ge 2 ] || usage; job="$2"; shift 2 ;;
    --lint) lint=1; shift ;;
    --push-local) push_local=1; shift ;;
    -j) [ $# -ge 2 ] && [ "$2" -ge 1 ] 2>/dev/null || usage; push_jobs=$2; shift 2 ;;
    --skip-missing) skip_all=1; shift ;;
    -*) usage ;;
    *) ids+=("$1"); shift ;;
  esac
done
here=$(cd "$(dirname "$0")" && pwd)
if [ "$skip_all" -eq 1 ] && [ "${GITHUB_ACTIONS:-}" = true ]; then
  echo "goals: --skip-missing is not for CI"
  exit 2
fi
if [ -z "$root" ]; then
  root=$(git rev-parse --show-toplevel)
fi
cd "$root" || exit 2

CCFGS="core-gcc-debug-san core-clang-debug-san core-gcc-release core-clang-release"
# GCC has no compile-time switch for the stack-use-after-return check (clang's
# -fsanitize-address-use-after-return=always), so the runtime option turns it on for both sanitizer builds.
export ASAN_OPTIONS="detect_stack_use_after_return=1${ASAN_OPTIONS:+:$ASAN_OPTIONS}"
FROZEN="spec/vocab spec/schema spec/fixtures spec/samples spec/notes tools/vocabcheck tools/fct tools/std-from-vocab data/mext-fct-2023"
NOREPLY=146819854+atsuki-seo@users.noreply.github.com
OZ=build/core-gcc-release/ozen
DOCS="README.md CONTRIBUTING.md cli/README.md core/README.md stdlib/README.md estimates/README.md renderers/README.md bindings/README.md spec/README.md site/README.md"
RD_RENDER='<!-- run: ozen render --kind recipe --lang en soup.ozen -->'

checks=0
fails=0

pass() { checks=$((checks + 1)); printf 'ok    %s\n' "$1"; }
fail() { checks=$((checks + 1)); fails=$((fails + 1)); printf 'FAIL  %s\n' "$1"; }

want_re() {
  local label=$1 re=$2 text=$3 line n=0 bad=0
  while IFS= read -r line; do
    [ -n "$line" ] || continue
    n=$((n + 1))
    [[ $line =~ $re ]] || bad=1
  done <<< "$text"
  if [ "$n" -gt 0 ] && [ "$bad" -eq 0 ]; then
    pass "$label: $(tail -n 1 <<< "$text")"
  else
    fail "$label: got '$(tr '\n' ';' <<< "$text")', want /$re/"
  fi
}

want_eq() {
  if [ "$3" = "$2" ]; then pass "$1: $3"; else fail "$1: got '$3', want '$2'"; fi
}

want_ge1() {
  if [[ $2 =~ ^[0-9]+$ ]] && [ "$2" -ge 1 ]; then pass "$1: $2"; else fail "$1: got '$2', want >= 1"; fi
}

want_none() {
  if ! [[ $2 =~ ^[0-9]+$ ]] || [ "$2" -lt 1 ]; then
    fail "$1: examined nothing"
  elif [ "$3" = 0 ]; then
    pass "$1: 0 of $2"
  else
    fail "$1: $3 of $2"
  fi
}

details() {
  local f=$1 pick=$2 max=${OZEN_DETAIL_LINES:-40} n
  if [ ! -s "$f" ]; then
    echo "      | (no output)"
    return
  fi
  n=0
  [ -z "$pick" ] || n=$(grep -cE -- "$pick" "$f")
  if [ "$n" -gt 0 ]; then
    grep -E -- "$pick" "$f" | head -n "$max" | sed 's/^/      | /'
  else
    n=$(grep -c '' "$f")
    head -n "$max" "$f" | sed 's/^/      | /'
  fi
  [ "$n" -le "$max" ] || echo "      | ... $((n - max)) more"
}

keep_log() {
  [ -z "$job" ] || cp "$1" "out/goals/$job/$id.$((checks + 1)).log"
}

want_ok() {
  local label=$1 out st
  shift
  out=$(mktemp)
  "$@" > "$out" 2>&1
  st=$?
  keep_log "$out"
  if [ "$st" -eq 0 ]; then
    pass "$label"
  else
    fail "$label: exit $st"
    details "$out" ""
  fi
  rm -f "$out"
}

count_is() {
  local n=$1 out got
  shift
  out=$("$@" 2>&1)
  printf '%s\n' "$out"
  got=$(last_num "$(tail -n 1 <<< "$out")" 1)
  [ "$got" = "$n" ] || echo "count: got ${got:-none}, want $n"
}

last_line=""
want_last() {
  local label=$1 re=$2 pick=$3 out
  shift 3
  [ "${1:-}" = -- ] && shift
  out=$(mktemp)
  "$@" > "$out" 2>&1
  keep_log "$out"
  last_line=$(tail -n 1 "$out")
  if [ -n "$last_line" ] && [[ $last_line =~ $re ]]; then
    pass "$label: $last_line"
  else
    fail "$label: got '$last_line', want /$re/"
    details "$out" "$pick"
  fi
  rm -f "$out"
}

last_num() { grep -oE '[0-9]+' <<< "$1" | sed -n "${2}p"; }

# A tier-2 goal of the lint run here skips a missing tool: need and need_py then record it instead of failing.
skip_missing=0
skipped=""
missing() {
  if [ "$skip_missing" -eq 1 ]; then skipped="${skipped:+$skipped }$1"; else fail "need: $1 missing"; fi
}

has() {
  command -v "$1" >/dev/null 2>&1 || return 1
  local flag
  for flag in --version -version -v; do
    "$1" "$flag" > /dev/null 2>&1 < /dev/null && return 0
  done
  return 1
}

need() {
  local t miss=0
  for t in "$@"; do
    command -v "$t" >/dev/null 2>&1 || { missing "$t"; miss=1; }
  done
  return $miss
}

need_py() {
  local m miss=0
  for m in "$@"; do
    python3 -c "import $m" >/dev/null 2>&1 || { missing "$m"; miss=1; }
  done
  return $miss
}

want_grep0() {
  local label=$1 args=() paths=() p q out st
  shift
  while [ $# -gt 0 ] && [ "$1" != "--" ]; do args+=("$1"); shift; done
  [ $# -gt 0 ] && shift
  paths=("$@")
  if [ ${#paths[@]} -eq 0 ]; then fail "$label: no pathspec"; return; fi
  for p in "${paths[@]}"; do
    case "$p" in
      ':!'*) q=${p#:!} ;;
      ':(exclude)'*) q=${p#:(exclude)} ;;
      *) q=$p ;;
    esac
    if [ -z "$(git ls-files -- "$q" | head -n 1)" ]; then fail "$label: pathspec '$p' matches no tracked file"; return; fi
  done
  out=$(git grep "${args[@]}" -- "${paths[@]}" 2>&1)
  st=$?
  case $st in
    1) pass "$label: 0 matches" ;;
    0) fail "$label: $(grep -c . <<< "$out") matches: $(head -n 3 <<< "$out" | tr '\n' ';')" ;;
    *) fail "$label: git grep exit $st: $(head -n 1 <<< "$out")" ;;
  esac
}


goal_G_REPO_SPDX() {
  local n
  want_last "spdx" '^spdx: [1-9][0-9]* files checked, 0 missing, 0 wrong$' '^(missing|wrong): |^no files ' -- scripts/check-spdx.sh
  n=$(scripts/check-spdx.sh --list | wc -l)
  want_eq "spdx --list count" "$(last_num "$last_line" 1)" "$n"
}

goal_G_REPO_LICENSE_TEXT() {
  want_ge1 "MIT permission" "$(grep -c 'Permission is hereby granted, free of charge' LICENSE-MIT)"
  want_ge1 "MIT copyright" "$(grep -c 'Copyright (c) 2026 atsuki.seo' LICENSE-MIT)"
  want_grep0 "MIT placeholders" -nE '<year>|<copyright holders>' -- LICENSE-MIT
  want_ge1 "Apache version" "$(grep -c 'Version 2.0, January 2004' LICENSE-APACHE)"
  want_ge1 "CC BY title" "$(grep -c 'Attribution 4.0 International' LICENSE-CC-BY-4.0)"
}

goal_G_REPO_README_LICENSE() {
  want_ge1 "code row" "$(grep -cF '| `tools/`, `scripts/`, `spec/vocab/`, `spec/schema/`, `spec/coverage/`, `spec/fixtures/` | MIT OR Apache-2.0 |' README.md)"
  want_ge1 "docs row" "$(grep -cF '| `docs/`, `plans/`, `spec/samples/` | CC-BY-4.0 |' README.md)"
  want_ge1 "output sentence" "$(grep -cF 'Recipes you write in Ozen and the schedules and IR the compiler produces are yours; the Ozen licenses do not apply to them.' README.md)"
}

goal_G_REPO_NOTICE() {
  local r=data/mext-fct-2023/README.md
  want_ge1 "NOTICE attribution" "$(grep -c '日本食品標準成分表（八訂）増補2023年から引用' NOTICE)"
  want_ge1 "README attribution" "$(grep -c '日本食品標準成分表（八訂）増補2023年から引用' $r)"
  want_ge1 "Source URL" "$(grep -cE '^- Source URL: https://www\.mext\.go\.jp/' $r)"
  want_ge1 "Retrieved" "$(grep -cE '^- Retrieved: 20[0-9]{2}-[0-9]{2}-[0-9]{2}$' $r)"
  want_ge1 "File" "$(grep -cE '^- File: [^ ]+\.xlsx$' $r)"
  want_ge1 "SHA-256" "$(grep -cE '^- SHA-256: [0-9a-f]{64}$' $r)"
}

goal_G_REPO_NO_THIRD_PARTY() {
  local n
  n=$(grep -c . scripts/rc-third-party.txt 2>/dev/null)
  want_eq "patterns >= 20 ($n)" 1 "$([ "${n:-0}" -ge 20 ] && echo 1)"
  want_grep0 "matches" -nEi -f scripts/rc-third-party.txt -- . ':!scripts/rc-third-party.txt'
}

goal_G_REPO_AGENT_SETTINGS() {
  local f
  for f in CLAUDE.md AGENTS.md; do
    want_ge1 "noreply in $f" "$(grep -cF "$NOREPLY" $f 2>/dev/null)"
  done
  want_eq "allow list" "" \
    "$(diff <(python3 -c 'import json; print("\n".join(sorted(json.load(open(".claude/settings.json"))["permissions"]["allow"])))' 2>&1) \
            <(sort scripts/agent-allow.txt 2>&1))"
  want_eq "writing commands in the allow list" 0 "$(grep -cE 'git (push|commit|tag|reset)|(^| )rm |>' scripts/agent-allow.txt 2>/dev/null)"
}

goal_G_REPO_SETUP() {
  local h
  want_eq "install commands in setup.sh" 0 \
    "$(grep -cE '\b(sudo|apt(-get)?|brew install|pip3? install|python3? -m pip|npm (install|i|ci)|curl|wget)\b' scripts/setup.sh 2>/dev/null)"
  for h in pre-commit pre-push; do
    want_eq "$h executable in git" 1 "$(git ls-files -s .githooks/$h | grep -c '^100755 ')"
  done
  want_last "lists" '^lists: [1-9][0-9]* goals, 0 findings$' '^[^ ]+: |^Traceback|Error' -- python3 -B scripts/check-gates.py lists
  want_last "workflows" '^workflows: [1-9][0-9]* jobs, 0 findings$' '^[^ ]+: |^Traceback|Error' -- python3 -B scripts/check-gates.py workflows
}

goal_G_REPO_GATES_NONEMPTY() {
  want_last "nonempty" '^nonempty: [1-9][0-9]* goals, 0 findings$' '^(G-[A-Z0-9-]+|scripts/[a-z.-]+:[0-9]+): |^check-gates: ' -- python3 -B scripts/check-gates.py nonempty
}

goal_G_REPO_NO_PLAN_DEPS() {
  want_last "plans" '^plans: [1-9][0-9]* goals, 0 findings$' '^(G-[A-Z0-9-]+|scripts/[a-z.-]+:[0-9]+): |^check-gates: ' -- python3 -B scripts/check-gates.py plans
}

goal_G_REPO_GATES_NEED() {
  want_last "need" '^need: [1-9][0-9]* goals, 0 findings$' '^(G-[A-Z0-9-]+|scripts/[a-z.-]+:[0-9]+): |^check-gates: ' -- python3 -B scripts/check-gates.py need
}

goal_G_REPO_WORKFLOWS() {
  need_py yaml || return
  local a=.github/workflows/agents.yml f=.github/workflows/release.yml c=.github/workflows/ci.yml out
  want_eq "agents: push trigger" 1 "$(grep -c '^  push:' $a 2>/dev/null)"
  want_eq "agents: path filters" 0 "$(grep -cE 'paths(-ignore)?:' $a 2>/dev/null)"
  want_eq "agents: full history" 1 "$(grep -c 'fetch-depth: 0' $a 2>/dev/null)"
  want_eq "agents: noreply step" 1 "$(grep -c 'goals.sh G-REPO-NOREPLY' $a 2>/dev/null)"
  want_eq "agents: lint, job and schedule steps" 3 "$(grep -cE 'goals\.sh --lint$|goals\.sh --job agents$|check-schedule-age\.sh$' $a 2>/dev/null)"
  want_eq "agents: push range" 1 "$(grep -cF 'OZEN_PUSH_RANGE: ${{ github.event.before }}..${{ github.sha }}' $a 2>/dev/null)"
  want_eq "agents: generate check step" 0 "$(grep -c 'generate --check' $a 2>/dev/null)"
  want_eq "ci: lint step" 0 "$(grep -c 'goals.sh --lint' $c 2>/dev/null)"
  out=$(python3 -B - $c $f $a 2>&1 <<'PY'
import sys, yaml
bad = []
def want(ok, what):
    if not ok:
        bad.append(what)
def steps(jobs, j):
    return [yaml.safe_dump(st) for st in (jobs.get(j) or {}).get("steps") or []]
d = yaml.safe_load(open(sys.argv[1]))
on = d.get("on", d.get(True)) or {}
push = on.get("push") or {}
want(set(on) == {"push", "schedule", "workflow_dispatch"}, "ci: triggers")
want(push.get("branches") == ["main"] and push.get("tags") == ["v*"], "ci: push to main and v* tags")
want(push.get("paths-ignore") == ["plans/**"], "ci: paths-ignore")
want(on.get("schedule") == [{"cron": "17 3 * * 1"}], "ci: schedule")
want((d.get("concurrency") or {}).get("group") == "ci-${{ github.ref }}-${{ github.event_name }}-${{ github.event_name == 'push' && 'push' || github.run_id }}"
     and (d.get("concurrency") or {}).get("cancel-in-progress") is True, "ci: concurrency group")
want((d.get("permissions") or {}).get("actions") == "read", "ci: actions: read")
jobs = d.get("jobs") or {}
want(any("digest-linux" in s for s in steps(jobs, "linux")), "linux: digest-linux")
raw = lambda j: (jobs.get(j) or {}).get("steps") or []
up = [st for st in raw("linux") if (st.get("with") or {}).get("name") == "digest-linux"]
want(len(up) == 1 and "!cancelled()" in str(up[0].get("if", "")) and "hashFiles('out/digest/digest.txt')" in str(up[0].get("if", "")),
     "linux: the digest is uploaded whenever its file exists")
inp = (((on.get("workflow_dispatch") or {}).get("inputs") or {}).get("fail_job")) or {}
want(inp.get("options") == ["none", "linux", "checks-build"] and inp.get("default") == "none", "ci: input fail_job")
want("fail_job=" in str(d.get("run-name", "")), "ci: run-name names fail_job")
for j in jobs:
    for st in raw(j):
        cond = str(st.get("if", ""))
        if "inputs.fail_job" in cond:
            want("github.event_name == 'workflow_dispatch'" in cond, "%s: a step of fail_job runs on workflow_dispatch only" % j)
lx = raw("linux")
want(len(lx) > 1 and "inputs.fail_job == 'linux'" in str(lx[1].get("if", "")), "linux: the step of fail_job=linux follows the checkout")
ck = raw("checks")
fail_at = [i for i, st in enumerate(ck) if "inputs.fail_job == 'checks-build'" in str(st.get("if", ""))]
build_at = [i for i, st in enumerate(ck) if "build-core.sh" in str(st.get("run", ""))]
want(len(fail_at) == 1 and build_at and fail_at[0] < build_at[0], "checks: the step of fail_job=checks-build comes before the build")
chk = "".join(steps(jobs, "checks"))
want(all(w in chk for w in ("fetch-depth: 0", "core-gcc-release", "core-clang-release", "goals.sh --job checks")), "checks: history, builds and goals")
want((jobs.get("fuzz") or {}).get("timeout-minutes") == 90, "fuzz: timeout-minutes 90")
want(set((jobs.get("platforms") or {}).get("needs") or []) == {"linux", "ios", "android"}, "platforms: needs")
want(set((jobs.get("tools") or {}).get("needs") or []) == set(jobs) - {"tools"}, "tools: needs every other job")
want((jobs.get("tools") or {}).get("if") == "${{ !cancelled() }}", "tools: if")
for j in ("platforms", "tools"):
    want("OZEN_ARTIFACTS" in ((jobs.get(j) or {}).get("env") or {}), j + ": OZEN_ARTIFACTS")
want("emulator.log" not in "".join(steps(jobs, "android")).replace("out/emulator.log", ""), "android: emulator log under out/")
r = yaml.safe_load(open(sys.argv[2]))
want(r.get("on", r.get(True)) == {"push": {"tags": ["v*"]}}, "release: only v* tags")
pub = steps(r.get("jobs") or {}, "publish")
made = [i for i, s in enumerate(pub) if "gh release create" in s]
pub_raw = ((r.get("jobs") or {}).get("publish") or {}).get("steps") or []
tag = [i for i, st in enumerate(pub_raw) if "check-release-tag.sh" in str(st.get("run", ""))]
wait = [i for i, st in enumerate(pub_raw) if str(st.get("run", "")).strip() == 'bash scripts/check-ci-green.sh --sha "$GITHUB_SHA" --ref "$GITHUB_REF" --wait 3600']
got = [i for i, st in enumerate(pub_raw) if "download-artifact" in str(st.get("uses", ""))]
want(len(wait) == 1 and tag and made and got and tag[0] < wait[0] < min(got[0], made[0]),
     "release: publish waits for the ci.yml run of the tag after the tag check, before the download and the release")
ran = [i for i, s in enumerate(pub) if "goals.sh --job publish" in s]
want(len(made) == 1 and len(ran) == 1 and made[0] < ran[0], "release: --job publish after the release")
want(any("goals-publish" in s for s in pub[ran[0]:] if ran), "release: goals-publish")
for name, wf in zip(("ci", "release", "agents"), (d, r, yaml.safe_load(open(sys.argv[3])))):
    for j, job in (wf.get("jobs") or {}).items():
        for st in (job or {}).get("steps") or []:
            w = st.get("with") or {}
            if str(w.get("name", "")).startswith("goals-"):
                want(w.get("path") == "out/goals", "%s: %s: %s holds out/goals" % (name, j, w["name"]))
print("\n".join(bad))
PY
)
  want_eq "ci and release shape" "" "$out"
  out=$(scripts/check-release-tag.sh --workflow-first-step $f 2>&1)
  want_re "release: first steps" '^ok [A-Za-z0-9_-]+$' "$out"
  want_eq "release: contents: write" 1 "$(grep -cE '^  contents: write' $f 2>/dev/null)"
  want_grep0 "release: other secrets" -niP 'secrets(?!(?-i:\.GITHUB_TOKEN)\b)(\.[a-z0-9_]+|\[[^]]*\])' -- $f
  want_eq "release: publish waits for every build" "[linux, macos, wasm]" "$(sed -nE 's/^    needs: (.*)$/\1/p' $f 2>/dev/null)"
}

goal_G_DOCS_STRUCTURE() {
  local b d lic p j r ex build docs lics runs
  want_eq "README headings" "Build Documentation License " \
    "$(awk '/^```/{f=!f;next} !f&&/^## /{sub(/^## /,"");printf "%s ",$0}' README.md)"
  want_eq "README links into the docs and plans folders" 0 \
    "$(grep -cE '\]\((https://github\.com/atsuki-seo/Ozen/(blob|tree)/[^/)]+/|\./|\.\./|/)?(docs|plans)(/|\)|#)' README.md)"
  want_eq "design and plan file names in README" 0 \
    "$(grep -cE 'docs/concept\.md|docs/prototype-report\.md|plans/ozen-[a-z-]+\.md' README.md)"
  want_eq "repository URLs into the docs and plans folders in README" 0 \
    "$(grep -cE 'atsuki-seo/Ozen/(blob|tree)/[^/ )>]+/(docs|plans)\b' README.md)"
  want_eq "reference links into the docs and plans folders in README" 0 \
    "$(grep -cE '^ *\[[^]]+\]: *(\./|/)?(docs|plans)(/| |$)' README.md)"
  b=$(rd_sec Build)
  want_ge1 "build command" "$(grep -cF 'scripts/build-core.sh --only core-gcc-release' <<< "$b")"
  want_ge1 "build config exists" "$(grep -cF 'core-gcc-release' scripts/build-core.sh)"
  want_ge1 "toolchain link" "$(grep -cF '](toolchain.txt)' <<< "$b")"
  d=$(rd_sec Documentation)
  docs=${DOCS#README.md }
  want_none "documents without a link from README" "$(wc -w <<< "$docs")" \
    "$(for p in $docs; do grep -qF "]($p)" <<< "$d" || echo "$p"; done | wc -l)"
  want_ge1 "introduction page link" "$(grep -cF '](https://atsuki-seo.github.io/Ozen/)' <<< "$d")"
  want_none "documents without a title" "$(wc -w <<< "$docs")" \
    "$(for p in $docs; do head -n 1 "$p" 2>/dev/null | grep -q '^# ' || echo "$p"; done | wc -l)"
  lic=$(rd_sec License)
  lics="LICENSE-MIT LICENSE-APACHE LICENSE-CC-BY-4.0 NOTICE"
  want_none "license file links missing" "$(wc -w <<< "$lics")" \
    "$(for p in $lics; do grep -qF "]($p)" <<< "$lic" || echo "$p"; done | wc -l)"
  want_ge1 "Fluent in NOTICE" "$(grep -c 'Fluent' NOTICE)"
  want_ge1 "SARIF in NOTICE" "$(grep -c 'SARIF' NOTICE)"
  want_none "CI jobs missing from CONTRIBUTING.md" "$(grep -cvE '^[[:space:]]*(#|$)' ci/jobs.txt)" \
    "$(while read -r j _ c; do
         case "$j" in ''|'#'*) continue ;; esac
         grep -sF -- "\`$j\`" CONTRIBUTING.md | grep -qw -- "$c" || echo "$j"
       done < ci/jobs.txt | wc -l)"
  want_eq "ozen blocks in README" 1 "$(grep -c '^```ozen$' README.md)"
  want_eq "recipe soup in README" 1 "$(grep -c '^recipe soup' README.md)"
  want_eq "render run line in README" 1 "$(grep -cxF "$RD_RENDER" README.md)"
  ex=$(grep -n '^```ozen$' README.md | head -n 1 | cut -d: -f1)
  build=$(grep -n '^## Build$' README.md | cut -d: -f1)
  want_eq "example before Build" before "$([ "$ex" -lt "$build" ] 2>/dev/null && echo before)"
  want_re "render lines" '^([5-9]|[1-9][0-9]+)$' "$(rd_blk "$RD_RENDER" < README.md | wc -l)"
  want_eq "renderers example differs from the README" "" \
    "$(diff <(rd_blk "$RD_RENDER" < README.md) <(rd_blk "$RD_RENDER" < renderers/README.md))"
  want_eq "renderers recipe differs from the README" "" \
    "$(diff <(rd_example) <(awk '/^```ozen$/{f=1;next} f&&/^```$/{f=0} f' renderers/README.md))"
  runs='cli/README.md|ozen debug schedule --entry lunch -k kitchen.ozen soup.ozen
cli/README.md|ozen bundle --entry soup
renderers/README.md|ozen render --kind recipe --lang en soup.ozen'
  want_none "run lines missing" "$(grep -c . <<< "$runs")" \
    "$(while IFS='|' read -r p r; do
         [ "$(grep -cxF "<!-- run: $r -->" "$p")" = 1 ] && grep -qF "\`$r\`" "$p" || echo "$p: $r"
       done <<< "$runs" | wc -l)"
  want_eq "reference names" "README.md agents-template.md ai-guide.md diagnostics.md estimates.md language.md std.md " "$(ls reference 2>/dev/null | sort | tr '\n' ' ')"
  want_eq "guide markers" 2 "$(grep -cE '^<!-- ai-guide:(begin|end) -->$' reference/language.md 2>/dev/null)"
  want_eq "site: reference link" 1 "$(grep -cF 'https://github.com/atsuki-seo/Ozen/tree/main/reference"' site/index.html)"
  want_eq "site: releases link" 1 "$(grep -cF 'https://github.com/atsuki-seo/Ozen/releases' site/index.html)"
  want_eq "site: link texts" 2 "$(grep -oE '>(Reference|Releases)</a>' site/index.html | sort -u | wc -l)"
}

goal_G_DOCS_LINKS() {
  local f p x links
  links=$(for f in $DOCS; do
            grep -soE '\]\([^)]+\)' "$f" | sed -E 's/^\]\(//; s/\)$//; s/ .*$//; s/#.*$//' | grep -vE '^(https?:|mailto:|$)' |
              sed "s|^|$f\t|"
          done)
  want_none "dead links" "$(grep -c . <<< "$links")" \
    "$(while IFS=$'\t' read -r f p; do
         x=$(realpath -m --relative-to=. "$(dirname "$f")/$p")
         { [ -e "$x" ] && ! git check-ignore -q "$x"; } || echo "$f: $p"
       done <<< "$links" | wc -l)"
}

goal_G_DOCS_ENGLISH() {
  want_last "english" '^english: [1-9][0-9]* files, [0-9]+ allowed, 0 findings$' '^[^ :]+:[0-9]+:' -- scripts/check-english.sh
}

goal_G_DOCS_EMPTY_PARENS() {
  want_last "empty parens" '^empty-parens: [1-9][0-9]* sources, 0 found, 0 unlisted exceptions$' \
    '^(exception without a reason|no such file): |^[^ ]+\.[a-z]+: ' -- \
    count_is "$(wc -w <<< "$DOCS")" python3 -B scripts/check-test-names.py --empty-parens --exceptions scripts/empty-parens-exceptions.txt $DOCS
}

preheat_run() {
  local out kinds with
  out=$(python3 -B scripts/check-std-preheat.py --ozen $OZ 2>&1)
  [ -z "$out" ] || printf '%s\n' "$out"
  kinds=$(sed -nE 's/^oven kinds: ([0-9]+), with preheatTime: [0-9]+$/\1/p' <<< "$out")
  with=$(sed -nE 's/^oven kinds: [0-9]+, with preheatTime: ([0-9]+)$/\1/p' <<< "$out")
  [ -z "$kinds" ] || echo "preheat: $kinds oven kinds, $((kinds - with)) without preheatTime"
}

goal_G_STD_PREHEAT() {
  want_last "oven kinds" '^preheat: [1-9][0-9]* oven kinds, 0 without preheatTime$' '^no preheatTime: ' -- preheat_run
}

goal_G_SAMPLE_UNUSED() {
  local s out ozen=$PWD/$OZ
  out=$(for s in samples/*/; do (cd "$s" && "$ozen" check --format json 2>/dev/null); echo; done)
  want_ge1 "samples" "$(ls -d samples/*/ | wc -l)"
  want_eq "samples checked" "$(ls -d samples/*/ | wc -l)" "$(grep -c '"schemaVersion"' <<< "$out")"
  want_none "unusedValue in samples" "$(grep -c '"schemaVersion"' <<< "$out")" "$(grep -o '"name":"unusedValue"' <<< "$out" | wc -l)"
}

goal_G_CORE_LIMIT_PAIRS() {
  want_last "limit pairs" '^limit-pairs: [1-9][0-9]* pairs, 0 not exact$' '^not exact: ' -- \
    python3 -B scripts/check-limit-pairs.py --ozen $OZ tests/golden
}

goal_G_CORE_LANG_ITEMS() {
  want_last "lang-items" '^lang-items: [1-9][0-9]* rows, 0 not declared, 0 literals outside the table and the allow list$' \
    '^(not declared|literal|check-lang-items): ' -- python3 -B scripts/check-lang-items.py --table core/src/lang_items.def \
    --std stdlib --std estimates --core core/src --allow scripts/lang-items-allow.txt
  want_eq "allow lines without a reason" 0 "$(grep -vcE '^[A-Za-z]+ +# .+' scripts/lang-items-allow.txt 2>/dev/null)"
}

goal_G_CORE_TABLES() {
  want_last "tables" '^tables: 10 tables, [1-9][0-9]* rows, 0 differences$' '^[a-z][a-z -]*: ' -- python3 -B scripts/check-tables.py
}

goal_G_CORE_LAYERS() {
  want_last "layers" '^layers: [1-9][0-9]* files, [1-9][0-9]* edges, 0 findings, [0-9]+ excepted, 0 stale, 0 malformed$' \
    '[[:cntrl:]]|^stale exception: |^ask: |: (want |not |no line )' -- python3 -B scripts/check-layers.py
}

goal_G_CORE_ESTIMATES_SEPARATE() {
  want_last "model words in core/src and cli/src" '^separate: [1-9][0-9]* files, [0-9]+ lines, 0 not excepted, 0 stale, 0 ambiguous, 0 malformed$' \
    '^(not excepted|stale|ambiguous): |: want FILE' -- python3 -B scripts/check-estimates-separate.py scripts/estimates-separate-exceptions.txt
  want_grep0 "model data in stdlib/" -lE '^\s*(heating \{|hardness:)|enum Hardness|nominalCutSize' -- stdlib
}

goal_G_CORE_CURRENT_SYNTAX() {
  local files n
  files=$(git ls-files '*.ozen' ':!tests/golden/removed' ':!tests/golden/silent')
  want_ge1 "files outside the tests of removed syntax" "$(grep -c . <<< "$files")"
  want_none "files that give SYN018" "$(grep -c . <<< "$files")" \
    "$(tr '\n' '\0' <<< "$files" | xargs -0 -P 8 -I{} sh -c '"$0" check "$1" 2>&1 | grep -q " SYN018 " && echo "$1"' "$OZ" {} | wc -l)"
  want_last "annotations" '^annotations: [1-9][0-9]* files, [0-9]+ checked, 0 with NAM022$' '^(NAM022|no result): |^no \.ozen file ' -- \
    scripts/check-annotations.sh $OZ
  n=$(last_num "$last_line" 1)
  want_eq "every file checked" "annotations: $n files, $n checked, 0 with NAM022" "$last_line"
}

goal_G_REPO_NO_OLD_FORMS() {
  want_grep0 "old forms" -nE ': T[<,)]|-> T\b|uses [^\n]* for |kitchen [A-Za-z]+ *: *Options|(^|[^A-Za-z])Person \{|people: \[' \
    -- '*.ozen' 'README.md' 'cli/README.md' 'reference/*.md' 'docs/concept.md' 'site/index.html' \
    ':!tests/golden/removed' ':!tests/golden/silent' ':!tests/golden/people/diner-type.ozen' \
    ':!tests/golden/people/allergy-undefined-record-fields.ozen'
}

goal_G_REPO_TEST_NAMES() {
  want_last "names" '^names: [1-9][0-9]* declarations, [0-9]+ bindings, 0 one-letter, 0 unlisted exceptions$' \
    '^(exception without a reason|no such file): |^[^ ]+\.[a-z]+: |^no sources' -- \
    python3 -B scripts/check-test-names.py --exceptions scripts/test-names-exceptions.txt tests core/tests/unit bindings/inputs
  want_last "empty parens" '^empty-parens: [1-9][0-9]* sources, 0 found, 0 unlisted exceptions$' \
    '^(exception without a reason|no such file): |^[^ ]+\.[a-z]+: |^no sources' -- \
    python3 -B scripts/check-test-names.py --empty-parens --exceptions scripts/empty-parens-exceptions.txt \
    tests core/tests/unit bindings/inputs renderers/test/inputs
}

goal_G_REPO_SEPARATION() {
  want_last "separation" '^separation: (staged: [1-9][0-9]* files|[1-9][0-9]* commits), [0-9]+ with expectations, 0 mixed$' \
    '^mixed: |^separation: (rule without|no rules|push range)' -- scripts/check-commit-separation.sh --rules scripts/separation-rules.txt
}

goal_G_REPO_LINT_BUDGET() {
  local s t
  s=$(date +%s%N)
  want_ok "lint goals" scripts/goals.sh --lint
  t=$(( ($(date +%s%N) - s) / 1000000 ))
  want_eq "lint time <= 60000 ms ($t ms)" 1 "$([ "$t" -le 60000 ] && echo 1)"
}

goal_G_REPO_RULESYNC() {
  need node npx || return
  want_ok "generate --check" scripts/rulesync.sh generate --check
  want_none "changes after generate" "$(grep -c . scripts/agent-outputs.txt 2>/dev/null)" \
    "$(scripts/rulesync.sh generate >/dev/null 2>&1 && git status --porcelain --untracked-files=no | wc -l)"
  want_eq "targets and features" "['agentsmd', 'claudecode', 'codexcli', 'copilot', 'cursor'] ['permissions', 'rules']" \
    "$(python3 -c 'import json,re; c=json.loads(re.sub(r"(?m)^\s*//.*$","",open("rulesync.jsonc").read())); print(sorted(c["targets"]), sorted(c["features"]))' 2>&1)"
  want_eq "rule files" 1 "$(ls .rulesync/rules 2>/dev/null | wc -l)"
  want_eq "root rule" 1 "$(grep -c '^root: true' .rulesync/rules/overview.md 2>/dev/null)"
  want_none "untracked outputs" "$(grep -c . scripts/agent-outputs.txt 2>/dev/null)" \
    "$(while read -r p; do git ls-files --error-unmatch "$p" >/dev/null 2>&1 || echo "$p"; done < scripts/agent-outputs.txt | wc -l)"
  want_re "rulesync line in toolchain.txt" '^[0-9]+\.[0-9]+\.[0-9]+ npx$' "$(awk '$1 == "rulesync" { print $2, $3 }' toolchain.txt)"
  want_eq "node >= 22.22 for rulesync" 1 "$(awk '$1 == "node" { split($2, v, "."); print (v[1] > 22 || (v[1] == 22 && v[2] >= 22)) }' toolchain.txt)"
}

goal_G_REPO_RELEASE_PUBLISHED() {
  need gh || return
  local v t d out run
  v=$(cat VERSION); t="v$v"
  want_eq "assets" 4 "$(gh release view "$t" --json assets --jq '.assets[].name' 2>/dev/null |
    grep -cxE "ozen-$v-(linux-x86_64\.tar\.gz|macos-universal\.tar\.gz|wasm\.zip)|SHA256SUMS")"
  d=build/release-published; rm -rf $d; mkdir -p $d
  out=$(gh release download "$t" -D $d 2>&1 &&
    cd $d && LC_ALL=C sha256sum -c SHA256SUMS | grep -c ': OK$' && tar xzf ozen-$v-linux-x86_64.tar.gz && ozen-$v/bin/ozen --version)
  want_eq "downloaded archives" "3
ozen $v" "$out"
  run=$(gh run list --workflow release.yml --commit "$(git rev-list -n 1 "$t" 2>/dev/null)" --json databaseId,conclusion \
    --jq '.[0] | (.databaseId | tostring) + " " + .conclusion' 2>&1)
  # The publish job runs inside this release run, which is still in progress there.
  [ -n "${GITHUB_RUN_ID:-}" ] && [ "${run%% *}" = "$GITHUB_RUN_ID" ] && run="$GITHUB_RUN_ID success"
  want_eq "release run" success "${run#* }"
  want_eq "guide at the tag" reference/ai-guide.md \
    "$(gh api "repos/atsuki-seo/Ozen/contents/reference/ai-guide.md?ref=$t" --jq .path 2>&1)"
}

goal_G_DOCS_EXAMPLES() {
  need node || return
  want_last "README.md" '^readme: 1 examples, 0 mismatches$' '^example [0-9]+ ' -- \
    scripts/check-readme-example.sh --readme README.md --ozen $OZ
  want_last "cli/README.md" '^readme: 2 examples, 0 mismatches$' '^example [0-9]+ ' -- \
    scripts/check-readme-example.sh --readme cli/README.md --ozen $OZ
  want_last "renderers/README.md" '^readme: 1 examples, 0 mismatches$' '^example [0-9]+ ' -- \
    scripts/check-readme-example.sh --readme renderers/README.md --ozen $OZ
  want_last "reference/language.md" '^readme: [1-9][0-9]* examples, 0 mismatches$' '^example [0-9]+ ' -- \
    scripts/check-readme-example.sh --readme reference/language.md --ozen $OZ
  want_last "reference/estimates.md" '^readme: 2 examples, 0 mismatches$' '^example [0-9]+ ' -- \
    scripts/check-readme-example.sh --readme reference/estimates.md --ozen $OZ
}

goal_G_DOCS_REFERENCE() {
  local fields
  want_last "refgen" '^refgen: 3 files, 0 differ$' '^differs: |^refgen: [a-z]' -- python3 -B tools/refgen/refgen.py --check
  want_eq "std entries" "$($OZ debug definitions 2>/dev/null | python3 -c 'import json,sys; print(sum(1 for d in json.load(sys.stdin)["definitions"] if d["kind"] == "action" and d["module"].startswith("std.") and not d["local"]))')" \
    "$(grep -c '^## `' reference/std.md)"
  want_ge1 "diagnostic codes" "$(grep -c '^OZNI_DIAG(' core/src/diag_codes.def)"
  want_eq "diagnostic entries" "$(grep -c '^OZNI_DIAG(' core/src/diag_codes.def)" "$(grep -c '^## [A-Z]\{3\}[0-9]\{3\} ' reference/diagnostics.md)"
  want_eq "guide size" ok "$([ "$(wc -c < reference/ai-guide.md)" -le 65536 ] 2>/dev/null && echo ok)"
  want_ge1 "fields printed" "$($OZ debug fields 2>/dev/null | wc -l)"
  fields=$($OZ debug fields 2>/dev/null | awk '{print $2}' | sort -u)
  want_none "fields missing in the reference" "$(grep -c . <<< "$fields")" \
    "$(while read -r f; do grep -qF -- "\`$f\`" reference/language.md || echo "$f"; done <<< "$fields" | wc -l)"
}

goal_G_DOCS_SITE() {
  need node || return
  want_last "site examples" '^site-examples: [1-9][0-9]* examples, 0 mismatched, 0 unmapped$' '^(unmapped|mismatched) (code|output): ' -- \
    python3 -B scripts/check-site-examples.py --ozen $OZ site/index.html
}

goal_G_STD_CHECK() {
  want_last "std-check" '^result ok errors=0 warnings=0 infos=0$' '^(error|warning|info) [A-Z]{3}[0-9]{3} ' -- $OZ debug std-check
}

goal_G_API_FORMATS() {
  need_py yaml || return
  local n
  want_last "formats" '^formats: [1-9][0-9]* inputs, 0 differ$' '^(tests|samples)/' -- \
    python3 -B scripts/check-format-same.py --ozen $OZ tests/golden samples
  n=$(($(scripts/golden-entries.sh tests/golden | wc -l) + $(grep -hcE '^  - name:' samples/*/expect.yaml | awk '{n+=$1} END {print n}')))
  want_eq "inputs >= goldens and sample runs ($n)" 1 "$([ "$(last_num "$last_line" 1)" -ge "$n" ] 2>/dev/null && echo 1)"
}

goal_G_API_IR_INVARIANT() {
  need_py jsonschema || return
  want_last "ir-invariant" '^ir-invariant: [1-9][0-9]* results, 0 problems$' '^(tests|samples)/|^no entry ' -- \
    python3 -B scripts/check-ir-invariant.py --ozen $OZ --schema schemas/result.schema.json tests/golden samples
  want_eq "results >= 300" 1 "$([ "$(last_num "$last_line" 1)" -ge 300 ] 2>/dev/null && echo 1)"
}

goal_G_API_ESTIMATES_LAYER() {
  local w n v out
  need gcc || return
  w=$(mktemp -d)
  if ! { python3 -B scripts/check-estimates-layer.py --make-variants "$w/v" >/dev/null &&
         scripts/build-plain.sh HEAD "$w/new" >/dev/null &&
         scripts/build-plain.sh --estimates "$w/v/empty" HEAD "$w/empty" >/dev/null &&
         scripts/build-plain.sh --estimates "$w/v/scaled" HEAD "$w/scaled" >/dev/null &&
         scripts/build-plain.sh --estimates "$w/v/broken" HEAD "$w/broken" >/dev/null; }; then
    fail "variants or builds failed"; rm -rf "$w"; return
  fi
  want_eq "EST008 of the broken package" 1 "$("$w/broken/ozen" debug std-check 2>&1 | grep -c ' EST008 ')"
  want_last "broken package" '^result ok errors=0 warnings=1 infos=0$' ' [A-Z]{3}[0-9]{3} ' -- "$w/broken/ozen" debug std-check
  n=$(find tests/golden -name '*.out' | wc -l)
  want_ge1 "golden outputs" "$n"
  python3 -B scripts/check-estimates-layer.py --ozen $OZ tests/golden > "$w/plain.txt" 2>&1
  want_last "goldens" '^layer: [1-9][0-9]* inputs, 0 differ$' '^tests/' -- count_is "$n" cat "$w/plain.txt"
  want_eq "schedule codes" "MAC001, SCH003, SCH005, SCH006, SCH007, SCH008, SCH009, SCH010, SCH011" \
    "$(sed -n 's/^schedule codes: //p' "$w/plain.txt")"
  for v in empty scaled; do
    want_last "goldens, variant $v" '^layer: [1-9][0-9]* inputs, 0 differ$' '^tests/' -- \
      count_is "$n" python3 -B scripts/check-estimates-layer.py --ozen "$w/new/ozen" --variant "$v=$w/$v/ozen" tests/golden
  done
  want_last "goldens, blanked inputs" '^layer: [1-9][0-9]* inputs, 0 differ, [0-9]+ skipped$' '^tests/' -- \
    python3 -B scripts/check-estimates-layer.py --ozen "$w/new/ozen" --blank-input tests/golden
  need_py yaml || { rm -rf "$w"; return; }
  want_last "samples" '^layer: [1-9][0-9]* inputs, 0 differ$' '^samples/' -- python3 -B scripts/check-estimates-layer.py --ozen $OZ samples
  want_eq "sample runs >= samples" 1 "$([ "$(last_num "$last_line" 1)" -ge "$(find samples -name expect.yaml | wc -l)" ] 2>/dev/null && echo 1)"
  for v in empty scaled; do
    want_last "samples, variant $v" '^layer: [1-9][0-9]* inputs, 0 differ$' '^samples/' -- \
      python3 -B scripts/check-estimates-layer.py --ozen "$w/new/ozen" --variant "$v=$w/$v/ozen" samples
  done
  want_last "samples, blanked inputs" '^layer: [1-9][0-9]* inputs, 0 differ, [0-9]+ skipped$' '^samples/' -- \
    python3 -B scripts/check-estimates-layer.py --ozen "$w/new/ozen" --blank-input samples
  rm -rf "$w"
}

goal_G_REPO_TOOLS() {
  need gcc clang cmake node || return
  [ "$skip_missing" -eq 0 ] || { missing "the pinned toolchain of CI"; return; }
  local n
  want_last "tools" '^tools: [1-9][0-9]* checked, 0 mismatched$' '^(mismatch|no such file): ' -- scripts/check-tools.sh
  n=$(awk '$0 !~ /^[[:space:]]*(#|$)/ && ($3 == "" || $3 == "linux")' toolchain.txt | wc -l)
  want_eq "tools count" "$n" "$(last_num "$last_line" 1)"
}

goal_G_REPO_SELFTESTS() {
  local n k
  need gcc clang nm objdump ar node || return
  need_py yaml jsonschema openpyxl || return
  want_last "selftests" '^selftests: [1-9][0-9]* scripts, 0 without test, 0 without empty-input, 0 failed(, [0-9]+ skipped)?$' \
    '^(failed|without test|without empty-input|listed but missing|test missing|not executable|unknown CI job|not run in CI): |^scripts/[a-z.-]+:[0-9]+: |^FAIL ' -- \
    scripts/check-selftests.sh
  n=$(awk '$1 !~ /^#/ && NF >= 2 && $0 !~ / @[a-z]/' scripts/selftests.txt 2>/dev/null | wc -l); k=$(last_num "$last_line" 5)
  want_ge1 "self-tests run here" "$(( ${n:-0} - ${k:-0} ))"
}

goal_G_REPO_SELFTEST_COVERAGE() {
  want_last "coverage" '^selftests: [1-9][0-9]* scripts, 0 without test, 0 without empty-input, 0 failed(, [0-9]+ skipped)?$' \
    '^(without test|without empty-input|listed but missing|test missing|not executable|unknown CI job|not run in CI): |^scripts/[a-z.-]+:[0-9]+: ' -- \
    scripts/check-selftests.sh --no-run
}

goal_G_REPO_RED_FIRST() {
  need node gh cmake gcc clang || return
  need_py yaml jsonschema || return
  want_last "red-first" '^red-first: [1-9][0-9]* commits, [0-9]+ with expectations, 0 not red$' '^not red: |^red-first: [a-z]' -- \
    scripts/check-red-first.sh --since-success
}




goal_G_VOCAB_FROZEN() {
  want_ge1 "frozen files" "$(git ls-files -- $FROZEN | wc -l)"
  want_eq "frozen files changed" "" "$(diff <(tail -n +2 scripts/vocab-frozen.txt 2>&1) <(git ls-files -s -- $FROZEN))"
}

vocab_fast() {
  want_last "schema" '^schema: 11 files, 0 errors$' '^error |Error' -- python3 -B tools/vocabcheck/vocabcheck.py schema
  want_last "check" '^check: 0 errors, ' '^error |Error' -- python3 -B tools/vocabcheck/vocabcheck.py check
  want_last "lists" '^lists: [1-9][0-9]* listed, 0 missing; values: [0-9]+ checked, 0 mismatched; relations: [0-9]+ listed, 0 mismatched$' \
    '^(missing|value mismatch|relation mismatch): |Error' -- \
    python3 -B tools/vocabcheck/vocabcheck.py lists spec/coverage/concept-lists.yaml spec/coverage/concept-relations.yaml
  want_last "sample" '^sample: 0 errors; expectations: [1-9][0-9]* checked, 0 failed$' '^error |^expectation failed: |Error' -- \
    python3 -B tools/vocabcheck/vocabcheck.py sample spec/samples/curryRice.yaml
  want_last "sources" '^sources: [1-9][0-9]* primary, [0-9]+ provisional, 0 missing fields, 0 quote mismatches, 0 provisional without search, 0 pdf in repo$' \
    '^(provisional without search|missing field|quote mismatch): |Error' -- python3 -B tools/vocabcheck/sources.py spec/vocab spec/sources/search-log.yaml
  want_last "prior-work" '^prior-work: [1-9][0-9]* elements from 4 sources, 0 unmapped, 0 without page$' '^(unmapped|without page): |Error' -- \
    python3 -B tools/vocabcheck/priorwork.py spec/notes/prior-work-elements.yaml spec/notes/prior-work.md
}

unittest_run() {
  local out
  out=$(python3 -B -m unittest discover -s tools -t . -p 'test_*.py' 2>&1)
  printf '%s\n' "$out"
  printf 'unittest: %s tests ran, %s skipped, %s\n' "$(sed -nE 's/^Ran ([0-9]+) tests? in .*/\1/p' <<< "$out")" \
    "$(tail -n 1 <<< "$out" | sed -nE 's/.*skipped=([0-9]+).*/\1/p' | grep . || echo 0)" \
    "$(tail -n 1 <<< "$out" | grep -qE '^OK( |$)' && echo OK || echo FAILED)"
}

vocab_unit() {
  local ran skips
  read -r _ ran _ skips < <(head -n 1 scripts/vocab-frozen.txt 2>/dev/null)
  want_ge1 "frozen tests" "${ran:-0}"
  want_last "unittest" "^unittest: [1-9][0-9]* tests ran, ${skips:-0} skipped, OK\$" '^(FAIL|ERROR): |^[A-Za-z]+Error: ' -- \
    count_is "${ran:-0}" unittest_run
}

goal_G_VOCAB_CHECK() {
  need_py yaml jsonschema openpyxl || return
  vocab_fast
  vocab_unit
  want_none "pdf in repo" "$(git ls-files | wc -l)" "$(git ls-files '*.pdf' | wc -l)"
}

# In the lint, the unit tests run only when the commit changes a frozen folder.
goal_G_VOCAB_CHECK_FAST() {
  need_py yaml jsonschema || return
  vocab_fast
  if [ "$lint" -eq 1 ] && [ -n "$(git diff --cached --name-only -- $FROZEN)" ]; then
    need_py openpyxl || return
    vocab_unit
  fi
}








nofloat() {
  local inc=$1 src=$2 hdrs=$3 f files
  # -O0 keeps every float type that the source names, and compiles in a fraction of the -O2 time.
  if printf '%s\0' $src/*.c | xargs -0 -P 8 -I{} gcc -std=c2x -O0 -mgeneral-regs-only $inc -c {} -o /dev/null >/dev/null 2>&1; then
    pass "nofloat compile"
  else
    fail "nofloat compile"
  fi
  files=($hdrs)
  want_none "token files missing" "${#files[@]}" "$(for f in "${files[@]}"; do [ -f "$f" ] || echo "$f"; done | wc -l)"
  want_none "float/double tokens" "$(for f in "${files[@]}"; do [ -f "$f" ] && echo "$f"; done | wc -l)" \
    "$(for f in "${files[@]}"; do gcc -x c -fpreprocessed -dD -E -P "$f" 2>/dev/null; done | grep -wE 'float|double' | wc -l)"
}

skip() { printf 'skip  %s\n' "$1"; }

goal_G_REPO_NOREPLY() {
  local local_email list=scripts/email-allowed.txt found n line
  want_eq "commit emails" "$NOREPLY " "$(git log --all --format='%ae%n%ce' | sort -u | tr '\n' ' ')"
  local_email=$(git config --local user.email)
  if [ -z "$local_email" ] && [ "${GITHUB_ACTIONS:-}" = true ]; then
    skip "local user.email: none on GitHub Actions"
  else
    want_eq "local user.email" "$NOREPLY" "$local_email"
  fi
  want_eq "annotated tags with another tagger" "" "$(git for-each-ref refs/tags --format='%(objecttype) %(refname:short) %(taggeremail)' |
    awk -v nr="<$NOREPLY>" '$1 == "tag" && $3 != nr { printf "%s ", $2 }')"
  want_ge1 "tracked files" "$(git ls-files | wc -l)"
  want_ge1 "allowed addresses" "$(grep -cvE '^(#|$)' "$list" 2>/dev/null)"
  want_eq "lines of $list" "" "$(awk -F '\t' '!/^#/ && NF { if (NF != 2 || $1 == "" || $2 == "") print FILENAME ":" FNR ": want REGEX<TAB>REASON"
      else print FNR "\t" $1 }' "$list" 2>/dev/null |
    while IFS=$'\t' read -r n line; do
      case "$n" in
        *:*) echo "$n" ;;
        *) grep -qE -e "$line" <<< "" 2>/dev/null; [ $? -ne 2 ] || echo "$list:$n: not an extended regular expression" ;;
      esac
    done)"
  found=$(git grep -nIoE '[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}' -- . 2>/dev/null)
  n=$(grep -c . <<< "$found")
  if ! found=$(awk -F '\t' 'NR == FNR { if (!/^#/ && NF == 2) re[++k] = $1; next }
    { a = $0; sub(/^.*:/, "", a); ok = 0; for (i = 1; i <= k; i++) if (a ~ ("^(" re[i] ")$")) ok = 1; if (!ok) print }' "$list" - <<< "$found" 2>/dev/null); then
    fail "addresses in tracked files: the match against $list failed"
  elif [ -n "$found" ]; then
    while IFS= read -r line; do fail "address not allowed: $line"; done <<< "$found"
  else
    pass "addresses in tracked files: $n found, all allowed"
  fi
}

goal_G_REPO_CLAUDEMD() {
  want_ge1 "docs/ rule" "$(grep -c 'docs/' CLAUDE.md)"
  want_ge1 "Japanese rule" "$(grep -ciE 'japanese|日本語' CLAUDE.md)"
}



goal_G_REPO_VERSION() {
  local v
  v=$(cat VERSION)
  want_eq "ozen --version" "ozen $v" "$(build/core-gcc-release/ozen --version 2>&1)"
  want_ge1 "stdlib version" "$(grep -cE "^ *version: *\"$v\"" stdlib/package.ozen)"
  want_grep0 "literal ozenVersion in golden outputs" -lE '"ozenVersion":"[0-9]' -- tests/golden
  want_grep0 "literal SARIF tool version in golden outputs" -lE '"name":"ozen","version":"[0-9]' -- tests/golden
  want_eq "SARIF placeholder" 1 "$(grep -c '{{STD_VERSION}}' tests/golden/api/sarif-mapping.out)"
}

goal_G_CORE_BUILD() {
  need cmake gcc clang || return
  want_last "core-build" '^core-build: 4 configs, 0 failed$' '^(build failed:|unknown config) |[Ee]rror' -- scripts/build-core.sh
  want_last "README build command" '^core-build: 1 configs, 0 failed$' '^(build failed:|unknown config) |[Ee]rror' -- \
    scripts/build-core.sh --only core-gcc-release
}

goal_G_CORE_FLAGS() {
  local c
  for c in $CCFGS; do
    want_last "flags $c" '^flags: [1-9][0-9]* files, 0 missing$' '^missing in |Error' -- \
      python3 -B scripts/check-flags.py --std-gcc c2x --std-clang c23 --extra -Wswitch-enum build/$c/compile_commands.json
  done
}

goal_G_CORE_C23_SUBSET() {
  need gcc clang || return
  want_last "c23" '^c23: 12 allowed probes ok on ([2-9]|[1-9][0-9]+) toolchains, 0 banned uses$' \
    '^(probe failed|banned|unreadable CI result): |^no \.c or \.h file ' -- scripts/check-c23-subset.sh core/src cli/src
}

ctest_run() {
  local out
  out=$(ctest --test-dir "$1" --output-on-failure 2>&1)
  printf '%s\n' "$out"
  sed -nE -e 's/^([0-9]+)% tests passed, ([0-9]+) tests failed out of ([0-9]+)$/unit: \3 tests, \2 failed, \1% passed/p' \
    -e 's/^([0-9]+)% tests passed out of ([0-9]+)$/unit: \2 tests, 0 failed, \1% passed/p' <<< "$out"
}

goal_G_CORE_UNIT() {
  local c n
  if has ctest; then
    n=$(ctest --test-dir build/core-gcc-debug-san -N 2>/dev/null | sed -nE 's/^Total Tests: ([0-9]+)$/\1/p')
    want_ge1 "unit tests" "${n:-0}"
    for c in $CCFGS; do
      want_last "unit $c" '^unit: [1-9][0-9]* tests, 0 failed, 100% passed$' '\*\*\*|^[[:space:]]+[0-9]+ - ' -- count_is "$n" ctest_run "build/$c"
    done
    return
  fi
  n=$(scripts/run-unit.sh --list 2>/dev/null | grep -vc '^will_fail_with_sanitizers ')
  want_ge1 "unit tests" "${n:-0}"
  for c in $CCFGS; do
    want_last "unit $c" '^unit: [1-9][0-9]* tests, 0 failed$' '.' -- count_is "$n" scripts/run-unit.sh "build/$c"
  done
}

unit_list() {
  scripts/run-unit.sh --list > "$1" 2>&1 || { cat "$1"; echo "unit-list: scripts/run-unit.sh --list failed"; return; }
  python3 -B - "$1" <<'PY'
import re, sys

def words(text):
    text = text.replace("${CMAKE_CURRENT_SOURCE_DIR}/", "core/").replace("$<TARGET_FILE:ozen_lib>", "libozen.a")
    return " ".join(text.replace("${OZN_GOLDEN_INPUTS}", "tests/golden/**/*.ozen").split())

names = re.findall(r"^OZN_TEST\(([a-z0-9_]+)\)$", open("core/tests/unit/tests.def").read(), re.M)
lines = open("core/CMakeLists.txt").read().split("\n")
listed, will_fail, body, depth = {}, set(), [], 0
for line in lines:
    s = line.strip()
    if depth == 0 and s.startswith("foreach(l IN LISTS OZN_UNIT_LINES)"):
        depth = 1
        continue
    if depth:
        if s.startswith("endforeach("):
            depth = 0
            continue
        body.append(s)
        continue
    m = re.match(r"add_test\(NAME (\S+) COMMAND (.*)\)$", s)
    if m:
        listed[m.group(1)] = words(m.group(2))
for t in names:
    stack = [True]
    for s in body:
        m = re.match(r'if\(t STREQUAL "([^"]*)"\)$', s)
        n = re.match(r'if\(t MATCHES "([^"]*)" AND OZN_SANITIZE\)$', s)
        if m or n:
            stack.append(stack[-1] and (t == m.group(1) if m else re.search(n.group(1), t) is not None))
        elif s.startswith("if("):
            stack.append(False)
        elif s == "else()":
            stack[-1] = stack[-2] and not stack[-1]
        elif s == "endif()":
            stack.pop()
        elif stack[-1]:
            m = re.match(r"add_test\(NAME \$\{t\} COMMAND (.*)\)$", s)
            if m:
                listed[t] = words(m.group(1).replace("${t}", t))
            if re.match(r"set_tests_properties\(\$\{t\} PROPERTIES WILL_FAIL TRUE\)$", s):
                will_fail.add(t)
runner, runner_fail = {}, set()
for line in open(sys.argv[1]).read().split("\n"):
    if line.startswith("will_fail_with_sanitizers "):
        runner_fail = set(line.split()[1:])
    elif line.strip():
        name, _, rest = line.partition(" ")
        runner[name] = " ".join(rest.split())
differ = 0
for t in sorted(set(listed) | set(runner)):
    if t not in runner:
        print("only in core/CMakeLists.txt: %s" % t)
    elif t not in listed:
        print("only in scripts/run-unit.sh: %s" % t)
    elif listed[t] != runner[t]:
        print("differs: %s: core/CMakeLists.txt '%s', scripts/run-unit.sh '%s'" % (t, listed[t], runner[t]))
    else:
        continue
    differ += 1
if will_fail != runner_fail:
    print("differs: WILL_FAIL with sanitizers: core/CMakeLists.txt %s, scripts/run-unit.sh %s" % (sorted(will_fail), sorted(runner_fail)))
    differ += 1
print("unit-list: %d tests, %d differ" % (len(listed), differ))
PY
}

goal_G_CORE_UNIT_LIST() {
  local out
  out=$(mktemp)
  want_last "unit list" '^unit-list: [1-9][0-9]* tests, 0 differ$' '^(only in [^:]+|differs): ' -- unit_list "$out"
  rm -f "$out"
}

golden_entries() {
  scripts/golden-entries.sh tests/golden | wc -l
}

goal_G_CORE_GOLDEN() {
  local c n
  n=$(golden_entries)
  want_ge1 "golden entries" "$n"
  for c in $CCFGS; do
    want_last "golden $c" '^golden: [1-9][0-9]* passed, 0 failed, 0 timed out$' '^(FAIL|TIMEOUT) ' -- \
      count_is "$n" scripts/run-golden.sh "build/$c/ozen" tests/golden
  done
}

goal_G_CORE_GRAMMAR() {
  want_last "grammar" '^grammar: [1-9][0-9]* rules, 0 not covered$' '^(not covered|unknown rule): ' -- \
    python3 -B scripts/check-grammar-coverage.py --ozen build/core-gcc-release/ozen core/grammar.ebnf tests/golden
}

goal_G_CORE_PURE() {
  need nm || return
  want_last "pure" '^pure: 0 disallowed symbols, 0 disallowed includes$' '^disallowed (symbol|include): |^pure: library ' -- \
    scripts/check-pure.sh core/src build/core-gcc-release/libozen.a build/core-clang-release/libozen.a
  want_last "pure with sanitizers" '^pure: 0 disallowed symbols, 0 disallowed includes$' '^disallowed (symbol|include): |^pure: library ' -- \
    scripts/check-pure.sh --san core/src build/core-gcc-debug-san/libozen.a build/core-clang-debug-san/libozen.a
}

goal_G_CORE_LIBC_CALLS() {
  want_last "libc-calls" '^libc-calls: [1-9][0-9]* files, 0 findings$' '^(core|scripts)/[^ ]+:[0-9]+: ' -- python3 -B scripts/check-libc-calls.py
}

goal_G_CORE_NOGLOBAL() {
  need objdump || return
  want_last "noglobal" '^noglobal: [1-9][0-9]* objects, 0 writable sections$' '^writable section: |Error|^usage: ' -- \
    python3 -B scripts/check-noglobal.py build/core-gcc-release/libozen.a build/core-clang-release/libozen.a
}

goal_G_CORE_NOFLOAT() {
  need gcc || return
  nofloat "-Icore/include -Icore/src" core/src "core/src/*.c core/src/*.h core/include/*.h"
}

goal_G_CORE_NOINT128() {
  want_grep0 "int128" -nwE '__int128|__uint128_t|_BitInt' -- core cli
}

goal_G_CORE_ARENA_ACCESS() {
  want_grep0 "arena structs outside arena.c" -nE 'struct ozni_arena[a-z_]*[[:space:]]*\{' -- core ':!core/src/arena.c'
  want_eq "index static_assert" 1 "$(git grep -cF 'static_assert(sizeof(ozni_index) == 4' -- core/src/arena.h | sed 's/.*://')"
}

goal_G_CORE_OOM() {
  local files n
  mapfile -t files < <(find tests/golden -name '*.ozen' | sort)
  n=${#files[@]}
  want_ge1 "inputs" "$n"
  want_last "oom" '^oom: [1-9][0-9]* files, [0-9]+ points, 0 failures$' ': failing allocation |: the run without failures |^cannot read ' -- \
    build/core-gcc-debug-san/ozen_oom_test "${files[@]}"
  want_eq "files run" "$n" "$(last_num "$last_line" 1)"
}

goal_G_CORE_DIAG_REGISTRY() {
  local n
  want_last "diag" '^diag: [1-9][0-9]* codes, 0 duplicate codes, 0 duplicate names, 0 bad codes, 0 unlisted, 0 unused$' \
    '^(bad code|unlisted|bad retired code|retired but shown|unused): ' -- scripts/check-diag-registry.sh
  want_grep0 "EST codes that are errors" -nE -e '^OZNI_DIAG\([A-Z0-9]+, EST,' --and --not -e ', (WARNING|INFO)\)$' -- core/src/diag_codes.def
  n=$(grep -cvE '^[[:space:]]*(#|$)' core/tests/diag-names.txt)
  want_eq "diag codes = names" "$n" "$(last_num "$last_line" 1)"
  want_none "retired codes named in the code" "$(grep -cvE '^[[:space:]]*(#|$)' core/tests/diag-retired.txt)" \
    "$(grep -vE '^[[:space:]]*(#|$)' core/tests/diag-retired.txt | while read -r c; do
         n=$(sed -nE "s/^[[:space:]]*OZNI_DIAG\($c, *([A-Z]+), *([A-Za-z0-9_]+).*/OZNI_D_\1_\2/p" core/src/diag_codes.def)
         [ -n "$n" ] && git grep -qw -- "$n" -- 'core/src/*.c' 'cli/src/*.c' && echo "$c"
       done | wc -l)"
}

goal_G_CORE_DIAG_APPEND() {
  local files="core/src/diag_codes.def core/src/diag_layers.def"
  want_none "deleted registry lines" "$(git rev-list --count HEAD -- $files)" \
    "$(git log --format= -p HEAD -- $files | grep -E '^-[^-]' | wc -l)"
  want_ge1 "registry commits" "$(git rev-list --count HEAD -- $files)"
}

goal_G_CORE_STD_EMBED() {
  want_ok "embedded std = stdlib" cmp <(build/core-gcc-release/ozen debug embedded-std) <(scripts/concat-std.sh stdlib)
  want_ok "embedded estimates = estimates" cmp <(build/core-gcc-release/ozen debug embedded-estimates) <(scripts/concat-std.sh estimates)
}

goal_G_CORE_PROPS() {
  local t
  for t in reindent split_merge meta_ignored monotonic display_only ir_invariant std_copy bundle_roundtrip; do
    want_last "prop $t" "^$t: [1-9][0-9]* cases, 0 (differences|decreases)$" '^(difference|decrease): ' -- \
      python3 -B tests/props/$t.py --ozen build/core-gcc-release/ozen
  done
}

goal_G_CORE_DETERMINISM() {
  local c
  want_eq "digests" 1 "$(for c in $CCFGS; do scripts/digest.sh "build/$c/ozen" tests/golden samples; scripts/digest.sh "build/$c/ozen" tests/golden samples; done | sort -u | wc -l)"
}

goal_G_CORE_FUZZ() {
  need cmake clang || return
  local out st
  out=$(scripts/fuzz-core.sh 600 2>&1)
  st=$?
  want_eq "fuzz-core status" 0 "$st"
  want_eq "fuzz targets" 5 "$(grep -c '^fuzz-' <<< "$out")"
  want_re "fuzz-core" '^fuzz-[a-z]+: [1-9][0-9]* execs in ([6-9][0-9]{2}|[0-9]{4,}) s, [1-9][0-9]* seeds, 0 crashes, 0 leaks, 0 timeouts$' "$out"
  want_none "fuzz artifacts" "$(grep -c '^fuzz-' <<< "$out")" "$(ls build/fuzz-core/artifacts 2>/dev/null | wc -l)"
}

goal_G_TYPE_SEVERITY_TABLE() {
  want_last "severity" '^severity: [1-9][0-9]* examples, 0 mismatched; categories: [0-9]+ examples, 0 mismatched; std checks: [1-9][0-9]* checks, 0 mismatched$' \
    '^(mismatch|std check): |^no examples ' -- \
    python3 -B scripts/check-severity-table.py ${SEVERITY_PHASE:+--phase $SEVERITY_PHASE} core/tests/severity-examples.txt core/src/diag_codes.def stdlib
}

definitions() {
  build/core-gcc-release/ozen debug definitions > build/definitions.json
}

goal_G_STD_LISTS() {
  need_py yaml || return
  definitions
  want_last "lists" '^lists: [1-9][0-9]* listed, 0 missing; values: [0-9]+ checked, 0 mismatched; relations: [0-9]+ listed, 0 mismatched$' \
    '^(missing|value mismatch|relation mismatch): |^no entries |Error' -- \
    python3 -B tools/stdcheck/lists.py spec/coverage/concept-lists.yaml spec/coverage/concept-relations.yaml build/definitions.json
}

goal_G_STD_STATIC() {
  definitions
  want_last "std-static" '^std-static: [1-9][0-9]* definitions, 0 naming, 0 provisional-point, 0 fct-inline, 0 capability-unprovided$' \
    '^(naming|provisional-point|fct-inline|capability-unprovided): |^no definitions |Error' -- python3 -B tools/stdcheck/static.py build/definitions.json
}

goal_G_STD_PROVENANCE() {
  definitions
  want_last "provenance" '^provenance: [1-9][0-9]* values, 0 without source$' '^without source: |^no definitions |Error' -- \
    python3 -B tools/stdcheck/provenance.py build/definitions.json
  want_last "provenance of estimates" '^provenance: [1-9][0-9]* values, 0 without source$' '^without source: |^no definitions |Error' -- \
    python3 -B tools/stdcheck/provenance.py --module estimates build/definitions.json
}

goal_G_STD_SOURCES() {
  need_py yaml || return
  definitions
  want_last "sources" '^sources: ([1-9][0-9]* primary, [0-9]+ provisional|[0-9]+ primary, [1-9][0-9]* provisional), 0 missing fields, 0 quote mismatches, 0 provisional without search, 0 pdf in repo$' \
    '^(provisional without search|missing field|quote mismatch): |^no definitions |Error' -- \
    python3 -B tools/stdcheck/sources.py build/definitions.json stdlib/sources.ozen spec/sources/search-log.yaml
  want_last "sources of estimates" '^sources: ([1-9][0-9]* primary, [0-9]+ provisional|[0-9]+ primary, [1-9][0-9]* provisional), 0 missing fields, 0 quote mismatches, 0 provisional without search, 0 pdf in repo$' \
    '^(provisional without search|missing field|quote mismatch): |^no definitions |Error' -- \
    python3 -B tools/stdcheck/sources.py --module estimates build/definitions.json stdlib/sources.ozen spec/sources/search-log.yaml
}

goal_G_EST_ORACLE() {
  want_last "oracle" '^oracle: [1-9][0-9]* cases, 0 differ$' ': want \[' -- python3 -B scripts/es-oracle.py --ozen $OZ estimates
  want_eq "cases >= 36" 1 "$([ "$(last_num "$last_line" 1)" -ge 36 ] 2>/dev/null && echo 1)"
}

goal_G_STD_PHRASES() {
  need node || return
  definitions
  want_last "phrases" '^phrases: [1-9][0-9]* keys, 0 missing in ja, 0 missing in en, 0 unknown args$' \
    '^(missing in|unknown arg in) [a-z]+: |^no keys |Error' -- node renderers/tools/phrases-check.mjs build/definitions.json phrases
}

goal_G_SCHED_CHECK() {
  scripts/collect-schedules.sh build/core-gcc-release/ozen tests/golden build/results/schedules >/dev/null
  want_last "schedcheck" '^schedcheck: [1-9][0-9]* schedules, 0 violations$' '^violation: |Error' -- \
    python3 -B tools/schedcheck/schedcheck.py build/results/schedules/*.json
}

goal_G_API_EXPORTS() {
  need nm || return
  want_eq "exports" "recipe_build recipe_default_config recipe_free_string " \
    "$(nm -g --defined-only build/core-gcc-release/libozen.a | awk 'NF==3{print $3}' | grep -v '^ozni_' | sort -u | tr '\n' ' ')"
}

goal_G_API_HEADER() {
  need gcc clang || return
  local cc std
  for cc in gcc clang; do
    for std in c17 c23; do
      [ $cc = gcc ] && [ $std = c23 ] && std=c2x
      want_ok "header $cc -std=$std" $cc -std=$std -pedantic-errors -Werror -fsyntax-only -x c core/include/ozen.h
    done
  done
}

goal_G_API_SCHEMA() {
  need_py jsonschema || return
  scripts/run-golden.sh build/core-gcc-release/ozen tests/golden --json build/results/json >/dev/null 2>&1
  want_last "json" '^json: [1-9][0-9]* files, 0 invalid$' '^invalid: ' -- python3 -B tools/jsoncheck/validate.py schemas build/results/json
  want_last "schema of the goldens and samples" '^schema: [1-9][0-9]* results, 0 invalid$' '^(tests|samples)/|^no entry ' -- \
    python3 -B scripts/check-ir-invariant.py --validate-only --ozen $OZ --schema schemas/result.schema.json tests/golden samples
  want_last "record-origins" '^record-origins: [1-9][0-9]* outputs, 0 problems, 0 enumeration values unseen$' '^tests/|^unseen ' -- \
    python3 -B scripts/check-record-origins.py --ozen $OZ --schema schemas/result.schema.json tests/golden/record
  want_eq "record outputs >= 20" 1 "$([ "$(last_num "$last_line" 1)" -ge 20 ] 2>/dev/null && echo 1)"
}

goal_G_API_SARIF() {
  scripts/run-golden.sh build/core-gcc-release/ozen tests/golden --sarif build/results/sarif >/dev/null 2>&1
  want_last "sarif" '^sarif: [1-9][0-9]* files, 0 invalid$' '^invalid: ' -- \
    python3 -B tools/jsoncheck/validate.py --schema schemas/vendor/sarif-2.1.0.json build/results/sarif
}

goal_G_CLI_TESTS() {
  want_last "cli" '^cli: [1-9][0-9]* cases, 0 failed(, [0-9]+ skipped)?$' '^FAIL |^no tests |^skip: |no case ' -- \
    scripts/run-cli-tests.sh build/core-gcc-release/ozen tests/cli
}

goal_G_PLAT_LINUX() {
  need nm gcc swiftc java javac || return
  want_eq "dynamic symbols" "recipe_build recipe_default_config recipe_free_string " \
    "$(nm -D --defined-only build/core-gcc-release/libozen.so | awk 'NF==3{print $3}' | grep -vE '^(_init|_fini)$' | sort | tr '\n' ' ')"
  want_last "swift" '^swift: [1-9][0-9]* inputs, 0 mismatches$' '^mismatch: |[Ee]rror' -- bindings/linux/swift-test.sh build/core-gcc-release
  want_last "jni" '^jni: [1-9][0-9]* inputs, 0 mismatches$' '^mismatch: |[Ee]rror' -- bindings/android/jvm-test.sh build/core-gcc-release
}

goal_G_PLAT_WASM() {
  need node google-chrome || return
  want_ge1 "golden entries" "$(golden_entries)"
  want_last "wasm golden" '^golden: [1-9][0-9]* passed, 0 failed, 0 timed out$' '^(FAIL|TIMEOUT) ' -- \
    count_is "$(golden_entries)" scripts/run-golden.sh 'node build/core-wasm/ozen.js' tests/golden
  want_last "worker" '^worker: [1-9][0-9]* inputs, 0 mismatches$' '^mismatch: | not found$' -- bindings/wasm/worker-test.sh
  want_eq "wasm digest" "$(scripts/digest.sh build/core-gcc-release/ozen tests/golden samples)" "$(scripts/digest.sh 'node build/core-wasm/ozen.js' tests/golden samples)"
}

ci_ignored() {
  awk '/^    paths-ignore:/ { on = 1; next } on && /^      - / { print ":(exclude,glob)" $2; next } !/^ *#/ { on = 0 }' \
    .github/workflows/ci.yml
}

ci_covering() {
  local base ignored
  mapfile -t ignored < <(ci_ignored)
  base=$(git log -1 --format=%H HEAD -- . "${ignored[@]}")
  git rev-list "$base..HEAD"
  echo "$base"
}

ci_job_run() {
  local wf runs ids id jobs j ok
  wf=$(awk -v j="$1" '$1 == j { print $2; exit }' ci/jobs.txt 2>/dev/null)
  [ -n "$wf" ] || return
  runs=$(gh run list --workflow "$wf" -L 200 --json databaseId,headSha,status,conclusion,event \
    -q '.[] | select(.status == "completed") | [.headSha, (.databaseId | tostring), .conclusion, .event] | join(" ")' 2>/dev/null)
  case $wf in
    agents.yml) ids=$(awk -v s="$(git rev-parse HEAD)" '$1 == s && $3 == "success" && $4 == "push" { print $2 }' <<< "$runs") ;;
    release.yml) ids=$(awk '$3 == "success" { print $2; exit }' <<< "$runs") ;;
    *) ids=$(for j in $(ci_covering); do awk -v s="$j" '$1 == s { print $2 }' <<< "$runs"; done) ;;
  esac
  for id in $ids; do
    jobs=$(gh run view "$id" --json jobs -q '.jobs[] | .name + " " + .conclusion' 2>/dev/null)
    ok=1
    for j in "$@"; do
      grep -qx "$j success" <<< "$jobs" || { ok=0; break; }
    done
    [ "$ok" -eq 1 ] && { echo "$id"; return; }
  done
}

ci_artifact() {
  local d=build/ci/$1/$2
  [ -n "$1" ] || { echo build/ci/none; return; }
  [ -d "$d" ] || gh run download "$1" -n "$2" -D "$d" >/dev/null 2>&1 || rm -rf "$d"
  echo "$d"
}

ci_goal_job() {
  awk -v g="$1" '$2 == g { print $1; exit }' ci/goals.txt 2>/dev/null
}

ci_goal_result() {
  local goal=$1 job=$2 id
  id=$(ci_job_run "$job")
  if [ -z "$id" ]; then
    fail "$goal runs in CI job $job, and no successful run of it covers HEAD (gh workflow run ci.yml, or --local)"
    return
  fi
  want_eq "$goal in CI job $job, run $id" "$goal pass" "$(grep -E "^$goal (pass|fail)$" "$(ci_artifact "$id" "goals-$job")/$job.txt" 2>/dev/null)"
}

need_artifacts() {
  [ -n "${OZEN_ARTIFACTS:-}" ] && return
  [ "$skip_missing" -eq 0 ] || { missing "the artifacts of a CI run"; return 1; }
  fail "OZEN_ARTIFACTS is unset: $1 runs in the $2 job of ci.yml, on the artifacts of its run"
  return 1
}

goal_G_PLAT_IOS() {
  need unzip || return
  local a
  need_artifacts G-PLAT-IOS platforms || return
  a=$OZEN_ARTIFACTS
  want_ge1 "linux digest" "$(grep -c . "$a/digest-linux/digest.txt" 2>/dev/null)"
  want_eq "ios digest" "$(cat "$a/digest-linux/digest.txt" 2>/dev/null)" "$(cat "$a/digest-ios/digest.txt" 2>/dev/null)"
  want_eq "xcframework slices" 3 "$(unzip -l "$a/xcframework/Ozen.xcframework.zip" 2>/dev/null | grep -oE '(ios-arm64-simulator|ios-arm64|macos-arm64_x86_64)/' | sort -u | wc -l)"
  want_re "swift macos" '^swift: [1-9][0-9]* inputs, 0 mismatches$' "$(cat "$a/swift-macos/result.txt" 2>/dev/null)"
}

goal_G_PLAT_ANDROID() {
  local a
  need_artifacts G-PLAT-ANDROID platforms || return
  a=$OZEN_ARTIFACTS
  want_ge1 "linux digest" "$(grep -c . "$a/digest-linux/digest.txt" 2>/dev/null)"
  want_eq "android digest" "$(cat "$a/digest-linux/digest.txt" 2>/dev/null)" "$(cat "$a/digest-android/digest.txt" 2>/dev/null)"
  want_eq "android ABIs" "arm64-v8a armeabi-v7a x86 x86_64 " \
    "$(find "$a/android-libs" -name libozen.so 2>/dev/null | sed 's#.*/android-libs/##; s#/libozen.so##' | sort | tr '\n' ' ')"
}

goal_G_REPO_TOOLS_CI() {
  need gh || return
  local a ran j
  need_artifacts G-REPO-TOOLS-CI tools || return
  a=$OZEN_ARTIFACTS
  ran=$(gh run view "${GITHUB_RUN_ID:-}" --json jobs -q '.jobs[] | select(.status == "completed" and .conclusion != "skipped") | .name' 2>/dev/null |
    grep -xFf <(awk '$2 == "ci.yml" && $1 != "tools" { print $1 }' ci/jobs.txt))
  want_ge1 "jobs of ci.yml that ran" "$(grep -c . <<< "$ran")"
  want_eq "jobs that ran without tools-*" "" "$(for j in $ran; do [ -s "$a/tools-$j/tools.txt" ] || printf '%s ' "$j"; done)"
  want_last "ci-tools" '^ci-tools: [1-9][0-9]* jobs, 0 mismatched$' '^mismatch: ' -- \
    python3 -B scripts/check-ci-tools.py toolchain.txt "$a"/tools-*/tools.txt
}

goal_G_SAMPLE_CHECK() {
  need_py yaml || return
  want_last "samples" '^samples: [1-9][0-9]* samples, [0-9]+ expectations, 0 failed$' '^FAIL |Error' -- \
    python3 -B tests/samples/check.py --ozen build/core-gcc-release/ozen --save build/results/json/samples samples
}

tap_run() {
  local out
  out=$(node --test --test-reporter=tap "$@" 2>&1)
  printf '%s\n' "$out"
  printf 'tap: fail %s, skipped %s, todo %s, tests %s\n' "$(sed -n 's/^# fail //p' <<< "$out")" \
    "$(sed -n 's/^# skipped //p' <<< "$out")" "$(sed -n 's/^# todo //p' <<< "$out")" "$(sed -n 's/^# tests //p' <<< "$out")"
}

goal_G_REND_TESTS() {
  need node || return
  local counts calls
  counts=$(python3 -B - renderers/test/*.test.mjs <<'PY'
import re, sys

CALL = re.compile(r"(?:^|[^.\w])test\(", re.M)


def elements(text):
    depth, n, last, quote, i = 0, 0, "", "", 0
    while i < len(text):
        ch = text[i]
        if quote:
            if ch == "\\":
                i += 1
            elif ch == quote:
                quote = ""
        elif ch in "'\"`":
            quote = ch
        elif ch == "/" and last in ":,([":
            quote = "/"
        elif ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth -= 1
            if depth == 0:
                return n + (last not in ",[")
        elif ch == "," and depth == 1:
            n += 1
        if not ch.isspace():
            last = ch if not quote or ch == quote else last
        i += 1
    return None


def size(expr, src):
    if expr.startswith("["):
        return elements(expr)
    m = re.search(r"^const " + re.escape(expr) + r" = (\[.*?^\]);", src, re.M | re.S)
    return elements(m.group(1)) if m and re.fullmatch(r"\w+", expr) else None


calls = unknown = 0
for path in sys.argv[1:]:
    src = open(path, encoding="utf-8").read()
    lines = src.split("\n")
    i = 0
    while i < len(lines):
        m = re.fullmatch(r"for \(const .+ of (.+)\) \{", lines[i])
        if m:
            j = i + 1
            while j < len(lines) and lines[j] != "}":
                j += 1
            k = len(CALL.findall("\n".join(lines[i + 1:j])))
            n = size(m.group(1), src)
            if k and n is None:
                unknown += 1
            calls += k * (n or 0)
            i = j + 1
            continue
        calls += len(CALL.findall(lines[i]))
        i += 1
print(calls, unknown)
PY
)
  calls=${counts% *}
  want_ge1 "test( calls" "$calls"
  want_eq "top-level loops of unknown size" 0 "${counts#* }"
  mkdir -p build && definitions
  want_last "renderer tests" '^tap: fail 0, skipped 0, todo 0, tests [1-9][0-9]*$' '^[[:space:]]*not ok ' -- \
    tap_run 'renderers/test/*.test.mjs'
  want_eq "renderer test count" "$calls" "$(last_num "$last_line" 4)"
}

goal_G_REND_OUTPUTS() {
  need node || return
  need_py yaml || return
  local d=build/rend-outputs
  rm -rf "$d"
  mkdir -p "$d"
  scripts/run-golden.sh $OZ tests/golden --json "$d/json" >/dev/null 2>&1
  python3 -B tests/samples/check.py --ozen $OZ --save "$d/json/samples" samples >/dev/null 2>&1
  want_last "render-phrases" '^render-phrases: [1-9][0-9]* samples × 2 languages, 0 fallbacks, 0 fluent errors, 0 unresolved, 0 identifiers$' \
    '^(fallback|identifier): |Error' -- node renderers/tools/render-all.mjs --langs ja,en --out "$d/html" "$d/json"
  want_last "html" '^html: [1-9][0-9]* files, 0 not well-formed; gantt: [0-9]+ charts, 0 overlaps, 0 out of bounds; form: [0-9]+ inputs, 0 without label, 0 quantity without unit$' \
    '^(not well-formed|gantt): ' -- python3 -B tools/htmlcheck/htmlcheck.py "$d/html"
  want_last "selfcontained" '^selfcontained: [1-9][0-9]* files, 0 external references$' '^external: ' -- \
    python3 -B tools/htmlcheck/selfcontained.py "$d/html"
}

goal_G_REND_BROWSER_SAFE() {
  need node google-chrome || return
  want_grep0 "node-only references" -nE "from ['\"](node:[^'\"]*|fs|path|process|child_process|os)(/[^'\"]*)?['\"]|import\\(['\"](node:|fs|path|os)|require\\(|\\bprocess\\." -- renderers/lib
  want_last "browser" '^browser: [1-9][0-9]* inputs, 0 mismatches$' '^mismatch: | not found$' -- renderers/tools/browser-test.sh
}

goal_G_REND_VENDOR() {
  want_ok "fluent license" test -f renderers/vendor/fluent-bundle/LICENSE
  want_last "vendor" '^vendor: [1-9][0-9]* files, 0 mismatched$' '^mismatch: ' -- \
    python3 -B tools/vendorcheck.py renderers/vendor/README.md schemas/vendor/README.md
}

goal_G_SAMPLE_STD_ONLY() {
  want_grep0 "declarations in samples" -nE '^[[:space:]]*(local[[:space:]]+)?(ingredient|action|unit|kind|vessel|dirt|trait)[[:space:]]' -- samples
}

goal_G_BUNDLE_STABLE() {
  want_ok "bundle twice identical" sh -c 'build/core-gcc-release/ozen bundle samples/menuD --output build/b1.ozen && build/core-gcc-release/ozen bundle samples/menuD --output build/b2.ozen && cmp build/b1.ozen build/b2.ozen'
  want_last "order-by-name golden" '^golden: 1 passed, 0 failed, 0 timed out$' '^(FAIL|TIMEOUT) |^[<>] ' -- \
    scripts/run-golden.sh build/core-gcc-release/ozen tests/golden --only bundle/order-by-name
}

LINT_BASE_MS=4945
goal_G_GF_DECISIONS() {
  local GF=plans/ozen-gate-feedback.md b
  b=$(awk -v p=$GF '$1 == "#" && $2 == "range-start" && $3 == p { print $4 }' scripts/plan-goals.txt 2>/dev/null)
  { [ -n "$b" ] && git merge-base --is-ancestor "$b" HEAD 2>/dev/null; } || { fail "no range start"; return; }
  want_eq "decided" 22 "$(grep -c '^### D[0-9]*\. .*\[decided\]' $GF)"
  want_eq "open" 0 "$(grep -c '^### D[0-9]*\. .*\[open\]' $GF)"
  want_eq "decision lines" 22 "$(grep -c '^- \*\*Decision:\*\*' $GF)"
}
goal_G_GF_COVERAGE() {
  local GF=plans/ozen-gate-feedback.md b
  b=$(awk -v p=$GF '$1 == "#" && $2 == "range-start" && $3 == p { print $4 }' scripts/plan-goals.txt 2>/dev/null)
  { [ -n "$b" ] && git merge-base --is-ancestor "$b" HEAD 2>/dev/null; } || { fail "no range start"; return; }
  want_ge1 "S items" "$(sed -n '/^## 4\./,/^## 5\./p' $GF | grep -oE '\*\*S[0-9]+\*\*' | sort -u | wc -l)"
  want_eq "S items and coverage rows differ" "" \
    "$(diff <(sed -n '/^## 4\./,/^## 5\./p' $GF | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
            <(sed -n '/^### 5\.3/,/^## 6\./p' $GF | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u))"
  want_ge1 "hand-over items" "$(sed -n '/^## 8\./,/^## 9\./p' $GF | grep -c '^- ')"
  want_eq "hand-over items without a reason" 0 \
    "$(sed -n '/^## 8\./,/^## 9\./p' $GF | grep '^- ' | grep -vc 'Reason a command cannot decide:')"
}
goal_G_GF_SELFTESTS() {
  local GF=plans/ozen-gate-feedback.md b t
  b=$(awk -v p=$GF '$1 == "#" && $2 == "range-start" && $3 == p { print $4 }' scripts/plan-goals.txt 2>/dev/null)
  { [ -n "$b" ] && git merge-base --is-ancestor "$b" HEAD 2>/dev/null; } || { fail "no range start"; return; }
  for t in test-check-libc-calls test-check-pure test-goals test-check-gates test-pre-commit test-pre-push \
           test-check-selftests test-build-configs test-run-unit test-run-cli-tests test-check-ci-green test-check-needs; do
    want_re "$t" '^[a-z-]+: [1-9][0-9]* cases, 0 failed$' "$(bash scripts/$t.sh 2>/dev/null | tail -n 1)"
  done
}
goal_G_GF_TEST_FIRST() {
  local GF=plans/ozen-gate-feedback.md b out line
  b=$(awk -v p=$GF '$1 == "#" && $2 == "range-start" && $3 == p { print $4 }' scripts/plan-goals.txt 2>/dev/null)
  { [ -n "$b" ] && git merge-base --is-ancestor "$b" HEAD 2>/dev/null; } || { fail "no range start"; return; }
  out=$(
    pairs="scripts/test-check-libc-calls.sh:scripts/check-libc-calls.py scripts/test-check-pure.sh:scripts/check-pure.sh
           scripts/test-goals.sh:scripts/goals.sh scripts/test-check-gates.sh:scripts/check-gates.py
           scripts/test-pre-commit.sh:.githooks/pre-commit scripts/test-pre-push.sh:.githooks/pre-push
           scripts/test-check-selftests.sh:scripts/check-selftests.sh scripts/test-build-configs.sh:scripts/build-configs.sh
           scripts/test-run-unit.sh:scripts/run-unit.sh scripts/test-run-cli-tests.sh:scripts/run-cli-tests.sh
           scripts/test-check-ci-green.sh:scripts/check-ci-green.sh scripts/test-check-needs.sh:scripts/check-needs.py"
    body() { git show "${1}:scripts/goals.sh" 2>/dev/null | awk '/^goal_G_GF_/ {s=1} !s && !/^LINT_BASE_MS=/ {print} s && /^}/ {s=0}'; }
    bad=0 commits=0; declare -A changed last
    for pair in $pairs; do last[${pair##*:}]=$b; done
    for c in $(git rev-list --reverse "$b"..HEAD); do
      commits=$((commits + 1)); s=$(git log -1 --format=%s "$c")
      if [[ $s == "Plan goals:"* ]]; then
        diff -qB <(body "$c^") <(body "$c") >/dev/null || { echo "plan goals commit $c changes more of goals.sh"; bad=1; }
        extra=$(git diff --name-only "$c^" "$c" -- . ':!scripts/goals.sh' ':!scripts/plan-goals.txt' ':!.rulesync' ':!plans' \
                ':!CLAUDE.md' ':!AGENTS.md' ':!.cursor' ':!.github/copilot-instructions.md')
        [ -z "$extra" ] || { echo "plan goals commit $c changes other files"; bad=1; }
        continue
      fi
      site=0
      if [[ $s == "Show the failed items of "* ]]; then
        [ "$(git diff --name-only "$c^" "$c" -- . ':!plans')" = scripts/goals.sh ] || { echo "$c changes more than goals.sh"; bad=1; }
        site=1
      fi
      for pair in $pairs; do
        t=${pair%%:*} k=${pair##*:}
        git diff --quiet "$c^" "$c" -- "$k" && continue
        prev=${last[$k]}; last[$k]=$c; changed[$k]=1
        [ $site = 1 ] && [ "$k" = scripts/goals.sh ] && continue
        [ -n "$(git log --format=%H "$prev..$c^" -- "$t")" ] || { echo "$c changes $k with no self-test change before"; bad=1; continue; }
        w=$(mktemp -d); git worktree add -q --detach "$w" "$c^" 2>/dev/null || { echo "cannot check out the parent of $c"; bad=1; continue; }
        o=$(cd "$w" && bash "$t" 2>/dev/null | tail -n 1)
        [[ $o =~ ^([A-Za-z0-9-]+:\ )?[0-9]+\ cases,\ [1-9][0-9]*\ failed$ ]] || { echo "$t at the parent of $c: '$o'"; bad=1; }
        git worktree remove --force "$w"
      done
    done
    for pair in $pairs; do k=${pair##*:}; [ -n "${changed[$k]:-}" ] || { echo "never changed: $k"; bad=1; }; done
    echo "test-first: $commits commits, ${#changed[@]} checkers, $bad"
  )
  while IFS= read -r line; do [ -n "$line" ] && fail "$line"; done < <(sed '$d' <<< "$out")
  want_re "test-first" '^test-first: [1-9][0-9]* commits, 12 checkers, 0$' "$(tail -n 1 <<< "$out")"
}
goal_G_GF_UNCHANGED() {
  local GF=plans/ozen-gate-feedback.md b
  b=$(awk -v p=$GF '$1 == "#" && $2 == "range-start" && $3 == p { print $4 }' scripts/plan-goals.txt 2>/dev/null)
  { [ -n "$b" ] && git merge-base --is-ancestor "$b" HEAD 2>/dev/null; } || { fail "no range start"; return; }
  want_eq "product files changed" "core/src/parse.c core/src/plan.c " \
    "$(git diff --name-only "$b" HEAD -- core cli stdlib estimates phrases schemas renderers/lib bindings tests samples | tr '\n' ' ')"
  want_eq "changed lines of the two calls and the include of text.h" 5 "$(git diff -U0 "$b" HEAD -- core/src/parse.c core/src/plan.c | grep -cE '^[-+][^-+]')"
}
goal_G_GF_SAME() {
  local GF=plans/ozen-gate-feedback.md b w
  b=$(awk -v p=$GF '$1 == "#" && $2 == "range-start" && $3 == p { print $4 }' scripts/plan-goals.txt 2>/dev/null)
  { [ -n "$b" ] && git merge-base --is-ancestor "$b" HEAD 2>/dev/null; } || { fail "no range start"; return; }
  w=$(mktemp -d)
  if scripts/build-plain.sh "$b" "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null; then
    want_re "compare" '^compare: [1-9][0-9]* contexts, [1-9][0-9]* runs, 0 differ, 0 allowed, 0 stale$' \
      "$(python3 -B scripts/compare-outputs.py "$w/base/ozen" "$w/new/ozen" tests/golden samples 2>&1 | tail -n 1)"
  else
    fail "build-plain failed"
  fi
  rm -rf "$w"
}
goal_G_GF_LINT_TIME() {
  local GF=plans/ozen-gate-feedback.md b i s t bad=0 times=()
  b=$(awk -v p=$GF '$1 == "#" && $2 == "range-start" && $3 == p { print $4 }' scripts/plan-goals.txt 2>/dev/null)
  { [ -n "$b" ] && git merge-base --is-ancestor "$b" HEAD 2>/dev/null; } || { fail "no range start"; return; }
  git diff --cached --quiet || { fail "index not clean"; return; }
  for i in 1 2 3; do
    s=$(date +%s%N); scripts/goals.sh --lint >/dev/null || bad=1
    times+=($(( ($(date +%s%N) - s) / 1000000 )))
  done
  t=$(printf '%s\n' "${times[@]}" | sort -n | sed -n 2p)
  want_eq "lint passed in each run" 0 "$bad"
  want_eq "median $t ms <= $((LINT_BASE_MS + 2000)) ms (${times[*]})" 1 "$([ "$t" -le $((LINT_BASE_MS + 2000)) ] && echo 1)"
  want_eq "lint goals skipped for a missing tool" 0 "$(scripts/goals.sh --lint 2>&1 | grep -c 'skipped (need')"
}
goal_G_GF_DETAILS() {
  local GF=plans/ozen-gate-feedback.md b out
  b=$(awk -v p=$GF '$1 == "#" && $2 == "range-start" && $3 == p { print $4 }' scripts/plan-goals.txt 2>/dev/null)
  { [ -n "$b" ] && git merge-base --is-ancestor "$b" HEAD 2>/dev/null; } || { fail "no range start"; return; }
  want_eq "detail cases" 6 "$(grep -oE '\bdetails-(unit|pure|selftests|cli|rend|oom)\b' scripts/test-goals.sh | sort -u | wc -l)"
  out=$(bash scripts/test-goals.sh 2>&1)
  want_eq "failed detail cases" 0 "$(grep -cE '^FAIL details-' <<< "$out")"
  want_re "test-goals" '^test-goals: [1-9][0-9]* cases, 0 failed$' "$(grep '^test-goals: ' <<< "$out" | tail -n 1)"
}
goal_G_GF_PICKS() {
  local GF=plans/ozen-gate-feedback.md b n r
  b=$(awk -v p=$GF '$1 == "#" && $2 == "range-start" && $3 == p { print $4 }' scripts/plan-goals.txt 2>/dev/null)
  { [ -n "$b" ] && git merge-base --is-ancestor "$b" HEAD 2>/dev/null; } || { fail "no range start"; return; }
  n=$(grep -cE '^\s+want_last "' scripts/goals.sh); r=$(grep '^- Pick check: ' $GF | sed 's/: `.*//' | sort -u | wc -l)
  want_ge1 "want_last sites" "$n"
  want_eq "pick checks >= sites ($r of $n)" 1 "$([ "${r:-0}" -ge "${n:-1}" ] && echo 1)"
}
goal_G_GF_LOCAL() {
  local GF=plans/ozen-gate-feedback.md b s t out line n p
  b=$(awk -v p=$GF '$1 == "#" && $2 == "range-start" && $3 == p { print $4 }' scripts/plan-goals.txt 2>/dev/null)
  { [ -n "$b" ] && git merge-base --is-ancestor "$b" HEAD 2>/dev/null; } || { fail "no range start"; return; }
  s=$(date +%s); out=$(scripts/goals.sh --push-local 2>&1); t=$(( $(date +%s) - s ))
  line=$(grep '^push-local:' <<< "$out")
  want_re "push-local" '^push-local: [1-9][0-9]* goals, [0-9]+ passed, 0 failed, [0-9]+ not run$' "$line"
  n=$(last_num "$line" 1); p=$(last_num "$line" 2)
  want_eq "goals run >= 43 (${n:-none})" 1 "$([ "${n:-0}" -ge 43 ] && echo 1)"
  want_eq "goals passed = goals run" "${n:-none}" "${p:-none}"
  want_eq "time $t s <= 900 s" 1 "$([ "$t" -le 900 ] && echo 1)"
  grep -E '^(goal .*: FAIL|not run: )' <<< "$out" | head -n 40 | sed 's/^/      | /'
}
goal_G_GF_RULES() {
  local GF=plans/ozen-gate-feedback.md b f SK=$HOME/Documents/Personal/dotfiles/claude/skills/verifiable-plan/SKILL.md
  local TP=$HOME/Documents/Personal/dotfiles/claude/skills/verifiable-plan/template.md
  b=$(awk -v p=$GF '$1 == "#" && $2 == "range-start" && $3 == p { print $4 }' scripts/plan-goals.txt 2>/dev/null)
  { [ -n "$b" ] && git merge-base --is-ancestor "$b" HEAD 2>/dev/null; } || { fail "no range start"; return; }
  for f in .rulesync/rules/overview.md CLAUDE.md; do
    want_eq "range rule in $f" 1 "$(grep -c 'starts at the commit recorded in its §9' $f)"
  done
  for f in .rulesync/rules/overview.md CLAUDE.md; do
    want_eq "gate rule in $f" 1 "$(grep -c 'runs `scripts/goals.sh --push-local`, pushes, and reads the CI runs' $f)"
  done
  want_ge1 "skill: phase gates push and read CI" \
    "$(grep -cE 'フェーズゲート.*(push|プッシュ).*CI|フェーズゲート.*CI.*(push|プッシュ)' "$SK" 2>/dev/null)"
  want_ge1 "template: phase gates push and read CI" \
    "$(grep -cE 'フェーズゲート.*(push|プッシュ).*CI|フェーズゲート.*CI.*(push|プッシュ)' "$TP" 2>/dev/null)"
  want_eq "skill and template: no 'push はしない'" 0 "$(cat "$SK" "$TP" 2>/dev/null | grep -c 'push はしない')"
  if grep -q '^- Skill commit: yes' $GF; then
    want_eq "skill committed" "" "$(git -C "$HOME/Documents/Personal/dotfiles" status --porcelain -- \
      claude/skills/verifiable-plan/SKILL.md claude/skills/verifiable-plan/template.md 2>&1)"
  fi
}
goal_G_GF_DOCS() {
  local GF=plans/ozen-gate-feedback.md b w
  b=$(awk -v p=$GF '$1 == "#" && $2 == "range-start" && $3 == p { print $4 }' scripts/plan-goals.txt 2>/dev/null)
  { [ -n "$b" ] && git merge-base --is-ancestor "$b" HEAD 2>/dev/null; } || { fail "no range start"; return; }
  for w in want_last 'has TOOL' scripts/core-libc-allowed.txt scripts/cli-case-tools.txt --push-local \
           scripts/check-ci-green.sh 'CI-Fix:' '# tier 2' '# range-start' '!TOOL'; do
    want_ge1 "CONTRIBUTING.md names $w" "$(grep -cF -- "$w" CONTRIBUTING.md)"
  done
}
goal_G_GF_CI() {
  need gh || return
  local GF=plans/ozen-gate-feedback.md b gates g sha wf h id since n s c out
  b=$(awk -v p=$GF '$1 == "#" && $2 == "range-start" && $3 == p { print $4 }' scripts/plan-goals.txt 2>/dev/null)
  { [ -n "$b" ] && git merge-base --is-ancestor "$b" HEAD 2>/dev/null; } || { fail "no range start"; return; }
  gates=$(sed -n 's/^- \(P[0-9]-[0-9]\) gate: pushed `[0-9a-f]\{40\}`.*/\1/p' $GF)
  [ -n "$gates" ] || { fail "no gate record"; return; }
  for g in $gates; do
    sha=$(sed -n "s/^- $g gate: pushed \`\\([0-9a-f]\\{40\\}\\)\`.*/\\1/p" $GF)
    for wf in ci.yml agents.yml; do
      s=$sha; c=$(gh run list --workflow $wf --event push --commit "$s" -L 1 --json conclusion --jq '.[0].conclusion // "none"' 2>&1)
      while [ "$c" = none ] && [ -z "$(git diff --name-only "$s^" "$s" -- . ':!plans')" ]; do
        s=$(git rev-parse "$s^"); c=$(gh run list --workflow $wf --event push --commit "$s" -L 1 --json conclusion --jq '.[0].conclusion // "none"' 2>&1)
      done
      want_eq "$g: $wf push run of ${s:0:12}" success "$c"
    done
  done
  if grep -q '^- P3-5 gate: pushed' $GF; then
    for h in 'hand run' 'second hand run' 'failing run linux' 'failing run checks-build'; do
      want_eq "P3-5 record: $h" 1 "$(grep -c "^- P3-5 $h: \`[0-9]*\`" $GF)"
    done
    id=$(sed -n 's/^- P3-5 hand run: `\([0-9]*\)`.*/\1/p' $GF); h=$(sed -n 's/^- P3-5 second hand run: `\([0-9]*\)`.*/\1/p' $GF)
    want_eq "P3-5 second hand run started while the first ran" 1 "$(python3 -c '
import json, subprocess, sys
t = lambda i, k: json.loads(subprocess.run(["gh", "run", "view", i, "--json", k], capture_output=True, text=True).stdout or "{}").get(k, "")
print(1 if t(sys.argv[2], "createdAt") and t(sys.argv[2], "createdAt") < t(sys.argv[1], "updatedAt") else 0)
' "$id" "$h" 2>&1)"
  fi
  for h in hand 'second hand'; do
    id=$(sed -n "s/^- P3-5 $h run: \`\\([0-9]*\\)\`.*/\\1/p" $GF)
    [ -n "$id" ] && want_eq "P3-5 $h run $id" "success 0" \
      "$(gh run view "$id" --json conclusion,jobs --jq '.conclusion + " " + ([.jobs[] | select(.conclusion != "success")] | length | tostring)' 2>&1)"
  done
  id=$(sed -n 's/^- P3-5 failing run linux: `\([0-9]*\)`.*/\1/p' $GF)
  if [ -n "$id" ]; then
    want_eq "failing run linux $id: platforms" failure \
      "$(gh run view "$id" --json jobs --jq '.jobs[] | select(.name == "platforms") | .conclusion' 2>&1)"
    out=$(gh run view "$id" --log 2>/dev/null | awk -F '\t' '$1 == "platforms"')
    want_ge1 "failing run linux $id: platforms names linux" "$(grep -c 'needs: linux: failure' <<< "$out")"
    want_ge1 "failing run linux $id: platforms judges G-PLAT-IOS" "$(grep -c 'goal G-PLAT-IOS: ' <<< "$out")"
    want_ge1 "failing run linux $id: platforms judges G-PLAT-ANDROID" "$(grep -c 'goal G-PLAT-ANDROID: ' <<< "$out")"
  fi
  id=$(sed -n 's/^- P3-5 failing run checks-build: `\([0-9]*\)`.*/\1/p' $GF)
  if [ -n "$id" ]; then
    n=$(awk '$1 == "checks"' ci/goals.txt | wc -l)
    want_eq "failing run checks-build $id: result lines >= $n goals of checks" 1 \
      "$([ "$(gh run view "$id" --log 2>/dev/null | awk -F '\t' '$1 == "checks"' | grep -cE 'goal G-[A-Z0-9-]+: (pass|FAIL)')" -ge "$n" ] && echo 1)"
  fi
  since=$(git log -1 --format=%cI "$b")
  want_eq "hand and scheduled runs cancelled since the range start" 0 \
    "$(gh run list --workflow ci.yml -L 100 --json event,conclusion,createdAt \
       --jq "[.[] | select(.event != \"push\" and .conclusion == \"cancelled\" and .createdAt >= \"$since\")] | length" 2>&1)"
}
goal_G_GF_FAST() {
  local GF=plans/ozen-gate-feedback.md b line t s ms
  b=$(awk -v p=$GF '$1 == "#" && $2 == "range-start" && $3 == p { print $4 }' scripts/plan-goals.txt 2>/dev/null)
  { [ -n "$b" ] && git merge-base --is-ancestor "$b" HEAD 2>/dev/null; } || { fail "no range start"; return; }
  want_ge1 "fast lines" "$(awk '$1 !~ /^#/ && / fast( |$)/' scripts/selftests.txt | wc -l)"
  while IFS= read -r line; do
    t=$(awk '{ for (i = 2; i <= NF; i++) if ($i !~ /^[@!]/ && $i != "fast") printf "%s ", $i }' <<< "$line")
    s=$(date +%s%N); bash -c "$t" >/dev/null 2>&1; ms=$(( ($(date +%s%N) - s) / 1000000 ))
    want_eq "fast: $t($ms ms) <= 5000 ms" 1 "$([ "$ms" -le 5000 ] && echo 1)"
  done < <(awk '$1 !~ /^#/ && / fast( |$)/' scripts/selftests.txt)
}

goal_G_GF_ALL() {
  local GF=plans/ozen-gate-feedback.md b
  b=$(awk -v p=$GF '$1 == "#" && $2 == "range-start" && $3 == p { print $4 }' scripts/plan-goals.txt 2>/dev/null)
  { [ -n "$b" ] && git merge-base --is-ancestor "$b" HEAD 2>/dev/null; } || { fail "no range start"; return; }
  want_ok "lint" scripts/goals.sh --lint
  want_ok "standing goals of 5.1 here" scripts/goals.sh --local G-REPO-SETUP G-REPO-GATES-NONEMPTY G-REPO-GATES-NEED \
    G-REPO-NO-PLAN-DEPS G-REPO-SELFTEST-COVERAGE G-CORE-LIBC-CALLS G-CORE-UNIT-LIST G-REPO-SELFTESTS
  want_eq "gate records" 4 "$(grep -cE '^- P(1-6|2-4|3-5|4-3) gate: pushed `[0-9a-f]{40}`' $GF)"
}


not_yet() { fail "$1: script added in $2"; }

rd_sec() { awk -v h="## $1" '/^```/{f=!f} !f&&$0==h{s=1;next} s&&!f&&/^## /{exit} s' README.md; }
rd_blk() { awk -v r="$1" '$0==r{s=1;next} s&&/^```text$/{t=1;next} t&&/^```$/{exit} t'; }
rd_example() { awk '/^```ozen$/{f=1;next} f&&/^```$/{f=0} f' README.md; }

all_ids() {
  declare -F | sed -nE 's/^declare -f goal_(G_.*)$/\1/p' | tr '_' '-'
}

if [ "$list_only" -eq 1 ]; then
  all_ids
  exit 0
fi

push_local_run() {
  local w t logs c cc g name st line n=0 p=0 f=0 notrun=() goals=() pids=() names=() i
  mapfile -t goals < <(awk 'NR == FNR { if ($3 == "push") push[$1] = 1; next } $1 in push { print $2 }' ci/jobs.txt ci/goals.txt 2>/dev/null |
    awk '!seen[$0]++')
  if [ ${#goals[@]} -eq 0 ]; then echo "push-local: no push-class goal in ci/goals.txt"; return 1; fi
  w=$(mktemp -d)
  t=$w/tree
  logs=$w/logs
  mkdir -p "$logs"
  git worktree add -q --detach "$t" HEAD || { echo "push-local: cannot add a worktree of HEAD"; rm -rf "$w"; return 1; }
  trap "git worktree remove --force '$t' >/dev/null 2>&1; rm -rf '$w'" EXIT
  report() {
    name=$1 st=$2
    case "$st" in
      pass) n=$((n + 1)); p=$((p + 1)); echo "pass $name" ;;
      skip:*) notrun+=("not run: $name (need ${st#skip:})") ;;
      *) n=$((n + 1)); f=$((f + 1)); echo "FAIL $name"; grep -E '^(FAIL|      \| |need: |failed: |skip: )' "$3" | head -n 40 ;;
    esac
  }
  for c in $CCFGS; do
    cc=gcc
    case "$c" in *clang*) cc=clang ;; esac
    if ! has "$cc"; then notrun+=("not run: build $c (need $cc)"); continue; fi
    if (cd "$t" && scripts/build-configs.sh "$t" "$c") > "$logs/build-$c.log" 2>&1; then
      echo "built $c"
    else
      n=$((n + 1)); f=$((f + 1)); echo "FAIL build $c"; tail -n 20 "$logs/build-$c.log" | sed 's/^/      | /'
    fi
  done
  goal_status() {
    line=$(grep -E "^goal $1: " "$2" | tail -n 1)
    case "$line" in
      "goal $1: pass "*) echo pass ;;
      "goal $1: skipped (need "*) line=${line#*need }; echo "skip:${line%)}" ;;
      *) echo fail ;;
    esac
  }
  run_one() {
    (cd "$t" && OZEN_GOALS_LOCAL=1 scripts/goals.sh --root "$t" --local --skip-missing "$1") > "$logs/$1.log" 2>&1
  }
  if printf '%s\n' "${goals[@]}" | grep -qx G-CORE-BUILD; then
    run_one G-CORE-BUILD
    report G-CORE-BUILD "$(goal_status G-CORE-BUILD "$logs/G-CORE-BUILD.log")" "$logs/G-CORE-BUILD.log"
  fi
  for g in "${goals[@]}"; do
    [ "$g" = G-CORE-BUILD ] && continue
    run_one "$g" &
    pids+=($!); names+=("$g")
    if [ ${#pids[@]} -ge "$push_jobs" ]; then wait "${pids[0]}"; pids=("${pids[@]:1}"); fi
  done
  for i in "${pids[@]}"; do wait "$i"; done
  for g in "${names[@]}"; do
    report "$g" "$(goal_status "$g" "$logs/$g.log")" "$logs/$g.log"
  done
  for c in gate wasm; do
    if (cd "$t" && OZEN_GOALS_LOCAL=1 scripts/check-selftests.sh --job "$c") > "$logs/selftests-$c.log" 2>&1; then st=pass; else st=fail; fi
    report "self-tests of $c" "$st" "$logs/selftests-$c.log"
    while read -r _ checker need; do
      notrun+=("not run: self-test $checker of $c $need")
    done < <(grep -E '^skip: ' "$logs/selftests-$c.log")
  done
  if (cd "$t" && OZEN_PUSH_RANGE=origin/main..HEAD scripts/goals.sh --root "$t" --lint) > "$logs/lint.log" 2>&1; then st=pass; else st=fail; fi
  report lint "$st" "$logs/lint.log"
  while read -r line; do
    g=${line#goal }; g=${g%%:*}
    notrun+=("not run: $g in the lint ${line#*skipped }")
  done < <(grep -E '^goal G-[A-Z0-9-]+: skipped \(need ' "$logs/lint.log")
  echo "push-local: $n goals, $p passed, $f failed, ${#notrun[@]} not run"
  [ ${#notrun[@]} -eq 0 ] || printf '%s\n' "${notrun[@]}"
  [ "$f" -eq 0 ] && [ "$n" -ge 1 ]
}
if [ "$push_local" -eq 1 ]; then
  push_local_run
  exit $?
fi
results=""
if [ -n "$job" ]; then
  awk -v j="$job" '$1 == j { f = 1 } END { exit !f }' ci/jobs.txt 2>/dev/null || { echo "unknown CI job: $job" >&2; exit 2; }
  mapfile -t ids < <(awk -v j="$job" '$1 == j { print $2 }' ci/goals.txt)
  local_run=1
  results=out/goals/$job.txt
  rm -rf "out/goals/$job"
  mkdir -p "out/goals/$job"
  : > "$results"
fi
declare -A tier2=()
if [ "$lint" -eq 1 ]; then
  mapfile -t ids < <(grep '^G-' scripts/lint.txt)
  while read -r g; do tier2[$g]=1; done < <(awk '/^# tier 2$/ { t = 1 } t && /^G-/' scripts/lint.txt)
  local_run=1
fi
[ ${#ids[@]} -gt 0 ] || usage
[ "$local_run" -eq 1 ] && export OZEN_GOALS_LOCAL=1
if [ -n "$job" ] || [ "$lint" -eq 1 ]; then
  [ -f "$here/base-tools.txt" ] || { echo "need: $here/base-tools.txt missing"; exit 1; }
  missing=0
  for t in $(awk -F '\t' '!/^#/ && NF { print $1 }' "$here/base-tools.txt"); do
    command -v "$t" >/dev/null 2>&1 || { echo "need: base tool $t missing"; missing=1; }
  done
  [ "$missing" -eq 0 ] || exit 1
fi

run_goal() {
  local on=""
  [ "$local_run" -eq 1 ] || [ "${GITHUB_ACTIONS:-}" = true ] || on=$(ci_goal_job "$1")
  if [ -n "$on" ]; then
    ci_goal_result "$1" "$on"
  else
    "$2"
  fi
}

status=0
left=0
for id in "${ids[@]}"; do
  fn="goal_${id//-/_}"
  if ! declare -F "$fn" >/dev/null; then
    echo "unknown goal: $id" >&2
    exit 2
  fi
  checks=0
  fails=0
  skipped=""
  skip_missing=$skip_all
  # CI runs the tier-2 goals in their jobs of ci/goals.txt, with the pinned toolchain.
  if [ -n "${tier2[$id]:-}" ]; then
    if [ "${GITHUB_ACTIONS:-}" = true ]; then left=$((left + 1)); continue; fi
    skip_missing=1
  fi
  if [ "$summary" -eq 1 ]; then
    run_goal "$id" "$fn" >/dev/null 2>&1
  else
    echo "== $id"
    run_goal "$id" "$fn"
  fi
  if [ -n "$skipped" ] && [ "$fails" -eq 0 ]; then
    if [ "$summary" -eq 1 ]; then echo "$id skipped"; else echo "goal $id: skipped (need $skipped)"; fi
    continue
  fi
  ok=0
  [ "$fails" -eq 0 ] && [ "$checks" -gt 0 ] && ok=1
  [ "$ok" -eq 1 ] || status=1
  if [ "$summary" -eq 1 ]; then
    if [ "$ok" -eq 1 ]; then echo "$id pass"; else echo "$id fail"; fi
  elif [ "$ok" -eq 1 ]; then
    echo "goal $id: pass ($checks checks)"
  elif [ "$checks" -eq 0 ]; then
    echo "goal $id: FAIL (no checks)"
  else
    echo "goal $id: FAIL ($fails of $checks checks)"
  fi
  if [ -n "$results" ]; then
    if [ "$ok" -eq 1 ]; then echo "$id pass"; else echo "$id fail"; fi >> "$results"
  fi
done
if [ "$lint" -eq 1 ] && [ "${GITHUB_ACTIONS:-}" = true ] && grep -qx '# tier 2' scripts/lint.txt; then
  echo "tier 2: $left goals, run by ci/goals.txt"
fi
exit $status
