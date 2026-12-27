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
cat > "$fake" << 'EOF'
#!/usr/bin/env bash
set -euo pipefail
args=("$@")
fmt=text
file=""
deny=""
for ((i = 0; i < ${#args[@]}; i++)); do
  case "${args[$i]}" in
    --format) fmt=${args[$((i + 1))]}; i=$((i + 1)) ;;
    --fixes) ;;
    --deny) deny=${args[$((i + 1))]}; i=$((i + 1)) ;;
    check|debug|definitions) ;;
    *) file=${args[$i]} ;;
  esac
done
if [ "${args[0]}" = debug ]; then
  printf '%s\n' '{"definitions":[{"name":"HomeOptions","members":[{"field":"heat"},{"field":"check"}]}]}'
  exit 0
fi
if [ "$fmt" = json ]; then
  if [ "$file" = double.ozen ]; then
    printf '%s\n' '{"diagnostics":[{"code":"LIN001","related":[{"kind":"firstUse"}]}]}'
  else
    printf '%s\n' '{"diagnostics":[{"code":"NAM001","args":["simer","simmer"]},{"code":"TYP006","fixes":[{"replacement":"onion |> peel","span":{"file":0}}]}]}'
  fi
  exit 1
fi
if [ -n "$deny" ]; then
  printf '%s\n' 'error NAM017 unknownDiagnostic a.ozen:1:1-1:1 args=["TYP901"]: unknown diagnostic'
  exit 1
fi
if [ "$file" = a.ozen ]; then
  printf '%s\n' 'error NAM001 undefined a.ozen:7:14-7:19 args=["simer", "simmer"] fixes=["simmer"]: undefined'
  printf '%s\n' ' |        ^~~~~'
  printf '%s\n' 'error TYP006 stateRequired a.ozen:6:18-6:23 args=["cut", "x", "onion"] fixes=["onion |> peel"]: state required'
  exit 1
fi
exit 2
EOF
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
