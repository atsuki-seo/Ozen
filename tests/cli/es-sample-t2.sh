#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
sample=$(cd "$(dirname "$0")/../../samples/T2" && pwd)
. "$(dirname "$0")/lib.sh"
cp -R "$sample"/. .
run=(--kitchen home --options family --entry dinner)
on=$("$ozen" debug schedule "${run[@]}" 2>&1)
want "$?" 0 "schedule status with the estimates on"
want "$(grep -c '^schedule dinner ' <<<"$on")" 1 "schedule with the estimates on"
want "$(grep -cF 'info ASM010 estimatedDuration oyakodon.ozen:15:17-15:67 args=["simmer", "60..120 s", "heating"]' <<<"$on")" 1 "estimated simmer"
want "$(grep -c ' SCH012 ' <<<"$on")" 0 "SCH012 with the estimates on"
off=$("$ozen" debug schedule "${run[@]}" --estimates off 2>&1)
want "$(grep -c '^schedule dinner ' <<<"$off")" 1 "schedule with the estimates off"
want "$(grep -cF 'warning SCH012 durationUnknown oyakodon.ozen:15:17-15:67 args=["simmer"]' <<<"$off")" 1 "SCH012 with the estimates off"
want "$(grep -c ' ASM010 ' <<<"$off")" 0 "ASM010 with the estimates off"
