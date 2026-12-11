#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

usage() {
  echo "usage: $0 [--root DIR] [--list]" >&2
  exit 2
}

root=""
list_only=0
while [ $# -gt 0 ]; do
  case "$1" in
    --root) [ $# -ge 2 ] || usage; root="$2"; shift 2 ;;
    --list) list_only=1; shift ;;
    *) usage ;;
  esac
done
if [ -z "$root" ]; then
  root=$(git rev-parse --show-toplevel)
fi
cd "$root"

code_id='MIT OR Apache-2.0'
docs_id='CC-BY-4.0'

expected_id() {
  local path=$1 base
  want=""
  base=${path##*/}
  # Vendored third-party files keep their upstream license headers, so they are exempt.
  case "$path" in
    */vendor/*) return ;;
  esac
  case "$path" in
    tools/*|scripts/*|.github/*|core/*|cli/*|tests/*|bindings/*|renderers/*)
      case "$base" in
        CMakeLists.txt|*.c|*.h|*.def|*.py|*.sh|*.mjs|*.js|*.cmake|*.yml|*.ebnf|*.swift|*.java|*.html) want=$code_id ;;
      esac ;;
    spec/vocab/*|spec/schema/*|spec/coverage/*|spec/fixtures/*)
      want=$code_id ;;
    spec/samples/*)
      want=$docs_id ;;
    estimates/*)
      case "$base" in
        *.ozen) want=$code_id ;;
      esac ;;
    samples/*)
      case "$base" in
        *.ozen|*.yaml) want=$docs_id ;;
      esac ;;
    phrases/*)
      case "$base" in
        *.ftl) want=$docs_id ;;
      esac ;;
  esac
}

checked=0
missing=0
wrong=0
while IFS= read -r -d '' path; do
  expected_id "$path"
  [ -n "$want" ] || continue
  if [ "$list_only" -eq 1 ]; then
    printf '%s\n' "$path"
    continue
  fi
  checked=$((checked + 1))
  found=""
  mapfile -n 5 -t first < "$path" 2>/dev/null || first=()
  for line in "${first[@]}"; do
    if [[ $line =~ SPDX-License-Identifier:\ [A-Za-z0-9.+\ -]+[A-Za-z0-9.+] ]]; then
      found=${BASH_REMATCH[0]}
      break
    fi
  done
  if [ -z "$found" ]; then
    echo "missing: $path" >&2
    missing=$((missing + 1))
  elif [ "$found" != "SPDX-License-Identifier: $want" ]; then
    echo "wrong: $path (${found#SPDX-License-Identifier: }, expected $want)" >&2
    wrong=$((wrong + 1))
  fi
done < <(git ls-files -z --cached --others --exclude-standard)

if [ "$list_only" -eq 1 ]; then
  exit 0
fi
[ "$checked" -gt 0 ] || echo "no files to check in $root" >&2
echo "spdx: $checked files checked, $missing missing, $wrong wrong"
[ "$checked" -gt 0 ] && [ "$missing" -eq 0 ] && [ "$wrong" -eq 0 ]
