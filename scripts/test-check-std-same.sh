#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-std-same.py"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

cat > "$work/ozen" <<'STUB'
#!/usr/bin/env bash
[ "$1 $2" = "debug definitions" ] || exit 64
dir=$(dirname "$0")
[ ! -e "$dir/exit-status" ] || exit "$(cat "$dir/exit-status")"
cat "$dir/now.json"
STUB
chmod +x "$work/ozen"

none='"annotations":[]'
unattended='{"name":"unattended","args":[]}'
provisional='{"name":"source","args":["provisional"]}'
cooker_spec='{"name":"source","args":["cookerSpec"]}'
done_alts='[[{"axis":"doneness","op":":","value":"done"}]]'
time_param='{"name":"time","type":{"text":"Time in 0 s<..","form":"RangedType","items":[{"text":"Time","name":"Time"},{"text":"0 s<..","form":"RangeAbove","items":[]}]},"default":null}'
heat_type='{"text":"Heat","name":"Heat"}'
stove='{"text":"HeatSource<stovetop>","name":"HeatSource","alts":[[{"bare":"stovetop"}]]}'
pot='{"text":"Pot","name":"Pot"}'
hands='{"text":"hands","name":"hands"}'
soaked_rice='{"text":"Rice<prep has soaked>","name":"Rice","alts":[[{"axis":"prep","op":"has","value":"soaked"}]]}'
structural="{\"field\":\"structural\",\"values\":[{\"text\":\"true\",$none}],$none}"
axes="{\"field\":\"axes\",\"values\":[{\"text\":\"doneness\",$none},{\"text\":\"prep\",$none}],$none}"

leaves() {
  printf '{"field":"leaves","values":[{"text":"%s",%s}],%s}' "$1" "$none" "$none"
}

# One definition per line, so that a case can change or delete a single action with sed.
cat > "$work/old.json" <<EOF
{"schemaVersion":1,"files":[],"definitions":[
{"kind":"action","name":"simmer","module":"std.prelude","output":{"text":"T<doneness: done>","name":"T","alts":$done_alts},"params":[{"name":"x","type":{"text":"T","name":"T"},"default":null},$time_param,{"name":"heat","type":$heat_type,"default":{"text":"low",$none}}],"members":[{"uses":[$stove,$pot],"for":null,"annotations":[$unattended]},$(leaves 'x on Pot')],$none}
,{"kind":"action","name":"boilWater","module":"std.prelude","output":{"text":"Water<doneness: done>","name":"Water","alts":$done_alts},"params":[{"name":"x","type":{"text":"Water","name":"Water"},"default":null}],"members":[{"uses":[$stove,$pot],"for":{"text":"5..10 min",$none},"annotations":[$unattended,$provisional]}],$none}
,{"kind":"action","name":"cookRice","module":"std.prelude","output":{"text":"CookedRice","name":"CookedRice"},"params":[{"name":"x","type":$soaked_rice,"default":null}],"members":[{"variant":"cooker","members":[{"uses":[{"text":"RiceCooking","name":"RiceCooking"}],"for":{"text":"42..54 min",$none},"annotations":[$unattended,$cooker_spec]},$(leaves 'starch on RiceCooker')],$none},{"variant":"pot","members":[{"uses":[$hands,$stove,$pot],"for":{"text":"25..35 min",$none},"annotations":[$provisional]},$(leaves 'starch on Pot'),{"steps":"{ boil; simmer; rest }"}],$none}],$none}
,{"kind":"action","name":"fillet","module":"std.prelude","output":{"text":"(T<head>, T<guts>)","form":"TupleType","items":[{"text":"T<head>","name":"T","alts":[[{"bare":"head"}]]},{"text":"T<guts>","name":"T","alts":[[{"bare":"guts"}]]}]},"params":[{"name":"x","type":{"text":"T<RoundFish>","name":"T","alts":[[{"bare":"RoundFish"}]]},"default":null}],"members":[{"uses":[$hands,{"text":"Knife","name":"Knife"}],"for":{"text":"15..30 min",$none},"annotations":[$provisional]}],$none}
,{"kind":"action","name":"fry","module":"std.prelude","output":{"text":"T<doneness: done, browning: light>","name":"T","alts":[[{"axis":"doneness","op":":","value":"done"},{"axis":"browning","op":":","value":"light"}]]},"params":[{"name":"x","type":{"text":"T<shape != inShell>","name":"T","alts":[[{"axis":"shape","op":"!=","value":"inShell"}]]},"default":null},$time_param,{"name":"heat","type":$heat_type,"default":{"text":"medium",$none}}],"members":[{"uses":[$hands,$stove,{"text":"FryingPan","name":"FryingPan"}],"for":null,$none},$(leaves 'oil on FryingPan')],$none}
,{"kind":"action","name":"season","module":"std.prelude","output":{"text":"T","name":"T"},"params":[{"name":"base","type":{"text":"T<Liquid>","name":"T","alts":[[{"bare":"Liquid"}]]},"default":null},{"name":"with","type":{"text":"T<Seasoning>","name":"T","alts":[[{"bare":"Seasoning"}]]},"default":null}],"members":[{"uses":[$hands],"for":{"text":"0.2..0.5 min",$none},"annotations":[$provisional]}],$none}
,{"kind":"action","name":"rest","module":"std.prelude","output":{"text":"T","name":"T"},"params":[{"name":"x","type":{"text":"T","name":"T"},"default":null},$time_param],"members":[],"annotations":[$unattended]}
,{"kind":"action","name":"plate","module":"std.prelude","params":[{"name":"x","type":{"text":"T","name":"T"},"default":null}],"members":[{"uses":[$hands,{"text":"Vessel","name":"Vessel"}],"for":{"text":"0.3..1 min",$none},"annotations":[$provisional]}],$none}
,{"kind":"action","name":"combine","module":"std.prelude","output":{"text":"Mixture","name":"Mixture"},"params":[{"name":"xs","type":{"text":"[T]","form":"ListType","items":[{"text":"T","name":"T"}]},"default":null}],"members":[$structural,{"field":"combine","values":[{"text":"true",$none}],$none}],$none}
,{"kind":"action","name":"stir","module":"home","output":{"text":"T","name":"T"},"params":[{"name":"x","type":{"text":"T","name":"T"},"default":null}],"members":[],$none}
,{"kind":"ingredient","name":"Mixture","module":"std.prelude","members":[$structural,$axes],$none}
],"diagnostics":[]}
EOF

cat > "$work/new.json" <<EOF
{"schemaVersion":1,"files":[],"definitions":[
{"kind":"action","name":"simmer","module":"std.prelude","output":{"text":"x<doneness: done>","name":"x","alts":$done_alts},"params":[{"name":"x","type":{"text":"Food","name":"Food"},"default":null},$time_param,{"name":"heat","type":$heat_type,"default":{"text":"low",$none}}],"members":[{"uses":[$stove,$pot],$none},{"takes":{"text":"time",$none},"annotations":[$unattended]},$(leaves 'x on Pot')],$none}
,{"kind":"action","name":"boilWater","module":"std.prelude","output":{"text":"x<doneness: done>","name":"x","alts":$done_alts},"params":[{"name":"x","type":{"text":"Water","name":"Water"},"default":null}],"members":[{"uses":[$stove,$pot],$none},{"takes":"5..10 min","annotations":[$unattended,$provisional]}],$none}
,{"kind":"action","name":"cookRice","module":"std.prelude","output":{"text":"CookedRice","name":"CookedRice"},"params":[{"name":"x","type":$soaked_rice,"default":null}],"members":[{"variant":"cooker","members":[{"uses":[{"text":"RiceCooking","name":"RiceCooking"}],$none},{"takes":{"text":"42..54 min","annotations":[$unattended,$cooker_spec]},$none},$(leaves 'starch on RiceCooker')],$none},{"variant":"pot","members":[{"uses":[$hands,$stove,$pot],$none},{"takes":"25..35 min","annotations":[$provisional]},$(leaves 'starch on Pot')],$none}],$none}
,{"kind":"action","name":"fillet","module":"std.prelude","output":{"text":"(x<head>, x<guts>)","form":"TupleType","items":[{"text":"x<head>","name":"x","alts":[[{"bare":"head"}]]},{"text":"x<guts>","name":"x","alts":[[{"bare":"guts"}]]}]},"params":[{"name":"x","type":{"text":"Food<RoundFish>","name":"Food","alts":[[{"bare":"RoundFish"}]]},"default":null}],"members":[{"uses":[$hands,{"text":"Knife","name":"Knife"}],$none},{"takes":"15..30 min","annotations":[$provisional]}],$none}
,{"kind":"action","name":"fry","module":"std.prelude","output":{"text":"x<doneness: done, browning: light>","name":"x","alts":[[{"axis":"doneness","op":":","value":"done"},{"axis":"browning","op":":","value":"light"}]]},"params":[{"name":"x","type":{"text":"Food<shape != inShell>","name":"Food","alts":[[{"axis":"shape","op":"!=","value":"inShell"}]]},"default":null},$time_param,{"name":"heat","type":$heat_type,"default":{"text":"medium",$none}}],"members":[{"uses":[$hands,$stove,{"text":"FryingPan","name":"FryingPan"}],$none},{"takes":"time",$none},$(leaves 'oil on FryingPan')],$none}
,{"kind":"action","name":"season","module":"std.prelude","output":{"text":"base","name":"base"},"params":[{"name":"base","type":{"text":"Food<Liquid>","name":"Food","alts":[[{"bare":"Liquid"}]]},"default":null},{"name":"with","type":{"text":"Food<Seasoning>","name":"Food","alts":[[{"bare":"Seasoning"}]]},"default":null}],"members":[{"uses":[$hands],$none},{"takes":"0.2..0.5 min","annotations":[$provisional]}],$none}
,{"kind":"action","name":"rest","module":"std.prelude","output":{"text":"x","name":"x"},"params":[{"name":"x","type":{"text":"Food","name":"Food"},"default":null},$time_param],"members":[{"takes":"time"}],"annotations":[$unattended]}
,{"kind":"action","name":"plate","module":"std.prelude","params":[{"name":"x","type":{"text":"Food","name":"Food"},"default":null}],"members":[{"uses":[$hands,{"text":"Vessel","name":"Vessel"}],$none},{"takes":"0.3..1 min","annotations":[$provisional]}],$none}
,{"kind":"action","name":"combine","module":"std.prelude","output":{"text":"Mixture","name":"Mixture"},"params":[{"name":"xs","type":{"text":"[Food]","form":"ListType","items":[{"text":"Food","name":"Food"}]},"default":null}],"members":[$structural,{"field":"combine","values":[{"text":"true",$none}],$none}],$none}
,{"kind":"ingredient","name":"Mixture","module":"std.prelude","members":[$structural],$none}
,{"kind":"ingredient","name":"Assembly","module":"std.prelude","members":[$structural],$none}
],"diagnostics":[]}
EOF

cases=0
failed=0

# expect NAME BEFORE NOW WANT WANT_STATUS [FLAG...]
expect() {
  local name=$1 before=$2 now=$3 want=$4 want_status=$5 got status
  shift 5
  cases=$((cases + 1))
  cp "$now" "$work/now.json"
  set +e
  got=$(python3 "$checker" --before "$before" --ozen "$work/ozen" "$@" 2>/dev/null | tail -n 1)
  status=$?
  set -e
  if [ "$got" != "$want" ] || [ "$status" -ne "$want_status" ]; then
    echo "FAIL $name: got '$got' (status $status), want '$want' (status $want_status)" >&2
    failed=$((failed + 1))
  fi
}

# change NAME SOURCE SED_SCRIPT writes $work/NAME.json; a script that changes nothing is a broken case.
change() {
  sed -e "$3" "$2" > "$work/$1.json"
  if cmp -s "$2" "$work/$1.json"; then
    echo "FAIL $1: the sed script changed nothing" >&2
    failed=$((failed + 1))
  fi
}

# broken NAME SED_SCRIPT [COUNT]: the new form with one thing changed must give COUNT differences.
broken() {
  change "$1" "$work/new.json" "$2"
  expect "$1" "$work/old.json" "$work/$1.json" "std-same: 9 actions, ${3:-1} differences" 1
}

same='std-same: 9 actions, 0 differences'

expect identical-old "$work/old.json" "$work/old.json" "$same" 0
expect identical-new "$work/new.json" "$work/new.json" "$same" 0
expect forms-made-equal "$work/old.json" "$work/new.json" "$same" 0

broken default '/"name":"simmer"/ s/"default":{"text":"low"/"default":{"text":"medium"/'
broken effect '/"name":"fry"/ s/"value":"light"/"value":"golden"/'
broken effect-of-typed-output '/"name":"boilWater"/ s/"value":"done"/"value":"par"/'
broken effect-in-tuple '/"name":"fillet"/ s/{"bare":"guts"}/{"bare":"skin"}/'
broken duration '/"name":"boilWater"/ s/"takes":"5\.\.10 min"/"takes":"3..5 min"/'
broken duration-in-variant '/"name":"cookRice"/ s/"takes":"25\.\.35 min"/"takes":"20..30 min"/'
broken duration-not-the-argument '/"name":"fry"/ s/"takes":"time"/"takes":"5 min"/'
broken takes-time-missing '/"name":"rest"/ s/{"takes":"time"}//'
broken uses-missing '/"name":"fry"/ s/,{"text":"FryingPan","name":"FryingPan"}//'
broken uses-requirement '/"name":"simmer"/ s/{"bare":"stovetop"}/{"bare":"induction"}/'
broken output-other-parameter '/"name":"season"/ s/"output":{"text":"base","name":"base"}/"output":{"text":"with","name":"with"}/'
broken output-other-type '/"name":"cookRice"/ s/"output":{"text":"CookedRice","name":"CookedRice"}/"output":{"text":"Porridge","name":"Porridge"}/'
broken output-added '/"name":"plate"/ s/"params":/"output":{"text":"x","name":"x"},&/'
broken action-missing '/"name":"rest"/d'
broken requirement '/"name":"fry"/ s/"op":"!="/"op":":"/'
broken requirement-of-ingredient '/"name":"cookRice"/ s/"value":"soaked"/"value":"washed"/'
broken food-became-ingredient '/"name":"simmer"/ s/"type":{"text":"Food","name":"Food"}/"type":{"text":"Rice","name":"Rice"}/'
broken list-element '/"name":"combine"/ s/{"text":"Food","name":"Food"}/{"text":"Rice","name":"Rice"}/'
broken parameter-type-text '/"name":"simmer"/ s/"text":"Time in 0 s<\.\."/"text":"Time in 1 s<.."/'
broken parameter-name '/"name":"simmer"/ s/{"name":"heat"/{"name":"level"/'
broken unattended-missing '/"name":"boilWater"/ s/\[{"name":"unattended","args":\[\]},/[/'
broken unattended-missing-in-takes-object '/"name":"cookRice"/ s/\[{"name":"unattended","args":\[\]},/[/'
broken source-changed '/"name":"cookRice"/ s/"cookerSpec"/"otherSpec"/'
broken action-annotation-missing '/"name":"rest"/ s/"annotations":\[{"name":"unattended","args":\[\]}\]}$/"annotations":[]}/'
broken leaves '/"name":"simmer"/ s/x on Pot/x on Lid/'
broken leaves-in-variant '/"name":"cookRice"/ s/starch on RiceCooker/starch on Pot/'
broken field-missing '/"name":"combine"/ s/,{"field":"combine".*$/],"annotations":[]}/'
broken variant-name '/"name":"cookRice"/ s/"variant":"pot"/"variant":"pan"/'
broken steps-outside-variant '/"name":"rest"/ s/{"takes":"time"}/&,{"steps":"{ wait }"}/'
broken two-actions '/"name":"\(simmer\|fry\)"/ s/"name":"Heat"/"name":"Level"/' 2

change old-without-rest "$work/old.json" '/"name":"rest"/d'
expect action-added "$work/old-without-rest.json" "$work/old.json" 'std-same: 8 actions, 1 differences' 1

change steps-in-variant "$work/new.json" '/"name":"cookRice"/ s/{"takes":"25\.\.35 min"/{"steps":"{ boil }"},&/'
expect steps-in-variant-ignored "$work/old.json" "$work/steps-in-variant.json" "$same" 0

change mixture-axes "$work/new.json" '/"kind":"ingredient","name":"Mixture"/ s/"members":\[/&{"field":"axes","values":[{"text":"doneness","annotations":[]}],"annotations":[]},/'
change assembly-missing "$work/new.json" '/"kind":"ingredient","name":"Assembly"/d'
change axes-empty "$work/new.json" '/"kind":"ingredient","name":"Assembly"/ s/"members":\[/&{"field":"axes","values":[],"annotations":[]},/'
expect composite-no-axes "$work/old.json" "$work/new.json" "$same" 0 --composite-axes
expect composite-empty-axes "$work/old.json" "$work/axes-empty.json" "$same" 0 --composite-axes
expect composite-mixture-axes "$work/old.json" "$work/mixture-axes.json" 'std-same: 9 actions, 1 differences' 1 --composite-axes
expect composite-assembly-missing "$work/old.json" "$work/assembly-missing.json" 'std-same: 9 actions, 1 differences' 1 --composite-axes
expect composite-old-std "$work/old.json" "$work/old.json" 'std-same: 9 actions, 2 differences' 1 --composite-axes
expect composite-not-asked "$work/old.json" "$work/mixture-axes.json" "$same" 0

echo 'not json' > "$work/garbage.json"
expect ozen-prints-no-json "$work/old.json" "$work/garbage.json" '' 2
expect before-is-no-json "$work/garbage.json" "$work/new.json" '' 2
expect before-missing "$work/absent.json" "$work/new.json" '' 2
echo 3 > "$work/exit-status"
expect ozen-fails "$work/old.json" "$work/new.json" '' 2
rm "$work/exit-status"

echo "check-std-same: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
