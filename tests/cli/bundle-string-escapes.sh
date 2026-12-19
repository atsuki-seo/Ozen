#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
# bundle writes a package's strings as Ozen literals: a quote, a backslash and a line break come back from unbundle
# as written, and a tab stays a tab, which an Ozen string holds raw.
. "$(dirname "$0")/lib.sh"
mkdir src && cd src || fail "mkdir"
printf 'package book {\n  version: "1.0.0"\n  license: "MIT \\"or\\" C:\\\\x\\nnext\tline"\n}\n' > package.ozen
recipe soup.ozen soup
"$ozen" check > ../src.out 2>&1
st=$?
"$ozen" bundle -o ../soup.bundle.ozen
want "$?" 0 "bundle status"
cd .. || fail "cd"
line=$(printf '  license: "MIT \\"or\\" C:\\\\x\\nnext\tline"')
grep -qxF "$line" soup.bundle.ozen || fail "the bundle's license is not the Ozen literal"
mkdir back
"$ozen" unbundle soup.bundle.ozen -o back
want "$?" 0 "unbundle status"
grep -qxF "$line" back/package.ozen || fail "the unbundled license differs: $(grep license back/package.ozen)"
cd back || fail "cd back"
"$ozen" check > ../back.out 2>&1
want "$?" "$st" "check status"
cd .. || fail "cd"
cmp -s src.out back.out || fail "check differs: $(diff src.out back.out)"
exit 0
