#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-estimates-data.py"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

cases=0
failed=0

fresh() {
  rm -rf "$work/old" "$work/new"
  mkdir -p "$work/old/units" "$work/new"
  cat > "$work/old/prelude.ozen" <<'OZEN'
// enum Hardness { commented, out }
enum Hardness { soft, medium, hard }
property nominalCutSize = { roughChop: 30 mm } @source(provisional)
ingredient Onion : Vegetable {
  axes: doneness, shape
  props {
    density: 1 g/ml
    hardness: medium
    heating {
      simmer {
        heatUp: 3..5 min @source(provisional)
        at: 10 mm
      }
    }
  }
}
kind Pot {
  props {
    heating {
      simmer {
        heatUp: 1 min
      }
    }
  }
}
OZEN
  cat > "$work/new/prelude.ozen" <<'OZEN'
enum Hardness { soft, medium, hard }
property nominalCutSize = { roughChop: 30 mm } @source(provisional)
OZEN
  cat > "$work/new/ingredients.ozen" <<'OZEN'
extend ingredient Onion {
  estimates {
    hardness: medium
    heating {
      simmer {
        heatUp: 3..5 min @source(provisional)
        at: 10 mm
      }
    }
  }
}
OZEN
  python3 -B "$checker" --dump "$work/old" > "$work/base.txt"
}

# check NAME EXIT LAST_LINE [STDOUT_PATTERN]
check() {
  local name=$1 want_exit=$2 want_line=$3 want_out=${4:-} out status=0
  cases=$((cases + 1))
  out=$(python3 -B "$checker" --base "$work/base.txt" "$work/new" 2> "$work/err") || status=$?
  if [ "$status" != "$want_exit" ] || [ "$(tail -n 1 <<< "$out")" != "$want_line" ] ||
     { [ -n "$want_out" ] && ! grep -qF -- "$want_out" <<< "$out"; }; then
    failed=$((failed + 1))
    echo "FAIL $name: exit $status, '$(tail -n 1 <<< "$out")', stderr '$(tr '\n' ' ' < "$work/err")'" >&2
  fi
}

fresh
cases=$((cases + 1))
if [ "$(cut -f1 "$work/base.txt" | tr '\n' ' ')" != "enum Hardness property nominalCutSize ingredient Onion.hardness ingredient Onion.heating.simmer.heatUp ingredient Onion.heating.simmer.at " ]; then
  failed=$((failed + 1))
  echo "FAIL the dump of props: $(cut -f1 "$work/base.txt" | tr '\n' ' ')" >&2
fi

fresh
check "the same values moved from props to an estimates section" 0 "same: 5 values, 0 differ"

fresh
sed -i 's/heatUp: 3\.\.5 min/heatUp: 3..6 min/' "$work/new/ingredients.ozen"
check "a changed range" 1 "same: 5 values, 1 differ" "differs: ingredient Onion.heating.simmer.heatUp"

fresh
sed -i 's/heatUp: 3\.\.5 min @source(provisional)/heatUp: 3..5 min/' "$work/new/ingredients.ozen"
check "a source that is gone" 1 "same: 5 values, 1 differ" "differs: ingredient Onion.heating.simmer.heatUp"

fresh
sed -i 's/        at: 10 mm/        at: 10 mm @source(provisional)/' "$work/new/ingredients.ozen"
check "a source that was not there" 1 "same: 5 values, 1 differ" "differs: ingredient Onion.heating.simmer.at"

fresh
sed -i '/hardness: medium/d' "$work/new/ingredients.ozen"
check "a value that is missing" 1 "same: 5 values, 1 differ" "-> missing"

fresh
sed -i 's/enum Hardness { soft, medium, hard }/enum Hardness { soft, hard }/' "$work/new/prelude.ozen"
check "an enum with a value less" 1 "same: 5 values, 1 differ" "differs: enum Hardness"

fresh
sed -i 's/roughChop: 30 mm/roughChop: 25 mm/' "$work/new/prelude.ozen"
check "another nominal size" 1 "same: 5 values, 1 differ" "differs: property nominalCutSize"

fresh
sed -i 's/^        at: 10 mm$/        at: 10 mm\n        soften: 5..10 min/' "$work/new/ingredients.ozen"
check "a value that the record does not have" 1 "same: 5 values, 1 differ" "not in the record: ingredient Onion.heating.simmer.soften"

fresh
cp "$work/new/ingredients.ozen" "$work/new/again.ozen"
check "values written twice" 1 "same: 5 values, 3 differ"

fresh
printf 'kind Pot {\n  estimates {\n    hardness: soft\n  }\n}\n' >> "$work/new/ingredients.ozen"
check "a section of something that is not an ingredient" 0 "same: 5 values, 0 differ"

fresh
: > "$work/base.txt"
check "an empty record" 1 "same: 0 values, 5 differ"

cases=$((cases + 1))
status=0
python3 -B "$checker" "$work/new" > /dev/null 2>&1 || status=$?
if [ "$status" != 2 ]; then
  failed=$((failed + 1))
  echo "FAIL neither --dump nor --base: exit $status" >&2
fi

echo "test-check-estimates-data: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
