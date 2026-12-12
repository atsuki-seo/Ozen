#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

cases=0
failed=0

mkdir -p "$work/bin"
cat > "$work/bin/npx" <<'FAKE'
#!/usr/bin/env bash
printf '%s|%s\n' "$PWD" "$*" >> "$FAKE_LOG"
echo "Written rules"
for p in $FAKE_WRITE; do echo generated > "$p"; echo "    $p"; done
FAKE
chmod +x "$work/bin/npx"

new_root() {
  local r
  r=$(mktemp -d "$work/root.XXXX")
  mkdir -p "$r/scripts" "$r/.rulesync/rules"
  cp "$here/rulesync.sh" "$r/scripts/rulesync.sh"
  printf 'node 24.22.2\nrulesync 43.4.2 npx\n' > "$r/toolchain.txt"
  printf 'CLAUDE.md\nAGENTS.md\n' > "$r/scripts/agent-outputs.txt"
  printf 'rule\n' > "$r/.rulesync/rules/overview.md"
  printf '%s\n' "$r"
}

check() {
  cases=$((cases + 1))
  if ! eval "$2"; then
    echo "FAIL $1: $2" >&2
    failed=$((failed + 1))
  fi
}

run() {
  local r=$1
  shift
  set +e
  (cd /tmp && PATH="$work/bin:$PATH" FAKE_LOG="$r/log" FAKE_WRITE="${FAKE_WRITE-CLAUDE.md AGENTS.md}" \
    "$r/scripts/rulesync.sh" "$@") > "$r/out" 2>&1
  status=$?
  set -e
}

r=$(new_root)
run "$r" generate --targets x
check runs-pinned "[ $status -eq 0 ] && [ \"\$(cat $r/log)\" = '$r|--yes rulesync@43.4.2 generate --targets x' ]"

r=$(new_root)
run "$r" generate --delete
check refuses-delete "[ $status -eq 2 ] && [ ! -e $r/log ]"

r=$(new_root)
: > "$r/scripts/agent-outputs.txt"
FAKE_WRITE="" run "$r" generate
check empty-input "[ $status -eq 1 ] && grep -q 'agent-outputs.txt' $r/out"

echo "rulesync: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
