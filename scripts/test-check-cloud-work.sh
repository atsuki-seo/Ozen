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

git init -q "$work/repo"
git -C "$work/repo" -c user.name=t -c user.email=t@example.invalid commit -q --allow-empty -m base
mkdir -p "$work/repo/docs"
printf '%s\n%s\n' "$header" "$good" > "$work/repo/docs/cloud-work.tsv"
printf 'https://discord.com/api/webhooks/%s/%s\n' 1 not-a-real-token > "$work/repo/leak.txt"
git -C "$work/repo" add docs/cloud-work.tsv leak.txt
cases=$((cases + 1))
out=$("$checker" --root "$work/repo" docs/cloud-work.tsv 2>&1)
st=$?
if [ "$st" -eq 0 ] || ! grep -q 'tracked webhook URL' <<< "$out"; then
  echo "FAIL planted-webhook: status $st, out '$out'" >&2
  failed=$((failed + 1))
fi

echo "test-check-cloud-work: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
