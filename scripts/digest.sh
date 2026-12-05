#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

usage() {
  echo "usage: $0 COMMAND DIR... [--save ENV] [--jobs N] [--reuse DIR]" >&2
  exit 2
}

[ $# -ge 2 ] || usage
cmd=$1
shift
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/.." && pwd)
dirs=()
save=""
jobs=1
reuse=""
while [ $# -gt 0 ]; do
  case "$1" in
    --save) save="$2"; shift 2 ;;
    --jobs) jobs="$2"; shift 2 ;;
    --reuse) reuse="$2"; shift 2 ;;
    -*) usage ;;
    *) dirs+=("${1%/}"); shift ;;
  esac
done
[ ${#dirs[@]} -gt 0 ] || usage
[[ $jobs =~ ^[1-9][0-9]*$ ]] || usage

read -r -a runner <<< "$cmd"
for i in "${!runner[@]}"; do
  [ -e "${runner[$i]}" ] && runner[$i]=$(cd "$(dirname "${runner[$i]}")" && pwd)/$(basename "${runner[$i]}")
done
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

run_entry() {
  local n=$1 entry=$2 kept line
  kept="$reuse/$(printf '%s' "$entry" | sed 's#/#%#g')"
  if [ -n "$reuse" ] && [ -f "$kept" ]; then
    cp "$kept" "$work/$n.out"
    return
  fi
  runs=()
  if [ -d "$entry" ]; then
    if [ -f "$entry/args" ]; then
      while IFS= read -r line || [ -n "$line" ]; do
        [ -n "$line" ] && runs+=("$line")
      done < "$entry/args"
    fi
    rundir=$entry
    target=()
  else
    while IFS= read -r line; do
      case "$line" in
        "// args: "*) runs+=("${line#// args: }") ;;
        *) break ;;
      esac
    done < "$entry"
    rundir=$(dirname "$entry")
    target=("$(basename "$entry")")
  fi
  [ ${#runs[@]} -gt 0 ] || runs=(check)
  : > "$work/$n.out"
  for line in "${runs[@]}"; do
    read -r -a args <<< "$line"
    (cd "$rundir" && timeout "${OZP_RUN_TIMEOUT:-10}" "${runner[@]}" "${args[@]}" "${target[@]}") >> "$work/$n.out" 2>/dev/null
    printf 'exit %s\n' "$?" >> "$work/$n.out"
  done
}

entries=()
for dir in "${dirs[@]}"; do
  before=${#entries[@]}
  while IFS= read -r e; do entries+=("$e"); done < <("$here/golden-entries.sh" "$dir")
  if [ ${#entries[@]} -eq "$before" ]; then
    echo "no entries in $dir" >&2
    exit 1
  fi
done
for n in "${!entries[@]}"; do
  while [ "$(jobs -pr | wc -l)" -ge "$jobs" ]; do wait -n; done
  run_entry "$n" "${entries[$n]}" &
done
wait
digest=$(
  for n in "${!entries[@]}"; do
    printf '%s\n' "${entries[$n]}"
    cat "$work/$n.out"
  done | sha256sum | cut -d' ' -f1
)
if [ -n "$save" ]; then
  mkdir -p "$root/build/results"
  printf '%s\n' "$digest" > "$root/build/results/digest-$save.txt"
fi
echo "$digest"
