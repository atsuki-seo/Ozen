#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
only=""
while [ $# -gt 0 ]; do
  case "$1" in
    --only) only="$2"; shift 2 ;;
    *) echo "usage: $0 [--only CONFIG]" >&2; exit 2 ;;
  esac
done

declare -A cc_of=()
listed=()
while IFS=$'\t' read -r name cc _; do
  case "$name" in ''|'#'*) continue ;; esac
  listed+=("$name")
  cc_of[$name]=$cc
done < "$root/scripts/core-configs.txt"
configs=("${listed[@]}")
[ -n "$only" ] && configs=("$only")
jobs=$(nproc 2>/dev/null || echo 4)
total=0
failed=0
for cfg in "${configs[@]}"; do
  total=$((total + 1))
  cc=${cc_of[$cfg]:-}
  if [ -z "$cc" ]; then
    echo "unknown config $cfg" >&2
    failed=$((failed + 1))
    continue
  fi
  case "$cfg" in
    *-debug-san) type=Debug; san=ON ;;
    *) type=Release; san=OFF ;;
  esac
  dir="$root/build/$cfg"
  mkdir -p "$dir"
  if cmake -S "$root/core" -B "$dir" -DCMAKE_C_COMPILER="$cc" -DCMAKE_BUILD_TYPE="$type" \
       -DOZN_SANITIZE="$san" >"$dir/configure.log" 2>&1 &&
     cmake --build "$dir" -j "$jobs" >"$dir/build.log" 2>&1; then
    :
  else
    echo "build failed: $cfg (see build/$cfg/build.log)" >&2
    grep -m 20 -E 'error|Error' "$dir/build.log" >&2 2>/dev/null
    tail -n 20 "$dir/build.log" "$dir/configure.log" >&2 2>/dev/null
    failed=$((failed + 1))
  fi
done
echo "core-build: $total configs of ${#listed[@]} listed, $failed failed"
[ "$failed" -eq 0 ] && [ "$total" -ge 1 ]
