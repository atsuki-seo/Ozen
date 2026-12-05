#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-schedule-age.sh"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

cases=0
failed=0

mkdir -p "$work/bin"
cat > "$work/bin/gh" <<'SH'
#!/bin/sh
[ "$*" = "${FAKE_WANT_ARGS:-$*}" ] || exit 9
[ -z "${FAKE_DAYS:-}" ] || date -u -d "$FAKE_DAYS days ago" +%Y-%m-%dT%H:%M:%SZ
exit "${FAKE_STATUS:-0}"
SH
chmod +x "$work/bin/gh"

expect() {
  local name=$1 want_re=$2 got got_status
  shift 2
  cases=$((cases + 1))
  set +e
  got=$(env PATH="$work/bin:$PATH" "$@" "$checker" 2>/dev/null)
  got_status=$?
  set -e
  if ! grep -qE -- "$want_re" <<< "$got" || [ "$got_status" -ne 0 ] || [ "$(grep -c . <<< "$got")" -ne 1 ]; then
    echo "FAIL $name: got '$got' (status $got_status), want /$want_re/ (status 0)" >&2
    failed=$((failed + 1))
  fi
}

expect recent '^schedule: last success 3 days ago$' FAKE_DAYS=3
expect fourteen-days '^schedule: last success 14 days ago$' FAKE_DAYS=14
expect old '^::warning::.*15 days' FAKE_DAYS=15
expect gh-fails '^::warning::.*gh' FAKE_STATUS=1
expect scheduled-runs-only '^schedule: last success 3 days ago$' FAKE_DAYS=3 \
  FAKE_WANT_ARGS="run list --workflow ci.yml --event schedule --status success -L 1 --json createdAt -q .[].createdAt"
expect empty-input '^::warning::.*no successful scheduled run'

echo "test-check-schedule-age: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
