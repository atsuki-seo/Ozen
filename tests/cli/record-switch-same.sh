#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
. "$(dirname "$0")/lib.sh"
file soup.ozen <<'OZEN'
recipe soup(servings: 1) {
  ingredients {
    water: 200 ml
    salt: Salt [any amount]
  }
  let seasoned = mix([water, salt])
  let warmed = seasoned |> simmer([any amount], heat: low)
  let stewed = warmed |> simmer(heat: low, until: doneness >= done)
}
OZEN
on=$("$ozen" debug record --record soup.ozen 2>/dev/null | grep '^  ')
off=$("$ozen" debug record soup.ozen 2>/dev/null | grep '^  ')
want "$off" "$on" "slots with and without --record"
want "$("$ozen" debug record soup.ozen 2>/dev/null | head -n 1)" "record soup checks=off" "checks off"
want "$("$ozen" debug record --record soup.ozen 2>/dev/null | head -n 1)" "record soup checks=on" "checks on"
