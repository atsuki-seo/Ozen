#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0

expect() {
  local name=$1 want=$2 status=$3 got st
  shift 3
  cases=$((cases + 1))
  set +e
  got=$("$here/check-pure.sh" "$@" 2>/dev/null | tail -n 1)
  st=$?
  set -e
  if [ "$got" != "$want" ] || [ "$st" -ne "$status" ]; then
    echo "FAIL $name: got '$got' ($st)" >&2
    failed=$((failed + 1))
  fi
}

mkdir -p "$work/ok" "$work/io" "$work/assert"
printf '#include <string.h>\n#include "own.h"\nint f(char *d, const char *s) { memcpy(d, s, 4); return g(); }\n' > "$work/ok/a.c"
printf 'int g(void);\n' > "$work/ok/own.h"
printf 'int g(void) { return 1; }\n' > "$work/ok/b.c"
gcc -c "$work/ok/a.c" -o "$work/ok/a.o" && gcc -c "$work/ok/b.c" -o "$work/ok/b.o"
ar rcs "$work/ok/lib.a" "$work/ok/a.o" "$work/ok/b.o"
expect clean "pure: 0 disallowed symbols, 0 disallowed includes" 0 "$work/ok" "$work/ok/lib.a"

printf '#include <stdio.h>\nvoid *h(void) { return fopen("x", "r"); }\n' > "$work/io/c.c"
gcc -c "$work/io/c.c" -o "$work/io/c.o" && ar rcs "$work/io/lib.a" "$work/io/c.o"
expect fopen-and-stdio "pure: 1 disallowed symbols, 1 disallowed includes" 1 "$work/io" "$work/io/lib.a"

printf '#include <assert.h>\nint k(int x) { return x; }\n' > "$work/assert/d.c"
expect assert-header "pure: 0 disallowed symbols, 1 disallowed includes" 1 "$work/assert" "$work/ok/lib.a"

expect missing-library "pure: library missing or without symbols: $work/none.a" 1 "$work/ok" "$work/none.a"

mkdir -p "$work/nosym"
: > "$work/nosym/empty.c"
gcc -c "$work/nosym/empty.c" -o "$work/nosym/empty.o" && ar rcs "$work/nosym/lib.a" "$work/nosym/empty.o"
expect library-without-symbols "pure: library missing or without symbols: $work/nosym/lib.a" 1 "$work/ok" "$work/nosym/lib.a"

mkdir -p "$work/empty"
expect empty-input "pure: no C sources in $work/empty" 1 "$work/empty" "$work/ok/lib.a"

mkdir -p "$work/list"
printf '#include <stdio.h>\nint p(void) { return puts("x"); }\n' > "$work/list/e.c"
gcc -c "$work/list/e.c" -o "$work/list/e.o" && ar rcs "$work/list/lib.a" "$work/list/e.o"
printf 'memcpy\tcopies\nputs\tthe case of a name added to the list\n' > "$work/list/allowed.txt"
expect allowed-from-list "pure: 0 disallowed symbols, 1 disallowed includes" 1 --allowed "$work/list/allowed.txt" "$work/list" "$work/list/lib.a"

mkdir -p "$work/san"
printf 'void __asan_report_load8(unsigned long);\nvoid __ubsan_handle_add_overflow_abort(void *, void *, void *);\nint s(unsigned long p) { __asan_report_load8(p); __ubsan_handle_add_overflow_abort(0, 0, 0); return 0; }\n' > "$work/san/s.c"
gcc -c "$work/san/s.c" -o "$work/san/s.o" && ar rcs "$work/san/lib.a" "$work/san/s.o"
expect san-runtime-ok "pure: 0 disallowed symbols, 0 disallowed includes" 0 --san "$work/ok" "$work/san/lib.a"
expect asan-in-release "pure: 2 disallowed symbols, 0 disallowed includes" 1 "$work/ok" "$work/san/lib.a"
expect san-with-list "pure: 0 disallowed symbols, 1 disallowed includes" 1 --san --allowed "$work/list/allowed.txt" "$work/list" "$work/list/lib.a"

echo "test-check-pure: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
