#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0
W="-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wstrict-prototypes -Werror"

# list LINE...: the fixture's list of configurations, with no compile database yet
list() {
  rm -rf "$work/build"
  printf '%s\n' "$@" | tr ' ' '\t' > "$work/configs.txt"
}

# db CONFIG COMMAND: the compile database of CONFIG, with one source file and one driver file
db() {
  mkdir -p "$work/build/$1"
  printf '[{"file": "/x/src/a.c", "command": "%s"}, {"file": "/x/driver/m.c", "command": "gcc"}]\n' "$2" \
    > "$work/build/$1/compile_commands.json"
}

expect() {
  local name=$1 want=$2 status=$3 got st
  shift 3
  cases=$((cases + 1))
  set +e
  got=$(cd "$work" && python3 -B "$here/check-flags.py" --configs configs.txt "$@" 2>&1)
  st=$?
  set -e
  if [ "$(tail -n 1 <<< "$got")" != "$want" ] || [ "$st" -ne "$status" ]; then
    echo "FAIL $name: got '$(tr '\n' ';' <<< "$got")' ($st)" >&2
    failed=$((failed + 1))
  fi
}

list "g gcc c2x"; db g "/usr/bin/gcc $W -std=c2x -c a.c"; expect gcc-ok "flags: 1 files, 0 missing" 0
db g "/usr/bin/gcc $W -std=gnu2x -c a.c"; expect gnu-extension "flags: 1 files, 1 missing" 1
list "c clang c23"; db c "/usr/bin/clang $W -std=c2x -c a.c"; expect clang-wrong-std "flags: 1 files, 1 missing" 1
db c "/usr/bin/clang ${W/-Wshadow /} -std=c23 -c a.c"; expect missing-warning "flags: 1 files, 1 missing" 1
list "g gcc c2x"; db g "/usr/bin/gcc $W -std=c2x -c a.c"; expect extra-missing "flags: 1 files, 1 missing" 1 --extra -Wswitch-enum
# The standard is the list's, whatever the compiler.
list "g gcc c23"; db g "/usr/bin/gcc $W -std=c23 -c a.c"; expect std-from-list "flags: 1 files, 0 missing" 0
list "g gcc c2x" "c clang c23"; db g "/usr/bin/gcc $W -std=c2x -c a.c"; db c "/usr/bin/clang $W -std=c23 -c a.c"
expect every-config "flags: 2 files, 0 missing" 0
list "g gcc c2x" "c clang c23"; db g "/usr/bin/gcc $W -std=c2x -c a.c"
expect config-without-db "flags: 1 files, 1 missing" 1
list "g gcc"; expect bad-list "configs.txt:1: want NAME<TAB>CC<TAB>STD" 1
list "# none"; expect no-configs "configs.txt: no configuration" 1
list "g gcc c2x"; mkdir -p "$work/build/g"; echo '[]' > "$work/build/g/compile_commands.json"
expect empty-input "flags: 0 files, 0 missing" 1

echo "test-check-flags: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
