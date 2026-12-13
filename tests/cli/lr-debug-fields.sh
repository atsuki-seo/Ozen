#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
"$ozen" debug fields > fields.txt 2> err.txt
want "$?" 0 "status"
want "$(cat err.txt)" "" "standard error"
want "$(grep -cvE '^[a-z]+(\.[a-z]+)? [A-Za-z]+ (\[[A-Za-z]+\]|[A-Za-z/]+)$' fields.txt)" 0 "lines that are not a kind, a field and a type"
want "$(wc -l < fields.txt | tr -d ' ')" 66 "number of fields"
want "$(awk '{print $1, $2}' fields.txt | sort | uniq -d | wc -l | tr -d ' ')" 0 "fields listed twice"
want "$(awk '{print $1}' fields.txt | sort -u | tr '\n' ' ')" \
  "action ingredient ingredient.props kind kind.props kitchen package part part.props source trait variant vessel " \
  "kinds of declaration"
for line in "ingredient axes Names" "ingredient props Section" "ingredient meta Section" \
  "ingredient.props density Mass/Volume" "ingredient.props unitWeight Mass/Count" \
  "ingredient estimates Section" "ingredient.props safeDoneness doneness" "ingredient.props minDoneness doneness" \
  "part.props minDoneness doneness" "action separates Name" "action absorbs Name" "ingredient.props size Length" "part discard Bool" \
  "part.props yield Dimensionless" "kind abstract Bool" "kind.props washTime Time" \
  "source title String" "kitchen calibration Section"; do
  grep -qxF -- "$line" fields.txt || fail "missing line: $line"
done
