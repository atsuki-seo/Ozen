#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

if [ $# -ne 1 ]; then
  echo "usage: $0 RANGE | --since-success | --lint" >&2
  exit 2
fi
root=$(git rev-parse --show-toplevel)
cd "$root"
list=scripts/red-first-exceptions.txt
head=$(git rev-parse HEAD)

table=tests/cli/flag-cases.tsv

expectation_kind() {
  case "$1" in
    "$table":*) echo table ;;
    tests/golden/*.out) echo core-golden ;;
    samples/*/expect.yaml) echo sample ;;
    renderers/test/*.test.mjs) echo rtest ;;
    tests/cli/*.sh) echo cli ;;
    tests/props/*.py) echo prop ;;
  esac
}

added_expectations() {
  local f
  while IFS= read -r f; do
    [ -n "$f" ] && [ -n "$(expectation_kind "$f")" ] && printf '%s\n' "$f"
  done < <(git diff-tree --no-commit-id --name-only --diff-filter=A -M -r --root "$1")
  added_lines "$1"
  return 0
}

# A line is new when the parent's table has no equal line, so a moved line is not new; an n/a line is no case.
added_lines() {
  [ -n "$(git diff-tree --no-commit-id --name-only -r --root "$1" -- "$table")" ] || return 0
  git show "$1:$table" 2>/dev/null |
    grep -vxF -f <(git show "$1^:$table" 2>/dev/null) |
    awk -F '\t' -v table="$table" 'NF && $1 !~ /^#/ && $3 !~ /^n\/a/ && !seen[$0]++ { print table ":" $0 }' || true
}

present_at() {
  case "$(expectation_kind "$2")" in
    table) grep -qxF -- "${2#"$table:"}" <(git show "$1:$table" 2>/dev/null) ;;
    *) git cat-file -e "$1:$2" 2>/dev/null ;;
  esac
}

shown() { printf '%s' "${1//$'\t'/ }"; }

merged_tags() {
  git tag --merged HEAD --list 'v*' --sort=-v:refname
}

files=0
lines=0
refused=0
stale=0
excused=()
check_list() {
  local n=0 line sha tag="" words tags
  local -A seen=()
  [ -f "$list" ] || return 0
  files=1
  mapfile -t tags < <(comm -23 <(merged_tags | sort) <(git tag --points-at HEAD --list 'v*' | sort) | sort -rV)
  [ ${#tags[@]} -eq 0 ] || tag=${tags[0]}
  local form='^([0-9a-f]{40}) cannot fail first because (.+)$'
  while IFS= read -r line || [ -n "$line" ]; do
    n=$((n + 1))
    case "$line" in ''|'#'*) continue ;; esac
    lines=$((lines + 1))
    words=()
    [[ $line =~ $form ]] && read -ra words <<< "${BASH_REMATCH[2]}"
    if [ ${#words[@]} -lt 6 ]; then
      echo "$list:$n: want SHA cannot fail first because REASON (40 hexadecimal digits, 6 words or more)"
      refused=$((refused + 1))
      continue
    fi
    sha=${BASH_REMATCH[1]}
    if ! git rev-parse --verify --quiet "$sha^{commit}" >/dev/null; then
      echo "$list:$n: no commit $sha"
      refused=$((refused + 1))
    elif ! git merge-base --is-ancestor "$sha" HEAD; then
      echo "$list:$n: not in HEAD's history: $sha"
      refused=$((refused + 1))
    elif [ -n "${seen[$sha]:-}" ]; then
      echo "$list:$n: $sha written twice (line ${seen[$sha]})"
      refused=$((refused + 1))
    else
      seen[$sha]=$n
      excused+=("$sha")
      if [ -n "$tag" ] && git merge-base --is-ancestor "$sha" "$tag"; then
        echo "stale: $list:$n: $sha is an ancestor of $tag"
        stale=$((stale + 1))
      elif [ -z "$(added_expectations "$sha")" ]; then
        echo "stale: $list:$n: $sha adds no expectation"
        stale=$((stale + 1))
      fi
    fi
  done < "$list"
}

check_list
if [ "$1" = --lint ]; then
  [ "$files" -eq 1 ] || echo "$list: no such file"
  echo "red-first-exceptions: $files files, $lines lines, $refused refused, $stale stale"
  [ "$files" -eq 1 ] && [ "$refused" -eq 0 ] && [ "$stale" -eq 0 ]
  exit
fi

# A tag is made after its commit's run is green, so the range starts at the newer of the two.
if [ "$1" = --since-success ]; then
  runs=$(gh run list --workflow ci.yml --branch main --event push --status success --limit 100 --json headSha --jq '.[].headSha') || {
    echo "red-first: gh run list failed"
    exit 2
  }
  start=""
  while IFS= read -r run; do
    [ -n "$run" ] && [ "$run" != "$head" ] || continue
    if git merge-base --is-ancestor "$run" HEAD 2>/dev/null; then
      start=$run
      break
    fi
  done <<< "$runs"
  while IFS= read -r t; do
    t=$(git rev-parse "$t^{commit}")
    [ "$t" != "$head" ] || continue
    if [ -z "$start" ] || git merge-base --is-ancestor "$start" "$t"; then
      start=$t
    fi
    break
  done < <(merged_tags)
  if [ -z "$start" ]; then
    echo "red-first: no successful ci.yml run on main and no v* tag before HEAD"
    exit 1
  fi
  range=$start..HEAD
else
  range=$1
fi

is_excused() {
  local e
  for e in "${excused[@]+"${excused[@]}"}"; do
    [ "$e" = "$1" ] && return 0
  done
  return 1
}

built=""
build_once() {
  local what=$1
  case " $built " in *" $what "*) return 0 ;; esac
  case "$what" in
    core) scripts/build-core.sh --only core-gcc-release >/dev/null 2>&1 || exit 3 ;;
  esac
  built="$built $what"
}

# tests/samples/check.py takes a folder of samples and no selection, so the new sample runs alone in a copy.
run_one() {
  local kind=$1 path=$2 name
  case "$kind" in
    core-golden)
      name=${path#tests/golden/}
      name=${name%/expected.out}
      build_once core && scripts/run-golden.sh build/core-gcc-release/ozen tests/golden --only "${name%.out}" >/dev/null 2>&1 ;;
    sample)
      name=${path#samples/}
      name=${name%%/*}
      rm -rf "$tmp/sample"
      mkdir "$tmp/sample"
      cp -R "samples/$name" "$tmp/sample/$name"
      build_once core && python3 -B tests/samples/check.py --ozen build/core-gcc-release/ozen "$tmp/sample" >/dev/null 2>&1 ;;
    rtest)
      node --test "$path" >/dev/null 2>&1 ;;
    table)
      printf '%s\n' "${path#"$table:"}" > "$tmp/lines"
      build_once core && bash tests/cli/flag-matrix.sh "$PWD/build/core-gcc-release/ozen" "$tmp/lines" >/dev/null 2>&1 ;;
    cli)
      name=${path#tests/cli/}
      build_once core && scripts/run-cli-tests.sh build/core-gcc-release/ozen tests/cli --only "${name%.sh}" >/dev/null 2>&1 ;;
    prop)
      build_once core && python3 -B "$path" --ozen build/core-gcc-release/ozen >/dev/null 2>&1 ;;
    *) return 1 ;;
  esac
}

tmp=$(mktemp -d)
cleanup() {
  git worktree remove --force "$tmp/wt" >/dev/null 2>&1 || true
  rm -rf "$tmp"
}
trap cleanup EXIT

run_at() {
  local sha=$1 status=0
  shift
  git worktree add -q --detach "$tmp/wt" "$sha" >/dev/null 2>&1
  (
    cd "$tmp/wt"
    for f in "$@"; do
      if run_one "$(expectation_kind "$f")" "$f"; then
        echo "$f"
      fi
    done
  ) > "$tmp/passed" || status=$?
  git worktree remove --force "$tmp/wt" >/dev/null 2>&1
  built=""
  if [ "$status" -eq 3 ]; then
    echo "red-first: build failed at $(git rev-parse --short "$sha")"
    exit 2
  fi
  mapfile -t passed < "$tmp/passed"
}

commits=0
expecting=0
excused_n=0
not_red=0
cannot=0
shas=()
declare -A added_of=()
while IFS= read -r sha; do
  commits=$((commits + 1))
  if is_excused "$sha"; then
    excused_n=$((excused_n + 1))
    continue
  fi
  added=$(added_expectations "$sha")
  [ -n "$added" ] || continue
  expecting=$((expecting + 1))
  shas+=("$sha")
  added_of[$sha]=$added
done < <(git rev-list --reverse "$range")

# A new test runs first where it must pass, at the end of the range, so that a runner that cannot select or run it
# (a usage error, no test selected) is reported instead of being counted as red at its own commit. A new test that a
# later commit of the range removed has no such run, so it is reported gone and not run at all.
if [ ${#shas[@]} -gt 0 ]; then
  end=$(git rev-list -n 1 --topo-order "$range")
  present=()
  for sha in "${shas[@]}"; do
    while IFS= read -r f; do
      present_at "$end" "$f" && present+=("$f")
    done <<< "${added_of[$sha]}"
  done
  passed=()
  [ ${#present[@]} -eq 0 ] || run_at "$end" "${present[@]}"
  declare -A runs_at_end=()
  for f in "${passed[@]+"${passed[@]}"}"; do runs_at_end[$f]=1; done
  for sha in "${shas[@]}"; do
    mapfile -t added <<< "${added_of[$sha]}"
    runnable=()
    for f in "${added[@]}"; do
      if ! present_at "$end" "$f"; then
        echo "gone: $(expectation_kind "$f") $(shown "$f") at $(git rev-parse --short "$end")"
      elif [ -n "${runs_at_end[$f]:-}" ]; then
        runnable+=("$f")
      else
        echo "cannot run: $(expectation_kind "$f") $(shown "$f") at $(git rev-parse --short "$end")"
        cannot=$((cannot + 1))
      fi
    done
    [ ${#runnable[@]} -gt 0 ] || continue
    run_at "$sha" "${runnable[@]}"
    if [ ${#passed[@]} -gt 0 ]; then
      not_red=$((not_red + 1))
      echo "not red: $(git log -1 --format='%h %s' "$sha"): $(shown "${passed[*]}")" >&2
    fi
  done
fi

echo "red-first: $commits commits, $expecting with expectations, $excused_n excused, $not_red not red, $stale stale"
[ "$commits" -ge 1 ] && [ "$not_red" -eq 0 ] && [ "$stale" -eq 0 ] && [ "$refused" -eq 0 ] && [ "$cannot" -eq 0 ]
