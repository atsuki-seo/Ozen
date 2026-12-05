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
NOREPLY=146819854+atsuki-seo@users.noreply.github.com
OZ=build/core-gcc-release/ozen
MIX=mixture-start..mixture-end
DOCS="README.md CONTRIBUTING.md cli/README.md core/README.md stdlib/README.md estimates/README.md renderers/README.md bindings/README.md spec/README.md site/README.md"
RD_RENDER='<!-- run: ozen render --kind recipe --lang en soup.ozen -->'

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

goal_G_REPO_NO_THIRD_PARTY() {
  local n
  n=$(grep -c . scripts/rc-third-party.txt 2>/dev/null)
  want_eq "patterns >= 20 ($n)" 1 "$([ "${n:-0}" -ge 20 ] && echo 1)"
  want_eq "matches" 0 "$(git grep -nEi -f scripts/rc-third-party.txt -- . ':!scripts/rc-third-party.txt' | wc -l)"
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
  want_ge1 "lint goals" "$(grep -c '^G-' scripts/lint.txt 2>/dev/null)"
  want_eq "unknown lint goals" 0 "$(grep '^G-' scripts/lint.txt | grep -vxFf <(all_ids) | wc -l)"
  want_eq "lint goals run in CI" 0 "$(grep '^G-' scripts/lint.txt | grep -xFf <(awk '{print $2}' ci/goals.txt) | wc -l)"
  want_eq "unknown CI goals" 0 "$(awk '{print $2}' ci/goals.txt | grep -vxFf <(all_ids) | wc -l)"
}

goal_G_REPO_WORKFLOWS() {
  local a=.github/workflows/agents.yml f=.github/workflows/release.yml c=.github/workflows/ci.yml out
  want_eq "agents: push trigger" 1 "$(grep -c '^  push:' $a 2>/dev/null)"
  want_eq "agents: path filters" 0 "$(grep -cE 'paths(-ignore)?:' $a 2>/dev/null)"
  want_eq "agents: full history" 1 "$(grep -c 'fetch-depth: 0' $a 2>/dev/null)"
  want_eq "agents: noreply step" 1 "$(grep -c 'goals.sh G-REPO-NOREPLY' $a 2>/dev/null)"
  want_eq "agents: generate check step" 1 "$(grep -c 'rulesync.sh generate --check' $a 2>/dev/null)"
  want_eq "ci: lint step" 1 "$(grep -c 'goals.sh --lint' $c 2>/dev/null)"
  want_eq "ci: tag triggers" "'*-end' 'v*'" "$(sed -nE "s/^    tags: \[(.*)\]$/\1/p" $c | tr -d ',')"
  want_eq "release: tag trigger" 1 "$(grep -cE "tags: *\[ *'?v\*'? *\]" $f 2>/dev/null)"
  want_eq "release: other triggers" 0 "$(grep -cE '^\s*(branches|pull_request|workflow_dispatch|schedule):' $f 2>/dev/null)"
  out=$(scripts/check-release-tag.sh --workflow-first-step $f 2>&1)
  want_re "release: first steps" '^ok [A-Za-z0-9_-]+$' "$out"
  want_eq "release: contents: write" 1 "$(grep -cE '^\s*contents: write' $f 2>/dev/null)"
  want_eq "release: other secrets" 0 "$(grep -oiE "secrets(\.[a-z0-9_]+|\[[^]]*\])" $f 2>/dev/null | grep -vc '^secrets\.GITHUB_TOKEN$')"
  want_eq "release: publish waits for every build" "[linux, macos, wasm]" "$(sed -nE 's/^    needs: (.*)$/\1/p' $f 2>/dev/null)"
}

goal_G_DOCS_STRUCTURE() {
  local b d lic p j r ex build
  want_eq "README headings" "Build Documentation License " \
    "$(awk '/^```/{f=!f;next} !f&&/^## /{sub(/^## /,"");printf "%s ",$0}' README.md)"
  want_eq "README links into docs/ or plans/" 0 \
    "$(grep -cE '\]\((https://github\.com/atsuki-seo/Ozen/(blob|tree)/[^/)]+/|\./|\.\./|/)?(docs|plans)(/|\)|#)' README.md)"
  want_eq "design and plan file names in README" 0 \
    "$(grep -cE 'docs/concept\.md|docs/prototype-report\.md|plans/ozen-[a-z-]+\.md' README.md)"
  want_eq "repository URLs into docs/ or plans/ in README" 0 \
    "$(grep -cE 'atsuki-seo/Ozen/(blob|tree)/[^/ )>]+/(docs|plans)\b' README.md)"
  want_eq "reference links into docs/ or plans/ in README" 0 \
    "$(grep -cE '^ *\[[^]]+\]: *(\./|/)?(docs|plans)(/| |$)' README.md)"
  b=$(rd_sec Build)
  want_ge1 "build command" "$(grep -cF 'scripts/build-core.sh --only core-gcc-release' <<< "$b")"
  want_ge1 "build config exists" "$(grep -cF 'core-gcc-release' scripts/build-core.sh)"
  want_ge1 "toolchain link" "$(grep -cF '](toolchain.txt)' <<< "$b")"
  d=$(rd_sec Documentation)
  want_eq "documents without a link from README" 0 \
    "$(for p in ${DOCS#README.md }; do grep -qF "]($p)" <<< "$d" || echo "$p"; done | wc -l)"
  want_ge1 "introduction page link" "$(grep -cF '](https://atsuki-seo.github.io/Ozen/)' <<< "$d")"
  want_eq "documents without a title" 0 \
    "$(for p in ${DOCS#README.md }; do head -n 1 "$p" 2>/dev/null | grep -q '^# ' || echo "$p"; done | wc -l)"
  lic=$(rd_sec License)
  want_eq "license file links missing" 0 \
    "$(for p in LICENSE-MIT LICENSE-APACHE LICENSE-CC-BY-4.0 NOTICE; do grep -qF "]($p)" <<< "$lic" || echo "$p"; done | wc -l)"
  want_ge1 "Fluent in NOTICE" "$(grep -c 'Fluent' NOTICE)"
  want_ge1 "SARIF in NOTICE" "$(grep -c 'SARIF' NOTICE)"
  want_eq "CI jobs missing from CONTRIBUTING.md" 0 \
    "$(while IFS= read -r j; do grep -sqw -- "$j" CONTRIBUTING.md || echo "$j"; done < ci/jobs.txt | wc -l)"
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
  want_eq "run lines missing" 0 \
    "$(while IFS='|' read -r p r; do
         [ "$(grep -cxF "<!-- run: $r -->" "$p")" = 1 ] && grep -qF "\`$r\`" "$p" || echo "$p: $r"
       done <<'EOF' | wc -l
cli/README.md|ozen debug schedule --entry lunch -k kitchen.ozen soup.ozen
cli/README.md|ozen bundle --entry soup
renderers/README.md|ozen render --kind recipe --lang en soup.ozen
EOF
)"
  want_eq "reference names" "README.md agents-template.md ai-guide.md diagnostics.md estimates.md language.md std.md " "$(ls reference 2>/dev/null | sort | tr '\n' ' ')"
  want_eq "guide markers" 2 "$(grep -cE '^<!-- ai-guide:(begin|end) -->$' reference/language.md 2>/dev/null)"
  want_eq "site: reference link" 1 "$(grep -cF 'https://github.com/atsuki-seo/Ozen/tree/main/reference"' site/index.html)"
  want_eq "site: releases link" 1 "$(grep -cF 'https://github.com/atsuki-seo/Ozen/releases' site/index.html)"
  want_eq "site: link texts" 2 "$(grep -oE '>(Reference|Releases)</a>' site/index.html | sort -u | wc -l)"
}

goal_G_DOCS_LINKS() {
  local f p x
  want_eq "dead links" 0 \
    "$(for f in $DOCS; do
         grep -soE '\]\([^)]+\)' "$f" | sed -E 's/^\]\(//; s/\)$//; s/ .*$//; s/#.*$//' | grep -vE '^(https?:|mailto:|$)' |
           while IFS= read -r p; do
             x=$(realpath -m --relative-to=. "$(dirname "$f")/$p")
             { [ -e "$x" ] && ! git check-ignore -q "$x"; } || echo "$f: $p"
           done
       done | wc -l)"
}

goal_G_DOCS_ENGLISH() {
  want_eq "Japanese lines" 0 "$(LC_ALL=C.UTF-8 grep -shP '[\p{Han}\p{Hiragana}\p{Katakana}]' $DOCS | wc -l)"
  want_eq "Japanese lines in reference/" 0 "$(LC_ALL=C.UTF-8 grep -shP '[\p{Han}\p{Hiragana}\p{Katakana}]' reference/*.md | wc -l)"
}

goal_G_DOCS_EMPTY_PARENS() {
  want_re "empty parens" '^empty-parens: [0-9]+ sources, 0 found, 0 unlisted exceptions$' \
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
  want_eq "samples checked" "$(ls -d samples/*/ | wc -l)" "$(grep -c '"schemaVersion"' <<< "$out")"
  want_eq "unusedValue in samples" 0 "$(grep -o '"name":"unusedValue"' <<< "$out" | wc -l)"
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

goal_G_CORE_ESTIMATES_SEPARATE() {
  want_eq "model words in sema.c" 0 "$(grep -cwE 'heating|hardness|Hardness|nominalCutSize' core/src/sema.c)"
  want_eq "model data in stdlib/" 0 "$(git grep -lE '^\s*(heating \{|hardness:)|enum Hardness|nominalCutSize' -- stdlib | wc -l)"
}

goal_G_CORE_CURRENT_SYNTAX() {
  local files out n
  files=$(git ls-files '*.ozen' ':!tests/golden/removed' ':!tests/golden/silent')
  want_ge1 "files outside the tests of removed syntax" "$(grep -c . <<< "$files")"
  want_eq "files that give SYN018" 0 \
    "$(tr '\n' '\0' <<< "$files" | xargs -0 -P 8 -I{} sh -c '"$0" check "$1" 2>&1 | grep -q " SYN018 " && echo "$1"' "$OZ" {} | wc -l)"
  out=$(scripts/check-annotations.sh $OZ 2>&1 | tail -n 1)
  n=$(last_num "$out" 1)
  want_re "annotations" '^annotations: [1-9][0-9]* files, [0-9]+ checked, 0 with NAM022$' "$out"
  want_eq "every file checked" "annotations: $n files, $n checked, 0 with NAM022" "$out"
}

goal_G_REPO_NO_OLD_FORMS() {
  want_eq "old forms" 0 \
    "$(git grep -nE ': T[<,)]|-> T\b|uses [^\n]* for |kitchen [A-Za-z]+ *: *Options|(^|[^A-Za-z])Person \{|people: \[' -- '*.ozen' 'README.md' 'cli/README.md' 'reference/*.md' 'docs/concept.md' 'site/index.html' \
         ':!tests/golden/removed' ':!tests/golden/silent' ':!tests/golden/people/diner-type.ozen' \
         ':!tests/golden/people/allergy-undefined-record-fields.ozen' | wc -l)"
}

goal_G_REPO_TEST_NAMES() {
  want_re "names" '^names: [0-9]+ declarations, [0-9]+ bindings, 0 one-letter, 0 unlisted exceptions$' \
    "$(python3 -B scripts/check-test-names.py --exceptions scripts/test-names-exceptions.txt \
      tests core/tests/unit bindings/inputs 2>/dev/null | tail -n 1)"
  want_re "empty parens" '^empty-parens: [0-9]+ sources, 0 found, 0 unlisted exceptions$' \
    "$(python3 -B scripts/check-test-names.py --empty-parens --exceptions scripts/empty-parens-exceptions.txt \
      tests core/tests/unit bindings/inputs renderers/test/inputs 2>/dev/null | tail -n 1)"
}

goal_G_REPO_SEPARATION() {
  want_re "separation" '^separation: [1-9][0-9]* commits, 0 mixed$' \
    "$(scripts/check-commit-separation.sh "$RF" '^tests/golden/.*\.out$' '^(core/src|core/include|cli/src|stdlib|phrases|schemas|tools/schedcheck|renderers/lib)/' "$MIX" 2>&1 | tail -n 1)"
}

goal_G_REPO_RULESYNC() {
  want_ok "generate --check" scripts/rulesync.sh generate --check
  want_eq "changes after generate" 0 \
    "$(scripts/rulesync.sh generate >/dev/null 2>&1 && git status --porcelain --untracked-files=no | wc -l)"
  want_eq "targets and features" "['agentsmd', 'claudecode', 'codexcli', 'copilot', 'cursor'] ['permissions', 'rules']" \
    "$(python3 -c 'import json,re; c=json.loads(re.sub(r"(?m)^\s*//.*$","",open("rulesync.jsonc").read())); print(sorted(c["targets"]), sorted(c["features"]))' 2>&1)"
  want_eq "rule files" 1 "$(ls .rulesync/rules 2>/dev/null | wc -l)"
  want_eq "root rule" 1 "$(grep -c '^root: true' .rulesync/rules/overview.md 2>/dev/null)"
  want_eq "untracked outputs" 0 \
    "$(while read -r p; do git ls-files --error-unmatch "$p" >/dev/null 2>&1 || echo "$p"; done < scripts/agent-outputs.txt | wc -l)"
  want_re "rulesync line in toolchain.txt" '^[0-9]+\.[0-9]+\.[0-9]+ npx$' "$(awk '$1 == "rulesync" { print $2, $3 }' toolchain.txt)"
  want_eq "node >= 22.22 for rulesync" 1 "$(awk '$1 == "node" { split($2, v, "."); print (v[1] > 22 || (v[1] == 22 && v[2] >= 22)) }' toolchain.txt)"
}

goal_G_REPO_RELEASE_PUBLISHED() {
  local v t d out
  v=$(cat VERSION); t="v$v"
  want_eq "assets" 4 "$(gh release view "$t" --json assets --jq '.assets[].name' 2>/dev/null |
    grep -cxE "ozen-$v-(linux-x86_64\.tar\.gz|macos-universal\.tar\.gz|wasm\.zip)|SHA256SUMS")"
  d=build/release-published; rm -rf $d; mkdir -p $d
  out=$(gh release download "$t" -D $d 2>&1 &&
    cd $d && LC_ALL=C sha256sum -c SHA256SUMS | grep -c ': OK$' && tar xzf ozen-$v-linux-x86_64.tar.gz && ozen-$v/bin/ozen --version)
  want_eq "downloaded archives" "3
ozen $v" "$out"
  want_eq "release run" success \
    "$(gh run list --workflow release.yml --commit "$(git rev-list -n 1 "$t" 2>/dev/null)" --json conclusion --jq '.[0].conclusion' 2>&1)"
  want_eq "guide at the tag" reference/ai-guide.md \
    "$(gh api "repos/atsuki-seo/Ozen/contents/reference/ai-guide.md?ref=$t" --jq .path 2>&1)"
}

goal_G_DOCS_EXAMPLES() {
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
  want_re "refgen" '^refgen: 3 files, 0 differ$' "$(python3 -B tools/refgen/refgen.py --check 2>&1 | tail -n 1)"
  want_eq "std entries" "$($OZ debug definitions 2>/dev/null | python3 -c 'import json,sys; print(sum(1 for d in json.load(sys.stdin)["definitions"] if d["kind"] == "action" and d["module"].startswith("std.") and not d["local"]))')" \
    "$(grep -c '^## `' reference/std.md)"
  want_eq "diagnostic entries" "$(grep -c '^OZNI_DIAG(' core/src/diag_codes.def)" "$(grep -c '^## [A-Z]\{3\}[0-9]\{3\} ' reference/diagnostics.md)"
  want_eq "guide size" ok "$([ "$(wc -c < reference/ai-guide.md)" -le 65536 ] 2>/dev/null && echo ok)"
  want_ge1 "fields printed" "$($OZ debug fields 2>/dev/null | wc -l)"
  want_eq "fields missing in the reference" 0 \
    "$($OZ debug fields 2>/dev/null | awk '{print $2}' | sort -u | while read -r f; do grep -qF -- "\`$f\`" reference/language.md || echo "$f"; done | wc -l)"
}

goal_G_DOCS_SITE() {
  want_re "site examples" '^site-examples: [1-9][0-9]* examples, 0 mismatched, 0 unmapped$' \
    "$(python3 -B scripts/check-site-examples.py --ozen $OZ site/index.html 2>/dev/null | tail -n 1)"
  want_ge1 "reference on GitHub" "$(gh api 'repos/atsuki-seo/Ozen/contents/reference?ref=main' --jq length 2>&1)"
  want_eq "pages run" success \
    "$(c=$(git log --format=%H -1 -- site/index.html)
       gh run list --workflow pages.yml --limit 20 --json headSha,conclusion --jq '.[] | .headSha + " " + .conclusion' 2>/dev/null |
         while read -r h r; do git merge-base --is-ancestor "$c" "$h" 2>/dev/null && { echo "$r"; break; }; done)"
}

goal_G_STD_CHECK() {
  want_eq "std-check" "result ok errors=0 warnings=0 infos=0" "$($OZ debug std-check 2>&1 | tail -n 1)"
}

goal_G_API_FORMATS() {
  local out n
  out=$(python3 -B scripts/check-format-same.py --ozen $OZ tests/golden samples 2>/dev/null | tail -n 1)
  want_re "formats" '^formats: [1-9][0-9]* inputs, 0 differ$' "$out"
  n=$(($(scripts/golden-entries.sh tests/golden | wc -l) + $(grep -hcE '^  - name:' samples/*/expect.yaml | awk '{n+=$1} END {print n}')))
  want_eq "inputs >= goldens and sample runs ($n)" 1 "$([ "$(last_num "$out" 1)" -ge "$n" ] 2>/dev/null && echo 1)"
}

goal_G_API_IR_INVARIANT() {
  local out
  out=$(python3 -B scripts/check-ir-invariant.py --ozen $OZ --schema schemas/result.schema.json tests/golden samples 2>/dev/null | tail -n 1)
  want_re "ir-invariant" '^ir-invariant: [1-9][0-9]* results, 0 problems$' "$out"
  want_eq "results >= 300" 1 "$([ "$(last_num "$out" 1)" -ge 300 ] 2>/dev/null && echo 1)"
}

goal_G_API_ESTIMATES_LAYER() {
  local out
  want_eq "goldens" "layer: $(find tests/golden -name '*.out' | wc -l) inputs, 0 differ" \
    "$(python3 -B scripts/check-estimates-layer.py --ozen $OZ tests/golden 2>/dev/null | tail -n 1)"
  out=$(python3 -B scripts/check-estimates-layer.py --ozen $OZ samples 2>/dev/null | tail -n 1)
  want_re "samples" '^layer: [0-9]+ inputs, 0 differ$' "$out"
  want_eq "sample runs >= samples" 1 "$([ "$(last_num "$out" 1)" -ge "$(find samples -name expect.yaml | wc -l)" ] 2>/dev/null && echo 1)"
  want_re "self-test" ' 0 failed$' "$(scripts/test-check-estimates-layer.sh 2>&1 | tail -n 1)"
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
  want_eq "literal ozenVersion in golden outputs" 0 "$(grep -rlE '"ozenVersion":"[0-9]' tests/golden | wc -l)"
  want_eq "literal SARIF tool version in golden outputs" 0 "$(grep -rlE '"name":"ozen","version":"[0-9]' tests/golden | wc -l)"
  want_eq "SARIF placeholder" 1 "$(grep -c '{{STD_VERSION}}' tests/golden/api/sarif-mapping.out)"
}

goal_G_CORE_BUILD() {
  want_eq "core-build" "core-build: 4 configs, 0 failed" "$(scripts/build-core.sh 2>&1 | tail -n 1)"
  want_eq "README build command" "core-build: 1 configs, 0 failed" \
    "$(scripts/build-core.sh --only core-gcc-release 2>&1 | tail -n 1)"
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
  want_eq "EST codes that are errors" 0 "$(grep -E '^OZNI_DIAG\([A-Z0-9]+, EST,' core/src/diag_codes.def | grep -cvE ', (WARNING|INFO)\)$')"
  n=$(grep -cvE '^[[:space:]]*(#|$)' core/tests/diag-names.txt)
  want_eq "diag codes = names" "$n" "$(last_num "$out" 1)"
  want_eq "retired codes named in the code" 0 \
    "$(grep -vE '^[[:space:]]*(#|$)' core/tests/diag-retired.txt | while read -r c; do
         n=$(sed -nE "s/^[[:space:]]*OZNI_DIAG\($c, *([A-Z]+), *([A-Za-z0-9_]+).*/OZNI_D_\1_\2/p" core/src/diag_codes.def)
         [ -n "$n" ] && git grep -qw -- "$n" -- 'core/src/*.c' 'cli/src/*.c' && echo "$c"
       done | wc -l)"
}

goal_G_CORE_DIAG_APPEND() {
  want_eq "deleted registry lines" 0 "$(git log --format= -p HEAD -- core/src/diag_codes.def | grep -E '^-[^-]' | wc -l)"
  want_ge1 "registry commits" "$(git rev-list --count HEAD -- core/src/diag_codes.def)"
}

goal_G_CORE_STD_EMBED() {
  want_ok "embedded std = stdlib" cmp <(build/core-gcc-release/ozen debug embedded-std) <(scripts/concat-std.sh stdlib)
  want_ok "embedded estimates = estimates" cmp <(build/core-gcc-release/ozen debug embedded-estimates) <(scripts/concat-std.sh estimates)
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
  want_re "provenance of estimates" '^provenance: [1-9][0-9]* values, 0 without source$' \
    "$(python3 -B tools/stdcheck/provenance.py --module estimates build/definitions.json 2>&1 | tail -n 1)"
}

goal_G_STD_SOURCES() {
  definitions
  want_re "sources" '^sources: .*0 missing fields, 0 quote mismatches, 0 provisional without search' \
    "$(python3 -B tools/stdcheck/sources.py build/definitions.json stdlib/sources.ozen spec/sources/search-log.yaml 2>&1 | tail -n 1)"
  want_re "sources of estimates" '^sources: .*0 missing fields, 0 quote mismatches, 0 provisional without search' \
    "$(python3 -B tools/stdcheck/sources.py --module estimates build/definitions.json stdlib/sources.ozen spec/sources/search-log.yaml 2>&1 | tail -n 1)"
}

goal_G_EST_ORACLE() {
  local out
  out=$(python3 -B scripts/es-oracle.py --ozen $OZ estimates 2>/dev/null | tail -n 1)
  want_re "oracle" '^oracle: [0-9]+ cases, 0 differ$' "$out"
  want_eq "cases >= 36" 1 "$([ "$(last_num "$out" 1)" -ge 36 ] 2>/dev/null && echo 1)"
  want_re "self-test" ' 0 failed$' "$(scripts/test-es-oracle.sh 2>&1 | tail -n 1)"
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
  local out
  scripts/run-golden.sh build/core-gcc-release/ozen tests/golden --json build/results/json >/dev/null 2>&1
  want_re "json" '^json: [1-9][0-9]* files, 0 invalid$' "$(python3 -B tools/jsoncheck/validate.py schemas build/results/json 2>&1 | tail -n 1)"
  want_re "schema of the goldens and samples" '^schema: [1-9][0-9]* results, 0 invalid$' \
    "$(python3 -B scripts/check-ir-invariant.py --validate-only --ozen $OZ --schema schemas/result.schema.json tests/golden samples 2>/dev/null | tail -n 1)"
  out=$(python3 -B scripts/check-record-origins.py --ozen $OZ --schema schemas/result.schema.json tests/golden/record 2>&1 | tail -n 1)
  want_re "record-origins" '^record-origins: [0-9]+ outputs, 0 problems, 0 enumeration values unseen$' "$out"
  want_eq "record outputs >= 20" 1 "$([ "$(last_num "$out" 1)" -ge 20 ] 2>/dev/null && echo 1)"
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

ES=es-start..HEAD
PLAN_ES=plans/ozen-estimates-split.md

es_count() { grep -vcE '^[[:space:]]*(#|$)' "$1" 2>/dev/null; }

goal_G_ES_DECISIONS() {
  want_eq "decided" 23 "$(grep -c '^### D[0-9]*\. .*\[decided\]' $PLAN_ES)"
  want_eq "open" 0 "$(grep -c '^### D[0-9]*\. .*\[open\]' $PLAN_ES)"
  want_eq "decision lines" 23 "$(grep -c '^- \*\*Decision:' $PLAN_ES)"
}

goal_G_ES_COVERAGE() {
  want_eq "S items without a row" "" \
    "$(diff <(sed -n '/^## 4\./,/^## 5\./p' $PLAN_ES | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
            <(sed -n '/^### 5\.3/,/^## 6\./p' $PLAN_ES | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u) 2>&1)"
  want_eq "hand-over items without a reason" 0 \
    "$(sed -n '/^## 8\./,/^## 9\./p' $PLAN_ES | grep '^- ' | grep -vc 'Reason a command cannot decide:')"
}

goal_G_ES_PLAN_TESTS() {
  local out
  want_re "plan-tests" '^plan-tests: [1-9][0-9]* names, 0 missing$' "$(scripts/check-plan-tests.sh $PLAN_ES 2>/dev/null | tail -n 1)"
  out=$(scripts/check-plan-tests.sh --mutations $PLAN_ES 2>/dev/null | tail -n 1)
  want_re "mutations" '^mutations: [1-9][0-9]* rows, [0-9]+ recorded$' "$out"
  want_eq "mutations recorded = rows" "$(last_num "$out" 1)" "$(last_num "$out" 2)"
}

goal_G_ES_GOLDEN() {
  local n out
  n=$(sed -n '/^### 5\.2/,/^### 5\.3/p' $PLAN_ES | grep -c '^| `cgolden/estimates/')
  out=$(scripts/run-golden.sh $OZ tests/golden/estimates 2>&1 | tail -n 1)
  want_re "golden" '^golden: [0-9]+ passed, 0 failed, 0 timed out$' "$out"
  want_eq "goldens >= names in 5.2 ($n)" 1 "$([ "$(last_num "$out" 1)" -ge "$n" ] 2>/dev/null && echo 1)"
}

goal_G_ES_LAYER() {
  local out least
  least=$(($(sed -nE 's/^golden inputs: ([0-9]+)$/\1/p' tests/es/counts-at-start.txt) + $(sed -nE 's/^sample runs: ([0-9]+)$/\1/p' tests/es/counts-at-start.txt)))
  out=$(python3 -B scripts/check-estimates-layer.py --ozen $OZ tests/golden samples 2>/dev/null | tail -n 1)
  want_re "layer" '^layer: [0-9]+ inputs, 0 differ$' "$out"
  want_eq "inputs >= golden inputs and sample runs at es-start ($least)" 1 "$([ "$(last_num "$out" 1)" -ge "$least" ] 2>/dev/null && echo 1)"
  want_eq "sample runs" "layer: $(sed -nE 's/^sample runs: ([0-9]+)$/\1/p' tests/es/counts-at-start.txt) inputs, 0 differ" \
    "$(python3 -B scripts/check-estimates-layer.py --ozen $OZ samples 2>/dev/null | tail -n 1)"
  want_re "ir-base" '^ir-base: [0-9]+ same, 0 differ, [0-9]+ changed inputs$' \
    "$(python3 -B scripts/check-estimates-layer.py --ozen $OZ --ir-base tests/es/ir-at-start tests/golden samples 2>/dev/null | tail -n 1)"
  want_re "self-test" ' 0 failed$' "$(scripts/test-check-estimates-layer.sh 2>&1 | tail -n 1)"
}

goal_G_ES_MOVED() {
  want_eq "model words in sema.c" 0 "$(grep -cwE 'heating|hardness|Hardness|nominalCutSize' core/src/sema.c)"
  want_eq "model data in stdlib/" 0 "$(git grep -lE '^\s*(heating \{|hardness:)|enum Hardness|nominalCutSize' -- stdlib | wc -l)"
  want_eq "model words in estimate.c" 4 \
    "$(for w in heating hardness Hardness nominalCutSize; do grep -qw "$w" core/src/estimate.c 2>/dev/null && echo "$w"; done | wc -l)"
}

goal_G_ES_PACKAGE() {
  local n p
  want_ok "embedded estimates = estimates/" cmp <($OZ debug embedded-estimates 2>/dev/null) <(scripts/concat-std.sh estimates 2>/dev/null)
  n=$(es_count tests/es/data-at-start.txt)
  want_eq "data" "same: $n values, 0 differ" \
    "$(python3 -B scripts/check-estimates-data.py --base tests/es/data-at-start.txt estimates 2>/dev/null | tail -n 1)"
  $OZ debug definitions > build/es-definitions.json 2>/dev/null
  p=$(sed -nE 's/.*counted ([0-9]+) of them.*/\1/p' tests/es/data-at-start.txt)
  want_eq "provenance" "provenance: $p values, 0 without source" \
    "$(python3 -B tools/stdcheck/provenance.py --module estimates build/es-definitions.json 2>/dev/null | tail -n 1)"
  want_re "sources" '^sources: .*0 missing fields, 0 quote mismatches, 0 provisional without search' \
    "$(python3 -B tools/stdcheck/sources.py --module estimates build/es-definitions.json stdlib/sources.ozen spec/sources/search-log.yaml 2>&1 | tail -n 1)"
  want_eq "std-check" "result ok errors=0 warnings=0 infos=0" "$($OZ debug std-check 2>&1 | tail -n 1)"
  want_eq "version printed = estimates/package.ozen" "" \
    "$(diff <(sed -nE 's/^ *version: *"([^"]+)".*/\1/p' estimates/package.ozen 2>/dev/null) \
            <($OZ check --format json tests/golden/estimates/json-unused.ozen 2>/dev/null | python3 -c 'import json,sys; print(json.load(sys.stdin)["estimates"]["version"])' 2>/dev/null) 2>&1)"
}

goal_G_ES_ORACLE() {
  local out
  out=$(python3 -B scripts/es-oracle.py --ozen $OZ estimates 2>/dev/null | tail -n 1)
  want_re "oracle" '^oracle: [0-9]+ cases, 0 differ$' "$out"
  want_eq "cases >= 36" 1 "$([ "$(last_num "$out" 1)" -ge 36 ] 2>/dev/null && echo 1)"
  want_re "self-test" ' 0 failed$' "$(scripts/test-es-oracle.sh 2>&1 | tail -n 1)"
}

goal_G_ES_UNTIL_SAME() {
  local out
  out=$(python3 -B scripts/check-estimates-layer.py --ozen $OZ --until-base tests/es/until-at-start.txt tests/golden samples 2>/dev/null | tail -n 1)
  want_re "until-same" '^until-same: [0-9]+ same, 0 differ, [0-9]+ written-size, [0-9]+ changed inputs, [0-9]+ record checks$' "$out"
  want_eq "steps of until-at-start.txt" "$(es_count tests/es/until-at-start.txt)" \
    "$(($(last_num "$out" 1) + $(last_num "$out" 3) + $(last_num "$out" 4) + $(last_num "$out" 5)))"
}

goal_G_ES_DIAG() {
  want_eq "lines after ASM009" "" \
    "$(diff <(sed -n '/^OZNI_DIAG(ASM009,/,$p' core/src/diag_codes.def | tail -n +2) \
            <(printf '%s\n' 'OZNI_DIAG(ASM010, ASM, estimatedDuration, INFO)' 'OZNI_DIAG(EST001, EST, unevenAddition, WARNING)' 'OZNI_DIAG(EST002, EST, liquidOnDryVessel, WARNING)') 2>&1)"
  want_eq "EST codes that are errors" 0 "$(grep -E '^OZNI_DIAG\([A-Z0-9]+, EST,' core/src/diag_codes.def | grep -cvE ', (WARNING|INFO)\)$')"
  want_ok "registry goals" scripts/goals.sh G-CORE-DIAG-APPEND G-CORE-DIAG-REGISTRY G-TYPE-SEVERITY-TABLE
  want_eq "retired codes" 9 "$(es_count core/tests/diag-retired.txt)"
  want_eq "golden output lines with SCH004 or TYP022 outside a registry listing" 0 \
    "$(git grep -hE '\b(SCH004|TYP022)\b' -- 'tests/golden/*.out' | grep -cvE '^\{"code":"(SCH004|TYP022)","name":"(softBeforeHard|untilTime)"\},?$')"
  want_eq "retired names in the severity table" 0 "$(grep -cE 'untilTime|softBeforeHard' core/tests/severity-examples.txt)"
}

goal_G_ES_PHRASES() {
  local k
  want_eq "en" 4 "$(grep -cE '^(diag-(estimated-duration|uneven-addition|liquid-on-dry-vessel)|field-estimates) =' phrases/en.ftl)"
  want_eq "ja" 4 "$(grep -cE '^(diag-(estimated-duration|uneven-addition|liquid-on-dry-vessel)|field-estimates) =' phrases/ja.ftl)"
  want_eq "English lines" "" "$(diff <(grep -E '^diag-(estimated-duration|uneven-addition|liquid-on-dry-vessel) =' phrases/en.ftl) tests/es/phrases-en.txt 2>&1)"
  want_eq "arguments differ between the languages" 0 \
    "$(for k in estimated-duration uneven-addition liquid-on-dry-vessel; do
         diff <(grep "^diag-$k =" phrases/en.ftl | grep -oE '\$arg[0-9]+' | sort -u) \
              <(grep "^diag-$k =" phrases/ja.ftl | grep -oE '\$arg[0-9]+' | sort -u) >/dev/null || echo "$k"
       done | wc -l)"
}

goal_G_ES_SCHEMA() {
  want_ok "schema goals" scripts/goals.sh G-API-SCHEMA G-API-SARIF
  want_eq "schema version and required estimates" "3 True" \
    "$(python3 -c 'import json; s=json.load(open("schemas/result.schema.json")); print(s["properties"]["schemaVersion"]["const"], "estimates" in s["required"])' 2>&1)"
  want_ge1 "origin estimate" "$(grep -c '"estimate"' schemas/result.schema.json)"
}

goal_G_ES_FORMATS() {
  want_ok "format goals" scripts/goals.sh G-API-FORMATS G-API-IR-INVARIANT
}

goal_G_ES_TOOLS() {
  local f
  want_eq "tools that name --estimates" 7 \
    "$(for f in scripts/run-golden.sh scripts/check-format-same.py scripts/check-ir-invariant.py tests/props/irprops.py \
                scripts/test-run-golden.sh scripts/test-check-format-same.sh scripts/test-check-ir-invariant.sh; do
         grep -qF -- '--estimates' "$f" && echo "$f"; done | wc -l)"
  want_ok "self-tests" scripts/goals.sh G-REPO-SELFTESTS
}

goal_G_ES_CLI() {
  want_eq "cli tests of 5.2" "$(sed -n '/^### 5\.2/,/^### 5\.3/p' $PLAN_ES | grep -c '^| `cli/es-')" "$(ls tests/cli/es-*.sh 2>/dev/null | wc -l)"
  want_ok "cli tests" scripts/goals.sh G-CLI-TESTS
}

goal_G_ES_API() {
  want_eq "unit test" 1 "$(grep -cx 'OZN_TEST(api_estimates_off)' core/tests/unit/tests.def)"
  want_ok "unit tests" scripts/goals.sh G-CORE-UNIT
  want_eq "bindings inputs" 2 "$(grep -cxE 'tests/golden/estimates/(until-estimated|options-off)\.ozen' bindings/inputs.txt)"
}

goal_G_ES_REND() {
  local c
  want_ok "renderer goals" scripts/goals.sh G-REND-TESTS G-REND-PHRASES-RENDER
  want_eq "names of the codes in names.mjs" 3 \
    "$(for c in estimatedDuration unevenAddition liquidOnDryVessel; do grep -qw "$c" renderers/lib/names.mjs && echo "$c"; done | wc -l)"
  want_eq "untilTime in names.mjs" 0 "$(grep -cw 'untilTime' renderers/lib/names.mjs)"
}

goal_G_ES_ACCOUNTED() {
  local out
  out=$(python3 -B scripts/check-golden-accounted.py --base es-start --list tests/es/changed-outputs.txt --reasons tests/es/reasons.txt tests/golden 2>/dev/null | tail -n 1)
  want_re "accounted" '^accounted: [0-9]+ changed outputs, [0-9]+ listed$' "$out"
  want_eq "changed outputs listed" "$(last_num "$out" 1)" "$(last_num "$out" 2)"
  want_eq "changed test files not listed" 0 \
    "$(git diff --name-only --diff-filter=M es-start -- tests/cli core/tests tests/props renderers/test | grep -vxFf <(cut -f1 tests/es/changed-tests.txt) | wc -l)"
  want_eq "reasons outside the list" 0 "$(cut -f2 tests/es/changed-tests.txt | grep -vxFf tests/es/reasons.txt | wc -l)"
  want_re "self-test" ' 0 failed$' "$(scripts/test-check-golden-accounted.sh 2>&1 | tail -n 1)"
}

goal_G_ES_SAMPLES() {
  want_ok "sample goal" scripts/goals.sh G-SAMPLE-CHECK
  want_eq "removed expectation lines not listed" 0 \
    "$(test -f tests/es/changed-expect.txt && git diff es-start -- 'samples/*/expect.yaml' | grep -E '^-[^-]' | sed 's/^-//' | grep -vxFf tests/es/changed-expect.txt | wc -l)"
  want_eq "EST002 in the samples' expectations" 0 "$(git grep -l 'EST002' -- 'samples/*/expect.yaml' | wc -l)"
  want_re "EST002 in the sample runs" '^[1-9][0-9]* runs, 0 EST002$' "$(python3 -B -c '
import importlib.util, os, subprocess, sys
spec = importlib.util.spec_from_file_location("fs", "scripts/check-format-same.py")
fs = importlib.util.module_from_spec(spec)
spec.loader.exec_module(fs)
runs = est = 0
for name in sorted(os.listdir("samples")):
    for _, rundir, argv in fs.sample_inputs(os.path.join("samples", name))[0] if os.path.isfile(os.path.join("samples", name, "expect.yaml")) else []:
        out = subprocess.run([os.path.abspath(sys.argv[1]), *argv], cwd=rundir, capture_output=True, text=True).stdout
        runs, est = runs + 1, est + sum(" EST002 " in line for line in out.splitlines())
print(f"{runs} runs, {est} EST002")' $OZ 2>&1 | tail -n 1)"
}

goal_G_ES_FIELDS() {
  want_eq "new fields" 3 "$($OZ debug fields 2>/dev/null | grep -cxE 'ingredient estimates Section|ingredient\.estimates (heating Section|hardness Hardness)')"
  want_eq "heating fields" 4 "$($OZ debug fields 2>/dev/null | grep -cE '^ingredient\.heating (heatUp|at|soften|direct) ')"
  want_eq "props fields gone" 0 "$($OZ debug fields 2>/dev/null | grep -cE '^ingredient\.props (heating|hardness) ')"
  want_eq "field count in lr-debug-fields.sh" 1 "$(grep -c '64 "number of fields"' tests/cli/lr-debug-fields.sh)"
}

goal_G_ES_LANG_ITEMS() {
  want_ok "lang items" scripts/goals.sh G-CORE-LANG-ITEMS
  want_ge1 "check-lang-items reads estimates/" "$(sed -n '/^goal_G_CORE_LANG_ITEMS()/,/^}/p' scripts/goals.sh | grep -c 'estimates')"
}

goal_G_ES_DOCS() {
  local w f
  want_ok "documentation goals" scripts/goals.sh G-DOCS-REFERENCE G-DOCS-EXAMPLES G-DOCS-STRUCTURE G-DOCS-ENGLISH G-DOCS-LINKS G-REPO-SPDX G-REPO-README-LICENSE
  want_eq "words of the estimates reference" 11 \
    "$(for w in ASM010 EST001 EST002 '--estimates' 'estimates:' 'extend ingredient' heatUp hardness nominalCutSize liquid 'one step below'; do
         grep -qF -- "$w" reference/estimates.md 2>/dev/null && echo "$w"; done | wc -l)"
  want_eq "old forms in examples" 0 \
    "$(awk 'FNR==1{b=0} /^```/{if(b){if(t ~ /heating \{|hardness:|heating\(/ && t !~ /estimates \{/) n++; b=0} else {b=1; t=""}; next} b{t=t $0 "\n"} END{print n+0}' reference/language.md docs/concept.md)"
  want_eq "names in Removed syntax" 3 \
    "$(sed -n '/^## Removed syntax/,/^## [^R]/p' reference/language.md | grep -oE 'props\.heating|props\.hardness|heating\(\)' | sort -u | wc -l)"
  want_eq "retired codes in the documents" 0 "$(cat docs/concept.md docs/record-requirements.md | grep -cwE 'TYP022|SCH004')"
  want_eq "links to the estimates reference" 2 \
    "$(for f in docs/concept.md docs/record-requirements.md; do grep -qF 'reference/estimates.md' "$f" && echo "$f"; done | wc -l)"
  want_eq "schemaVersion 2 in the concept" 0 "$(grep -cE 'schemaVersion[^0-9]{0,4}2\b' docs/concept.md)"
  want_ge1 "version in estimates/README.md" "$(grep -cF 'version' estimates/README.md 2>/dev/null)"
  want_eq "license row" 1 "$(grep -E '^\|.*`stdlib/`' README.md | grep -cF '`estimates/`')"
  want_eq "DOCS" 1 "$(sed -nE 's/^DOCS="(.*)"/\1/p' scripts/goals.sh | tr ' ' '\n' | grep -cx 'estimates/README.md')"
}

goal_G_ES_SCOPE() {
  want_eq "files outside the scope" 0 "$(git diff --name-only $ES | grep -vEf <(sed -E 's/^/^/' scripts/es-scope.txt) | wc -l)"
  want_eq "scope lines outside 4.13" 0 \
    "$(grep -vE '^(core/|cli/|stdlib/|estimates/|phrases/|schemas/|renderers/(lib|test)/|bindings/inputs\.txt|tools/(refgen|stdcheck)/|spec/sources/search-log\.yaml|reference/|docs/(concept|record-requirements)\.md|README\.md|CONTRIBUTING\.md|tests/|samples/|scripts/|ci/goals\.txt|\.rulesync/rules/overview\.md|CLAUDE\.md|AGENTS\.md|\.cursor/rules/overview\.mdc|\.github/copilot-instructions\.md|plans/ozen-estimates-split\.md)' scripts/es-scope.txt | wc -l)"
}

goal_G_ES_VERSION() {
  want_eq "VERSION as at es-start" "" "$(diff <(git show es-start:VERSION) VERSION 2>&1)"
  want_ok "version goal" scripts/goals.sh G-REPO-VERSION
}

goal_G_ES_SELFTESTS() {
  want_eq "checkers of this plan" 4 \
    "$(grep -cE 'test-check-estimates-layer|test-es-oracle|test-check-estimates-data|test-check-golden-accounted' scripts/selftests.txt)"
  want_ok "self-tests" scripts/goals.sh G-REPO-SELFTESTS
}

goal_G_ES_AUDIT() {
  want_ge1 "audit records" "$(sed -n '/^## 9\./,/^## 10\./p' $PLAN_ES | grep -c '^- Coverage audit:')"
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
