#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-cli-flags.py"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0
r=$work/repo
table=$r/tests/cli/flag-cases.tsv

# fresh: a registry of 2 flags over 3 commands, its usage, a complete table, the tools' role sets and the renderer.
fresh() {
  rm -rf "$r"
  mkdir -p "$r/cli/src" "$r/tests/cli" "$r/scripts" "$r/renderers"
  cat > "$r/cli/src/flags.def" <<'EOF'
OZEN_COMMAND(CMD_CHECK, "check", 0)
OZEN_COMMAND(CMD_DEBUG_IR, "debug ir", 1)
OZEN_COMMAND(CMD_VERSION, "--version", 2)
OZEN_COMMAND_SET(CMD_RUNS, CMD_CHECK | CMD_DEBUG_IR)
OZEN_FLAG("--kitchen", "-k", "NAME|FILE", FLAG_VALUE, nullptr, &opt.kitchen, REPEAT_ONCE, CMD_RUNS, USAGE_LISTED, "options: ")
OZEN_FLAG("--strict", nullptr, nullptr, FLAG_STRICT, "strict", nullptr, REPEAT_ONCE, CMD_CHECK, USAGE_LISTED, nullptr)
OZEN_RENDERER_ARG(RENDERER_KIND, "--kind")
OZEN_RENDERER_ARG(RENDERER_DEP, "--dep")
EOF
  cat > "$r/cli/src/main.c" <<'EOF'
static void put_usage(FILE *f) {
  fputs("usage: ozen check [OPTIONS] [ENTRY|FILE]\n"
        "       ozen debug ir [FILE]\n"
        "       ozen --version\n",
        f);
}

static int run(const char *a) {
  return strcmp(a, "-") == 0;
}
EOF
  printf '%s\n' '# FLAG<TAB>ASPECT<TAB>ARGS<TAB>STATUS<TAB>MESSAGE' \
    $'--kitchen\ttwice\tcheck -k a --kitchen b\t2\t^cli: --kitchen given twice$' \
    $'--kitchen\tempty\tcheck --kitchen ""\t2\t^cli: --kitchen names nothing$' \
    $'--kitchen\tunknown\tcheck --kitchen nosuch\t2\t^cli: kitchen not found: nosuch$' \
    $'--kitchen\tunread\tn/a: until Phase 3' \
    '' \
    $'--strict\ttwice\tn/a: until Phase 3' \
    $'--strict\tempty\tn/a: a switch takes no value' \
    $'--strict\tunknown\tn/a: a switch takes no value' \
    $'--strict\tunread\tdebug ir --strict\t2\t^cli: --strict applies to check only$' > "$table"
  printf 'OUTPUT_VALUED = {"--kitchen"}\nCONTEXT_PATHS = {\n    "check.strict": ["check", "--strict"],\n}\n' \
    > "$r/scripts/compare-outputs.py"
  printf 'CHOOSING = {"--kitchen", "-k",\n            "--strict"}\nDROPPED = {"-k"}\n' > "$r/scripts/check-format-same.py"
  printf 'OUTPUT_FLAGS = {"--kitchen"}\n\ndef main():\n    ap.add_argument("--known")\n' > "$r/scripts/check-emit-same.py"
  printf 'PASSED_FLAGS = ("--kitchen", "-k")\n' > "$r/scripts/check-ir-invariant.py"
  cat > "$r/scripts/run-golden.sh" <<'EOF'
case "$1" in
  --only) only=$2 ;;
esac
    for ((k = 0; k < ${#args[@]}; k++)); do
      case "${args[$k]}" in
        --kitchen|-k) flags+=("${args[$k]}" "${args[$((k + 1))]}"); k=$((k + 1)) ;;
      esac
    done
EOF
  printf "const opts = { kind: 'html', std: null };\nif (!(key in opts || key === 'dep')) {}\n" > "$r/renderers/cli.mjs"
}

# expect NAME EXIT LAST PATTERN: the checker's exit status, its last line and, unless PATTERN is -, a line that
# matches PATTERN.
expect() {
  local name=$1 code=$2 last=$3 pattern=$4 out status
  cases=$((cases + 1))
  out=$(python3 -B "$checker" --root "$r" 2>&1)
  status=$?
  if [ "$status" -ne "$code" ] || [ "$(tail -n 1 <<< "$out")" != "$last" ] \
    || { [ "$pattern" != - ] && ! grep -qE -- "$pattern" <<< "$out"; }; then
    echo "FAIL $name (exit $status)"
    sed 's/^/  /' <<< "$out"
    failed=$((failed + 1))
  fi
}

summary() { echo "cli-flags: 2 flags, 8 aspects, $1 missing, $2 stale, $3 unregistered"; }

fresh
expect ok 0 "$(summary 0 0 0)" '^n/a 2: a switch takes no value$'
fresh
expect na-reasons 0 "$(summary 0 0 0)" '^n/a 2: until Phase 3$'

fresh
sed -i '/^--kitchen\tempty/d' "$table"
expect missing-aspect 1 "$(summary 1 0 0)" '^missing: --kitchen empty$'

fresh
sed -i '/^--strict\tunread/d' "$table"
expect missing-unread 1 "$(summary 1 0 0)" '^missing: --strict unread$'

fresh
printf '%s\n' $'--bogus\tunknown\tcheck --bogus x\t2\t^cli: unknown option: --bogus$' >> "$table"
expect stale-line 1 "$(summary 0 1 0)" \
  '^stale: tests/cli/flag-cases\.tsv:11: names --bogus, which cli/src/flags\.def does not have$'

fresh
printf '%s\n' $'-k\tunknown\tcheck -k nosuch\t2\t^cli: kitchen not found: nosuch$' >> "$table"
expect short-form 1 "$(summary 0 1 0)" '^stale: tests/cli/flag-cases\.tsv:11: names -k; write the long form --kitchen$'

fresh
sed -i 's/^--kitchen\ttwice/--kitchen\ttwize/' "$table"
expect bad-aspect 1 "$(summary 1 1 0)" \
  '^stale: tests/cli/flag-cases\.tsv:2: the aspect twize is not one of twice, empty, unknown, unread$'

fresh
sed -i 's/^--strict\tempty\t.*/--strict\tempty\tn\/a/' "$table"
expect na-without-reason 1 "$(summary 1 1 0)" '^stale: tests/cli/flag-cases\.tsv:8: an n/a line wants n/a: REASON$'

fresh
sed -i 's/^--strict\tempty\t.*/--strict\tempty\tn\/a: /' "$table"
expect na-empty-reason 1 "$(summary 1 1 0)" '^stale: tests/cli/flag-cases\.tsv:8: an n/a line wants n/a: REASON$'

fresh
printf '%s\n' $'--strict\tempty\tcheck --strict\t0' >> "$table"
expect short-line 1 "$(summary 0 1 0)" '^stale: tests/cli/flag-cases\.tsv:11: want FLAG, ASPECT, ARGS, STATUS and MESSAGE'

fresh
sed -i 's/^\(--kitchen\tunknown\t[^\t]*\)\t2\t/\1\ttwo\t/' "$table"
expect bad-status 1 "$(summary 1 1 0)" '^stale: tests/cli/flag-cases\.tsv:4: the status two is not a number$'

fresh
sed -i 's/^--kitchen\tunknown\tcheck --kitchen nosuch/--kitchen\tunknown\tcheck --options nosuch/' "$table"
expect case-without-flag 1 "$(summary 1 1 0)" '^stale: tests/cli/flag-cases\.tsv:4: the arguments do not give --kitchen$'

fresh
printf '%s\n' $'--strict\tempty\tcheck --strict x\t2\t^usage: ' >> "$table"
expect na-beside-case 1 "$(summary 0 1 0)" '^stale: --strict empty has a case and an n/a line$'

fresh
sed -i 's/strcmp(a, "-")/strcmp(a, "--kitchen")/' "$r/cli/src/main.c"
expect literal-in-c 1 "$(summary 0 0 1)" \
  '^unregistered: cli/src/main\.c:9: "--kitchen" is written outside cli/src/flags\.def$'

fresh
printf 'static const char *x = "-q";\n' > "$r/cli/src/other.c"
expect short-literal-in-c 1 "$(summary 0 0 1)" '^unregistered: cli/src/other\.c:1: "-q" is written outside cli/src/flags\.def$'

fresh
printf 'PASSED_FLAGS = ("--kitchen", "-k", "--bogus")\n' > "$r/scripts/check-ir-invariant.py"
expect tool-unregistered 1 "$(summary 0 0 1)" \
  '^unregistered: scripts/check-ir-invariant\.py: PASSED_FLAGS names --bogus, which cli/src/flags\.def does not have$'

fresh
sed -i 's/            "--strict"}/            "--strict", "--bogus"}/' "$r/scripts/check-format-same.py"
expect tool-unregistered-wrapped 1 "$(summary 0 0 1)" \
  '^unregistered: scripts/check-format-same\.py: CHOOSING names --bogus, which cli/src/flags\.def does not have$'

fresh
printf 'OUTPUT_FLAGS = set()\n' > "$r/scripts/check-emit-same.py"
expect tool-unread 1 "$(summary 0 0 0)" '^cannot read: scripts/check-emit-same\.py has no role set that names a flag$'

fresh
sed -i 's/--kitchen|-k)/--kitchen|-k|--bogus)/' "$r/scripts/run-golden.sh"
expect golden-runner-unregistered 1 "$(summary 0 0 1)" \
  '^unregistered: scripts/run-golden\.sh: the passed flags name --bogus, which cli/src/flags\.def does not have$'

fresh
sed -i 's/case "\${args\[\$k\]}" in/case "$word" in/' "$r/scripts/run-golden.sh"
expect golden-runner-unread 1 "$(summary 0 0 0)" '^cannot read: scripts/run-golden\.sh has no case of the passed flags$'

fresh
sed -i 's/^OZEN_COMMAND(CMD_VERSION/OZEN_COMMAND(CMD_BUNDLE, "bundle", 3)\n&/' "$r/cli/src/flags.def"
expect command-not-in-usage 1 "$(summary 0 0 1)" \
  '^unregistered: the command bundle of cli/src/flags\.def has no line of the usage$'

fresh
sed -i 's|"       ozen debug ir \[FILE\]\\n"|"       ozen debug ir\|steps [FILE]\\n"|' "$r/cli/src/main.c"
expect usage-line-unknown 1 "$(summary 0 0 1)" \
  '^unregistered: the usage line .ozen debug ir\|steps \[FILE\]. names debug steps, which is no command of cli/src/flags\.def$'

fresh
printf 'OZEN_RENDERER_ARG(RENDERER_THEME, "--theme")\n' >> "$r/cli/src/flags.def"
expect renderer-arg-unknown 1 "$(summary 0 0 1)" \
  '^unregistered: the renderer argument --theme is not a key that renderers/cli\.mjs accepts$'

fresh
sed -i 's/REPEAT_ONCE, CMD_CHECK, USAGE_LISTED, nullptr)/REPEAT_ONCE, CMD_CHECK, USAGE_LISTED)/' "$r/cli/src/flags.def"
expect bad-row 1 "cli-flags: 1 flags, 4 aspects, 0 missing, 4 stale, 1 unregistered" \
  '^cannot read: cli/src/flags\.def: cannot read the row OZEN_FLAG\("--strict"'

rm -rf "$r"
mkdir -p "$r"
expect empty-input 1 "cli-flags: 0 flags, 0 aspects, 0 missing, 0 stale, 0 unregistered" \
  '^cannot read: cli/src/flags\.def: no such file$'

echo "test-check-cli-flags: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
