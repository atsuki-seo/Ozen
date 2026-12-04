#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-silent-cases.py"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

cases=0
failed=0

fresh() {
  rm -rf "$work/plan.md" "$work/silent" "$work/cli"
  mkdir -p "$work/silent" "$work/cli"
  cat > "$work/plan.md" <<'PLAN'
### 4.17 Before

| `outside` | not a row of the table | `NAM001` | S1 |

### 4.18 The silent cases found by the review

| ID | Input (short) | Diagnostic after this plan | Item |
| --- | --- | --- | --- |
| `one-code` | `a \|> b` | `TYP015` | S2 |
| `two-codes` | `x`, `y` | `NAM001`, `TYP001` | S3 |
| `info-code` | `z` | `ASM009` (info) | S4 |
| `texts` | `w` | text `browning: light`, text `shape: pureed` | S5 |
| `on-line` | `v` | text `choice` on the plate line | S6 |
| `two-runs` | `u` | CLI test `cli/lr-two-runs` | S7 |

## 5. Goals
PLAN
  printf 'recipe a {}\n' | tee "$work/silent/one-code.ozen" "$work/silent/two-codes.ozen" "$work/silent/info-code.ozen" \
    "$work/silent/texts.ozen" "$work/silent/on-line.ozen" > /dev/null
  printf 'error TYP015 argumentType one-code.ozen:1:1-1:2 args=["Food", "Value"]: argument type\nexit 1\n' > "$work/silent/one-code.out"
  printf 'error NAM001 undefined two-codes.ozen:1:1-1:2: undefined\nerror TYP001 dimension two-codes.ozen:2:1-2:2: dimension\n' > "$work/silent/two-codes.out"
  printf 'info ASM009 notEvaluated info-code.ozen:1:1-1:2: not evaluated\n' > "$work/silent/info-code.out"
  printf '  %%2 = fry(%%1) : Onion<browning: light>\n  %%3 = blend(%%2) : Onion<shape: pureed>\n' > "$work/silent/texts.out"
  printf '  %%5 = plate perPerson choice { %%2: 1 } on FlatPlate\n' > "$work/silent/on-line.out"
  printf '#!/usr/bin/env bash\n' > "$work/cli/lr-two-runs.sh"
}

# expect NAME LAST_LINE EXIT PATTERN: the checker's last line, its exit status and, unless PATTERN
# is -, a line that matches PATTERN.
expect() {
  local name=$1 last=$2 code=$3 pattern=$4 out status
  cases=$((cases + 1))
  out=$(python3 -B "$checker" --plan "$work/plan.md" "$work/silent" "$work/cli" 2>&1)
  status=$?
  if [ "$(tail -n 1 <<< "$out")" != "$last" ] || [ "$status" -ne "$code" ] \
    || { [ "$pattern" != - ] && ! grep -qE "$pattern" <<< "$out"; }; then
    echo "FAIL $name (exit $status)"
    sed 's/^/  /' <<< "$out"
    failed=$((failed + 1))
  fi
}

ok='silent: 6 rows, 5 goldens, 1 CLI tests, 0 missing, 0 goldens without the codes or texts of their row'
one_missing='silent: 6 rows, 5 goldens, 1 CLI tests, 1 missing, 0 goldens without the codes or texts of their row'
one_without='silent: 6 rows, 5 goldens, 1 CLI tests, 0 missing, 1 goldens without the codes or texts of their row'

fresh
expect same "$ok" 0 -

fresh
rm "$work/silent/one-code.out"
expect no-output "$one_missing" 1 '^one-code: no golden$'

fresh
rm "$work/silent/texts.ozen"
expect no-input "$one_missing" 1 '^texts: no golden$'

fresh
rm "$work/cli/lr-two-runs.sh"
expect no-cli "$one_missing" 1 '^two-runs: no CLI test lr-two-runs\.sh$'

fresh
sed -i '/TYP001/d' "$work/silent/two-codes.out"
expect second-code "$one_without" 1 '^two-codes: the output lacks TYP001$'

fresh
printf 'error NAM001 undefined two-codes.ozen:1:1-1:2 args=["TYP001"]: undefined\n' > "$work/silent/two-codes.out"
expect code-in-args "$one_without" 1 '^two-codes: the output lacks TYP001$'

fresh
printf 'warning ASM009 notEvaluated info-code.ozen:1:1-1:2: not evaluated\n' > "$work/silent/info-code.out"
expect severity "$one_without" 1 '^info-code: the output lacks info ASM009$'

fresh
printf '{"diagnostics":[{"code":"ASM009","severity":"info"}]}\n' > "$work/silent/info-code.out"
expect json "$ok" 0 -

fresh
sed -i '/pureed/d' "$work/silent/texts.out"
expect second-text "$one_without" 1 '^texts: the output lacks text shape: pureed$'

fresh
printf '  %%5 = choice { %%2: 1 }\n  %%6 = plate perPerson %%5 on FlatPlate\n' > "$work/silent/on-line.out"
expect text-other-line "$one_without" 1 '^on-line: the output lacks text choice on the plate line$'

fresh
sed -i '/^| `two-runs`/a | `one-code` | again | `TYP015` | S8 |' "$work/plan.md"
expect listed-twice 'silent: 7 rows, 5 goldens, 1 CLI tests, 1 missing, 0 goldens without the codes or texts of their row' 1 '^one-code: listed twice$'

fresh
sed -i 's/| `TYP015` | S2 |/| TYP015 or so | S2 |/' "$work/plan.md"
expect unreadable 'silent: 6 rows, 4 goldens, 1 CLI tests, 1 missing, 0 goldens without the codes or texts of their row' 1 '^one-code: unreadable expectation: TYP015 or so$'

fresh
sed -i '/^| `/d' "$work/plan.md"
expect empty 'silent: 0 rows, 0 goldens, 0 CLI tests, 0 missing, 0 goldens without the codes or texts of their row' 1 -

echo "check-silent-cases: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
