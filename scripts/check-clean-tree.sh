#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

status=$(git status --porcelain) || { echo "clean-tree: git status failed" >&2; exit 2; }
n=$(grep -c . <<< "$status")
[ "$n" -eq 0 ] || printf '%s\n' "$status" >&2
echo "clean-tree: $n changed"
[ "$n" -eq 0 ]
