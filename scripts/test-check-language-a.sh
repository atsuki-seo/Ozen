#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
checker="$here/check-language-a.py"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cases=0
failed=0

fake="$work/ozen"
ja_undef=$(sed -n 's/^diag-undefined = //p' "$here/../phrases/ja.ftl" | head -n 1)
ja_undef=${ja_undef//\{ \$arg1 \}/simer}
cat > "$fake" << 'EOF'
#!/usr/bin/env bash
set -euo pipefail
args=("$@")
fmt=text
file=""
deny=""
lang=en
emit=""
for ((i = 0; i < ${#args[@]}; i++)); do
  case "${args[$i]}" in
    --format) fmt=${args[$((i + 1))]}; i=$((i + 1)) ;;
    --fixes) ;;
    --deny) deny=${args[$((i + 1))]}; i=$((i + 1)) ;;
    --lang) lang=${args[$((i + 1))]}; i=$((i + 1)) ;;
    --emit) emit=${args[$((i + 1))]}; i=$((i + 1)) ;;
    check|debug|definitions|explain|doc|diff|new) ;;
    *) file=${args[$i]} ;;
  esac
done
if [ "${args[0]}" = debug ]; then
  printf '%s\n' '{"definitions":[{"name":"HomeOptions","members":[{"field":"heat"},{"field":"check"}]}]}'
  exit 0
fi
if [ "${args[0]}" = explain ]; then
  printf '%s\n' 'NAM001 undefined'
  printf '%s\n' 'bad example: tests/golden/names/undefined.ozen'
  exit 0
fi
if [ "${args[0]}" = diff ]; then
  printf '%s\n' 'step 2:   %1 = simmer(water, 600 s) →   %1 = simmer(water, 1200 s)'
  exit 0
fi
if [ "${args[0]}" = new ]; then
  printf '%s\n' 'recipe fresh {' '  ingredients { water: 400 ml }' '  let cooked = water |> simmer(10 min)' '}' > fresh.ozen
  exit 0
fi
if [ "${args[0]}" = fmt ]; then
  printf '%s\n' 'recipe soup {' '  ingredients { onion: 1 pcs }' '  let sliced = onion |> peel |> cut(slice, 3 mm)' '}' > "$file"
  exit 0
fi
if [ "${args[0]}" = doc ]; then
  if [ "$fmt" = json ]; then
    printf '%s\n' '{"name":"Onion"}'
  else
    printf '%s\n' 'action cut'
  fi
  exit 0
fi
if [ "$fmt" = json ]; then
  if [ "$file" = double.ozen ]; then
    printf '%s\n' '{"diagnostics":[{"code":"LIN001","related":[{"kind":"firstUse"}]}]}'
  elif [ "$file" = syn.ozen ]; then
    printf '%s\n' '{"diagnostics":[{"code":"SYN003","args":["3",")"]}]}'
  elif [ "${emit:-}" = types ]; then
    printf '%s\n' '{"values":[{"name":"water","type":"Water 400 ml"}]}'
    exit 0
  else
    printf '%s\n' '{"diagnostics":[{"code":"NAM001","args":["simer","simmer"]},{"code":"TYP006","fixes":[{"replacement":"onion |> peel","span":{"file":0}}]}]}'
  fi
  exit 1
fi
if [ -n "$deny" ]; then
  printf '%s\n' 'error NAM017 unknownDiagnostic a.ozen:1:1-1:1 args=["TYP901"]: unknown diagnostic'
  exit 1
fi
if [ "$file" = called.ozen ]; then
  printf '%s\n' 'info ASM013 callForm called.ozen:3:16-3:45 args=["cut(peel(onion), slice, 3 mm)", "onion |> peel |> cut(slice, 3 mm)"]: call form'
  exit 0
fi
if [ "$file" = call.ozen ]; then
  printf '%s\n' 'result ok errors=0 warnings=0 infos=1'
  exit 0
fi
if [ "$file" = hole.ozen ]; then
  printf '%s\n' 'error ASM014 holeUnfilled hole.ozen:3:21-3:22 args=["peel"]: hole'
  exit 1
fi
if [ "$file" = fresh.ozen ]; then
  printf '%s\n' 'result ok errors=0 warnings=0 infos=1'
  exit 0
fi
if [ "$file" = a.ozen ]; then
  if [ "${lang:-en}" = ja ]; then
    printf '%s\n' 'error NAM001 undefined a.ozen:7:14-7:19 args=["simer", "simmer"]: JA_UNDEF_MARK'
  else
    printf '%s\n' 'error NAM001 undefined a.ozen:7:14-7:19 args=["simer", "simmer"] fixes=["onion |> peel"]: simer is not defined'
  fi
  printf '%s\n' ' |        ^~~~~'
  printf '%s\n' 'error TYP006 stateRequired a.ozen:6:18-6:23 args=["cut", "x", "onion"] fixes=["onion |> peel"]: state required'
  exit 1
fi
exit 2
EOF
sed -i "s/JA_UNDEF_MARK/${ja_undef}/" "$fake"
chmod +x "$fake"

expect() {
  local name=$1 want=$2
  shift 2
  cases=$((cases + 1))
  set +e
  out=$(python3 -B "$checker" "$@" 2>&1)
  st=$?
  set -e
  if { [ "$want" -eq 0 ] && [ "$st" -ne 0 ]; } || { [ "$want" -ne 0 ] && [ "$st" -eq 0 ]; }; then
    echo "FAIL $name: exit $st want $want"
    echo "$out"
    failed=$((failed + 1))
  fi
}

expect live 0 --ozen "$fake"
expect missing-binary 1 --ozen "$work/no-ozen"
expect empty-input 1

echo "test-check-language-a: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
