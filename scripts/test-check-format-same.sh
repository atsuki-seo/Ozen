#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-format-same.py"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

# A fake ozen: it logs its arguments, then prints KEY.FORMAT and exits with KEY.status, where KEY is
# the .ozen file it was given, "run" without one, or "bundle"; render prints KEY.render when it exists,
# and debug entry names the entry KEY.
cat > "$work/ozen" <<'STUB'
#!/usr/bin/env bash
echo "$*" >> "$PWD/calls.log"
key=run fmt=text
args=("$@")
for ((k = 0; k < $#; k++)); do
  case "${args[$k]}" in
    --format) fmt=${args[$((k + 1))]} ;;
    *.ozen) key=${args[$k]%.ozen} ;;
  esac
done
[ "$1" = bundle ] && key=bundle fmt=text
if [ "$1" = check ]; then
  for a in "$@"; do
    [ "$a" = --emit ] && [ "$fmt" != json ] && { echo "cli: --emit applies to check --format json only" >&2; exit 2; }
    [ "$a" = --fixes ] && [ "$fmt" != text ] && { echo "cli: --fixes applies to text output only" >&2; exit 2; }
  done
fi
if [ "$1 $2" = "debug entry" ]; then
  echo "entry recipe $key"
  exit 0
fi
[ "$1" = render ] && [ -f "$key.render" ] && fmt=render
[ -f "$key.$fmt" ] && cat "$key.$fmt"
exit "$(cat "$key.status" 2>/dev/null || echo 0)"
STUB
chmod +x "$work/ozen"

# gen.py DIR KEY: writes KEY.text, KEY.json and KEY.sarif from lines "FORMATS CODE FILE:L:C-L:C ARGS"
# on stdin, where FORMATS holds t, j and s for the formats that list the diagnostic.
cat > "$work/gen.py" <<'GEN'
import json
import re
import sys

folder, key = sys.argv[1], sys.argv[2]
text, diags, results, files = [], [], [], []
for line in sys.stdin.read().splitlines():
    formats, code, where, args = line.split(" ", 3)
    path, l1, c1, l2, c2 = re.fullmatch(r"(.+):(\d+):(\d+)-(\d+):(\d+)", where).groups()
    args = json.loads(args)
    if path not in files:
        files.append(path)
    if "t" in formats:
        shown = " args=" + json.dumps(args, ensure_ascii=False) if args else ""
        text.append(f"error {code} someName {where}{shown}: some message")
    if "j" in formats:
        span = {"file": files.index(path), "start": {"line": int(l1), "column": int(c1)},
                "end": {"line": int(l2), "column": int(c2)}}
        diags.append({"code": code, "name": "someName", "span": span, "args": args, "related": []})
    if "s" in formats:
        region = {"startLine": int(l1), "startColumn": int(c1), "endLine": int(l2), "endColumn": int(c2)}
        results.append({"ruleId": code, "message": {"text": "x", "arguments": args},
                        "locations": [{"physicalLocation": {"artifactLocation": {"uri": path}, "region": region}}]})
with open(f"{folder}/{key}.text", "w") as f:
    f.write("".join(t + "\n" for t in text) + "result error\n")
with open(f"{folder}/{key}.json", "w") as f:
    json.dump({"files": files, "diagnostics": diags}, f)
with open(f"{folder}/{key}.sarif", "w") as f:
    json.dump({"runs": [{"results": results}]}, f)
GEN

cases=0
failed=0

# fresh: two goldens, a folder golden and a sample with one run and one entry, all the same.
fresh() {
  rm -rf "$work/tests" "$work/samples"
  mkdir -p "$work/tests/golden/pack" "$work/samples/dinner"
  g=$work/tests/golden
  printf '// args: check --emit ir --strict\nrecipe a {}\n' > "$g/one.ozen"
  printf 'tjs TYP015 one.ozen:2:1-2:9 ["Food", "Value"]\ntjs NAM001 one.ozen:3:1-3:4 ["x"]\n' | python3 -B "$work/gen.py" "$g" one
  printf '// args: debug schedule --kitchen home --no-spans -c 2 --lang en --options today --estimates off\nrecipe b {}\n' > "$g/two.ozen"
  printf 'tjs KIT001 two.ozen:4:2-4:8 ["cook", "a: b, [c]"]\n' | python3 -B "$work/gen.py" "$g" two
  printf 'check --record --fail-alloc-at 3 -s 4 --format json\n' > "$g/pack/args"
  printf 'package\n' > "$g/pack/expected.out"
  printf 'recipe c {}\n' > "$g/pack/main.ozen"
  printf 'tjs LIN005 main.ozen:1:1-1:2 []\n' | python3 -B "$work/gen.py" "$g/pack" run
  s=$work/samples/dinner
  printf 'entry: dinner\nruns:\n  - name: home\n    kitchen: home\n    cooks: 2\n    args: [--cleanup, afterMeal]\n' > "$s/expect.yaml"
  printf 'menu dinner {}\n' > "$s/dinner.ozen"
  printf 'tjs ASM004 dinner.ozen:1:6-1:12 []\n' | python3 -B "$work/gen.py" "$s" run
  printf '0\n' > "$s/run.status"
  : > "$s/bundle.text"
}

# expect NAME LAST_LINE EXIT PATTERN: the checker's last line, its exit status and, unless PATTERN
# is -, a line that matches PATTERN.
expect() {
  local name=$1 last=$2 code=$3 pattern=$4 out status
  cases=$((cases + 1))
  out=$(cd "$work" && python3 -B "$checker" --ozen ./ozen --jobs 2 tests/golden samples 2>&1)
  status=$?
  if [ "$(tail -n 1 <<< "$out")" != "$last" ] || [ "$status" -ne "$code" ] \
    || { [ "$pattern" != - ] && ! grep -qE "$pattern" <<< "$out"; }; then
    echo "FAIL $name (exit $status)"
    sed 's/^/  /' <<< "$out"
    failed=$((failed + 1))
  fi
}

ok='formats: 5 inputs, 0 differ'
one='formats: 5 inputs, 1 differ'

fresh
expect same "$ok" 0 -
cases=$((cases + 1))
if ! grep -qxF 'check --strict one.ozen --format sarif' "$g/calls.log" \
  || ! grep -qxF 'check --emit ir --strict one.ozen --format json' "$g/calls.log" \
  || ! grep -qxF 'check --kitchen home -c 2 --options today --estimates off two.ozen --format json' "$g/calls.log" \
  || ! grep -qxF 'check --record -s 4 --format text' "$g/pack/calls.log" \
  || ! grep -qxF 'check --kitchen home --cooks 2 --entry dinner --cleanup afterMeal --format json' "$s/calls.log" \
  || ! grep -qE '^bundle dinner -o .*/out\.ozen$' "$s/calls.log" \
  || ! grep -qxF 'check --entry dinner' "$s/calls.log"; then
  echo "FAIL commands"
  cat "$g/calls.log" "$g/pack/calls.log" "$s/calls.log" | sed 's/^/  /'
  failed=$((failed + 1))
fi

fresh
printf 'tjs TYP015 one.ozen:2:1-2:9 ["Food", "Value"]\nj NAM001 one.ozen:3:1-3:4 ["x"]\n' | python3 -B "$work/gen.py" "$g" one
expect only-json "$one" 1 '^tests/golden/one\.ozen: only in json: NAM001 one\.ozen:3:1-3:4 \["x"\]$'

fresh
printf 'tjs TYP015 one.ozen:2:1-2:9 ["Food", "Value"]\ntj NAM001 one.ozen:3:1-3:4 ["x"]\n' | python3 -B "$work/gen.py" "$g" one
expect missing-sarif "$one" 1 '^tests/golden/one\.ozen: missing in sarif: NAM001 one\.ozen:3:1-3:4 \["x"\]$'

fresh
printf 'tj TYP015 one.ozen:2:1-2:9 ["Food", "Value"]\ns TYP015 one.ozen:2:1-2:8 ["Food", "Value"]\ntjs NAM001 one.ozen:3:1-3:4 ["x"]\n' \
  | python3 -B "$work/gen.py" "$g" one
expect span "$one" 1 '^tests/golden/one\.ozen: only in sarif: TYP015 one\.ozen:2:1-2:8 '

fresh
printf 'ts KIT001 two.ozen:4:2-4:8 ["cook", "a: b, [c]"]\nj KIT001 two.ozen:4:2-4:8 ["cook"]\n' | python3 -B "$work/gen.py" "$g" two
expect arguments "$one" 1 '^tests/golden/two\.ozen: only in json: KIT001 two\.ozen:4:2-4:8 \["cook"\]$'

fresh
printf 'tjs LIN005 main.ozen:1:1-1:2 []\nj LIN005 main.ozen:1:1-1:2 []\n' | python3 -B "$work/gen.py" "$g/pack" run
expect repeated "$one" 1 '^tests/golden/pack: json repeats a diagnostic a different number of times$'

fresh
printf 'not json\n' > "$g/two.json"
expect unreadable "$one" 1 '^tests/golden/two\.ozen: the json output is not read$'

fresh
sed -i 's/: some message$/ via one.ozen:9:1-9:5, one.ozen:8:1-8:2 fixes=["y"]: some message/' "$g/one.text"
expect trail "$ok" 0 -

fresh
printf '1\n' > "$s/run.status"
expect bundle-status "$one" 1 '^samples/dinner bundle dinner: check exits 1, bundle exits 0$'

fresh
printf '1\n' > "$s/run.status"
printf '1\n' > "$s/bundle.status"
cp "$s/run.text" "$s/bundle.text"
expect bundle-same "$ok" 0 -

fresh
printf '1\n' > "$s/run.status"
printf '1\n' > "$s/bundle.status"
printf 'error ASM004 someName dinner.ozen:1:6-1:13: some message\n' > "$s/bundle.text"
expect bundle-diagnostics "$one" 1 '^samples/dinner bundle dinner: only in bundle: ASM004 dinner\.ozen:1:6-1:13 \[\]$'

# An input whose check fails is rendered too, and render prints what check --entry prints for the entry.
fresh
printf '1\n' | tee "$g/one.status" "$s/run.status" > "$s/bundle.status"
cp "$s/run.text" "$s/bundle.text"
expect render-same "$ok" 0 -
cases=$((cases + 1))
if ! grep -qxF 'render --strict one.ozen' "$g/calls.log" || ! grep -qxF 'debug entry one.ozen' "$g/calls.log" \
  || ! grep -qxF 'check --strict --entry one one.ozen' "$g/calls.log" \
  || ! grep -qxF 'render --kitchen home --cooks 2 --entry dinner --cleanup afterMeal' "$s/calls.log"; then
  echo "FAIL render-same commands"
  cat "$g/calls.log" "$s/calls.log" | sed 's/^/  /'
  failed=$((failed + 1))
fi

fresh
printf '1\n' > "$g/one.status"
{ head -n 1 "$g/one.text"; echo 'error TYP099 other one.ozen:9:1-9:2: other'; } > "$g/one.render"
expect render-differs "$one" 1 '^tests/golden/one\.ozen: render differs from check --strict --entry one one\.ozen: '

# The registry gives --name a value, so the -k after it is the name and not a choosing flag of the check.
fresh
printf '// args: init --name -k\nrecipe d {}\n' > "$g/three.ozen"
: | python3 -B "$work/gen.py" "$g" three
expect name-valued 'formats: 6 inputs, 0 differ' 0 -
cases=$((cases + 1))
if ! grep -qxF 'check three.ozen --format json' "$g/calls.log"; then
  echo "FAIL name-valued commands"
  grep three "$g/calls.log" | sed 's/^/  /'
  failed=$((failed + 1))
fi

# Each run gets only the flags its format reads, as the registry says: --emit with JSON, --fixes with text.
fresh
printf '// args: check --fixes --emit ir --strict\nrecipe a {}\n' > "$g/one.ozen"
expect unread-dropped "$ok" 0 -
cases=$((cases + 1))
if ! grep -qxF 'check --fixes --strict one.ozen --format text' "$g/calls.log" \
  || ! grep -qxF 'check --emit ir --strict one.ozen --format json' "$g/calls.log" \
  || ! grep -qxF 'check --strict one.ozen --format sarif' "$g/calls.log"; then
  echo "FAIL unread-dropped commands"
  grep one "$g/calls.log" | sed 's/^/  /'
  failed=$((failed + 1))
fi

fresh
rm -rf "$work/tests/golden"/* "$work/samples"
mkdir -p "$work/samples"
expect empty-input 'formats: 0 inputs, 0 differ' 1 -

echo "check-format-same: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
