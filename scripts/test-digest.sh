#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0

printf '#!/bin/sh\necho "$* in $(basename "$PWD")"\n' > "$work/a"
printf '#!/bin/sh\necho "$* in $(basename "$PWD")"\nexit 1\n' > "$work/b"
printf '#!/bin/sh\necho "$* in $(basename "$PWD")"\necho extra\n' > "$work/c"
chmod +x "$work/a" "$work/b" "$work/c"
mkdir -p "$work/g/x/proj" "$work/s/one"
printf 'x\n' > "$work/g/x/one.ozen"
printf '// args: debug ast\n' > "$work/g/x/two.ozen"
printf 'm\n' > "$work/g/x/proj/main.ozen"
: > "$work/g/x/proj/expected.out"
printf 'r\n' > "$work/s/one/main.ozen"

d() { "$here/digest.sh" "$@"; }
check() {
  cases=$((cases + 1))
  if ! eval "$2"; then
    echo "FAIL $1" >&2
    failed=$((failed + 1))
  fi
}

base=$(d "$work/a" "$work/g" "$work/s")
check stable '[ "$base" = "$(d "$work/a" "$work/g" "$work/s")" ]'
check hex '[[ $base =~ ^[0-9a-f]{64}$ ]]'
check exit-code-counts '[ "$base" != "$(d "$work/b" "$work/g" "$work/s")" ]'
check output-counts '[ "$base" != "$(d "$work/c" "$work/g" "$work/s")" ]'
check second-dir-counts '[ "$base" != "$(d "$work/a" "$work/g")" ]'
check jobs-same '[ "$base" = "$(d "$work/a" "$work/g" "$work/s" --jobs 3)" ]'
"$here/run-golden.sh" "$work/a" "$work/g" --keep "$work/kept" >/dev/null 2>&1 || true
check reuse-all '[ "$(d "$work/a" "$work/g")" = "$(d "$work/b" "$work/g" --reuse "$work/kept")" ]'
check reuse-runs-the-rest '[ "$base" != "$(d "$work/b" "$work/g" "$work/s" --reuse "$work/kept")" ]'
check reuse-with-jobs '[ "$base" = "$(d "$work/a" "$work/g" "$work/s" --reuse "$work/kept" --jobs 3)" ]'
printf '#!/bin/sh\nsleep 3\n' > "$work/slow"
chmod +x "$work/slow"
OZP_RUN_TIMEOUT=1 "$here/run-golden.sh" "$work/slow" "$work/g" --keep "$work/kept-slow" >/dev/null 2>&1 || true
check reuse-timeout '[ "$(OZP_RUN_TIMEOUT=1 d "$work/slow" "$work/g")" = "$(d "$work/a" "$work/g" --reuse "$work/kept-slow")" ]'
printf 'y\n' > "$work/g/x/proj/extra.ozen"
check project-files-not-entries '[ "$base" = "$(d "$work/a" "$work/g" "$work/s")" ]'
mkdir -p "$work/t/curry"
printf 'm\n' > "$work/t/curry/main.ozen"
printf 'k\n' > "$work/t/curry/kitchen.ozen"
: > "$work/t/curry/expect.yaml"
printf 'check --kitchen home\n' > "$work/t/curry/args"
check sample-folder-one-entry '[ "$("$here/golden-entries.sh" "$work/t")" = "$work/t/curry" ]'
check sample-args-used '[ "$(d "$work/a" "$work/t")" = "$(printf "%s\ncheck --kitchen home in curry\nexit 0\n" "$work/t/curry" | sha256sum | cut -d" " -f1)" ]'
mkdir -p "$work/m" "$work/n/proj"
printf '// args: check --estimates on\n// args: check --estimates off\nx\n' > "$work/m/three.ozen"
check every-args-line '[ "$(d "$work/a" "$work/m")" = "$(printf "%s\ncheck --estimates on three.ozen in m\nexit 0\ncheck --estimates off three.ozen in m\nexit 0\n" "$work/m/three.ozen" | sha256sum | cut -d" " -f1)" ]'
printf 'm\n' > "$work/n/proj/main.ozen"
: > "$work/n/proj/expected.out"
printf 'check --estimates on\ncheck --estimates off\n' > "$work/n/proj/args"
check every-args-file-line '[ "$(d "$work/a" "$work/n")" = "$(printf "%s\ncheck --estimates on in proj\nexit 0\ncheck --estimates off in proj\nexit 0\n" "$work/n/proj" | sha256sum | cut -d" " -f1)" ]'
"$here/run-golden.sh" "$work/a" "$work/m" --keep "$work/kept-m" >/dev/null 2>&1 || true
check reuse-every-args-line '[ "$(d "$work/a" "$work/m")" = "$(d "$work/b" "$work/m" --reuse "$work/kept-m")" ]'
mkdir -p "$work/empty"
check empty-input '[ "$(d "$work/a" "$work/empty" 2>/dev/null; echo "status $?")" = "status 1" ]'
check empty-input-second-dir '[ "$(d "$work/a" "$work/g" "$work/empty" 2>/dev/null; echo "status $?")" = "status 1" ]'

echo "test-digest: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
