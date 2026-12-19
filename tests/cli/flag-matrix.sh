#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
alone=${2:+yes}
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
  judged soup.ozen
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

# Every command a registry row does not list refuses the flag before it runs (D9); a table given alone skips it.
outside=0
if [ -z "$alone" ]; then
  pairs=$(python3 -B - "$root/scripts" <<'PY'
import sys
sys.path.insert(0, sys.argv[1])
import cli_flags
reg = cli_flags.read()
for problem in reg.problems:
    sys.exit(problem)
for f in reg.flags:
    for command in reg.commands:
        if command not in f["commands"] and not command.startswith("-"):
            print(f"{command}\t{f['flag']}\t{'x' if f['value'] is not None else ''}")
PY
) || fail "cannot read the registry"
  while IFS=$'\t' read -r command flag value; do
    outside=$((outside + 1))
    read -ra argv <<< "$command"
    argv+=("$flag")
    [ -n "$value" ] && argv+=("$value")
    mkdir "$work/outside-$outside"
    cd "$work/outside-$outside" || exit 1
    package
    recipe soup.ozen soup
    judged soup.ozen
    file out/kept.txt <<< kept
    before=$(tree)
    out=$("$ozen" "${argv[@]}" 2>&1 < /dev/null)
    got=$?
    after=$(tree)
    cd "$work" || exit 1
    head=${out%%$'\n'*}
    if [ "$got" != 2 ]; then
      problem="exit $got, want 2"
    elif [[ $head != "cli: $flag applies to "* ]]; then
      problem="the first line '$head' is not the refusal of $flag"
    elif [ "$before" != "$after" ]; then
      problem="a refused command changed the folder"
    else
      continue
    fi
    failed=$((failed + 1))
    first=${first:-ozen ${argv[*]}}
    echo "FAIL: ozen ${argv[*]}: $flag is not listed for $command: $problem" >&2
  done <<< "$pairs"
fi
echo "flag-matrix: $lines lines, $outside commands outside the rows, $failed failed${first:+, the first at $first}"
[ "$lines" -gt 0 ] && [ "$failed" -eq 0 ] && { [ -n "$alone" ] || [ "$outside" -gt 0 ]; }
