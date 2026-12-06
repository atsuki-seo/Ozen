#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
top=$(cd "$here/.." && pwd)
mkdir -p "$top/build"
work=$(mktemp -d "$top/build/test-pre-push.XXXX")
trap 'rm -rf "$work"' EXIT

nr=146819854+atsuki-seo@users.noreply.github.com
export HOME="$work/home" GIT_CONFIG_NOSYSTEM=1
mkdir -p "$HOME"
name=$(sed -n '1s/\\b//gp' "$here/rc-third-party.txt")
zero=0000000000000000000000000000000000000000
clone=$work/clone

cases=0
failed=0

git init -q --bare "$work/remote.git"
git init -q -b main "$clone"
mkdir -p "$clone/scripts" "$clone/.githooks"
cp "$here/goals.sh" "$here/rc-third-party.txt" "$here/email-allowed.txt" "$here/check-push-range.sh" "$clone/scripts/"
cp -p "$top/.githooks/pre-push" "$clone/.githooks/pre-push"
printf 'notes\n' > "$clone/notes.txt"
g() { git -C "$clone" "$@"; }
g config core.hooksPath .githooks
g config user.name t
g config user.email "$nr"
g remote add origin "$work/remote.git"
g add -A
g commit -q -m base

remote_refs() { git -C "$work/remote.git" for-each-ref --format='%(refname) %(objectname)'; }

# Appends TEXT to FILE of the clone and commits it: put FILE TEXT [git commit options]
put() {
  local f=$1 text=$2
  shift 2
  mkdir -p "$(dirname "$clone/$f")"
  printf '%s\n' "$text" >> "$clone/$f"
  g add "$f"
  g "$@" commit -q -m "change $f"
}

# push_case NAME pass|refuse PUSH-ARGS...: a push through the hook; afterwards the clone is back at origin/main.
push_case() {
  local name=$1 want=$2 before st
  shift 2
  cases=$((cases + 1))
  before=$(remote_refs)
  set +e
  g push -q origin "$@" >/dev/null 2>&1
  st=$?
  set -e
  if [ "$want" = pass ] && { [ "$st" -ne 0 ] || [ "$(remote_refs)" = "$before" ]; }; then
    echo "FAIL $name: the push was refused" >&2
    failed=$((failed + 1))
  elif [ "$want" = refuse ] && { [ "$st" -eq 0 ] || [ "$(remote_refs)" != "$before" ]; }; then
    echo "FAIL $name: the push went through" >&2
    failed=$((failed + 1))
  fi
  g checkout -q -f main
  g reset -q --hard origin/main
}

# hook_case NAME STATUS LINE-REGEX: runs the hook on the lines of standard input.
hook_case() {
  local name=$1 want_status=$2 want_line=$3 out st
  cases=$((cases + 1))
  set +e
  out=$(cd "$clone" && .githooks/pre-push origin "$work/remote.git" 2>&1)
  st=$?
  set -e
  if [ "$st" -ne "$want_status" ] || ! grep -qE -- "$want_line" <<< "$out"; then
    echo "FAIL $name: status $st (want $want_status), want a line /$want_line/ in:" >&2
    sed 's/^/  /' <<< "$out" >&2
    failed=$((failed + 1))
  fi
}

push_case noreply-push pass main

put x.txt x -c user.email=someone@example.org
push_case other-address-push refuse main

put notes.txt "$name"
push_case third-party-push refuse main

# E10: a violation committed and fixed in the working tree only, or removed by a later commit.
put notes.txt "uses $name here"
sed -i "/$name/d" "$clone/notes.txt"
push_case escape-e10-worktree refuse main

put notes.txt "uses $name here"
sed -i "/$name/d" "$clone/notes.txt"; g commit -q -am "remove it"
push_case escape-e10-removed refuse main

# A pattern added to the list makes a line of an earlier push a violation; the added lines of the range
# do not show it, the tip of the push does.
put notes.txt "Zyxwv here"
push_case old-line-pushed pass main
put scripts/rc-third-party.txt '\bZyxwv\b'
sed -i '/Zyxwv/d' "$clone/notes.txt"
push_case new-pattern-worktree-fix refuse main

put scripts/rc-third-party.txt '\bZyxwv\b'
sed -i '/Zyxwv/d' "$clone/notes.txt"; g add notes.txt
push_case staged-fix refuse main

put scripts/rc-third-party.txt '\bZyxwv\b'
sed -i 's/want_grep0 "matches"/pass "matches"; : /' "$clone/scripts/goals.sh"
push_case goals-edited refuse main

g checkout -q -b topic
put notes.txt "uses $name here"
sed -i "/$name/d" "$clone/notes.txt"; g commit -q -am "remove it"
push_case new-branch refuse topic
g branch -q -D topic

put notes.txt "clean"
hook_case unknown-remote-sha 0 '^push-range: 1 commits, ' \
  <<< "refs/heads/main $(g rev-parse HEAD) refs/heads/main 1234567890123456789012345678901234567890"
g reset -q --hard origin/main

put notes.txt "uses $name here"
hook_case delete-ref 0 '^$' <<< "(delete) $zero refs/heads/gone $(g rev-parse HEAD)"
g reset -q --hard origin/main

g tag v1 origin/main
push_case tag-at-pushed-commit pass refs/tags/v1

for i in $(seq 1 50); do put "many/$i.txt" "line $i"; done
start=$(date +%s%N)
push_case range-50-commits pass main
ms=$(( ($(date +%s%N) - start) / 1000000 ))
cases=$((cases + 1))
if [ "$ms" -gt 10000 ]; then
  echo "FAIL range-50-commits-time: the push of 50 commits took $ms ms, want at most 10000" >&2
  failed=$((failed + 1))
fi

hook_case empty-input 1 '^pre-push: no refs on input$' < /dev/null

echo "pre-push: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
