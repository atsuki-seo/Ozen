#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
export HOME="$work/home" GIT_CONFIG_NOSYSTEM=1
mkdir -p "$HOME"

nr=146819854+atsuki-seo@users.noreply.github.com
name=$(sed -n '1s/\\b//gp' "$here/rc-third-party.txt")
other=me@personal; other=$other.test
cases=0
failed=0

new_repo() {
  local r
  r=$(mktemp -d "$work/repo.XXXX")
  git -C "$r" init -q -b main
  git -C "$r" config user.name t
  git -C "$r" config user.email "$nr"
  printf 'base\n' > "$r/notes.txt"
  git -C "$r" add notes.txt
  git -C "$r" commit -q -m base
  printf '%s\n' "$r"
}

# Appends TEXT to FILE and commits it: commit REPO FILE TEXT [MESSAGE]
commit() {
  local r=$1 f=$2 text=$3 msg=${4:-change}
  mkdir -p "$(dirname "$r/$f")"
  printf '%s\n' "$text" >> "$r/$f"
  git -C "$r" add "$f"
  git -C "$r" commit -q -m "$msg"
}

# expect NAME REPO STATUS LINE-REGEX RANGE...
expect() {
  local name=$1 r=$2 want_status=$3 want_line=$4 out st
  shift 4
  cases=$((cases + 1))
  set +e
  out=$(cd "$r" && "$here/check-push-range.sh" "$@" 2>&1)
  st=$?
  set -e
  if [ "$st" -ne "$want_status" ] || ! grep -qE -- "$want_line" <<< "$out"; then
    echo "FAIL $name: status $st (want $want_status), want a line /$want_line/ in:" >&2
    sed 's/^/  /' <<< "$out" >&2
    failed=$((failed + 1))
  fi
}

r=$(new_repo)
expect empty-input "$r" 2 '^usage: '

r=$(new_repo); commit "$r" notes.txt hello
expect clean "$r" 0 '^push-range: 1 commits, 1 added lines, 0 findings$' HEAD~1..HEAD

r=$(new_repo)
expect empty-range "$r" 1 '^push-range: 0 commits, 0 added lines, 0 findings$' HEAD..HEAD

r=$(new_repo)
expect bad-range "$r" 2 '^push-range: ' no-such-ref..HEAD

r=$(new_repo); commit "$r" notes.txt "uses $name here"
expect pattern "$r" 1 "^[0-9a-f]+ notes.txt: a third-party name: uses $name here\$" HEAD~1..HEAD

r=$(new_repo); commit "$r" notes.txt "uses ${name^^} here"
expect pattern-upper-case "$r" 1 "^[0-9a-f]+ notes.txt: a third-party name: uses ${name^^} here\$" HEAD~1..HEAD

r=$(new_repo); commit "$r" notes.txt "uses $name here"; commit "$r" notes.txt "more"
sed -i "/$name/d" "$r/notes.txt"; git -C "$r" commit -q -am "remove it"
expect removed-later "$r" 1 "^push-range: 3 commits, 2 added lines, 1 findings\$" HEAD~3..HEAD

r=$(new_repo); commit "$r" notes.txt "write to $other"
expect address "$r" 1 "^[0-9a-f]+ notes.txt: an address that no line allows: $other\$" HEAD~1..HEAD

r=$(new_repo); commit "$r" notes.txt "write to t@example.org"
expect address-allowed "$r" 0 '^push-range: 1 commits, 1 added lines, 0 findings$' HEAD~1..HEAD

r=$(new_repo); commit "$r" notes.txt "write to t@example.org or noreply@github.com and wait" "ask t@example.org or me"
expect address-in-text "$r" 0 '^push-range: 1 commits, 1 added lines, 0 findings$' HEAD~1..HEAD

r=$(new_repo); commit "$r" notes.txt "write to t@example.org and $other"
expect address-after-allowed "$r" 1 "^[0-9a-f]+ notes.txt: an address that no line allows: $other\$" HEAD~1..HEAD

longer=t@example.org; longer=$longer.personal.test
r=$(new_repo); commit "$r" notes.txt "write to $longer"
expect address-allowed-prefix "$r" 1 "^[0-9a-f]+ notes.txt: an address that no line allows: $longer\$" HEAD~1..HEAD

copy=$(mktemp -d "$work/copy.XXXX")
cp "$here/check-push-range.sh" "$here/rc-third-party.txt" "$here/email-allowed.txt" "$copy/"
printf '(broken\ta line that is no regular expression\n' >> "$copy/email-allowed.txt"
r=$(new_repo); commit "$r" notes.txt "write to $other"
cases=$((cases + 1))
set +e
out=$(cd "$r" && "$copy/check-push-range.sh" HEAD~1..HEAD 2>&1)
st=$?
set -e
if [ "$st" -ne 2 ] || ! grep -qE 'email-allowed.txt:[0-9]+: not an extended regular expression$' <<< "$out"; then
  echo "FAIL email-list-bad-regex: status $st (want 2) in: $out" >&2
  failed=$((failed + 1))
fi

r=$(new_repo)
git -C "$r" checkout -q -b side; commit "$r" side.txt "uses $name here"; side=$(git -C "$r" rev-parse HEAD)
git -C "$r" checkout -q main; commit "$r" main.txt "main"
git -C "$r" merge -q --no-ff -m merge side
expect merge-first-parent "$r" 1 "^$(git -C "$r" rev-parse --short HEAD) side.txt: a third-party name: " "$side..HEAD"

r=$(new_repo)
mkdir -p "$r/scripts"; printf '%s\n' "$name" > "$r/scripts/rc-third-party.txt"
printf '%s\tthe case of a list\n' "$other" > "$r/scripts/email-allowed.txt"
git -C "$r" add scripts; git -C "$r" commit -q -m lists
expect list-files-left-out "$r" 0 '^push-range: 1 commits, 0 added lines, 0 findings$' HEAD~1..HEAD

r=$(new_repo); commit "$r" notes.txt hello "write to $other"
expect message-address "$r" 1 "^[0-9a-f]+ message: an address that no line allows: $other\$" HEAD~1..HEAD

r=$(new_repo); commit "$r" notes.txt hello "$(printf 'change\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>')"
expect message-co-author "$r" 0 '^push-range: 1 commits, 1 added lines, 0 findings$' HEAD~1..HEAD

r=$(new_repo); git -C "$r" checkout -q -b topic; commit "$r" notes.txt "uses $name here"
git -C "$r" update-ref refs/remotes/origin/main main
expect not-remotes "$r" 1 '^push-range: 1 commits, 1 added lines, 1 findings$' topic --not --remotes

echo "test-check-push-range: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
