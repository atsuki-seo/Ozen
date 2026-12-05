#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/golden-entries.sh"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

cases=0
failed=0

expect() {
  local name=$1 want_status=$2 want=$3 got got_status
  shift 3
  cases=$((cases + 1))
  set +e
  got=$(cd "$work" && "$checker" "$@" 2>/dev/null)
  got_status=$?
  set -e
  if [ "$got_status" -ne "$want_status" ] || [ "$got" != "$want" ]; then
    echo "FAIL $name: got '$(tr '\n' ';' <<< "$got")' (status $got_status), want '$(tr '\n' ';' <<< "$want")' (status $want_status)" >&2
    failed=$((failed + 1))
  fi
}

cd "$work"
mkdir -p t/one t/two/in t/sub s/curry empty
printf 'check\n' > t/one/args
printf 'one\n' > t/one/expected.out
printf 'recipe a {}\n' > t/one/main.ozen
printf 'check\n--entry b\n' > t/two/args
printf 'two\n' > t/two/expected.out
printf 'recipe b {}\n' > t/two/in/b.ozen
printf 'recipe c {}\n' > t/three.ozen
printf 'recipe d {}\n' > t/sub/four.ozen
printf 'cases: []\n' > s/curry/expect.yaml
printf 'recipe e {}\n' > s/curry/main.ozen
cd - > /dev/null

expect entries 0 "$(printf 't/one\nt/sub/four.ozen\nt/three.ozen\nt/two')" t
expect sample-folders 0 "s/curry" s
expect two-folders 0 "$(printf 's/curry\nt/one\nt/sub/four.ozen\nt/three.ozen\nt/two')" t s
expect empty-input 1 "" empty
expect missing-folder 1 "" missing

echo "test-golden-entries: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
