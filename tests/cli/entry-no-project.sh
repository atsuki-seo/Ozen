#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
mkdir empty loose
recipe loose/soup.ozen soup
for dir in empty loose; do
  for cmd in "debug entry" render "debug ir" check; do
    read -ra c <<< "$cmd"
    out=$(cd "$dir" && "$ozen" "${c[@]}" 2>&1)
    want "$?" 2 "ozen $cmd in a folder with no package and no FILE: status"
    want "$out" "ozen: no FILE given and no package.ozen in this folder" "ozen $cmd in a folder with no package and no FILE"
  done
done
exit 0
