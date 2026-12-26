#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-cloud-work.sh"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0

header=$'ts\tfacts\tunit\tskipped\tci_run\tbuild_id\tnotify'
good=$'2026-12-26T07:20:00Z\tmain green\tdefine-loop\tlanguage\t1\t-\tunset'

expect() {
  local name=$1 want_status=$2 want_re=$3 file=$4 out st
  cases=$((cases + 1))
  out=$("$checker" --root "$work" "$file" 2>&1)
  st=$?
  if [ "$st" -ne "$want_status" ] || ! grep -qE -- "$want_re" <<< "$(tail -n 1 <<< "$out")"; then
    echo "FAIL $name: status $st (want $want_status), last line '$(tail -n 1 <<< "$out")', want /$want_re/" >&2
    failed=$((failed + 1))
  fi
}

printf '%s\n%s\n' "$header" "$good" > "$work/good.tsv"
expect good 0 '^cloud-work: 1 rows, 0 failed$' good.tsv

: > "$work/empty.tsv"
expect empty-input 1 '^cloud-work: 0 rows, [1-9][0-9]* failed$' empty.tsv

printf '%s\n' "$header" > "$work/header-only.tsv"
expect header-only 1 '^cloud-work: 0 rows, [1-9][0-9]* failed$' header-only.tsv

printf '%s\n%s\n' $'ts\tfacts\tunit' "$good" > "$work/bad-header.tsv"
expect planted-header 1 '^cloud-work: 1 rows, [1-9][0-9]* failed$' bad-header.tsv

printf '%s\n%s\n' "$header" $'2026-12-26T07:20:00Z\tmain green\t\tlanguage\t1\t-\tunset' > "$work/missing.tsv"
expect planted-missing-unit 1 '^cloud-work: 1 rows, [1-9][0-9]* failed$' missing.tsv

expect missing-file 1 '^cloud-work: 0 rows, [1-9][0-9]* failed$' no-such.tsv

echo "test-check-cloud-work: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
