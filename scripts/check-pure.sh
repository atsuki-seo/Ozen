#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail
export LC_ALL=C

here=$(cd "$(dirname "$0")" && pwd)
list=$here/core-libc-allowed.txt
san=0
usage() { echo "usage: $0 [--san] [--allowed LIST] SRC_DIR LIBRARY..." >&2; exit 2; }
while [ $# -gt 0 ]; do
  case "$1" in
    --san) san=1; shift ;;
    --allowed) [ $# -ge 2 ] || usage; list=$2; shift 2 ;;
    *) break ;;
  esac
done
[ $# -ge 2 ] || usage
src=$1
shift

if ! compgen -G "$src/*.c" >/dev/null; then
  echo "pure: no C sources in $src"
  exit 1
fi
for lib in "$@"; do
  if [ ! -f "$lib" ] || [ -z "$(nm --defined-only "$lib" 2>/dev/null | awk 'NF==3')" ]; then
    echo "pure: library missing or without symbols: $lib"
    exit 1
  fi
done

allowed_headers=" stddef.h stdint.h stdbool.h string.h limits.h "
allowed_symbols=" $(awk -F '\t' '!/^#/ && NF == 2 && $2 != "" { printf "%s ", $1 }' "$list" 2>/dev/null)"
if [ "$allowed_symbols" = " " ]; then
  echo "pure: allowed list missing or empty: $list"
  exit 1
fi
bad_includes=0
bad_symbols=0

while IFS= read -r line; do
  file=${line%%:*}
  inc=$(sed -nE 's/^[[:space:]]*#[[:space:]]*include[[:space:]]*([<"])([^>"]+)[>"].*/\1\2/p' <<< "${line#*:}")
  [ -n "$inc" ] || continue
  kind=${inc:0:1}
  name=${inc:1}
  if [ "$kind" = "<" ]; then
    case "$allowed_headers" in *" $name "*) continue ;; esac
  else
    dir=$(dirname "$file")
    if [ -e "$dir/$name" ] || [ -e "$dir/../include/$name" ]; then
      continue
    fi
  fi
  echo "disallowed include: $file: $name" >&2
  bad_includes=$((bad_includes + 1))
done < <(grep -H -E '^[[:space:]]*#[[:space:]]*include' "$src"/*.c "$src"/*.h 2>/dev/null)

for lib in "$@"; do
  defined=$(nm --defined-only "$lib" 2>/dev/null | awk 'NF==3{print $3}' | sort -u)
  while IFS= read -r sym; do
    [ -n "$sym" ] || continue
    if grep -qxF "$sym" <<< "$defined"; then
      continue
    fi
    case "$allowed_symbols" in *" $sym "*) continue ;; esac
    if [ "$san" -eq 1 ]; then
      case "$sym" in __asan_* | __ubsan_* | __lsan_* | __sanitizer_*) continue ;; esac
    fi
    echo "disallowed symbol: $lib: $sym" >&2
    bad_symbols=$((bad_symbols + 1))
  done < <(nm -u "$lib" 2>/dev/null | awk '$1=="U"{print $2}' | sort -u)
done

echo "pure: $bad_symbols disallowed symbols, $bad_includes disallowed includes"
[ "$bad_symbols" -eq 0 ] && [ "$bad_includes" -eq 0 ]
