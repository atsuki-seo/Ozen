#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
usage=$("$ozen" 2>&1)
grep -q -- '--record' <<< "$usage" || fail "usage lacks --record"
