#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

last=$(gh run list --workflow ci.yml --event schedule --status success -L 1 --json createdAt -q '.[].createdAt' 2>/dev/null)
st=$?
if [ "$st" -ne 0 ]; then
  echo "::warning::schedule: gh failed (exit $st), so the age of the last scheduled run of ci.yml is unknown"
  exit 0
fi
if [ -z "$last" ]; then
  echo "::warning::schedule: no successful scheduled run of ci.yml"
  exit 0
fi
then_s=$(date -d "$last" +%s 2>/dev/null) || { echo "::warning::schedule: cannot read the time $last"; exit 0; }
days=$(( ($(date +%s) - then_s) / 86400 ))
if [ "$days" -gt 14 ]; then
  echo "::warning::schedule: last success $days days ago, more than 14; the slow checks have not run"
else
  echo "schedule: last success $days days ago"
fi
