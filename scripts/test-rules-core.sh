#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0
unset OZEN_OOM_SHARD

new_repo() {
  local dir
  dir=$(mktemp -d -p "$work")
  git -C "$dir" init -q
  git -C "$dir" config user.name t
  git -C "$dir" config user.email t@example.org
  printf '%s\n' "$dir"
}

# fake REPO PATH BODY: an executable shell script of the fixture repository
fake() {
  mkdir -p "$(dirname "$1/$2")"
  printf '#!/bin/sh\n%s\n' "$3" > "$1/$2"
  chmod +x "$1/$2"
}

commit() { git -C "$1" add -A && git -C "$1" commit -q -m "${2:-c}"; }

# configs REPO: the repository's list of the core's configurations, in the fixture
configs() { mkdir -p "$1/scripts" && cp "$here/core-configs.txt" "$1/scripts/"; }

ENVV=(X=1)

# expect NAME REPO WANT_STATUS WANT_LAST SUBCOMMAND [ARG...]: runs in REPO with the variables of ENVV
expect() {
  local name=$1 repo=$2 want_status=$3 want_last=$4 st
  shift 4
  cases=$((cases + 1))
  set +e
  got=$(cd "$repo" && env "${ENVV[@]}" python3 -B "$here/rules_core.py" "$@" 2>&1)
  st=$?
  set -e
  if [ "$st" -ne "$want_status" ] || [ "$(tail -n 1 <<< "$got")" != "$want_last" ]; then
    echo "FAIL $name: status $st, got '$(tr '\n' ';' <<< "$got" | cut -c1-400)'" >&2
    failed=$((failed + 1))
  fi
}

# saw NAME LINE: the output of the last expect has LINE
saw() {
  cases=$((cases + 1))
  if ! grep -qxF -- "$2" <<< "$got"; then
    echo "FAIL $1: no line '$2' in '$(tr '\n' ';' <<< "$got" | cut -c1-400)'" >&2
    failed=$((failed + 1))
  fi
}

# arena-access
r=$(new_repo); mkdir -p "$r/core/src"
echo 'struct ozni_arena { int x; };' > "$r/core/src/arena.c"
echo 'static_assert(sizeof(ozni_index) == 4, "x");' > "$r/core/src/arena.h"; commit "$r"
expect arena-access-clean "$r" 0 "arena-access: 2 items, 0 failed" arena-access
echo 'struct ozni_arena_x {' > "$r/core/src/other.c"; commit "$r"
expect arena-access-struct-outside "$r" 1 "arena-access: 3 items, 1 failed" arena-access
r=$(new_repo); mkdir -p "$r/core/src"; echo 'struct ozni_arena { int x; };' > "$r/core/src/arena.c"; echo 'int y;' > "$r/core/src/b.c"; commit "$r"
expect arena-access-no-assert "$r" 1 "arena-access: 2 items, 1 failed" arena-access
r=$(new_repo)
expect empty-input "$r" 1 "arena-access: 1 items, 2 failed" arena-access

# determinism
r=$(new_repo); configs "$r"
fake "$r" scripts/digest.sh 'echo same'
expect determinism-clean "$r" 0 "determinism: 1 items, 0 failed" determinism
fake "$r" scripts/digest.sh 'echo "$1"'
expect determinism-differs "$r" 1 "determinism: 1 items, 1 failed" determinism
fake "$r" scripts/digest.sh 'exit 0'
expect determinism-empty-input "$r" 1 "determinism: 1 items, 1 failed" determinism
# G-CORE-GOLDEN compares every run of tests/golden in all four configurations, so only the samples are digested.
fake "$r" scripts/digest.sh 'case " $* " in *" tests/golden "*) exit 3 ;; *" samples --jobs "[1-9]*) echo same ;; *) exit 4 ;; esac'
expect determinism-samples-jobs "$r" 0 "determinism: 1 items, 0 failed" determinism
# The configurations are those of the list: one configuration gives the same digest from its two runs.
fake "$r" scripts/digest.sh 'echo "$1"'
printf 'core-x-release\tgcc\tc2x\n' > "$r/scripts/core-configs.txt"
expect determinism-listed-configs "$r" 0 "determinism: 1 items, 0 failed" determinism
# Each configuration runs twice: a digest that differs from its first run fails.
fake "$r" scripts/digest.sh 'n=$(($(cat "$0.n" 2>/dev/null || echo 0) + 1)); echo "$n" > "$0.n"; [ "$n" -eq 1 ] && echo a || echo b'
expect determinism-second-run "$r" 1 "determinism: 1 items, 1 failed" determinism
printf '# no configuration\n' > "$r/scripts/core-configs.txt"
expect configs-empty-list "$r" 1 "scripts/core-configs.txt: no configuration" determinism
printf 'core-x-release gcc c2x\n' > "$r/scripts/core-configs.txt"
expect configs-bad-line "$r" 1 "scripts/core-configs.txt:1: want NAME<TAB>CC<TAB>STD" determinism

# diag-append
registry() {
  mkdir -p "$1/core/src"
  printf 'OZNI_DIAG(SYN001, SYN, badEscape, ERROR)\n' > "$1/core/src/diag_codes.def"; commit "$1" codes
  printf 'OZNI_DIAG_LAYER(SYN, CHECK)\nOZNI_DIAG_LAYER(TYP, CHECK)\n' > "$1/core/src/diag_layers.def"; commit "$1" layers
}
r=$(new_repo); registry "$r"
expect diag-append-first-commit "$r" 0 "diag-append: 5 items, 0 failed" diag-append
printf 'OZNI_DIAG_LAYER(LIN, CHECK)\n' >> "$r/core/src/diag_layers.def"; commit "$r"
expect diag-append-appended "$r" 0 "diag-append: 7 items, 0 failed" diag-append
sed -i '/(TYP,/d' "$r/core/src/diag_layers.def"; commit "$r"
expect diag-append-deleted-line "$r" 1 "diag-append: 9 items, 1 failed" diag-append
r=$(new_repo); registry "$r"; sed -i 's/ERROR/WARNING/' "$r/core/src/diag_codes.def"; commit "$r"
expect diag-append-changed-line "$r" 1 "diag-append: 8 items, 1 failed" diag-append
r=$(new_repo); echo x > "$r/a"; commit "$r"
expect diag-append-empty-input "$r" 1 "diag-append: 0 items, 3 failed" diag-append
# A code appended to its category is in order even when a line of another category follows it in the file.
r=$(new_repo); registry "$r"
printf 'OZNI_DIAG(TYP001, TYP, badType, ERROR)\n' >> "$r/core/src/diag_codes.def"; commit "$r"
sed -i '/SYN001/a OZNI_DIAG(SYN002, SYN, badChar, ERROR)' "$r/core/src/diag_codes.def"; commit "$r"
expect diag-append-other-category-after "$r" 0 "diag-append: 11 items, 0 failed" diag-append
sed -i '/SYN001/a OZNI_DIAG(SYN003, SYN, badDigit, ERROR)' "$r/core/src/diag_codes.def"; commit "$r" inserted
expect diag-append-inserted-in-category "$r" 1 "diag-append: 14 items, 1 failed" diag-append
saw diag-append-inserted-names-commit "      | $(git -C "$r" rev-parse HEAD) SYN: SYN001 SYN002 -> SYN001 SYN003 SYN002"
mkdir -p "$r/scripts"
printf '# Commits that inserted a code before a later code of its category.\n%s a test of the excused insertion\n' \
  "$(git -C "$r" rev-parse HEAD)" > "$r/scripts/diag-order-exceptions.txt"; commit "$r"
expect diag-append-inserted-excused "$r" 0 "diag-append: 14 items, 0 failed" diag-append
saw diag-append-excused-count "ok    codes inserted before a later code of their category, 1 excused: 0 of 4"
echo "$(git -C "$r" rev-parse HEAD~2) a commit that inserted nothing" >> "$r/scripts/diag-order-exceptions.txt"; commit "$r"
expect stale-diag-order-exceptions "$r" 1 "diag-append: 14 items, 1 failed" diag-append

# diag-registry
diag_repo() {
  local r=$1
  mkdir -p "$r/core/src" "$r/core/tests" "$r/cli/src" "$r/scripts"
  printf 'OZNI_DIAG(SYN001, SYN, badEscape, ERROR)\nOZNI_DIAG(EST001, EST, hot, WARNING)\nOZNI_DIAG(SYN002, SYN, oldName, ERROR)\n' > "$r/core/src/diag_codes.def"
  printf 'SYN001 badEscape\nEST001 hot\n' > "$r/core/tests/diag-names.txt"
  printf '/* times */\nOZNI_DIAG_TIME(EST001)\n' > "$r/core/src/diag_times.def"
  printf '/* retired */\nOZNI_DIAG_RETIRED(SYN002)\n' > "$r/core/src/diag_retired.def"
  echo 'int x;' > "$r/cli/src/a.c"
  fake "$r" scripts/check-diag-registry.sh 'echo "diag: 2 codes, 0 duplicate codes, 0 duplicate names, 0 bad codes, 0 unlisted, 0 unused"'
  commit "$r"
}
r=$(new_repo); diag_repo "$r"
expect diag-registry-clean "$r" 0 "diag-registry: 8 items, 0 failed" diag-registry
sed -i 's/hot, WARNING/hot, ERROR/' "$r/core/src/diag_codes.def"
expect diag-registry-est-error "$r" 1 "diag-registry: 8 items, 1 failed" diag-registry
r=$(new_repo); diag_repo "$r"; echo 'SYN003 x' >> "$r/core/tests/diag-names.txt"
expect diag-registry-names-differ "$r" 1 "diag-registry: 8 items, 1 failed" diag-registry
r=$(new_repo); diag_repo "$r"; echo 'int e = OZNI_D_SYN_oldName;' > "$r/cli/src/a.c"; commit "$r"
expect diag-registry-retired-named "$r" 1 "diag-registry: 8 items, 1 failed" diag-registry
r=$(new_repo); diag_repo "$r"; echo 'OZNI_DIAG_TIME(SCH999)' >> "$r/core/src/diag_times.def"; commit "$r"
expect time-code-unregistered "$r" 1 "diag-registry: 9 items, 1 failed" diag-registry
r=$(new_repo); diag_repo "$r"; echo 'OZNI_DIAG_TIME(SYN002)' >> "$r/core/src/diag_times.def"; commit "$r"
expect time-code-retired "$r" 1 "diag-registry: 9 items, 1 failed" diag-registry
r=$(new_repo); diag_repo "$r"; echo 'OZNI_DIAG_TIME(SYN001)' >> "$r/core/src/diag_times.def"; commit "$r"
expect time-code-not-in-retired-def "$r" 0 "diag-registry: 9 items, 0 failed" diag-registry
r=$(new_repo); diag_repo "$r"; rm "$r/core/src/diag_retired.def"; echo 'OZNI_DIAG_TIME(SYN002)' >> "$r/core/src/diag_times.def"
commit "$r"
expect retired-def-missing "$r" 1 "diag-registry: 8 items, 1 failed" diag-registry
r=$(new_repo); diag_repo "$r"
fake "$r" scripts/check-diag-registry.sh 'echo "unused: SYN009 SYN:gone" >&2
echo "diag: 2 codes, 0 duplicate codes, 0 duplicate names, 0 bad codes, 0 unlisted, 1 unused"; exit 1'
expect diag-registry-finding "$r" 1 "diag-registry: 8 items, 1 failed" diag-registry
saw diag-registry-finding-shown "      | unused: SYN009 SYN:gone"
r=$(new_repo)
expect diag-registry-empty-input "$r" 1 "diag-registry: 1 items, 5 failed" diag-registry

# estimates-separate
r=$(new_repo); mkdir -p "$r/stdlib"; echo 'ingredient Rice : Grain {}' > "$r/stdlib/a.ozen"; commit "$r"
expect estimates-separate-clean "$r" 0 "estimates-separate: 1 items, 0 failed" estimates-separate
printf 'ingredient Taro : Vegetable {\n  hardness: soft\n}\n' >> "$r/stdlib/a.ozen"; commit "$r"
expect estimates-separate-hardness "$r" 1 "estimates-separate: 1 items, 1 failed" estimates-separate
r=$(new_repo); mkdir -p "$r/stdlib"; echo 'property waitLimit = 2 h' > "$r/stdlib/a.ozen"; commit "$r"
expect estimates-separate-wait-limit "$r" 1 "estimates-separate: 1 items, 1 failed" estimates-separate
r=$(new_repo); mkdir -p "$r/stdlib"; echo 'property riseTime = { low: 10 min/L }' > "$r/stdlib/a.ozen"; commit "$r"
expect estimates-separate-rise-time "$r" 1 "estimates-separate: 1 items, 1 failed" estimates-separate
r=$(new_repo); mkdir -p "$r/stdlib"; echo 'property evaporationRate = { low: 2..8 ml/min }' > "$r/stdlib/a.ozen"; commit "$r"
expect estimates-separate-evaporation "$r" 1 "estimates-separate: 1 items, 1 failed" estimates-separate
r=$(new_repo)
expect estimates-separate-empty-input "$r" 1 "estimates-separate: 0 items, 1 failed" estimates-separate

# fuzz
r=$(new_repo)
fake "$r" scripts/fuzz-core.sh 'for t in ${FAKE_TARGETS:-parse typecheck schedule bundle kitchen}; do echo "fuzz-$t: 900 execs in ${FAKE_SECS:-$1} s, 3 seeds, ${FAKE_CRASHES:-0} crashes, 0 leaks, 0 timeouts"; done'
expect fuzz-long "$r" 0 "fuzz: 12 items, 0 failed" fuzz 100
ENVV=(FAKE_TARGETS="parse bundle")
expect fuzz-two-targets "$r" 1 "fuzz: 6 items, 1 failed" fuzz 100
ENVV=(FAKE_SECS=60)
expect fuzz-short "$r" 1 "fuzz: 12 items, 1 failed" fuzz 100
ENVV=(FAKE_CRASHES=1)
expect fuzz-crash "$r" 1 "fuzz: 12 items, 1 failed" fuzz 100
ENVV=(X=1)
mkdir -p "$r/build/fuzz-core/artifacts"; : > "$r/build/fuzz-core/artifacts/parse-crash-1"
expect fuzz-artifact "$r" 1 "fuzz: 12 items, 1 failed" fuzz 100
r=$(new_repo); fake "$r" scripts/fuzz-core.sh 'exit 0'
expect fuzz-empty-input "$r" 1 "fuzz: 2 items, 3 failed" fuzz 100

# golden
r=$(new_repo); configs "$r"
fake "$r" scripts/golden-entries.sh "printf 'a\nb\n'"
fake "$r" scripts/run-golden.sh 'echo "golden: ${FAKE_N:-2} passed, 0 failed, 0 timed out"'
expect golden-clean "$r" 0 "golden: 14 items, 0 failed" golden
ENVV=(FAKE_N=3)
expect golden-count-differs "$r" 1 "golden: 18 items, 4 failed" golden
ENVV=(X=1)
r=$(new_repo); configs "$r"
fake "$r" scripts/golden-entries.sh 'exit 0'
fake "$r" scripts/run-golden.sh 'echo "golden: 0 passed, 0 failed, 0 timed out"'
expect golden-empty-input "$r" 1 "golden: 0 items, 5 failed" golden

# lang-items
# estimate_items REPO: one row of the estimates' lang items, read by a file of the core
estimate_items() {
  mkdir -p "$1/core/src"
  printf 'OZNI_LANG(riseTime, property, _, "the time to boil a volume")\n' > "$1/core/src/estimate_items.def"
  printf 'static const char *read(void) { return ITEM(riseTime); }\n' > "$1/core/src/estimate.c"
}
r=$(new_repo); mkdir -p "$r/scripts"; printf 'min # the built-in function min\n' > "$r/scripts/lang-items-allow.txt"; estimate_items "$r"
expect lang-items-clean "$r" 0 "lang-items: 2 items, 0 failed" lang-items
printf 'discard\n' >> "$r/scripts/lang-items-allow.txt"
expect lang-items-no-reason "$r" 1 "lang-items: 3 items, 1 failed" lang-items
r=$(new_repo); mkdir -p "$r/scripts"; printf 'min sema.c # the built-in function min, in sema.c\n' > "$r/scripts/lang-items-allow.txt"
estimate_items "$r"
expect lang-items-files "$r" 0 "lang-items: 2 items, 0 failed" lang-items
r=$(new_repo); mkdir -p "$r/scripts"; printf 'min # the built-in function min\n\n' > "$r/scripts/lang-items-allow.txt"
estimate_items "$r"
expect lang-items-blank-line "$r" 1 "lang-items: 3 items, 1 failed" lang-items
r=$(new_repo); mkdir -p "$r/scripts"; : > "$r/scripts/lang-items-allow.txt"; estimate_items "$r"
expect lang-items-empty-input "$r" 1 "lang-items: 1 items, 1 failed" lang-items
r=$(new_repo); mkdir -p "$r/scripts"; printf 'min # the built-in function min\n' > "$r/scripts/lang-items-allow.txt"; estimate_items "$r"
printf 'OZNI_LANG(CutStyle, enum, _, "the cut styles")\n' >> "$r/core/src/estimate_items.def"
expect lang-items-unread-row "$r" 1 "lang-items: 3 items, 1 failed" lang-items
saw lang-items-unread-row-shown "      | CutStyle"
printf 'static const char *style = ITEM(CutStyleName);\n' >> "$r/core/src/estimate.c"
expect lang-items-row-prefix "$r" 1 "lang-items: 3 items, 1 failed" lang-items
r=$(new_repo); mkdir -p "$r/scripts"; printf 'min # the built-in function min\n' > "$r/scripts/lang-items-allow.txt"; estimate_items "$r"
printf 'OZNI_LANG(low, value, Heat, "a heat of a step")\n' >> "$r/core/src/estimate_items.def"
printf 'static const char *heat = ITEM_OF(Heat, low);\n' >> "$r/core/src/estimate.c"
expect lang-items-owned-row "$r" 0 "lang-items: 3 items, 0 failed" lang-items
printf 'static const char *named = ITEM(low);\n' > "$r/core/src/bundle.c"
sed -i '/ITEM_OF(Heat, low)/d' "$r/core/src/estimate.c"
expect lang-items-owned-row-by-name "$r" 1 "lang-items: 3 items, 1 failed" lang-items
r=$(new_repo); mkdir -p "$r/scripts"; printf 'min # the built-in function min\n' > "$r/scripts/lang-items-allow.txt"
expect lang-items-no-estimate-items "$r" 1 "lang-items: 1 items, 1 failed" lang-items

# nofloat
core_sources() {
  mkdir -p "$1/core/src" "$1/core/include"
  printf 'int add(int a, int b) { return a + b; }\n' > "$1/core/src/a.c"
  printf 'int add(int a, int b);\n' > "$1/core/src/a.h"
  printf 'int api(void);\n' > "$1/core/include/ozen.h"
}
r=$(new_repo); core_sources "$r"
expect nofloat-clean "$r" 0 "nofloat: 7 items, 0 failed" nofloat
printf 'double api(void);\n' > "$r/core/include/ozen.h"
expect nofloat-header "$r" 1 "nofloat: 7 items, 1 failed" nofloat
r=$(new_repo); core_sources "$r"; rm -r "$r/core/include"
expect nofloat-no-headers "$r" 1 "nofloat: 6 items, 1 failed" nofloat
r=$(new_repo)
expect nofloat-empty-input "$r" 1 "nofloat: 3 items, 3 failed" nofloat

# includes: the fixtures spell the internal folder through $src, so that this script passes the rule it tests
src=core/src
# include_repo LIB_LINE: a core whose ozen_lib has LIB_LINE, the command, a build script, a workflow that passes
# the folder as sources to scan, and a binding's script that includes only core/include
include_repo() {
  local r
  r=$(new_repo); mkdir -p "$r/core" "$r/cli" "$r/scripts" "$r/.github/workflows" "$r/bindings/linux"
  printf 'add_library(ozen_lib STATIC a.c)\n%s\nadd_executable(ozen_unit u.c)\ntarget_include_directories(ozen_unit PRIVATE src)\n' "$1" > "$r/core/CMakeLists.txt"
  printf 'target_include_directories(ozen PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../%s)\n' "$src" > "$r/cli/CMakeLists.txt"
  printf 'cc -I%s -c x.c\n' "$src" > "$r/scripts/build-plain.sh"
  printf '      - run: bash scripts/check-c23-subset.sh --ci /nonexistent %s cli/src\n' "$src" > "$r/.github/workflows/ci.yml"
  printf 'cc -I core/include x.c\n' > "$r/bindings/linux/build.sh"
  commit "$r"
  printf '%s\n' "$r"
}
r=$(include_repo 'target_include_directories(ozen_lib PRIVATE src)')
expect includes-ok "$r" 0 "includes: 7 items, 0 failed" includes
printf 'def nofloat(r):\n    inc = ["-Icore/include", "-I%s"]\n\n\ndef other(r):\n    pass\n' "$src" > "$r/scripts/rules_core.py"; commit "$r"
expect includes-lint-ok "$r" 0 "includes: 8 items, 0 failed" includes
printf 'def nofloat(r):\n    pass\n\n\ndef other(r):\n    inc = ["-I%s"]\n' "$src" > "$r/scripts/rules_core.py"; commit "$r"
expect includes-lint-elsewhere "$r" 1 "includes: 8 items, 1 failed" includes
saw includes-lint-elsewhere-line "      | scripts/rules_core.py:6:    inc = [\"-I$src\"]"
r=$(include_repo 'target_include_directories(ozen_lib PUBLIC src)')
expect includes-public "$r" 1 "includes: 7 items, 1 failed" includes
r=$(include_repo 'target_include_directories(ozen_lib INTERFACE src)')
expect includes-interface "$r" 1 "includes: 7 items, 1 failed" includes
r=$(include_repo 'target_include_directories(ozen_lib PUBLIC include PRIVATE src)')
expect includes-public-include-ok "$r" 0 "includes: 8 items, 0 failed" includes
r=$(include_repo 'target_include_directories(ozen_lib PRIVATE src)')
mkdir -p "$r/bindings/android"; printf 'cc -I "$root/%s" x.c\n' "$src" > "$r/bindings/android/build.sh"; commit "$r"
expect includes-third "$r" 1 "includes: 8 items, 1 failed" includes
r=$(include_repo 'target_include_directories(ozen_lib PRIVATE src)')
mkdir -p "$r/bindings/apple"; printf 'include_directories(../../%s)\n' "$src" > "$r/bindings/apple/CMakeLists.txt"; commit "$r"
expect includes-third-cmake "$r" 1 "includes: 8 items, 1 failed" includes
r=$(include_repo 'add_library(ozen_core STATIC b.c)')
sed -i '/ozen_lib/d' "$r/core/CMakeLists.txt"; commit "$r"
expect includes-no-lib "$r" 1 "includes: 6 items, 1 failed" includes
r=$(new_repo)
expect includes-empty-input "$r" 1 "includes: 1 items, 2 failed" includes

# header-names
r=$(new_repo); mkdir -p "$r/core/src" "$r/cli/src"; echo x > "$r/core/src/limit.h"; echo x > "$r/cli/src/main.h"; commit "$r"
expect header-names-clean "$r" 0 "header-names: 2 items, 0 failed" header-names
echo x > "$r/core/src/limits.h"; commit "$r"
expect header-names-limits "$r" 1 "header-names: 3 items, 1 failed" header-names
r=$(new_repo); mkdir -p "$r/core/src/sys"; echo x > "$r/core/src/sys/stat.h"; echo x > "$r/core/src/stat.h"; commit "$r"
expect header-names-subdir "$r" 1 "header-names: 2 items, 1 failed" header-names
r=$(new_repo)
expect header-names-empty-input "$r" 1 "header-names: 0 items, 1 failed" header-names

# noint128
r=$(new_repo); mkdir -p "$r/core" "$r/cli"; echo 'int a;' > "$r/core/a.c"; echo 'int b;' > "$r/cli/b.c"; commit "$r"
expect noint128-clean "$r" 0 "noint128: 2 items, 0 failed" noint128
echo '__int128 a;' > "$r/core/a.c"; commit "$r"
expect noint128-match "$r" 1 "noint128: 2 items, 1 failed" noint128
r=$(new_repo)
expect noint128-empty-input "$r" 1 "noint128: 0 items, 1 failed" noint128

# oom: the fake tests that record append their arguments, one call per line, to build/core-gcc-debug-san/calls
record='echo "$*" >> "$(dirname "$0")/calls"'
oom_repo() {
  local r f
  r=$(new_repo); mkdir -p "$r/tests/golden"
  for f in "$@"; do mkdir -p "$(dirname "$r/tests/golden/$f")"; echo x > "$r/tests/golden/$f"; done
  printf '%s\n' "$r"
}

# calls_are NAME REPO WANT_CALLS WANT_FILES: the number of calls, and the files the calls named, sorted
calls_are() {
  local name=$1 log="$2/build/core-gcc-debug-san/calls" calls files
  cases=$((cases + 1))
  calls=$(grep -c '' "$log" 2>/dev/null || true)
  files=$( (tr ' ' '\n' < "$log" | grep -v '^$' | sort | tr '\n' ' ') 2>/dev/null || true)
  if [ "$calls" != "$3" ] || [ "$files" != "$4" ]; then
    echo "FAIL $name: $calls calls naming '$files', want $3 naming '$4'" >&2
    failed=$((failed + 1))
  fi
}

for j in 1 3; do
  ENVV=(OZEN_OOM_JOBS=$j)
  r=$(oom_repo a/one.ozen a/deep/two.ozen)
  fake "$r" build/core-gcc-debug-san/ozen_oom_test "$record"'; echo "oom: $# files, 3 points, 0 failures"'
  expect oom-every-depth-$j "$r" 0 "oom: $((j < 2 ? 4 : 5)) items, 0 failed" oom
  calls_are oom-every-depth-$j-files "$r" "$((j < 2 ? j : 2))" "tests/golden/a/deep/two.ozen tests/golden/a/one.ozen "
  r=$(oom_repo a/one.ozen)
  fake "$r" build/core-gcc-debug-san/ozen_oom_test 'case ":$ASAN_OPTIONS:" in *:detect_stack_use_after_return=1:*verbosity=0:*) n=0 ;; *) n=1 ;; esac; echo "oom: $# files, 3 points, $n failures"'
  ENVV=(OZEN_OOM_JOBS=$j ASAN_OPTIONS=verbosity=0)
  expect oom-stack-return-$j "$r" 0 "oom: 3 items, 0 failed" oom
  ENVV=(OZEN_OOM_JOBS=$j)
  fake "$r" build/core-gcc-debug-san/ozen_oom_test 'echo "oom: 1 files, 3 points, 2 failures"'
  expect oom-failures-$j "$r" 1 "oom: 3 items, 1 failed" oom
  r=$(oom_repo)
  fake "$r" build/core-gcc-debug-san/ozen_oom_test 'echo "oom: 0 files, 0 points, 0 failures"'
  expect oom-empty-input-$j "$r" 1 "oom: 1 items, 2 failed" oom
done
ENVV=(OZEN_OOM_JOBS=3)
r=$(oom_repo a.ozen b.ozen c.ozen d/e.ozen f.ozen)
fake "$r" build/core-gcc-debug-san/ozen_oom_test "$record"'; echo "oom: $# files, 3 points, 0 failures"'
expect oom-parallel "$r" 0 "oom: 9 items, 0 failed" oom
calls_are oom-parallel-files "$r" 3 \
  "tests/golden/a.ozen tests/golden/b.ozen tests/golden/c.ozen tests/golden/d/e.ozen tests/golden/f.ozen "
r=$(oom_repo a.ozen b.ozen c.ozen)
fake "$r" build/core-gcc-debug-san/ozen_oom_test 'case "$*" in *c.ozen*) n=1 ;; *) n=0 ;; esac; echo "oom: $# files, 3 points, $n failures"'
expect oom-one-fails "$r" 1 "oom: 7 items, 1 failed" oom
saw oom-one-fails-line "FAIL  oom: 3 processes: oom: 3 files, 9 points, 1 failures"
ENVV=(OZEN_OOM_JOBS=2)
r=$(oom_repo a.ozen b.ozen c.ozen d.ozen)
fake "$r" build/core-gcc-debug-san/ozen_oom_test 'case "$*" in *d.ozen*) n=$(($# - 1)) ;; *) n=$# ;; esac; echo "oom: $n files, 3 points, 0 failures"'
expect oom-short "$r" 1 "oom: 7 items, 1 failed" oom
saw oom-short-line "FAIL  files run: got 'process 2 ran 1 of 2', want '4'"
ENVV=(OZEN_OOM_JOBS=8)
r=$(oom_repo a.ozen)
fake "$r" build/core-gcc-debug-san/ozen_oom_test "$record"'; echo "oom: $# files, 3 points, 0 failures"'
expect oom-more-jobs-than-inputs "$r" 0 "oom: 3 items, 0 failed" oom
calls_are oom-more-jobs-than-inputs-files "$r" 1 "tests/golden/a.ozen "
ENVV=(OZEN_OOM_JOBS=none)
fake "$r" build/core-gcc-debug-san/ozen_oom_test 'echo "oom: $# files, 3 points, 0 failures"'
expect oom-jobs-not-a-number "$r" 1 "oom: 2 items, 1 failed" oom
# OZEN_OOM_SHARD=K/N: the sorted inputs split round robin into N shards, and the K-th runs; the shards together run
# every input once
for j in 1 3; do
  r=$(oom_repo a.ozen b.ozen c.ozen d/e.ozen f.ozen)
  fake "$r" build/core-gcc-debug-san/ozen_oom_test "$record"'; echo "oom: $# files, 3 points, 0 failures"'
  ENVV=(OZEN_OOM_JOBS=$j OZEN_OOM_SHARD=1/2)
  expect oom-shard-first-$j "$r" 0 "oom: $((j < 3 ? 7 : 9)) items, 0 failed" oom
  calls_are oom-shard-first-$j-files "$r" "$((j < 3 ? 1 : 3))" "tests/golden/a.ozen tests/golden/c.ozen tests/golden/f.ozen "
  [ "$j" -eq 1 ] && saw oom-shard-first-line "ok    oom: shard 1/2, 1 processes: oom: 3 files, 3 points, 0 failures"
  ENVV=(OZEN_OOM_JOBS=$j OZEN_OOM_SHARD=2/2)
  expect oom-shard-second-$j "$r" 0 "oom: $((j < 3 ? 7 : 8)) items, 0 failed" oom
  calls_are oom-shard-every-input-once-$j "$r" "$((j < 3 ? 2 : 5))" \
    "tests/golden/a.ozen tests/golden/b.ozen tests/golden/c.ozen tests/golden/d/e.ozen tests/golden/f.ozen "
done
r=$(oom_repo a.ozen b.ozen)
fake "$r" build/core-gcc-debug-san/ozen_oom_test 'echo "oom: $# files, 3 points, 0 failures"'
n=0
for v in 0/2 3/2 1/0 2 x/2 1/2/3 " 1/2"; do
  n=$((n + 1))
  ENVV=(OZEN_OOM_JOBS=1 "OZEN_OOM_SHARD=$v")
  expect oom-shard-not-k-of-n-$n "$r" 1 "oom: 3 items, 1 failed" oom
done
r=$(oom_repo a.ozen)
fake "$r" build/core-gcc-debug-san/ozen_oom_test 'echo "oom: $# files, 3 points, 0 failures"'
ENVV=(OZEN_OOM_JOBS=1 OZEN_OOM_SHARD=2/2)
expect oom-shard-empty "$r" 1 "oom: 2 items, 1 failed" oom
ENVV=(X=1)

# pure
r=$(new_repo); configs "$r"
fake "$r" scripts/check-pure.sh 'echo "pure: 0 disallowed symbols, 0 disallowed includes"'
expect pure-clean "$r" 0 "pure: 4 items, 0 failed" pure
fake "$r" scripts/check-pure.sh 'echo "disallowed symbol: build/core-gcc-release/libozen.a: fopen" >&2; echo "pure: 1 disallowed symbols, 0 disallowed includes"; exit 1'
expect pure-symbol "$r" 1 "pure: 4 items, 2 failed" pure
fake "$r" scripts/check-pure.sh 'echo "pure: 0 disallowed symbols, 0 disallowed includes"; [ "$1" = --san ] && exit 1; exit 0'
expect pure-sanitizer-only "$r" 1 "pure: 4 items, 1 failed" pure
fake "$r" scripts/check-pure.sh 'exit 0'
expect pure-empty-input "$r" 1 "pure: 4 items, 2 failed" pure
# The libraries are those of the listed configurations: the release builds plain, the sanitized ones with --san.
fake "$r" scripts/check-pure.sh 'case "$*" in "core/src build/core-x-release/libozen.a" | "--san core/src build/core-y-debug-san/libozen.a") ;; *) exit 1 ;; esac
echo "pure: 0 disallowed symbols, 0 disallowed includes"'
printf 'core-x-release\tgcc\tc2x\ncore-y-debug-san\tclang\tc23\n' > "$r/scripts/core-configs.txt"
expect pure-listed-configs "$r" 0 "pure: 2 items, 0 failed" pure

# std-embed
r=$(new_repo)
fake "$r" build/core-gcc-release/ozen 'printf "// file: a\\nx\\n// file: b\\ny\\n"'
fake "$r" scripts/concat-std.sh 'printf "// file: a\\nx\\n// file: b\\ny\\n"'
expect std-embed-clean "$r" 0 "std-embed: 4 items, 0 failed" std-embed
fake "$r" scripts/concat-std.sh '[ "$1" = stdlib ] && printf "// file: a\\nz\\n// file: b\\ny\\n" || printf "// file: a\\nx\\n// file: b\\ny\\n"'
expect std-embed-differs "$r" 1 "std-embed: 4 items, 1 failed" std-embed
fake "$r" scripts/concat-std.sh 'exit 0'
expect std-embed-empty-input "$r" 1 "std-embed: 0 items, 2 failed" std-embed

# state
state_repo() {
  local r
  r=$(new_repo)
  mkdir -p "$r/core/src" "$r/scripts" "$r/stdlib"
  printf '# NAME [ROLE]: a function of the states\nozni_sema_apply_until\n\nleaf_effects\nalts_ok part\nozni_sema_matches matcher\n' > "$r/scripts/state-functions.txt"
  printf 'axis shape : { whole, cut(style: CutStyle, size: Length) }\naxis prep : set { washed, soaked(time: Time) }\n' > "$r/stdlib/prelude.ozen"
  printf 'void ozni_sema_apply_until(sema *s,\n                           int x) {\n}\n\nstatic void leaf_effects(sema *s) {\n}\n' > "$r/core/src/state.c"
  printf 'static bool alts_ok(sema *s) {\n  return s->c != %s;\n}\n\nbool ozni_sema_matches(sema *s, unsigned mode) {\n  return alts_ok(s);\n}\n' "'{'" >> "$r/core/src/state.c"
  printf '#include "sema_int.h"\nvoid ozni_sema_apply_until(sema *s,\n                           int x);\n/* static void leaf_effects(sema *s) { */\nstatic void call_action(sema *s) {\n  ozni_sema_apply_until(s, 1);\n  /* alts_ok(s) */\n  ozni_sema_matches(s, 0);\n}\n' > "$r/core/src/sema.c"
  printf 'core/src/sema.c\tcheck\ncore/src/state.c\tcheck\ncore/src/units.c\tcheck\ncore/src/call.c\tcheck\ncore/src/eval.c\tcheck\ncore/src/plan.c\tschedule\n' > "$r/scripts/layers.txt"
  printf '%s\n' "$r"
}
r=$(state_repo)
expect state-clean "$r" 0 "state: 14 items, 0 failed" state
r=$(state_repo); printf 'void ozni_sema_apply_until(sema *s, int x) {\n}\n' >> "$r/core/src/sema.c"
expect state-defined-in-sema "$r" 1 "state: 14 items, 1 failed" state
r=$(state_repo); printf 'static void leaf_effects(sema *s) {\n}\n' > "$r/core/src/state.c"
expect state-not-in-state "$r" 1 "state: 14 items, 1 failed" state
r=$(state_repo); printf 'static void leaf_effects(sema *s) {\n  if (str_is(S(s, name), "size")) {\n  }\n}\n' >> "$r/core/src/state.c"
expect state-literal-arg "$r" 1 "state: 14 items, 1 failed" state
r=$(state_repo); printf 'static void put(sema *s) {\n  /* "time" */ puts("with: \\"x\\"");\n}\n' >> "$r/core/src/sema.c"
expect state-literal-in-comment "$r" 0 "state: 14 items, 0 failed" state
r=$(state_repo); printf 'bool ozni_sema_output_satisfies(sema *s, unsigned mode) {\n  return alts_ok(s);\n}\n' >> "$r/core/src/state.c"
expect state-two-matchers "$r" 1 "state: 14 items, 1 failed" state
r=$(state_repo); printf 'static bool output_fits(sema *s) {\n  return alts_ok(s);\n}\n' >> "$r/core/src/sema.c"
expect state-part-called-in-sema "$r" 1 "state: 14 items, 1 failed" state
r=$(state_repo); printf 'leaf_effects matcher\n' >> "$r/scripts/state-functions.txt"
expect state-two-listed-matchers "$r" 1 "state: 16 items, 1 failed" state
r=$(state_repo); printf '#include "sema_int.h"\n\nstatic void bind(sema *s) {\n}\n\nstatic void leaf_effects(sema *s) {\n}\n' > "$r/core/src/units.c"
expect state-elsewhere "$r" 1 "state: 14 items, 1 failed" state
r=$(state_repo); printf '#include "keys.h"\n\nstatic void leaf_effects(const key_row *k) {\n}\n' > "$r/core/src/units.c"
expect state-homonym-ok "$r" 0 "state: 14 items, 0 failed" state
r=$(state_repo); printf 'static void call_args(sema *s) {\n  if (str_is(S(s, name), "time")) {\n  }\n}\n' > "$r/core/src/call.c"
expect state-literal-other-file "$r" 1 "state: 14 items, 1 failed" state
r=$(state_repo); printf 'static void plan_args(sema *s) {\n  if (str_is(S(s, name), "time")) {\n  }\n}\n' > "$r/core/src/plan.c"
expect state-literal-other-layer-ok "$r" 0 "state: 14 items, 0 failed" state
r=$(state_repo); printf 'static bool whole_size(sema *s, const food *f, ozni_qty *q) {\n  return ozni_sema_food_prop(s, f, "size", q);\n}\n' > "$r/core/src/call.c"
expect state-literal-food-prop-ok "$r" 0 "state: 14 items, 0 failed" state
r=$(state_repo); printf 'static bool eval_alt(sema *s) {\n  return alts_ok(s);\n}\n' > "$r/core/src/eval.c"
expect state-matcher-part-other-file "$r" 1 "state: 14 items, 1 failed" state
r=$(state_repo); sed -i '/state.c/d' "$r/scripts/layers.txt"
expect state-not-of-check "$r" 1 "state: 14 items, 1 failed" state
r=$(new_repo)
expect state-empty-input "$r" 1 "state: 2 items, 6 failed" state

# unit with ctest
r=$(new_repo); configs "$r"
fake "$r" bin/ctest 'case "$*" in *-N*) echo "Total Tests: 2"; exit 0 ;; esac
printf "1/2 Test #1: unit_a ...   Passed\n2/2 Test #2: unit_b ...   Passed\n\n100%% tests passed out of 2\n\nTotal Test time (real) = 0.01 sec\n"'
ENVV=(PATH="$r/bin:$PATH")
expect unit-ctest "$r" 0 "unit: 6 items, 0 failed" unit
fake "$r" bin/ctest 'case "$*" in *-N*) echo "Total Tests: 2"; exit 0 ;; *--version*) exit 0 ;; esac
printf "1/2 Test #1: unit_a ...   Passed\n2/2 Test #2: unit_parse ...***Failed\n\n50%% tests passed, 1 tests failed out of 2\n\nThe following tests FAILED:\n    2 - unit_parse (Failed)\n"; exit 8'
expect unit-ctest-fails "$r" 1 "unit: 6 items, 4 failed" unit
fake "$r" bin/ctest 'case "$*" in *-N*) echo "Total Tests: 3"; exit 0 ;; esac
printf "100%% tests passed out of 2\n"'
expect unit-ctest-count "$r" 1 "unit: 7 items, 4 failed" unit
# a ctest that fails its version probe sends the check to scripts/run-unit.sh
r=$(new_repo); configs "$r"
fake "$r" bin/ctest 'exit 1'
fake "$r" scripts/run-unit.sh 'if [ "$1" = --list ]; then printf "a ozen_unit a\nb ozen_unit b\nwill_fail_with_sanitizers x\n"; exit 0; fi
echo "unit: 2 tests, 0 failed"'
ENVV=(PATH="$r/bin:$PATH")
expect unit-without-ctest "$r" 0 "unit: 14 items, 0 failed" unit
fake "$r" scripts/run-unit.sh 'if [ "$1" = --list ]; then printf "a ozen_unit a\nb ozen_unit b\n"; exit 0; fi
case "$1" in *-san) echo "FAIL b"; echo "unit: 2 tests, 1 failed"; exit 1 ;; esac
echo "unit: 2 tests, 0 failed"'
expect unit-without-ctest-fails "$r" 1 "unit: 10 items, 2 failed" unit
fake "$r" scripts/run-unit.sh 'exit 0'
expect unit-empty-input "$r" 1 "unit: 0 items, 5 failed" unit
ENVV=(X=1)

# unit-list
unit_list_repo() {
  local r
  r=$(new_repo)
  mkdir -p "$r/core/tests/unit" "$r/scripts"
  cp "$here/../core/CMakeLists.txt" "$r/core/"
  cp "$here/../core/tests/unit/tests.def" "$r/core/tests/unit/"
  cp "$here/run-unit.sh" "$r/scripts/"
  printf '%s\n' "$r"
}
r=$(unit_list_repo)
expect unit-list-ok "$r" 0 "unit-list: 37 items, 0 failed" unit-list
r=$(unit_list_repo); printf 'add_test(NAME extra_one COMMAND ozen_unit extra_one)\n' >> "$r/core/CMakeLists.txt"
expect unit-list-extra "$r" 1 "unit-list: 38 items, 1 failed" unit-list
r=$(unit_list_repo); sed -i '/^add_test(NAME std_check_other_std /d' "$r/core/CMakeLists.txt"
expect unit-list-missing "$r" 1 "unit-list: 36 items, 1 failed" unit-list
r=$(unit_list_repo); sed -i 's/ozen_unit ${t} ${OZN_GOLDEN_INPUTS})/ozen_unit ${t})/' "$r/core/CMakeLists.txt"
expect unit-list-args "$r" 1 "unit-list: 37 items, 1 failed" unit-list
r=$(unit_list_repo); sed -i 's/(arena_poison|stack_return)_detects/(arena_poison)_detects/' "$r/core/CMakeLists.txt"
expect unit-list-will-fail "$r" 1 "unit-list: 37 items, 1 failed" unit-list
r=$(unit_list_repo); printf 'OZN_TEST(new_one)\n' >> "$r/core/tests/unit/tests.def"
expect unit-list-new-test "$r" 0 "unit-list: 38 items, 0 failed" unit-list
r=$(unit_list_repo); printf 'void test_levels_possible(void) {}\nvoid test_never_run(void) {}\n' > "$r/core/tests/unit/test_x.c"
expect unit-list-unlisted-test "$r" 1 "unit-list: 37 items, 1 failed" unit-list
saw unit-list-unlisted-name "      | core/tests/unit/test_x.c: test_never_run is not a line of core/tests/unit/tests.def"
r=$(new_repo); fake "$r" scripts/run-unit.sh 'exit 0'
expect unit-list-empty-input "$r" 1 "unit-list: 0 items, 1 failed" unit-list

# bundle-stable
r=$(new_repo)
fake "$r" build/core-gcc-release/ozen 'echo "bundle {" > "$4"'
expect bundle-stable-clean "$r" 0 "bundle-stable: 2 items, 0 failed" bundle-stable
fake "$r" build/core-gcc-release/ozen 'echo "$$" > "$4"'
expect bundle-stable-differs "$r" 1 "bundle-stable: 2 items, 1 failed" bundle-stable
fake "$r" build/core-gcc-release/ozen ': > "$4"'
expect bundle-stable-empty-input "$r" 1 "bundle-stable: 0 items, 1 failed" bundle-stable
fake "$r" build/core-gcc-release/ozen 'exit 3'
expect bundle-stable-exit "$r" 1 "bundle-stable: 1 items, 1 failed" bundle-stable

# ledger
ledger_repo() {
  local r
  r=$(new_repo)
  mkdir -p "$r/core/src" "$r/scripts"
  printf '# NAME [ROLE]: a function of the ledger\nozni_sema_finish_entry\n\nreport_unused\nozni_sema_to_volume volume\nozni_sema_to_mass mass\ncheck_cooked_one edibility\ncand_min_doneness default\n' > "$r/scripts/ledger-functions.txt"
  printf 'static void report_unused(sema *s) {\n  if (s->c != %s) {\n  }\n}\n\nvoid ozni_sema_finish_entry(sema *s,\n                           int x) {\n  report_unused(s);\n}\n' "'{'" > "$r/core/src/ledger.c"
  printf 'bool ozni_sema_to_mass(sema *s, const food *f) {\n  int volume = dim_named(s, LANG(Volume));\n  return volume >= 0 && ozni_sema_food_prop(s, f, "density", nullptr);\n}\n' >> "$r/core/src/ledger.c"
  printf 'bool ozni_sema_to_volume(sema *s, const food *f) {\n  ozni_qty d;\n  return dim_named(s, LANG(Volume)) >= 0 && ozni_sema_to_mass(s, f) && ozni_sema_food_prop(s, f, "density", &d);\n}\n' >> "$r/core/src/ledger.c"
  printf 'static void check_cooked_one(sema *s, const food *f) {\n  ozni_sema_min_doneness(s, f);\n}\n' >> "$r/core/src/ledger.c"
  printf 'static int cand_min_doneness(sema *s, const cand *c) {\n  return cand_written(s, c, named(s, LANG(Hazard)));\n}\n' >> "$r/core/src/ledger.c"
  printf '#include "sema_int.h"\nvoid ozni_sema_finish_entry(sema *s,\n                           int x);\n/* static void report_unused(sema *s) { */\nstatic void end_entry(sema *s) {\n  ozni_sema_finish_entry(s, 1);\n}\n' > "$r/core/src/sema.c"
  printf 'core/src/sema.c\tcheck\ncore/src/ledger.c\tcheck\ncore/src/serve.c\tcheck\ncore/src/dish.c\tcheck\ncore/src/plan.c\tschedule\n' > "$r/scripts/layers.txt"
  printf '%s\n' "$r"
}
r=$(ledger_repo)
expect ledger-clean "$r" 0 "ledger: 24 items, 0 failed" ledger
r=$(ledger_repo); printf 'static void report_unused(sema *s) {\n}\n' >> "$r/core/src/sema.c"
expect ledger-defined-in-sema "$r" 1 "ledger: 25 items, 1 failed" ledger
r=$(ledger_repo); sed -i 's/^static void report_unused(/static void report_other(/' "$r/core/src/ledger.c"
expect ledger-not-in-ledger "$r" 1 "ledger: 24 items, 1 failed" ledger
r=$(ledger_repo); printf 'static void plate_capacity(sema *s, const food *f) {\n  ozni_qty d;\n  if (dim_named(s, LANG(Volume)) >= 0 && ozni_sema_food_prop(s, f, "density", &d)) {\n  }\n}\n' >> "$r/core/src/sema.c"
expect ledger-two-volumes "$r" 1 "ledger: 25 items, 1 failed" ledger
r=$(ledger_repo); printf 'report_unused volume\n' >> "$r/scripts/ledger-functions.txt"
expect ledger-two-marked-volumes "$r" 1 "ledger: 26 items, 1 failed" ledger
r=$(ledger_repo); printf 'static void plate_capacity(sema *s, const food *f) {\n  /* the density of LANG(Volume) */\n  ozni_sema_to_volume(s, f);\n}\n' >> "$r/core/src/sema.c"
expect ledger-volume-in-comment "$r" 0 "ledger: 25 items, 0 failed" ledger
r=$(ledger_repo); sed -i 's/  ozni_sema_min_doneness(s, f);/  ozni_sema_food_has(s, f, named(s, LANG(Hazard)));/' "$r/core/src/ledger.c"
expect ledger-hazard-in-edibility "$r" 1 "ledger: 24 items, 1 failed" ledger
r=$(ledger_repo); printf 'report_unused default\n' >> "$r/scripts/ledger-functions.txt"
expect ledger-two-defaults "$r" 1 "ledger: 26 items, 1 failed" ledger
r=$(ledger_repo); printf '#include "sema_int.h"\n\nstatic void report_unused(sema *s) {\n}\n' > "$r/core/src/dish.c"
expect ledger-elsewhere "$r" 1 "ledger: 25 items, 1 failed" ledger
r=$(ledger_repo); printf 'static void plate_capacity(sema *s, const food *f) {\n  ozni_qty d;\n  if (dim_named(s, LANG(Volume)) >= 0 && ozni_sema_food_prop(s, f, "density", &d)) {\n  }\n}\n' > "$r/core/src/serve.c"
expect ledger-density-other-file "$r" 1 "ledger: 25 items, 1 failed" ledger
r=$(ledger_repo); printf 'static void plate_capacity(sema *s, const food *f) {\n  ozni_qty d;\n  if (dim_named(s, LANG(Volume)) >= 0 && ozni_sema_food_prop(s, f, "density", &d)) {\n  }\n}\n' > "$r/core/src/plan.c"
expect ledger-density-other-layer-ok "$r" 0 "ledger: 24 items, 0 failed" ledger
r=$(ledger_repo); printf '#include "sema_int.h"\n\nstatic void check_cooked_one(sema *s, const food *f) {\n  ozni_sema_food_has(s, f, named(s, LANG(Hazard)));\n}\n' > "$r/core/src/serve.c"
expect ledger-hazard-other-file "$r" 1 "ledger: 25 items, 2 failed" ledger
r=$(ledger_repo); sed -i '/ledger.c/d' "$r/scripts/layers.txt"
expect ledger-not-of-check "$r" 1 "ledger: 18 items, 1 failed" ledger
r=$(new_repo)
expect ledger-empty-input "$r" 1 "ledger: 4 items, 8 failed" ledger

cases=$((cases + 1))
r=$(new_repo)
if (cd "$r" && python3 -B "$here/rules_core.py" no-such >/dev/null 2>&1); then
  echo "FAIL unknown-subcommand: exit 0" >&2
  failed=$((failed + 1))
fi

# duplicates
# nam014 FILE OWNER KEY: a line of an expected output with duplicateArgument
nam014() { printf 'error NAM014 duplicateArgument main.ozen:2:3-2:9 args=["%s", "%s"]: duplicate argument\n' "$2" "$3" >> "$1"; }
dup_repo() {
  local r g
  r=$(new_repo); g=$r/tests/golden/duplicates
  mkdir -p "$r/core/src" "$g/fields-package"
  printf '#define OZNI_NODE_KINDS(X) \\\n  X(File) X(Record) X(Entry) X(Field)\n\ntypedef int kind;\n' > "$r/core/src/ast.h"
  printf 'OZNI_FIELD("ingredient", "axes", NAMES, "Names", "", ONCE)\n' > "$r/core/src/fields.def"
  printf 'OZNI_FIELD("action", "variant", LINE, "Variant", "variant", EACH)\n' >> "$r/core/src/fields.def"
  printf 'OZNI_FIELD("package", "version", STRING, "String", "", ONCE)\n' >> "$r/core/src/fields.def"
  printf 'OZNI_FIELD("ingredient.heating", "at", QUANTITY, "Length", "", ONCE)\n' > "$r/core/src/estimate_fields.def"
  printf 'OZNI_KEYS("records", Record, Entry, NAME, DECLARATION)\nOZNI_UNKEYED(File, "its children are declarations")\n' \
    > "$r/core/src/keys.def"
  printf 'OZNI_ANNOTATION("allow", PLAIN, BY, OZNI_ARGS(OZNI_SOME("name", LEVEL, "")), ON_ANY)\n' > "$r/core/src/annotations.def"
  printf 'OZNI_ANNOTATION("vessel", PLAIN, ONCE, OZNI_ARGS(), ON_RECIPE)\n' >> "$r/core/src/annotations.def"
  nam014 "$g/fields-ingredient.out" Kelp axes
  nam014 "$g/fields-action.out" peel variant
  nam014 "$g/fields-package/expected.out" book version
  nam014 "$g/fields-ingredient-heating.out" Kelp at
  nam014 "$g/records.out" Kelp temp
  nam014 "$g/annotations.out" soup vessel
  commit "$r"
  printf '%s\n' "$r"
}
r=$(dup_repo)
expect duplicates-pass "$r" 0 "duplicates: 33 items, 0 failed" duplicates
r=$(dup_repo); rm "$r/tests/golden/duplicates/records.out"; commit "$r"
expect duplicates-row-without-golden "$r" 1 "duplicates: 33 items, 1 failed" duplicates
saw duplicates-row-without-golden-name "      | records: no golden tests/golden/duplicates/records"
r=$(dup_repo); sed -i 's/^error NAM014/warning TYP003/' "$r/tests/golden/duplicates/records.out"; commit "$r"
expect duplicates-golden-without-code "$r" 1 "duplicates: 33 items, 1 failed" duplicates
r=$(dup_repo); rm "$r/tests/golden/duplicates/fields-action.out"; commit "$r"
expect duplicates-field-golden-missing "$r" 1 "duplicates: 33 items, 1 failed" duplicates
saw duplicates-field-golden-missing-name "      | action: no golden tests/golden/duplicates/fields-action"
r=$(dup_repo); : > "$r/tests/golden/duplicates/fields-ingredient-heating.out"; commit "$r"
expect duplicates-field-without-code "$r" 1 "duplicates: 33 items, 1 failed" duplicates
saw duplicates-field-without-code-name \
  "      | ingredient.heating.at: no NAM014 naming it in tests/golden/duplicates/fields-ingredient-heating"
r=$(dup_repo); sed -i 's/, EACH)$/)/' "$r/core/src/fields.def"; commit "$r"
expect duplicates-field-unmarked "$r" 1 "duplicates: 33 items, 1 failed" duplicates
r=$(dup_repo); sed -i 's/X(Field)/X(Field) X(Plate)/' "$r/core/src/ast.h"; commit "$r"
expect duplicates-kind-unlisted "$r" 1 "duplicates: 35 items, 1 failed" duplicates
saw duplicates-kind-unlisted-name "      | Plate"
r=$(dup_repo); printf 'OZNI_UNKEYED(Gone, "a kind that was removed")\n' >> "$r/core/src/keys.def"; commit "$r"
expect duplicates-dead-row "$r" 1 "duplicates: 36 items, 1 failed" duplicates
saw duplicates-dead-row-name "      | Gone"
r=$(dup_repo); printf 'OZNI_ANNOTATION("cue", RECORD, OZNI_ARGS(), ON_ENUM)\n' >> "$r/core/src/annotations.def"; commit "$r"
expect duplicates-annotation-unmarked "$r" 1 "duplicates: 35 items, 1 failed" duplicates
r=$(dup_repo); printf 'OZNI_ANNOTATION("fixed", PLAIN, ONCE, OZNI_ARGS(), ON_RULE)\n' >> "$r/core/src/annotations.def"; commit "$r"
expect duplicates-annotation-without-code "$r" 1 "duplicates: 36 items, 1 failed" duplicates
saw duplicates-annotation-without-code-name "      | fixed"
r=$(new_repo)
expect duplicates-empty "$r" 1 "duplicates: 0 items, 10 failed" duplicates

# allergen-dirt
# std_repo: a std that declares the dirt allergen and an allergen food without it in leaves:, and an estimates package
std_repo() {
  local r
  r=$(new_repo); mkdir -p "$r/stdlib" "$r/estimates"
  printf 'trait Allergen<kind: AllergenKind>\ntrait Grain\ndirt allergen : Allergen\ndirt starch : Sticky\n' > "$r/stdlib/prelude.ozen"
  printf 'ingredient Naan : Grain, Allergen<wheat> {\n  leaves: starch\n}\n' >> "$r/stdlib/prelude.ozen"
  printf 'action cut(x: Food) -> x {\n  leaves: x on CuttingSurface\n}\n' >> "$r/stdlib/prelude.ozen"
  printf 'property waitTime = 5 min\n' > "$r/estimates/prelude.ozen"
  commit "$r"
  printf '%s\n' "$r"
}
r=$(std_repo)
expect allergen-dirt-pass "$r" 0 "allergen-dirt: 7 items, 0 failed" allergen-dirt
r=$(std_repo); sed -i 's/  leaves: starch$/  leaves: starch, allergen/' "$r/stdlib/prelude.ozen"; commit "$r"
expect allergen-dirt-hand-written "$r" 1 "allergen-dirt: 7 items, 1 failed" allergen-dirt
saw allergen-dirt-hand-written-name "      | stdlib/prelude.ozen:6: ingredient Naan leaves allergen"
r=$(std_repo)
printf 'trait Gluten : Allergen<wheat>\ndirt crumbs : Gluten\ningredient Roll {\n  leaves: crumbs\n}\n' >> "$r/estimates/prelude.ozen"
commit "$r"
expect allergen-dirt-trait-descendant "$r" 1 "allergen-dirt: 10 items, 1 failed" allergen-dirt
saw allergen-dirt-trait-descendant-name "      | estimates/prelude.ozen:5: ingredient Roll leaves crumbs"
r=$(new_repo)
expect allergen-dirt-empty "$r" 1 "allergen-dirt: 0 items, 1 failed" allergen-dirt

# unread-fields
r=$(new_repo); mkdir -p "$r/core/src" "$r/scripts"
printf 'OZNI_FIELD("ingredient", "axes", NAMES, "Names", "", ONCE)\nOZNI_FIELD("ingredient", "structural", BOOL, "Bool", "", ONCE)\n' > "$r/core/src/fields.def"
printf 'OZNI_FIELD("ingredient.heating", "direct", QUANTITY, "Time", "", ONCE)\n' > "$r/core/src/estimate_fields.def"
printf 'static const char *k = "axes";\n' > "$r/core/src/sema.c"
printf '# OWNER<TAB>NAME<TAB>WHY\ningredient\tstructural\tkept for people\ningredient.heating\tdirect\tplan 5 reads it\n' > "$r/scripts/unread-fields.txt"
commit "$r"
expect unread-clean "$r" 0 "unread-fields: 8 items, 0 failed" unread-fields
saw unread-excused-count "ok    unread fields not listed, 2 excused: 0 of 3"
printf 'OZNI_FIELD("ingredient", "refuse", QUANTITY, "Dimensionless", "", ONCE)\n' >> "$r/core/src/fields.def"; commit "$r"
expect unread-not-listed "$r" 1 "unread-fields: 10 items, 1 failed" unread-fields
r=$(new_repo); mkdir -p "$r/core/src" "$r/scripts"
printf 'OZNI_FIELD("ingredient", "axes", NAMES, "Names", "", ONCE)\n' > "$r/core/src/fields.def"
printf 'OZNI_FIELD("ingredient.heating", "direct", QUANTITY, "Time", "", ONCE)\n' > "$r/core/src/estimate_fields.def"
printf 'static const char *k = "axes", *d = "direct";\n' > "$r/core/src/sema.c"
printf 'ingredient.heating\tdirect\tplan 5 reads it\n' > "$r/scripts/unread-fields.txt"; commit "$r"
expect stale-unread-fields "$r" 1 "unread-fields: 5 items, 1 failed" unread-fields
r=$(new_repo); mkdir -p "$r/scripts"; : > "$r/scripts/unread-fields.txt"; commit "$r"
expect unread-empty-input "$r" 1 "unread-fields: 0 items, 3 failed" unread-fields
# A row read only through its identifier (OZNI_F_ and the owner and name) is read.
r=$(new_repo); mkdir -p "$r/core/src" "$r/scripts"
printf 'OZNI_FIELD("ingredient", "axes", NAMES, "Names", "", ONCE, ingredient_axes)\n' > "$r/core/src/fields.def"
printf 'OZNI_FIELD("ingredient.heating", "direct", QUANTITY, "Time", "", ONCE, ingredient_heating_direct)\n' \
  > "$r/core/src/estimate_fields.def"
printf 'static ozni_index axes(sema *s, ozni_index n) { return field_first(s, 0, n, OZNI_F_ingredient_axes); }\n' \
  > "$r/core/src/sema.c"
printf 'ingredient.heating\tdirect\tplan 5 reads it\n' > "$r/scripts/unread-fields.txt"; commit "$r"
expect unread-after-ids "$r" 0 "unread-fields: 5 items, 0 failed" unread-fields

# field-names: no literal field name as an argument of a field accessor or a comparison in the check, analysis,
# schedule or driver; lex.c and parse.c compare keywords, and the output layer writes JSON keys
field_repo() {
  local r
  r=$(new_repo); mkdir -p "$r/core/src" "$r/scripts"
  printf 'OZNI_FIELD("ingredient.props", "density", QUANTITY, "Mass/Volume", "", ONCE, ingredient_props_density)\n' \
    > "$r/core/src/fields.def"
  printf 'OZNI_FIELD("action", "uses", LINE, "Requirements", "", ONCE, action_uses)\n' >> "$r/core/src/fields.def"
  printf 'OZNI_FIELD("ingredient.estimates", "heating", HEATING, "Section", "ingredient.heating", ONCE, ingredient_estimates_heating)\n' \
    > "$r/core/src/estimate_fields.def"
  printf 'core/src/ledger.c\tcheck\ncore/src/lex.c\tcheck\ncore/src/parse.c\tcheck\ncore/src/estimate.c\tanalysis\n' \
    > "$r/scripts/layers.txt"
  printf 'core/src/record_out.c\toutput\ncore/src/fields.def\tcheck\n' >> "$r/scripts/layers.txt"
  printf 'static bool dense(sema *s, ozni_index n) { return field_on(s, 0, n, FIELD(ingredient_props_density)); }\n' \
    > "$r/core/src/ledger.c"
  printf '// str_is(name, "density") in a comment\nstatic const char *word = "density";\n' >> "$r/core/src/ledger.c"
  printf 'static bool kw(const char *t) { return t != nullptr; }\n' > "$r/core/src/lex.c"
  printf 'static bool decl(parser *p) { return at_kw(p, "uses"); }\n' > "$r/core/src/parse.c"
  printf 'static void late(sema *s) { emit(s, OZNI_D_EST_x, "heating"); }\n' > "$r/core/src/estimate.c"
  printf 'static void key(ozni_buf *b) { ozni_buf_puts(b, "\\"uses\\":"); }\n' > "$r/core/src/record_out.c"
  commit "$r"
  printf '%s\n' "$r"
}
r=$(field_repo)
expect field-literal-ok "$r" 0 "field-names: 5 items, 0 failed" field-names
r=$(field_repo); printf 'static bool d(ozni_str name) { return str_is(name, "density"); }\n' >> "$r/core/src/ledger.c"; commit "$r"
expect field-literal "$r" 1 "field-names: 5 items, 1 failed" field-names
saw field-literal-shown '      | core/src/ledger.c:4: str_is("density")'
r=$(field_repo); printf 'static ozni_index f(sema *s, ozni_index n) {\n  return field_first(s, 0, n,\n    "uses");\n}\n' \
  >> "$r/core/src/estimate.c"; commit "$r"
expect field-literal-accessor "$r" 1 "field-names: 5 items, 1 failed" field-names
saw field-literal-accessor-shown '      | core/src/estimate.c:4: field_first("uses")'
r=$(field_repo); printf 'static bool k(ozni_str t) { return str_is(t, "density"); }\n' >> "$r/core/src/lex.c"; commit "$r"
expect field-literal-lex-ok "$r" 0 "field-names: 5 items, 0 failed" field-names
r=$(field_repo); printf 'static bool u(parser *p, ozni_str t) { return str_is(t, "uses") || at_kw(p, "density"); }\n' \
  >> "$r/core/src/parse.c"; commit "$r"
expect field-literal-keyword-ok "$r" 0 "field-names: 5 items, 0 failed" field-names
r=$(field_repo); printf 'static void d(sema *s) { ozni_sema_diag(s, 0, 0, 0, 0, str_arg("heating"), 1); }\n' \
  >> "$r/core/src/estimate.c"; commit "$r"
expect field-literal-diag-arg-ok "$r" 0 "field-names: 5 items, 0 failed" field-names
r=$(field_repo); printf 'static bool o(ozni_str k) { return str_is(k, "uses"); }\n' >> "$r/core/src/record_out.c"; commit "$r"
expect field-literal-output-ok "$r" 0 "field-names: 5 items, 0 failed" field-names
r=$(field_repo); printf 'static bool w(ozni_str k) { return str_is(k, "dense") || str_eq(k, "the uses"); }\n' \
  >> "$r/core/src/ledger.c"; commit "$r"
expect field-literal-other-word-ok "$r" 0 "field-names: 5 items, 0 failed" field-names
r=$(new_repo); mkdir -p "$r/scripts"; : > "$r/scripts/layers.txt"; commit "$r"
expect field-names-empty-input "$r" 1 "field-names: 0 items, 2 failed" field-names

# writers: one function of the output layer writes a name as JSON, and only core/src/buf.c turns an integer into
# decimal digits
writers_repo() {
  local r
  r=$(new_repo); mkdir -p "$r/core/src" "$r/scripts"
  printf 'core/src/buf.c\tbase\ncore/src/units.c\tcheck\ncore/src/plan.c\tschedule\n' > "$r/scripts/layers.txt"
  printf 'core/src/ir_out.c\toutput\ncore/src/record_out.c\toutput\n' >> "$r/scripts/layers.txt"
  printf 'void ozni_buf_putu(ozni_buf *b, uint64_t v) { char out[20]; ozni_buf_put(b, out, ozni_u64_digits(out, v)); }\n' \
    > "$r/core/src/buf.c"
  printf 'static uint64_t whole(uint64_t v) { return v / 10; }\n' > "$r/core/src/units.c"
  printf 'static uint32_t count(uint32_t x) { x /= 10; return x %% 10; }\n' > "$r/core/src/plan.c"
  cat > "$r/core/src/ir_out.c" <<'EOF'
void ozni_out_json_name(sema *s, ozni_buf *b, ozni_index name) {
  if (name == 0) {
    ozni_buf_puts(b, "null");
    return;
  }
  ozni_str t = S(s, name);
  ozni_buf_json(b, t.p, t.len);
}

static void put_json_key(sema *s, ozni_buf *b, ozni_index name) {
  ozni_buf_puts(b, "{\"key\":");
  ozni_out_json_name(s, b, name);
  ozni_buf_puts(b, "}");
}
EOF
  cat > "$r/core/src/record_out.c" <<'EOF'
static void json_string(sema *s, ozni_buf *b, ozni_index name) {
  if (name == 0) {
    ozni_buf_puts(b, "\"\"");
    return;
  }
  ozni_str v = S(s, name);
  ozni_buf_json(b, v.p, v.len);
}
EOF
  commit "$r"
  printf '%s\n' "$r"
}
r=$(writers_repo)
expect writers-ok "$r" 0 "writers: 7 items, 0 failed" writers
# The range start's json_name of record_out.c: put_json_name's body with the local v for t.
r=$(writers_repo); cat >> "$r/core/src/record_out.c" <<'EOF'

static void json_name(sema *s, ozni_buf *b, ozni_index name) {
  if (name == 0) {
    ozni_buf_puts(b, "null");
    return;
  }
  ozni_str v = S(s, name);
  ozni_buf_json(b, v.p, v.len);
}
EOF
commit "$r"
expect writers-json-name-copy "$r" 1 "writers: 8 items, 1 failed" writers
saw writers-json-name-copy-shown '      | core/src/record_out.c:10: json_name has the body of ozni_out_json_name'
r=$(writers_repo); sed -i 's/\bozni_out_json_name(sema/put_json_name(sema/' "$r/core/src/ir_out.c"; commit "$r"
expect writers-json-name-missing "$r" 1 "writers: 7 items, 1 failed" writers
# The range start's unit_label of plan.c.
r=$(writers_repo); cat >> "$r/core/src/plan.c" <<'EOF'
static size_t label(char *buf, size_t len, uint32_t number) {
  char rev[12];
  size_t nd_len = 0;
  do {
    rev[nd_len++] = (char)('0' + number % 10);
    number /= 10;
  } while (number != 0);
  while (nd_len > 0) {
    buf[len++] = rev[--nd_len];
  }
  return len;
}
EOF
commit "$r"
expect writers-digits "$r" 1 "writers: 7 items, 1 failed" writers
saw writers-digits-shown '      | core/src/plan.c:6: the digits of number'
# The range start's form of serve.c: the division in the loop's head.
r=$(writers_repo); cat >> "$r/core/src/units.c" <<'EOF'
static size_t need(char *rev, uint32_t need) {
  size_t len = 0;
  for (uint32_t x = need; len == 0 || x != 0; x /= 10) {
    rev[len++] = (char)('0' + x % 10);
  }
  return len;
}
EOF
commit "$r"
expect writers-digits-for "$r" 1 "writers: 7 items, 1 failed" writers
saw writers-digits-for-shown '      | core/src/units.c:5: the digits of x'
r=$(writers_repo); cat >> "$r/core/src/buf.c" <<'EOF'
uint32_t ozni_u64_digits(char out[20], uint64_t v) {
  char rev[20];
  uint32_t n = 0;
  do {
    rev[n++] = (char)('0' + v % 10);
    v /= 10;
  } while (v != 0);
  for (uint32_t i = 0; i < n; i++) {
    out[i] = rev[n - 1 - i];
  }
  return n;
}
EOF
commit "$r"
expect writers-buf-ok "$r" 0 "writers: 7 items, 0 failed" writers
# The range start's fraction digits of units.c: no division of frac by 10.
r=$(writers_repo); cat >> "$r/core/src/units.c" <<'EOF'
static int fraction(char *digits, uint64_t frac, uint64_t scale) {
  int n = 0;
  for (uint64_t sc = scale / 10; sc > 0; sc /= 10) {
    digits[n++] = (char)('0' + (frac / sc) % 10);
  }
  return n;
}
EOF
commit "$r"
expect writers-fraction-ok "$r" 0 "writers: 7 items, 0 failed" writers
# A digit and a division of one name in two functions are no loop.
r=$(writers_repo); printf "static char last(uint32_t x) { return (char)('0' + x %% 10); }\n" >> "$r/core/src/units.c"
printf 'static uint32_t drop(uint32_t x) { x /= 10; return x; }\n' >> "$r/core/src/units.c"; commit "$r"
expect writers-two-functions-ok "$r" 0 "writers: 7 items, 0 failed" writers
# A brace in a character literal opens no block, so the two functions stay apart.
r=$(writers_repo); printf "static char last(uint32_t x) { return x ? (char)('0' + x %% 10) : '{'; }\n" >> "$r/core/src/units.c"
printf 'static uint32_t drop(uint32_t x) { x /= 10; return x; }\n' >> "$r/core/src/units.c"; commit "$r"
expect writers-brace-literal-ok "$r" 0 "writers: 7 items, 0 failed" writers
# The range start's put_json_str of plan_out.c with the escapes of jstr: a quote and a line break written in strings.
r=$(writers_repo); cat >> "$r/core/src/record_out.c" <<'EOF'

static void put_text(ozni_buf *b, ozni_str v) {
  ozni_buf_puts(b, "\"");
  for (size_t i = 0; i < v.len; i++) {
    ozni_buf_puts(b, v.p[i] == '"' ? "\\\"" : v.p[i] == '\n' ? "\\u000a" : "");
  }
  ozni_buf_puts(b, "\"");
}
EOF
commit "$r"
expect writers-escape-copy "$r" 1 "writers: 8 items, 1 failed" writers
saw writers-escape-copy-quote-shown '      | core/src/record_out.c:13: the escape "\\\"" written by hand'
saw writers-escape-copy-unicode-shown '      | core/src/record_out.c:13: the escape "\\u000a" written by hand'
# The escapes as character arrays: ozni_buf_json's two arrays and jstr's assignment.
r=$(writers_repo); cat >> "$r/core/src/units.c" <<'EOF'
static void put_escape(ozni_buf *b, unsigned char ch, char *hex) {
  char esc[2] = {'\\', (char)ch};
  ozni_buf_put(b, esc, 2);
  char more[6] = {'\\', 'u', '0', '0', '0', '0'};
  hex[0] = '\\';
}
EOF
commit "$r"
expect writers-escape-array "$r" 1 "writers: 7 items, 1 failed" writers
saw writers-escape-array-brace-shown "      | core/src/units.c:3: the escape '\\\\' written by hand"
saw writers-escape-array-hex-shown "      | core/src/units.c:5: the escape '\\\\' written by hand"
saw writers-escape-array-assign-shown "      | core/src/units.c:6: the escape '\\\\' written by hand"
# The lexer reads a backslash: a comparison and a case write no escape.
r=$(writers_repo); cat >> "$r/core/src/units.c" <<'EOF'
static bool escaped(char ch, char e) {
  switch (e) {
  case '\\':
    return ch == '\\' || e != '\\';
  }
  return false;
}
EOF
commit "$r"
expect writers-escape-read-ok "$r" 0 "writers: 7 items, 0 failed" writers
# The range start's ozni_buf_quoted and ozni_buf_json of buf.c.
r=$(writers_repo); cat >> "$r/core/src/buf.c" <<'EOF'
void ozni_buf_quoted(ozni_buf *b, const char *s, size_t n) {
  for (size_t i = 0; i < n; i++) {
    const char *rep = s[i] == '"' ? "\\\"" : s[i] == '\\' ? "\\\\" : s[i] == '\n' ? "\\n" : nullptr;
    ozni_buf_puts(b, rep != nullptr ? rep : "");
  }
}
void ozni_buf_json(ozni_buf *b, const char *s, size_t n) {
  static const char hex[] = "0123456789abcdef";
  for (size_t i = 0; i < n; i++) {
    unsigned char ch = (unsigned char)s[i];
    if (ch == '"' || ch == '\\') {
      char esc[2] = {'\\', (char)ch};
      ozni_buf_put(b, esc, 2);
    } else {
      char esc[6] = {'\\', 'u', '0', '0', hex[ch >> 4], hex[ch & 15]};
      ozni_buf_put(b, esc, 6);
    }
  }
}
EOF
commit "$r"
expect writers-buf-escape-ok "$r" 0 "writers: 7 items, 0 failed" writers
r=$(new_repo); mkdir -p "$r/scripts"; : > "$r/scripts/layers.txt"; commit "$r"
expect writers-empty-input "$r" 1 "writers: 0 items, 3 failed" writers

# size: no .c file of core/src or cli/src over 2,500 lines
# size_repo N: core/src/big.c of N lines, whose function grow has 4, and cli/src/main.c, whose main has 5
size_repo() {
  local r
  r=$(new_repo); mkdir -p "$r/core/src" "$r/cli/src"
  { printf 'int grow(int x) {\n  x += 1;\n  return x;\n}\n'; seq 5 "$1" | sed 's/^/int v/; s/$/;/'; } > "$r/core/src/big.c"
  printf 'int main(void) {\n  int a = 0;\n  a += 1;\n  return a;\n}\n' > "$r/cli/src/main.c"
  commit "$r"
  printf '%s\n' "$r"
}
r=$(size_repo 2500)
expect size-ok "$r" 0 "size: 2 items, 0 failed" size
saw size-ok-file 'info  the longest file: core/src/big.c, 2500 lines'
saw size-ok-function 'info  the longest function: main of cli/src/main.c, 5 lines'
# A brace in a character literal or a string opens no block.
r=$(size_repo 2500); sed -i "s/int a = 0;/int a = '{' + \"{\"[0];/" "$r/cli/src/main.c"; commit "$r"
expect size-brace-literal-ok "$r" 0 "size: 2 items, 0 failed" size
saw size-brace-literal-function 'info  the longest function: main of cli/src/main.c, 5 lines'
r=$(size_repo 2501)
expect size-over "$r" 1 "size: 2 items, 1 failed" size
saw size-over-shown '      | core/src/big.c: 2501 lines'
# A last line with no newline is a line.
r=$(size_repo 2500); printf 'int w;' >> "$r/core/src/big.c"; commit "$r"
expect size-over-no-newline "$r" 1 "size: 2 items, 1 failed" size
r=$(size_repo 10); seq 2501 | sed 's/^/int c/; s/$/;/' >> "$r/cli/src/main.c"; commit "$r"
expect size-over-cli "$r" 1 "size: 2 items, 1 failed" size
saw size-over-cli-shown '      | cli/src/main.c: 2506 lines'
# Only the .c files: a header and a file of another folder may be longer.
r=$(size_repo 10); mkdir -p "$r/tests"
seq 3000 | sed 's/^/int h/; s/$/;/' > "$r/core/src/big.h"; cp "$r/core/src/big.h" "$r/tests/long.c"; commit "$r"
expect size-other-files-ok "$r" 0 "size: 2 items, 0 failed" size
r=$(new_repo); echo x > "$r/README"; commit "$r"
expect size-empty-input "$r" 1 "size: 0 items, 1 failed" size

# bounds: no array of core/src bounded by a literal above 8; a row's constant, OZNI_U64_DIGITS and a literal of 8 pass
# bounds_repo: core/src/a.c with a row's array, a digits buffer, an array of 8, a commented array and a subscript, and
# core/src/a.h with a struct's member of 2
bounds_repo() {
  local r
  r=$(new_repo); mkdir -p "$r/core/src"
  cat > "$r/core/src/a.c" <<'EOF'
static int take(value params[OZNI_LV_actionParams], int n) {
  char num[OZNI_U64_DIGITS];
  ozni_index kinds[8], more[OZNI_LV_allergens + 1];
  // char note[64];
  const char *s = "x[64];";
  return params[16].n + kinds[n] + num[0] + s[0] + more[0];
}
EOF
  printf 'typedef struct pair {\n  int both[2];\n} pair;\n' > "$r/core/src/a.h"
  commit "$r"
  printf '%s\n' "$r"
}
r=$(bounds_repo)
expect bounds-ok "$r" 0 "bounds: 5 items, 0 failed" bounds
r=$(bounds_repo); sed -i 's/char num\[OZNI_U64_DIGITS\];/char num[16];/' "$r/core/src/a.c"; commit "$r"
expect bounds-literal "$r" 1 "bounds: 5 items, 1 failed" bounds
saw bounds-literal-shown '      | core/src/a.c:2: char num[16]'
r=$(bounds_repo); sed -i 's/int both\[2\];/int both[2];\n  ozni_rat gaps[64];/' "$r/core/src/a.h"; commit "$r"
expect bounds-header "$r" 1 "bounds: 6 items, 1 failed" bounds
saw bounds-header-shown '      | core/src/a.h:3: ozni_rat gaps[64]'
r=$(bounds_repo); printf 'uint32_t digits(char out[20], uint64_t v);\n' >> "$r/core/src/a.h"; commit "$r"
expect bounds-param "$r" 1 "bounds: 6 items, 1 failed" bounds
saw bounds-param-shown '      | core/src/a.h:4: char out[20]'
r=$(bounds_repo); sed -i 's/kinds\[8\], more/kinds[8], done[9], more/' "$r/core/src/a.c"; commit "$r"
expect bounds-second-declarator "$r" 1 "bounds: 6 items, 1 failed" bounds
saw bounds-second-declarator-shown '      | core/src/a.c:3: ozni_index done[9]'
r=$(bounds_repo); sed -i 's/kinds\[8\]/kinds[2 * 16]/' "$r/core/src/a.c"; commit "$r"
expect bounds-expression "$r" 1 "bounds: 5 items, 1 failed" bounds
r=$(bounds_repo); printf 'static ozni_index pairs[OZNI_LV_diners][2];\n' >> "$r/core/src/a.c"; commit "$r"
expect bounds-row-ok "$r" 0 "bounds: 6 items, 0 failed" bounds
r=$(bounds_repo); printf 'static char last[8];\n' >> "$r/core/src/a.c"; commit "$r"
expect bounds-eight-ok "$r" 0 "bounds: 6 items, 0 failed" bounds
r=$(bounds_repo); printf 'uint32_t digits(char out[OZNI_U64_DIGITS], uint64_t v);\n' >> "$r/core/src/a.h"; commit "$r"
expect bounds-digits-ok "$r" 0 "bounds: 6 items, 0 failed" bounds
# A declarator after a pointer's or after an initializer's is an array too.
r=$(bounds_repo); printf 'static void wave(ozni_rat *all) {\n  ozni_rat *serves = all, fresh[64];\n}\n' >> "$r/core/src/a.c"
commit "$r"
expect bounds-after-pointer "$r" 1 "bounds: 6 items, 1 failed" bounds
saw bounds-after-pointer-shown '      | core/src/a.c:9: ozni_rat fresh[64]'
r=$(bounds_repo); printf 'static int pair[2] = {1, 2}, more[16];\n' >> "$r/core/src/a.c"; commit "$r"
expect bounds-after-initializer "$r" 1 "bounds: 7 items, 1 failed" bounds
r=$(bounds_repo); mkdir -p "$r/cli/src"; printf 'static char dir[4096];\n' > "$r/cli/src/main.c"; commit "$r"
expect bounds-other-folder-ok "$r" 0 "bounds: 5 items, 0 failed" bounds
r=$(new_repo); echo x > "$r/README"; commit "$r"
expect bounds-empty-input "$r" 1 "bounds: 0 items, 1 failed" bounds

# speed: the fake build-plain.sh copies the commit's ozen.sh as its command, so a tag and HEAD each sleep as written
# speed_repo HEAD_BODY [TAG_BODY]: a tag v0.1.0 whose command runs TAG_BODY (sleep 0.05 s), then HEAD, whose
# command runs HEAD_BODY. The third command checks the generated recipe, the one argument that is an absolute path.
speed_repo() {
  local r
  r=$(new_repo); mkdir -p "$r/samples/T1" "$r/tests/golden/menus"
  echo 'x' > "$r/samples/T1/package.ozen"; echo 'x' > "$r/tests/golden/menus/output-contains.ozen"
  fake "$r" scripts/build-plain.sh 'mkdir -p "$2" && git show "$1:ozen.sh" > "$2/ozen" && chmod +x "$2/ozen"'
  printf '#!/bin/sh\n# v0.1.0\n%s\n' "${2:-sleep 0.05}" > "$r/ozen.sh"; commit "$r"
  git -C "$r" tag v0.1.0
  printf '#!/bin/sh\n%s\n' "$1" > "$r/ozen.sh"; commit "$r"
  printf '%s\n' "$r"
}
# One run in five is as fast as the tag, the other four slow: the best of 5 passes, a sum or a mean would not.
n=$(mktemp -p "$work")
r=$(speed_repo "k=\$(cat $n); k=\$((\${k:-0} + 1)); echo \$k > $n; if [ \$((k % 5)) -eq 0 ]; then sleep 0.05; else sleep 0.3; fi")
expect speed-ok "$r" 0 "speed: 3 items, 0 failed" speed
r=$(speed_repo 'if [ "$1" = build ]; then sleep 0.2; else sleep 0.05; fi')
expect speed-slower "$r" 1 "speed: 3 items, 1 failed" speed
r=$(speed_repo 'sleep 0.05; [ "$1" = build ]')
expect speed-status "$r" 1 "speed: 3 items, 2 failed" speed
# The third command: HEAD two times slower on the recipe of 80 chains alone fails.
r=$(speed_repo 'case "$2" in /*) sleep 0.1 ;; *) sleep 0.05 ;; esac')
expect speed-chains "$r" 1 "speed: 3 items, 1 failed" speed
cases=$((cases + 1))
if ! grep -q '^FAIL  check of the recipe of 80 chains: HEAD ' <<< "$got"; then
  echo "FAIL speed-chains-label: no failed line of the recipe in '$(tr '\n' ';' <<< "$got" | cut -c1-400)'" >&2
  failed=$((failed + 1))
fi
# The recipe must check without an error on both builds, not only with the same exit status.
both_fail='sleep 0.05; case "$2" in /*) exit 1 ;; esac'
r=$(speed_repo "$both_fail" "$both_fail")
expect speed-chains-exit "$r" 1 "speed: 3 items, 1 failed" speed
# The generated recipe has 80 chains of a peeled and sliced onion, outside the repository.
chains='sleep 0.05; case "$2" in /*) [ "$(grep -c "^  let s[0-9]* = onion[0-9]* |> peel |> cut(slice, 3 mm)$" "$2")" -eq 80 ] && [ ! -e "$(basename "$2")" ] ;; esac'
r=$(speed_repo "$chains" "$chains")
expect speed-chains-recipe "$r" 0 "speed: 3 items, 0 failed" speed
# No v* tag before HEAD: one at HEAD and another name before it.
r=$(speed_repo 'exit 0'); git -C "$r" tag -d v0.1.0 >/dev/null; git -C "$r" tag baseline HEAD~1; git -C "$r" tag v0.2.0
expect speed-no-tag "$r" 1 "speed: 1 items, 1 failed" speed

echo "test-rules-core: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
