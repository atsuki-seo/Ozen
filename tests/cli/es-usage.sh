#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
root=$(cd "$(dirname "$0")/../.." && pwd)
. "$(dirname "$0")/lib.sh"
usage=$("$ozen" 2>&1)
grep -qF -- '--estimates on|off' <<< "$usage" || fail "usage lacks --estimates on|off"
grep -qF -- '`--estimates on|off`' "$root/cli/README.md" || fail "cli/README.md lacks --estimates on|off"
