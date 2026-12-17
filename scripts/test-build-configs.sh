#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
top=$(cd "$here/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0

check() {
  local name=$1 cond=$2
  cases=$((cases + 1))
  if ! eval "$cond"; then
    echo "FAIL $name: $cond" >&2
    failed=$((failed + 1))
  fi
}

declare -A cc_of=() std_of=()
configs=()
while IFS=$'\t' read -r name cc std; do
  case "$name" in ''|'#'*) continue ;; esac
  configs+=("$name"); cc_of[$name]=$cc; std_of[$name]=$std
done < "$top/scripts/core-configs.txt"

fixture() {
  local r=$1
  mkdir -p "$r/scripts"
  cp "$top/scripts/core-configs.txt" "$r/scripts/"
  mkdir -p "$r/core/src" "$r/core/tests/unit/stdcheck" "$r/core/tests/oom" "$r/cli/src" "$r/stdlib/a" "$r/estimates" "$r/reference"
  cp "$top/core/CMakeLists.txt" "$top/core/ozen.map" "$r/core/"
  cp "$top/core/src/stdembed.h" "$r/core/src/"
  printf '#include "stdembed.h"\nint recipe_build(void);\nint recipe_build(void) { return (int)ozni_std_file_count + (int)ozni_estimates_file_count; }\n' \
    > "$r/core/src/a.c"
  printf 'int recipe_build(void);\nint main(void) { return recipe_build() == 3 ? 0 : 1; }\n' > "$r/core/tests/unit/main.c"
  printf 'OZN_TEST(one)\n' > "$r/core/tests/unit/tests.def"
  printf 'int recipe_build(void);\nint main(void) { return recipe_build() == 3 ? 0 : 1; }\n' > "$r/core/tests/oom/oom_test.c"
  printf 'int recipe_build(void);\nint main(void) { return recipe_build() == 3 ? 0 : 1; }\n' > "$r/core/tests/unit/stdcheck/stdcheck_test.c"
  printf '#include "agents_template.h"\nint recipe_build(void);\nint main(void) { return agents_template[0] == 0x23 && recipe_build() == 3 ? 0 : 1; }\n' \
    > "$r/cli/src/main.c"
  printf 'int ozni_sarif(void);\nint ozni_sarif(void) { return 0; }\n' > "$r/cli/src/sarif.c"
  printf 'a\n' > "$r/stdlib/a/one.ozen"; printf 'b\n' > "$r/stdlib/two.ozen"; printf 'c\n' > "$r/estimates/three.ozen"
  printf '# Agents\n' > "$r/reference/agents-template.md"
  printf '9.9.9\n' > "$r/VERSION"
}

r=$work/all
fixture "$r"
all_ok=1
for c in "${configs[@]}"; do
  "$here/build-configs.sh" "$r" "$c" > "$work/$c.out" 2>&1 || { all_ok=0; sed 's/^/  /' "$work/$c.out" >&2; }
done
check configs-exit '[ ${#configs[@]} -ge 1 ] && [ "$all_ok" -eq 1 ]'
outputs_ok=1 runs_ok=1 flags_ok=1
for c in "${configs[@]}"; do
  for f in libozen.a libozen.so ozen ozen_unit ozen_oom_test ozen_stdcheck_test compile_commands.json; do
    [ -s "$r/build/$c/$f" ] || { outputs_ok=0; echo "  missing: build/$c/$f" >&2; }
  done
  { "$r/build/$c/ozen" && "$r/build/$c/ozen_unit"; } || { runs_ok=0; echo "  does not run: build/$c" >&2; }
  db=$r/build/$c/compile_commands.json
  case "$c" in
    *-release) grep -q -- "-O3 -DNDEBUG" "$db" && ! grep -q -- "-fsanitize" "$db" ;;
    *-debug-san) grep -q -- "-fsanitize=address,undefined" "$db" && grep -q -- " -g " "$db" ;;
    *) false ;;
  esac || { flags_ok=0; echo "  wrong build flags: $c" >&2; }
  { grep -q "\"${cc_of[$c]} " "$db" && grep -q -- "-std=${std_of[$c]} " "$db"; } ||
    { flags_ok=0; echo "  not ${cc_of[$c]} -std=${std_of[$c]}: $c" >&2; }
done
check configs-outputs '[ "$outputs_ok" -eq 1 ]'
check configs-runs '[ "$runs_ok" -eq 1 ]'
check configs-flags '[ "$flags_ok" -eq 1 ]'
c=${configs[0]:-none}
check configs-embedded 'grep -q "ozni_estimates_file_count = 1;" "$r/build/$c/gen/estimates_embedded.c" &&
  grep -q "\"a/one.ozen\"" "$r/build/$c/gen/std_embedded.c"'
check configs-shared-exports '[ "$(nm -D --defined-only "$r/build/$c/libozen.so" | awk "NF == 3 { print \$3 }" | grep -v "^_" | tr "\n" " ")" = "recipe_build " ]'

# A configuration is built when the list names it, with the list's compiler and standard, and only then.
r=$work/listed
fixture "$r"
printf 'core-x-release\tclang\tc2x\n' > "$r/scripts/core-configs.txt"
"$here/build-configs.sh" "$r" core-x-release > "$work/listed.out" 2>&1
status=$?
check listed-config '[ "$status" -eq 0 ] && grep -q "\"clang .*-std=c2x .*-O3 -DNDEBUG" "$r/build/core-x-release/compile_commands.json"'
"$here/build-configs.sh" "$r" "${configs[0]:-none}" > "$work/unlisted.out" 2>&1
status=$?
check unlisted-config '[ "$status" -eq 2 ] && grep -q "unknown config ${configs[0]:-none}" "$work/unlisted.out"'

# build-core.sh builds the listed configurations, here with a fake cmake, and says how many the list names.
r=$work/core
mkdir -p "$r/scripts" "$work/bin"
cp "$here/build-core.sh" "$r/scripts/"
printf 'core-a-release\tgcc\tc2x\ncore-b-debug-san\tclang\tc23\n' > "$r/scripts/core-configs.txt"
printf '#!/bin/sh\necho "$*" >> "%s/cmake.log"\n' "$work" > "$work/bin/cmake"
chmod +x "$work/bin/cmake"
got=$(PATH="$work/bin:$PATH" "$r/scripts/build-core.sh" 2>&1)
status=$?
check build-core-listed '[ "$status" -eq 0 ] && [ "$(tail -n 1 <<< "$got")" = "core-build: 2 configs of 2 listed, 0 failed" ] &&
  grep -q "core-a-release -DCMAKE_C_COMPILER=gcc -DCMAKE_BUILD_TYPE=Release -DOZN_SANITIZE=OFF" "$work/cmake.log" &&
  grep -q "core-b-debug-san -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Debug -DOZN_SANITIZE=ON" "$work/cmake.log"'
got=$(PATH="$work/bin:$PATH" "$r/scripts/build-core.sh" --only core-b-debug-san 2>&1)
status=$?
check build-core-only '[ "$status" -eq 0 ] && [ "$(tail -n 1 <<< "$got")" = "core-build: 1 configs of 2 listed, 0 failed" ]'
got=$(PATH="$work/bin:$PATH" "$r/scripts/build-core.sh" --only core-gcc-release 2>&1)
status=$?
check build-core-unlisted '[ "$status" -ne 0 ] && grep -qx "unknown config core-gcc-release" <<< "$got" &&
  [ "$(tail -n 1 <<< "$got")" = "core-build: 1 configs of 2 listed, 1 failed" ]'
printf '# none\n' > "$r/scripts/core-configs.txt"
got=$(PATH="$work/bin:$PATH" "$r/scripts/build-core.sh" 2>&1)
status=$?
check build-core-empty-list '[ "$status" -ne 0 ] && [ "$(tail -n 1 <<< "$got")" = "core-build: 0 configs of 0 listed, 0 failed" ]'

# G-CORE-BUILD's first row passes only when every listed configuration was built: not three of four, not four of five.
pattern=$(awk -F'\t' '$1 == "G-CORE-BUILD" { print $6; exit }' "$top/ci/goals.tsv")
matches() { python3 -c 'import re, sys; sys.exit(0 if re.fullmatch(sys.argv[1], sys.argv[2]) else 1)' "$pattern" "$1"; }
check build-pattern-all-listed 'matches "core-build: 4 configs of 4 listed, 0 failed" &&
  matches "core-build: 5 configs of 5 listed, 0 failed" &&
  ! matches "core-build: 3 configs of 4 listed, 0 failed" && ! matches "core-build: 4 configs of 5 listed, 0 failed"'

r=$work/bad
fixture "$r"
"$here/build-configs.sh" "$r" core-tcc-release > "$work/bad.out" 2>&1
status=$?
check bad-config '[ "$status" -eq 2 ] && grep -q "unknown config core-tcc-release" "$work/bad.out"'

r=$work/empty
fixture "$r"
rm -f "$r"/core/src/*.c
"$here/build-configs.sh" "$r" core-gcc-release > "$work/empty.out" 2>&1
status=$?
check empty-input '[ "$status" -ne 0 ] && grep -q "no sources" "$work/empty.out" && [ ! -e "$r/build/core-gcc-release/ozen" ]'

echo "test-build-configs: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
