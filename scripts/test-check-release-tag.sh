#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-release-tag.sh"
v=$(cat "$here/../VERSION")

cases=0
failed=0

expect() {
  local name=$1 want=$2 status
  shift 2
  cases=$((cases + 1))
  set +e
  "$checker" "$@" > /dev/null 2>&1
  status=$?
  set -e
  if [ "$status" -ne "$want" ]; then
    echo "FAIL $name: status $status, want $want" >&2
    failed=$((failed + 1))
  fi
}

expect version-tag 0 "v$v"
expect other-version 1 "v$v.1"
expect empty-input 1 ""

echo "release-tag: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
