#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
lock="$here/cloud-lock.sh"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0

git init -q --bare "$work/remote.git"
git init -q -b main "$work/repo"
git -C "$work/repo" -c user.name=t -c user.email=t@example.invalid commit -q --allow-empty -m base
git -C "$work/repo" remote add origin "$work/remote.git"
git -C "$work/repo" push -q origin main

expect() {
  local name=$1 want_status=$2 want_re=$3
  shift 3
  local out st
  cases=$((cases + 1))
  out=$(cd "$work/repo" && OZEN_LOCK_REMOTE=origin "$@" 2>&1)
  st=$?
  if [ "$st" -ne "$want_status" ] || ! grep -qE -- "$want_re" <<< "$out"; then
    echo "FAIL $name: status $st (want $want_status), want /$want_re/ in '$out'" >&2
    failed=$((failed + 1))
  fi
}

expect empty-input 2 'usage:' "$lock"
expect status-free 0 '^lock: free$' "$lock" status
expect acquire-a 0 '^lock: acquired a$' "$lock" acquire a
expect acquire-b-blocked 1 '^lock: held by a$' "$lock" acquire b
expect acquire-a-again 0 '^lock: held by a$' "$lock" acquire a
expect release-a 0 '^lock: released a$' "$lock" release a
expect acquire-b 0 '^lock: acquired b$' "$lock" acquire b

# Two starts at once: only one acquire succeeds.
"$lock" release b >/dev/null 2>&1 || true
# release from repo
(cd "$work/repo" && OZEN_LOCK_REMOTE=origin "$lock" release b) >/dev/null
set +e
(cd "$work/repo" && OZEN_LOCK_REMOTE=origin "$lock" acquire one) > "$work/one.out" 2>&1 &
pid1=$!
(cd "$work/repo" && OZEN_LOCK_REMOTE=origin "$lock" acquire two) > "$work/two.out" 2>&1 &
pid2=$!
wait $pid1; s1=$?
wait $pid2; s2=$?
set -e
cases=$((cases + 1))
ok=0
if [ "$s1" -eq 0 ] && [ "$s2" -ne 0 ]; then ok=1; fi
if [ "$s2" -eq 0 ] && [ "$s1" -ne 0 ]; then ok=1; fi
if [ "$ok" -ne 1 ]; then
  echo "FAIL two-acquires: status $s1/$s2 out '$(cat "$work/one.out")' / '$(cat "$work/two.out")'" >&2
  failed=$((failed + 1))
fi

echo "test-cloud-lock: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
