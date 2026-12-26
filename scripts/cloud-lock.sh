#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

# Advisory lock on refs/heads/cloud-loop-lock. Fast-forward only.

set -euo pipefail

usage() { echo "usage: $0 acquire RUN_ID | release RUN_ID | status" >&2; exit 2; }

[ $# -ge 1 ] || usage
cmd=$1
shift
ref=refs/heads/cloud-loop-lock
stale_s=${OZEN_LOCK_STALE_S:-7200}
remote=${OZEN_LOCK_REMOTE:-origin}

now() { date -u +%s; }

lock_body() {
  git fetch -q "$remote_url" "$ref" 2>/dev/null || return 0
  git cat-file -e FETCH_HEAD:lock 2>/dev/null || return 0
  git show FETCH_HEAD:lock
}

push_lock() {
  local run=$1
  local tmp parent=""
  tmp=$(mktemp -d)
  if git fetch -q "$remote_url" "$ref" 2>/dev/null; then
    parent=$(git rev-parse FETCH_HEAD)
  fi
  git -C "$tmp" init -q -b cloud-loop-lock
  if [ -n "$parent" ]; then
    git -C "$tmp" fetch -q "$root_git" "$parent"
    git -C "$tmp" checkout -q -B cloud-loop-lock FETCH_HEAD
  fi
  printf 'run=%s\nts=%s\n' "$run" "$(now)" > "$tmp/lock"
  git -C "$tmp" add lock
  git -C "$tmp" -c user.name=ozen-cloud-loop -c user.email=cloud-loop@example.invalid commit -q -m "lock $run"
  git -C "$tmp" push -q "$remote_url" "HEAD:$ref"
  rm -rf "$tmp"
}

root_git=$(git rev-parse --absolute-git-dir)
remote_url=$(git remote get-url "$remote")

case "$cmd" in
  status)
    body=$(lock_body || true)
    if [ -z "$body" ]; then
      echo "lock: free"
      exit 0
    fi
    printf 'lock: %s\n' "$(tr '\n' ' ' <<< "$body")"
    ;;
  acquire)
    [ $# -eq 1 ] || usage
    run=$1
    body=$(lock_body || true)
    if [ -n "$body" ]; then
      holder=$(sed -n 's/^run=//p' <<< "$body")
      ts=$(sed -n 's/^ts=//p' <<< "$body")
      if [ "$holder" = "$run" ]; then
        echo "lock: held by $run"
        exit 0
      fi
      if [ "$holder" != free ] && [ -n "$ts" ] && [ $(( $(now) - ts )) -lt "$stale_s" ]; then
        echo "lock: held by $holder"
        exit 1
      fi
    fi
    if ! push_lock "$run"; then
      body=$(lock_body || true)
      holder=$(sed -n 's/^run=//p' <<< "$body")
      echo "lock: lost to ${holder:-unknown}"
      exit 1
    fi
    body=$(lock_body || true)
    holder=$(sed -n 's/^run=//p' <<< "$body")
    if [ "$holder" != "$run" ]; then
      echo "lock: lost to ${holder:-unknown}"
      exit 1
    fi
    echo "lock: acquired $run"
    ;;
  release)
    [ $# -eq 1 ] || usage
    run=$1
    body=$(lock_body || true)
    holder=$(sed -n 's/^run=//p' <<< "$body")
    if [ "$holder" != "$run" ]; then
      echo "lock: not held by $run"
      exit 1
    fi
    push_lock free
    echo "lock: released $run"
    ;;
  *) usage ;;
esac
