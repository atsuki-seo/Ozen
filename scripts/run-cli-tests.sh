#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

usage() { echo "usage: $0 [--tools FILE] OZEN DIR [--only NAME]" >&2; exit 2; }
here=$(cd "$(dirname "$0")" && pwd)
tools_file=$here/cli-case-tools.txt
listed_dir=$here/../tests/cli
if [ "${1:-}" = --tools ]; then
  [ $# -ge 2 ] || usage
  tools_file=$2
  listed_dir=""
  shift 2
fi
only=""
if [ $# -eq 4 ] && [ "$3" = --only ] && [ -n "$4" ]; then
  only=$4
elif [ $# -ne 2 ]; then
  usage
fi
ozen=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
dir=${2%/}
listed_dir=${listed_dir:-$dir}

runs() {
  command -v "$1" >/dev/null 2>&1 || return 1
  local flag
  for flag in --version -version -v; do
    "$1" "$flag" > /dev/null 2>&1 < /dev/null && return 0
  done
  return 1
}

declare -A tools_of=()
failed=0
unknown=0
if [ -f "$tools_file" ]; then
  n=0
  while IFS=$'\t' read -r name list _; do
    n=$((n + 1))
    case "$name" in ''|'#'*) continue ;; esac
    if [ ! -f "$listed_dir/$name.sh" ]; then
      echo "$tools_file:$n: no case $name" >&2
      unknown=$((unknown + 1))
      continue
    fi
    tools_of[$name]=$list
  done < "$tools_file"
fi

cases=0
skipped=0
for t in "$dir"/*.sh; do
  [ -f "$t" ] || continue
  name=$(basename "$t" .sh)
  [ "$name" = lib ] && continue
  [ -z "$only" ] || [ "$name" = "$only" ] || continue
  missing=""
  for tool in ${tools_of[$name]:+${tools_of[$name]//,/ }}; do
    runs "$tool" || { missing=$tool; break; }
  done
  if [ -n "$missing" ]; then
    echo "skip: $name (need $missing)" >&2
    skipped=$((skipped + 1))
    continue
  fi
  cases=$((cases + 1))
  if ! out=$(bash "$t" "$ozen" 2>&1); then
    failed=$((failed + 1))
    echo "FAIL $name: $(tail -n 1 <<< "$out")" >&2
  fi
done
if [ -n "$only" ] && [ ! -f "$dir/$only.sh" ]; then
  echo "no case $only in $dir" >&2
elif [ "$cases" -eq 0 ]; then
  echo "no tests in $dir" >&2
fi
echo "cli: $cases cases, $failed failed, $skipped skipped"
[ "$failed" -eq 0 ] && [ "$unknown" -eq 0 ] && [ "$cases" -gt 0 ] && { [ "$skipped" -eq 0 ] || [ "${GITHUB_ACTIONS:-}" != true ] || [ "${OZEN_CI_SKIPS_OK:-}" = 1 ]; }
