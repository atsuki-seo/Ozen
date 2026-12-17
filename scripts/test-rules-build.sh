#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
# Each subcommand of rules_build.py in a fixture repository: a clean input passes, one planted violation fails.
# The tools it calls are small fakes, so nothing here builds or needs a browser, swift or java.

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0
n=0
repo=""

new() {
  n=$((n + 1))
  repo=$work/r$n
  mkdir -p "$repo/bin" "$repo/build/core-gcc-release" "$repo/scripts"
  git init -q "$repo"
  put build/core-gcc-release/ozen <<'SH'
#!/bin/sh
d='{"definitions":[{"name":"a"}]}'
t='{"types":{"kitchen":[{"name":"tools"}]}}'
case "$1 $2" in
  "debug definitions") printf '%s\n' "${FAKE_DEFS-$d}" ;;
  "check --format") printf '%s\n' "${FAKE_TYPES-$t}" ;;
  "debug std-check") printf '%s\n' "${FAKE_STD-result ok errors=0 warnings=0 infos=0}"; exit "${FAKE_STD_EXIT-0}" ;;
esac
SH
}

put() {
  mkdir -p "$(dirname "$repo/$1")"
  cat > "$repo/$1"
  chmod +x "$repo/$1"
}

touchf() {
  mkdir -p "$(dirname "$repo/$1")"
  printf '%s\n' "${2-x}" > "$repo/$1"
}

commit_all() {
  git -C "$repo" add -A
  git -C "$repo" -c user.email=t@example.invalid -c user.name=t commit -qm fixture
}

# expect NAME STATUS LAST SUBCOMMAND [VAR=VALUE...]: run in $repo with its bin first on PATH.
expect() {
  local name=$1 want_status=$2 want_last=$3 sub=$4 got st
  shift 4
  cases=$((cases + 1))
  git -C "$repo" add -A
  set +e
  got=$(cd "$repo" && env PATH="$repo/bin:$PATH" "$@" python3 -B "$here/rules_build.py" "$sub" 2>&1)
  st=$?
  set -e
  if [ "$st" -ne "$want_status" ] || [ "$(tail -n 1 <<< "$got")" != "$want_last" ]; then
    echo "FAIL $name: status $st, got '$(tr '\n' ';' <<< "$got")'" >&2
    failed=$((failed + 1))
  fi
}

# --- definitions, std-check, std-preheat, std-sources
new
expect definitions-pass 0 "definitions: 2 items, 0 failed" definitions
expect definitions-empty-input 1 "definitions: 1 items, 1 failed" definitions FAKE_DEFS='{"definitions":[]}'
expect types-pass 0 "types: 1 items, 0 failed" types
expect types-empty-input 1 "types: 0 items, 1 failed" types FAKE_TYPES='{"types":{"kitchen":[]}}'

new
expect std-check-pass 0 "std-check: 3 items, 0 failed" std-check
expect std-check-warning 1 "std-check: 3 items, 2 failed" std-check FAKE_STD='warning STD001 x
result ok errors=0 warnings=1 infos=0' FAKE_STD_EXIT=1
expect std-check-empty-input 1 "std-check: 3 items, 1 failed" std-check FAKE_STD=

new
put scripts/check-std-preheat.py <<'PY'
import os
print(os.environ.get("FAKE_PRE", "oven kinds: 2, with preheatTime: 2"))
if os.environ.get("FAKE_PRE_MISSING"):
    print("no preheatTime: oven")
PY
expect std-preheat-pass 0 "std-preheat: 5 items, 0 failed" std-preheat
expect std-preheat-missing 1 "std-preheat: 5 items, 1 failed" std-preheat FAKE_PRE="oven kinds: 2, with preheatTime: 1" FAKE_PRE_MISSING=1
expect std-preheat-empty-input 1 "std-preheat: 1 items, 1 failed" std-preheat FAKE_PRE=

new
put tools/stdcheck/sources.py <<'PY'
import os
print(os.environ.get("FAKE_SRC", "sources: 3 primary, 0 guide, 0 calculation, 0 provisional, 0 missing fields, 0 quote mismatches, 0 provisional without search, 0 pdf in repo"))
PY
expect std-sources-pass 0 "std-sources: 4 items, 0 failed" std-sources
expect std-sources-provisional-only 0 "std-sources: 4 items, 0 failed" std-sources \
  FAKE_SRC="sources: 0 primary, 0 guide, 0 calculation, 2 provisional, 0 missing fields, 0 quote mismatches, 0 provisional without search, 0 pdf in repo"
expect std-sources-guide-only 0 "std-sources: 4 items, 0 failed" std-sources \
  FAKE_SRC="sources: 0 primary, 2 guide, 0 calculation, 0 provisional, 0 missing fields, 0 quote mismatches, 0 provisional without search, 0 pdf in repo"
expect std-sources-calculation-only 0 "std-sources: 4 items, 0 failed" std-sources \
  FAKE_SRC="sources: 0 primary, 0 guide, 2 calculation, 0 provisional, 0 missing fields, 0 quote mismatches, 0 provisional without search, 0 pdf in repo"
expect std-sources-none 1 "std-sources: 4 items, 2 failed" std-sources \
  FAKE_SRC="sources: 0 primary, 0 guide, 0 calculation, 0 provisional, 0 missing fields, 0 quote mismatches, 0 provisional without search, 0 pdf in repo"
expect std-sources-missing-field 1 "std-sources: 4 items, 2 failed" std-sources \
  FAKE_SRC="sources: 3 primary, 0 guide, 0 calculation, 0 provisional, 1 missing fields, 0 quote mismatches, 0 provisional without search, 0 pdf in repo"

# --- sched-check, est-oracle
new
put scripts/collect-schedules.sh <<'SH'
#!/bin/sh
rm -rf "$3"
mkdir -p "$3"
[ -n "$FAKE_NONE" ] || echo ok > "$3/a.json"
[ -z "$FAKE_BAD" ] || echo bad > "$3/b.json"
SH
put tools/schedcheck/schedcheck.py <<'PY'
import sys
if any("bad" in open(f).read() for f in sys.argv[1:]):
    print("violation: overlap")
    sys.exit(1)
print("schedcheck: %d schedules, 0 violations" % (len(sys.argv) - 1))
PY
expect sched-check-pass 0 "sched-check: 2 items, 0 failed" sched-check
expect sched-check-violation 1 "sched-check: 2 items, 1 failed" sched-check FAKE_BAD=1
expect sched-check-empty-input 1 "sched-check: 0 items, 1 failed" sched-check FAKE_NONE=1

new
put scripts/es-oracle.py <<'PY'
import os
print("oracle: %s cases, 0 differ" % os.environ.get("FAKE_N", "60"))
PY
expect est-oracle-pass 0 "est-oracle: 61 items, 0 failed" est-oracle
expect est-oracle-fewer 1 "est-oracle: 60 items, 1 failed" est-oracle FAKE_N=59

# --- api
new
put bin/nm <<'SH'
#!/bin/sh
[ -z "$FAKE_NONE" ] || exit 1
echo "0000 T recipe_build"
echo "0000 T recipe_default_config"
echo "0000 T recipe_free_string"
echo "0000 T ozni_internal"
echo "         U malloc"
[ -z "$FAKE_EXTRA" ] || echo "0000 T $FAKE_EXTRA"
SH
expect api-exports-pass 0 "api-exports: 1 items, 0 failed" api-exports
expect api-exports-extra 1 "api-exports: 1 items, 1 failed" api-exports FAKE_EXTRA=helper
expect api-exports-empty-input 1 "api-exports: 1 items, 1 failed" api-exports FAKE_NONE=1 FAKE_EXTRA=

new
for cc in gcc clang; do
  put "bin/$cc" <<'SH'
#!/bin/sh
[ -z "$FAKE_BAD_STD" ] || case " $* " in *" -std=$FAKE_BAD_STD "*) exit 1 ;; esac
SH
done
expect api-header-pass 0 "api-header: 4 items, 0 failed" api-header
expect api-header-gcc-c2x 1 "api-header: 4 items, 1 failed" api-header FAKE_BAD_STD=c2x
expect api-header-clang-c23 1 "api-header: 4 items, 1 failed" api-header FAKE_BAD_STD=c23

new
cp "$here/golden-entries.sh" "$repo/scripts/golden-entries.sh"
touchf tests/golden/e1/expected.out
touchf samples/s/expect.yaml '  - name: one'
put scripts/check-format-same.py <<'PY'
import os
print("formats: %s inputs, 0 differ" % os.environ.get("FAKE_N", "2"))
PY
expect api-formats-pass 0 "api-formats: 3 items, 0 failed" api-formats
expect api-formats-fewer 1 "api-formats: 2 items, 1 failed" api-formats FAKE_N=1
expect api-formats-empty-input 1 "api-formats: 1 items, 2 failed" api-formats FAKE_N=0

new
put scripts/check-ir-invariant.py <<'PY'
import os
print("ir-invariant: %s results, 0 problems" % os.environ.get("FAKE_N", "300"))
PY
expect api-ir-invariant-pass 0 "api-ir-invariant: 301 items, 0 failed" api-ir-invariant
expect api-ir-invariant-fewer 1 "api-ir-invariant: 300 items, 1 failed" api-ir-invariant FAKE_N=299

new
put scripts/run-golden.sh <<'SH'
#!/bin/sh
exit 1
SH
put tools/jsoncheck/validate.py <<'PY'
import os
print("sarif: %s files, 0 invalid" % os.environ.get("FAKE_N", "2"))
PY
expect api-sarif-pass 0 "api-sarif: 2 items, 0 failed" api-sarif
expect api-sarif-empty-input 1 "api-sarif: 0 items, 1 failed" api-sarif FAKE_N=0

new
put scripts/run-golden.sh <<'SH'
#!/bin/sh
exit 0
SH
put tools/jsoncheck/validate.py <<'PY'
import os
print("json: %s files, 0 invalid" % os.environ.get("FAKE_N", "2"))
PY
put scripts/check-ir-invariant.py <<'PY'
print("schema: 2 results, 0 invalid")
PY
put scripts/check-record-origins.py <<'PY'
import os
print("record-origins: %s outputs, 0 problems, 0 enumeration values unseen" % os.environ.get("FAKE_R", "20"))
PY
expect api-schema-pass 0 "api-schema: 25 items, 0 failed" api-schema
expect api-schema-few-records 1 "api-schema: 24 items, 1 failed" api-schema FAKE_R=19
expect api-schema-empty-input 1 "api-schema: 23 items, 1 failed" api-schema FAKE_N=0

new
mkdir -p "$repo/tests/golden/a" "$repo/samples/s"
touchf tests/golden/a/x.out
touchf tests/golden/a/y.out
touchf samples/s/expect.yaml
put scripts/check-estimates-layer.py <<'PY'
import os, sys
a = sys.argv[1:]
if "--make-variants" in a:
    d = a[a.index("--make-variants") + 1]
    for v in ("empty", "scaled", "broken", "no-properties", "typo-key", "no-names"):
        os.makedirs(os.path.join(d, v))
    sys.exit(0)
target = a[-1]
n = sum(1 for _, _, fs in os.walk(target) for f in fs if f.endswith(".out")) if target == "tests/golden" else 1
if any(x.startswith("scaled=") for x in a) and os.environ.get("FAKE_SCALED_N"):
    n = int(os.environ["FAKE_SCALED_N"])
if any(x.startswith("no-names=") for x in a) and os.environ.get("FAKE_NO_NAMES_N"):
    n = int(os.environ["FAKE_NO_NAMES_N"])
blank = "--blank-input" in a
if target == "tests/golden" and "--variant" not in a and not blank:
    print("schedule codes: " + os.environ.get("FAKE_CODES", "MAC001, SCH003, SCH005, SCH006, SCH007, SCH008, SCH009, SCH010, SCH011"))
print("layer: %d inputs, 0 differ%s" % (n, ", 0 skipped" if blank else ""))
PY
put scripts/build-plain.sh <<'SH'
#!/bin/sh
for a; do dst=$a; done
mkdir -p "$dst"
kind=new
[ "$1" != --estimates ] || kind=$(basename "$2")
{
  echo '#!/bin/sh'
  if [ "$kind" = broken ] && [ -z "$FAKE_BROKEN_CLEAN" ]; then
    echo 'echo "warning EST008 x"; echo "result ok errors=0 warnings=1 infos=0"'
  elif [ "$kind" = typo-key ] && [ -z "$FAKE_TYPO_CLEAN" ]; then
    echo 'echo "warning EST003 x"; echo "result ok errors=0 warnings=1 infos=0"'
  elif [ "$kind" = no-properties ] || [ "$kind" = no-names ]; then
    echo "[ \"\$1\" != check ] || [ \"\$FAKE_KEEPS_RATE\" != $kind ] || echo \"warning EST015 liquidBoilsAway x\""
    echo 'echo "result ok errors=0 warnings=0 infos=0"'
  else
    echo '[ "$1" != check ] || [ -n "$FAKE_NO_EST015" ] || echo "warning EST015 liquidBoilsAway x"'
    echo 'echo "result ok errors=0 warnings=0 infos=0"'
  fi
} > "$dst/ozen"
chmod +x "$dst/ozen"
[ -z "$FAKE_BUILD_FAILS" ] || exit 1
SH
expect api-estimates-layer-pass 0 "api-estimates-layer: 38 items, 0 failed" api-estimates-layer
expect api-estimates-layer-broken-clean 1 "api-estimates-layer: 38 items, 2 failed" api-estimates-layer FAKE_BROKEN_CLEAN=1
expect api-estimates-layer-typo-clean 1 "api-estimates-layer: 38 items, 2 failed" api-estimates-layer FAKE_TYPO_CLEAN=1
expect api-estimates-layer-variant-differs 1 "api-estimates-layer: 37 items, 1 failed" api-estimates-layer FAKE_SCALED_N=1
expect api-estimates-layer-no-names-differs 1 "api-estimates-layer: 37 items, 1 failed" api-estimates-layer FAKE_NO_NAMES_N=1
expect api-estimates-layer-no-properties-keeps-rate 1 "api-estimates-layer: 38 items, 1 failed" api-estimates-layer FAKE_KEEPS_RATE=no-properties
expect api-estimates-layer-no-names-keeps-rate 1 "api-estimates-layer: 38 items, 1 failed" api-estimates-layer FAKE_KEEPS_RATE=no-names
expect api-estimates-layer-no-est015 1 "api-estimates-layer: 37 items, 1 failed" api-estimates-layer FAKE_NO_EST015=1
expect api-estimates-layer-build-fails 1 "api-estimates-layer: 1 items, 1 failed" api-estimates-layer FAKE_BUILD_FAILS=1

new
mkdir -p "$repo/tests/golden"
expect api-estimates-layer-empty-input 1 "api-estimates-layer: 1 items, 1 failed" api-estimates-layer

# --- platforms
new
put bin/nm <<'SH'
#!/bin/sh
echo "0000 T recipe_build"
echo "0000 T recipe_default_config"
echo "0000 T recipe_free_string"
echo "0000 T _init"
[ -z "$FAKE_EXTRA" ] || echo "0000 T $FAKE_EXTRA"
SH
expect plat-linux-pass 0 "plat-linux: 1 items, 0 failed" plat-linux
expect plat-linux-extra 1 "plat-linux: 1 items, 1 failed" plat-linux FAKE_EXTRA=helper

new
cp "$here/golden-entries.sh" "$repo/scripts/golden-entries.sh"
touchf tests/golden/e1/expected.out
put scripts/run-golden.sh <<'SH'
#!/bin/sh
echo "golden: ${FAKE_GOLDEN-1} passed, 0 failed, 0 timed out"
SH
put scripts/digest.sh <<'SH'
#!/bin/sh
case "$1" in node*) echo "${FAKE_WASM-d1}" ;; *) echo d1 ;; esac
SH
expect plat-wasm-pass 0 "plat-wasm: 4 items, 0 failed" plat-wasm
expect plat-wasm-digest-differs 1 "plat-wasm: 4 items, 1 failed" plat-wasm FAKE_WASM=d2
expect plat-wasm-count-differs 1 "plat-wasm: 5 items, 1 failed" plat-wasm FAKE_GOLDEN=2

new
put bin/unzip <<'SH'
#!/bin/sh
echo "ios-arm64/"
echo "ios-arm64-simulator/"
[ -n "$FAKE_TWO" ] || echo "macos-arm64_x86_64/"
SH
mkdir -p "$repo/art/digest-linux" "$repo/art/digest-ios" "$repo/art/swift-macos" "$repo/art/xcframework"
echo d1 > "$repo/art/digest-linux/digest.txt"
echo d1 > "$repo/art/digest-ios/digest.txt"
echo "swift: 3 inputs, 0 mismatches" > "$repo/art/swift-macos/result.txt"
expect plat-ios-pass 0 "plat-ios: 4 items, 0 failed" plat-ios OZEN_ARTIFACTS="$repo/art"
expect plat-ios-unset 1 "plat-ios: 1 items, 1 failed" plat-ios OZEN_ARTIFACTS=
expect plat-ios-two-slices 1 "plat-ios: 4 items, 1 failed" plat-ios OZEN_ARTIFACTS="$repo/art" FAKE_TWO=1
echo d2 > "$repo/art/digest-ios/digest.txt"
expect plat-ios-digest-differs 1 "plat-ios: 4 items, 1 failed" plat-ios OZEN_ARTIFACTS="$repo/art"
rm "$repo/art/digest-ios/digest.txt"
expect plat-ios-digest-missing 1 "plat-ios: 4 items, 1 failed" plat-ios OZEN_ARTIFACTS="$repo/art"

new
mkdir -p "$repo/art/digest-linux" "$repo/art/digest-android"
for abi in arm64-v8a armeabi-v7a x86 x86_64; do
  mkdir -p "$repo/art/android-libs/$abi"
  : > "$repo/art/android-libs/$abi/libozen.so"
done
echo d1 > "$repo/art/digest-linux/digest.txt"
echo d1 > "$repo/art/digest-android/digest.txt"
expect plat-android-pass 0 "plat-android: 3 items, 0 failed" plat-android OZEN_ARTIFACTS="$repo/art"
expect plat-android-unset 1 "plat-android: 1 items, 1 failed" plat-android OZEN_ARTIFACTS=
rm -r "$repo/art/android-libs/x86"
expect plat-android-abi-missing 1 "plat-android: 3 items, 1 failed" plat-android OZEN_ARTIFACTS="$repo/art"
echo d2 > "$repo/art/digest-android/digest.txt"
expect plat-android-digest-differs 1 "plat-android: 3 items, 2 failed" plat-android OZEN_ARTIFACTS="$repo/art"

# --- renderers
new
touchf renderers/lib/a.mjs "export const a = 1;"
expect rend-browser-safe-pass 0 "rend-browser-safe: 1 items, 0 failed" rend-browser-safe
touchf renderers/lib/b.mjs "import fs from 'node:fs';"
expect rend-browser-safe-node-import 1 "rend-browser-safe: 2 items, 1 failed" rend-browser-safe
new
touchf renderers/lib/c.mjs "const t = process.argv;"
expect rend-browser-safe-process 1 "rend-browser-safe: 1 items, 1 failed" rend-browser-safe
new
expect rend-browser-safe-empty-input 1 "rend-browser-safe: 0 items, 1 failed" rend-browser-safe

new
touchf renderers/vendor/fluent-bundle/LICENSE
touchf renderers/vendor/fluent-bundle/index.js
touchf renderers/vendor/fluent-bundle/package.json
expect rend-vendor-pass 0 "rend-vendor: 3 items, 0 failed" rend-vendor
new
touchf renderers/vendor/fluent-bundle/index.js
touchf renderers/vendor/fluent-bundle/package.json
expect rend-vendor-no-license 1 "rend-vendor: 2 items, 1 failed" rend-vendor
new
expect rend-vendor-empty-input 1 "rend-vendor: 0 items, 1 failed" rend-vendor

new
put scripts/run-golden.sh <<'SH'
#!/bin/sh
exit 1
SH
put tests/samples/check.py <<'PY'
PY
put bin/node <<'SH'
#!/bin/sh
echo "render-phrases: ${FAKE_N-4} samples × 2 languages, 0 fallbacks, 0 fluent errors, 0 unresolved, 0 identifiers"
SH
put tools/htmlcheck/htmlcheck.py <<'PY'
print("html: 8 files, 0 not well-formed; gantt: 2 charts, 0 overlaps, 0 out of bounds; form: 3 inputs, 0 without label, 0 quantity without unit")
PY
put tools/htmlcheck/selfcontained.py <<'PY'
import os, sys
if os.environ.get("FAKE_EXT"):
    print("external: x.html: https://example.com")
    sys.exit(1)
print("selfcontained: 8 files, 0 external references")
PY
expect rend-outputs-pass 0 "rend-outputs: 20 items, 0 failed" rend-outputs
expect rend-outputs-external 1 "rend-outputs: 12 items, 1 failed" rend-outputs FAKE_EXT=1
expect rend-outputs-empty-input 1 "rend-outputs: 16 items, 1 failed" rend-outputs FAKE_N=0

new
put renderers/test/a.test.mjs <<'JS'
import test from 'node:test';
test('one', () => {});
test('two', () => {});
const cases = [
  'a',
  'b',
  'c',
];
for (const c of cases) {
  test(c, () => {});
}
JS
put bin/node <<'SH'
#!/bin/sh
printf '# tests %s\n# pass 5\n# fail %s\n# skipped 0\n# todo 0\n' "${FAKE_TESTS-5}" "${FAKE_FAIL-0}"
SH
expect rend-tests-pass 0 "rend-tests: 12 items, 0 failed" rend-tests
expect rend-tests-count-differs 1 "rend-tests: 11 items, 1 failed" rend-tests FAKE_TESTS=4
expect rend-tests-failing 1 "rend-tests: 7 items, 1 failed" rend-tests FAKE_FAIL=1
put renderers/test/b.test.mjs <<'JS'
for (const c of load()) {
  test(c, () => {});
}
JS
expect rend-tests-loop-unknown 1 "rend-tests: 13 items, 1 failed" rend-tests FAKE_TESTS=5
new
put bin/node <<'SH'
#!/bin/sh
printf '# tests 0\n# fail 0\n# skipped 0\n# todo 0\n'
SH
expect rend-tests-empty-input 1 "rend-tests: 0 items, 3 failed" rend-tests

# --- vocabulary
vocab_fixture() {
  new
  touchf spec/vocab/a.yaml
  touchf tools/__init__.py ""
  put tools/test_a.py <<'PY'
import unittest

class T(unittest.TestCase):
    def test_a(self):
        pass
PY
  put tools/vocabcheck/vocabcheck.py <<'PY'
import os
print(os.environ.get("FAKE_CHECK", "check: 0 errors, 0 warnings, 0 infos"))
PY
  echo "ran ${1:-1} skipped 0" > "$repo/scripts/vocab-frozen.txt"
}
vocab_fixture
expect vocab-check-pass 0 "vocab-check: 11 items, 0 failed" vocab-check
expect vocab-check-errors 1 "vocab-check: 11 items, 1 failed" vocab-check FAKE_CHECK="check: 2 errors, 0 warnings, 0 infos"
vocab_fixture 2
expect vocab-check-ran-less 1 "vocab-check: 12 items, 1 failed" vocab-check
vocab_fixture 0
expect vocab-check-ran-zero 1 "vocab-check: 9 items, 1 failed" vocab-check
vocab_fixture
touchf spec/vocab/paper.pdf
expect vocab-check-pdf 1 "vocab-check: 13 items, 1 failed" vocab-check
vocab_fixture
rm "$repo/spec/vocab/a.yaml"
expect vocab-check-empty-input 1 "vocab-check: 9 items, 1 failed" vocab-check

stubs=$work/stubs
mkdir -p "$stubs"
: > "$stubs/openpyxl.py"
vocab_fixture
commit_all
expect vocab-check-fast-unstaged 0 "vocab-check-fast: 3 items, 0 failed" vocab-check-fast
echo changed >> "$repo/spec/vocab/a.yaml"
git -C "$repo" add -A
expect vocab-check-fast-staged 0 "vocab-check-fast: 6 items, 0 failed" vocab-check-fast PYTHONPATH="$stubs"
echo "ran 2 skipped 0" > "$repo/scripts/vocab-frozen.txt"
expect vocab-check-fast-staged-ran-less 1 "vocab-check-fast: 7 items, 1 failed" vocab-check-fast PYTHONPATH="$stubs"
vocab_fixture
commit_all
expect vocab-check-fast-errors 1 "vocab-check-fast: 3 items, 1 failed" vocab-check-fast FAKE_CHECK="check: 1 errors, 0 warnings, 0 infos"

new
touchf spec/vocab/a.yaml
touchf tools/vocabcheck/x.py
git -C "$repo" add -A
{ echo "ran 1 skipped 0"; git -C "$repo" ls-files -s -- spec/vocab tools/vocabcheck; } > "$repo/scripts/vocab-frozen.txt"
expect vocab-frozen-pass 0 "vocab-frozen: 4 items, 0 failed" vocab-frozen
echo changed > "$repo/spec/vocab/a.yaml"
expect vocab-frozen-changed 1 "vocab-frozen: 4 items, 1 failed" vocab-frozen
git -C "$repo" rm -q -f spec/vocab/a.yaml tools/vocabcheck/x.py
expect empty-input 1 "vocab-frozen: 0 items, 2 failed" vocab-frozen

# --- the runner of the subcommands
cases=$((cases + 1))
if (cd "$repo" && python3 -B "$here/rules_build.py" no-such >/dev/null 2>&1); then
  echo "FAIL unknown-subcommand: exit 0" >&2
  failed=$((failed + 1))
fi

echo "test-rules-build: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
