#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

usage() {
  echo "usage: $0 [--root DIR] [--summary] [--local] --list | --lint | --job JOB | GOAL-ID..." >&2
  exit 2
}

root=""
ids=()
list_only=0
summary=0
local_run=${OZEN_GOALS_LOCAL:-0}
job=""
lint=0
while [ $# -gt 0 ]; do
  case "$1" in
    --root) [ $# -ge 2 ] || usage; root="$2"; shift 2 ;;
    --list) list_only=1; shift ;;
    --summary) summary=1; shift ;;
    --local) local_run=1; shift ;;
    --job) [ $# -ge 2 ] || usage; job="$2"; shift 2 ;;
    --lint) lint=1; shift ;;
    -*) usage ;;
    *) ids+=("$1"); shift ;;
  esac
done
here=$(cd "$(dirname "$0")" && pwd)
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

want_ok() {
  local label=$1
  shift
  if "$@" >/dev/null 2>&1; then pass "$label"; else fail "$label: exit $?"; fi
}

last_num() { grep -oE '[0-9]+' <<< "$1" | sed -n "${2}p"; }

need() {
  local t miss=0
  for t in "$@"; do
    command -v "$t" >/dev/null 2>&1 || { fail "need: $t missing"; miss=1; }
  done
  return $miss
}

need_py() {
  local m miss=0
  for m in "$@"; do
    python3 -c "import $m" >/dev/null 2>&1 || { fail "need: $m missing"; miss=1; }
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
  local out n
  out=$(scripts/check-spdx.sh 2>&1 | tail -n 1)
  want_re "spdx" '^spdx: [1-9][0-9]* files checked, 0 missing, 0 wrong$' "$out"
  n=$(scripts/check-spdx.sh --list | wc -l)
  want_eq "spdx --list count" "$(last_num "$out" 1)" "$n"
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
  want_re "lists" '^lists: [1-9][0-9]* goals, 0 findings$' "$(python3 -B scripts/check-gates.py lists 2>&1 | tail -n 1)"
  want_re "workflows" '^workflows: [1-9][0-9]* jobs, 0 findings$' "$(python3 -B scripts/check-gates.py workflows 2>&1 | tail -n 1)"
}

goal_G_REPO_GATES_NONEMPTY() {
  want_re "nonempty" '^nonempty: [1-9][0-9]* goals, 0 findings$' "$(python3 -B scripts/check-gates.py nonempty 2>&1 | tail -n 1)"
}

goal_G_REPO_NO_PLAN_DEPS() {
  want_re "plans" '^plans: [1-9][0-9]* goals, 0 findings$' "$(python3 -B scripts/check-gates.py plans 2>&1 | tail -n 1)"
}

goal_G_REPO_GATES_NEED() {
  want_re "need" '^need: [1-9][0-9]* goals, 0 findings$' "$(python3 -B scripts/check-gates.py need 2>&1 | tail -n 1)"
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
  out=$(python3 -B - $c $f 2>&1 <<'PY'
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
want((d.get("concurrency") or {}).get("group") == "ci-${{ github.ref }}-${{ github.event_name }}", "ci: concurrency group")
want((d.get("permissions") or {}).get("actions") == "read", "ci: actions: read")
jobs = d.get("jobs") or {}
want(any("digest-linux" in s for s in steps(jobs, "linux")), "linux: digest-linux")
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
ran = [i for i, s in enumerate(pub) if "goals.sh --job publish" in s]
want(len(made) == 1 and len(ran) == 1 and made[0] < ran[0], "release: --job publish after the release")
want(any("goals-publish" in s for s in pub[ran[0]:] if ran), "release: goals-publish")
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
  want_re "english" '^english: [1-9][0-9]* files, [0-9]+ allowed, 0 findings$' "$(scripts/check-english.sh 2>&1 | tail -n 1)"
}

goal_G_DOCS_EMPTY_PARENS() {
  want_eq "empty parens" "empty-parens: $(wc -w <<< "$DOCS") sources, 0 found, 0 unlisted exceptions" \
    "$(python3 -B scripts/check-test-names.py --empty-parens --exceptions scripts/empty-parens-exceptions.txt $DOCS 2>/dev/null | tail -n 1)"
}

goal_G_STD_PREHEAT() {
  local out
  out=$(python3 -B scripts/check-std-preheat.py --ozen $OZ 2>/dev/null | tail -n 1)
  want_ge1 "oven kinds" "$(sed -nE 's/^oven kinds: ([0-9]+), with preheatTime: [0-9]+$/\1/p' <<< "$out")"
  want_eq "oven kinds with preheatTime" "$(sed -nE 's/^oven kinds: ([0-9]+), .*/\1/p' <<< "$out")" \
    "$(sed -nE 's/^oven kinds: [0-9]+, with preheatTime: ([0-9]+)$/\1/p' <<< "$out")"
}

goal_G_SAMPLE_UNUSED() {
  local s out ozen=$PWD/$OZ
  out=$(for s in samples/*/; do (cd "$s" && "$ozen" check --format json 2>/dev/null); echo; done)
  want_ge1 "samples" "$(ls -d samples/*/ | wc -l)"
  want_eq "samples checked" "$(ls -d samples/*/ | wc -l)" "$(grep -c '"schemaVersion"' <<< "$out")"
  want_none "unusedValue in samples" "$(grep -c '"schemaVersion"' <<< "$out")" "$(grep -o '"name":"unusedValue"' <<< "$out" | wc -l)"
}

goal_G_CORE_LIMIT_PAIRS() {
  want_re "limit pairs" '^limit-pairs: [1-9][0-9]* pairs, 0 not exact$' \
    "$(python3 -B scripts/check-limit-pairs.py --ozen $OZ tests/golden 2>/dev/null | tail -n 1)"
}

goal_G_CORE_LANG_ITEMS() {
  want_re "lang-items" '^lang-items: [1-9][0-9]* rows, 0 not declared, 0 literals outside the table and the allow list$' \
    "$(python3 -B scripts/check-lang-items.py --table core/src/lang_items.def --std stdlib --std estimates --core core/src --allow scripts/lang-items-allow.txt 2>/dev/null | tail -n 1)"
  want_eq "allow lines without a reason" 0 "$(grep -vcE '^[A-Za-z]+ +# .+' scripts/lang-items-allow.txt 2>/dev/null)"
}

goal_G_CORE_TABLES() {
  want_re "tables" '^tables: 10 tables, [1-9][0-9]* rows, 0 differences$' \
    "$(python3 -B scripts/check-tables.py 2>&1 | tail -n 1)"
}

goal_G_CORE_LAYERS() {
  want_re "layers" '^layers: [1-9][0-9]* files, [1-9][0-9]* edges, 0 findings, [0-9]+ excepted, 0 stale, 0 malformed$' \
    "$(python3 -B scripts/check-layers.py 2>&1 | tail -n 1)"
}

goal_G_CORE_ESTIMATES_SEPARATE() {
  want_re "model words in core/src and cli/src" '^separate: [1-9][0-9]* files, [0-9]+ lines, 0 not excepted, 0 stale, 0 ambiguous, 0 malformed$' \
    "$(python3 -B scripts/check-estimates-separate.py scripts/estimates-separate-exceptions.txt 2>&1 | tail -n 1)"
  want_grep0 "model data in stdlib/" -lE '^\s*(heating \{|hardness:)|enum Hardness|nominalCutSize' -- stdlib
}

goal_G_CORE_CURRENT_SYNTAX() {
  local files out n
  files=$(git ls-files '*.ozen' ':!tests/golden/removed' ':!tests/golden/silent')
  want_ge1 "files outside the tests of removed syntax" "$(grep -c . <<< "$files")"
  want_none "files that give SYN018" "$(grep -c . <<< "$files")" \
    "$(tr '\n' '\0' <<< "$files" | xargs -0 -P 8 -I{} sh -c '"$0" check "$1" 2>&1 | grep -q " SYN018 " && echo "$1"' "$OZ" {} | wc -l)"
  out=$(scripts/check-annotations.sh $OZ 2>&1 | tail -n 1)
  n=$(last_num "$out" 1)
  want_re "annotations" '^annotations: [1-9][0-9]* files, [0-9]+ checked, 0 with NAM022$' "$out"
  want_eq "every file checked" "annotations: $n files, $n checked, 0 with NAM022" "$out"
}

goal_G_REPO_NO_OLD_FORMS() {
  want_grep0 "old forms" -nE ': T[<,)]|-> T\b|uses [^\n]* for |kitchen [A-Za-z]+ *: *Options|(^|[^A-Za-z])Person \{|people: \[' \
    -- '*.ozen' 'README.md' 'cli/README.md' 'reference/*.md' 'docs/concept.md' 'site/index.html' \
    ':!tests/golden/removed' ':!tests/golden/silent' ':!tests/golden/people/diner-type.ozen' \
    ':!tests/golden/people/allergy-undefined-record-fields.ozen'
}

goal_G_REPO_TEST_NAMES() {
  want_re "names" '^names: [1-9][0-9]* declarations, [0-9]+ bindings, 0 one-letter, 0 unlisted exceptions$' \
    "$(python3 -B scripts/check-test-names.py --exceptions scripts/test-names-exceptions.txt \
      tests core/tests/unit bindings/inputs 2>/dev/null | tail -n 1)"
  want_re "empty parens" '^empty-parens: [1-9][0-9]* sources, 0 found, 0 unlisted exceptions$' \
    "$(python3 -B scripts/check-test-names.py --empty-parens --exceptions scripts/empty-parens-exceptions.txt \
      tests core/tests/unit bindings/inputs renderers/test/inputs 2>/dev/null | tail -n 1)"
}

goal_G_REPO_SEPARATION() {
  want_re "separation" '^separation: (staged: [1-9][0-9]* files|[1-9][0-9]* commits), [0-9]+ with expectations, 0 mixed$' \
    "$(scripts/check-commit-separation.sh --rules scripts/separation-rules.txt 2>&1 | tail -n 1)"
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
  want_eq "README.md" "readme: 1 examples, 0 mismatches" \
    "$(scripts/check-readme-example.sh --readme README.md --ozen $OZ 2>&1 | tail -n 1)"
  want_eq "cli/README.md" "readme: 2 examples, 0 mismatches" \
    "$(scripts/check-readme-example.sh --readme cli/README.md --ozen $OZ 2>&1 | tail -n 1)"
  want_eq "renderers/README.md" "readme: 1 examples, 0 mismatches" \
    "$(scripts/check-readme-example.sh --readme renderers/README.md --ozen $OZ 2>&1 | tail -n 1)"
  want_re "reference/language.md" '^readme: [1-9][0-9]* examples, 0 mismatches$' \
    "$(scripts/check-readme-example.sh --readme reference/language.md --ozen $OZ 2>&1 | tail -n 1)"
  want_eq "reference/estimates.md" "readme: 2 examples, 0 mismatches" \
    "$(scripts/check-readme-example.sh --readme reference/estimates.md --ozen $OZ 2>&1 | tail -n 1)"
}

goal_G_DOCS_REFERENCE() {
  local fields
  want_re "refgen" '^refgen: 3 files, 0 differ$' "$(python3 -B tools/refgen/refgen.py --check 2>&1 | tail -n 1)"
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
  want_re "site examples" '^site-examples: [1-9][0-9]* examples, 0 mismatched, 0 unmapped$' \
    "$(python3 -B scripts/check-site-examples.py --ozen $OZ site/index.html 2>/dev/null | tail -n 1)"
}

goal_G_STD_CHECK() {
  want_eq "std-check" "result ok errors=0 warnings=0 infos=0" "$($OZ debug std-check 2>&1 | tail -n 1)"
}

goal_G_API_FORMATS() {
  need_py yaml || return
  local out n
  out=$(python3 -B scripts/check-format-same.py --ozen $OZ tests/golden samples 2>/dev/null | tail -n 1)
  want_re "formats" '^formats: [1-9][0-9]* inputs, 0 differ$' "$out"
  n=$(($(scripts/golden-entries.sh tests/golden | wc -l) + $(grep -hcE '^  - name:' samples/*/expect.yaml | awk '{n+=$1} END {print n}')))
  want_eq "inputs >= goldens and sample runs ($n)" 1 "$([ "$(last_num "$out" 1)" -ge "$n" ] 2>/dev/null && echo 1)"
}

goal_G_API_IR_INVARIANT() {
  need_py jsonschema || return
  local out
  out=$(python3 -B scripts/check-ir-invariant.py --ozen $OZ --schema schemas/result.schema.json tests/golden samples 2>/dev/null | tail -n 1)
  want_re "ir-invariant" '^ir-invariant: [1-9][0-9]* results, 0 problems$' "$out"
  want_eq "results >= 300" 1 "$([ "$(last_num "$out" 1)" -ge 300 ] 2>/dev/null && echo 1)"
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
  want_eq "broken package" "result ok errors=0 warnings=1 infos=0" "$("$w/broken/ozen" debug std-check 2>&1 | tail -n 1)"
  n=$(find tests/golden -name '*.out' | wc -l)
  want_ge1 "golden outputs" "$n"
  python3 -B scripts/check-estimates-layer.py --ozen $OZ tests/golden > "$w/plain.txt" 2>/dev/null
  want_eq "goldens" "layer: $n inputs, 0 differ" "$(tail -n 1 "$w/plain.txt")"
  want_eq "schedule codes" "MAC001, SCH003, SCH005, SCH006, SCH007, SCH008, SCH009, SCH010, SCH011" \
    "$(sed -n 's/^schedule codes: //p' "$w/plain.txt")"
  for v in empty scaled; do
    want_eq "goldens, variant $v" "layer: $n inputs, 0 differ" \
      "$(python3 -B scripts/check-estimates-layer.py --ozen "$w/new/ozen" --variant "$v=$w/$v/ozen" tests/golden 2>/dev/null | tail -n 1)"
  done
  want_re "goldens, blanked inputs" '^layer: [1-9][0-9]* inputs, 0 differ, [0-9]+ skipped$' \
    "$(python3 -B scripts/check-estimates-layer.py --ozen "$w/new/ozen" --blank-input tests/golden 2>/dev/null | tail -n 1)"
  need_py yaml || { rm -rf "$w"; return; }
  out=$(python3 -B scripts/check-estimates-layer.py --ozen $OZ samples 2>/dev/null | tail -n 1)
  want_re "samples" '^layer: [1-9][0-9]* inputs, 0 differ$' "$out"
  want_eq "sample runs >= samples" 1 "$([ "$(last_num "$out" 1)" -ge "$(find samples -name expect.yaml | wc -l)" ] 2>/dev/null && echo 1)"
  for v in empty scaled; do
    want_re "samples, variant $v" '^layer: [1-9][0-9]* inputs, 0 differ$' \
      "$(python3 -B scripts/check-estimates-layer.py --ozen "$w/new/ozen" --variant "$v=$w/$v/ozen" samples 2>/dev/null | tail -n 1)"
  done
  want_re "samples, blanked inputs" '^layer: [1-9][0-9]* inputs, 0 differ, [0-9]+ skipped$' \
    "$(python3 -B scripts/check-estimates-layer.py --ozen "$w/new/ozen" --blank-input samples 2>/dev/null | tail -n 1)"
  rm -rf "$w"
}

goal_G_REPO_TOOLS() {
  need gcc clang cmake node || return
  local out n
  out=$(scripts/check-tools.sh 2>&1 | tail -n 1)
  want_re "tools" '^tools: [1-9][0-9]* checked, 0 mismatched$' "$out"
  n=$(awk '$0 !~ /^[[:space:]]*(#|$)/ && ($3 == "" || $3 == "linux")' toolchain.txt | wc -l)
  want_eq "tools count" "$n" "$(last_num "$out" 1)"
}

goal_G_REPO_SELFTESTS() {
  need gcc clang cmake ctest nm objdump ar node || return
  need_py yaml jsonschema openpyxl || return
  want_re "selftests" '^selftests: [1-9][0-9]* scripts, 0 without test, 0 without empty-input, 0 failed$' \
    "$(scripts/check-selftests.sh 2>&1 | tail -n 1)"
}

goal_G_REPO_SELFTEST_COVERAGE() {
  want_re "coverage" '^selftests: [1-9][0-9]* scripts, 0 without test, 0 without empty-input, 0 failed$' \
    "$(scripts/check-selftests.sh --no-run 2>&1 | tail -n 1)"
}

goal_G_REPO_RED_FIRST() {
  need node gh cmake gcc clang || return
  need_py yaml jsonschema || return
  want_re "red-first" '^red-first: [1-9][0-9]* commits, [0-9]+ with expectations, 0 not red$' \
    "$(scripts/check-red-first.sh --since-success 2>&1 | tail -n 1)"
}




goal_G_VOCAB_FROZEN() {
  want_ge1 "frozen files" "$(git ls-files -- $FROZEN | wc -l)"
  want_eq "frozen files changed" "" "$(diff <(tail -n +2 scripts/vocab-frozen.txt 2>&1) <(git ls-files -s -- $FROZEN))"
}

goal_G_VOCAB_CHECK() {
  need_py yaml jsonschema openpyxl || return
  local ran skipped out
  read -r _ ran _ skipped < <(head -n 1 scripts/vocab-frozen.txt 2>/dev/null)
  want_ge1 "frozen tests" "${ran:-0}"
  want_re "schema" '^schema: 11 files, 0 errors$' "$(python3 -B tools/vocabcheck/vocabcheck.py schema 2>&1 | tail -n 1)"
  want_re "check" '^check: 0 errors, ' "$(python3 -B tools/vocabcheck/vocabcheck.py check 2>&1 | tail -n 1)"
  want_re "lists" '^lists: [1-9][0-9]* listed, 0 missing; values: [0-9]+ checked, 0 mismatched; relations: [0-9]+ listed, 0 mismatched$' \
    "$(python3 -B tools/vocabcheck/vocabcheck.py lists spec/coverage/concept-lists.yaml spec/coverage/concept-relations.yaml 2>&1 | tail -n 1)"
  want_re "sample" '^sample: 0 errors; expectations: [1-9][0-9]* checked, 0 failed$' \
    "$(python3 -B tools/vocabcheck/vocabcheck.py sample spec/samples/curryRice.yaml 2>&1 | tail -n 1)"
  want_re "sources" '^sources: [1-9][0-9]* primary, [0-9]+ provisional, 0 missing fields, 0 quote mismatches, 0 provisional without search, 0 pdf in repo$' \
    "$(python3 -B tools/vocabcheck/sources.py spec/vocab spec/sources/search-log.yaml 2>&1 | tail -n 1)"
  want_re "prior-work" '^prior-work: [1-9][0-9]* elements from 4 sources, 0 unmapped, 0 without page$' \
    "$(python3 -B tools/vocabcheck/priorwork.py spec/notes/prior-work-elements.yaml spec/notes/prior-work.md 2>&1 | tail -n 1)"
  out=$(python3 -B -m unittest discover -s tools -t . -p 'test_*.py' 2>&1 | tail -n 3)
  want_eq "unittest" "Ran $ran tests OK (skipped=$skipped)" \
    "$(sed -nE 's/^(Ran [0-9]+ tests?) in .*/\1/p' <<< "$out") $(tail -n 1 <<< "$out")"
  want_none "pdf in repo" "$(git ls-files | wc -l)" "$(git ls-files '*.pdf' | wc -l)"
}








nofloat() {
  local inc=$1 src=$2 hdrs=$3 f files
  if ( for f in $src/*.c; do gcc -std=c2x -O2 -mgeneral-regs-only $inc -c "$f" -o /dev/null || exit 1; done ) >/dev/null 2>&1; then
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
  want_eq "core-build" "core-build: 4 configs, 0 failed" "$(scripts/build-core.sh 2>&1 | tail -n 1)"
  want_eq "README build command" "core-build: 1 configs, 0 failed" \
    "$(scripts/build-core.sh --only core-gcc-release 2>&1 | tail -n 1)"
}

goal_G_CORE_FLAGS() {
  local c
  for c in $CCFGS; do
    want_re "flags $c" '^flags: [1-9][0-9]* files, 0 missing$' \
      "$(python3 -B scripts/check-flags.py --std-gcc c2x --std-clang c23 --extra -Wswitch-enum build/$c/compile_commands.json 2>&1 | tail -n 1)"
  done
}

goal_G_CORE_C23_SUBSET() {
  want_re "c23" '^c23: 12 allowed probes ok on [1-9][0-9]* toolchains, 0 banned uses$' "$(scripts/check-c23-subset.sh core/src cli/src 2>&1 | tail -n 1)"
}

goal_G_CORE_UNIT() {
  local c n
  need ctest || return
  n=$(ctest --test-dir build/core-gcc-debug-san -N 2>/dev/null | sed -nE 's/^Total Tests: ([0-9]+)$/\1/p')
  want_ge1 "unit tests" "${n:-0}"
  for c in $CCFGS; do
    want_eq "unit $c" "100% tests passed, 0 tests failed out of $n" \
      "$(ctest --test-dir build/$c --output-on-failure 2>&1 | grep -E '^[0-9]+% tests passed')"
  done
}

golden_entries() {
  scripts/golden-entries.sh tests/golden | wc -l
}

goal_G_CORE_GOLDEN() {
  local c n
  n=$(golden_entries)
  want_ge1 "golden entries" "$n"
  for c in $CCFGS; do
    want_eq "golden $c" "golden: $n passed, 0 failed, 0 timed out" "$(scripts/run-golden.sh "build/$c/ozen" tests/golden 2>&1 | tail -n 1)"
  done
}

goal_G_CORE_GRAMMAR() {
  want_re "grammar" '^grammar: [1-9][0-9]* rules, 0 not covered$' \
    "$(python3 -B scripts/check-grammar-coverage.py --ozen build/core-gcc-release/ozen core/grammar.ebnf tests/golden 2>&1 | tail -n 1)"
}

goal_G_CORE_PURE() {
  need nm || return
  want_eq "pure" "pure: 0 disallowed symbols, 0 disallowed includes" \
    "$(scripts/check-pure.sh core/src build/core-gcc-release/libozen.a build/core-clang-release/libozen.a 2>&1 | tail -n 1)"
}

goal_G_CORE_NOGLOBAL() {
  need objdump || return
  want_re "noglobal" '^noglobal: [1-9][0-9]* objects, 0 writable sections$' \
    "$(python3 -B scripts/check-noglobal.py build/core-gcc-release/libozen.a build/core-clang-release/libozen.a 2>&1 | tail -n 1)"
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
  local files n out
  mapfile -t files < <(find tests/golden -name '*.ozen' | sort)
  n=${#files[@]}
  want_ge1 "inputs" "$n"
  out=$(build/core-gcc-debug-san/ozen_oom_test "${files[@]}" 2>&1 | tail -n 1)
  want_re "oom" '^oom: [1-9][0-9]* files, [0-9]+ points, 0 failures$' "$out"
  want_eq "files run" "$n" "$(last_num "$out" 1)"
}

goal_G_CORE_DIAG_REGISTRY() {
  local out n
  out=$(scripts/check-diag-registry.sh 2>&1 | tail -n 1)
  want_re "diag" '^diag: [1-9][0-9]* codes, 0 duplicate codes, 0 duplicate names, 0 bad codes, 0 unlisted, 0 unused$' "$out"
  want_grep0 "EST codes that are errors" -nE -e '^OZNI_DIAG\([A-Z0-9]+, EST,' --and --not -e ', (WARNING|INFO)\)$' -- core/src/diag_codes.def
  n=$(grep -cvE '^[[:space:]]*(#|$)' core/tests/diag-names.txt)
  want_eq "diag codes = names" "$n" "$(last_num "$out" 1)"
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
    want_re "prop $t" "^$t: [1-9][0-9]* cases, 0 (differences|decreases)$" "$(python3 -B tests/props/$t.py --ozen build/core-gcc-release/ozen 2>&1 | tail -n 1)"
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
  want_re "fuzz-core" '^fuzz-[a-z]+: [1-9][0-9]* execs in ([6-9][0-9]{2}|[0-9]{4,}) s, [1-9][0-9]* seeds, 0 crashes, 0 leaks, 0 timeouts$' \
    "$(grep -E '^fuzz-' <<< "$out")"
  want_none "fuzz artifacts" "$(grep -c '^fuzz-' <<< "$out")" "$(ls build/fuzz-core/artifacts 2>/dev/null | wc -l)"
}

goal_G_TYPE_SEVERITY_TABLE() {
  want_re "severity" '^severity: [1-9][0-9]* examples, 0 mismatched; categories: [0-9]+ examples, 0 mismatched; std checks: [1-9][0-9]* checks, 0 mismatched$' \
    "$(python3 -B scripts/check-severity-table.py ${SEVERITY_PHASE:+--phase $SEVERITY_PHASE} core/tests/severity-examples.txt core/src/diag_codes.def stdlib 2>&1 | tail -n 1)"
}

definitions() {
  build/core-gcc-release/ozen debug definitions > build/definitions.json
}

goal_G_STD_LISTS() {
  need_py yaml || return
  definitions
  want_re "lists" '^lists: [1-9][0-9]* listed, 0 missing; values: [0-9]+ checked, 0 mismatched; relations: [0-9]+ listed, 0 mismatched$' \
    "$(python3 -B tools/stdcheck/lists.py spec/coverage/concept-lists.yaml spec/coverage/concept-relations.yaml build/definitions.json 2>&1 | tail -n 1)"
}

goal_G_STD_STATIC() {
  definitions
  want_re "std-static" '^std-static: [1-9][0-9]* definitions, 0 naming, 0 provisional-point, 0 fct-inline, 0 capability-unprovided$' \
    "$(python3 -B tools/stdcheck/static.py build/definitions.json 2>&1 | tail -n 1)"
}

goal_G_STD_PROVENANCE() {
  definitions
  want_re "provenance" '^provenance: [1-9][0-9]* values, 0 without source$' "$(python3 -B tools/stdcheck/provenance.py build/definitions.json 2>&1 | tail -n 1)"
  want_re "provenance of estimates" '^provenance: [1-9][0-9]* values, 0 without source$' \
    "$(python3 -B tools/stdcheck/provenance.py --module estimates build/definitions.json 2>&1 | tail -n 1)"
}

goal_G_STD_SOURCES() {
  need_py yaml || return
  definitions
  want_re "sources" '^sources: ([1-9][0-9]* primary, [0-9]+ provisional|[0-9]+ primary, [1-9][0-9]* provisional), 0 missing fields, 0 quote mismatches, 0 provisional without search, 0 pdf in repo$' \
    "$(python3 -B tools/stdcheck/sources.py build/definitions.json stdlib/sources.ozen spec/sources/search-log.yaml 2>&1 | tail -n 1)"
  want_re "sources of estimates" '^sources: ([1-9][0-9]* primary, [0-9]+ provisional|[0-9]+ primary, [1-9][0-9]* provisional), 0 missing fields, 0 quote mismatches, 0 provisional without search, 0 pdf in repo$' \
    "$(python3 -B tools/stdcheck/sources.py --module estimates build/definitions.json stdlib/sources.ozen spec/sources/search-log.yaml 2>&1 | tail -n 1)"
}

goal_G_EST_ORACLE() {
  local out
  out=$(python3 -B scripts/es-oracle.py --ozen $OZ estimates 2>/dev/null | tail -n 1)
  want_re "oracle" '^oracle: [1-9][0-9]* cases, 0 differ$' "$out"
  want_eq "cases >= 36" 1 "$([ "$(last_num "$out" 1)" -ge 36 ] 2>/dev/null && echo 1)"
}

goal_G_STD_PHRASES() {
  need node || return
  definitions
  want_re "phrases" '^phrases: [1-9][0-9]* keys, 0 missing in ja, 0 missing in en, 0 unknown args$' \
    "$(node renderers/tools/phrases-check.mjs build/definitions.json phrases 2>&1 | tail -n 1)"
}

goal_G_SCHED_CHECK() {
  scripts/collect-schedules.sh build/core-gcc-release/ozen tests/golden build/results/schedules >/dev/null
  want_re "schedcheck" '^schedcheck: [1-9][0-9]* schedules, 0 violations$' "$(python3 -B tools/schedcheck/schedcheck.py build/results/schedules/*.json 2>&1 | tail -n 1)"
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
  local out
  scripts/run-golden.sh build/core-gcc-release/ozen tests/golden --json build/results/json >/dev/null 2>&1
  want_re "json" '^json: [1-9][0-9]* files, 0 invalid$' "$(python3 -B tools/jsoncheck/validate.py schemas build/results/json 2>&1 | tail -n 1)"
  want_re "schema of the goldens and samples" '^schema: [1-9][0-9]* results, 0 invalid$' \
    "$(python3 -B scripts/check-ir-invariant.py --validate-only --ozen $OZ --schema schemas/result.schema.json tests/golden samples 2>/dev/null | tail -n 1)"
  out=$(python3 -B scripts/check-record-origins.py --ozen $OZ --schema schemas/result.schema.json tests/golden/record 2>&1 | tail -n 1)
  want_re "record-origins" '^record-origins: [1-9][0-9]* outputs, 0 problems, 0 enumeration values unseen$' "$out"
  want_eq "record outputs >= 20" 1 "$([ "$(last_num "$out" 1)" -ge 20 ] 2>/dev/null && echo 1)"
}

goal_G_API_SARIF() {
  scripts/run-golden.sh build/core-gcc-release/ozen tests/golden --sarif build/results/sarif >/dev/null 2>&1
  want_re "sarif" '^sarif: [1-9][0-9]* files, 0 invalid$' \
    "$(python3 -B tools/jsoncheck/validate.py --schema schemas/vendor/sarif-2.1.0.json build/results/sarif 2>&1 | tail -n 1)"
}

goal_G_CLI_TESTS() {
  need node cmake || return
  want_re "cli" '^cli: [1-9][0-9]* cases, 0 failed$' "$(scripts/run-cli-tests.sh build/core-gcc-release/ozen tests/cli 2>&1 | tail -n 1)"
}

goal_G_PLAT_LINUX() {
  need nm gcc swiftc java javac || return
  want_eq "dynamic symbols" "recipe_build recipe_default_config recipe_free_string " \
    "$(nm -D --defined-only build/core-gcc-release/libozen.so | awk 'NF==3{print $3}' | grep -vE '^(_init|_fini)$' | sort | tr '\n' ' ')"
  want_re "swift" '^swift: [1-9][0-9]* inputs, 0 mismatches$' "$(bindings/linux/swift-test.sh build/core-gcc-release 2>&1 | tail -n 1)"
  want_re "jni" '^jni: [1-9][0-9]* inputs, 0 mismatches$' "$(bindings/android/jvm-test.sh build/core-gcc-release 2>&1 | tail -n 1)"
}

goal_G_PLAT_WASM() {
  need node google-chrome || return
  want_ge1 "golden entries" "$(golden_entries)"
  want_eq "wasm golden" "golden: $(golden_entries) passed, 0 failed, 0 timed out" "$(scripts/run-golden.sh 'node build/core-wasm/ozen.js' tests/golden 2>&1 | tail -n 1)"
  want_re "worker" '^worker: [1-9][0-9]* inputs, 0 mismatches$' "$(bindings/wasm/worker-test.sh 2>&1 | tail -n 1)"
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
  want_re "ci-tools" '^ci-tools: [1-9][0-9]* jobs, 0 mismatched$' "$(python3 -B scripts/check-ci-tools.py toolchain.txt "$a"/tools-*/tools.txt 2>&1 | tail -n 1)"
}

goal_G_SAMPLE_CHECK() {
  need_py yaml || return
  want_re "samples" '^samples: [1-9][0-9]* samples, [0-9]+ expectations, 0 failed$' \
    "$(python3 -B tests/samples/check.py --ozen build/core-gcc-release/ozen --save build/results/json/samples samples 2>&1 | tail -n 1)"
}

goal_G_REND_TESTS() {
  need node || return
  local out counts calls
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
  out=$(node --test --test-reporter=tap 'renderers/test/*.test.mjs' 2>&1 | grep -E '^# (tests|fail|skipped|todo) ')
  want_eq "renderer tests" "# tests $calls" "$(grep '^# tests ' <<< "$out")"
  want_eq "renderer failures" "# fail 0" "$(grep '^# fail ' <<< "$out")"
  want_eq "renderer skips" "# skipped 0" "$(grep '^# skipped ' <<< "$out")"
  want_eq "renderer todos" "# todo 0" "$(grep '^# todo ' <<< "$out")"
}

goal_G_REND_OUTPUTS() {
  need node || return
  need_py yaml || return
  local d=build/rend-outputs
  rm -rf "$d"
  mkdir -p "$d"
  scripts/run-golden.sh $OZ tests/golden --json "$d/json" >/dev/null 2>&1
  python3 -B tests/samples/check.py --ozen $OZ --save "$d/json/samples" samples >/dev/null 2>&1
  want_re "render-phrases" '^render-phrases: [1-9][0-9]* samples × 2 languages, 0 fallbacks, 0 fluent errors, 0 unresolved, 0 identifiers$' \
    "$(node renderers/tools/render-all.mjs --langs ja,en --out "$d/html" "$d/json" 2>&1 | tail -n 1)"
  want_re "html" '^html: [1-9][0-9]* files, 0 not well-formed; gantt: [0-9]+ charts, 0 overlaps, 0 out of bounds; form: [0-9]+ inputs, 0 without label, 0 quantity without unit$' \
    "$(python3 -B tools/htmlcheck/htmlcheck.py "$d/html" 2>&1 | tail -n 1)"
  want_re "selfcontained" '^selfcontained: [1-9][0-9]* files, 0 external references$' \
    "$(python3 -B tools/htmlcheck/selfcontained.py "$d/html" 2>&1 | tail -n 1)"
}

goal_G_REND_BROWSER_SAFE() {
  need node google-chrome || return
  want_grep0 "node-only references" -nE "from ['\"](node:[^'\"]*|fs|path|process|child_process|os)(/[^'\"]*)?['\"]|import\\(['\"](node:|fs|path|os)|require\\(|\\bprocess\\." -- renderers/lib
  want_re "browser" '^browser: [1-9][0-9]* inputs, 0 mismatches$' "$(renderers/tools/browser-test.sh 2>&1 | tail -n 1)"
}

goal_G_REND_VENDOR() {
  want_ok "fluent license" test -f renderers/vendor/fluent-bundle/LICENSE
  want_re "vendor" '^vendor: [1-9][0-9]* files, 0 mismatched$' "$(python3 -B tools/vendorcheck.py renderers/vendor/README.md schemas/vendor/README.md 2>&1 | tail -n 1)"
}

goal_G_SAMPLE_STD_ONLY() {
  want_grep0 "declarations in samples" -nE '^[[:space:]]*(local[[:space:]]+)?(ingredient|action|unit|kind|vessel|dirt|trait)[[:space:]]' -- samples
}

goal_G_BUNDLE_STABLE() {
  want_ok "bundle twice identical" sh -c 'build/core-gcc-release/ozen bundle samples/menuD --output build/b1.ozen && build/core-gcc-release/ozen bundle samples/menuD --output build/b2.ozen && cmp build/b1.ozen build/b2.ozen'
  want_eq "order-by-name golden" "golden: 1 passed, 0 failed, 0 timed out" \
    "$(scripts/run-golden.sh build/core-gcc-release/ozen tests/golden --only bundle/order-by-name 2>&1 | tail -n 1)"
}

goal_G_ER_DECISIONS() {
  local ER=plans/ozen-estimates-rest.md
  want_eq "decided" 17 "$(grep -c '^### D[0-9]*\. .*\[decided\]' $ER)"
  want_eq "open" 0 "$(grep -c '^### D[0-9]*\. .*\[open\]' $ER)"
  want_eq "decision lines" 17 "$(grep -c '^- \*\*Decision:\*\*' $ER)"
}
goal_G_ER_COVERAGE() {
  local ER=plans/ozen-estimates-rest.md s out
  want_eq "S items and coverage rows differ" "" \
    "$(diff <(sed -n '/^## 4\./,/^## 5\./p' $ER | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
            <(sed -n '/^### 5\.3/,/^## 6\./p' $ER | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u))"
  want_eq "hand-over items without a reason" 0 \
    "$(sed -n '/^## 8\./,/^## 9\./p' $ER | grep '^- ' | grep -vc 'Reason a command cannot decide:')"
  out=$(sed -n '/^### 5\.3/,/^## 6\./p' $ER | grep '^| S' | while IFS='|' read -r _ s _ test _; do
    t=$(grep -oE 'test-[a-z-]+\.sh' <<< "$test" | head -n 1); [ -n "$t" ] || continue
    for c in $(grep -oE '`[a-z0-9-]+`' <<< "${test#*$t}" | tr -d '`'); do grep -qF -- "$c" "scripts/$t" || echo "$s: $t has no case $c"; done
  done)
  want_eq "cases named in 5.3 and missing" "" "$out"
  out=$(for s in $(sed -n '/^### 5\.3/,/^## 6\./p' $ER | grep '^| S' | grep -v '| — |' | grep -oE '^\| S[0-9]+' | tr -d '| '); do
    grep -q "^- Mutation check: .*— $s[,;]" $ER || echo "$s: no mutation record"
  done)
  want_eq "rows without a mutation record" "" "$out"
}
goal_G_ER_RECORDS() {
  local ER=plans/ozen-estimates-rest.md f out
  git rev-parse -q --verify er-start >/dev/null || { fail "er-start: no such tag"; return; }
  out=$(for f in scripts/layer-exceptions.txt scripts/estimates-separate-exceptions.txt; do
    git show "er-start:$f" | grep -P '\tC1\t' | cut -f1-3 | while IFS=$'\t' read -r a b c; do
      grep -q "^- C1 line: .*$(printf '%s' "$b" | head -c 40 | sed 's/[][\.*^$]/\\&/g')" $ER || echo "no record: $f $a $b"
    done
  done)
  want_eq "C1 lines at er-start without a record" "" "$out"
  want_ge1 "C1 records" "$(grep -c '^- C1 line: ' $ER)"
  want_eq "variants at er-start" red \
    "$(sed -n 's/^- Variants at er-start: empty \([0-9]*\), scaled [0-9]*, blanked \([0-9]*\)$/\1 \2/p' $ER \
       | awk '{ print ($1 >= 1 && $2 >= 1) ? "red" : "not red" }')"
  want_eq "until index records" 1 "$(grep -c '^- Until index: ' $ER)"
}
goal_G_ER_SAME() {
  local ER=plans/ozen-estimates-rest.md w
  git rev-parse -q --verify er-start >/dev/null || { fail "er-start: no such tag"; return; }
  w=$(mktemp -d)
  if scripts/build-plain.sh er-start "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null; then
    git show "HEAD:$ER" | sed -n 's/^- Changed output: //p' > "$w/changed.txt"
    want_re "compare" '^compare: [1-9][0-9]* contexts, [1-9][0-9]* runs, 0 differ, [0-9]+ allowed, 0 stale$' \
      "$(python3 -B scripts/compare-outputs.py --changed "$w/changed.txt" "$w/base/ozen" "$w/new/ozen" tests/golden samples 2>&1 | tail -n 1)"
  else
    fail "build-plain failed"
  fi
  rm -rf "$w"
}
goal_G_ER_REASONS() {
  local ER=plans/ozen-estimates-rest.md rows out n
  git rev-parse -q --verify er-start >/dev/null || { fail "er-start: no such tag"; return; }
  rows=$(sed -n '/^### 4\.10/,/^### 4\.11/p' $ER | grep '^| ' | grep -v '^| Golden\|^| ---' \
    | perl -CS -pe 's/S(\d+)–S(\d+)/join(", ", map { "S$_" } $1 .. $2)/ge')
  n=$(git show "HEAD:$ER" | grep -c '^- Changed output: ')
  out=$(git show "HEAD:$ER" | grep '^- Changed output: ' | sed 's/^- Changed output: //' | while IFS='|' read -r ctx path why; do
    ctx=$(sed 's/^ *//; s/ *$//' <<< "$ctx"); read -r s _ <<< "$why"
    case $ctx in
      '*') key='`*`' ;;
      '<global>') key='`debug fields`' ;;
      tests/golden/*) key=$(echo "$ctx" | cut -d' ' -f1 | sed 's#^tests/golden/##; s#\.ozen$##; s#^#`#; s#$#`#') ;;
      *) echo "bad: $ctx"; continue ;;
    esac
    row=$(grep -F -- "$key" <<< "$rows" | head -n 1)
    [ -n "$row" ] || { echo "bad: no row for $ctx"; continue; }
    awk -F'|' '{ print $4 }' <<< "$row" | grep -qw -- "$s" || echo "bad: $s not in the row of $ctx"
  done
  for c in $(git rev-list er-start..HEAD); do
    git diff "$c^" "$c" -- $ER | grep -q '^+- Changed output: ' || continue
    [ -n "$(git diff --name-only "$c^" "$c" -- core/src cli/src)" ] || echo "bad: $c adds changed outputs without a change of the code"
  done)
  want_eq "lines and commits that break the rule ($n lines)" "" "$out"
}
goal_G_ER_GOLDEN_ONLY() {
  local ER=plans/ozen-estimates-rest.md t allowed pins
  git rev-parse -q --verify er-start >/dev/null || { fail "er-start: no such tag"; return; }
  t=$(sed -n '/^### 4\.10/,/^### 4\.11/p' $ER | grep '^| ')
  allowed=$(grep -oE '`[a-z-]+/[a-z0-9-]+`' <<< "$t" | tr -d '`' | sort -u)
  pins=$(grep 'pins today' <<< "$t" | grep -oE '`[a-z-]+/[a-z0-9-]+`' | tr -d '`' | sort -u)
  want_ge1 "goldens of 4.10" "$(grep -c . <<< "$allowed")"
  want_eq "goldens changed outside 4.10" "" \
    "$(git diff --name-only er-start HEAD -- tests/golden | sed -E 's#^tests/golden/##; s#\.(ozen|out)$##' \
       | sort -u | grep -vxF -f <(printf '%s\n' $allowed))"
  want_eq "CLI tests changed besides lr-debug-fields" "" \
    "$(git diff --name-only er-start HEAD -- tests/cli | grep -vxF tests/cli/lr-debug-fields.sh)"
  want_eq "red-first exceptions not for pins today" "" \
    "$(git diff er-start HEAD -- scripts/red-first-exceptions.txt | grep '^+[^+]' | grep -vF -f <(printf '%s\n' $pins))"
}
goal_G_ER_NEW_GOLDENS() {
  local g out
  git rev-parse -q --verify er-start >/dev/null || { fail "er-start: no such tag"; return; }
  out=$(for g in until/food-first-below until/food-data-later removed/heating-bare removed/heating-own-action estimates/expect-no-data \
                 estimates/value-zero-at estimates/value-zero-done estimates/model-incomplete \
                 estimates/bad-data-no-estimate estimates/off-bad-data estimates/section-annotations \
                 estimates/cut-size-values estimates/cut-size-not-record; do
    [ -f "tests/golden/$g.ozen" ] && [ -f "tests/golden/$g.out" ] || echo "missing: $g"
    git cat-file -e "er-start:tests/golden/$g.ozen" 2>/dev/null && echo "existed: $g"
  done)
  want_eq "new goldens" "" "$out"
}
goal_G_ER_GOLDEN_LOCAL() {
  local ER=plans/ozen-estimates-rest.md w pins c g out
  git rev-parse -q --verify er-start >/dev/null || { fail "er-start: no such tag"; return; }
  w=$(mktemp -d)
  if ! scripts/build-plain.sh HEAD "$w/new" >/dev/null; then fail "build-plain failed"; rm -rf "$w"; return; fi
  want_re "goldens" '^golden: [1-9][0-9]* passed, 0 failed, 0 timed out$' \
    "$(scripts/run-golden.sh "$w/new/ozen" tests/golden --jobs "$(nproc)" 2>&1 | tail -n 1)"
  want_ok "tests/cli/lr-debug-fields.sh" bash tests/cli/lr-debug-fields.sh "$w/new/ozen"
  pins=$(sed -n '/^### 4\.10/,/^### 4\.11/p' $ER | grep 'pins today' | grep -oE '`[a-z-]+/[a-z0-9-]+`' | tr -d '`')
  out=$(for c in $(git rev-list er-start..HEAD -- tests/golden); do
    for g in $(git diff --name-only "$c^" "$c" -- 'tests/golden/*.out' | sed -E 's#^tests/golden/##; s#\.out$##'); do
      grep -qxF "$g" <<< "$pins" && continue
      scripts/build-plain.sh "$c^" "$w/p" >/dev/null || { echo "build failed at the parent of $c"; continue; }
      echo "checked: $g"
      scripts/run-golden.sh "$w/p/ozen" tests/golden --only "$g" >/dev/null 2>&1 && echo "green at the parent: $g ($c)"
    done
  done)
  want_ge1 "changed goldens checked at the parent of their commit" "$(grep -c '^checked: ' <<< "$out")"
  want_eq "changed goldens green or not built at the parent of their commit" "" "$(grep -v '^checked: ' <<< "$out")"
  rm -rf "$w"
}
goal_G_ER_DEFINITIONS() {
  local ER=plans/ozen-estimates-rest.md w skip f g d b o n=0 bad=0
  git rev-parse -q --verify er-start >/dev/null || { fail "er-start: no such tag"; return; }
  w=$(mktemp -d)
  if ! { scripts/build-plain.sh er-start "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null; }; then
    fail "build-plain failed"; rm -rf "$w"; return
  fi
  skip=$(sed -n '/^### 4\.10/,/^### 4\.11/p' $ER | grep '^| ' | grep -v '^| `\*`' | grep -oE '`[a-z-]+/[a-z0-9-]+`' | tr -d '`')
  for f in $(git ls-files 'tests/golden/*.ozen'); do
    g=${f#tests/golden/}; g=${g%.ozen}; grep -qxF "$g" <<< "$skip" && continue
    d=$(dirname "$f") b=$(basename "$f"); n=$((n + 1))
    for o in base new; do (cd "$d" && "$w/$o/ozen" check --format json --emit definitions "$b") > "$w/$o.json" 2>/dev/null; done
    python3 -B -c 'import json, sys
a, b = (json.load(open(p)).get("definitions", {}) for p in sys.argv[1:3])
new = [r["code"] for r in b.get("diagnostics", [])]
old = [r["code"] for r in a.get("diagnostics", [])]
k = len(new) - len(old)
ok = (not a and not b) or (a.get("definitions") == b.get("definitions") and 1 <= k <= 8 and new == old + ["EST%03d" % i for i in range(3, 3 + k)])
sys.exit(0 if ok else 1)' "$w/base.json" "$w/new.json" || { bad=$((bad + 1)); echo "differs: $g"; }
  done
  want_re "definitions" '^definitions: [1-9][0-9]* inputs, 0 differ$' "definitions: $n inputs, $bad differ"
  rm -rf "$w"
}
goal_G_ER_C1_END() {
  local f
  for f in scripts/layer-exceptions.txt scripts/estimates-separate-exceptions.txt; do
    want_eq "C1 lines in $f" 0 "$(grep -cP '\tC1\t' "$f")"
  done
}
goal_G_ER_PLACE() {
  local ER=plans/ozen-estimates-rest.md n f x d idx out
  git rev-parse -q --verify er-start >/dev/null || { fail "er-start: no such tag"; return; }
  out=$(for n in unknownEstimatesField estimatesFieldType unknownEstimatesMethod duplicateEstimates estimatesOverride \
                 estimatesValueRange incompleteModel cutSizeValue; do
    f=$(git grep -l "OZNI_D_EST_$n" -- core/src); [ -n "$f" ] || echo "bad: not emitted: $n"
    for x in $f; do case $x in core/src/estimate*) ;; *) echo "bad: outside the analysis: $n $x" ;; esac; done
  done
  for d in estimate_fields estimate_items; do
    [ -n "$(git grep -l "$d\.def" -- 'core/src/estimate*')" ] || echo "bad: no analysis file includes $d.def"
    git grep -l "$d\.def" -- core/src ':!core/src/estimate*' | sed 's/^/bad: includes '"$d"': /'
  done
  idx=$(sed -n 's/^- Until index: //p' $ER)
  [ -n "$idx" ] || echo "bad: no until index recorded"
  [ -n "$(git grep -l "$idx" er-start -- core/src ':!core/src/estimate*')" ] || echo "bad: $idx not read outside the analysis at er-start"
  git grep -l "$idx" -- core/src ':!core/src/estimate*' | sed 's/^/bad: still read: /'
  diff <(grep -E '^OZNI_DIAG\(EST0(0[3-9]|10),' core/src/diag_codes.def) <(sed -n '/^### D285\./,/^### D286\./p' $ER \
    | grep -oE '^\| `EST0(0[3-9]|10)` \| `[a-zA-Z]+` \| [a-z]+' \
    | sed -E 's/^\| `(EST0(0[3-9]|10))` \| `([a-zA-Z]+)` \| ([a-z]+)$/OZNI_DIAG(\1, EST, \3, \U\4)/'))
  want_eq "placement" "" "$out"
}
goal_G_ER_FIELDS() {
  local w f
  git rev-parse -q --verify er-start >/dev/null || { fail "er-start: no such tag"; return; }
  w=$(mktemp -d)
  if ! { scripts/build-plain.sh er-start "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null; }; then
    fail "build-plain failed"; rm -rf "$w"; return
  fi
  want_eq "rows of the estimates in debug fields" 0 "$("$w/new/ozen" debug fields | grep -cE '^ingredient\.(estimates|heating) ')"
  want_eq "the estimates section of an ingredient" 1 "$("$w/new/ozen" debug fields | grep -cx 'ingredient estimates Section')"
  want_eq "rows fewer than at er-start" 6 \
    "$(( $("$w/base/ozen" debug fields | wc -l) - $("$w/new/ozen" debug fields | wc -l) ))"
  want_eq "fields of the estimates in reference/language.md" 0 "$(grep -cwE 'heatUp|soften|ingredient\.heating' reference/language.md)"
  for f in heating hardness heatUp at soften direct; do
    want_ge1 "$f in reference/estimates.md" "$(grep -cw "\`$f\`" reference/estimates.md)"
  done
  rm -rf "$w"
}
goal_G_ER_STD_CHECK() {
  local w
  w=$(mktemp -d)
  if ! { python3 -B scripts/check-estimates-layer.py --make-variants "$w/v" >/dev/null &&
         scripts/build-plain.sh HEAD "$w/new" >/dev/null &&
         scripts/build-plain.sh --estimates "$w/v/broken" HEAD "$w/broken" >/dev/null; }; then
    fail "variants or builds failed"; rm -rf "$w"; return
  fi
  want_eq "bundled package" "result ok errors=0 warnings=0 infos=0" "$("$w/new/ozen" debug std-check 2>&1 | tail -n 1)"
  want_eq "EST008 of the broken package" 1 "$("$w/broken/ozen" debug std-check 2>&1 | grep -c ' EST008 ')"
  want_eq "broken package" "result ok errors=0 warnings=1 infos=0" "$("$w/broken/ozen" debug std-check 2>&1 | tail -n 1)"
  rm -rf "$w"
}
goal_G_ER_LAYER_LOCAL() {
  local ER=plans/ozen-estimates-rest.md w v
  w=$(mktemp -d)
  if ! { python3 -B scripts/check-estimates-layer.py --make-variants "$w/v" >/dev/null &&
         scripts/build-plain.sh HEAD "$w/new" >/dev/null &&
         scripts/build-plain.sh --estimates "$w/v/empty" HEAD "$w/empty" >/dev/null &&
         scripts/build-plain.sh --estimates "$w/v/scaled" HEAD "$w/scaled" >/dev/null; }; then
    fail "variants or builds failed"; rm -rf "$w"; return
  fi
  python3 -B scripts/check-estimates-layer.py --ozen "$w/new/ozen" tests/golden > "$w/plain.txt" 2>&1
  want_re "plain" '^layer: [1-9][0-9]* inputs, 0 differ$' "$(tail -n 1 "$w/plain.txt")"
  want_eq "schedule codes against 9" "" \
    "$(diff <(sed -n 's/^schedule codes: //p' "$w/plain.txt") <(sed -n 's/^- Schedule codes: //p' $ER))"
  want_ge1 "schedule codes recorded" "$(grep -c '^- Schedule codes: ' $ER)"
  for v in empty scaled; do
    want_re "variant $v" '^layer: [1-9][0-9]* inputs, 0 differ$' \
      "$(python3 -B scripts/check-estimates-layer.py --ozen "$w/new/ozen" --variant "$v=$w/$v/ozen" tests/golden 2>&1 | tail -n 1)"
  done
  want_re "blanked inputs" '^layer: [1-9][0-9]* inputs, 0 differ, [0-9]+ skipped$' \
    "$(python3 -B scripts/check-estimates-layer.py --ozen "$w/new/ozen" --blank-input tests/golden 2>&1 | tail -n 1)"
  rm -rf "$w"
}
goal_G_ER_SURFACE() {
  local p out
  git rev-parse -q --verify er-start >/dev/null || { fail "er-start: no such tag"; return; }
  out=$(for p in stdlib schemas bindings samples core/include VERSION estimates/package.ozen estimates/prelude.ozen \
                 estimates/ingredients.ozen; do
    [ -n "$(git ls-tree -r --name-only er-start -- "$p" | head -n 1)" ] || echo "no tracked file: $p"
    git diff --quiet er-start HEAD -- "$p" || echo "changed: $p"
  done)
  want_eq "paths outside the scope" "" "$out"
}
goal_G_ER_TEST_FIRST() {
  local pairs optional out
  git rev-parse -q --verify er-start >/dev/null || { fail "er-start: no such tag"; return; }
  pairs="scripts/test-compare-outputs.sh:scripts/compare-outputs.py scripts/test-compare-outputs.sh:scripts/build-plain.sh
         scripts/test-check-estimates-layer.sh:scripts/check-estimates-layer.py
         scripts/test-check-estimates-separate.sh:scripts/check-estimates-separate.py
         scripts/test-check-layers.sh:scripts/check-layers.py scripts/test-check-lang-items.sh:scripts/check-lang-items.py"
  optional="scripts/check-lang-items.py"
  out=$(
    body() { git show "${1}:scripts/goals.sh" 2>/dev/null | awk -v drop="$2" '$0 ~ drop {s=1} !s {print} s && /^}/ {s=0}'; }
    bad=0 commits=0; declare -A changed last
    for pair in $pairs; do last[${pair##*:}]=er-start; done
    for c in $(git rev-list --reverse er-start..HEAD); do
      commits=$((commits + 1))
      if [[ $(git log -1 --format=%s "$c") == "Plan goals:"* ]]; then
        diff -qB <(body "$c^" '^goal_G_ER_') <(body "$c" '^goal_G_ER_') >/dev/null \
          || { echo "plan goals commit $c changes more of goals.sh"; bad=1; }
        extra=$(git diff --name-only "$c^" "$c" -- . ':!scripts/goals.sh' ':!scripts/plan-goals.txt' ':!.rulesync' ':!plans' \
                ':!CLAUDE.md' ':!AGENTS.md' ':!.cursor' ':!.github/copilot-instructions.md')
        [ "$c" = 9cbdf169f82915ea2818ee66d1b8ec3c3547e0ac ] && [ "$extra" = tests/golden/estimates/expect-no-data.ozen ] && extra=""
        [ -z "$extra" ] || { echo "plan goals commit $c changes other files"; bad=1; }
        continue
      fi
      for pair in $pairs; do
        t=${pair%%:*} k=${pair##*:}
        git diff --quiet "$c^" "$c" -- "$k" && continue
        prev=${last[$k]}; last[$k]=$c; changed[$k]=1
        [ -n "$(git log --format=%H "$prev..$c^" -- "$t")" ] || { echo "$c changes $k with no self-test change before"; bad=1; continue; }
        w=$(mktemp -d); git worktree add -q --detach "$w" "$c^" 2>/dev/null || { echo "cannot check out the parent of $c"; bad=1; continue; }
        o=$(cd "$w" && bash "$t" 2>/dev/null | tail -n 1)
        [[ $o =~ ^([A-Za-z0-9-]+:\ )?[0-9]+\ cases,\ [1-9][0-9]*\ failed$ ]] || { echo "$t at the parent of $c: '$o'"; bad=1; }
        git worktree remove --force "$w"
      done
    done
    for pair in $pairs; do k=${pair##*:}; [ -n "${changed[$k]:-}" ] || [ "$k" = "$optional" ] || { echo "never changed: $k"; bad=1; }; done
    echo "test-first: $commits commits, ${#changed[@]} checkers, $bad"
  )
  want_re "test-first" '^test-first: [0-9]+ commits, [56] checkers, 0$' "$out"
}
goal_G_ER_DOCS() {
  local c n k en ja
  for c in EST003 EST004 EST005 EST006 EST007 EST008 EST009 EST010; do
    want_ge1 "$c in reference/estimates.md" "$(grep -cw "$c" reference/estimates.md)"
  done
  want_ge1 "the food of until: in reference/language.md" "$(grep -ciE 'first leaf.*below' reference/language.md)"
  want_eq "old names in reference/estimates.md" 0 "$(grep -cE 'localOverride|duplicateDefinition' reference/estimates.md)"
  want_eq "old names for the estimates section in reference/language.md" 0 \
    "$(sed -n '/^The section .estimates./,/^$/p' reference/language.md | grep -cE 'localOverride|duplicateDefinition')"
  want_ge1 "EST006 in reference/language.md" "$(grep -cw EST006 reference/language.md)"
  want_ge1 "EST007 in reference/language.md" "$(grep -cw EST007 reference/language.md)"
  for n in unknownEstimatesField estimatesFieldType unknownEstimatesMethod duplicateEstimates estimatesOverride \
           estimatesValueRange incompleteModel cutSizeValue; do
    want_eq "argument kinds of $n" 1 "$(grep -cE "^  $n: \[" renderers/lib/names.mjs)"
    k=$(sed -E 's/([A-Z])/-\L\1/g' <<< "$n")
    en=$(sed -n "s/^diag-$k = //p" phrases/en.ftl); ja=$(sed -n "s/^diag-$k = //p" phrases/ja.ftl)
    want_eq "messages of $n" 1 \
      "$([ -n "$en" ] && [ "$en" != "$ja" ] && grep -qP '[\x{3040}-\x{30ff}\x{4e00}-\x{9fff}]' <<< "$ja" && echo 1 || echo 0)"
  done
}
goal_G_ER_CI() {
  need gh || return
  local spec sha r
  for spec in "ci.yml push" "agents.yml push" "ci.yml workflow_dispatch"; do
    set -- $spec
    r=
    for sha in $(git log --format=%H -n 30 HEAD); do
      git diff --quiet "$sha" HEAD -- . ':!plans/' || continue
      r=$(gh run list --workflow "$1" --event "$2" --commit "$sha" --limit 1 --json conclusion --jq '.[0].conclusion // empty' 2>/dev/null)
      [ -n "$r" ] && break
    done
    want_eq "$1 $2" success "${r:-none}"
  done
}
goal_G_ER_ALL() {
  local g
  want_ok "lint" scripts/goals.sh --lint
  want_ok "lint goals this plan changes" scripts/goals.sh --local G-CORE-LAYERS G-CORE-ESTIMATES-SEPARATE G-CORE-LANG-ITEMS \
    G-CORE-DIAG-APPEND G-CORE-DIAG-REGISTRY G-REPO-SELFTEST-COVERAGE
  for g in G-ER-SAME G-ER-REASONS G-ER-GOLDEN-ONLY G-ER-NEW-GOLDENS G-ER-GOLDEN-LOCAL G-ER-DEFINITIONS G-ER-C1-END \
           G-ER-PLACE G-ER-FIELDS G-ER-STD-CHECK G-ER-LAYER-LOCAL G-ER-SURFACE G-ER-TEST-FIRST G-ER-DOCS; do
    want_re "$g" '^goal G-ER-[A-Z0-9-]+: pass' "$(scripts/goals.sh "$g" 2>&1 | tail -n 1)"
  done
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
results=""
if [ -n "$job" ]; then
  awk -v j="$job" '$1 == j { f = 1 } END { exit !f }' ci/jobs.txt 2>/dev/null || { echo "unknown CI job: $job" >&2; exit 2; }
  mapfile -t ids < <(awk -v j="$job" '$1 == j { print $2 }' ci/goals.txt)
  local_run=1
  results=out/goals/$job.txt
  mkdir -p out/goals
  : > "$results"
fi
if [ "$lint" -eq 1 ]; then
  mapfile -t ids < <(grep '^G-' scripts/lint.txt)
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
for id in "${ids[@]}"; do
  fn="goal_${id//-/_}"
  if ! declare -F "$fn" >/dev/null; then
    echo "unknown goal: $id" >&2
    exit 2
  fi
  checks=0
  fails=0
  if [ "$summary" -eq 1 ]; then
    run_goal "$id" "$fn" >/dev/null 2>&1
  else
    echo "== $id"
    run_goal "$id" "$fn"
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
exit $status
