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
  python3 -B "$here/migrate-states.py" "$@" "$work/$name.ozen" > "$work/$name.log" 2>&1
  status=$?
  if [ "$status" -ne "$want_status" ] || ! cmp -s "$work/$name.ozen" "$work/$name.want"; then
    echo "FAIL $name: status $status, output: $(tr '\n' '|' < "$work/$name.log")" >&2
    diff "$work/$name.want" "$work/$name.ozen" >&2
    failed=$((failed + 1))
  fi
}

cat > "$work/axes.ozen" <<'EOF'
ingredient Onion : Vegetable, Peelable {
  axes: doneness, browning, shape, prep
  leaves: smelly
}
ingredient Egg : Hazard, Refrigerated {
  axes: doneness, shape, prep
  initial: { shape: inShell }
}
ingredient Udon : Noodle {
  axes: doneness, prep
  initial: { doneness: done }
}
ingredient Sugar : Seasoning {
  axes: []
}
ingredient Rice : Grain {
  axes: doneness @source(provisional)
}
ingredient Taro : Vegetable {
  leaves: starch
}
ingredient Kombu : Seasoning
ingredient Water : Liquid {
  axes: doneness
  initial: { doneness: raw }
}
ingredient Batch {
  structural: true
}
EOF
cat > "$work/axes.want" <<'EOF'
ingredient Onion : Vegetable, Peelable {
  axes: doneness, browning, form, skin, surface, hydration
  leaves: smelly
}
ingredient Egg : Hazard, Refrigerated {
  axes: doneness, form, shell, surface, hydration
}
ingredient Udon : Noodle {
  axes: doneness, form, surface, hydration
  initial: { doneness: done, form: clumped }
}
ingredient Sugar : Seasoning {
  axes: form, surface
}
ingredient Rice : Grain {
  axes: doneness, form, surface @source(provisional)
}
ingredient Taro : Vegetable {
  axes: form, surface
  leaves: starch
}
ingredient Kombu : Seasoning { axes: form, surface }
ingredient Water : Liquid {
  axes: []
}
ingredient Batch {
  structural: true
}
EOF
expect axes 0 --only axes

cat > "$work/types.ozen" <<'EOF'
alias Minced = Pork<shape: cut(style: mince) | belly, shape: cut(style: mince)>
action peelIt(x: Food<Peelable, shape: whole | shape: inShell>) -> x<shape: peeled> {
  uses hands
}
action crackIt(x: Food<shape: inShell>) -> x<shape: cracked> {
  uses hands
}
action beatIt(x: Food<shape: cracked>) -> x<shape: beaten> {
  uses hands
}
action fryIt(x: Food<shape != inShell>) -> x<doneness: done, shape: pureed> {
  uses hands
}
action chop(x: Food<shape: peeled | shape: cut>, style: CutStyle, size: Length) -> x<shape: cut(style, size)> {
  uses hands
}
action rinse(x: Food) -> x<prep has washed> {
  uses hands
}
action steep(x: Food<prep has washed>, time: Time) -> x<prep has soaked(time)> {
  uses hands
}
action cook(x: Rice<prep has soaked>) -> x<prep has salted, prep has marinated(soy)> {
  uses hands
}
action pour(soup: Mixture<contains Onion<shape: cut>>) -> soup<prep != washed> {
  uses hands
}
recipe mashed -> Mixture {
  let done = mash(potato, until: shape >= pureed)
  serve done
}
EOF
cat > "$work/types.want" <<'EOF'
alias Minced = Pork<form: pieces(style: mince) | belly, form: pieces(style: mince)>
action peelIt(x: Food<Peelable, form: whole | shell: intact>) -> x<skin: removed> {
  uses hands
}
action crackIt(x: Food<shell: intact>) -> x<shell: open> {
  uses hands
}
action beatIt(x: Food<shell: open>) -> x<form: blended> {
  uses hands
}
action fryIt(x: Food<shell != intact>) -> x<doneness: done, form: blended> {
  uses hands
}
action chop(x: Food<skin: removed | form: pieces>, style: CutStyle, size: Length) -> x<form: pieces(style, size)> {
  uses hands
}
action rinse(x: Food) -> x<surface has wet> {
  uses hands
}
action steep(x: Food<surface has wet>, time: Time) -> x<hydration: soaked(time)> {
  uses hands
}
action cook(x: Rice<hydration: soaked>) -> x<surface has coated(Salt), surface has coated(soy)> {
  uses hands
}
action pour(soup: Mixture<contains Onion<form: pieces>>) -> soup<surface != wet> {
  uses hands
}
recipe mashed -> Mixture {
  let done = mash(potato, until: form >= blended)
  serve done
}
EOF
expect types 0 --only types

cat > "$work/typo-value.ozen" <<'EOF'
action grate(x: Food<shape: peeld>) -> x<shape: grated> {
  uses hands
}
action scrub(x: Food<prep has washd>) -> x<prep has scrubbed, shape: cutt(slice, 3 mm)> {
  uses hands
}
EOF
cat > "$work/typo-value.want" <<'EOF'
action grate(x: Food<form: peeld>) -> x<form: grated> {
  uses hands
}
action scrub(x: Food<surface has washd>) -> x<surface has scrubbed, form: cutt(slice, 3 mm)> {
  uses hands
}
EOF
expect typo-value 0 --only types

cat > "$work/allergen.ozen" <<'EOF'
trait Allergen(kind: AllergenKind)
ingredient Naan : Grain, Allergen(wheat), Allergen(milk) {
  axes: doneness
}
// Allergen(egg) in a comment stays
action check(x: Food<Allergen(egg)>) -> x {
  uses hands
}
EOF
cat > "$work/allergen.want" <<'EOF'
trait Allergen<kind: AllergenKind>
ingredient Naan : Grain, Allergen<wheat>, Allergen<milk> {
  axes: doneness
}
// Allergen(egg) in a comment stays
action check(x: Food<Allergen<egg>>) -> x {
  uses hands
}
EOF
expect allergen 0 --only allergen

cat > "$work/toss.ozen" <<'EOF'
recipe salad -> Mixture {
  let tossed = toss([lettuce, tomato])
  let again = tossed |> toss
  let tossing = "toss(x)"
  serve again
}
EOF
cat > "$work/toss.want" <<'EOF'
recipe salad -> Mixture {
  let tossed = mix([lettuce, tomato])
  let again = tossed |> mix
  let tossing = "toss(x)"
  serve again
}
EOF
expect toss 0 --only toss

cat > "$work/toss-own.ozen" <<'EOF'
action toss(x: Food) -> x<doneness: done> {
  uses hands
}
recipe salad -> Mixture {
  serve toss(lettuce)
}
EOF
cp "$work/toss-own.ozen" "$work/toss-own.want"
expect toss-own 0 --only toss

cat > "$work/conversion.ozen" <<'EOF'
ingredient CookedRice : Grain {
  axes: doneness, prep
  initial: { doneness: done }
  leaves: starch
}
ingredient WhippedCream : Dairy, Refrigerated, RawEdible {
  axes: []
  leaves: oil
}
action steamRice(x: Rice<doneness: raw>) -> CookedRice {
  uses hands
}
action whipIt(x: Food<Liquid>, time: Time) -> WhippedCream {
  uses hands
}
action mixRice(x: Rice, y: Food) -> CookedRice {
  uses hands
}
action pack(x: Rice) -> Paste {
  uses hands
}
recipe gohan -> CookedRice {
  serve steamRice(rice)
}
EOF
cat > "$work/conversion.want" <<'EOF'
alias CookedRice = Rice<doneness: done>
alias WhippedCream = Cream<form: foam>
action steamRice(x: Rice<doneness: raw>) -> x<doneness: done> {
  uses hands
}
action whipIt(x: Food<Liquid>, time: Time) -> x<form: foam> {
  uses hands
}
action mixRice(x: Rice, y: Food) -> CookedRice {
  uses hands
}
action pack(x: Rice) -> Paste {
  uses hands
}
recipe gohan -> CookedRice {
  serve steamRice(rice)
}
EOF
expect conversion 0 --only conversion

cat > "$work/options.ozen" <<'EOF'
options quiet {
  allow: ["undercooked", "SAF"]
  warn: "unusedValue"
  deny: [
    "leftoverPart", // "vagueAmount" stays in the comment
    "not a name"
  ]
  strict: on
}
recipe note -> Text {
  serve "allow: [\"x\"]"
}
EOF
cat > "$work/options.want" <<'EOF'
options quiet {
  allow: [undercooked, SAF]
  warn: unusedValue
  deny: [
    leftoverPart, // "vagueAmount" stays in the comment
    "not a name"
  ]
  strict: on
}
recipe note -> Text {
  serve "allow: [\"x\"]"
}
EOF
expect options 0 --only options

cat > "$work/temp.ozen" <<'EOF'
ingredient Milk : Dairy, Refrigerated {
  axes: doneness
}
ingredient Ice : Frozen {
  axes: []
  leaves: light
}
ingredient Rice : Grain {
  axes: doneness
  initial: { doneness: done }
}
ingredient Kombu : Seasoning
ingredient Odd : Grain {
  axes: doneness
  initial: raw
}
ingredient Batch {
  structural: true
}
EOF
cat > "$work/temp.want" <<'EOF'
ingredient Milk : Dairy, Refrigerated {
  axes: doneness, temp
  initial: { temp: chilled }
}
ingredient Ice : Frozen {
  axes: temp
  initial: { temp: frozen }
  leaves: light
}
ingredient Rice : Grain {
  axes: doneness, temp
  initial: { doneness: done, temp: room }
}
ingredient Kombu : Seasoning { axes: temp; initial: { temp: room } }
ingredient Odd : Grain {
  axes: doneness, temp
  initial: raw
}
ingredient Batch {
  structural: true
}
EOF
expect temp 0 --only temp

cat > "$work/waits.ozen" <<'EOF'
action idle(x: Food) -> x {
  uses hands
  takes 1 min
}
action stir(x: Food) -> x { takes 0 s }
action press(x: Food) -> x
  @deprecated {
  uses hands; takes 1 min
}
action hold(x: Food) -> x
action pair(x: Food, y: Food<Vegetable>) -> x {
  uses hands
}
action place(x: Food) -> x {
  uses hands, Vessel
}
action gather(x: Food) -> x {
  combine: true
}
action wait(x: Food) -> x {
  waits: true
}
action heat(x: Food, time: Time) -> x<doneness: done> {
  uses hands
}
action serveIt(x: Food) {
  uses hands
}
EOF
cat > "$work/waits.want" <<'EOF'
action idle(x: Food) -> x {
  uses hands
  takes 1 min
  waits: true
}
action stir(x: Food) -> x { takes 0 s; waits: true }
action press(x: Food) -> x
  @deprecated {
  uses hands; takes 1 min
  waits: true
}
action hold(x: Food) -> x { waits: true }
action pair(x: Food, y: Food<Vegetable>) -> x {
  uses hands
}
action place(x: Food) -> x {
  uses hands, Vessel
}
action gather(x: Food) -> x {
  combine: true
}
action wait(x: Food) -> x {
  waits: true
}
action heat(x: Food, time: Time) -> x<doneness: done> {
  uses hands
}
action serveIt(x: Food) {
  uses hands
}
EOF
expect waits 0 --only waits

cat > "$work/user-axis.ozen" <<'EOF'
axis shape : { round, square }
axis temp : { cold, hot }
ingredient Dough : Grain {
  axes: shape, temp
}
action roll(x: Food<shape: square>) -> x<shape: round> {
  uses hands
}
EOF
cp "$work/user-axis.ozen" "$work/user-axis.want"
expect user-axis 0 --only types,temp

cat > "$work/std-axis.ozen" <<'EOF'
axis temp : level { frozen, chilled, room, warm, hot, boiling }
ingredient Dough : Grain {
  axes: doneness
}
EOF
cat > "$work/std-axis.want" <<'EOF'
axis temp : level { frozen, chilled, room, warm, hot, boiling }
ingredient Dough : Grain {
  axes: doneness, temp
  initial: { temp: room }
}
EOF
expect std-axis 0 --only temp

cat > "$work/only.ozen" <<'EOF'
ingredient Udon : Noodle, Allergen(wheat) {
  axes: doneness, shape
}
action rinse(x: Food<shape: whole>) -> x<prep has washed> {
  uses hands
}
action idle(x: Food) -> x {
  uses hands
}
recipe salad -> Mixture {
  serve toss(udon)
}
EOF
cat > "$work/only.want" <<'EOF'
ingredient Udon : Noodle, Allergen<wheat> {
  axes: doneness, shape
}
action rinse(x: Food<form: whole>) -> x<surface has wet> {
  uses hands
}
action idle(x: Food) -> x {
  uses hands
}
recipe salad -> Mixture {
  serve toss(udon)
}
EOF
for name in only-unknown check; do
  cp "$work/only.ozen" "$work/$name.ozen"
  cp "$work/only.ozen" "$work/$name.want"
done
expect only 0 --only types,allergen
expect only-unknown 2 --only types,shapes

cat > "$work/idempotent.ozen" <<'EOF'
ingredient Egg : Hazard, Refrigerated, Allergen(egg) {
  axes: doneness, shape, prep
  initial: { shape: inShell }
}
ingredient Udon : Noodle {
  axes: doneness, temp
  initial: { temp: room }
}
ingredient Kombu : Seasoning
action rinse(x: Food<shape: whole>) -> x<prep has washed> {
  uses hands
}
action idle(x: Food) -> x {
  uses hands
}
action steamRice(x: Rice) -> CookedRice {
  uses hands
}
options quiet {
  deny: ["vagueAmount"]
}
recipe salad -> Mixture {
  serve toss(udon)
}
EOF
cat > "$work/idempotent.want" <<'EOF'
ingredient Egg : Hazard, Refrigerated, Allergen<egg> {
  axes: doneness, form, shell, surface, hydration, temp
  initial: { temp: chilled }
}
ingredient Udon : Noodle {
  axes: doneness, temp, form, surface
  initial: { temp: room, form: clumped }
}
ingredient Kombu : Seasoning { axes: form, surface, temp; initial: { temp: room } }
action rinse(x: Food<form: whole>) -> x<surface has wet> {
  uses hands
}
action idle(x: Food) -> x {
  uses hands
  waits: true
}
action steamRice(x: Rice) -> x<doneness: done> {
  uses hands
}
options quiet {
  deny: [vagueAmount]
}
recipe salad -> Mixture {
  serve mix(udon)
}
EOF
expect idempotent 0
expect idempotent 0

printf 'recipe plain -> Mixture {  \r\n\tlet cut = chop(onion, dice) // shape: whole, prep has washed\r\n  serve "toss(Allergen(egg))"\n}' > "$work/untouched.ozen"
printf 'action heat(x: Food<form: whole>) -> x<doneness: done>   {\n\n  uses hands\n}\n\n\n' >> "$work/untouched.ozen"
cp "$work/untouched.ozen" "$work/untouched.want"
expect untouched 0

: > "$work/empty-input.ozen"
: > "$work/empty-input.want"
expect empty-input 0

cases=$((cases + 1))
python3 -B "$here/migrate-states.py" > "$work/no-files.log" 2>&1
if [ $? -ne 0 ] || ! grep -qx 'migrate-states: 0 files, 0 changed' "$work/no-files.log"; then
  echo "FAIL no-files: $(tr '\n' '|' < "$work/no-files.log")" >&2
  failed=$((failed + 1))
fi

expect check 1 --check
if ! grep -q "^would change: .*check.ozen$" "$work/check.log"; then
  echo "FAIL check: the changed file is not named: $(tr '\n' '|' < "$work/check.log")" >&2
  failed=$((failed + 1))
fi

echo "test-migrate-states: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
