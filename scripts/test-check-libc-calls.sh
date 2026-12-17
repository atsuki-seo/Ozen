#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0

# core NAME: a fixture tree with an allowed list of memcpy, strlen and an emitted bcmp, and core/src/own.c.
core() {
  local r=$work/$1
  mkdir -p "$r/core/src" "$r/core/include" "$r/scripts"
  printf 'memcpy\tcopies of structures\nstrlen\tlengths of literals\nbcmp\temitted: by the compiler for memcmp\n' \
    > "$r/scripts/core-libc-allowed.txt"
  printf 'void *memcpy(void *d, const void *s, unsigned long n);\nunsigned long strlen(const char *s);\n' > "$r/core/src/decl.h"
  printf '#include "decl.h"\nint own(const char *s) { char b[4]; memcpy(b, s, 4); return (int)strlen(s); }\n' > "$r/core/src/own.c"
  printf '%s\n' "$r"
}

# expect NAME ROOT LAST STATUS [FINDING-REGEX]: run the checker on ROOT.
expect() {
  local name=$1 root=$2 want=$3 status=$4 finding=${5:-} out got st
  cases=$((cases + 1))
  set +e
  out=$(python3 -B "$here/check-libc-calls.py" --root "$root" 2>&1)
  st=$?
  set -e
  got=$(tail -n 1 <<< "$out")
  if [ "$got" != "$want" ] || [ "$st" -ne "$status" ]; then
    echo "FAIL $name: got '$got' ($st), want '$want' ($status)" >&2
    failed=$((failed + 1))
  elif [ -n "$finding" ] && ! grep -qE -- "$finding" <<< "$out"; then
    echo "FAIL $name: no line /$finding/ in: $(tr '\n' ';' <<< "$out")" >&2
    failed=$((failed + 1))
  fi
}

# add ROOT FILE TEXT: write one more file of the core.
add() { mkdir -p "$(dirname "$1/$2")"; printf '%b\n' "$3" > "$1/$2"; }

r=$(core clean-tree)
expect clean-tree "$r" "libc-calls: 2 files, 2 excused, 0 findings" 0

r=$work/empty-input; mkdir -p "$r/core/src" "$r/scripts"; printf 'memcpy\tcopies\n' > "$r/scripts/core-libc-allowed.txt"
expect empty-input "$r" "libc-calls: 0 files, 0 excused, 0 findings" 1

r=$(core strcmp-call); add "$r" core/src/a.c 'int a(const char *x) { return strcmp(x, "y") == 0; }'
expect strcmp-call "$r" "libc-calls: 3 files, 2 excused, 1 findings" 1 '^core/src/a\.c:1: strcmp$'

r=$(core strtol-call); add "$r" core/src/a.c 'long a(const char *x) {\n  char *e;\n  return strtol(x, &e, 10);\n}'
expect strtol-call "$r" "libc-calls: 3 files, 2 excused, 1 findings" 1 '^core/src/a\.c:3: strtol$'

r=$(core header-inline-call); add "$r" core/include/h.h 'static inline unsigned long h(const char *s) { return strtoul(s, 0, 10); }'
expect header-inline-call "$r" "libc-calls: 3 files, 2 excused, 1 findings" 1 '^core/include/h\.h:1: strtoul$'

r=$(core initializer-call); add "$r" core/src/a.c 'int a(const char *s) {\n  int n = atoi(s);\n  return n;\n}'
expect initializer-call "$r" "libc-calls: 3 files, 2 excused, 1 findings" 1 '^core/src/a\.c:2: atoi$'

r=$(core builtin-strcmp); add "$r" core/src/a.c 'int a(const char *s) { return __builtin_strcmp(s, "x"); }'
expect builtin-strcmp "$r" "libc-calls: 3 files, 2 excused, 1 findings" 1 '^core/src/a\.c:1: __builtin_strcmp$'

r=$(core own-static); add "$r" core/src/a.c 'static int helper(int x) { return x + 1; }\nint a(void) { return helper(1); }'
expect own-static "$r" "libc-calls: 3 files, 2 excused, 0 findings" 0

r=$(core function-pointer-param)
add "$r" core/src/a.c 'typedef int cmp_fn(int, int);\nint a(int (*less)(int, int), cmp_fn *more) { return less(1, 2) + more(2, 1); }'
expect function-pointer-param "$r" "libc-calls: 3 files, 2 excused, 0 findings" 0

r=$(core struct-member-call)
add "$r" core/src/a.c 'struct ops { int (*run)(int); };\nint a(struct ops *o, struct ops p) { return o->run(1) + p.run(2); }'
expect struct-member-call "$r" "libc-calls: 3 files, 2 excused, 0 findings" 0

r=$(core cast-paren); add "$r" core/src/a.c 'typedef unsigned long size;\nint a(int x) { (void)(x); return (int)(size)(x); }'
expect cast-paren "$r" "libc-calls: 3 files, 2 excused, 0 findings" 0

r=$(core allowed-memcpy); add "$r" core/src/a.c 'void a(char *d, const char *s) { memcpy(d, s, 2); }'
expect allowed-memcpy "$r" "libc-calls: 3 files, 3 excused, 0 findings" 0

r=$(core prototype-then-call); add "$r" core/src/a.c 'int strcmp(const char *, const char *);\nint a(const char *s) { return strcmp(s, "x"); }'
expect prototype-then-call "$r" "libc-calls: 3 files, 2 excused, 1 findings" 1 '^core/src/a\.c:2: strcmp$'

r=$(core in-comment); add "$r" core/src/a.c '/* strcmp(a, b) */\n// strtol(x)\nint a(void) { return 0; }'
expect in-comment "$r" "libc-calls: 3 files, 2 excused, 0 findings" 0

r=$(core in-string); add "$r" core/src/a.c 'const char *a(void) { return "strcmp(a, b) and \\"atoi(x)\\""; }'
expect in-string "$r" "libc-calls: 3 files, 2 excused, 0 findings" 0

r=$(core in-char); add "$r" core/src/a.c "int a(int c) { return c == '(' || c == '\\\\''; }"
expect in-char "$r" "libc-calls: 3 files, 2 excused, 0 findings" 0

r=$(core in-if0); add "$r" core/src/a.c '#if 0\nint a(const char *s) { return strcmp(s, "x"); }\n#else\nint a(const char *s) { return s != 0; }\n#endif'
expect in-if0 "$r" "libc-calls: 3 files, 2 excused, 0 findings" 0

r=$(core split-line-call); add "$r" core/src/a.c 'int a(const char *s) {\n  return strcmp\n    (s, "x");\n}'
expect split-line-call "$r" "libc-calls: 3 files, 2 excused, 1 findings" 1 '^core/src/a\.c:2: strcmp$'

r=$(core macro-body-call); add "$r" core/src/a.h '#define SAME(a, b) (strcmp((a), (b)) == 0)'
expect macro-body-call "$r" "libc-calls: 3 files, 2 excused, 1 findings" 1 '^core/src/a\.h:1: strcmp$'

r=$(core continued-macro-call); add "$r" core/src/a.def '#define ROW(a) \\\n  { #a, strtod(#a, 0) },'
expect continued-macro-call "$r" "libc-calls: 3 files, 2 excused, 1 findings" 1 '^core/src/a\.def:2: strtod$'

r=$(core allowed-no-reason); printf 'memmove\n' >> "$r/scripts/core-libc-allowed.txt"
expect allowed-no-reason "$r" "libc-calls: 2 files, 2 excused, 1 findings" 1 '^scripts/core-libc-allowed\.txt:4: want NAME<TAB>REASON$'

r=$(core stale-core-libc-allowed); printf 'memmove\tmoves\n' >> "$r/scripts/core-libc-allowed.txt"
expect stale-core-libc-allowed "$r" "libc-calls: 2 files, 2 excused, 1 findings" 1 '^scripts/core-libc-allowed\.txt:4: memmove is called by no file of the core$'

r=$(core allowed-missing); rm "$r/scripts/core-libc-allowed.txt"
expect allowed-missing "$r" "libc-calls: scripts/core-libc-allowed.txt missing or empty" 1

r=$(core allowed-empty); printf '# no names\n' > "$r/scripts/core-libc-allowed.txt"
expect allowed-empty "$r" "libc-calls: scripts/core-libc-allowed.txt missing or empty" 1

echo "test-check-libc-calls: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
