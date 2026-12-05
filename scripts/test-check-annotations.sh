#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-annotations.sh"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

cat > "$work/ozen" <<'STUB'
#!/usr/bin/env bash
file=${!#}
if [ "$1" != check ] || [ $# -ne 2 ]; then
  echo "unexpected arguments: $*" >&2
  exit 2
fi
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

judge() {
  local name=$1 got=$2 status=$3 want=$4 want_status=$5
  cases=$((cases + 1))
  if [ "$got" != "$want" ] || [ "$status" -ne "$want_status" ]; then
    echo "FAIL $name: got '$got' (status $status), want '$want' (status $want_status)" >&2
    failed=$((failed + 1))
  fi
}

expect() {
  local name=$1 content=$2 want=$3 want_status=$4 got status
  printf '%s\n' "$content" > "$work/$name.ozen"
  set +e
  got=$(bash "$checker" "$work/ozen" "$work/$name.ozen" 2>/dev/null | tail -n 1)
  status=$?
  set -e
  judge "$name" "$got" "$status" "$want" "$want_status"
}

tree() {
  local name=$1 want=$2 want_status=$3 got status
  set +e
  got=$(cd "$work/$name" && git add -A && bash "$checker" "$work/ozen" 2>/dev/null | tail -n 1)
  status=$?
  set -e
  judge "$name" "$got" "$status" "$want" "$want_status"
}

repo() {
  mkdir -p "$work/$1"
  git -C "$work/$1" init -q
}

expect clean 'recipe broth {}' 'annotations: 1 files, 1 checked, 0 with NAM022' 0
expect unknown 'recipe broth {} // unknown-mark' 'annotations: 1 files, 1 checked, 1 with NAM022' 1
expect silent 'recipe broth {} // no-result' 'annotations: 1 files, 0 checked, 0 with NAM022' 1

repo tracked
echo 'recipe broth {}' > "$work/tracked/a.ozen"
echo 'recipe soup {}' > "$work/tracked/b.ozen"
tree tracked 'annotations: 2 files, 2 checked, 0 with NAM022' 0

repo test-of-the-item
echo 'recipe broth {}' > "$work/test-of-the-item/a.ozen"
echo 'recipe soup {} // unknown-mark' > "$work/test-of-the-item/typo.ozen"
echo 'error NAM022 unknownAnnotation typo.ozen:1:1-1:2 args=["fancy"]: unknown annotation' > "$work/test-of-the-item/typo.out"
tree test-of-the-item 'annotations: 1 files, 1 checked, 0 with NAM022' 0

repo unknown-in-a-file
echo 'recipe broth {}' > "$work/unknown-in-a-file/a.ozen"
echo 'recipe soup {} // unknown-mark' > "$work/unknown-in-a-file/b.ozen"
echo 'result ok errors=0 warnings=0 infos=0' > "$work/unknown-in-a-file/b.out"
tree unknown-in-a-file 'annotations: 2 files, 2 checked, 1 with NAM022' 1

repo other-code-expected
echo 'recipe soup {} // unknown-mark' > "$work/other-code-expected/b.ozen"
echo 'error NAM001 undefined b.ozen:1:1-1:2 args=["NAM022"]: undefined' > "$work/other-code-expected/b.out"
tree other-code-expected 'annotations: 1 files, 1 checked, 1 with NAM022' 1

repo empty-input
tree empty-input 'annotations: 0 files, 0 checked, 0 with NAM022' 1

echo "check-annotations: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
