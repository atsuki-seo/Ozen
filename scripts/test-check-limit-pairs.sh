#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0

cat > "$work/ozen" <<'OZ'
#!/bin/sh
limit=""
prev=""
for a; do
  case "$prev" in --max-steps|--max-nodes|--max-depth|--max-input-bytes) limit=$a ;; esac
  prev=$a
  last=$a
done
src=$last
[ -f "$src" ] || src=main.ozen
need=$(sed -n 's/^#need //p' "$src")
code=$(sed -n 's/^#code //p' "$src")
mac=$(sed -n 's/^#mac //p' "$src")
if [ -n "$mac" ]; then
  echo "error MAC005 internalLimit $src:1:1-1:1 args=[\"$mac\", \"8\"]: internal limit"
  echo "result error errors=1 warnings=0 infos=0"
  exit 1
fi
if [ -n "$limit" ] && [ "$limit" -lt "$need" ]; then
  echo "error $code limit $src:1:1-1:1: limit"
  echo "result error errors=1 warnings=0 infos=0"
  exit 1
fi
echo "result ok errors=0 warnings=0 infos=0"
OZ
chmod +x "$work/ozen"

expect() {
  local name=$1 want=$2 want_status=$3 got status
  cases=$((cases + 1))
  set +e
  got=$(python3 -B "$here/check-limit-pairs.py" --ozen "$work/ozen" --limits "$work/limits.def" --bounds "$work/bounds.txt" "$work/golden" 2>/dev/null | tail -n 1)
  status=$?
  set -e
  if [ "$got" != "$want" ] || [ "$status" -ne "$want_status" ]; then
    echo "FAIL $name: got '$got' (status $status)" >&2
    failed=$((failed + 1))
  fi
}

reset() {
  rm -rf "$work/golden"
  mkdir -p "$work/golden/limits" "$work/golden/eval" "$work/golden/limits-shared/kitchen-exact"
  printf '// args: check --max-nodes 5\n#need 5\n#code MAC003\n' > "$work/golden/limits/nodes-exact.ozen"
  printf '// args: check --max-steps 9\n#need 9\n#code MAC001\n' > "$work/golden/eval/fuel-exact.ozen"
  printf 'check --max-input-bytes 116 main.ozen\n' > "$work/golden/limits-shared/kitchen-exact/args"
  printf '#need 116\n#code SYN010\n' > "$work/golden/limits-shared/kitchen-exact/main.ozen"
  printf 'result ok errors=0 warnings=0 infos=0\nexit 0\n' > "$work/golden/limits-shared/kitchen-exact/expected.out"
  printf '// args: check --max-nodes 3\n#need 5\n#code MAC003\n' > "$work/golden/limits/nodes-over.ozen"
  printf '/* x */\nOZNI_LIMIT(typeDepth, 8)\n' > "$work/limits.def"
  printf '// args: check\n' > "$work/golden/limits/internal-typeDepth-exact.ozen"
  printf '// args: check\n#mac typeDepth\n' > "$work/golden/limits/internal-typeDepth-over.ozen"
  printf 'enum Kind { a, b, c }\n' > "$work/prelude.ozen"
  : > "$work/bounds.txt"
}

# bound ROW LIMIT: a row of limits.def that the three values of the enum Kind of prelude.ozen bound
bound() {
  printf '/* x */\nOZNI_LIMIT(typeDepth, 8)\nOZNI_LIMIT(%s, %s)\n' "$1" "$2" > "$work/limits.def"
  printf '%s\t%s\tKind\tthe kinds are the values of the enum Kind\n' "$1" "$work/prelude.ozen" > "$work/bounds.txt"
}

reset
expect exact "limit-pairs: 4 pairs, 0 excused, 0 not exact, 0 stale" 0
printf '// args: check\n#mac typeDepth\n' > "$work/golden/limits/internal-typeDepth-exact.ozen"
expect core-limit "limit-pairs: 4 pairs, 0 excused, 1 not exact, 0 stale" 1
reset
printf '// args: check\n' > "$work/golden/limits/internal-typeDepth-over.ozen"
expect core-limit-over "limit-pairs: 4 pairs, 0 excused, 1 not exact, 0 stale" 1
reset
printf '// args: check\n' > "$work/golden/limits/internal-aliasDepth-exact.ozen"
expect core-limit-unlisted "limit-pairs: 4 pairs, 0 excused, 1 not exact, 0 stale" 1
reset
rm "$work/golden/limits/internal-typeDepth-over.ozen"
expect core-limit-no-golden "limit-pairs: 4 pairs, 0 excused, 1 not exact, 0 stale" 1
reset
printf '// args: check --max-nodes 5\n#need 4\n#code MAC003\n' > "$work/golden/limits/nodes-exact.ozen"
expect not-exact "limit-pairs: 4 pairs, 0 excused, 1 not exact, 0 stale" 1
reset
printf '// args: check --max-steps 9\n#need 9\n#code TYP001\n' > "$work/golden/eval/fuel-exact.ozen"
expect wrong-code "limit-pairs: 4 pairs, 0 excused, 1 not exact, 0 stale" 1
reset
printf '// args: check\n#need 9\n#code MAC001\n' > "$work/golden/eval/fuel-exact.ozen"
expect no-limit-skipped "limit-pairs: 3 pairs, 0 excused, 0 not exact, 0 stale" 0
reset
rm "$work/golden/limits-shared/kitchen-exact/main.ozen" "$work/golden/limits-shared/kitchen-exact/args" "$work/golden/limits-shared/kitchen-exact/expected.out"
expect fewer-pairs "limit-pairs: 3 pairs, 0 excused, 0 not exact, 0 stale" 0
reset
bound kinds 3
expect bounded "limit-pairs: 5 pairs, 1 excused, 0 not exact, 0 stale" 0
reset
bound kinds 2
expect bounded-over "limit-pairs: 5 pairs, 1 excused, 1 not exact, 0 stale" 1
reset
bound kinds 3
printf '// args: check\n' > "$work/golden/limits/internal-kinds-exact.ozen"
printf '// args: check\n' > "$work/golden/limits/internal-kinds-over.ozen"
expect bounded-goldens-not-reaching "limit-pairs: 5 pairs, 1 excused, 0 not exact, 0 stale" 0
reset
bound kinds 3
printf '// args: check\n' > "$work/golden/limits/internal-kinds-exact.ozen"
printf '// args: check\n#mac kinds\n' > "$work/golden/limits/internal-kinds-over.ozen"
expect stale-limit-bounds "limit-pairs: 5 pairs, 0 excused, 0 not exact, 1 stale" 1
reset
bound kinds 3
printf '// args: check\n' > "$work/golden/limits/internal-kinds-exact.ozen"
expect bounded-one-golden "limit-pairs: 5 pairs, 1 excused, 0 not exact, 0 stale" 0
reset
bound kinds 3
printf 'enum Other { a }\n' > "$work/prelude.ozen"
expect bounded-no-enum "limit-pairs: 5 pairs, 1 excused, 1 not exact, 0 stale" 1
reset
bound kinds 3
printf 'kinds\t%s\tKind\n' "$work/prelude.ozen" > "$work/bounds.txt"
expect bounded-no-reason "limit-pairs: 5 pairs, 1 excused, 1 not exact, 0 stale" 1
reset
printf 'nosuch\t%s\tKind\tno row\n' "$work/prelude.ozen" > "$work/bounds.txt"
expect stale-limit-bounds-no-row "limit-pairs: 4 pairs, 0 excused, 0 not exact, 1 stale" 1
: > "$work/bounds.txt"
rm -rf "$work/golden"
mkdir -p "$work/golden"
: > "$work/limits.def"
expect empty-input "limit-pairs: 0 pairs, 0 excused, 0 not exact, 0 stale" 1

echo "test-check-limit-pairs: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
