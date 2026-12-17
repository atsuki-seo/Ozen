#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail
shopt -s nullglob

here=$(cd "$(dirname "$0")" && pwd)
root=$(dirname "$here")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

# The fake ozen of each property test: the one thing that its fake lets through into the IR, the AST, the bundle or
# the diagnostics when PROPS_BREAK names it. With PROPS_BREAK empty the fake keeps every property.
declare -A break_of=(
  [bundle_roundtrip]=bundle [display_only]=ingredients [ir_invariant]=flags [meta_ignored]=meta
  [monotonic]=kitchen [reindent]=whitespace [split_merge]=files [std_copy]=actions
)

usage() {
  echo "usage: $0 [TEST...]" >&2
  exit 2
}
names=("$@")
[ ${#names[@]} -gt 0 ] || mapfile -t names < <(printf '%s\n' "${!break_of[@]}" | sort)
for name in "${names[@]}"; do
  [ -n "${break_of[$name]:-}" ] || usage
done

cat > "$work/ozen" <<'FAKE'
#!/usr/bin/env python3
import os
import re
import sys

broken = os.environ.get("PROPS_BREAK", "")
args = sys.argv[1:]


def read(path):
    return open(path, encoding="utf-8").read()


def sources():
    files = [a for a in args if a.endswith(".ozen")]
    names = files or sorted(f for f in os.listdir(".") if f.endswith(".ozen") and f != "package.ozen")
    return {n: read(n) for n in names}


if args[:2] == ["debug", "ast"]:
    text = read(args[-1])
    print("ast")
    for part in text.splitlines() if broken == "whitespace" else text.split():
        print("  " + part)
elif args[:2] == ["debug", "ir"]:
    srcs = sources()
    text = "".join(srcs.values())
    entry = args[args.index("--entry") + 1] if "--entry" in args else None
    for name in re.findall(r"^(?:recipe|menu) (\w+)", text, re.M):
        if entry in (None, name):
            print("ir " + name)
    if broken == "ingredients":
        print("  ingredients:" + re.search(r"ingredients \{([^}]*)\}", text).group(1))
    elif broken == "meta":
        print(f"  meta: {text.count('meta {')}")
    elif broken == "flags":
        print("  flags: " + " ".join(a for a in args[2:] if a not in srcs))
    elif broken == "actions":
        print("  actions: " + " ".join(re.findall(r"^action (\w+)", text, re.M)))
    elif broken == "files":
        print(f"  files: {len(srcs)}")
elif args[0] == "check":
    if not (broken == "kitchen" and "--kitchen" in args):
        print(f"warning TST001 lonely {args[-1]}:1:1-1:2: a warning")
elif args[0] == "bundle":
    files = sorted(f for f in os.listdir(".") if f.endswith(".ozen") and f != "package.ozen")
    entry = args[1] if args[1] != "-o" else re.findall(r"^recipe (\w+)", "".join(map(read, files)), re.M)[-1]
    with open(args[-1], "w", encoding="utf-8") as out:
        out.write(f"bundle {{\n  entry: {entry}\n}}\n")
        for f in files:
            out.write(f"// file: {f}\n{read(f)}")
elif args[0] == "unbundle":
    os.makedirs(args[-1])
    for name, text in re.findall(r"^// file: (\S+)\n(.*?)(?=^// file: |\Z)", read(args[1]), re.M | re.S):
        if broken == "bundle":
            text = text[:[m.start() for m in re.finditer(r"^\w", text, re.M)][-1]]
        with open(os.path.join(args[-1], name), "w", encoding="utf-8") as out:
            out.write(text)
FAKE
chmod +x "$work/ozen"

tree() {
  local t=$1 soup
  rm -rf "$t"
  mkdir -p "$t/tests/props" "$t/tests/golden/props" "$t/tests/golden/bundle/soup" "$t/tests/golden/estimates" \
    "$t/samples" "$t/stdlib" "$t/core/src"
  cp "$root"/tests/props/*.py "$t/tests/props/"
  printf 'action chop(x: Food) -> Food {\n  x\n}\n' > "$t/stdlib/prelude.ozen"
  printf '// no time codes\n' > "$t/core/src/diag_times.def"
  [ "${2:-}" != empty ] || return 0
  soup='ingredient Onion {\n  form: whole\n}\n\nrecipe soup {\n  ingredients { onion: Onion, carrot: Carrot }\n'
  soup+='  let cut = chop(onion)\n  serve cut\n}\n'
  printf "$soup" > "$t/tests/golden/props/soup.ozen"
  printf 'soup\n' > "$t/tests/golden/props/soup.out"
  printf "$soup" > "$t/tests/golden/bundle/soup/main.ozen"
  printf 'package book {\n  version: "1.0.0"\n}\n' > "$t/tests/golden/bundle/soup/package.ozen"
  printf 'bundle\n' > "$t/tests/golden/bundle/soup/args"
}

cases=0
failed=0

fail() {
  echo "FAIL $1" >&2
  failed=$((failed + 1))
}

expect() {
  local label=$1 test=$2 t=$3 brk=$4 want_status=$5 want=$6 pattern=$7 got status ok=1
  cases=$((cases + 1))
  got=$(cd "$t" && PROPS_BREAK=$brk python3 -B "tests/props/$test.py" --ozen "$work/ozen" 2> "$work/err")
  status=$?
  got=$(tail -n 1 <<< "$got")
  { [[ $got =~ $want ]] && [ "$status" -eq "$want_status" ]; } || ok=0
  if [ "$pattern" = - ]; then
    [ ! -s "$work/err" ] || ok=0
  elif ! grep -qE -- "$pattern" "$work/err"; then
    ok=0
  fi
  if [ "$ok" -eq 0 ]; then
    fail "$label: got '$got' (status $status), want /$want/ (status $want_status), stderr:"
    sed 's/^/  /' "$work/err" >&2
  fi
}

unlisted() {
  local f name
  for f in "$1"/*.py; do
    name=$(basename "$f" .py)
    [ "$name" = irprops ] || [ -n "${break_of[$name]:-}" ] || echo "no fake: tests/props/$name.py"
  done
}

cases=$((cases + 1))
missing=$(unlisted "$root/tests/props")
[ -z "$missing" ] || fail "listed: $missing"

cases=$((cases + 1))
mkdir -p "$work/copy"
cp "$root"/tests/props/*.py "$work/copy/"
printf 'import sys\nsys.exit(0)\n' > "$work/copy/extra.py"
got=$(unlisted "$work/copy")
[ "$got" = "no fake: tests/props/extra.py" ] || fail "unlisted-test: got '$got'"

tree "$work/full" corpus
tree "$work/empty" empty
for name in "${names[@]}"; do
  noun=differences
  line='^difference: '
  if [ "$name" = monotonic ]; then
    noun=decreases
    line='^decrease: '
  fi
  expect "$name" "$name" "$work/full" "${break_of[$name]}" 1 "^$name: [1-9][0-9]* cases, [1-9][0-9]* $noun\$" "$line"
  expect "$name keeps" "$name" "$work/full" "" 0 "^$name: [1-9][0-9]* cases, 0 $noun\$" -
  expect "$name empty-input" "$name" "$work/empty" "" 1 "^$name: 0 cases, 0 $noun\$" -
done

echo "test-props: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
