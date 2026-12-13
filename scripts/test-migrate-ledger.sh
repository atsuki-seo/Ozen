#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0

expect() {
  local name=$1 want_status=$2 status
  shift 2
  cases=$((cases + 1))
  python3 -B "$here/migrate-ledger.py" "$@" "$work/$name.ozen" > "$work/$name.log" 2>&1
  status=$?
  if [ "$status" -ne "$want_status" ] || ! cmp -s "$work/$name.ozen" "$work/$name.want"; then
    echo "FAIL $name: status $status, output: $(tr '\n' '|' < "$work/$name.log")" >&2
    diff "$work/$name.want" "$work/$name.ozen" >&2
    failed=$((failed + 1))
  fi
}

cat > "$work/names.ozen" <<'EOF'
// args: check --deny leftoverPart --allow unusedValue
// unusedValue in a comment stays
recipe bowl @allow(unusedValue) {
  ingredients {
    dashi: Dashi 400 ml @allow("unusedValue")
  }
  let (portion, rest) = split(rice, 100 g) @expect(leftoverPart)
  let coddled = egg |> coddle @allow(lightlyCookedEgg)
  serve "unusedValue is a string"
}
options quiet {
  allow: [leftoverPart, unusedValueOld, unused]
  deny: unusedValue
}
property strict = diagnostics(leftoverPart, vagueAmount)
EOF
cat > "$work/names.want" <<'EOF'
// args: check --deny unended --allow unended
// unusedValue in a comment stays
recipe bowl @allow(unended) {
  ingredients {
    dashi: Dashi 400 ml @allow("unended")
  }
  let (portion, rest) = split(rice, 100 g) @expect(unended)
  let coddled = egg |> coddle @allow(lightlyCooked)
  serve "unusedValue is a string"
}
options quiet {
  allow: [unended, unusedValueOld, unused]
  deny: unended
}
property strict = diagnostics(unended, vagueAmount)
EOF
expect names 0 --only names

cat > "$work/discard.ozen" <<'EOF'
// args: check
recipe soup {
  ingredients {
    rice: 300 g
    salt: 1 g
    onion: 1 pcs
  }
  let washed = wash(rice)
  let (portion, rest) = split(washed, 100 g)
  let (head, collar, back) = buri |> fillet
  let other = peel(onion)
  fry(portion, 1 min)
  if servings > 1 { let bean = wash(collar) } else { let corn = fry(back, 1 min) }
  let long = cut(other, slice)
    |> fry(2 min)
  serve main {
    plate perPerson on Bowl { long }
  }
}
recipe tea {
  ingredients { milk: 1 cup }
}
EOF
cat > "$work/discard.out" <<'EOF'
warning LIN005 unusedValue discard.ozen:5:5-5:9 args=["salt", "Salt"]: unused value
info LIN003 leftoverPart discard.ozen:9:17-9:21 args=["rest", "200 g"]: leftover part
info LIN003 leftoverPart discard.ozen:10:8-10:12 args=["head", "0.15..0.2 pcs"]: leftover part
info LIN003 leftoverPart discard.ozen:10:8-10:12 args=["head", "0.15..0.2 pcs"]: leftover part
warning LIN005 unusedValue discard.ozen:12:3-12:18 args=["fry(portion, 1 min)", "Rice"]: unused value
warning LIN005 unusedValue discard.ozen:13:25-13:29 args=["bean", "Buri"]: unused value
warning LIN005 unusedValue other.ozen:11:7-11:12 args=["other", "Onion"]: unused value
warning LIN005 unusedValue discard.ozen:21:17-21:21 args=["milk", "Milk"]: unused value
result ok errors=0 warnings=4 infos=2
EOF
cat > "$work/discard.want" <<'EOF'
// args: check
recipe soup {
  ingredients {
    rice: 300 g
    salt: 1 g
    onion: 1 pcs
  }
  discard(salt)
  let washed = wash(rice)
  let (portion, rest) = split(washed, 100 g)
  discard(rest)
  let (head, collar, back) = buri |> fillet
  discard(head)
  let other = peel(onion)
  discard(fry(portion, 1 min))
  if servings > 1 { let bean = wash(collar)
    discard(bean)
  } else { let corn = fry(back, 1 min) }
  let long = cut(other, slice)
    |> fry(2 min)
  serve main {
    plate perPerson on Bowl { long }
  }
}
recipe tea {
  ingredients { milk: 1 cup }
  discard(milk)
}
EOF
expect discard 0 --only discard

mkdir -p "$work/sample"
cat > "$work/sample/package.ozen" <<'EOF'
package sample {
  version: "1.0.0"
}
EOF
cat > "$work/sample/fish.ozen" <<'EOF'
recipe fish {
  ingredients { buri: 1 pcs }
  let (head, back, skin) = buri |> fillet
  serve main {
    plate perPerson on FlatPlate { back }
  }
}
EOF
cat > "$work/fake-ozen" <<'EOF'
#!/usr/bin/env bash
[ "$*" = "check --format json" ] && [ -f package.ozen ] || exit 2
printf '%s' '{"files":["fish.ozen","package.ozen"],"diagnostics":['
printf '%s' '{"code":"SCH009","span":{"file":0,"start":{"line":1,"column":8}},"args":["60 s"]},'
printf '%s' '{"code":"LIN003","span":{"file":0,"start":{"line":3,"column":8}},"args":["head","100 g"]},'
printf '%s' '{"code":"LIN003","span":{"file":0,"start":{"line":3,"column":20}},"args":["skin","20 g"]},'
printf '%s\n' '{"code":"LIN003","span":{"file":1,"start":{"line":1,"column":1}},"args":["package","1 g"]}]}'
EOF
chmod +x "$work/fake-ozen"
cat > "$work/discard-sample.want" <<'EOF'
recipe fish {
  ingredients { buri: 1 pcs }
  let (head, back, skin) = buri |> fillet
  discard(head)
  discard(skin)
  serve main {
    plate perPerson on FlatPlate { back }
  }
}
EOF
cases=$((cases + 1))
cp "$work/sample/package.ozen" "$work/package.want"
python3 -B "$here/migrate-ledger.py" --only discard --ozen "$work/fake-ozen" "$work/sample/fish.ozen" \
  "$work/sample/package.ozen" > "$work/discard-sample.log" 2>&1
python3 -B "$here/migrate-ledger.py" --only discard "$work/sample/fish.ozen" >> "$work/discard-sample.log" 2>&1
if ! cmp -s "$work/sample/fish.ozen" "$work/discard-sample.want" || \
    ! cmp -s "$work/sample/package.ozen" "$work/package.want"; then
  echo "FAIL discard-sample: $(tr '\n' '|' < "$work/discard-sample.log")" >&2
  diff "$work/discard-sample.want" "$work/sample/fish.ozen" >&2
  failed=$((failed + 1))
fi

cat > "$work/medium.ozen" <<'EOF'
recipe eggs {
  ingredients {
    egg: 2 pcs
    carrot: 1 pcs
  }
  let boiled = egg |> boil(10 min) |> peel
  let soft = boil(carrot, 5 min)
  let half = potato |> parboil(3 min, until: doneness >= par)
}
recipe inline {
  ingredients { onion: 1 pcs, boilingWater: 2 L }
  let done = onion |> peel |> boil
}
recipe bare {
  let done = boil(make inline, 3 min)
}
recipe given {
  ingredients {
    egg: 1 pcs
    water: 1 L
  }
  let boiled = boil(egg, boilWater(water), 10 min)
}
menu dinner {
  let warm = parboil(make bare, 1 min)
  serve main {
    plate perPerson on Bowl { warm }
  }
}
EOF
cat > "$work/medium.want" <<'EOF'
recipe eggs {
  ingredients {
    egg: 2 pcs
    carrot: 1 pcs
    boilingWater: Water 1 L
    boilingWater2: Water 1 L
    boilingWater3: Water 1 L
  }
  let boiled = egg |> boil(boilWater(boilingWater), 10 min) |> peel
  let soft = boil(carrot, boilWater(boilingWater2), 5 min)
  let half = potato |> parboil(boilWater(boilingWater3), 3 min, until: doneness >= par)
}
recipe inline {
  ingredients { onion: 1 pcs, boilingWater: 2 L, boilingWater2: Water 1 L }
  let done = onion |> peel |> boil(boilWater(boilingWater2))
}
recipe bare {
  ingredients {
    boilingWater: Water 1 L
  }
  let done = boil(make inline, boilWater(boilingWater), 3 min)
}
recipe given {
  ingredients {
    egg: 1 pcs
    water: 1 L
  }
  let boiled = boil(egg, boilWater(water), 10 min)
}
menu dinner {
  let warm = parboil(make bare, boilWater(buy Water 1 L), 1 min)
  serve main {
    plate perPerson on Bowl { warm }
  }
}
EOF
expect medium 0 --only medium

cat > "$work/medium-liquid.ozen" <<'EOF'
recipe soup {
  ingredients {
    dashi: 400 ml
    stock: Dashi 200 ml
    milk: Milk 200 ml
  }
  let hot = boil(dashi, 5 min) @vessel(Pot)
  let again = boil(hot, 1 min)
  let warm = stock |> boil(3 min)
  let both = boil([milk, again], 2 min)
}
EOF
cat > "$work/medium-liquid.want" <<'EOF'
recipe soup {
  ingredients {
    dashi: 400 ml
    stock: Dashi 200 ml
    milk: Milk 200 ml
    boilingWater: Water 1 L
  }
  let hot = simmer(dashi, 5 min) @vessel(Pot)
  let again = simmer(hot, 1 min)
  let warm = stock |> simmer(3 min)
  let both = boil([milk, again], boilWater(boilingWater), 2 min)
}
EOF
expect medium-liquid 0 --only medium

cat > "$work/medium-water.ozen" <<'EOF'
recipe tea {
  ingredients {
    water: 300 ml
    cold: Water 200 ml
  }
  let boiled = boil(water, 3 min)
  let hot = cold |> boil(2 min)
}
recipe fake {
  ingredients { water: Dashi 200 ml }
  let boiled = boil(water, 3 min)
}
EOF
cat > "$work/medium-water.want" <<'EOF'
recipe tea {
  ingredients {
    water: 300 ml
    cold: Water 200 ml
  }
  let boiled = boilWater(water)
  let hot = cold |> boilWater
}
recipe fake {
  ingredients { water: Dashi 200 ml }
  let boiled = simmer(water, 3 min)
}
EOF
expect medium-water 0 --only medium

cat > "$work/absorb.ozen" <<'EOF'
recipe gohan {
  ingredients {
    rice: 300 g
  }
  let cooked = rice |> wash |> soak |> cookRice
}
recipe gou {
  ingredients { rice: 2 gou }
  let soaked = soak(rice, 30 min)
  let cooked = cookRice(soaked)
}
recipe serving {
  ingredients {
    rice: Rice 75..80 g per serving @source(provisional)
  }
  let cooked = cookRice(soak(rice))
}
recipe big {
  ingredients { kome: Rice 1.2 kg, salt: 1 g }
  let cooked = cookRice([soak(kome), salt])
}
recipe unread {
  ingredients {
    rice: [any amount]
  }
  let cooked = cookRice(soak(rice))
}
recipe done {
  ingredients {
    rice: 300 g
    water: 450 ml
  }
  let cooked = cookRice(soak(rice), water)
}
menu dinner {
  let cooked = cookRice(make gohan)
  serve main {
    plate perPerson on RiceBowl { cooked }
  }
}
EOF
cat > "$work/absorb.want" <<'EOF'
recipe gohan {
  ingredients {
    rice: 300 g
    riceWater: Water 450 ml
  }
  let cooked = rice |> wash |> soak |> cookRice(riceWater)
}
recipe gou {
  ingredients { rice: 2 gou, riceWater: Water 2.4 gou }
  let soaked = soak(rice, 30 min)
  let cooked = cookRice(soaked, riceWater)
}
recipe serving {
  ingredients {
    rice: Rice 75..80 g per serving @source(provisional)
    riceWater: Water 112.5..120 ml per serving
  }
  let cooked = cookRice(soak(rice), riceWater)
}
recipe big {
  ingredients { kome: Rice 1.2 kg, salt: 1 g, riceWater: Water 1.8 L }
  let cooked = cookRice([soak(kome), salt], riceWater)
}
recipe unread {
  ingredients {
    rice: [any amount]
    riceWater: Water 400 ml
  }
  let cooked = cookRice(soak(rice), riceWater)
}
recipe done {
  ingredients {
    rice: 300 g
    water: 450 ml
  }
  let cooked = cookRice(soak(rice), water)
}
menu dinner {
  let cooked = cookRice(make gohan, buy Water 400 ml)
  serve main {
    plate perPerson on RiceBowl { cooked }
  }
}
EOF
expect absorb 0 --only absorb

cat > "$work/min-doneness.ozen" <<'EOF'
ingredient Scallop : Fish, Hazard {
  axes: doneness, form, surface, temp
  props {
    density: 1.0 g/ml
    safeDoneness: par
  }
}
ingredient Oyster : Fish, Hazard {
  axes: doneness, form, surface, temp
  props {
    minDoneness: done
    safeDoneness: raw
  }
}
ingredient Clam : Fish { props { safeDoneness: done } }
// safeDoneness in a comment stays
EOF
cat > "$work/min-doneness.want" <<'EOF'
ingredient Scallop : Fish, Hazard {
  axes: doneness, form, surface, temp
  props {
    density: 1.0 g/ml
    minDoneness: par
  }
}
ingredient Oyster : Fish, Hazard {
  axes: doneness, form, surface, temp
  props {
    minDoneness: done
  }
}
ingredient Clam : Fish { props { minDoneness: done } }
// safeDoneness in a comment stays
EOF
expect min-doneness 0 --only min-doneness

cat > "$work/raw-edible.ozen" <<'EOF'
trait Sashimi : Fish, RawEdible
ingredient Tuna : Sashimi {
  axes: doneness, form, surface, temp
}
ingredient Nori : Vegetable, RawEdible {
  axes: form, surface, temp
  props {
    density: 0.3 g/ml
  }
}
ingredient Paste : RawEdible {
  axes: form, surface, temp
}
ingredient Kelp : RawEdible
ingredient Egg2 : RawEdible, Hazard {
  props {
    safeDoneness: par
  }
}
ingredient Shallot : Vegetable {
  axes: form, surface, temp
  parts {
    bulb {
      traits: RawEdible
    }
    leaf {
      traits: Fatty, RawEdible
      props {
        yield: 10 %
      }
    }
  }
}
rule afterMuddy after Soiled: wash before RawEdible
action serveRaw(x: Food<RawEdible>) -> x {
  uses hands
}
EOF
cat > "$work/raw-edible.want" <<'EOF'
trait Sashimi : Fish
ingredient Tuna : Sashimi {
  axes: doneness, form, surface, temp
  props {
    minDoneness: raw
  }
}
ingredient Nori : Vegetable {
  axes: form, surface, temp
  props {
    density: 0.3 g/ml
    minDoneness: raw
  }
}
ingredient Paste {
  axes: form, surface, temp
  props {
    minDoneness: raw
  }
}
ingredient Kelp {
  props {
    minDoneness: raw
  }
}
ingredient Egg2 : Hazard {
  props {
    safeDoneness: par
  }
}
ingredient Shallot : Vegetable {
  axes: form, surface, temp
  parts {
    bulb {
      props {
        minDoneness: raw
      }
    }
    leaf {
      traits: Fatty
      props {
        yield: 10 %
        minDoneness: raw
      }
    }
  }
}
rule afterMuddy after Soiled: wash before RawEdible
action serveRaw(x: Food<RawEdible>) -> x {
  uses hands
}
EOF
expect raw-edible 0 --only raw-edible

cat > "$work/only.ozen" <<'EOF'
ingredient Clam : Fish, RawEdible {
  props {
    safeDoneness: par
  }
}
recipe soup @allow(unusedValue) {
  ingredients {
    egg: 1 pcs
    rice: 300 g
  }
  let boiled = boil(egg, 10 min)
  let cooked = rice |> soak |> cookRice
}
EOF
cat > "$work/only.want" <<'EOF'
ingredient Clam : Fish, RawEdible {
  props {
    minDoneness: par
  }
}
recipe soup @allow(unended) {
  ingredients {
    egg: 1 pcs
    rice: 300 g
  }
  let boiled = boil(egg, 10 min)
  let cooked = rice |> soak |> cookRice
}
EOF
expect only 0 --only names,min-doneness
cp "$work/only.ozen" "$work/only-unknown.ozen"
cp "$work/only.ozen" "$work/only-unknown.want"
expect only-unknown 2 --only names,medium,boil

cat > "$work/idempotent.ozen" <<'EOF'
// args: check --deny unusedValue
ingredient Clam : Fish, RawEdible {
  props {
    safeDoneness: par
  }
}
recipe soup {
  ingredients {
    egg: 1 pcs
    rice: 300 g
    salt: 1 g
  }
  let boiled = egg |> boil(10 min)
  let cooked = cookRice(soak(rice))
  let extra = wash(boiled)
}
EOF
cat > "$work/idempotent.out" <<'EOF'
error LIN005 unusedValue idempotent.ozen:11:5-11:9 args=["salt", "Salt"]: unused value
error LIN005 unusedValue idempotent.ozen:15:7-15:12 args=["extra", "Egg"]: unused value
EOF
cat > "$work/idempotent.want" <<'EOF'
// args: check --deny unended
ingredient Clam : Fish {
  props {
    minDoneness: par
  }
}
recipe soup {
  ingredients {
    egg: 1 pcs
    rice: 300 g
    salt: 1 g
    boilingWater: Water 1 L
    riceWater: Water 450 ml
  }
  discard(salt)
  let boiled = egg |> boil(boilWater(boilingWater), 10 min)
  let cooked = cookRice(soak(rice), riceWater)
  let extra = wash(boiled)
  discard(extra)
}
EOF
expect idempotent 0
expect idempotent 0

printf 'recipe plain {  \r\n\tingredients { rice: 300 g }\r\n  let cooked = cookRice(soak(rice), water) // boil(x, 1 min)\r\n' > "$work/untouched.ozen"
printf '  let soft = boil(egg, boilWater(water), 3 min) @allow(unended)\n  serve "unusedValue safeDoneness"\n}' >> "$work/untouched.ozen"
printf '\n\nrule r1 after Soiled: wash before RawEdible   \n\n' >> "$work/untouched.ozen"
cp "$work/untouched.ozen" "$work/untouched.want"
expect untouched 0

: > "$work/empty-input.ozen"
: > "$work/empty-input.want"
expect empty-input 0

cases=$((cases + 1))
python3 -B "$here/migrate-ledger.py" > "$work/no-files.log" 2>&1
if [ $? -ne 0 ] || ! grep -qx 'migrate-ledger: 0 files, 0 changed' "$work/no-files.log"; then
  echo "FAIL no-files: $(tr '\n' '|' < "$work/no-files.log")" >&2
  failed=$((failed + 1))
fi

cp "$work/only.ozen" "$work/check.ozen"
cp "$work/only.ozen" "$work/check.want"
expect check 1 --check
if ! grep -q "^would change: .*check.ozen$" "$work/check.log"; then
  echo "FAIL check: no 'would change' line" >&2
  failed=$((failed + 1))
fi

echo "test-migrate-ledger: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
