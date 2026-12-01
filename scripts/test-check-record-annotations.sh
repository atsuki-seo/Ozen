#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-record-annotations.sh"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

cat > "$work/ozen" <<'STUB'
#!/usr/bin/env bash
file=${!#}
if grep -q 'unknown-mark' "$file"; then
  echo 'error NAM022 unknownAnnotation x.ozen:1:1-1:2 args=["fancy"]: unknown annotation'
fi
if ! grep -q 'no-result' "$file"; then
  echo 'result ok errors=0 warnings=0 infos=0'
fi
STUB
chmod +x "$work/ozen"

cases=0
failed=0

expect() {
  local name=$1 content=$2 want=$3 want_status=$4 got status
  cases=$((cases + 1))
  printf '%s\n' "$content" > "$work/$name.ozen"
  set +e
  got=$(bash "$checker" "$work/ozen" "$work/$name.ozen" 2>/dev/null | tail -n 1)
  status=$?
  set -e
  if [ "$got" != "$want" ] || [ "$status" -ne "$want_status" ]; then
    echo "FAIL $name: got '$got' (status $status), want '$want' (status $want_status)" >&2
    failed=$((failed + 1))
  fi
}

expect clean 'recipe broth {}' 'record-annotations: 1 files, 1 checked, 0 with NAM022' 0
expect unknown 'recipe broth {} // unknown-mark' 'record-annotations: 1 files, 1 checked, 1 with NAM022' 1
expect silent 'recipe broth {} // no-result' 'record-annotations: 1 files, 0 checked, 0 with NAM022' 1

echo "check-record-annotations: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
