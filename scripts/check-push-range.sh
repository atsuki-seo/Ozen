#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
patterns=$here/rc-third-party.txt
allowed=$here/email-allowed.txt
personal=$here/personal-patterns.txt
address='[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+[.][A-Za-z]{2,}'

[ $# -gt 0 ] || { echo "usage: $0 RANGE..." >&2; exit 2; }
for f in "$patterns" "$allowed" "$personal"; do
  [ -s "$f" ] || { echo "push-range: $f missing or empty" >&2; exit 2; }
done
personal_res=$(awk -F '\t' '!/^#/ && NF { print $1 }' "$personal")
[ -n "$personal_res" ] || { echo "push-range: $personal: no pattern" >&2; exit 2; }
bad=$(awk -F '\t' '!/^#/ && NF { if (NF != 2 || $1 == "" || $2 == "") print FILENAME ":" FNR ": want REGEX<TAB>REASON"
    else print FNR "\t" $1 }' "$allowed" |
  while IFS=$'\t' read -r i re; do
    case $i in
      *:*) echo "$i" ;;
      *) grep -qE -e "$re" <<< ""; [ $? -ne 2 ] || echo "$allowed:$i: not an extended regular expression" ;;
    esac
  done 2>/dev/null
  n=0
  while IFS= read -r re; do
    n=$((n + 1))
    grep -qE -e "$re" <<< ""; [ $? -ne 2 ] || echo "$patterns:$n: not an extended regular expression"
  done < "$patterns" 2>/dev/null
  awk -F '\t' '!/^#/ && NF { if (NF != 2 || $1 == "" || $2 == "") print FILENAME ":" FNR ": want REGEX<TAB>REASON"
      else print FNR "\t" $1 }' "$personal" |
    while IFS=$'\t' read -r i re; do
      case $i in
        *:*) echo "$i" ;;
        *) if ! grep -qxE '([^][\.()*+?{}|^$]|\[[^][\^]+\])+' <<< "$re"; then
             echo "$personal:$i: not literal characters and bracket expressions"
           else
             grep -qE -e "$re" <<< ""; [ $? -ne 2 ] || echo "$personal:$i: not an extended regular expression"
           fi ;;
      esac
    done 2>/dev/null)
[ -z "$bad" ] || { printf 'push-range: %s\n' "$bad" >&2; exit 2; }
commits=$(git rev-list "$@" 2>/dev/null) || { echo "push-range: not a range: $*" >&2; exit 2; }
n=$(grep -c . <<< "$commits")

added=$(git log -p -U0 --no-color --no-ext-diff --no-renames --diff-merges=first-parent --format='commit %h' "$@" |
  awk -v a=scripts/rc-third-party.txt -v b=scripts/email-allowed.txt '
    /^commit [0-9a-f]+$/ { c = $2; hunk = 0; next }
    /^diff --git / { hunk = 0; next }
    /^@@ / { hunk = 1; next }
    !hunk && /^\+\+\+ / { p = substr($0, 5); sub(/^b\//, "", p); next }
    hunk && /^\+/ && p != a && p != b { print c "\t" p "\t" substr($0, 2) }')
m=$(grep -c . <<< "$added")

messages=$(git log --format='%x01%h%n%B' "$@")
labelled=$(printf '%s\n' "$added" | awk -F '\t' '{ print $1 " " $2 "\t" $3 }'
  printf '%s\n' "$messages" | awk '/^\001/ { c = substr($0, 2); next } { print c " message\t" $0 }')

hits=$(grep -nEi -f "$patterns" <(cut -f3- <<< "$added")); [ $? -le 1 ] || { echo "push-range: grep of $patterns failed" >&2; exit 2; }
personal_hits=$(grep -nE -f <(printf '%s\n' "$personal_res") <(cut -f2- <<< "$labelled"))
[ $? -le 1 ] || { echo "push-range: grep of $personal failed" >&2; exit 2; }
findings=$(
  set -e
  printf '%s\n' "$added" | awk -F '\t' -v hits="$(cut -d: -f1 <<< "$hits")" '
    BEGIN { split(hits, h, "\n"); for (i in h) hit[h[i]] = 1 }
    NR in hit { print $1 " " $2 ": a third-party name: " $3 }'
  printf '%s\n' "$labelled" | awk -v hits="$(cut -d: -f1 <<< "$personal_hits")" '
    BEGIN { split(hits, h, "\n"); for (i in h) hit[h[i]] = 1 }
    NR in hit { t = index($0, "\t"); print substr($0, 1, t - 1) ": a personal path: " substr($0, t + 1) }'
  printf '%s\n' "$labelled" | awk -F '\t' -v re="$address" '
    NR == FNR { if (!/^#/ && NF == 2) ok[++k] = $1; next }
    { s = $0; sub(/^[^\t]*\t/, "", s)
      while (match(s, re)) {
        a = substr(s, RSTART, RLENGTH); s = substr(s, RSTART + RLENGTH); good = 0
        for (i = 1; i <= k; i++) if (a ~ ("^(" ok[i] ")$")) good = 1
        if (!good) print $1 ": an address that no line allows: " a
      } }' "$allowed" -
) || { echo "push-range: the address match failed" >&2; exit 2; }
k=$(grep -c . <<< "$findings")
[ "$k" -eq 0 ] || printf '%s\n' "$findings"
echo "push-range: $n commits, $m added lines, $k findings"
[ "$n" -gt 0 ] && [ "$k" -eq 0 ]
