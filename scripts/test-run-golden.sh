#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0

cat > "$work/fake" <<'SH'
#!/bin/sh
[ "$2" = "--format" ] && { echo "{\"args\": \"$*\"}"; exit 0; }
echo "args: $*"
echo "cwd: $(basename "$PWD")"
[ "$2" = "--entry" ] && echo "version 9.8.7"
[ "$1" = "slow" ] && sleep 3
[ "$1" = "fail" ] && exit 1
exit 0
SH
chmod +x "$work/fake"
g="$work/golden"
mkdir -p "$g/syntax" "$g/modules/project/sub"
printf 'x\n' > "$g/syntax/plain.ozen"
printf 'args: check plain.ozen\ncwd: syntax\nexit 0\n' > "$g/syntax/plain.out"
printf '// args: fail --flag\n' > "$g/syntax/args.ozen"
printf 'args: fail --flag args.ozen\ncwd: syntax\nexit 1\n' > "$g/syntax/args.out"
printf 'module\n' > "$g/modules/project/main.ozen"
printf 'module\n' > "$g/modules/project/sub/inner.ozen"
printf 'check --entry main\n' > "$g/modules/project/args"
printf 'args: check --entry main\ncwd: project\nversion {{STD_VERSION}}\nexit 0\n' > "$g/modules/project/expected.out"

expect() {
  local name=$1 want=$2 want_status=$3 got status
  shift 3
  cases=$((cases + 1))
  set +e
  got=$("$here/run-golden.sh" "$work/fake" "$g" --std-version 9.8.7 "$@" 2>/dev/null | tail -n 1)
  status=$?
  set -e
  if [ "$got" != "$want" ] || [ "$status" -ne "$want_status" ]; then
    echo "FAIL $name: got '$got' (status $status)" >&2
    failed=$((failed + 1))
  fi
}

expect all-pass "golden: 3 passed, 0 failed, 0 timed out" 0
expect jobs-all-pass "golden: 3 passed, 0 failed, 0 timed out" 0 --jobs 3
expect jobs-only "golden: 1 passed, 0 failed, 0 timed out" 0 --jobs 2 --only syntax/args
expect only-folder "golden: 1 passed, 0 failed, 0 timed out" 0 --only modules/project
expect only-file "golden: 1 passed, 0 failed, 0 timed out" 0 --only syntax/args
cases=$((cases + 1))
got=$("$here/run-golden.sh" "$work/fake" "$g" --std-version 1.0.0 --only modules/project 2>/dev/null | tail -n 1) || true
[ "$got" = "golden: 0 passed, 1 failed, 0 timed out" ] || { echo "FAIL version-replaced: got '$got'" >&2; failed=$((failed + 1)); }
printf 'args: wrong\nexit 0\n' > "$g/syntax/plain.out"
expect mismatch "golden: 2 passed, 1 failed, 0 timed out" 1
expect jobs-mismatch "golden: 2 passed, 1 failed, 0 timed out" 1 --jobs 3
cases=$((cases + 1))
fails=$("$here/run-golden.sh" "$work/fake" "$g" --std-version 9.8.7 --jobs 3 2>&1 >/dev/null | grep -c '^FAIL ') || true
[ "$fails" = 1 ] || { echo "FAIL jobs-report: got $fails FAIL lines" >&2; failed=$((failed + 1)); }
printf '// args: slow\n' > "$g/syntax/plain.ozen"
cases=$((cases + 1))
got=$(OZP_RUN_TIMEOUT=1 "$here/run-golden.sh" "$work/fake" "$g" --std-version 9.8.7 2>/dev/null | tail -n 1) || true
[ "$got" = "golden: 2 passed, 0 failed, 1 timed out" ] || { echo "FAIL timeout: got '$got'" >&2; failed=$((failed + 1)); }
cases=$((cases + 1))
got=$(OZP_RUN_TIMEOUT=1 "$here/run-golden.sh" "$work/fake" "$g" --std-version 9.8.7 --jobs 3 2>/dev/null | tail -n 1) || true
[ "$got" = "golden: 2 passed, 0 failed, 1 timed out" ] || { echo "FAIL jobs-timeout: got '$got'" >&2; failed=$((failed + 1)); }
rm -rf "$g"/*
expect empty-input "golden: 0 passed, 0 failed, 0 timed out" 1
mkdir -p "$g/runs/pack"
printf '// args: check --estimates on\n// args: fail --estimates off\nx\n' > "$g/runs/two.ozen"
printf 'args: check --estimates on two.ozen\ncwd: runs\nexit 0\nargs: fail --estimates off two.ozen\ncwd: runs\nexit 1\n' \
  > "$g/runs/two.out"
printf 'check --estimates off\n\ncheck\n' > "$g/runs/pack/args"
printf 'args: check --estimates off\ncwd: pack\nexit 0\nargs: check\ncwd: pack\nexit 0\n' > "$g/runs/pack/expected.out"
expect runs "golden: 2 passed, 0 failed, 0 timed out" 0
printf 'args: check --estimates on two.ozen\ncwd: runs\nexit 0\n' > "$g/runs/two.out"
expect runs-all-compared "golden: 1 passed, 1 failed, 0 timed out" 1
cases=$((cases + 1))
"$here/run-golden.sh" "$work/fake" "$g" --std-version 9.8.7 --json "$work/json" --only runs/two > /dev/null 2>&1 || true
grep -qF -- '--estimates on two.ozen' "$work/json/runs-two.result.json" 2>/dev/null \
  || { echo "FAIL json-flags: the JSON run lacks --estimates" >&2; failed=$((failed + 1)); }

es="$work/es"
mkdir -p "$es/est"
printf '// args: estimates\n' > "$es/est/line.ozen"
printf 'args: estimates line.ozen\ncwd: est\nstd {{STD_VERSION}} estimates version={{ESTIMATES_VERSION}}\nexit 0\n' > "$es/est/line.out"
cat > "$work/fake-es" <<'SH'
#!/bin/sh
echo "args: $*"
echo "cwd: $(basename "$PWD")"
echo "std 9.8.7 estimates version=$FAKE_ES"
exit 0
SH
chmod +x "$work/fake-es"
# expect_es NAME WANT FAKE-ES [ARG...]
expect_es() {
  local name=$1 want=$2 got
  cases=$((cases + 1))
  got=$(FAKE_ES=$3 "$here/run-golden.sh" "$work/fake-es" "$es" --std-version 9.8.7 "${@:4}" 2>/dev/null | tail -n 1) || true
  [ "$got" = "$want" ] || { echo "FAIL $name: got '$got'" >&2; failed=$((failed + 1)); }
}
pkg_es=$(sed -n 's/^ *version: *"\(.*\)".*/\1/p' "$here/../estimates/package.ozen")
expect_es estimates-version "golden: 1 passed, 0 failed, 0 timed out" 5.4.3 --estimates-version 5.4.3
expect_es estimates-version-wrong "golden: 0 passed, 1 failed, 0 timed out" 5.4.3 --estimates-version 5.4.4
expect_es estimates-version-not-std "golden: 0 passed, 1 failed, 0 timed out" 9.8.7 --estimates-version 5.4.3
[ -n "$pkg_es" ] || { echo "FAIL estimates-version-package: no version in estimates/package.ozen" >&2; failed=$((failed + 1)); }
expect_es estimates-version-package "golden: 1 passed, 0 failed, 0 timed out" "${pkg_es:-none}"
printf 'args: estimates line.ozen\ncwd: est\nstd {{STD_VERSION}} estimates version=0.0.1\nexit 0\n' > "$es/est/line.out"
expect_es estimates-version-literal "golden: 0 passed, 1 failed, 0 timed out" 5.4.3 --estimates-version 5.4.3

raw="$work/raw"
mkdir -p "$raw/syntax"
printf 'x\n' > "$raw/syntax/bytes.ozen"
printf 'args: check bytes.ozen\ncwd: syntax\nbyte \xff\nexit 0\n' > "$raw/syntax/bytes.out"
cat > "$work/fake-raw" <<'SH'
#!/bin/sh
echo "args: $*"
echo "cwd: $(basename "$PWD")"
printf 'byte \377\n'
exit 0
SH
chmod +x "$work/fake-raw"
cases=$((cases + 1))
got=$("$here/run-golden.sh" "$work/fake-raw" "$raw" --std-version 9.8.7 2>/dev/null | tail -n 1) || true
[ "$got" = "golden: 1 passed, 0 failed, 0 timed out" ] || { echo "FAIL invalid-utf8-expected: got '$got'" >&2; failed=$((failed + 1)); }

echo "test-run-golden: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
