#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-record-origins.py"
schema="$here/../schemas/result.schema.json"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

printf '#!/usr/bin/env bash\ncat "${!#}"\n' > "$work/ozen"
chmod +x "$work/ozen"

cases=0
failed=0

result() {
  printf '{"schemaVersion":3,"ozenVersion":"0.1.0","level":0,"entry":null,"files":["a.ozen"],"estimates":{"on":true,"version":"0.1.0","sources":[]},'
  printf '"outcome":{"status":"ok","errors":0,"warnings":0,"infos":0},"diagnostics":[],'
  printf '"record":[{"dish":"soup","checks":true,"source":null,"lines":null,"slots":[%s],"coverage":[]}]}\n' "$1"
}

expect() {
  local name=$1 slot=$2 want=$3 got
  cases=$((cases + 1))
  mkdir -p "$work/$name"
  result "$slot" > "$work/$name/case.ozen"
  got=$(python3 -B "$checker" --ozen "$work/ozen" --schema "$schema" "$work/$name" 2>/dev/null | tail -n 1 || true)
  if ! [[ $got =~ $want ]]; then
    echo "FAIL $name: got '$got', want '$want'" >&2
    failed=$((failed + 1))
  fi
}

positioned='{"slot":"servings","origin":"stated","positions":[{"source":null,"part":"heading","from":1,"to":1}]}'
expect clean "$positioned" '^record-origins: 1 outputs, 0 problems, '
expect null-origin '{"slot":"servings","origin":null,"positions":[]}' '^record-origins: 1 outputs, 1 problems, '
expect stated-without-position '{"slot":"servings","origin":"stated","positions":[]}' '^record-origins: 1 outputs, 1 problems, '
expect argument-without-position '{"slot":"argument","origin":"stated","positions":[],"label":"fry","node":2,"name":"time"}' \
  '^record-origins: 1 outputs, 1 problems, '
expect extra-key '{"slot":"servings","origin":"stated","positions":[{"source":null,"part":"heading","from":1,"to":1}],"color":"red"}' \
  '^record-origins: 1 outputs, 1 problems, '

# Without --record, this ozen prints NAME.plain in place of NAME.ozen.
printf '#!/usr/bin/env bash\nf=${!#}\ncase " $* " in *" --record "*) cat "$f" ;; *) cat "${f%%.ozen}.plain" ;; esac\n' > "$work/plain-ozen"
chmod +x "$work/plain-ozen"
estimated='{"slot":"duration","origin":"estimate","positions":[],"label":"simmer","node":2}'
for name in estimate-without-record estimate-nowhere; do
  cases=$((cases + 1))
  mkdir -p "$work/$name"
  result "$positioned" > "$work/$name/case.ozen"
done
result "$positioned,$estimated" | sed 's/"checks":true/"checks":false/' > "$work/estimate-without-record/case.plain"
result "$positioned" > "$work/estimate-nowhere/case.plain"
unseen() {
  python3 -B "$checker" --ozen "$work/plain-ozen" --schema "$schema" "$work/$1" 2>&1 | grep -cx 'unseen origins: estimate' || true
}
if [ "$(unseen estimate-without-record)" != 0 ]; then
  echo "FAIL estimate-without-record: the origin of the run without --record was not read" >&2
  failed=$((failed + 1))
fi
if [ "$(unseen estimate-nowhere)" != 1 ]; then
  echo "FAIL estimate-nowhere: an origin that no run shows was not reported unseen" >&2
  failed=$((failed + 1))
fi

cases=$((cases + 1))
python3 -B - "$schema" "$work/schema.json" <<'PY'
import json, sys
d = json.load(open(sys.argv[1]))
enum = d["$defs"]["coverageEntry"]["properties"]["notRecorded"]["items"]["properties"]["kind"]["enum"]
enum.remove("parallelAction")
json.dump(d, open(sys.argv[2], "w"))
PY
if python3 -B "$checker" --schema "$work/schema.json" --lists "$here/../plans/ozen-record-checks.md" > /dev/null; then
  echo "FAIL dropped-kind: the lists of the plan and of the schema were reported equal" >&2
  failed=$((failed + 1))
fi

echo "check-record-origins: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
