#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0

# prop DIR NAME BODY: a fixture property test DIR/NAME.py whose body is the Python BODY
prop() {
  mkdir -p "$1"
  printf 'import sys\n%s\n' "$3" > "$1/$2.py"
}

# expect NAME DIR WANT_STATUS WANT_LAST: run-props.sh on the tests of DIR, with a fake ozen
expect() {
  local name=$1 dir=$2 want_status=$3 want_last=$4 st
  cases=$((cases + 1))
  got=$("$here/run-props.sh" --dir "$dir" --ozen "$work/fake-ozen" 2>&1)
  st=$?
  if [ "$st" -ne "$want_status" ] || [ "$(tail -n 1 <<< "$got")" != "$want_last" ]; then
    echo "FAIL $name: status $st, got '$(tr '\n' ';' <<< "$got" | cut -c1-400)'" >&2
    failed=$((failed + 1))
  fi
}

# saw NAME LINE: the output of the last expect has LINE
saw() {
  cases=$((cases + 1))
  if ! grep -qxF -- "$2" <<< "$got"; then
    echo "FAIL $1: no line '$2' in '$(tr '\n' ';' <<< "$got" | cut -c1-400)'" >&2
    failed=$((failed + 1))
  fi
}

# Every test of the folder runs with --ozen, a test added with no row among them; irprops.py is the tests' helper.
d=$work/all
prop "$d" irprops 'sys.exit("the helper ran")'
prop "$d" alpha 'assert sys.argv[1:] == ["--ozen", sys.argv[2]] and sys.argv[2].endswith("fake-ozen"), sys.argv
print("alpha: 3 cases, 0 differences")'
prop "$d" beta 'print("beta: 2 cases, 0 decreases")'
expect all-tests "$d" 0 "props: 2 tests, 5 cases, 0 differences"

d=$work/diff
prop "$d" alpha 'print("alpha: 3 cases, 0 differences")'
prop "$d" beta 'print("difference: b.ozen", file=sys.stderr); print("beta: 2 cases, 1 differences"); sys.exit(1)'
expect a-difference "$d" 1 "props: 2 tests, 5 cases, 1 differences"
saw a-difference-shown "difference: b.ozen"

# A test that ends without its summary counts one difference.
d=$work/crash
prop "$d" alpha 'print("alpha: 3 cases, 0 differences")'
prop "$d" beta 'print("partial"); sys.exit(2)'
expect no-summary "$d" 1 "props: 2 tests, 3 cases, 1 differences"
saw no-summary-shown "failed: beta (exit 2): partial"

d=$work/empty
prop "$d" irprops 'sys.exit("the helper ran")'
expect empty-input "$d" 1 "props: 0 tests, 0 cases, 0 differences"

echo "test-run-props: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
