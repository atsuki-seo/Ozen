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

fixture() {
  local r=$1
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

r=$work/four
fixture "$r"
all_ok=1
for c in core-gcc-debug-san core-clang-debug-san core-gcc-release core-clang-release; do
  "$here/build-configs.sh" "$r" "$c" > "$work/$c.out" 2>&1 || { all_ok=0; sed 's/^/  /' "$work/$c.out" >&2; }
done
check four-configs-exit '[ "$all_ok" -eq 1 ]'
outputs_ok=1
for c in core-gcc-debug-san core-clang-debug-san core-gcc-release core-clang-release; do
  for f in libozen.a libozen.so ozen ozen_unit ozen_oom_test ozen_stdcheck_test compile_commands.json; do
    [ -s "$r/build/$c/$f" ] || { outputs_ok=0; echo "  missing: build/$c/$f" >&2; }
  done
done
check four-configs-outputs '[ "$outputs_ok" -eq 1 ]'
check four-configs-runs '"$r/build/core-gcc-release/ozen" && "$r/build/core-clang-debug-san/ozen_unit"'
check four-configs-release-flags 'grep -q -- "-O3 -DNDEBUG" "$r/build/core-gcc-release/compile_commands.json" &&
  ! grep -q -- "-fsanitize" "$r/build/core-clang-release/compile_commands.json"'
check four-configs-san-flags 'grep -q -- "-fsanitize=address,undefined" "$r/build/core-gcc-debug-san/compile_commands.json" &&
  grep -q -- " -g " "$r/build/core-clang-debug-san/compile_commands.json"'
check four-configs-compilers 'grep -q "\"clang " "$r/build/core-clang-release/compile_commands.json" &&
  ! grep -q "\"clang " "$r/build/core-gcc-release/compile_commands.json"'
check four-configs-embedded 'grep -q "ozni_estimates_file_count = 1;" "$r/build/core-gcc-release/gen/estimates_embedded.c" &&
  grep -q "\"a/one.ozen\"" "$r/build/core-gcc-release/gen/std_embedded.c"'
check four-configs-shared-exports '[ "$(nm -D --defined-only "$r/build/core-gcc-release/libozen.so" | awk "NF == 3 { print \$3 }" | grep -v "^_" | tr "\n" " ")" = "recipe_build " ]'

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
