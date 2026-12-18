#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
recipe first.ozen soup
recipe second.ozen rice
want "$("$ozen" build first.ozen second.ozen 2>&1 | tail -n 1)" "build: 2 entries, 2 passed" "build of two files"
grep -q '"module":"first","entry":"soup"' out/index.json || fail "build of two files: $(cat out/index.json)"
grep -q '"module":"second","entry":"rice"' out/index.json || fail "build of two files: $(cat out/index.json)"
want "$("$ozen" build --entry rice first.ozen second.ozen 2>&1 | tail -n 1)" "build: 1 entries, 1 passed" \
  "build --entry of two files"
rm -rf out
out=$("$ozen" build first.ozen missing.ozen 2>&1)
want "$?" 2 "build with a missing file status"
want "$out" "ozen: cannot read missing.ozen" "build with a missing file"
[ ! -e out ] || fail "build with a missing file wrote out/"
