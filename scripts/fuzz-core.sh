#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

targets=${OZN_FUZZ_TARGETS:-parse typecheck schedule bundle kitchen}

judge() {
  local dir=$1 t done_line execs secs seeds crashes leaks timeouts summary status=0
  for t in $targets; do
    done_line=$(grep -E '^Done [0-9]+ runs in [0-9]+ second' "$dir/fuzz-$t.log" 2>/dev/null | tail -n 1)
    execs=$(sed -nE 's/^Done ([0-9]+) runs in ([0-9]+) second.*/\1/p' <<< "$done_line")
    secs=$(sed -nE 's/^Done ([0-9]+) runs in ([0-9]+) second.*/\2/p' <<< "$done_line")
    seeds=$(find "$dir/seed-$t" -type f 2>/dev/null | wc -l)
    crashes=$(find "$dir/artifacts" -name "$t-crash-*" 2>/dev/null | wc -l)
    leaks=$(find "$dir/artifacts" -name "$t-leak-*" 2>/dev/null | wc -l)
    timeouts=$(find "$dir/artifacts" -name "$t-timeout-*" 2>/dev/null | wc -l)
    summary="fuzz-$t: ${execs:-0} execs in ${secs:-0} s, $seeds seeds, $crashes crashes, $leaks leaks, $timeouts timeouts"
    echo "$summary" > "$dir/summary-$t.txt"
    echo "$summary"
    if [ "${execs:-0}" -le $((seeds + 1)) ] || [ "$crashes" -ne 0 ] || [ "$leaks" -ne 0 ] || [ "$timeouts" -ne 0 ]; then
      status=1
    fi
  done
  return $status
}

if [ "${1:-}" = --judge ]; then
  [ $# -eq 2 ] || { echo "usage: $0 [SECONDS] | --judge DIR" >&2; exit 2; }
  judge "$2"
  exit
fi

seconds=${1:-600}
root=$(cd "$(dirname "$0")/.." && pwd)
dir="$root/build/fuzz-core"
mkdir -p "$dir/artifacts"
cmake -S "$root/core" -B "$dir" -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Debug -DOZN_SANITIZE=ON \
  -DOZN_FUZZ=ON >"$dir/configure.log" 2>&1 || { echo "fuzz-core: configure failed" >&2; exit 2; }
rm -f "$dir"/artifacts/* "$dir"/fuzz-*.log
status=0
for t in $targets; do
  cmake --build "$dir" --target "fuzz_$t" -j "$(nproc)" >"$dir/build-$t.log" 2>&1 ||
    { echo "fuzz-$t: build failed" >&2; status=2; continue; }
  mkdir -p "$dir/corpus-$t" "$dir/seed-$t"
  find "$root/tests/golden" "$root/stdlib" -name '*.ozen' | while IFS= read -r f; do
    cp "$f" "$dir/seed-$t/$(printf '%s' "$f" | sha256sum | cut -c1-16).ozen"
  done
  t_seconds=$seconds
  # bundle and kitchen spend most of a 600 s budget on the seed corpus after the
  # language-A landing, so a weekly run needs more time to mutate past the seeds.
  if [ "$seconds" -ge 600 ]; then
    case $t in
      bundle|kitchen) t_seconds=1200 ;;
    esac
  fi
  "$dir/fuzz_$t" -max_total_time="$t_seconds" -timeout=5 -max_len=65536 -dict="$root/core/fuzz/ozen.dict" \
    -artifact_prefix="$dir/artifacts/$t-" -print_final_stats=1 "$dir/corpus-$t" "$dir/seed-$t" >"$dir/fuzz-$t.log" 2>&1
done
judge "$dir" || [ "$status" -ne 0 ] || status=1
exit $status
