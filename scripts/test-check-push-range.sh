#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
export HOME="$work/home" GIT_CONFIG_NOSYSTEM=1
mkdir -p "$HOME"

nr=146819854+atsuki-seo@users.noreply.github.com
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

# commit REPO TEXT [MESSAGE]: appends TEXT to notes.txt and commits it.
commit() {
  printf '%s\n' "$2" >> "$1/notes.txt"
  git -C "$1" add notes.txt
  git -C "$1" commit -q -m "${3:-change}"
}

# with_personal PATTERN...: a copy of the checker and its lists whose personal-patterns.txt holds each PATTERN.
with_personal() {
  local d p
  d=$(mktemp -d "$work/checker.XXXX")
  cp "$here/check-push-range.sh" "$here/rc-third-party.txt" "$here/email-allowed.txt" "$d/"
  printf '# REGEX<TAB>REASON\n' > "$d/personal-patterns.txt"
  for p in "$@"; do printf '%s\tthe fixture folder\n' "$p" >> "$d/personal-patterns.txt"; done
  printf '%s\n' "$d/check-push-range.sh"
}
checker=$here/check-push-range.sh

# expect NAME REPO STATUS LINE-REGEX RANGE...: runs $checker.
expect() {
  local name=$1 r=$2 want_status=$3 want_line=$4 out st
  shift 4
  cases=$((cases + 1))
  set +e
  out=$(cd "$r" && "$checker" "$@" 2>&1)
  st=$?
  set -e
  if [ "$st" -ne "$want_status" ] || ! grep -qE -- "$want_line" <<< "$out"; then
    echo "FAIL $name: status $st (want $want_status), want a line /$want_line/ in:" >&2
    sed 's/^/  /' <<< "$out" >&2
    failed=$((failed + 1))
  fi
}

r=$(new_repo); commit "$r" hello
expect clean "$r" 0 '^push-range: 1 commits, 1 added lines, 0 findings$' HEAD~1..HEAD

r=$(new_repo); commit "$r" "write to $other"
expect address "$r" 1 "^[0-9a-f]+ notes.txt: an address that no line allows: $other\$" HEAD~1..HEAD

personal=/fixture-hom; personal=${personal}e/someone
checker=$(with_personal '/fixture-hom[e]/' 'fixture-revie[w]')
r=$(new_repo); commit "$r" "read $personal/notes"
expect personal-line "$r" 1 "^[0-9a-f]+ notes.txt: a personal path: read $personal/notes\$" HEAD~1..HEAD
r=$(new_repo); commit "$r" hello "copied from $personal"
expect personal-message "$r" 1 "^[0-9a-f]+ message: a personal path: copied from $personal\$" HEAD~1..HEAD
r=$(new_repo); commit "$r" "G-X"$'\t'"lint"$'\t'"cat $personal/x"
expect personal-after-tab "$r" 1 "^[0-9a-f]+ notes.txt: a personal path: G-X"$'\t'"lint"$'\t'"cat $personal/x\$" HEAD~1..HEAD
r=$(new_repo); commit "$r" "G-X"$'\t'"lint"$'\t'"mail $other"
expect address-after-tab "$r" 1 "^[0-9a-f]+ notes.txt: an address that no line allows: $other\$" HEAD~1..HEAD
checker=$(with_personal)
r=$(new_repo); commit "$r" hello
expect personal-empty-list "$r" 2 '^push-range: .*/personal-patterns.txt: no pattern$' HEAD~1..HEAD
checker=$(with_personal '/fixture-hom.*/')
expect personal-outside-subset "$r" 2 '^push-range: .*/personal-patterns.txt:2: not literal characters and bracket expressions$' HEAD~1..HEAD
checker=$here/check-push-range.sh

r=$(new_repo)
expect empty-input "$r" 2 '^usage: '

echo "test-check-push-range: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
