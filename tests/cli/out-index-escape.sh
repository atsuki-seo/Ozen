#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
root=$(cd "$(dirname "$0")/../.." && pwd)
. "$(dirname "$0")/lib.sh"
package
recipe 'a"b.ozen' curry
recipe 'c\d/e.ozen' rice
"$ozen" build > /dev/null 2>&1
want "$?" 0 "status"
got=$(python3 -B -c '
import json
for e in json.load(open("out/index.json", encoding="utf-8"))["entries"]:
    print(e["module"], e["entry"], e["dir"])
' 2>&1)
want "$got" 'a"b curry a"b
c\d.e rice c\d/e' "the index read as JSON"
out=$(python3 -B "$root/tools/jsoncheck/validate.py" --schema "$root/schemas/index.schema.json" out/index.json 2>&1)
want "$out" "sarif: 1 files, 0 invalid" "the index against schemas/index.schema.json"
