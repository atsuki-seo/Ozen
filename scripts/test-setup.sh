#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

cases=0
failed=0

fake="$work/bin"
mkdir -p "$fake"
for t in gcc cmake node python3 xcodebuild; do
  cat > "$fake/$t" <<'FAKE'
#!/usr/bin/env bash
v=$(printenv "FAKE_$(basename "$0" | tr a-z A-Z)")
[ -n "$v" ] || exit 127
case "$(basename "$0")" in
  gcc) echo "$v" ;;
  cmake) echo "cmake version $v" ;;
  node) echo "v$v" ;;
  python3) echo "$v" ;;
  xcodebuild) echo "Xcode $v" ;;
esac
FAKE
  chmod +x "$fake/$t"
done
printf '#!/usr/bin/env bash\necho Linux\n' > "$fake/uname"
chmod +x "$fake/uname"

new_root() {
  local r
  r=$(mktemp -d "$work/root.XXXX")
  mkdir -p "$r/scripts"
  cp "$here/setup.sh" "$here/check-tools.sh" "$r/scripts/"
  printf '#!/usr/bin/env bash\ncd "$(dirname "$0")/.." || exit 2\nprintf "rules\\n" > AGENTS.md\n' > "$r/scripts/rulesync.sh"
  chmod +x "$r/scripts/rulesync.sh"
  printf 'AGENTS.md\n' > "$r/scripts/agent-outputs.txt"
  cat > "$r/toolchain.txt" <<'TC'
gcc 13.3.0
cmake 3.28.3
node 24.22.2
rulesync 43.4.2 npx
python3 3.12.3
emcc 6.0.13
xcode 26.6 macos
ndk 30.0.1 ci
TC
  git -C "$r" init -q
  printf '%s\n' "$r"
}

run() {
  set +e
  out=$(cd /tmp && PATH="$fake:$PATH" EMSDK=/nonexistent FAKE_GCC="${FAKE_GCC-13.3.0}" FAKE_CMAKE=3.28.3 \
    FAKE_NODE="${FAKE_NODE-24.22.2}" FAKE_PYTHON3=3.12.3 FAKE_XCODEBUILD= "$1/scripts/setup.sh" 2>&1)
  status=$?
  set -e
}

check() {
  cases=$((cases + 1))
  if ! eval "$2"; then
    echo "FAIL $1: $2; output: $(tr '\n' ';' <<< "$out") status $status" >&2
    failed=$((failed + 1))
  fi
}

has() { grep -qxF -- "$1" <<< "$out"; }

r=$(new_root)
run "$r"
check clean "has 'ok gcc 13.3.0' && has 'ok node 24.22.2' && has 'tier: contributor' && [ $status -eq 0 ] && [ \"\$(git -C $r config --local core.hooksPath)\" = .githooks ]"

r=$(new_root)
FAKE_NODE= run "$r"
check node-missing "has 'missing node want 24.22.2' && [ $status -eq 1 ]"

r=$(new_root)
: > "$r/toolchain.txt"
run "$r"
check empty-input "[ $status -eq 1 ]"

echo "setup: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
