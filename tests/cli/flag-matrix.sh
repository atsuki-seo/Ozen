#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
here=$(cd "$(dirname "$0")" && pwd)
shown=${2:-tests/cli/flag-cases.tsv}
table=$(realpath -- "${2:-$here/flag-cases.tsv}")
set -- "$(realpath -- "$1")"
. "$here/lib.sh"
[ -f "$table" ] || fail "no table $shown"

lines=0
failed=0
first=""
n=0
tree() {
  find . | LC_ALL=C sort
  find . -type f -exec cksum {} + | LC_ALL=C sort
}
while IFS= read -r line || [ -n "$line" ]; do
  n=$((n + 1))
  case "$line" in ''|'#'*) continue ;; esac
  IFS=$'\t' read -r _ _ args status message <<< "$line"
  case "$args" in n/a*) continue ;; esac
  lines=$((lines + 1))
  mapfile -d '' -t argv < <(python3 -c 'import shlex, sys; sys.stdout.write("".join(a + "\0" for a in shlex.split(sys.argv[1])))' "$args")
  mkdir "$work/line-$n"
  cd "$work/line-$n" || exit 1
  package
  recipe soup.ozen soup
  file out/kept.txt <<< kept
  before=$(tree)
  out=$("$ozen" "${argv[@]}" 2>&1 < /dev/null)
  got=$?
  after=$(tree)
  cd "$work" || exit 1
  head=${out%%$'\n'*}
  if [ "$got" != "$status" ]; then
    problem="exit $got, want $status"
  elif ! [[ $head =~ $message ]]; then
    problem="the first line '$head' does not match $message"
  elif [ "$status" = 2 ] && [ "$before" != "$after" ]; then
    problem="a refused command changed the folder: $(diff <(printf '%s\n' "$before") <(printf '%s\n' "$after") | grep '^[<>]' | head -1)"
  else
    continue
  fi
  failed=$((failed + 1))
  first=${first:-$shown:$n}
  echo "FAIL: $shown:$n: ozen $args: $problem" >&2
done < "$table"
echo "flag-matrix: $lines lines, $failed failed${first:+, the first at $first}"
[ "$lines" -gt 0 ] && [ "$failed" -eq 0 ]
