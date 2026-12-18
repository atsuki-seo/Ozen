#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
package
recipe soup.ozen soup
file out/kept.txt <<< kept
out=$("$ozen" build --max-input-bytes 10 2>&1)
want "$?" 1 "build over the input limit: status"
want "$out" "$("$ozen" check --max-input-bytes 10 2>&1)" "build over the input limit prints check's lines"
want "$(cat out/kept.txt)" kept "build over the input limit keeps out/"
[ -e out/index.json ] && fail "build over the input limit wrote out/index.json"
exit 0
