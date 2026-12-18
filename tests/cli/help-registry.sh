#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
root=$(cd "$(dirname "$0")/../.." && pwd)
. "$(dirname "$0")/lib.sh"
def=$root/cli/src/flags.def
[ -f "$def" ] || fail "cli/src/flags.def is missing"
help=$("$ozen" --help 2> err.txt)
want "$?" 0 "--help status"
[ -s err.txt ] && fail "--help writes to standard error"
commands=$(grep -E '^(usage: |       )ozen ' <<< "$help")
options=$(grep -vE '^(usage: |       )ozen ' <<< "$help")

flag_re='^OZEN_FLAG\("(--[a-z-]+)", (nullptr|"(-[a-z])"), (nullptr|"([^"]*)"), FLAG_[A-Z_]+, [^,]+, [^,]+, REPEAT_[A-Z]+, [^,]+, (USAGE_[A-Z_]+), (nullptr|"([^"]*)")\)$'
listed=""
hidden=""
rows=0
while IFS= read -r line; do
  case "$line" in OZEN_FLAG\(*) ;; *) continue ;; esac
  [[ $line =~ $flag_re ]] || fail "cannot read the row: $line"
  rows=$((rows + 1))
  long=${BASH_REMATCH[1]} short=${BASH_REMATCH[3]} value=${BASH_REMATCH[5]} place=${BASH_REMATCH[6]}
  case "$place" in
    USAGE_LISTED)
      if [ "${BASH_REMATCH[7]}" != nullptr ]; then
        [ -n "$listed" ] && listed+=$'\n'
        listed+=${BASH_REMATCH[8]}
      else
        listed+=" "
      fi
      [ -n "$short" ] && listed+="$short/"
      listed+=$long
      [ -n "$value" ] && listed+=" $value"
      ;;
    USAGE_IN_COMMAND)
      grep -qE -- "[[ ]$long([] ]|\$)" <<< "$commands" || fail "no command line of the usage names $long"
      ;;
    USAGE_HIDDEN)
      grep -qE -- "(^|[ /])$long( |\$)" <<< "$help" && fail "--help prints $long, whose row is hidden"
      hidden+=" $long"
      ;;
    *) fail "$long has the usage place $place" ;;
  esac
done < "$def"
want "$hidden" " --fail-alloc-at" "the hidden rows of cli/src/flags.def"
grep -qxF '       ozen bundle [ENTRY|DIR] [-o FILE]' <<< "$commands" || fail "the usage of bundle names no folder"
want "$rows" 31 "flag rows of cli/src/flags.def"
[ "$options" = "$listed" ] || fail "the option lines of the usage are not the listed rows of cli/src/flags.def in order:
$(diff <(printf '%s\n' "$listed") <(printf '%s\n' "$options"))"

names=$(sed -nE 's/^OZEN_COMMAND\([A-Z_]+, "([^"]+)", [0-9]+\)$/\1/p' "$def")
[ -n "$names" ] || fail "cli/src/flags.def has no command row"
while IFS= read -r name; do
  case "$name" in
    debug\ *)
      grep -qE "ozen debug ([a-z-]+\|)*${name#debug }(\||[ ]|\$)" <<< "$commands" || fail "no usage line for the command $name"
      ;;
    *) grep -qE -- "ozen $name( |\$)" <<< "$commands" || fail "no usage line for the command $name" ;;
  esac
done <<< "$names"
while IFS= read -r line; do
  read -ra words <<< "${line#usage: }"
  if [ "${words[1]}" = debug ]; then
    IFS='|' read -ra subs <<< "${words[2]}"
    for sub in "${subs[@]}"; do
      grep -qxF "debug $sub" <<< "$names" || fail "the usage line '$line' names debug $sub, which has no command row"
    done
  elif ! grep -qxF -- "${words[1]}" <<< "$names" && ! grep -qF -- "OZEN_FLAG(\"${words[1]}\"," "$def"; then
    fail "the usage line '$line' has no command row"
  fi
done <<< "$commands"
exit 0
