#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
root=$(cd "$(dirname "$0")/../.." && pwd)
. "$(dirname "$0")/lib.sh"
"$ozen" debug embedded-estimates > got.txt 2> err.txt
want "$?" 0 "status"
want "$(cat err.txt)" "" "standard error"
"$root/scripts/concat-std.sh" "$root/estimates" > want.txt || fail "concat-std.sh failed"
cmp -s got.txt want.txt || fail "the embedded package differs from estimates/"
grep -qxF '// file: package.ozen' got.txt || fail "no package.ozen in the embedded package"
"$ozen" debug embedded-estimates extra > /dev/null 2>&1
want "$?" 2 "status with an argument"
"$ozen" > /dev/null 2> usage.txt
grep -qE '^ +ozen debug embedded-estimates$' usage.txt || fail "the usage does not name debug embedded-estimates"
