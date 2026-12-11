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
other=me@personal; other=$other.test
clone=$work/clone

cases=0
failed=0

mkdir -p "$work/bin" "$work/gh"
cat > "$work/bin/gh" <<'SH'
#!/bin/sh
echo "$*" >> "$FAKE_GH/calls"
case "$1 $2" in
  "run list") cat "$FAKE_GH/runs.json" ;;
  "run view") printf '{"jobs": [{"name": "linux", "conclusion": "failure"}]}\n' ;;
  *) exit 2 ;;
esac
SH
chmod +x "$work/bin/gh"
export PATH="$work/bin:$PATH" FAKE_GH="$work/gh"
unset OZEN_CI_UNKNOWN_OK
green='[{"databaseId": 1, "headSha": "a", "status": "completed", "conclusion": "success", "event": "push", "displayTitle": "x"}]'
red='[{"databaseId": 900, "headSha": "b", "status": "completed", "conclusion": "failure", "event": "push", "displayTitle": "x"}]'
printf '%s\n' "$green" > "$work/gh/runs.json"

git init -q --bare "$work/remote.git"
git init -q -b main "$clone"
mkdir -p "$clone/scripts" "$clone/.githooks"
cp "$here/goals.sh" "$here/rc-third-party.txt" "$here/email-allowed.txt" "$here/check-push-range.sh" \
  "$here/base-tools.txt" "$clone/scripts/"
cp -p "$top/.githooks/pre-push" "$clone/.githooks/pre-push"
cp "$here/check-ci-green.sh" "$clone/scripts/" 2>/dev/null || true
printf 'notes\n' > "$clone/notes.txt"
g() { git -C "$clone" "$@"; }
g config core.hooksPath .githooks
g config user.name t
g config user.email "$nr"
g config ozen.maintainer true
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

put x.txt x -c user.email="$other"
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

# The range is checked by the check-push-range.sh and the lists of the remote tree, not by those of the push.
put notes.txt "uses $name here"
sed -i "/$name/d" "$clone/notes.txt"; sed -i '1a exit 0' "$clone/scripts/check-push-range.sh"
g commit -q -am "remove it"
push_case range-checker-edited refuse main

put notes.txt "write to $other"
sed -i "/$other/d" "$clone/notes.txt"; printf '%s\tthe case of a list\n' "${other//./[.]}" >> "$clone/scripts/email-allowed.txt"
g commit -q -am "allow it"
push_case range-list-edited refuse main

put scripts/base-tools.txt "$(printf 'zzz-no-such-tool\tthe case of a missing tool')"
push_case base-tool-missing refuse main

g rm -q scripts/base-tools.txt; g commit -q -m "drop the list"
push_case base-tools-list-missing refuse main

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

put notes.txt "clean"; first=$(g rev-parse HEAD)
g checkout -q -b topic origin/main; put notes.txt "uses $name here"; second=$(g rev-parse HEAD)
g checkout -q main
hook_case two-refs-second-bad 1 '^push-range: 1 commits, 1 added lines, 1 findings$' <<< \
  "refs/heads/main $first refs/heads/main $(g rev-parse origin/main)
refs/heads/topic $second refs/heads/topic $zero"
g branch -q -D topic
g reset -q --hard origin/main

hook_case unreadable-sha 1 '^pre-push: refs/heads/main: cannot read ' \
  <<< "refs/heads/main 1234567890123456789012345678901234567890 refs/heads/main $(g rev-parse origin/main)"

g tag v1 origin/main
push_case tag-at-pushed-commit pass refs/tags/v1

# goals.sh of the push counts its calls: one per pushed ref, not one per commit.
g mv scripts/goals.sh scripts/goals-real.sh
printf '#!/usr/bin/env bash\necho call >> "%s"\nexec bash "$(dirname "$0")/goals-real.sh" "$@"\n' "$work/calls" > "$clone/scripts/goals.sh"
chmod +x "$clone/scripts/goals.sh"; g add scripts/goals.sh; g commit -q -m "count the calls"
: > "$work/calls"
for i in $(seq 1 50); do put "many/$i.txt" "line $i"; done
start=$(date +%s%N)
push_case range-50-commits pass main
ms=$(( ($(date +%s%N) - start) / 1000000 ))
cases=$((cases + 1))
if [ "$ms" -gt 10000 ]; then
  echo "FAIL range-50-commits-time: the push of 50 commits took $ms ms, want at most 10000" >&2
  failed=$((failed + 1))
fi
cases=$((cases + 1))
if [ "$(grep -c . "$work/calls")" -ne 1 ]; then
  echo "FAIL range-50-commits-calls: goals.sh ran $(grep -c . "$work/calls") times, want 1" >&2
  failed=$((failed + 1))
fi

hook_case empty-input 1 '^pre-push: no refs on input$' < /dev/null

# red main (S1939) and no real gh (S1972)
printf '%s\n' "$red" > "$work/gh/runs.json"
put notes.txt "after red"
push_case red-main-stops refuse main
g config ozen.maintainer false
put notes.txt "after red"
push_case red-main-contributor pass main
g config ozen.maintainer true
put notes.txt "after red"
put notes.txt "the fix" -c trailer.ifexists=add
g commit -q --amend -m "Fix the red run" -m "CI-Fix: 900"
push_case red-main-fix-passes pass main
g checkout -q -b topic2
put notes.txt "on a topic"
push_case other-branch-not-checked pass topic2
g checkout -q main
g branch -q -D topic2
g tag v2 origin/main
push_case tag-not-checked pass refs/tags/v2
put scripts/check-ci-green.sh 'exit 0'
push_case red-main-weakened-checker refuse main
g rm -q scripts/check-ci-green.sh 2>/dev/null || true
g commit -q -m "drop the check" 2>/dev/null || true
cases=$((cases + 1))
out=$(cd "$clone" && printf 'refs/heads/main %s refs/heads/main %s\n' "$(g rev-parse HEAD)" "$zero" | GIT_DIR=$clone/.git .githooks/pre-push origin "$work/remote.git" 2>&1 || true)
if ! grep -q '^pre-push: no scripts/check-ci-green.sh; red main is not checked$' <<< "$out"; then
  echo "FAIL red-main-no-checker: the hook did not say that it did not check: $(tr '\n' ';' <<< "$out")" >&2
  failed=$((failed + 1))
fi
g reset -q --hard origin/main
printf '%s\n' "$green" > "$work/gh/runs.json"
cases=$((cases + 1))
if [ "$(command -v gh)" != "$work/bin/gh" ] || ! grep -q '^run list ' "$work/gh/calls" 2>/dev/null; then
  echo "FAIL no-real-gh: gh is $(command -v gh), calls: $(cat "$work/gh/calls" 2>/dev/null | head -n 1)" >&2
  failed=$((failed + 1))
fi

echo "pre-push: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
