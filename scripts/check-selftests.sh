#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

usage() {
  echo "usage: $0 [--root DIR] [--no-run] [--job JOB] [--fast CHECKER...]" >&2
  exit 2
}

root=""
run=1
job=""
fast=0
declare -A staged=()
while [ $# -gt 0 ]; do
  case "$1" in
    --root) [ $# -ge 2 ] || usage; root="$2"; shift 2 ;;
    --no-run) run=0; shift ;;
    --job) [ $# -ge 2 ] || usage; job="$2"; shift 2 ;;
    --fast) fast=1; shift; while [ $# -gt 0 ]; do staged[$1]=1; shift; done ;;
    *) usage ;;
  esac
done
if [ -z "$root" ]; then
  root=$(git rev-parse --show-toplevel)
fi
cd "$root" || exit 2

list=scripts/selftests.txt
exceptions=scripts/selftest-exceptions.txt
dirs="scripts tools bindings renderers/tools tests/samples tests/props .githooks"

declare -A test_of=() job_of=() tools_of=() fast_of=() known_jobs=() mode_of=() cover_exc=() empty_exc=()
if [ -f "$list" ]; then
  while read -r script cmd; do
    case "$script" in ''|'#'*) continue ;; esac
    case "$cmd" in
      !*) tools_of[$script]=${cmd%% *}; tools_of[$script]=${tools_of[$script]#!}; cmd=${cmd#* } ;;
    esac
    case "$cmd" in
      @*) job_of[$script]=${cmd%% *}; job_of[$script]=${job_of[$script]#@}; cmd=${cmd#* } ;;
    esac
    case "$cmd" in
      'fast '*) fast_of[$script]=1; cmd=${cmd#fast } ;;
    esac
    test_of[$script]=$cmd
  done < "$list"
fi

runs() {
  case "$1" in
    ozen-release) [ -f build/core-gcc-release/ozen ]; return ;;
    ozen-wasm) [ -f build/core-wasm/ozen_bridge.js ]; return ;;
  esac
  command -v "$1" >/dev/null 2>&1 || return 1
  local flag
  for flag in --version -version -v; do
    "$1" "$flag" > /dev/null 2>&1 < /dev/null && return 0
  done
  return 1
}
if [ -f ci/jobs.txt ]; then
  while read -r j _; do
    [ -n "$j" ] && known_jobs[$j]=1
  done < ci/jobs.txt
fi
while read -r mode _ _ path; do
  mode_of[$path]=$mode
done < <(git ls-files -s)

runnable() {
  local base=${1##*/}
  case "$base" in
    test-*|test_*|*.test.mjs|__init__.py) return 1 ;;
  esac
  case "$1" in
    *.sh|*.py|*.mjs) return 0 ;;
  esac
  [ "${mode_of[$1]}" = 100755 ]
}

in_dirs() {
  local d
  for d in $dirs; do
    case "$1" in "$d"/*) return 0 ;; esac
  done
  return 1
}

has_empty_input() {
  grep -qE '(^|[^[:alnum:]_-]|test_)empty[-_]input([^[:alnum:]_-]|$)' "$1"
}

failed=0
excused=0
if [ -z "$job" ] && [ "$fast" -eq 0 ] && [ -f "$exceptions" ]; then
  n=0
  while read -r kind path reason words; do
    n=$((n + 1))
    case "$kind" in ''|'#'*) continue ;; esac
    if [ -z "${mode_of[$path]:-}" ]; then
      echo "$exceptions:$n: $path is not a tracked file" >&2
      failed=$((failed + 1))
      continue
    fi
    read -ra why <<< "$words"
    if [ "${#why[@]}" -lt 3 ]; then
      echo "$exceptions:$n: want KIND PATH REASON and at least 3 words that say why" >&2
      failed=$((failed + 1))
      continue
    fi
    case "$kind:$reason" in
      coverage:library|coverage:helper|coverage:build|coverage:test)
        if [ -n "${test_of[$path]:-}" ]; then
          echo "stale: $exceptions:$n: $path has a line in $list" >&2
          failed=$((failed + 1))
        elif ! in_dirs "$path" || ! runnable "$path"; then
          echo "stale: $exceptions:$n: $path is not a runnable file of the self-tests' folders" >&2
          failed=$((failed + 1))
        else
          cover_exc[$path]=1
        fi ;;
      empty-input:no-input|empty-input:frozen)
        if has_empty_input "$path"; then
          echo "stale: $exceptions:$n: $path has an empty-input case" >&2
          failed=$((failed + 1))
        else
          empty_exc[$path]=$n
        fi ;;
      *) echo "$exceptions:$n: unknown kind or reason: $kind $reason" >&2; failed=$((failed + 1)) ;;
    esac
  done < "$exceptions"
fi

declare -A all=()
if [ -z "$job" ] && [ "$fast" -eq 0 ]; then
  while IFS= read -r f; do
    runnable "$f" || continue
    if [ -n "${cover_exc[$f]:-}" ]; then
      excused=$((excused + 1))
    else
      all[$f]=1
    fi
  done < <(git ls-files -- $dirs)
fi
for f in "${!test_of[@]}"; do
  [ "$fast" -eq 0 ] || { [ -n "${fast_of[$f]:-}" ] && [ -n "${staged[$f]:-}" ]; } || continue
  all[$f]=1
done

test_files() {
  local t p
  for t in $1; do
    if [ -n "${mode_of[$t]:-}" ]; then
      echo "$t"
    elif [[ "$t" =~ ^[A-Za-z_]+(\.[A-Za-z_0-9]+)+$ ]]; then
      p=${t//./\/}
      while :; do
        [ -n "${mode_of[$p.py]:-}" ] && { echo "$p.py"; break; }
        [ "$p" != "${p%/*}" ] || break
        p=${p%/*}
      done
    fi
  done
}

no_empty=0
if [ -z "$job" ] && [ "$fast" -eq 0 ]; then
  declare -A seen=()
  for f in $(printf '%s\n' "${!test_of[@]}" | sort); do
    for t in $(test_files "${test_of[$f]}"); do
      [ -z "${seen[$t]:-}" ] || continue
      seen[$t]=1
      [ -z "${empty_exc[$t]:-}" ] || { excused=$((excused + 1)); continue; }
      if ! has_empty_input "$t"; then
        echo "without empty-input: $t" >&2
        no_empty=$((no_empty + 1))
      fi
    done
  done
  for t in "${!empty_exc[@]}"; do
    [ -z "${seen[$t]:-}" ] || continue
    echo "stale: $exceptions:${empty_exc[$t]}: $t is not the test of a line of $list" >&2
    failed=$((failed + 1))
  done
fi

scripts=0
without=0
skipped=0
if [ -n "$job" ] && [ -z "${known_jobs[$job]:-}" ]; then
  echo "unknown CI job: $job (not in ci/jobs.txt)" >&2
  failed=$((failed + 1))
fi
for f in $(printf '%s\n' "${!all[@]}" | sort); do
  on=${job_of[$f]:-}
  [ "$on" = "$job" ] || [ -z "$job" ] || continue
  scripts=$((scripts + 1))
  cmd=${test_of[$f]:-}
  if [ ! -e "$f" ]; then
    echo "listed but missing: $f" >&2
    failed=$((failed + 1))
    continue
  fi
  if [ -z "$cmd" ]; then
    echo "without test: $f" >&2
    without=$((without + 1))
    continue
  fi
  first=${cmd%% *}
  if [ "$first" = "${first%/*}" ] || [ -e "$first" ]; then
    :
  else
    echo "test missing: $f -> $first" >&2
    without=$((without + 1))
    continue
  fi
  if [ -z "$job" ] && [ -n "${mode_of[$first]:-}" ] && [ "${mode_of[$first]}" != 100755 ]; then
    echo "not executable: $f -> $first" >&2
    failed=$((failed + 1))
    continue
  fi
  if [ -n "$on" ] && [ -z "$job" ]; then
    if [ -z "${known_jobs[$on]:-}" ]; then
      echo "unknown CI job: $f -> @$on (not in ci/jobs.txt)" >&2
      failed=$((failed + 1))
    elif ! grep -qE "check-selftests\.sh --job $on( |\$)" .github/workflows/ci.yml 2>/dev/null; then
      echo "not run in CI: $f -> @$on (ci.yml has no check-selftests.sh --job $on)" >&2
      failed=$((failed + 1))
    fi
    continue
  fi
  [ "$run" -eq 1 ] || continue
  missing_tool=""
  for t in ${tools_of[$f]:+${tools_of[$f]//,/ }}; do
    runs "$t" || { missing_tool=$t; break; }
  done
  if [ -n "$missing_tool" ]; then
    echo "skip: $f (need $missing_tool)" >&2
    skipped=$((skipped + 1))
    continue
  fi
  if ! out=$(env -u GIT_DIR -u GIT_WORK_TREE -u GIT_INDEX_FILE bash -c "$cmd" 2>&1); then
    echo "failed: $f -> $cmd" >&2
    tail -n 5 <<< "$out" >&2
    failed=$((failed + 1))
  fi
done

echo "selftests: $scripts scripts, $without without test, $no_empty without empty-input, $excused excused, $failed failed, $skipped skipped"
{ [ "$scripts" -ge 1 ] || [ "$fast" -eq 1 ]; } && [ "$without" -eq 0 ] && [ "$no_empty" -eq 0 ] && [ "$failed" -eq 0 ] &&
  { [ "$skipped" -eq 0 ] || [ "${GITHUB_ACTIONS:-}" != true ] || [ "${OZEN_CI_SKIPS_OK:-}" = 1 ]; }
