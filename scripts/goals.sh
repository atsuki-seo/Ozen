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
if [ -z "$root" ]; then
  root=$(git rev-parse --show-toplevel)
fi
cd "$root" || exit 2

R=plan-start..HEAD
CCFGS="core-gcc-debug-san core-clang-debug-san core-gcc-release core-clang-release"
PLAN=plans/ozen-roadmap.md
RF=refresh-start..HEAD
PLAN_RF=plans/ozen-syntax-refresh.md
RF_N0=363
NOREPLY=146819854+atsuki-seo@users.noreply.github.com
RD=readme-start..readme-end
PLAN_RD=plans/ozen-readme-compact.md
OZ=build/core-gcc-release/ozen
OLD="git show readme-start:README.md"
QC=qc-start..qc-end
PLAN_QC=plans/ozen-quantity-checks.md
FB=fb-start..fb-end
PLAN_FB=plans/ozen-cooking-feedback.md
DS=ds-start..ds-end
PLAN_DS=plans/ozen-dev-setup.md
RC=rc-start..rc-end
MIX=mixture-start..mixture-end
PLAN_RC=plans/ozen-record-checks.md
LR=lr-start..HEAD
PLAN_LR=plans/ozen-language-restructure.md
DOCS_RD="README.md CONTRIBUTING.md cli/README.md core/README.md stdlib/README.md renderers/README.md bindings/README.md spec/README.md site/README.md"

fct_source() {
  local f
  f=$(sed -nE 's/^- File: ([^ ]+\.xlsx)$/\1/p' data/mext-fct-2023/README.md 2>/dev/null | head -n 1)
  printf 'data/mext-fct-2023/source/%s\n' "$f"
}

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

want_ok() {
  local label=$1
  shift
  if "$@" >/dev/null 2>&1; then pass "$label"; else fail "$label: exit $?"; fi
}

last_num() { grep -oE '[0-9]+' <<< "$1" | sed -n "${2}p"; }


goal_G_REPO_SPDX() {
  local out n
  out=$(scripts/check-spdx.sh 2>&1 | tail -n 1)
  want_re "spdx" '^spdx: [0-9]+ files checked, 0 missing, 0 wrong$' "$out"
  n=$(scripts/check-spdx.sh --list | wc -l)
  want_eq "spdx --list count" "$(last_num "$out" 1)" "$n"
}

goal_G_REPO_LICENSE_TEXT() {
  want_ge1 "MIT permission" "$(grep -c 'Permission is hereby granted, free of charge' LICENSE-MIT)"
  want_ge1 "MIT copyright" "$(grep -c 'Copyright (c) 2026 atsuki.seo' LICENSE-MIT)"
  want_eq "MIT placeholders" 0 "$(grep -E '<year>|<copyright holders>' LICENSE-MIT | wc -l)"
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

goal_G_REPO_TOOLS() {
  local out n
  out=$(scripts/check-tools.sh 2>&1 | tail -n 1)
  want_re "tools" '^tools: [0-9]+ checked, 0 mismatched$' "$out"
  n=$(awk '$0 !~ /^[[:space:]]*(#|$)/ && ($3 == "" || $3 == "linux")' toolchain.txt | wc -l)
  want_eq "tools count" "$n" "$(last_num "$out" 1)"
}

goal_G_REPO_SELFTESTS() {
  want_re "selftests" '^selftests: [0-9]+ scripts, 0 without test, 0 failed$' "$(scripts/check-selftests.sh 2>&1 | tail -n 1)"
}

goal_G_REPO_RED_FIRST() {
  local out
  out=$(scripts/check-red-first.sh "$R" 2>&1 | tail -n 1)
  want_re "red-first" '^red-first: [1-9][0-9]* commits, 0 not red$' "$out"
}

goal_G_VOCAB_SOURCES() {
  want_re "sources" '^sources: [0-9]+ primary, [0-9]+ provisional, 0 missing fields, 0 quote mismatches, 0 provisional without search(, 0 pdf in repo)?$' \
    "$(python3 -B tools/vocabcheck/sources.py spec/vocab spec/sources/search-log.yaml 2>&1 | tail -n 1)"
  want_eq "pdf in repo" 0 "$(git ls-files '*.pdf' | wc -l)"
}

goal_G_VOCAB_PRIORWORK() {
  want_re "prior-work" '^prior-work: [0-9]+ elements from 4 sources, 0 unmapped, 0 without page$' \
    "$(python3 -B tools/vocabcheck/priorwork.py spec/notes/prior-work-elements.yaml spec/notes/prior-work.md 2>&1 | tail -n 1)"
}

goal_G_VOCAB_SCHEMA() {
  want_re "schema" '^schema: 11 files, 0 errors$' "$(python3 -B tools/vocabcheck/vocabcheck.py schema 2>&1 | tail -n 1)"
  want_eq "vocab files" "actions.yaml aliases.yaml axes.yaml capabilities.yaml dimensions.yaml dirt.yaml ingredients.yaml sources.yaml traits.yaml units.yaml vessels.yaml " \
    "$(ls spec/vocab | tr '\n' ' ')"
}

goal_G_VOCAB_CHECK() {
  local out st
  out=$(python3 -B tools/vocabcheck/vocabcheck.py check 2>&1)
  st=$?
  want_re "check" '^check: 0 errors' "$(tail -n 1 <<< "$out")"
  want_eq "check exit" 0 "$st"
}

goal_G_VOCAB_LISTS() {
  want_re "lists" '^lists: [0-9]+ listed, 0 missing; values: [0-9]+ checked, 0 mismatched; relations: [0-9]+ listed, 0 mismatched$' \
    "$(python3 -B tools/vocabcheck/vocabcheck.py lists spec/coverage/concept-lists.yaml spec/coverage/concept-relations.yaml 2>&1 | tail -n 1)"
}

goal_G_VOCAB_LISTS_COPY() {
  want_re "copy" '^copy: [0-9]+ identifiers, 0 differences$' \
    "$(python3 -B scripts/check-lists-copy.py $PLAN spec/coverage/concept-lists.yaml 2>&1 | tail -n 1)"
}

goal_G_VOCAB_SAMPLE() {
  local out k
  out=$(python3 -B tools/vocabcheck/vocabcheck.py sample spec/samples/curryRice.yaml 2>&1 | tail -n 1)
  want_re "sample" '^sample: 0 errors; expectations: [0-9]+ checked, 0 failed$' "$out"
  k=$(sed -nE 's/^- Leaves of the sample `expect`, k \(P2-3\): ([0-9]+).*/\1/p' $PLAN | head -n 1)
  want_eq "expectations = k in 9.2" "$k" "$(last_num "$out" 2)"
}

goal_G_VOCAB_TESTS() {
  local out ran counts fx py
  out=$(python3 -B -m unittest discover -s tools -t . -p 'test_*.py' -v 2>&1 | tail -n 3)
  ran=$(sed -nE 's/^Ran ([0-9]+) tests?.*/\1/p' <<< "$out")
  want_re "unittest OK" '^OK' "$(tail -n 1 <<< "$out")"
  counts=$(scripts/check-plan-tests.sh $PLAN 2>/dev/null | grep -E '^golden=')
  fx=$(sed -nE 's/.* fx=([0-9]+).*/\1/p' <<< "$counts")
  py=$(sed -nE 's/.* py=([0-9]+).*/\1/p' <<< "$counts")
  want_eq "Ran = fx + py" "$((fx + py))" "$ran"
}

goal_G_VOCAB_READONLY() {
  local s0 h0 c
  if [ -n "$(git status --porcelain -- spec tools data)" ]; then
    fail "readonly: spec, tools, or data has uncommitted changes before the run"
    return
  fi
  s0=$(git status --porcelain --ignored -- spec tools data)
  h0=$(git ls-files -z | xargs -0 sha256sum | sha256sum)
  for c in schema check; do python3 tools/vocabcheck/vocabcheck.py $c >/dev/null 2>&1; done
  python3 tools/vocabcheck/vocabcheck.py lists spec/coverage/concept-lists.yaml spec/coverage/concept-relations.yaml >/dev/null 2>&1
  python3 tools/vocabcheck/vocabcheck.py sample spec/samples/curryRice.yaml >/dev/null 2>&1
  if [ "$s0" = "$(git status --porcelain --ignored -- spec tools data)" ] && [ "$h0" = "$(git ls-files -z | xargs -0 sha256sum | sha256sum)" ]; then
    pass "readonly: no changes"
  else
    fail "readonly: the checker changed files"
  fi
}

goal_G_VOCAB_FCT() {
  want_re "fct" '^fct: [0-9]+ rows, 0 mismatches; sha256 ok; order ok; refs ok; headers ok$' \
    "$(python3 -B tools/fct/extract.py --check --xlsx "$(fct_source)" 2>&1 | tail -n 1)"
}

goal_G_VOCAB_FCT_STABLE() {
  want_ok "fct extract" python3 -B tools/fct/extract.py --xlsx "$(fct_source)"
  want_eq "fct output unchanged" "" "$(git status --porcelain -- data/mext-fct-2023)"
}

goal_G_VOCAB_EXPECT_INDEPENDENT() {
  want_re "separation" '^separation: [1-9][0-9]* commits, 0 mixed$' \
    "$(scripts/check-commit-separation.sh "$R" '^spec/(fixtures|samples)/' '^tools/vocabcheck/' 2>&1 | tail -n 1)"
}

nofloat() {
  local inc=$1 src=$2 hdrs=$3 f
  if ( for f in $src/*.c; do gcc -std=c2x -O2 -mgeneral-regs-only $inc -c "$f" -o /dev/null || exit 1; done ) >/dev/null 2>&1; then
    pass "nofloat compile"
  else
    fail "nofloat compile"
  fi
  want_eq "float/double tokens" 0 "$(for f in $hdrs; do gcc -x c -fpreprocessed -dD -E -P "$f" 2>/dev/null; done | grep -wE 'float|double' | wc -l)"
}

goal_G_PLAN_TESTS_EXIST() {
  want_re "plan-tests" '^plan-tests: [0-9]+ names, 0 missing$' "$(scripts/check-plan-tests.sh --tree lr-start $PLAN 2>/dev/null | tail -n 1)"
}

goal_G_PLAN_COVERAGE() {
  want_eq "S items without coverage rows" "" \
    "$(diff <(sed -n '/^## 4\./,/^## 5\./p' $PLAN | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
            <(sed -n '/^### 5\.3/,/^## 6\./p' $PLAN | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u))"
  want_eq "handoff items without reason" 0 \
    "$(sed -n '/^## 8\./,/^## 9\./p' $PLAN | grep '^- ' | grep -v 'Reason a command cannot decide:' | wc -l)"
}

skip() { printf 'skip  %s\n' "$1"; }

goal_G_REPO_NOREPLY() {
  local local_email global_email
  want_eq "commit emails" "$NOREPLY " "$(git log --all --format='%ae%n%ce' | sort -u | tr '\n' ' ')"
  local_email=$(git config --local user.email)
  if [ -z "$local_email" ] && [ "${GITHUB_ACTIONS:-}" = true ]; then
    skip "local user.email: none on GitHub Actions"
  else
    want_eq "local user.email" "$NOREPLY" "$local_email"
  fi
  global_email=$(git config --global user.email)
  if [ -z "$global_email" ] || [ "$global_email" = "$NOREPLY" ]; then
    skip "personal email in tracked files: no other global address"
  else
    want_eq "personal email in tracked files" 0 "$(git grep -nF "$global_email" -- . | wc -l)"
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
}

goal_G_CORE_BUILD() {
  want_eq "core-build" "core-build: 4 configs, 0 failed" "$(scripts/build-core.sh 2>&1 | tail -n 1)"
}

goal_G_CORE_FLAGS() {
  local c
  for c in $CCFGS; do
    want_re "flags $c" '^flags: [0-9]+ files, 0 missing$' \
      "$(python3 -B scripts/check-flags.py --std-gcc c2x --std-clang c23 --extra -Wswitch-enum build/$c/compile_commands.json 2>&1 | tail -n 1)"
  done
}

goal_G_CORE_C23_SUBSET() {
  want_re "c23" '^c23: 12 allowed probes ok on [0-9]+ toolchains, 0 banned uses$' "$(scripts/check-c23-subset.sh core/src cli/src 2>&1 | tail -n 1)"
}

goal_G_CORE_UNIT() {
  local c n
  n=$(ctest --test-dir build/core-gcc-debug-san -N 2>/dev/null | sed -nE 's/^Total Tests: ([0-9]+)$/\1/p')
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
  for c in $CCFGS; do
    want_eq "golden $c" "golden: $n passed, 0 failed, 0 timed out" "$(scripts/run-golden.sh "build/$c/ozen" tests/golden 2>&1 | tail -n 1)"
  done
}

goal_G_CORE_GRAMMAR() {
  want_re "grammar" '^grammar: [0-9]+ rules, 0 not covered$' \
    "$(python3 -B scripts/check-grammar-coverage.py --ozen build/core-gcc-release/ozen core/grammar.ebnf tests/golden 2>&1 | tail -n 1)"
}

goal_G_CORE_PURE() {
  want_eq "pure" "pure: 0 disallowed symbols, 0 disallowed includes" \
    "$(scripts/check-pure.sh core/src build/core-gcc-release/libozen.a build/core-clang-release/libozen.a 2>&1 | tail -n 1)"
}

goal_G_CORE_NOGLOBAL() {
  want_re "noglobal" '^noglobal: [0-9]+ objects, 0 writable sections$' \
    "$(python3 -B scripts/check-noglobal.py build/core-gcc-release/libozen.a build/core-clang-release/libozen.a 2>&1 | tail -n 1)"
}

goal_G_CORE_NOFLOAT() {
  nofloat "-Icore/include -Icore/src" core/src "core/src/*.c core/src/*.h core/include/*.h"
}

goal_G_CORE_NOINT128() {
  want_eq "int128" 0 "$(git grep -nwE '__int128|__uint128_t|_BitInt' -- core cli | wc -l)"
}

goal_G_CORE_ARENA_ACCESS() {
  want_eq "arena structs outside arena.c" 0 "$(git grep -nE 'struct ozni_arena[a-z_]*[[:space:]]*\{' -- core ':!core/src/arena.c' | wc -l)"
  want_eq "index static_assert" 1 "$(git grep -cF 'static_assert(sizeof(ozni_index) == 4' -- core/src/arena.h | sed 's/.*://')"
}

goal_G_CORE_OOM() {
  want_re "oom" '^oom: [0-9]+ files, [0-9]+ points, 0 failures$' "$(build/core-gcc-debug-san/ozen_oom_test tests/golden/*/*.ozen 2>&1 | tail -n 1)"
}

goal_G_CORE_DIAG_REGISTRY() {
  local out n
  out=$(scripts/check-diag-registry.sh 2>&1 | tail -n 1)
  want_re "diag" '^diag: [0-9]+ codes, 0 duplicate codes, 0 duplicate names, 0 bad codes, 0 unlisted, 0 unused$' "$out"
  n=$(grep -cvE '^[[:space:]]*(#|$)' core/tests/diag-names.txt)
  want_eq "diag codes = names" "$n" "$(last_num "$out" 1)"
}

goal_G_CORE_DIAG_APPEND() {
  want_eq "deleted registry lines" 0 "$(git log --format= -p "$R" -- core/src/diag_codes.def | grep -E '^-[^-]' | wc -l)"
  want_ge1 "registry commits" "$(git rev-list --count "$R" -- core/src/diag_codes.def)"
}

goal_G_CORE_STD_EMBED() {
  want_ok "embedded std = stdlib" cmp <(build/core-gcc-release/ozen debug embedded-std) <(scripts/concat-std.sh stdlib)
}

goal_G_CORE_PROPS() {
  local t
  for t in reindent split_merge meta_ignored monotonic display_only ir_invariant std_copy bundle_roundtrip; do
    want_re "prop $t" "^$t: [0-9]+ cases, 0 (differences|decreases)$" "$(python3 -B tests/props/$t.py --ozen build/core-gcc-release/ozen 2>&1 | tail -n 1)"
  done
}

goal_G_CORE_DETERMINISM() {
  local c
  want_eq "digests" 1 "$(for c in $CCFGS; do scripts/digest.sh "build/$c/ozen" tests/golden samples; scripts/digest.sh "build/$c/ozen" tests/golden samples; done | sort -u | wc -l)"
}

goal_G_CORE_FUZZ() {
  local out
  out=$(scripts/fuzz-core.sh 600 2>&1 | grep -E '^fuzz-')
  want_re "fuzz-core" '^fuzz-[a-z]+: [1-9][0-9]* execs in ([6-9][0-9]{2}|[0-9]{4,}) s, 0 crashes, 0 leaks, 0 timeouts$' "$out"
  want_eq "fuzz artifacts" 0 "$(ls build/fuzz-core/artifacts 2>/dev/null | wc -l)"
}

goal_G_TYPE_SEVERITY_TABLE() {
  want_re "severity" '^severity: [0-9]+ examples, 0 mismatched; categories: [0-9]+ examples, 0 mismatched$' \
    "$(python3 -B scripts/check-severity-table.py ${SEVERITY_PHASE:+--phase $SEVERITY_PHASE} core/tests/severity-examples.txt core/src/diag_codes.def stdlib 2>&1 | tail -n 1)"
}

definitions() {
  build/core-gcc-release/ozen debug definitions > build/definitions.json
}

goal_G_STD_LISTS() {
  definitions
  want_re "lists" '^lists: [0-9]+ listed, 0 missing; values: [0-9]+ checked, 0 mismatched; relations: [0-9]+ listed, 0 mismatched$' \
    "$(python3 -B tools/stdcheck/lists.py spec/coverage/concept-lists.yaml spec/coverage/concept-relations.yaml build/definitions.json 2>&1 | tail -n 1)"
}

goal_G_STD_STATIC() {
  definitions
  want_re "std-static" '^std-static: [0-9]+ definitions, 0 naming, 0 provisional-point, 0 fct-inline, 0 capability-unprovided$' \
    "$(python3 -B tools/stdcheck/static.py build/definitions.json 2>&1 | tail -n 1)"
}

goal_G_STD_PROVENANCE() {
  definitions
  want_re "provenance" '^provenance: [0-9]+ values, 0 without source$' "$(python3 -B tools/stdcheck/provenance.py build/definitions.json 2>&1 | tail -n 1)"
}

goal_G_STD_SOURCES() {
  definitions
  want_re "sources" '^sources: .*0 missing fields, 0 quote mismatches, 0 provisional without search' \
    "$(python3 -B tools/stdcheck/sources.py build/definitions.json stdlib/sources.ozen spec/sources/search-log.yaml 2>&1 | tail -n 1)"
}

goal_G_STD_PHRASES() {
  definitions
  want_re "phrases" '^phrases: [0-9]+ keys, 0 missing in ja, 0 missing in en, 0 unknown args$' \
    "$(node renderers/tools/phrases-check.mjs build/definitions.json phrases 2>&1 | tail -n 1)"
}

goal_G_SCHED_CHECK() {
  scripts/collect-schedules.sh build/core-gcc-release/ozen tests/golden build/results/schedules >/dev/null
  want_re "schedcheck" '^schedcheck: [1-9][0-9]* schedules, 0 violations$' "$(python3 -B tools/schedcheck/schedcheck.py build/results/schedules/*.json 2>&1 | tail -n 1)"
}

goal_G_API_EXPORTS() {
  want_eq "exports" "recipe_build recipe_default_config recipe_free_string " \
    "$(nm -g --defined-only build/core-gcc-release/libozen.a | awk 'NF==3{print $3}' | grep -v '^ozni_' | sort -u | tr '\n' ' ')"
}

goal_G_API_HEADER() {
  local cc std
  for cc in gcc clang; do
    for std in c17 c23; do
      [ $cc = gcc ] && [ $std = c23 ] && std=c2x
      want_ok "header $cc -std=$std" $cc -std=$std -pedantic-errors -Werror -fsyntax-only -x c core/include/ozen.h
    done
  done
}

goal_G_API_SCHEMA() {
  scripts/run-golden.sh build/core-gcc-release/ozen tests/golden --json build/results/json >/dev/null 2>&1
  want_re "json" '^json: [1-9][0-9]* files, 0 invalid$' "$(python3 -B tools/jsoncheck/validate.py schemas build/results/json 2>&1 | tail -n 1)"
}

goal_G_API_SARIF() {
  scripts/run-golden.sh build/core-gcc-release/ozen tests/golden --sarif build/results/sarif >/dev/null 2>&1
  want_re "sarif" '^sarif: [1-9][0-9]* files, 0 invalid$' \
    "$(python3 -B tools/jsoncheck/validate.py --schema schemas/vendor/sarif-2.1.0.json build/results/sarif 2>&1 | tail -n 1)"
}

goal_G_CLI_TESTS() {
  want_re "cli" '^cli: [1-9][0-9]* cases, 0 failed$' "$(scripts/run-cli-tests.sh build/core-gcc-release/ozen tests/cli 2>&1 | tail -n 1)"
}

goal_G_PLAT_LINUX() {
  want_eq "dynamic symbols" "recipe_build recipe_default_config recipe_free_string " \
    "$(nm -D --defined-only build/core-gcc-release/libozen.so | awk 'NF==3{print $3}' | grep -vE '^(_init|_fini)$' | sort | tr '\n' ' ')"
  want_re "swift" '^swift: [1-9][0-9]* inputs, 0 mismatches$' "$(bindings/linux/swift-test.sh build/core-gcc-release 2>&1 | tail -n 1)"
  want_re "jni" '^jni: [1-9][0-9]* inputs, 0 mismatches$' "$(bindings/android/jvm-test.sh build/core-gcc-release 2>&1 | tail -n 1)"
}

goal_G_PLAT_WASM() {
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
  local runs sha id jobs j ok
  runs=$(gh run list --workflow ci.yml -L 200 --json databaseId,headSha,status \
    -q '.[] | select(.status == "completed") | .headSha + " " + (.databaseId | tostring)' 2>/dev/null)
  for sha in $(ci_covering); do
    for id in $(awk -v s="$sha" '$1 == s { print $2 }' <<< "$runs"); do
      jobs=$(gh run view "$id" --json jobs -q '.jobs[] | .name + " " + .conclusion' 2>/dev/null)
      ok=1
      for j in "$@"; do
        grep -qx "$j success" <<< "$jobs" || { ok=0; break; }
      done
      [ "$ok" -eq 1 ] && { echo "$id"; return; }
    done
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

goal_G_PLAT_IOS() {
  local id
  id=$(ci_job_run ios)
  want_ge1 "ios run covering HEAD" "${id:-none}"
  want_eq "ios digest" "$(scripts/digest.sh build/core-gcc-release/ozen tests/golden samples)" "$(cat "$(ci_artifact "$id" digest-ios)/digest.txt" 2>/dev/null)"
  want_eq "xcframework slices" 3 "$(unzip -l "$(ci_artifact "$id" xcframework)/Ozen.xcframework.zip" | grep -oE '(ios-arm64-simulator|ios-arm64|macos-arm64_x86_64)/' | sort -u | wc -l)"
  want_re "swift macos" '^swift: [1-9][0-9]* inputs, 0 mismatches$' "$(cat "$(ci_artifact "$id" swift-macos)/result.txt" 2>/dev/null)"
}

goal_G_PLAT_ANDROID() {
  local id
  id=$(ci_job_run android)
  want_ge1 "android run covering HEAD" "${id:-none}"
  want_eq "android digest" "$(scripts/digest.sh build/core-gcc-release/ozen tests/golden samples)" "$(cat "$(ci_artifact "$id" digest-android)/digest.txt" 2>/dev/null)"
  want_eq "android ABIs" "arm64-v8a armeabi-v7a x86 x86_64 " \
    "$(find "$(ci_artifact "$id" android-libs)" -name libozen.so | sed 's#.*/android-libs/##; s#/libozen.so##' | sort | tr '\n' ' ')"
}

goal_G_PLAT_CI() {
  local id
  id=$(ci_job_run $(cat ci/jobs.txt))
  want_ge1 "run of every job covering HEAD" "${id:-none}"
  want_eq "ci jobs" "" "$(diff <(gh run view "$id" --json jobs -q '.jobs[] | .name + " " + .conclusion' | sort) <(sed 's/$/ success/' ci/jobs.txt | sort))"
}

goal_G_REPO_TOOLS_CI() {
  local id j
  id=$(ci_job_run $(cat ci/jobs.txt))
  want_ge1 "run of every job covering HEAD" "${id:-none}"
  for j in $(cat ci/jobs.txt); do ci_artifact "$id" "tools-$j" >/dev/null; done
  want_re "ci-tools" '^ci-tools: [1-9][0-9]* jobs, 0 mismatched$' "$(python3 -B scripts/check-ci-tools.py toolchain.txt build/ci/$id/tools-*/tools.txt 2>&1 | tail -n 1)"
}

goal_G_SAMPLE_CHECK() {
  want_re "samples" '^samples: [1-9][0-9]* samples, [0-9]+ expectations, 0 failed$' \
    "$(python3 -B tests/samples/check.py --ozen build/core-gcc-release/ozen --save build/results/json/samples samples 2>&1 | tail -n 1)"
}

goal_G_REND_TESTS() {
  local out pass_n rtest
  out=$(node --test --test-reporter=tap 'renderers/test/*.test.mjs' 2>&1 | grep -E '^# (pass|fail)')
  want_eq "renderer failures" "# fail 0" "$(grep '^# fail' <<< "$out")"
  pass_n=$(sed -nE 's/^# pass ([0-9]+)$/\1/p' <<< "$out")
  rtest=$(scripts/check-plan-tests.sh $PLAN 2>/dev/null | sed -nE 's/.* rtest=([0-9]+).*/\1/p')
  if [[ $pass_n =~ ^[0-9]+$ ]] && [ "$pass_n" -ge "${rtest:-0}" ]; then pass "renderer pass >= rtest: $pass_n"; else fail "renderer pass '$pass_n' < rtest '$rtest'"; fi
}

goal_G_REND_SELFCONTAINED() {
  want_re "selfcontained" '^selfcontained: [1-9][0-9]* files, 0 external references$' "$(python3 -B tools/htmlcheck/selfcontained.py build/results/html 2>&1 | tail -n 1)"
}

goal_G_REND_BROWSER_SAFE() {
  want_eq "node-only references" 0 \
    "$(git grep -nE "from ['\"](node:[^'\"]*|fs|path|process|child_process|os)(/[^'\"]*)?['\"]|import\\(['\"](node:|fs|path|os)|require\\(|\\bprocess\\." -- renderers/lib | wc -l)"
  want_re "browser" '^browser: [1-9][0-9]* inputs, 0 mismatches$' "$(renderers/tools/browser-test.sh 2>&1 | tail -n 1)"
}

goal_G_REND_VENDOR() {
  want_ok "fluent license" test -f renderers/vendor/fluent-bundle/LICENSE
  want_re "vendor" '^vendor: [1-9][0-9]* files, 0 mismatched$' "$(python3 -B tools/vendorcheck.py renderers/vendor/README.md schemas/vendor/README.md 2>&1 | tail -n 1)"
}

goal_G_REND_HTML() {
  want_re "html" '^html: [0-9]+ files, 0 not well-formed; gantt: [0-9]+ charts, 0 overlaps, 0 out of bounds; form: [0-9]+ inputs, 0 without label, 0 quantity without unit$' \
    "$(python3 -B tools/htmlcheck/htmlcheck.py build/results/html 2>&1 | tail -n 1)"
}

goal_G_REND_PHRASES_RENDER() {
  want_re "render-phrases" '^render-phrases: [1-9][0-9]* samples × 2 languages, 0 fallbacks, 0 fluent errors, 0 unresolved, 0 identifiers$' \
    "$(node renderers/tools/render-all.mjs --langs ja,en build/results/json 2>&1 | tail -n 1)"
}

goal_G_SAMPLE_STD_ONLY() {
  want_eq "declarations in samples" 0 \
    "$(git grep -nE '^[[:space:]]*(local[[:space:]]+)?(ingredient|action|unit|kind|vessel|dirt|trait)[[:space:]]' -- samples | wc -l)"
}

goal_G_BUNDLE_STABLE() {
  want_ok "bundle twice identical" sh -c 'build/core-gcc-release/ozen bundle samples/menuD --output build/b1.ozen && build/core-gcc-release/ozen bundle samples/menuD --output build/b2.ozen && cmp build/b1.ozen build/b2.ozen'
  want_eq "order-by-name golden" "golden: 1 passed, 0 failed, 0 timed out" \
    "$(scripts/run-golden.sh build/core-gcc-release/ozen tests/golden --only bundle/order-by-name 2>&1 | tail -n 1)"
}

not_yet() { fail "$1: script added in $2"; }

goal_G_RF_DECISIONS() {
  want_eq "decided" 17 "$(grep -c '^### D[0-9]*\. .*\[decided\]' $PLAN_RF)"
  want_eq "undecided" 0 "$(grep -c '^### D[0-9]*\. .*\[open\]' $PLAN_RF)"
  want_eq "decision lines" 17 "$(grep -c '^- \*\*Decision:' $PLAN_RF)"
}

goal_G_RF_COVERAGE() {
  want_eq "S items without coverage rows" "" \
    "$(diff <(sed -n '/^## 4\./,/^## 5\./p' $PLAN_RF | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
            <(sed -n '/^### 5\.3/,/^## 6\./p' $PLAN_RF | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u))"
  want_eq "handoff items without reason" 0 \
    "$(sed -n '/^## 8\./,/^## 9\./p' $PLAN_RF | grep '^- ' | grep -v 'Reason a command cannot decide:' | wc -l)"
}

goal_G_RF_PLAN_TESTS() {
  local out m
  want_re "plan-tests" '^plan-tests: [0-9]+ names, 0 missing$' "$(scripts/check-plan-tests.sh --tree lr-start $PLAN_RF 2>/dev/null | tail -n 1)"
  out=$(scripts/check-plan-tests.sh --mutations $PLAN_RF 2>/dev/null | tail -n 1)
  m=$(last_num "$out" 1)
  want_eq "mutations" "mutations: $m rows, $m recorded" "$out"
}

goal_G_RF_TAGS() {
  local t
  want_eq "tags" 4 "$(for t in refresh-start proto-final rewrite-start rewrite-end; do git rev-parse -q --verify "refs/tags/$t" >/dev/null && echo ok; done | wc -l)"
}

goal_G_RF_PROTO_GONE() {
  want_eq "tracked prototype files" 0 "$(git ls-files proto .github/workflows/ios-proto.yml | wc -l)"
  want_eq "proto-final is the parent of the deletion" same \
    "$([ "$(git rev-parse -q --verify proto-final^{commit})" = "$(git rev-parse -q --verify "$(git log --diff-filter=D --format=%H -1 -- proto)^")" ] && echo same)"
  want_eq "prototype paths in moved goals" 0 \
    "$(sed -n '/^goal_G_CORE_\(FLAGS\|PURE\|NOGLOBAL\|DIAG_REGISTRY\)()/,/^}/p' scripts/goals.sh | grep -c 'prot[o]/')"
  want_ge1 "proto-final in report header" "$(sed -n '1,10p' docs/prototype-report.md | grep -c 'proto-final')"
  want_eq "prototype paths in scripts and .github" 0 \
    "$(git grep -nE '(^|[^-a-z])prot[o]/' -- scripts .github ':!scripts/check-red-first.sh' | wc -l)"
}

goal_G_RF_NO_PROTO_GOALS() {
  want_eq "G-PROTO goals" 0 "$(all_ids | grep -c '^G-PROTO-')"
}

goal_G_RF_README_NO_PROTO() {
  want_eq "prototype section" 0 "$(grep -c '^## Evaluator prototype' README.md)"
}

goal_G_RF_README_EXAMPLE() {
  want_re "readme" '^readme: [1-9][0-9]* examples, 0 mismatches$' \
    "$(scripts/check-readme-example.sh --readme README.md --ozen build/core-gcc-release/ozen 2>&1 | tail -n 1)"
}

goal_G_RF_README_PIPE() {
  want_ge1 "pipes in README examples" "$(sed -n '/^```ozen/,/^```/p' README.md | grep -c '|>')"
}

goal_G_RF_NO_EMPTY_PARENS() {
  want_re "empty parens" '^empty-parens: [0-9]+ sources, 0 found, 0 unlisted exceptions$' \
    "$(python3 -B scripts/check-test-names.py --empty-parens --exceptions scripts/empty-parens-exceptions.txt \
      tests core/tests/unit bindings/inputs renderers/test/inputs README.md 2>/dev/null | tail -n 1)"
}

goal_G_RF_CONCEPT_PARENS() {
  want_eq "empty parens in concept" 0 \
    "$(sed -n '/^```/,/^```/p' docs/concept.md | grep -cE '\b(recipe|menu) +[A-Za-z_][A-Za-z0-9_]* *\( *\)|\bmake +[A-Za-z_.]+ *\( *\)')"
}

goal_G_RF_FUZZ_DICT() {
  local w
  for w in '"|>"' '"per"' '"serving"'; do
    want_eq "fuzz dict $w" 1 "$(grep -cxF "$w" core/fuzz/ozen.dict)"
  done
}

goal_G_RF_STD_PREHEAT() {
  local out
  out=$(python3 -B scripts/check-std-preheat.py --ozen build/core-gcc-release/ozen 2>/dev/null | tail -n 1)
  want_ge1 "oven kinds" "$(sed -nE 's/^oven kinds: ([0-9]+), with preheatTime: [0-9]+$/\1/p' <<< "$out")"
  want_eq "oven kinds with preheatTime" "$(sed -nE 's/^oven kinds: ([0-9]+), .*/\1/p' <<< "$out")" \
    "$(sed -nE 's/^oven kinds: [0-9]+, with preheatTime: ([0-9]+)$/\1/p' <<< "$out")"
}

goal_G_RF_SAMPLES_UNUSED() {
  local s out ozen=$PWD/build/core-gcc-release/ozen
  out=$(for s in samples/*/; do (cd "$s" && "$ozen" check --format json 2>/dev/null); echo; done)
  want_eq "samples checked" "$(ls -d samples/*/ | wc -l)" "$(grep -c '"schemaVersion"' <<< "$out")"
  want_eq "unusedValue in samples" 0 "$(grep -o '"name":"unusedValue"' <<< "$out" | wc -l)"
}

goal_G_RF_NAMES() {
  want_re "names" '^names: [0-9]+ declarations, [0-9]+ bindings, 0 one-letter, 0 unlisted exceptions$' \
    "$(python3 -B scripts/check-test-names.py --exceptions scripts/test-names-exceptions.txt \
      tests core/tests/unit bindings/inputs 2>/dev/null | tail -n 1)"
}

goal_G_RF_PATHS() {
  want_eq "added, deleted or renamed goldens" 0 \
    "$(git diff --name-status --no-renames rewrite-start..rewrite-end -- tests/golden 2>&1 | grep -v '^M' | wc -l)"
}

goal_G_RF_TYPEARGS_STABLE() {
  want_ok "typeargs unchanged" git diff --exit-code refresh-start rewrite-start -- tests/golden/typeargs tests/golden/decl/alias.out
}

goal_G_RF_SEPARATION() {
  want_re "separation" '^separation: [1-9][0-9]* commits, 0 mixed$' \
    "$(scripts/check-commit-separation.sh "$RF" '^tests/golden/.*\.out$' '^(core/src|core/include|cli/src|stdlib|phrases|schemas|tools/schedcheck|renderers/lib)/' "$MIX" 2>&1 | tail -n 1)"
}

rewrite_head() {
  if git rev-parse -q --verify refs/tags/rewrite-end >/dev/null; then echo rewrite-end; else echo HEAD; fi
}

goal_G_RF_EQUIVALENCE() {
  want_re "equivalence" \
    '^equivalence: [0-9]+ rewritten, 0 changed results, [0-9]+ changed steps; records: [0-9]+ roadmap rows, 0 missing$' \
    "$(python3 -B scripts/check-rewrite-equivalence.py --base rewrite-start --head "$(rewrite_head)" \
      --records "$PLAN_RF" tests/golden 2>/dev/null | tail -n 1)"
}

goal_G_RF_SAMPLES_PIPE() {
  want_re "samples pipe" '^samples-pipe: [1-9][0-9]* samples, 0 without pipe, 0 unlisted exceptions$' \
    "$(python3 -B scripts/check-test-names.py --samples-pipe --exceptions scripts/samples-pipe-exceptions.txt samples 2>/dev/null | tail -n 1)"
}

goal_G_RF_SAMPLES_SAME() {
  want_re "samples same" '^samples-same: [1-9][0-9]* samples, 0 changed ir, 0 changed schedules, 0 changed renders$' \
    "$(python3 -B scripts/check-rewrite-equivalence.py --base rewrite-start --head "$(rewrite_head)" --samples samples 2>/dev/null | tail -n 1)"
}

goal_G_RF_SAMPLES_EXPECT() {
  want_ok "sample expectations unchanged" git diff --exit-code rewrite-start rewrite-end -- 'samples/*/expect.yaml' renderers/test
}

goal_G_RF_LIMIT_PAIRS() {
  want_re "limit pairs" '^limit-pairs: [1-9][0-9]* pairs, 0 not exact$' \
    "$(python3 -B scripts/check-limit-pairs.py --ozen build/core-gcc-release/ozen tests/golden 2>/dev/null | tail -n 1)"
}

tag_goldens() {
  local t
  t=$(mktemp -d)
  git archive "$1" "$2" | tar -x -C "$t"
  (cd "$t" && "$root/scripts/golden-entries.sh" "$2")
  rm -rf "$t"
}

readme_start_goldens() {
  tag_goldens readme-start tests/golden
}

goal_G_RF_GOLDEN_COUNT() {
  local entries e
  entries=$(readme_start_goldens)
  want_eq "golden entries at readme-start" $((RF_N0 + 85)) "$(grep -c . <<< "$entries")"
  want_eq "readme-start goldens missing at lr-start" 0 \
    "$(while IFS= read -r e; do [ -n "$e" ] && ! git cat-file -e "lr-start:$e" 2>/dev/null && echo "$e"; done <<< "$entries" | wc -l)"
}

goal_G_RF_CONCEPT() {
  local syntax severity
  syntax=$(sed -n '/^### 4\.4/,/^### 4\.5/p' docs/concept.md)
  severity=$(sed -n '/^### 6\.1/,/^## 7\./p' docs/concept.md)
  want_ge1 "concept 4.4 pipe" "$(grep -c '|>' <<< "$syntax")"
  want_ge1 "concept 4.4 per serving" "$(grep -c 'per serving' <<< "$syntax")"
  want_ge1 "concept 4.4 omitted parentheses" "$(grep -c 'omit `()`' <<< "$syntax")"
  want_ge1 "concept 4.1 unusedValue" "$(sed -n '/^### 4\.1/,/^### 4\.2/p' docs/concept.md | grep -c 'unusedValue')"
  want_ge1 "concept 4.2 preheat" "$(sed -n '/^### 4\.2/,/^### 4\.3/p' docs/concept.md | grep -c 'preheat')"
  want_ge1 "concept 4.5 useWithin" "$(sed -n '/^### 4\.5/,/^### 4\.6/p' docs/concept.md | grep -c 'useWithin')"
  want_eq "concept 6.1 warnings" 2 "$(grep '^| Warning' <<< "$severity" | grep -oE 'unusedValue|useWithinMissed' | sort -u | wc -l)"
  want_eq "concept 6.1 errors" 1 "$(grep '^| Error' <<< "$severity" | grep -c 'servingsUnknown')"
}

goal_G_RF_CLAUDEMD() {
  want_ge1 "plan named in CLAUDE.md" "$(grep -c 'plans/ozen-syntax-refresh.md' CLAUDE.md)"
}

goal_G_RF_CI_NO_PROTO() {
  want_eq "ios-proto runs on HEAD" 0 \
    "$(gh run list --workflow ios-proto.yml --commit "$(git rev-parse HEAD)" --json databaseId --jq length 2>&1)"
}

goal_G_RF_AUDIT() {
  want_ge1 "audit records" "$(grep -cE '^- Coverage audit: [0-9]+ findings, [0-9]+ taken' $PLAN_RF)"
}

rd_sec() { awk -v h="## $1" '/^```/{f=!f} !f&&$0==h{s=1;next} s&&!f&&/^## /{exit} s' README.md; }
rd_blk() { awk -v r="$1" '$0==r{s=1;next} s&&/^```text$/{t=1;next} t&&/^```$/{exit} t'; }
rd_example() { awk '/^```ozen$/{f=1;next} f&&/^```$/{f=0} f' README.md; }

goal_G_RD_DECISIONS() {
  want_eq "decided" 12 "$(grep -c '^### D[0-9]*\. .*\[decided\]' $PLAN_RD)"
  want_eq "undecided" 0 "$(grep -c '^### D[0-9]*\. .*\[open\]' $PLAN_RD)"
  want_eq "decision lines" 12 "$(grep -c '^- \*\*Decision:' $PLAN_RD)"
}

goal_G_RD_COVERAGE() {
  want_eq "S items without coverage rows" "" \
    "$(diff <(sed -n '/^## 4\./,/^## 5\./p' $PLAN_RD | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
            <(sed -n '/^### 5\.3/,/^## 6\./p' $PLAN_RD | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u))"
  want_eq "handoff items without reason" 0 \
    "$(sed -n '/^## 8\./,/^## 9\./p' $PLAN_RD | grep '^- ' | grep -v 'Reason a command cannot decide:' | wc -l)"
}

goal_G_RD_PLAN_TESTS() {
  local out m
  out=$(scripts/check-plan-tests.sh --mutations $PLAN_RD 2>/dev/null | tail -n 1)
  m=$(last_num "$out" 1)
  want_eq "mutations" "mutations: $m rows, $m recorded" "$out"
}

goal_G_RD_HEADINGS() {
  want_eq "README headings" "Build Documentation License " \
    "$(awk '/^```/{f=!f;next} !f&&/^## /{sub(/^## /,"");printf "%s ",$0}' README.md)"
}

goal_G_RD_NO_MOVED() {
  local t
  want_eq "level-3 headings outside code" 0 "$(awk '/^```/{f=!f;next} !f&&/^### /' README.md | wc -l)"
  want_eq "plain code blocks" 0 "$(awk '/^```/{ if(!f){f=1; if($0=="```") n++} else f=0 } END{print n+0}' README.md)"
  want_eq "moved terms in README" 0 \
    "$(for t in 'ozen debug' 'ozen bundle' 'ozen unbundle' 'provisionalValue' 'vocabcheck' 'XCFramework' 'DotGothic16' \
         'recipe_build' 'Gantt' 'run-golden'; do
         grep -qF -- "$t" README.md && echo "$t"
       done | wc -l)"
}

goal_G_RD_NO_PLAN_LINKS() {
  want_eq "links into docs/ or plans/" 0 \
    "$(grep -cE '\]\((https://github\.com/atsuki-seo/Ozen/(blob|tree)/[^/)]+/|\./|\.\./|/)?(docs|plans)(/|\)|#)' README.md)"
  want_eq "design and plan file names" 0 \
    "$(grep -cE 'docs/concept\.md|docs/prototype-report\.md|plans/ozen-[a-z-]+\.md' README.md)"
  want_eq "repository URLs into docs/ or plans/" 0 \
    "$(grep -cE 'atsuki-seo/Ozen/(blob|tree)/[^/ )>]+/(docs|plans)\b' README.md)"
  want_eq "reference links into docs/ or plans/" 0 \
    "$(grep -cE '^ *\[[^]]+\]: *(\./|/)?(docs|plans)(/| |$)' README.md)"
}

goal_G_RD_NO_OZENDATE() {
  want_eq "Ozendate lines" 0 "$(grep -sh 'Ozendate' $DOCS_RD | wc -l)"
}

goal_G_RD_INTRO() {
  local intro t
  intro=$(awk 'NR==1{next} /^$/{if(p)exit; next} {p=1; print}' README.md | tr '\n' ' ')
  for t in 'a language and compiler for cooking procedures' 'dimension types' 'state types' 'linear types' 'schedule'; do
    want_ge1 "intro: $t" "$(grep -cF -- "$t" <<< "$intro")"
  done
  want_ge1 "intro: IR" "$(grep -cw 'IR' <<< "$intro")"
  want_re "intro sentences" '^[23]$' "$(grep -oE '[.!?]( |$)' <<< "$intro" | wc -l)"
}

goal_G_RD_EXAMPLE() {
  local ex build
  want_eq "ozen blocks" 1 "$(grep -c '^```ozen$' README.md)"
  want_eq "recipe soup" 1 "$(grep -c '^recipe soup' README.md)"
  want_eq "render run line" 1 "$(grep -cxF '<!-- run: ozen render --kind recipe --lang en soup.ozen -->' README.md)"
  ex=$(grep -n '^```ozen$' README.md | head -n 1 | cut -d: -f1)
  build=$(grep -n '^## Build$' README.md | cut -d: -f1)
  want_eq "example before Build" before "$([ "$ex" -lt "$build" ] 2>/dev/null && echo before)"
  want_eq "readme" "readme: 1 examples, 0 mismatches" \
    "$(scripts/check-readme-example.sh --readme README.md --ozen $OZ 2>&1 | tail -n 1)"
}

goal_G_RD_PIPE_ALL() {
  want_eq "let lines without pipe" 0 \
    "$(rd_example | grep -E '^ *let [A-Za-z]+ = [a-z]+ ' | grep -v '= make ' | grep -vc '|>')"
  want_eq "let lines with a call on a name" 0 \
    "$(rd_example | grep -cE '^ *let [A-Za-z]+ = [a-z]+\([A-Za-z]+[(,]')"
  want_eq "let lines not starting with an ingredient pipe" 0 \
    "$(rd_example | grep -E '^ *let [A-Za-z0-9_]+ = ' | grep -vE '= (make |simmer\()' | grep -vEc '= [a-z][A-Za-z0-9_]* \|>')"
  want_re "pipes" '^([2-9]|[1-9][0-9]+)$' "$(rd_example | grep -o '|>' | wc -l)"
}

goal_G_RD_RENDER_SAME() {
  local new='<!-- run: ozen render --kind recipe --lang en soup.ozen -->'
  want_eq "render differs from the old README" "" \
    "$(diff <($OLD | rd_blk '<!-- run: ozen render --kind recipe --lang en --entry lunch soup.ozen -->' | grep -vE '^(# |4\. )') \
            <(rd_blk "$new" < README.md | grep -v '^# '))"
  want_re "render lines" '^([5-9]|[1-9][0-9]+)$' "$(rd_blk "$new" < README.md | wc -l)"
  want_eq "renderers example differs from the README" "" \
    "$(diff <(rd_blk "$new" < README.md) <(rd_blk "$new" < renderers/README.md))"
  want_eq "renderers recipe differs from the README" "" \
    "$(diff <(rd_example) <(awk '/^```ozen$/{f=1;next} f&&/^```$/{f=0} f' renderers/README.md))"
}

goal_G_RD_BUILD() {
  local b
  b=$(rd_sec Build)
  want_ge1 "build command" "$(grep -cF 'scripts/build-core.sh --only core-gcc-release' <<< "$b")"
  want_ge1 "build config exists" "$(grep -cF 'core-gcc-release' scripts/build-core.sh)"
  want_ge1 "toolchain link" "$(grep -cF '](toolchain.txt)' <<< "$b")"
  want_ge1 "node" "$(grep -cw 'node' <<< "$b")"
}

goal_G_RD_BUILD_RUN() {
  want_eq "core build" "core-build: 1 configs, 0 failed" \
    "$(scripts/build-core.sh --only core-gcc-release 2>&1 | tail -n 1)"
}

goal_G_RD_DOC_LINKS() {
  local d p
  d=$(rd_sec Documentation)
  want_eq "documents without a link" 0 \
    "$(for p in CONTRIBUTING.md cli/README.md core/README.md stdlib/README.md renderers/README.md bindings/README.md spec/README.md site/README.md; do
         grep -qF "]($p)" <<< "$d" || echo "$p"
       done | wc -l)"
  want_ge1 "introduction page link" "$(grep -cF '](https://atsuki-seo.github.io/Ozen/)' <<< "$d")"
}

goal_G_RD_LICENSE() {
  local lic l p
  lic=$(rd_sec License)
  want_eq "old license table rows" 8 "$($OLD | grep -c '^| ')"
  want_eq "license table rows missing" 0 \
    "$($OLD | grep '^| ' | while IFS= read -r l; do grep -qxF -- "$l" <<< "$lic" || echo "$l"; done | wc -l)"
  want_eq "output rights sentence" 1 \
    "$(grep -cF 'Recipes you write in Ozen and the schedules and IR the compiler produces are yours; the Ozen licenses do not apply to them.' <<< "$lic")"
  want_eq "license file links missing" 0 \
    "$(for p in LICENSE-MIT LICENSE-APACHE LICENSE-CC-BY-4.0; do grep -qF "]($p)" <<< "$lic" || echo "$p"; done | wc -l)"
  want_ge1 "NOTICE link" "$(grep -cF '](NOTICE)' <<< "$lic")"
}

goal_G_RD_NOTICE() {
  want_ge1 "Fluent in NOTICE" "$(grep -c 'Fluent' NOTICE)"
  want_ge1 "SARIF in NOTICE" "$(grep -c 'SARIF' NOTICE)"
}

goal_G_RD_GFM() {
  local tmp
  tmp=$(mktemp -d)
  gh api -X POST /markdown -f mode=gfm -f context=atsuki-seo/Ozen -F text=@README.md > "$tmp/readme.html" 2>/dev/null
  want_eq "h2 headings" 3 "$(grep -o '<h2' "$tmp/readme.html" | wc -l)"
  want_eq "escaped comments" 0 "$(grep -c '&lt;!--' "$tmp/readme.html")"
  rm -rf "$tmp"
}

goal_G_RD_DOC_TITLES() {
  local f
  want_eq "documents without a title" 0 \
    "$(for f in CONTRIBUTING.md cli/README.md core/README.md stdlib/README.md renderers/README.md bindings/README.md spec/README.md site/README.md; do
         head -n 1 "$f" 2>/dev/null | grep -q '^# ' || echo "$f"
       done | wc -l)"
}

goal_G_RD_FACTS() {
  local facts n l f
  facts=$($OLD | awk '/^```/{ if(!f){f=1; n++; plain=($0=="```")} else f=0; next} f&&plain{print n"\t"$0}')
  want_eq "old plain block lines" 11 "$(wc -l <<< "$facts")"
  want_eq "facts missing" 0 \
    "$(while IFS=$'\t' read -r n l; do
         f=$([ "$n" = 1 ] && echo spec/README.md || echo cli/README.md)
         grep -sqxF -- "$l" "$f" || echo "$f: $l"
       done <<< "$facts" | wc -l)"
}

goal_G_RD_DOC_EXAMPLES() {
  want_eq "cli readme" "readme: 2 examples, 0 mismatches" \
    "$(scripts/check-readme-example.sh --readme cli/README.md --ozen $OZ 2>&1 | tail -n 1)"
  want_eq "renderers readme" "readme: 1 examples, 0 mismatches" \
    "$(scripts/check-readme-example.sh --readme renderers/README.md --ozen $OZ 2>&1 | tail -n 1)"
  local r f
  want_eq "run lines missing" 0 \
    "$(while IFS='|' read -r f r; do
         [ "$(grep -cxF "<!-- run: $r -->" "$f")" = 1 ] && grep -qF "\`$r\`" "$f" || echo "$f: $r"
       done <<'EOF' | wc -l
cli/README.md|ozen debug schedule --entry lunch -k kitchen.ozen soup.ozen
cli/README.md|ozen bundle --entry soup
renderers/README.md|ozen render --kind recipe --lang en soup.ozen
EOF
)"
  want_eq "cli outputs differ from the old README" "" \
    "$(for r in 'ozen debug schedule --entry lunch -k kitchen.ozen soup.ozen' 'ozen bundle --entry soup'; do
         diff <($OLD | rd_blk "<!-- run: $r -->" | sed -E 's/std: "[0-9.]+"/std: "X"/') \
              <(rd_blk "<!-- run: $r -->" < cli/README.md | sed -E 's/std: "[0-9.]+"/std: "X"/')
       done)"
}

rd_content_pairs() {
  cat <<'EOF'
cli/README.md|`-k`
cli/README.md|--options
cli/README.md|`-s`, `-c`, `-t`
cli/README.md|level 0
cli/README.md|level 1
cli/README.md|level 2
cli/README.md|latest start
cli/README.md|inline `module`
cli/README.md|`std` version
cli/README.md|never overwrites
cli/README.md|in seconds
cli/README.md|start..end
cli/README.md|the cook
cli/README.md|the equipment
cli/README.md|except `std`
core/README.md|C23
core/README.md|no I/O
core/README.md|core/include/ozen.h
core/README.md|recipe_build
core/README.md|schemas/
core/README.md|2020-12
core/README.md|SARIF 2.1.0
stdlib/README.md|`std`
stdlib/README.md|embedded
stdlib/README.md|stdlib/units/
stdlib/README.md|`Kitchen`
stdlib/README.md|`Options`
stdlib/README.md|ozen debug definitions
stdlib/README.md|stdlib/sources.ozen
stdlib/README.md|phrases/ja.ftl
stdlib/README.md|phrases/en.ftl
stdlib/README.md|provisionalValue
renderers/README.md|Gantt
renderers/README.md|shopping list
renderers/README.md|print
renderers/README.md|book
renderers/README.md|settings form
renderers/README.md|no build step
renderers/README.md|WebView
renderers/README.md|renderers/tools/bundle.mjs
renderers/README.md|renderers/vendor/fluent-bundle/
renderers/README.md|phrases/<lang>.ftl
renderers/README.md|falls back to English
renderers/README.md|in node and in browsers
renderers/README.md|then the dependencies
renderers/README.md|name made from the identifier
bindings/README.md|Linux
bindings/README.md|WebAssembly
bindings/README.md|iOS
bindings/README.md|Android
bindings/README.md|bindings/linux/
bindings/README.md|bindings/wasm/
bindings/README.md|bindings/swift/
bindings/README.md|bindings/android/
bindings/README.md|Swift
bindings/README.md|Web Worker
bindings/README.md|XCFramework
bindings/README.md|JNI
bindings/README.md|scripts/build-wasm.sh
bindings/README.md|digest
spec/README.md|spec/vocab/
spec/README.md|tools/vocabcheck/
spec/README.md|data/mext-fct-2023/
spec/README.md|tools/fct/extract.py --check --xlsx
spec/README.md|spec/sources/search-log.yaml
spec/README.md|spec/notes/prior-work.md
spec/README.md|four papers
CONTRIBUTING.md|scripts/build-core.sh
CONTRIBUTING.md|ASan
CONTRIBUTING.md|UBSan
CONTRIBUTING.md|scripts/run-golden.sh build/core-gcc-release/ozen tests/golden
CONTRIBUTING.md|scripts/goals.sh
CONTRIBUTING.md|.github/workflows/ci.yml
CONTRIBUTING.md|four configurations
CONTRIBUTING.md|gcc and clang
CONTRIBUTING.md|Release
CONTRIBUTING.md|scripts/build-core.sh --only core-gcc-release
CONTRIBUTING.md|scripts/goals.sh --list
site/README.md|site/index.html
site/README.md|no build step
site/README.md|DotGothic16
site/README.md|.github/workflows/pages.yml
site/README.md|GitHub Pages
site/README.md|footer
site/README.md|by hand
site/README.md|https://atsuki-seo.github.io/Ozen/
EOF
}

goal_G_RD_DOC_CONTENT() {
  local f t
  want_eq "missing file and term pairs" 0 \
    "$(rd_content_pairs | while IFS='|' read -r f t; do grep -sqF -- "$t" "$f" || echo "$f: $t"; done | wc -l)"
}

goal_G_RD_CI_JOBS() {
  local j
  want_ge1 "jobs in ci/jobs.txt" "$(grep -c . ci/jobs.txt)"
  want_eq "jobs missing from CONTRIBUTING.md" 0 \
    "$(while IFS= read -r j; do grep -sqw -- "$j" CONTRIBUTING.md || echo "$j"; done < ci/jobs.txt | wc -l)"
}

goal_G_RD_TERMS() {
  local t
  want_eq "missing terms" 0 \
    "$(for t in 'ozen check' 'ozen build' 'ozen render' 'ozen bundle' 'ozen unbundle' 'ozen debug' '--format' 'sarif' \
         'core/include/ozen.h' 'recipe_build' 'schemas/' 'SARIF 2.1.0' 'scripts/build-core.sh' 'scripts/run-golden.sh' \
         'scripts/build-wasm.sh' 'bindings/wasm/ozen.mjs' 'bindings/wasm/worker.js' 'XCFramework' 'JNI' \
         '.github/workflows/ci.yml' 'renderers/vendor/fluent-bundle/' 'renderers/tools/bundle.mjs' 'phrases/<lang>.ftl' \
         'ozen debug definitions' 'stdlib/sources.ozen' 'provisionalValue' 'spec/sources/search-log.yaml' \
         'spec/notes/prior-work.md' 'tools/fct/extract.py' 'data/mext-fct-2023/' \
         'site/index.html' '.github/workflows/pages.yml' 'https://atsuki-seo.github.io/Ozen/'; do
         grep -sqF -- "$t" $DOCS_RD || echo "$t"
       done | wc -l)"
}

goal_G_RD_LINKS() {
  local f p x
  want_eq "dead links" 0 \
    "$(for f in $DOCS_RD; do
         grep -soE '\]\([^)]+\)' "$f" | sed -E 's/^\]\(//; s/\)$//; s/ .*$//; s/#.*$//' | grep -vE '^(https?:|mailto:|$)' |
           while IFS= read -r p; do
             x=$(realpath -m --relative-to=. "$(dirname "$f")/$p")
             { [ -e "$x" ] && ! git check-ignore -q "$x"; } || echo "$f: $p"
           done
       done | wc -l)"
}

goal_G_RD_NO_EMPTY_PARENS() {
  want_re "empty parens" '^empty-parens: [0-9]+ sources, 0 found, 0 unlisted exceptions$' \
    "$(python3 -B scripts/check-test-names.py --empty-parens --exceptions scripts/empty-parens-exceptions.txt $DOCS_RD 2>/dev/null | tail -n 1)"
}

goal_G_RD_ENGLISH() {
  want_eq "Japanese lines" 0 "$(LC_ALL=C.UTF-8 grep -shP '[\p{Han}\p{Hiragana}\p{Katakana}]' $DOCS_RD | wc -l)"
}

rd_excluded() {
  grep -oE "^- Other work's commit in range: [0-9a-f]{7,40}" $PLAN_RD | awk '{print $NF}' |
    while IFS= read -r c; do git rev-parse -q --verify "$c^{commit}" || echo "unknown:$c"; done
}

goal_G_RD_SCOPE() {
  local ex c
  want_eq "tag readme-start" ok "$(git rev-parse -q --verify refs/tags/readme-start >/dev/null && echo ok)"
  ex=$(rd_excluded)
  want_eq "excluded commits outside the range" 0 \
    "$(while IFS= read -r c; do [ -n "$c" ] || continue; git rev-list $RD | grep -qxF -- "$c" || echo "$c"; done <<< "$ex" | wc -l)"
  want_eq "files outside scope" 0 \
    "$(git rev-list --no-merges $RD | grep -vxF -e "${ex:-none}" | while IFS= read -r c; do
         git diff-tree --no-commit-id --no-renames --name-only -r "$c"
       done | sort -u | grep -vxF -e README.md -e CONTRIBUTING.md -e cli/README.md -e core/README.md \
         -e stdlib/README.md -e renderers/README.md -e bindings/README.md -e spec/README.md -e site/README.md \
         -e CLAUDE.md -e scripts/goals.sh -e plans/ozen-readme-compact.md | wc -l)"
}

goal_G_RD_ADD_ONLY() {
  want_eq "removed lines in goals.sh and CLAUDE.md" 0 \
    "$(git diff --no-renames $RD -- scripts/goals.sh CLAUDE.md | grep '^-' | grep -vc '^---')"
}

goal_G_RD_VERSION() {
  want_eq "VERSION at readme-end" 0.1.0 "$(git show readme-end:VERSION 2>&1)"
}

goal_G_RD_CLAUDEMD() {
  want_ge1 "plan line in CLAUDE.md" "$(grep -F 'plans/ozen-readme-compact.md' CLAUDE.md | grep -c 'G-RD-.*readme-start')"
}

goal_G_RD_GH_READMES() {
  local d
  want_eq "folders whose GitHub readme differs" 0 \
    "$(for d in cli core stdlib renderers bindings spec site; do
         [ "$(gh api "repos/atsuki-seo/Ozen/readme/$d" --jq .path 2>/dev/null)" = "$d/README.md" ] || echo "$d"
       done | wc -l)"
}

goal_G_RD_AUDIT() {
  want_ge1 "audit records" "$(grep -cE '^- Coverage audit: [0-9]+ findings, [0-9]+ taken' $PLAN_RD)"
}

goal_G_QC_DECISIONS() {
  want_eq "decided" 19 "$(grep -c '^### D[0-9]*\. .*\[decided\]' $PLAN_QC)"
  want_eq "undecided" 0 "$(grep -c '^### D[0-9]*\. .*\[open\]' $PLAN_QC)"
  want_eq "decision lines" 19 "$(grep -c '^- \*\*Decision:' $PLAN_QC)"
}

goal_G_QC_COVERAGE() {
  want_eq "S items without coverage rows" "" \
    "$(diff <(sed -n '/^## 4\./,/^## 5\./p' $PLAN_QC | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
            <(sed -n '/^### 5\.3/,/^## 6\./p' $PLAN_QC | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u))"
  want_eq "handoff items without reason" 0 \
    "$(sed -n '/^## 8\./,/^## 9\./p' $PLAN_QC | grep '^- ' | grep -v 'Reason a command cannot decide:' | wc -l)"
}

goal_G_QC_PLAN_NAMES() {
  want_re "plan-tests" '^plan-tests: [1-9][0-9]* names, 0 missing$' \
    "$(scripts/check-plan-tests.sh --tree lr-start $PLAN_QC 2>/dev/null | tail -n 1)"
}

goal_G_QC_PLAN_TESTS() {
  local out m
  out=$(scripts/check-plan-tests.sh --mutations $PLAN_QC 2>/dev/null | tail -n 1)
  m=$(last_num "$out" 1)
  want_eq "mutations" "mutations: $m rows, $m recorded" "$out"
}

qc_golden_dir() {
  want_eq "$1 golden entries at lr-start" "$2" "$(tag_goldens lr-start "tests/golden/$1" | wc -l)"
  want_re "$1 golden run" '^golden: [0-9]+ passed, 0 failed, 0 timed out$' \
    "$(scripts/run-golden.sh $OZ "tests/golden/$1" 2>&1 | tail -n 1)"
}

goal_G_QC_GOLDEN_ARGS() {
  qc_golden_dir args 22
}

goal_G_QC_GOLDEN_BOUNDS() {
  qc_golden_dir bounds 55
}

goal_G_QC_GOLDEN_CHANGED() {
  local f
  want_eq "tag qc-start" ok "$(git rev-parse -q --verify refs/tags/qc-start >/dev/null && echo ok)"
  want_eq "changed expectations not named in the plan" 0 \
    "$(git diff --name-only --diff-filter=M qc-start qc-end -- 'tests/golden/**/*.out' 'renderers/test/**' 'samples/*/expect.yaml' |
       while IFS= read -r f; do grep -qF -- "- Golden with a corrected expectation: \`$f\`" $PLAN_QC || echo "$f"; done | wc -l)"
}

goal_G_QC_PRELUDE() {
  local p=stdlib/prelude.ozen
  want_eq "time ranges" 7 "$(grep -cE '^action (soak|fry|simmer|boil|parboil|chill|rest)\(.*\btime: Time in 0 s<\.\.' $p)"
  want_eq "size range" 1 "$(grep -cE '^action cut\(.*\bsize: Length in 0 mm<\.\. = 3 mm\)' $p)"
  want_eq "temperature ranges" 0 "$(grep -cE 'Temperature\??[[:space:]]+in\b' $p)"
  want_eq "servings range" 1 "$(grep -cE '^  servings: Count\? in 1\.\.$' $p)"
}

goal_G_QC_DIAG() {
  local n021 n011
  want_eq "TYP021 entry" 1 "$(grep -cx 'OZNI_DIAG(TYP021, TYP, nonPositiveAmount, ERROR)' core/src/diag_codes.def)"
  n021=$(grep -n 'TYP021' core/src/diag_codes.def | head -n 1 | cut -d: -f1)
  n011=$(grep -n 'SCH011' core/src/diag_codes.def | head -n 1 | cut -d: -f1)
  want_eq "TYP021 after SCH011" after "$([ -n "$n021" ] && [ "$n021" -gt "$n011" ] && echo after)"
  want_eq "registry" 1 "$(grep -cxF 'TYP:nonPositiveAmount' core/tests/diag-names.txt)"
  want_eq "en phrase" 1 "$(grep -E '^diag-non-positive-amount = ' phrases/en.ftl | grep -F '{ $arg1 }' | grep -cF '{ $arg2 }')"
  want_eq "ja phrase" 1 "$(grep -E '^diag-non-positive-amount = ' phrases/ja.ftl | grep -F '{ $arg1 }' | grep -cF '{ $arg2 }')"
  want_eq "en phrase text" 1 \
    "$(grep -cxF 'diag-non-positive-amount = The amount { $arg2 } of { $arg1 } must be more than zero' phrases/en.ftl)"
  want_eq "ja phrase text" 1 "$(grep -cxF 'diag-non-positive-amount = { $arg1 }の量 { $arg2 } は 0 より大きくしてください' phrases/ja.ftl)"
  want_eq "arg kinds" 1 "$(grep -cE "^  nonPositiveAmount: \['name'\]," renderers/lib/names.mjs)"
  want_eq "severity example" 1 "$(grep -cP '\tTYP:nonPositiveAmount\terror\t' core/tests/severity-examples.txt)"
}

goal_G_QC_SCHEMA() {
  local d=build/results/qc-types
  want_eq "minExclusive beside min" "$(grep -c '"min": {' schemas/result.schema.json)" \
    "$(grep -c '"minExclusive"' schemas/result.schema.json)"
  mkdir -p $d && rm -f $d/*.json
  $OZ check --format json --emit types tests/golden/bounds/types-json-exclusive.ozen > $d/exclusive.result.json 2>/dev/null
  want_eq "schema" "json: 1 files, 0 invalid" "$(python3 -B tools/jsoncheck/validate.py schemas $d 2>&1 | tail -n 1)"
}

goal_G_QC_SYNTAX() {
  local ranges
  ranges=$(sed -n '/^### 4\.2/,/^### 4\.3/p' docs/concept.md)
  want_ge1 "grammar type_range" "$(grep -cE '^type_range[[:space:]]*:=' core/grammar.ebnf)"
  want_ge1 "rules.def type_range" "$(grep -cx 'OZNI_RULE(type_range)' core/src/rules.def)"
  want_ge1 "fuzz dict" "$(grep -cxF '"<.."' core/fuzz/ozen.dict)"
  want_ge1 "concept 4.2 example" "$(grep -cF '0 s<..' <<< "$ranges")"
  want_ge1 "concept 4.2 upper end" "$(grep -cF 'a<..b' <<< "$ranges")"
  want_ge1 "concept 4.2 upper end included" "$(grep -cF 'the upper end is included' <<< "$ranges")"
  want_ge1 "concept 4.2 action arguments" "$(grep -F 'out of range is always an error' <<< "$ranges" | grep -cF 'action arguments')"
  want_ge1 "concept Options servings" "$(grep -cE '^  servings: +Count\? in 1\.\.' docs/concept.md)"
  want_ge1 "concept 6.1 amount" "$(sed -n '/^### 6\.1/,/^## 7\./p' docs/concept.md | grep -cF 'an amount of 0 or less')"
}

qc_excluded() {
  grep -oE "^- Other work's commit in range: [0-9a-f]{7,40}" $PLAN_QC | awk '{print $NF}' |
    while IFS= read -r c; do git rev-parse -q --verify "$c^{commit}" || echo "unknown:$c"; done
}

qc_in_scope() {
  case "$1" in
    core/src/*.c | core/src/*.h | core/src/*.def | core/grammar.ebnf | core/fuzz/ozen.dict | \
    core/tests/diag-names.txt | core/tests/severity-examples.txt | stdlib/prelude.ozen | \
    phrases/en.ftl | phrases/ja.ftl | renderers/lib/names.mjs | renderers/test/* | \
    schemas/result.schema.json | tests/golden/* | docs/concept.md | scripts/goals.sh | CLAUDE.md | \
    scripts/red-first-exceptions.txt | scripts/test-names-exceptions.txt | plans/ozen-quantity-checks.md | \
    plans/ozen-syntax-refresh.md | \
    plans/ozen-readme-compact.md) return 0 ;;
  esac
  return 1
}

goal_G_QC_SCOPE() {
  local ex c f
  want_eq "tag qc-start" ok "$(git rev-parse -q --verify refs/tags/qc-start >/dev/null && echo ok)"
  ex=$(qc_excluded)
  want_eq "excluded commits outside the range" 0 \
    "$(while IFS= read -r c; do [ -n "$c" ] || continue; git rev-list $QC | grep -qxF -- "$c" || echo "$c"; done <<< "$ex" | wc -l)"
  want_eq "files outside scope" 0 \
    "$(git rev-list --no-merges $QC | grep -vxF -e "${ex:-none}" | while IFS= read -r c; do
         git diff-tree --no-commit-id --no-renames --name-only -r "$c"
       done | sort -u | while IFS= read -r f; do qc_in_scope "$f" || echo "$f"; done | wc -l)"
}

goal_G_QC_VERSION() {
  want_eq "VERSION at qc-end" 0.1.0 "$(git show qc-end:VERSION 2>&1)"
}

goal_G_QC_CLAUDEMD() {
  want_ge1 "plan line in CLAUDE.md" "$(grep -c 'ozen-quantity-checks.md.*G-QC-.*qc-start' CLAUDE.md)"
}

goal_G_QC_RF_COUNT() {
  want_ge1 "readme-start in G-RF-GOLDEN-COUNT" \
    "$(sed -n '/^goal_G_RF_GOLDEN_COUNT()/,/^}/p' scripts/goals.sh | grep -c 'readme-start')"
  want_ge1 "lr-start in G-RF-GOLDEN-COUNT" \
    "$(sed -n '/^goal_G_RF_GOLDEN_COUNT()/,/^}/p' scripts/goals.sh | grep -c 'lr-start')"
  want_ok "G-RF-GOLDEN-COUNT" scripts/goals.sh G-RF-GOLDEN-COUNT
}

goal_G_QC_RD_RANGE() {
  want_eq "readme-end" 52a6ef1 "$(git rev-parse -q --short=7 readme-end 2>/dev/null)"
  want_eq "RD range" 1 "$(grep -cx 'RD=readme-start..readme-end' scripts/goals.sh)"
  want_ok "G-RD-SCOPE and G-RD-ADD-ONLY" scripts/goals.sh G-RD-SCOPE G-RD-ADD-ONLY
}

qc_range_shas() {
  local h
  grep -oE '\b[0-9a-f]{7,40}\b' | sort -u | while IFS= read -r h; do
    git rev-parse -q --verify "$h^{commit}" 2>/dev/null
  done | while IFS= read -r h; do git rev-list $QC | grep -qxF -- "$h" && echo "$h"; done
}

goal_G_QC_ISSUES() {
  local c1 c2
  c1=$(gh issue view 1 --repo atsuki-seo/Ozen --json comments -q '.comments[].body' 2>/dev/null)
  c2=$(gh issue view 2 --repo atsuki-seo/Ozen --json comments -q '.comments[].body' 2>/dev/null)
  want_eq "issue 1" CLOSED "$(gh issue view 1 --repo atsuki-seo/Ozen --json state -q .state 2>&1)"
  want_eq "issue 2" CLOSED "$(gh issue view 2 --repo atsuki-seo/Ozen --json state -q .state 2>&1)"
  want_ge1 "issue 1 comment" "$(grep -c 'TYP001' <<< "$c1")"
  want_ge1 "issue 2 comment" "$(grep -c 'TYP021' <<< "$c2")"
  want_ge1 "issue 2 comment TYP012" "$(grep -c 'TYP012' <<< "$c2")"
  want_ge1 "issue 1 output" "$(grep -cF 'case1.ozen:5:20-5:24' <<< "$c1")"
  want_ge1 "issue 2 output" "$(grep -cF 'case2.ozen:3:12-3:19' <<< "$c2")"
  want_ge1 "issue 2 golden" "$(grep -cF 'bounds/issue2' <<< "$c2")"
  want_ge1 "issue 1 commit" "$(qc_range_shas <<< "$c1" | wc -l)"
  want_ge1 "issue 2 commit" "$(qc_range_shas <<< "$c2" | wc -l)"
}

goal_G_QC_AUDIT() {
  want_ge1 "audit records" "$(grep -cE '^- Coverage audit: [0-9]+ findings, [0-9]+ taken' $PLAN_QC)"
}

goal_G_FB_DECISIONS() {
  want_eq "decided" 28 "$(grep -c '^### D[0-9]*\. .*【決定済み】' $PLAN_FB)"
  want_eq "undecided" 0 "$(grep -c '^### D[0-9]*\. .*【未決】' $PLAN_FB)"
  want_eq "decision lines" 28 "$(grep -c '^- \*\*決定:' $PLAN_FB)"
}

goal_G_FB_COVERAGE() {
  want_eq "S items without coverage rows" "" \
    "$(diff <(sed -n '/^## 4\./,/^## 5\./p' $PLAN_FB | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
            <(sed -n '/^### 5\.3/,/^## 6\./p' $PLAN_FB | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u))"
  want_eq "handoff items without reason" 0 \
    "$(sed -n '/^## 8\./,/^## 9\./p' $PLAN_FB | grep '^- ' | grep -v '機械で決められない理由:' | wc -l)"
}

goal_G_FB_PLAN_NAMES() {
  want_re "plan-tests" '^plan-tests: [1-9][0-9]* names, 0 missing$' \
    "$(scripts/check-plan-tests.sh --tree lr-start $PLAN_FB 2>/dev/null | tail -n 1)"
}

goal_G_FB_PLAN_TESTS() {
  local out m
  out=$(scripts/check-plan-tests.sh --mutations $PLAN_FB 2>/dev/null | tail -n 1)
  m=$(last_num "$out" 1)
  want_eq "mutations" "mutations: $m rows, $m recorded" "$out"
}

goal_G_FB_GOLDEN_EGG() { qc_golden_dir egg 40; }
goal_G_FB_GOLDEN_UNTIL() { qc_golden_dir until 25; }
goal_G_FB_GOLDEN_PAN() { qc_golden_dir pan 10; }
goal_G_FB_GOLDEN_SAMEPOT() { qc_golden_dir samepot 14; }
goal_G_FB_GOLDEN_CUE() { qc_golden_dir cue 5; }
goal_G_FB_GOLDEN_DEEPFRY() { qc_golden_dir deepfry 5; }

goal_G_FB_GOLDEN_CHANGED() {
  local f
  want_eq "tag fb-start" ok "$(git rev-parse -q --verify refs/tags/fb-start >/dev/null && echo ok)"
  want_eq "changed expectations not named in the plan" 0 \
    "$(git diff --name-only --no-renames --diff-filter=MD fb-start fb-end -- 'tests/golden/**/*.out' 'tests/golden/**/expected.out' \
         'tests/golden/**/*.ozen' 'renderers/test/**' 'samples/*/expect.yaml' |
       while IFS= read -r f; do grep -qF -- "- 期待を直した golden: \`$f\`" $PLAN_FB || echo "$f"; done | wc -l)"
}

FB_SUBJECT_RE='^ *(let (\([^)]*\)|[A-Za-z0-9_]+) = )?[a-z][A-Za-z0-9_]*\([a-z][A-Za-z0-9_]*[,)]'

goal_G_FB_SAMPLES_SUBJECT() {
  want_eq "subject-first calls now" 0 "$(grep -rhE "$FB_SUBJECT_RE" samples/*/*.ozen | grep -vc '\bmake ')"
  want_eq "tag fb-pipe-end" ok "$(git rev-parse -q --verify refs/tags/fb-pipe-end >/dev/null && echo ok)"
  want_eq "subject-first calls at fb-pipe-end" 0 \
    "$(git grep -hE "$FB_SUBJECT_RE" fb-pipe-end -- 'samples/*/*.ozen' 2>/dev/null | grep -vc '\bmake ')"
}

goal_G_FB_SAMPLES_SAME() {
  want_re "samples same" '^samples-same: [1-9][0-9]* samples, 0 changed ir, 0 changed schedules, 0 changed renders$' \
    "$(python3 -B scripts/check-rewrite-equivalence.py --base fb-start --head fb-pipe-end --samples samples 2>/dev/null | tail -n 1)"
}

goal_G_FB_SITE() {
  local want
  want_eq "subject-first lines on the site" 0 \
    "$(sed 's/<[^>]*>//g; s/&gt;/>/g; s/&lt;/</g' site/index.html | grep -cE "$FB_SUBJECT_RE")"
  want=$($OZ check tests/golden/state/peel-missing.ozen 2>/dev/null | grep -oE '[0-9]+:[0-9]+-[0-9]+:[0-9]+ args=\[[^]]*\]' | head -n 1)
  want_eq "peel-missing output on the site" 1 \
    "$([ -n "$want" ] && sed 's/<[^>]*>//g; s/&quot;/"/g' site/index.html | grep -cF -- "$want")"
  want_re "site examples" '^site-examples: [1-9][0-9]* examples, 0 mismatched, 0 unmapped$' \
    "$(python3 -B scripts/check-site-examples.py --ozen $OZ site/index.html 2>/dev/null | tail -n 1)"
  want_ok "site examples self-test" scripts/test-check-site-examples.sh
}

goal_G_FB_PRELUDE() {
  local p egg
  p=$(mktemp)
  git show lr-start:stdlib/prelude.ozen > "$p"
  egg=$(sed -n '/^ingredient Egg /,/^}/p' $p)
  want_eq "shape values" 1 "$(grep -cE '^axis shape : \{ *whole,.*\binShell\b.*\bcracked\b.*\bbeaten\b' $p)"
  want_eq "egg initial shape" 1 "$(grep -cE 'initial: \{ *shape: inShell *\}' <<< "$egg")"
  want_eq "actions needing the inside" 9 \
    "$(grep -E '^action (mix|toss|whip|season|blend|fry|dissolve|layer|deepFry)\(' $p | grep -c 'shape != inShell')"
  want_eq "actions taking the shell" 0 \
    "$(grep -E '^action (boil|parboil|simmer|wash|store|discard|chill|rest|warm|soak|plate)\(' $p | grep -c 'inShell')"
  want_eq "safeDoneness" 1 "$(grep -c 'safeDoneness' $p)"
  want_eq "egg safeDoneness" 1 "$(grep -c 'safeDoneness: par' <<< "$egg")"
  want_eq "crack time" 1 "$(grep -E '^action crack\(' -A2 $p | grep -cE 'for 0\.2\.\.0\.5 min @source\(provisional\)')"
  want_eq "beat time" 1 "$(grep -E '^action beat\(' -A2 $p | grep -cE 'for 0\.5\.\.1 min @source\(provisional\)')"
  want_eq "ordered Heat" 1 "$(grep -cE '^enum Heat : ordered \{ *low, medium, high *\}' $p)"
  want_eq "fry heats the pan" 1 "$(grep -E '^action fry\(' -A2 $p | grep -c 'FryingPan<heated: heat>')"
  want_eq "pan preheat time" 1 \
    "$(sed -n '/^kind FryingPan /,/^}/p' $p | grep -cE 'preheatTime: 1\.\.3 min @source\(provisional\)')"
  want_eq "Cue" 1 "$(grep -cE '^enum Cue \{ *fragrant, translucent, boiling, thickened *\}' $p)"
  want_eq "Holding kinds" 4 "$(grep -cE '^kind (Pot|FryingPan|MixingBowl|Blender) : .*\bHolding\b' $p)"
  want_eq "deepFry" 1 "$(grep -cE '^action deepFry\(x: T<shape != inShell>, oil: Oil, time: Time in 0 s<\.\., temp: Temperature = 170 degC\) -> T<doneness: done, browning: golden>' $p)"
  want_eq "deepFry heats the pot" 1 "$(grep -E '^action deepFry\(' -A2 $p | grep -cF 'Pot<heated: temp>')"
  want_eq "pot preheat time" 1 \
    "$(sed -n '/^kind Pot /,/^}/p' $p | grep -cE 'preheatTime: 5\.\.10 min @source\(provisional\)')"
  rm -f "$p"
}

goal_G_FB_FCT() {
  want_eq "12004 row" 1 "$(grep -c '^12004,' data/mext-fct-2023/refuse.csv)"
  want_eq "egg refuse" 1 \
    "$(sed -n '/^ingredient Egg /,/^}/p' stdlib/prelude.ozen | grep -cF 'fct(mextFct2023, food: "12004", field: refuse)')"
  want_eq "vocab Egg" 1 "$(grep -cE '^  Egg:' spec/vocab/ingredients.yaml)"
  want_eq "vocab 12004" 1 "$(grep -cF 'food: "12004"' spec/vocab/ingredients.yaml)"
}

goal_G_FB_DIAG() {
  local c n l d=core/src/diag_codes.def n021
  for c in 'SAF005, SAF, lightlyCookedEgg, WARNING' 'TYP022, TYP, untilTime, ERROR' 'TYP023, TYP, untilTarget, ERROR'; do
    want_eq "entry $c" 1 "$(grep -cxF "OZNI_DIAG($c)" $d)"
  done
  n021=$(grep -n 'TYP021' $d | head -n 1 | cut -d: -f1)
  for c in SAF005 TYP022 TYP023; do
    n=$(grep -n "$c" $d | head -n 1 | cut -d: -f1)
    want_eq "$c after TYP021" after "$([ -n "$n" ] && [ -n "$n021" ] && [ "$n" -gt "$n021" ] && echo after)"
  done
  for n in SAF:lightlyCookedEgg TYP:untilTime TYP:untilTarget; do
    want_eq "registry $n" 1 "$(grep -cxF "$n" core/tests/diag-names.txt)"
  done
  for l in ja en; do
    want_eq "$l lightly cooked egg" 1 "$(grep -E '^diag-lightly-cooked-egg = ' phrases/$l.ftl | grep -cF '{ $arg1 }')"
    want_eq "$l until" 2 "$(grep -E '^diag-until-(time|target) = ' phrases/$l.ftl | grep -F '{ $arg1 }' | grep -cF '{ $arg2 }')"
  done
  want_eq "arg kinds lightlyCookedEgg" 1 "$(grep -cE "^  lightlyCookedEgg: \['ingredient'\]," renderers/lib/names.mjs)"
  want_eq "arg kinds untilTime" 1 "$(grep -cE "^  untilTime: \['action'\]," renderers/lib/names.mjs)"
  want_eq "arg kinds untilTarget" 1 "$(grep -cE "^  untilTarget: \['action'\]," renderers/lib/names.mjs)"
  want_eq "severity example SAF005" 1 "$(grep -cP '\tSAF:lightlyCookedEgg\twarning\t' core/tests/severity-examples.txt)"
  want_eq "severity example TYP023" 1 "$(grep -cP '\tTYP:untilTarget\terror\t' core/tests/severity-examples.txt)"
  want_ge1 "concept 6.1 lightlyCookedEgg" "$(sed -n '/^### 6\.1/,/^## 7\./p' docs/concept.md | grep -cF 'lightlyCookedEgg')"
  want_ge1 "concept 6.1 untilTarget" "$(sed -n '/^### 6\.1/,/^## 7\./p' docs/concept.md | grep -cF 'untilTarget')"
}

goal_G_FB_SYNTAX() {
  want_eq "state_arg !=" 1 "$(grep -cE "^state_arg[[:space:]]*:=.*'!='" core/grammar.ebnf)"
}

goal_G_FB_SCHEMA() {
  mkdir -p build/results/fb && rm -f build/results/fb/*.json
  $OZ check --format json --emit ir tests/golden/until/json-until.ozen > build/results/fb/until.result.json 2>/dev/null
  $OZ check --format json --emit ir tests/golden/samepot/ir-json-continues.ozen > build/results/fb/samepot.result.json 2>/dev/null
  $OZ check --format json --emit schedule --kitchen home tests/golden/pan/json-level.ozen \
    > build/results/fb/pan.result.json 2>/dev/null
  want_eq "schema" "json: 3 files, 0 invalid" "$(python3 -B tools/jsoncheck/validate.py schemas build/results/fb 2>&1 | tail -n 1)"
}

goal_G_FB_PHRASES() {
  local k l
  for k in action-crack action-beat until-doneness-surface until-doneness-par until-doneness-done \
           until-browning-light until-browning-golden until-browning-dark until-browning-charred \
           until-cue-fragrant until-cue-translucent until-cue-boiling until-cue-thickened preheat-pan step-add-to \
           action-deep-fry preheat-oil; do
    for l in ja en; do want_eq "$l $k" 1 "$(grep -c "^$k = " phrases/$l.ftl)"; done
  done
  want_eq "ja peel the shell" 1 "$(sed -n '/^action-peel = /,/^[a-z]/p' phrases/ja.ftl | grep -cF '殻をむく')"
}

goal_G_FB_SAMPLE_OYAKODON() {
  want_ge1 "crack and beat" "$(grep -cF 'egg |> crack |> beat' samples/T2/oyakodon.ozen)"
  want_ge1 "until par" "$(grep -cF 'until: doneness >= par' samples/T2/oyakodon.ozen)"
}

goal_G_FB_CONCEPT() {
  local s41 s42 s44 s122 s123
  s41=$(sed -n '/^### 4\.1/,/^### 4\.2/p' docs/concept.md)
  s42=$(sed -n '/^### 4\.2/,/^### 4\.3/p' docs/concept.md)
  s44=$(sed -n '/^### 4\.4/,/^### 4\.5/p' docs/concept.md)
  s122=$(sed -n '/^### 12\.2/,/^### 12\.3/p' docs/concept.md)
  s123=$(sed -n '/^### 12\.3/,/^### 12\.4/p' docs/concept.md)
  want_ge1 "4.1 inShell" "$(grep -cF 'inShell' <<< "$s41")"
  want_ge1 "4.1 !=" "$(grep -cF '!=' <<< "$s41")"
  want_ge1 "4.1 per element" "$(grep -cF 'per element' <<< "$s41")"
  want_ge1 "4.1 per ingredient doneness" "$(grep -cF 'doneness per ingredient' <<< "$s41")"
  want_ge1 "4.2 pan" "$(grep -cF 'FryingPan<heated: heat>' <<< "$s42")"
  want_ge1 "4.2 Heat" "$(grep -cF 'enum Heat : ordered' <<< "$s42")"
  want_ge1 "4.2 same vessel" "$(grep -cF 'in the same pot' <<< "$s42")"
  want_ge1 "4.4 until" "$(grep -cF 'until: doneness >= par' <<< "$s44")"
  want_ge1 "4.4 TYP022" "$(grep -cF 'TYP022' <<< "$s44")"
  want_ge1 "4.4 Cue" "$(grep -cF 'enum Cue' <<< "$s44")"
  want_ge1 "4.4 subject first" "$(grep -cF 'write the ingredient first' <<< "$s44")"
  want_ge1 "12.2 crack" "$(grep -cF 'crack the egg' <<< "$s122")"
  want_ge1 "12.2 beat" "$(grep -cF 'beat the egg' <<< "$s122")"
  want_ge1 "12.2 egg" "$(grep -E '^  - ' <<< "$s122" | grep -cF 'egg')"
  want_ge1 "12.3 egg shell" "$(grep -cF 'eggshell' <<< "$s123")"
  want_eq "concept lists actions" 3 "$(grep -cE '\{kind: action, id: (crack|beat|deepFry)\}' spec/coverage/concept-lists.yaml)"
  want_ge1 "12.2 deep fry" "$(grep -cF 'deep-fry' <<< "$s122")"
  want_eq "vocab deepFry" 1 "$(grep -cE '^  deepFry:' spec/vocab/actions.yaml)"
  want_eq "concept lists Egg" 1 "$(grep -cE '\{kind: ingredient, id: Egg\}' spec/coverage/concept-lists.yaml)"
}

fb_review_named() { sed -n "s/^- $1: \`\\([^\`]*\\)\`.*/\\1/p" $PLAN_FB; }

goal_G_FB_REVIEW_TARGETS() {
  local t=build/results/fb-review-targets.txt
  want_eq "review tags" ok "$(git rev-parse -q --verify refs/tags/fb-review-start >/dev/null &&
    git rev-parse -q --verify refs/tags/fb-review-end >/dev/null && echo ok)"
  mkdir -p build/results
  { git diff --name-only --no-renames --diff-filter=MD fb-start fb-review-start -- tests/golden tests/cli renderers/test \
      'samples/*/expect.yaml' 2>/dev/null
    git grep -lE '\b(Egg|egg|Pot|FryingPan|MixingBowl|Blender|deepFry)\b|heated:|\(\[' fb-start -- 'tests/golden/**/*.ozen' |
      sed 's/^fb-start://'
  } | sort -u > $t
  want_eq "targets not listed" 0 "$(grep -vxFf <(fb_review_named '見直しの対象'; echo none) $t | wc -l)"
  want_eq "targets without a record" 0 \
    "$(fb_review_named '見直しの対象' | grep -vxFf <(fb_review_named '書き直したテスト'; echo none) | wc -l)"
}

goal_G_FB_REVIEW_SAME() {
  local r
  for r in plans/ozen-roadmap.md plans/ozen-syntax-refresh.md plans/ozen-quantity-checks.md; do
    want_re "equivalence $r" \
      '^equivalence: [0-9]+ rewritten, 0 changed results, [0-9]+ changed steps; records: [0-9]+ roadmap rows, 0 missing$' \
      "$(python3 -B scripts/check-rewrite-equivalence.py --base fb-start --head fb-review-end --records $PLAN_FB \
           --allow $PLAN_FB --roadmap $r tests/golden 2>/dev/null | tail -n 1)"
  done
}

goal_G_FB_REVIEW_FILES() {
  want_eq "review tags" ok "$(git rev-parse -q --verify refs/tags/fb-review-start >/dev/null &&
    git rev-parse -q --verify refs/tags/fb-review-end >/dev/null && echo ok)"
  want_eq "added, deleted or renamed tests" 0 \
    "$(git diff --name-only --diff-filter=ADR fb-review-start fb-review-end -- tests renderers/test samples 2>/dev/null | wc -l)"
  want_eq "implementation changes" 0 \
    "$(git diff --name-only fb-review-start fb-review-end -- core/src core/include cli/src stdlib phrases renderers/lib schemas \
         2>/dev/null | wc -l)"
}

goal_G_FB_REVIEW_ANNOT() {
  local f
  want_eq "annotated rewrites without an annotation" 0 \
    "$(sed -n 's/^- 書き直したテスト: `\([^`]*\)` — 注釈で明示.*/\1/p' $PLAN_FB |
       while IFS= read -r f; do git grep -qE '@(sameVessel|newVessel)' lr-start -- "$f" || echo "$f"; done | wc -l)"
}

fb_excluded() {
  grep -oE '^- 範囲に入った別の作業のコミット: [0-9a-f]{7,40}' $PLAN_FB | awk '{print $NF}' |
    while IFS= read -r c; do git rev-parse -q --verify "$c^{commit}" || echo "unknown:$c"; done
}

fb_in_scope() {
  case "$1" in
    core/src/*.c | core/src/*.h | core/src/*.def | core/grammar.ebnf | core/fuzz/ozen.dict | core/tests/diag-names.txt | \
    core/tests/severity-examples.txt | stdlib/prelude.ozen | stdlib/sources.ozen | phrases/en.ftl | phrases/ja.ftl | \
    renderers/lib/* | renderers/test/* | schemas/result.schema.json | tests/golden/* | samples/* | site/index.html | \
    spec/vocab/* | spec/coverage/* | spec/sources/search-log.yaml | data/mext-fct-2023/refuse.csv | \
    scripts/check-site-examples.py | scripts/test-check-site-examples.sh | scripts/selftests.txt | \
    scripts/check-rewrite-equivalence.py | scripts/test-check-rewrite-equivalence.sh | tests/cli/* | tools/schedcheck/* | \
    docs/concept.md | scripts/goals.sh | CLAUDE.md | scripts/red-first-exceptions.txt | \
    plans/ozen-cooking-feedback.md | plans/ozen-roadmap.md | plans/ozen-quantity-checks.md) return 0 ;;
  esac
  return 1
}

goal_G_FB_SCOPE() {
  local ex c f
  want_eq "tag fb-start" ok "$(git rev-parse -q --verify refs/tags/fb-start >/dev/null && echo ok)"
  ex=$(fb_excluded)
  want_eq "excluded commits outside the range" 0 \
    "$(while IFS= read -r c; do [ -n "$c" ] || continue; git rev-list $FB | grep -qxF -- "$c" || echo "$c"; done <<< "$ex" | wc -l)"
  want_eq "files outside scope" 0 \
    "$(git rev-list --no-merges $FB | grep -vxF -e "${ex:-none}" | while IFS= read -r c; do
         git diff-tree --no-commit-id --no-renames --name-only -r "$c"
       done | sort -u | while IFS= read -r f; do fb_in_scope "$f" || echo "$f"; done | wc -l)"
}

goal_G_FB_VERSION() {
  want_eq "VERSION at fb-end" 0.1.0 "$(git show fb-end:VERSION 2>&1)"
}

goal_G_FB_CLAUDEMD() {
  want_ge1 "plan line in CLAUDE.md" "$(grep -c 'ozen-cooking-feedback.md.*G-FB-.*fb-start' CLAUDE.md)"
}

goal_G_FB_AUDIT() {
  want_ge1 "audit records" "$(grep -cE '^- 網羅の監査: 指摘 [0-9]+ 件、取り込み [0-9]+ 件' $PLAN_FB)"
}

ds_excluded() {
  grep -oE "^- Other work's commit in range: [0-9a-f]{7,40}" $PLAN_DS | awk '{print $NF}' |
    while IFS= read -r c; do git rev-parse -q --verify "$c^{commit}" || echo "unknown:$c"; done
}

ds_commits() {
  local ex
  ex=$(ds_excluded)
  git rev-list --no-merges $DS | grep -vxF -e "${ex:-none}"
}

ds_files() {
  local c
  for c in $(ds_commits); do git diff-tree --no-commit-id --name-only -r "$c"; done
}

ds_tag() {
  want_eq "tag ds-start" ok "$(git rev-parse -q --verify refs/tags/ds-start >/dev/null && echo ok)"
}

want_tail_failed0() {
  want_re "$1" "^$2: [0-9]+ cases, 0 failed$" "$(bash "$3" 2>&1 | tail -n 1)"
}

goal_G_DS_DECISIONS() {
  want_eq "decided" 21 "$(grep -c '^### D[0-9]*\. .*\[decided\]' $PLAN_DS)"
  want_eq "open" 0 "$(grep -c '^### D[0-9]*\. .*\[open\]' $PLAN_DS)"
  want_eq "decision lines" 21 "$(grep -c '^- \*\*Decision:\*\*' $PLAN_DS)"
}

goal_G_DS_COVERAGE() {
  want_eq "S items without a row" 0 \
    "$(diff <(sed -n '/^## 4\./,/^## 5\./p' $PLAN_DS | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
            <(sed -n '/^### 5\.3/,/^## 6\./p' $PLAN_DS | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u) | wc -l)"
  want_eq "hand-over items without a reason" 0 \
    "$(sed -n '/^## 8\./,/^## 9\./p' $PLAN_DS | grep '^- ' | grep -v 'Reason a command cannot decide:' | wc -l)"
}

goal_G_DS_PLAN_NAMES() {
  want_re "plan-tests" '^plan-tests: [0-9]+ names, 0 missing$' "$(scripts/check-plan-tests.sh $PLAN_DS 2>/dev/null | tail -n 1)"
}

goal_G_DS_PLAN_TESTS() {
  local out
  out=$(scripts/check-plan-tests.sh --mutations $PLAN_DS 2>/dev/null | tail -n 1)
  want_re "mutations" '^mutations: [0-9]+ rows, [0-9]+ recorded$' "$out"
  want_eq "rows = recorded" "$(last_num "$out" 1)" "$(last_num "$out" 2)"
}

goal_G_DS_OWN_LABELS() {
  want_eq "Japanese labels" 0 \
    "$(sed '/^### 3\.4/,/^### 3\.5/d; /^| Japanese | English |/,/^- \*\*S993\*\*/d; /^### 5\.1/,/^### 5\.2/d; /^### 5\.3/,/^## 6\./d' $PLAN_DS |
       grep -cE '【決定済み】|【未決】|決定:|機械で決められない理由|わざと壊す|テストまたはゴール|網羅の監査|範囲に入った別の作業|期待を直した')"
}

goal_G_DS_LABELS() {
  local t
  want_eq "label rows" 15 "$(wc -l < scripts/plan-labels.tsv)"
  want_eq "Japanese labels in checkers" 0 \
    "$(cut -f1 scripts/plan-labels.tsv | grep -cFf - scripts/check-plan-tests.sh scripts/check-rewrite-equivalence.py \
         scripts/check-lists-copy.py | awk -F: '{s+=$2} END {print s}')"
  for t in check-plan-tests check-rewrite-equivalence check-lists-copy; do
    want_tail_failed0 "$t" "test-$t" "scripts/test-$t.sh"
  done
  want_ok "feedback plan goals" scripts/goals.sh G-FB-DECISIONS G-FB-COVERAGE G-FB-PLAN-TESTS G-FB-SCOPE
  want_eq "FB range" "FB=fb-start..fb-end" "$(grep -E '^FB=' scripts/goals.sh)"
  want_eq "Japanese labels in goals of translated plans" 0 \
    "$(awk '/^[a-z_A-Z0-9]+\(\) \{/ {n=$1; b=""} {b=b "\n" $0} /^}/ {if (n ~ /^goal_G_/ && b ~ /\$PLAN(_RF|_RD|_QC)?[^_A-Z]/) print b}' scripts/goals.sh |
       grep -cFf <(cut -f1 scripts/plan-labels.tsv))"
}

goal_G_DS_TOOLCHAIN() {
  want_re "rulesync line" '^[0-9]+\.[0-9]+\.[0-9]+ npx$' "$(awk '$1 == "rulesync" { print $2, $3 }' toolchain.txt)"
  want_eq "node >= 22.22" 1 "$(awk '$1 == "node" { split($2, v, "."); print (v[1] > 22 || (v[1] == 22 && v[2] >= 22)) }' toolchain.txt)"
  want_ok "G-REPO-TOOLS" scripts/goals.sh G-REPO-TOOLS
}

goal_G_DS_RULESYNC() {
  want_tail_failed0 "test-rulesync" rulesync scripts/test-rulesync.sh
  want_ok "generate --check" scripts/rulesync.sh generate --check
  want_eq "changes after generate" 0 \
    "$(scripts/rulesync.sh generate >/dev/null 2>&1 && git status --porcelain --untracked-files=no | wc -l)"
  want_eq "targets and features" "['agentsmd', 'claudecode', 'codexcli', 'copilot', 'cursor'] ['permissions', 'rules']" \
    "$(python3 -c 'import json,re; c=json.loads(re.sub(r"(?m)^\s*//.*$","",open("rulesync.jsonc").read())); print(sorted(c["targets"]), sorted(c["features"]))' 2>&1)"
  want_eq "rule files" 1 "$(ls .rulesync/rules 2>/dev/null | wc -l)"
  want_eq "root rule" 1 "$(grep -c '^root: true' .rulesync/rules/overview.md 2>/dev/null)"
  want_eq "untracked outputs" 0 \
    "$(while read -r p; do git ls-files --error-unmatch "$p" >/dev/null 2>&1 || echo "$p"; done < scripts/agent-outputs.txt | wc -l)"
}

goal_G_DS_AGENT_FILES() {
  local f p s r=.rulesync/rules/overview.md
  for f in CLAUDE.md AGENTS.md; do
    want_ge1 "noreply in $f" "$(grep -cF "$NOREPLY" $f 2>/dev/null)"
  done
  for p in 'ozen-roadmap.md.*G-.*plan-start' 'ozen-syntax-refresh.md.*G-RF-.*refresh-start' \
           'ozen-readme-compact.md.*G-RD-.*readme-start' 'ozen-quantity-checks.md.*G-QC-.*qc-start' \
           'ozen-cooking-feedback.md.*G-FB-.*fb-start' 'ozen-dev-setup.md.*G-DS-.*ds-start'; do
    for f in CLAUDE.md AGENTS.md; do
      want_eq "plan line $p in $f" 1 "$(grep -cE "$p" $f 2>/dev/null)"
    done
  done
  want_eq "cursor alwaysApply" 1 "$(grep -c 'alwaysApply: true' $(grep '^\.cursor/' scripts/agent-outputs.txt 2>/dev/null) /dev/null 2>/dev/null | awk -F: '{s+=$NF} END {print s+0}')"
  want_eq "copilot file" 1 "$(grep -cx '.github/copilot-instructions.md' scripts/agent-outputs.txt 2>/dev/null)"
  want_eq "allow list" "" \
    "$(diff <(python3 -c 'import json; print("\n".join(sorted(json.load(open(".claude/settings.json"))["permissions"]["allow"])))' 2>&1) \
            <(sort scripts/agent-allow.txt 2>&1))"
  want_eq "writing commands in the allow list" 0 "$(grep -cE 'git (push|commit|tag|reset)|(^| )rm |>' scripts/agent-allow.txt 2>/dev/null)"
  want_ge1 "English rule" "$(grep -ciE 'committed .*(are|is) (written )?in English' $r 2>/dev/null)"
  for s in 'site/' 'MEXT' 'phrases/ja.ftl' 'ozen-cooking-feedback.md' 'ozen-authoring-support.md' 'ozen-dev-environment.md' 'own settings'; do
    want_ge1 "rule names $s" "$(grep -cF "$s" $r 2>/dev/null)"
  done
  for f in $(grep -E '\.(md|mdc)$' scripts/agent-outputs.txt); do
    want_eq "Japanese folders in $f" 0 "$(grep -ciE '(under|in) `?(docs|plans)/`? (are|is) written in Japanese' $f)"
    want_eq "ask before pushing in $f" 0 "$(grep -cF 'ask the user before pushing' $f)"
  done
  want_ge1 "G-REPO-NOREPLY in the rule" "$(grep -c 'G-REPO-NOREPLY' $r 2>/dev/null)"
  want_ok "CLAUDE.md goals" scripts/goals.sh G-REPO-CLAUDEMD G-RD-CLAUDEMD G-QC-CLAUDEMD
}

goal_G_DS_HOOK() {
  want_re "pre-push" '^pre-push: 2 cases, 0 failed$' "$(bash scripts/test-pre-push.sh 2>&1 | tail -n 1)"
  want_eq "hook executable in git" 1 "$(git ls-files -s .githooks/pre-push | grep -c '^100755 ')"
}

goal_G_DS_NOREPLY() {
  want_tail_failed0 "test-goals" test-goals scripts/test-goals.sh
  want_eq "noreply cases" 4 "$(grep -c '^noreply_case ' scripts/test-goals.sh)"
}

goal_G_DS_CI_AGENTS() {
  local a=.github/workflows/agents.yml
  want_eq "push trigger" 1 "$(grep -c '^  push:' $a 2>/dev/null)"
  want_eq "path filters" 0 "$(grep -cE 'paths(-ignore)?:' $a 2>/dev/null)"
  want_eq "full history" 1 "$(grep -c 'fetch-depth: 0' $a 2>/dev/null)"
  want_ge1 "node from toolchain.txt" "$(grep -c '$1 == "node"' $a 2>/dev/null)"
  want_eq "noreply step" 1 "$(grep -c 'goals.sh G-REPO-NOREPLY' $a 2>/dev/null)"
  want_eq "generate check step" 1 "$(grep -c 'rulesync.sh generate --check' $a 2>/dev/null)"
}

goal_G_DS_CI_AGENTS_RUN() {
  local c
  c=$(git rev-parse -q --verify "$(sed -nE "s/^- Plans-only commit for agents\.yml: \`([0-9a-f]{7,40})\`.*/\1/p" $PLAN_DS | head -n 1)^{commit}")
  want_eq "files outside plans/" 0 "$(git diff-tree --no-commit-id --name-only -r $c | grep -vc '^plans/')"
  want_eq "agents run" success "$(gh run list --workflow agents.yml --commit $c --json conclusion --jq '.[0].conclusion' 2>&1)"
}

goal_G_DS_SETUP() {
  want_tail_failed0 "test-setup" setup scripts/test-setup.sh
  want_eq "install commands" 0 "$(grep -cE '\b(sudo|apt(-get)?|brew install|pip3? install|python3? -m pip|npm (install|i|ci)|curl|wget)\b' scripts/setup.sh 2>/dev/null)"
}

goal_G_DS_CONCEPT16() {
  want_eq "section 16" 0 "$(grep -c '^## 16\.' docs/concept.md)"
  want_eq "last section" 15 "$(grep -oE '^## [0-9]+\.' docs/concept.md | tail -n 1 | tr -dc '0-9')"
}

goal_G_DS_ENTRY_DOCS() {
  local w g p
  w=$(sed -n '/^## Where things are/,/^## [^W]/p' CONTRIBUTING.md)
  for p in docs/ plans/ reference/ site/ README .rulesync/ CLAUDE.md AGENTS.md; do
    want_ge1 "where row $p" "$(grep '^| ' <<< "$w" | grep -cF "$p")"
  done
  g=$(sed -n '/^## Getting started/,/^## [^G]/p' CONTRIBUTING.md)
  for p in scripts/setup.sh scripts/goals.sh .rulesync/; do
    want_ge1 "getting started $p" "$(grep -cF "$p" <<< "$g")"
  done
  want_ge1 "README reference" "$(grep -cF 'reference/' README.md)"
  want_ge1 "pointer line" "$(grep -cF 'plans/ozen-dev-setup.md' plans/ozen-dev-environment.md)"
}

goal_G_DS_TRANSLATION() {
  want_re "translation" '^translation: 6 files, 0 problems$' \
    "$(python3 -B scripts/check-translation.py --base ds-start --head ds-end docs/concept.md docs/prototype-report.md \
         plans/ozen-roadmap.md plans/ozen-syntax-refresh.md plans/ozen-readme-compact.md plans/ozen-quantity-checks.md 2>/dev/null | tail -n 1)"
  want_tail_failed0 "test-check-translation" check-translation scripts/test-check-translation.sh
}

goal_G_DS_GOALS_SAME() {
  pass "retired by D159"
}

goal_G_DS_CONCEPT_GOALS() {
  local ids
  want_eq "Japanese in concept goals" 0 \
    "$(awk '/^[a-z_A-Z0-9]+\(\) \{/ {n=$1; b=""} {b=b "\n" $0} /^}/ {if (n ~ /^goal_G_/ && b ~ /docs\/concept\.md/) print b}' scripts/goals.sh |
       grep -cP '[\x{3040}-\x{30ff}\x{4e00}-\x{9fff}]')"
  ids=$(awk '/^[a-z_A-Z0-9]+\(\) \{/ {n=$1; b=""} {b=b "\n" $0} /^}/ {if (n ~ /^goal_G_/ && b ~ /docs\/concept\.md/) print n}' scripts/goals.sh |
    sed 's/^goal_//; s/()$//; s/_/-/g')
  want_ok "concept goals" scripts/goals.sh $ids
}

goal_G_DS_JA_PLANS() {
  ds_tag
  want_eq "Japanese plans changed" 0 "$(ds_files | grep -cxE 'plans/ozen-(cooking-feedback|authoring-support)\.md')"
}

goal_G_DS_REFERENCE() {
  want_eq "reference files" 6 "$(ls reference 2>/dev/null | grep -c '\.md$')"
  want_eq "reference names" "README.md agents-template.md ai-guide.md diagnostics.md language.md std.md " "$(ls reference 2>/dev/null | sort | tr '\n' ' ')"
  want_re "examples" '^readme: [0-9]+ examples, 0 mismatches$' \
    "$(scripts/check-readme-example.sh --readme reference/language.md --ozen $OZ 2>&1 | tail -n 1)"
  want_eq "guide markers" 2 "$(grep -cE '^<!-- ai-guide:(begin|end) -->$' reference/language.md 2>/dev/null)"
  want_eq "Japanese characters" 0 "$(cat reference/*.md 2>/dev/null | grep -cP '[\x{3040}-\x{30ff}\x{4e00}-\x{9fff}]')"
}

goal_G_DS_REFGEN() {
  want_re "refgen" '^refgen: 3 files, 0 differ$' "$(python3 -B tools/refgen/refgen.py --check 2>&1 | tail -n 1)"
  want_tail_failed0 "test-refgen" refgen scripts/test-refgen.sh
  want_eq "std entries" "$($OZ debug definitions 2>/dev/null | python3 -c 'import json,sys; print(sum(1 for d in json.load(sys.stdin)["definitions"] if d["kind"] == "action" and d["module"].startswith("std.") and not d["local"]))')" \
    "$(grep -c '^## `' reference/std.md)"
  want_eq "diagnostic entries" "$(grep -c '^OZNI_DIAG(' core/src/diag_codes.def)" "$(grep -c '^## [A-Z]\{3\}[0-9]\{3\} ' reference/diagnostics.md)"
  want_eq "guide size" ok "$([ "$(wc -c < reference/ai-guide.md)" -le 65536 ] 2>/dev/null && echo ok)"
}

goal_G_DS_INIT() {
  want_re "cli" '^cli: [0-9]+ cases, 0 failed$' "$(scripts/run-cli-tests.sh $OZ tests/cli 2>&1 | tail -n 1)"
  want_eq "init cases" 10 "$(ls tests/cli/init-*.sh 2>/dev/null | wc -l)"
  want_ge1 "usage" "$($OZ 2>&1 | grep -c 'ozen init')"
  want_ge1 "cli/README.md" "$(grep -c 'ozen init' cli/README.md)"
}

goal_G_DS_VERSION() {
  want_eq "literal ozenVersion" 0 "$(grep -rlE '"ozenVersion":"[0-9]' tests/golden | wc -l)"
  want_eq "SARIF placeholder" 1 "$(grep -c '{{STD_VERSION}}' tests/golden/api/sarif-mapping.out)"
  want_eq "package versions changed" 0 \
    "$(git diff --diff-filter=M ds-start -- samples tests ':!tests/golden/bundle/std-version-check.*' ':!tests/golden/packages/requires-newer-minor/*' | grep -E '^[-+][^-+]' |
       grep -cE '(version|std): "[0-9]')"
  want_tail_failed0 "test-bump-version" bump-version scripts/test-bump-version.sh
  want_eq "roadmap reads" 0 "$(sed -n '/^goal_G_REPO_VERSION/,/^}/p' scripts/goals.sh | grep -c 'PLAN')"
  want_eq "end-tag reads" 3 \
    "$(sed -n '/^goal_G_\(RD\|QC\|FB\)_VERSION/,/^}/p' scripts/goals.sh | grep -cE 'git show (readme|qc|fb)-end:VERSION')"
  want_ok "version goals" scripts/goals.sh G-REPO-VERSION G-RD-VERSION G-QC-VERSION G-FB-VERSION G-CORE-GOLDEN
}

goal_G_DS_RELEASE_LOCAL() {
  want_tail_failed0 "test-check-release-tag" release-tag scripts/test-check-release-tag.sh
  want_tail_failed0 "test-make-release" release scripts/test-make-release.sh
}

goal_G_DS_RELEASE_WORKFLOW() {
  local f=.github/workflows/release.yml out
  want_eq "tag trigger" 1 "$(grep -cE "tags: *\[ *'?v\*'? *\]" $f 2>/dev/null)"
  want_eq "other triggers" 0 "$(grep -cE '^\s*(branches|pull_request|workflow_dispatch|schedule):' $f 2>/dev/null)"
  out=$(scripts/check-release-tag.sh --workflow-first-step $f 2>&1)
  want_re "first steps" '^ok [A-Za-z0-9_-]+$' "$out"
  want_eq "contents: write" 1 "$(grep -cE '^\s*contents: write' $f 2>/dev/null)"
  want_eq "other secrets" 0 "$(grep -oiE "secrets(\.[a-z0-9_]+|\[[^]]*\])" $f 2>/dev/null | grep -vc '^secrets\.GITHUB_TOKEN$')"
  want_eq "gh release create" 1 "$(grep -c 'gh release create' $f 2>/dev/null)"
  want_eq "lipo -archs" 1 "$(grep -c 'lipo -archs' $f 2>/dev/null)"
  want_eq "universal build" 1 "$(grep -c 'CMAKE_OSX_ARCHITECTURES="arm64;x86_64"' $f 2>/dev/null)"
  want_eq "both architectures checked" 2 "$(grep -cE 'case " \$archs " in \*" (x86_64|arm64) "\*\) ;; \*\) exit 1 ;; esac' $f 2>/dev/null)"
  want_eq "publish waits for every build" "[linux, macos, wasm]" "$(sed -nE 's/^    needs: (.*)$/\1/p' $f 2>/dev/null)"
}

goal_G_DS_RELEASE_PUBLISHED() {
  local v t d out
  v=$(cat VERSION); t="v$v"
  want_eq "assets" 4 "$(gh release view "$t" --json assets --jq '.assets[].name' 2>/dev/null |
    grep -cxE "ozen-$v-(linux-x86_64\.tar\.gz|macos-universal\.tar\.gz|wasm\.zip)|SHA256SUMS")"
  d=build/ds-release; rm -rf $d; mkdir -p $d
  out=$(gh release download "$t" -D $d 2>&1 &&
    cd $d && sha256sum -c SHA256SUMS | grep -c ': OK$' && tar xzf ozen-$v-linux-x86_64.tar.gz && ozen-$v/bin/ozen --version)
  want_eq "downloaded archives" "3
ozen $v" "$out"
  want_eq "release run" success \
    "$(gh run list --workflow release.yml --commit "$(git rev-list -n 1 "$t" 2>/dev/null)" --json conclusion --jq '.[0].conclusion' 2>&1)"
  want_eq "guide at the tag" reference/ai-guide.md \
    "$(gh api "repos/atsuki-seo/Ozen/contents/reference/ai-guide.md?ref=$t" --jq .path 2>&1)"
}

goal_G_DS_SITE() {
  want_eq "reference link" 1 "$(grep -cF 'https://github.com/atsuki-seo/Ozen/tree/main/reference"' site/index.html)"
  want_eq "releases link" 1 "$(grep -cF 'https://github.com/atsuki-seo/Ozen/releases' site/index.html)"
  want_eq "link texts" 2 "$(grep -oE '>(Reference|Releases)</a>' site/index.html | sort -u | wc -l)"
  want_ge1 "reference on GitHub" "$(gh api 'repos/atsuki-seo/Ozen/contents/reference?ref=main' --jq length 2>&1)"
  want_eq "pages run" success \
    "$(c=$(git log --format=%H -1 -- site/index.html)
       gh run list --workflow pages.yml --limit 20 --json headSha,conclusion --jq '.[] | .headSha + " " + .conclusion' 2>/dev/null |
         while read -r h r; do git merge-base --is-ancestor "$c" "$h" 2>/dev/null && { echo "$r"; break; }; done)"
}

goal_G_DS_GOLDEN_SAME() {
  local norm='s/"ozenVersion":"[^"]*"/"ozenVersion":"V"/g; s/"name":"ozen","version":"[^"]*"/"name":"ozen","version":"V"/g; s/\{\{STD_VERSION\}\}/V/g'
  ds_tag
  want_eq "changed expectations" 0 \
    "$(ds_files | sort -u | grep -E '^tests/golden/.*\.out$' | grep -vE '^tests/golden/(bundle/std-version-check|packages/requires-newer-minor/)' |
       while read -r f; do cmp -s <(git show ds-start:"$f" 2>/dev/null | sed -E "$norm") <(git show ds-end:"$f" 2>/dev/null | sed -E "$norm") || echo "$f"; done |
       wc -l)"
}

goal_G_DS_SCOPE() {
  ds_tag
  want_eq "files outside scope" 0 "$(ds_files | sort -u | grep -vxEf <(cut -d' ' -f1 scripts/ds-scope.txt 2>/dev/null) | wc -l)"
  want_eq "empty lines" 0 "$(grep -c '^$' scripts/ds-scope.txt 2>/dev/null)"
  want_eq "scope list = 4.13" "" \
    "$(diff <(sed -n '/^### 4\.13/,/^### 4\.14/p' $PLAN_DS | grep -oE '`[^`]+`' | tr -d '`' | sort -u) \
            <(cut -d' ' -f2- scripts/ds-scope.txt 2>/dev/null | sort -u))"
}

goal_G_DS_SELFTESTS() {
  local s
  for s in rulesync.sh setup.sh check-translation.py bump-version.sh check-release-tag.sh make-release.sh; do
    want_eq "selftest $s" 1 "$(grep -cxE "scripts/$s (@[a-z]+ )?scripts/test-${s%.*}.sh" scripts/selftests.txt)"
  done
  want_eq "dist/ ignored" 1 "$(grep -cx 'dist/' .gitignore)"
}

goal_G_DS_AUDIT() {
  want_ge1 "audit records" "$(grep -cE '^- Coverage audit: [0-9]+ findings, [0-9]+ taken' $PLAN_DS)"
}

goal_G_RC_DECISIONS() {
  want_eq "decided" 19 "$(grep -c '^### D[0-9]*\. .*\[decided\]' $PLAN_RC)"
  want_eq "open" 0 "$(grep -c '^### D[0-9]*\. .*\[open\]' $PLAN_RC)"
  want_eq "decision lines" 19 "$(grep -c '^- \*\*Decision:\*\*' $PLAN_RC)"
}

goal_G_RC_COVERAGE() {
  want_eq "S items without a row" 0 \
    "$(diff <(sed -n '/^## 4\./,/^## 5\./p' $PLAN_RC | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
            <(sed -n '/^### 5\.3/,/^## 6\./p' $PLAN_RC | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u) | wc -l)"
  want_eq "hand-over items without a reason" 0 \
    "$(sed -n '/^## 8\./,/^## 9\./p' $PLAN_RC | grep '^- ' | grep -v 'Reason a command cannot decide:' | wc -l)"
}

goal_G_RC_PLAN_NAMES() {
  want_re "plan-tests" '^plan-tests: [0-9]+ names, 0 missing$' "$(scripts/check-plan-tests.sh --tree lr-start $PLAN_RC 2>/dev/null | tail -n 1)"
}

goal_G_RC_PLAN_TESTS() {
  local out
  out=$(scripts/check-plan-tests.sh --mutations $PLAN_RC 2>/dev/null | tail -n 1)
  want_re "mutations" '^mutations: [0-9]+ rows, [0-9]+ recorded$' "$out"
  want_eq "rows = recorded" "$(last_num "$out" 1)" "$(last_num "$out" 2)"
}

goal_G_RC_GOLDEN() {
  local out n
  out=$(scripts/run-golden.sh $OZ tests/golden/record 2>&1 | tail -n 1)
  n=$(sed -n '/^### 5\.3/,/^## 6\./p' $PLAN_RC | grep -oE 'cgolden/record/[a-z0-9-]+' | sort -u | wc -l)
  want_re "golden" '^golden: [0-9]+ passed, 0 failed, 0 timed out$' "$out"
  want_eq "entries at lr-start >= names in 5.3 ($n)" 1 "$([ "$(tag_goldens lr-start tests/golden/record | wc -l)" -ge "$n" ] 2>/dev/null && echo 1)"
}

goal_G_RC_GOLDEN_SAME() {
  want_ok "tag mixture-end" git rev-parse -q --verify refs/tags/mixture-end
  want_eq "existing test files changed or removed" 0 \
    "$(git diff --name-only --diff-filter=MDR mixture-end rc-end -- tests/golden tests/cli renderers/test | grep -vx 'tests/golden/api/local-not-listed.out' | wc -l)"
  want_eq "lines deleted from local-not-listed.out" 0 \
    "$(diff <(git show mixture-end:tests/golden/api/local-not-listed.out | sed 's/,$//') <(git show rc-end:tests/golden/api/local-not-listed.out | sed 's/,$//') | grep -c '^<')"
}

goal_G_RC_STD_SAME() {
  want_eq "stdlib diff" "" "$(git diff --stat rc-start rc-end -- stdlib ':!stdlib/package.ozen')"
  want_eq "package.ozen lines other than version" 0 \
    "$(git diff rc-start rc-end -- stdlib/package.ozen | grep -E '^[-+][^-+]' | grep -vcE '^[-+] *version: *"[0-9.]+"$')"
}

goal_G_RC_CLI() {
  local d
  d=$(mktemp -d)
  cp tests/cli/lib.sh tests/cli/record-*.sh "$d" 2>/dev/null
  want_eq "record cases at lr-start" 6 "$(git ls-tree --name-only lr-start tests/cli/ | grep -c '^tests/cli/record-.*\.sh$')"
  want_re "cli" '^cli: [0-9]+ cases, 0 failed$' "$(scripts/run-cli-tests.sh $OZ "$d" 2>&1 | tail -n 1)"
  rm -rf "$d"
}

goal_G_RC_REND() {
  local out
  out=$(node --test --test-reporter=tap 'renderers/test/record-*.test.mjs' 2>&1 | grep -E '^# (pass|fail)')
  want_re "pass" '^[1-9][0-9]*$' "$(sed -n 's/^# pass //p' <<< "$out")"
  want_eq "fail" 0 "$(sed -n 's/^# fail //p' <<< "$out")"
}

goal_G_RC_DIAG() {
  local g
  want_eq "new lines after TYP026" "" \
    "$(diff <(git show rc-end:core/src/diag_codes.def | sed -n '/TYP026/,$p' | sed 1d | tr -d ' ') \
            <(printf 'OZNI_DIAG(%s)\n' TYP025,TYP,recordMark,ERROR REC003,REC,servingsMissing,ERROR TYP024,TYP,unstatedPlace,ERROR \
                REC001,REC,amountMissing,ERROR REC002,REC,defaultArgument,ERROR REC008,REC,inlineIngredient,ERROR SCH012,SCH,durationUnknown,WARNING \
                REC004,REC,positionMissing,ERROR REC005,REC,sourceMissing,ERROR REC006,REC,unknownPosition,ERROR NAM022,NAM,unknownAnnotation,ERROR \
                REC007,REC,uncoveredLine,ERROR) 2>&1)"
  want_eq "deleted lines" 0 "$(git diff rc-start rc-end -- core/src/diag_codes.def | grep -c '^-OZNI_DIAG')"
  for g in G-CORE-DIAG-REGISTRY G-STD-PHRASES G-TYPE-SEVERITY-TABLE; do
    want_ok "$g" scripts/goals.sh $g
  done
  want_eq "ARG_KINDS entries" 12 \
    "$(grep -cE '^  (amountMissing|defaultArgument|servingsMissing|positionMissing|sourceMissing|unknownPosition|uncoveredLine|inlineIngredient|unknownAnnotation|unstatedPlace|recordMark|durationUnknown):' <(git show rc-end:renderers/lib/names.mjs))"
}

goal_G_RC_ORIGINS() {
  local out
  out=$(scripts/check-record-origins.py --ozen $OZ --schema schemas/result.schema.json tests/golden/record 2>&1 | tail -n 1)
  want_re "record-origins" '^record-origins: [0-9]+ outputs, 0 problems, 0 enumeration values unseen$' "$out"
  want_eq "outputs >= 20" 1 "$([ "$(last_num "$out" 1)" -ge 20 ] 2>/dev/null && echo 1)"
  want_eq "schema enumerations = 4.14" "" "$(scripts/check-record-origins.py --schema schemas/result.schema.json --lists $PLAN_RC 2>&1)"
  want_tail_failed0 "test-check-record-origins" check-record-origins scripts/test-check-record-origins.sh
}

goal_G_RC_ANNOTATIONS() {
  pass "retired by D159"
}

goal_G_RC_GRAMMAR() {
  want_ok "G-CORE-GRAMMAR" scripts/goals.sh G-CORE-GRAMMAR
  want_eq "fuzz dictionary" 1 "$(grep -c '"unstated"' core/fuzz/ozen.dict)"
}

goal_G_RC_SYNTAX_LIST() {
  want_ge1 "records section" "$(grep -c '^## Records' reference/language.md)"
  want_eq "items missing from the reference" 0 \
    "$(sed -n '/^### 4\.14/,/^### 4\.15/p' $PLAN_RC | grep '^| ' | grep -vE '^\| (Kind|---|Diagnostics|Phrases|Grammar|Built-in)' |
       grep -oE '`[^`]+`' | sort -u |
       while read -r w; do sed -n '/^## Records/,/^## /p' reference/language.md | grep -qF -- "$w" || echo "$w"; done | wc -l)"
}

goal_G_RC_DOCS() {
  local g w
  for g in G-DS-REFGEN G-DS-REFERENCE; do
    want_ok "$g" scripts/goals.sh $g
  done
  want_ge1 "durationUnknown in diagnostics.md" "$(grep -c 'durationUnknown' reference/diagnostics.md)"
  want_ge1 "REC008 in ai-guide.md" "$(grep -c 'REC008' reference/ai-guide.md)"
  want_ge1 "REC in the category table of concept.md" "$(grep -c '^| `REC` |' docs/concept.md)"
  want_ge1 "REC example in severity-examples.txt" "$(grep -c 'REC:' core/tests/severity-examples.txt)"
  for w in '--record' 'debug record' '--emit record'; do
    want_ge1 "cli/README.md: $w" "$(grep -cF -- "$w" cli/README.md)"
  done
  for w in '[unstated]' '`REC`' '@supplied' '@notRecorded' '@lines' '@cue' '--emit record' 'continuation'; do
    want_ge1 "docs/concept.md: $w" "$(grep -cF -- "$w" docs/concept.md)"
  done
}

goal_G_RC_NO_THIRD_PARTY() {
  local n
  n=$(grep -c . scripts/rc-third-party.txt 2>/dev/null)
  want_eq "patterns >= 20 ($n)" 1 "$([ "${n:-0}" -ge 20 ] && echo 1)"
  want_eq "matches" 0 "$(git grep -nEi -f scripts/rc-third-party.txt -- . ':!scripts/rc-third-party.txt' | wc -l)"
}

goal_G_RC_SCOPE() {
  local c
  want_ok "tag rc-start" git rev-parse -q --verify refs/tags/rc-start
  want_ok "tag mixture-start" git rev-parse -q --verify refs/tags/mixture-start
  want_ok "tag mixture-end" git rev-parse -q --verify refs/tags/mixture-end
  want_eq "files outside scope" 0 \
    "$(for c in $(git rev-list --no-merges $RC | grep -vxFf <(git rev-list $MIX)); do git diff-tree --no-commit-id --name-only -r "$c"; done | sort -u |
       grep -vxEf scripts/rc-scope.txt | wc -l)"
  want_eq "lines that match every path" 0 "$(grep -cxE '\.\*|\.\+' scripts/rc-scope.txt)"
  want_eq "empty lines" 0 "$(grep -c '^$' scripts/rc-scope.txt)"
}

goal_G_RC_SELFTESTS() {
  want_eq "selftest check-record-origins" 1 \
    "$(grep -cx 'scripts/check-record-origins.py scripts/test-check-record-origins.sh' scripts/selftests.txt)"
  want_eq "selftest check-record-annotations" 1 \
    "$(grep -cx 'scripts/check-record-annotations.sh scripts/test-check-record-annotations.sh' scripts/selftests.txt)"
}

goal_G_RC_RANGES() {
  want_ok "tag ds-end" git rev-parse -q --verify refs/tags/ds-end
  want_eq "DS range" "DS=ds-start..ds-end" "$(grep -E '^DS=' scripts/goals.sh)"
  want_ok "G-DS-SCOPE" scripts/goals.sh G-DS-SCOPE
}

goal_G_RC_VERSION() {
  want_ok "G-REPO-VERSION" scripts/goals.sh G-REPO-VERSION
  want_eq "VERSION at rc-end" 0.2.0 "$(git show rc-end:VERSION)"
}

goal_G_RC_AUDIT() {
  want_ge1 "audit records" "$(grep -cE '^- Coverage audit: [0-9]+ findings, [0-9]+ taken' $PLAN_RC)"
}

lr_selftest() {
  want_re "$1" ' 0 failed$' "$(bash "scripts/$1" 2>&1 | tail -n 1)"
}

lr_goal_exit0() {
  local g
  for g in "$@"; do want_ok "$g" scripts/goals.sh "$g"; done
}

goal_G_LR_DECISIONS() {
  want_eq "decided" 37 "$(grep -c '^### D[0-9]*\. .*\[decided\]' $PLAN_LR)"
  want_eq "open" 0 "$(grep -c '^### D[0-9]*\. .*\[open\]' $PLAN_LR)"
  want_eq "decision lines" 37 "$(grep -c '^- \*\*Decision:\*\*' $PLAN_LR)"
}

goal_G_LR_COVERAGE() {
  want_eq "S items without a row" "" \
    "$(diff <(sed -n '/^## 4\./,/^## 5\./p' $PLAN_LR | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
            <(sed -n '/^### 5\.3/,/^## 6\./p' $PLAN_LR | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u))"
  want_eq "hand-over items without a reason" 0 \
    "$(sed -n '/^## 8\./,/^## 9\./p' $PLAN_LR | grep '^- ' | grep -vc 'Reason a command cannot decide:')"
}

goal_G_LR_PLAN_NAMES() {
  want_re "plan-tests" '^plan-tests: [1-9][0-9]* names, 0 missing$' "$(scripts/check-plan-tests.sh $PLAN_LR 2>/dev/null | tail -n 1)"
}

goal_G_LR_PLAN_TESTS() {
  local out m
  out=$(scripts/check-plan-tests.sh --mutations $PLAN_LR 2>/dev/null | tail -n 1)
  m=$(last_num "$out" 1)
  want_eq "mutations" "mutations: $m rows, $m recorded" "$out"
}

goal_G_LR_RANGES() {
  local n
  want_ok "tag rc-end" git rev-parse -q --verify refs/tags/rc-end
  want_ok "tag lr-start" git rev-parse -q --verify refs/tags/lr-start
  want_eq "RC range" "RC=rc-start..rc-end" "$(grep -E '^RC=' scripts/goals.sh)"
  lr_goal_exit0 G-RC-SCOPE G-RC-GOLDEN-SAME G-RC-STD-SAME G-RC-DIAG G-RC-VERSION G-FB-PRELUDE G-RF-GOLDEN-COUNT G-QC-GOLDEN-ARGS G-PLAN-TESTS-EXIST
  n=$(grep -cE '^- Earlier goal: G-[A-Z0-9-]+ — (rule [123]|D158)' $PLAN_LR)
  want_eq "records of changed earlier goals >= 26 ($n)" 1 "$([ "$n" -ge 26 ] && echo 1)"
}

goal_G_LR_GOLDEN() {
  local d n=0
  for d in removed actiondef defs langitems argcheck composite result config people control stages silent; do
    [ -d tests/golden/$d ] || continue
    n=$((n + 1))
    want_re "golden $d" '^golden: [1-9][0-9]* passed, 0 failed, 0 timed out$' "$(scripts/run-golden.sh $OZ tests/golden/$d 2>&1 | tail -n 1)"
  done
  want_ge1 "new golden folders" "$n"
}

goal_G_LR_SILENT() {
  want_eq "silent" "silent: 80 rows, 75 goldens, 5 CLI tests, 0 missing, 0 goldens without the codes or texts of their row" \
    "$(scripts/check-silent-cases.py --plan $PLAN_LR tests/golden/silent tests/cli 2>/dev/null | tail -n 1)"
  lr_selftest test-check-silent-cases.sh
}

goal_G_LR_REMOVED() {
  local out
  out=$(scripts/check-removed.sh $OZ --plan $PLAN_LR 2>/dev/null; echo "exit $?")
  want_re "removed" '^removed: 14 words, 14 goldens, [1-9][0-9]* files checked, 0 with SYN018$' "$(tail -n 2 <<< "$out" | head -n 1)"
  want_eq "check-removed" "exit 0" "$(tail -n 1 <<< "$out")"
  lr_selftest test-check-removed.sh
}

goal_G_LR_GRAMMAR() {
  lr_goal_exit0 G-CORE-GRAMMAR
  want_eq "removed rule names" 0 \
    "$(grep -cwE 'parallel|branch|for|macro|quote|splice|where|where_item|requires|tool|resource|link' \
         <(grep -oE '^[a-z_]+ +:=' core/grammar.ebnf; grep -oE 'OZNI_RULE\([a-z_]+\)' core/src/rules.def))"
  want_eq "declarations" "" \
    "$(diff <(sed -n '/^decl  *:=/,/;/p' core/grammar.ebnf | grep -oE '\b[a-z_]+\b' | grep -vx decl | sort -u) \
            <(printf '%s\n' dimension unit axis enum trait ingredient kind vessel dirt alias rule property source action extend recipe menu kitchen options type_decl | sort -u) 2>&1)"
  want_eq "dictionary entries of removed words" 0 \
    "$(grep -cE '^"(parallel|branch|macro|quote|for|where|requires|tool|resource|<->)"' core/fuzz/ozen.dict)"
}

goal_G_LR_LANG_ITEMS() {
  want_re "lang-items" '^lang-items: [1-9][0-9]* rows, 0 not declared, 0 literals outside the table and the allow list$' \
    "$(scripts/check-lang-items.py --table core/src/lang_items.def --std stdlib --core core/src --allow scripts/lang-items-allow.txt 2>/dev/null | tail -n 1)"
  want_eq "allow lines without a reason" 0 "$(grep -vcE '^[A-Za-z]+ +# .+' scripts/lang-items-allow.txt 2>/dev/null)"
  want_eq "table of 4.15 = lang_items.def" "" \
    "$(diff <(sed -n '/^\*\*Compiler-known names\*\*/,/^### 4\.16/p' $PLAN_LR | grep '^| ' | sed 1,2d | cut -d'|' -f3 | grep -oE '`[A-Za-z]+`' | tr -d '`' | sort -u) \
            <(grep -oE '^OZNI_LANG\([A-Za-z]+' core/src/lang_items.def 2>/dev/null | cut -d'(' -f2 | sort -u) 2>&1)"
  lr_selftest test-check-lang-items.sh
}

goal_G_LR_FIELDS() {
  want_eq "table of 4.15 = debug fields" "" \
    "$(diff <(scripts/plan-tables.py fields $PLAN_LR | LC_ALL=C sort) <($OZ debug fields 2>/dev/null | awk '{print $1, $2}' | LC_ALL=C sort) 2>&1)"
  want_ge1 "fields printed" "$($OZ debug fields 2>/dev/null | wc -l)"
  want_eq "fields missing in the reference" 0 \
    "$($OZ debug fields 2>/dev/null | awk '{print $2}' | sort -u | while read -r f; do grep -qF -- "\`$f\`" reference/language.md || echo "$f"; done | wc -l)"
}

goal_G_LR_ANNOTATIONS() {
  local out n
  want_eq "table of 4.15 = debug annotations" "" \
    "$(diff <(scripts/plan-tables.py annotations $PLAN_LR | LC_ALL=C sort) <($OZ debug annotations 2>/dev/null | LC_ALL=C sort) 2>&1)"
  out=$(scripts/check-annotations.sh $OZ 2>&1 | tail -n 1)
  n=$(last_num "$out" 1)
  want_re "annotations" '^annotations: [1-9][0-9]* files, [0-9]+ checked, 0 with NAM022$' "$out"
  want_eq "every file checked" "annotations: $n files, $n checked, 0 with NAM022" "$out"
  lr_selftest test-check-annotations.sh
}

goal_G_LR_DIAG() {
  want_eq "new lines after REC007" "" \
    "$(diff <(sed -n '/REC007/,$p' core/src/diag_codes.def | sed 1d | tr -d ' ') \
            <(printf 'OZNI_DIAG(%s)\n' SYN018,SYN,removedSyntax,ERROR NAM023,NAM,unknownField,ERROR NAM024,NAM,reservedName,ERROR \
                TYP027,TYP,effectLost,ERROR TYP028,TYP,effectForm,ERROR TYP029,TYP,declarationKind,ERROR TYP030,TYP,peopleCount,ERROR \
                TYP031,TYP,pickUnmatched,ERROR TYP032,TYP,durationMissing,ERROR KIT005,KIT,vesselMissing,ERROR ASM009,ASM,notEvaluated,INFO) 2>&1)"
  want_eq "deleted lines" 0 "$(git diff lr-start -- core/src/diag_codes.def | grep -c '^-OZNI_DIAG')"
  want_eq "retired codes" "" \
    "$(diff <(sort core/tests/diag-retired.txt 2>&1) <(printf '%s\n' LIN004 NAM016 SYN012 SYN013 SYN014 TYP010 TYP016) 2>&1)"
  want_eq "golden outputs with a retired code" 0 \
    "$(grep -rlE '(LIN004 parallelConsume|SYN012 quotePlacement|SYN013 spliceOutsideQuote|SYN014 macroBody|NAM016 undefinedInMacro|TYP016 spliceNotName|TYP010 whereUnsatisfied)' tests/golden --include='*.out' | wc -l)"
  want_eq "uses of a retired name in the code" 0 \
    "$(grep -cE 'OZNI_D_(LIN_parallelConsume|SYN_quotePlacement|SYN_spliceOutsideQuote|SYN_macroBody|NAM_undefinedInMacro|TYP_spliceNotName|TYP_whereUnsatisfied)' core/src/*.c cli/src/*.c | awk -F: '{n+=$2} END {print n+0}')"
  lr_goal_exit0 G-CORE-DIAG-REGISTRY G-CORE-DIAG-APPEND G-STD-PHRASES G-TYPE-SEVERITY-TABLE
}

goal_G_LR_STD() {
  want_eq "std-check" "result ok errors=0 warnings=0 infos=0" "$($OZ debug std-check 2>&1 | tail -n 1)"
  want_eq "files of stdlib with old forms or removed vocabulary" 0 \
    "$(git grep -cE ': T[<,)]|-> T\b|uses .* for |^resource |steps \{ *boil|^enum FatLevel|before dessert|@info' -- stdlib | wc -l)"
  want_eq "Tofu and Banana with prep" 2 \
    "$($OZ debug definitions 2>/dev/null | python3 -c 'import json,sys
d = json.load(sys.stdin)["definitions"]
print(sum(1 for i in d if i["kind"] == "ingredient" and i["name"] in ("Tofu", "Banana")
          and any(m.get("field") == "axes" and "prep" in [v["text"] for v in m["values"]] for m in i["members"])))' 2>&1)"
  want_eq "durations checked by stdcheck" "" \
    "$(scripts/goals.sh G-STD-PROVENANCE 2>&1 | grep -oE 'provenance: [0-9]+ values' | diff - tests/lr/stdcheck-durations-at-start.txt 2>&1)"
  lr_selftest test-stdcheck-takes.sh
}

goal_G_LR_STD_SAME() {
  want_eq "std-same" "std-same: 33 actions, 0 differences" \
    "$(scripts/check-std-same.py --before tests/lr/definitions-at-start.json --ozen $OZ --composite-axes 2>/dev/null | tail -n 1)"
  lr_selftest test-check-std-same.sh
}

goal_G_LR_SAMPLES() {
  lr_goal_exit0 G-SAMPLE-CHECK
  want_eq "servings inside a choose" 0 "$(grep -rnE 'choose .*servings:' samples | wc -l)"
  want_eq "sample files with old forms" 0 "$(git grep -cE 'kitchen [A-Za-z]+ *: *Options|Person \{|people: \[' -- samples | wc -l)"
  want_eq "expectations dropped and not listed" 0 \
    "$(git diff lr-start -- 'samples/*/expect.yaml' | grep -E '^-[^-]' | sed 's/^-//' | grep -vxFf tests/lr/changed-expect.txt | wc -l)"
}

goal_G_LR_SAMPLES_SCHEDULE() {
  want_re "schedules" '^schedules: [1-9][0-9]* runs, 0 differ$' \
    "$(scripts/check-sample-schedules.py --before tests/lr/schedules-at-start --ozen $OZ samples 2>/dev/null | tail -n 1)"
  lr_selftest test-check-sample-schedules.sh
}

goal_G_LR_GOLDEN_ACCOUNTED() {
  local out
  out=$(scripts/check-golden-accounted.py --base lr-start --list tests/lr/changed-outputs.txt tests/golden 2>/dev/null | tail -n 1)
  want_eq "accounted" "accounted: $(last_num "$out" 1) changed outputs, $(last_num "$out" 1) listed" "$out"
  want_ok "no other problem" scripts/check-golden-accounted.py --base lr-start --list tests/lr/changed-outputs.txt tests/golden
  lr_selftest test-check-golden-accounted.sh
}

goal_G_LR_FORMATS() {
  local out n
  out=$(scripts/check-format-same.py --ozen $OZ tests/golden samples 2>/dev/null | tail -n 1)
  want_re "formats" '^formats: [1-9][0-9]* inputs, 0 differ$' "$out"
  n=$(($(scripts/golden-entries.sh tests/golden | wc -l) + $(grep -hcE '^  - name:' samples/*/expect.yaml | awk '{n+=$1} END {print n}')))
  want_eq "inputs >= goldens and sample runs ($n)" 1 "$([ "$(last_num "$out" 1)" -ge "$n" ] 2>/dev/null && echo 1)"
  lr_selftest test-check-format-same.sh
}

goal_G_LR_IR_INVARIANT() {
  local out
  out=$(scripts/check-ir-invariant.py --ozen $OZ --schema schemas/result.schema.json tests/golden samples 2>/dev/null | tail -n 1)
  want_re "ir-invariant" '^ir-invariant: [1-9][0-9]* results, 0 problems$' "$out"
  want_eq "results >= 300" 1 "$([ "$(last_num "$out" 1)" -ge 300 ] 2>/dev/null && echo 1)"
  lr_selftest test-check-ir-invariant.sh
}

goal_G_LR_CLI() {
  local d
  d=$(mktemp -d)
  cp tests/cli/lib.sh tests/cli/lr-*.sh "$d" 2>/dev/null
  want_eq "cli" "cli: 9 cases, 0 failed" "$(scripts/run-cli-tests.sh $OZ "$d" 2>&1 | tail -n 1)"
  rm -rf "$d"
}

goal_G_LR_REND() {
  local out
  out=$(node --test --test-reporter=tap 'renderers/test/lr-*.test.mjs' 2>&1 | grep -E '^# (pass|fail)')
  want_re "pass" '^# pass [1-9][0-9]*$' "$(grep '^# pass' <<< "$out")"
  want_eq "fail" "# fail 0" "$(grep '^# fail' <<< "$out")"
}

goal_G_LR_SCHEMA() {
  lr_goal_exit0 G-API-SCHEMA
  want_ge1 "schema fixes version 2" "$(grep -c '"const": 2' schemas/result.schema.json)"
  want_eq "output says version 2" 1 "$(cd samples/curryRice && "$root/$OZ" check --format json 2>/dev/null | grep -c '"schemaVersion":2')"
  want_eq "definitions dish and choice" 2 "$(python3 -c 'import json; p=json.load(open("schemas/result.schema.json"))["$defs"]["irnode"]["properties"]["inputs"]["items"]["properties"]; print(sum(k in p for k in ("dish", "choice")))')"
  want_eq "inputs of a plate" "inputs: 6 checked, 0 wrong" "$(python3 -c '
import json, jsonschema
d = json.load(open("schemas/result.schema.json"))["$defs"]
v = jsonschema.Draft202012Validator({"$defs": d, "$ref": "#/$defs/irnode/properties/inputs/items"})
cases = [({"node": 1, "part": None}, True), ({"node": 1, "part": None, "dish": "rice"}, True), ({"choice": 0}, True),
         ({"dish": "rice"}, False), ({"node": 1, "part": None, "choice": 0}, False), ({"choice": -1}, False)]
print("inputs: %d checked, %d wrong" % (len(cases), sum(v.is_valid(i) != ok for i, ok in cases)))' 2>&1)"
  want_re "schema" '^schema: [1-9][0-9]* results, 0 invalid$' \
    "$(scripts/check-ir-invariant.py --validate-only --ozen $OZ --schema schemas/result.schema.json tests/golden samples 2>/dev/null | tail -n 1)"
}

goal_G_LR_NO_OLD_FORMS() {
  want_eq "old forms" 0 \
    "$(git grep -nE ': T[<,)]|-> T\b|uses [^\n]* for |kitchen [A-Za-z]+ *: *Options|(^|[^A-Za-z])Person \{|people: \[' -- '*.ozen' 'README.md' 'cli/README.md' 'reference/*.md' 'docs/concept.md' 'site/index.html' \
         ':!tests/golden/removed' ':!tests/golden/silent' ':!tests/golden/people/diner-type.ozen' \
         ':!tests/golden/people/allergy-undefined-record-fields.ozen' | wc -l)"
}

goal_G_LR_DOCS() {
  local w
  lr_goal_exit0 G-DS-REFGEN G-DS-REFERENCE
  want_eq "removed words missing in the reference" 0 \
    "$(sed -n '/^- \*\*S[0-9]*\*\* Each construct of this table/,/^- \*\*S/p' $PLAN_LR | grep '^  | `' | cut -d'|' -f3 | sed 's/^ *`//; s/` *$//' |
       while read -r w; do sed -n '/^## Removed syntax/,/^## /p' reference/language.md | grep -qF -- "$w" || echo "$w"; done | wc -l)"
  for w in 'options ' 'diners' 'Food<' 'takes ' 'meta {' 'removedSyntax'; do
    want_ge1 "reference has '$w'" "$(grep -cF -- "$w" reference/language.md)"
  done
  for w in 'Food<' 'options ' 'diners' 'takes ' 'effectLost'; do
    want_ge1 "concept has '$w'" "$(grep -cF -- "$w" docs/concept.md)"
  done
  for w in 'debug fields' 'debug std-check' '--options'; do
    want_ge1 "cli README has '$w'" "$(grep -cF -- "$w" cli/README.md)"
  done
  want_ge1 "concept section on removed syntax" "$(grep -c '^### 4\.8 Removed' docs/concept.md)"
  want_eq "removed constructs in the concept" 0 \
    "$(awk '/^### 4\.8 Removed/{skip=1} /^### 4\.9|^## 5\./{skip=0} !skip' docs/concept.md |
       grep -cE 'parallel \{|branch [a-zA-Z]+ \{|^ *macro |quote \{|(^|[^{ ])\$[a-z]|[(,=] +\$[a-z]|for [a-z]+ in |\) *(-> *[A-Za-z<>:, ()]+)? *where |\) *requires |^ *tool |^ *resource |<->|before any use|uses [^\n]* for |steps \{ *[a-z]+;|kitchen [A-Za-z]+ *: *Options')"
}

goal_G_LR_REPLACED() {
  local n
  n=$(sed -n '/^## 9\./,/^## 10\./p' $PLAN_LR | grep -cE '^\| S[0-9]+ \|')
  want_eq "replaced items >= 14 ($n)" 1 "$([ "$n" -ge 14 ] && echo 1)"
}

goal_G_LR_SCOPE() {
  local c
  want_eq "files outside scope" 0 \
    "$(for c in $(git rev-list --no-merges $LR); do git diff-tree --no-commit-id --name-only -r "$c"; done | sort -u | grep -vxEf scripts/lr-scope.txt | wc -l)"
  want_eq "lines that match every path" 0 "$(grep -cxE '\.\*|\.\+' scripts/lr-scope.txt)"
  want_re "scope lines" '^scope: [1-9][0-9]* lines, 0 outside 4\.17$' "$(scripts/plan-tables.py scope-check $PLAN_LR scripts/lr-scope.txt 2>/dev/null | tail -n 1)"
}

goal_G_LR_SELFTESTS() {
  local s
  for s in check-silent-cases.py check-removed.sh check-lang-items.py check-annotations.sh check-std-same.py check-sample-schedules.py \
           check-golden-accounted.py check-format-same.py check-ir-invariant.py plan-tables.py; do
    want_eq "selftest $s" 1 "$(grep -c "^scripts/$s scripts/test-" scripts/selftests.txt)"
  done
  lr_goal_exit0 G-REPO-SELFTESTS
}

goal_G_LR_VERSION() {
  lr_goal_exit0 G-REPO-VERSION
  want_eq "VERSION" 0.3.0 "$(cat VERSION)"
}

goal_G_LR_AUDIT() {
  want_ge1 "audit records" "$(grep -cE '^- Coverage audit: [0-9]+ findings, [0-9]+ taken' $PLAN_LR)"
}

all_ids() {
  declare -F | sed -nE 's/^declare -f goal_(G_.*)$/\1/p' | tr '_' '-'
}

if [ "$list_only" -eq 1 ]; then
  all_ids
  exit 0
fi
results=""
if [ -n "$job" ]; then
  grep -qx -- "$job" ci/jobs.txt 2>/dev/null || { echo "unknown CI job: $job" >&2; exit 2; }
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
    if [ "$fails" -eq 0 ]; then echo "$id pass"; else echo "$id fail"; status=1; fi
  else
    echo "== $id"
    run_goal "$id" "$fn"
    if [ "$fails" -eq 0 ]; then
      echo "goal $id: pass ($checks checks)"
    else
      echo "goal $id: FAIL ($fails of $checks checks)"
      status=1
    fi
  fi
  if [ -n "$results" ]; then
    if [ "$fails" -eq 0 ]; then echo "$id pass"; else echo "$id fail"; fi >> "$results"
  fi
done
exit $status
