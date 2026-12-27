# Schedule a menu

A kitchen and a menu produce a level-2 schedule: steps with cooks, equipment, and a serve time.

## Sub-features

- `schedule-level-2` prints a `schedule` line with `level=2` when `--kitchen home` is given.
- `schedule-missing-kitchen` exits 2 when the kitchen name is not in the package.

## How to get to it (user POV)

- `cd` into a package that holds `kitchen.ozen` and run `ozen debug schedule --kitchen home --entry MENU`.
- Run `ozen check --kitchen home --entry MENU` to see the same kitchen applied to diagnostics.

## Driving it with control-ozen

Preconditions:

- `control-ozen doctor` reports ready.
- `$WORK/curryRice/` is a copy of the repository `samples/curryRice/` tree (`package.ozen`, `kitchen.ozen`, `curryRice.ozen`, `curry.ozen`, `cookedRice.ozen`, `phrases/`).

- **Level-2 schedule.** Run `control-ozen cli --cwd "$WORK/curryRice" --save schedule-level-2 -- debug schedule --kitchen home --entry curryRice`. Exit code `0`. Stdout starts with `schedule curryRice level=2` and contains `serve main at` and `result ok`.
- **Kitchen check.** Run `control-ozen cli --cwd "$WORK/curryRice" --save schedule-check -- check --kitchen home --entry curryRice`. Exit code `0`. Stdout contains `result ok errors=0`.
- **Unknown kitchen.** Run `control-ozen cli --cwd "$WORK/curryRice" --save schedule-missing-kitchen -- check --kitchen nosuch --entry curryRice`. Exit code `2`. Stderr contains `cli: kitchen not found: nosuch`.
- **Proof.** Keep the three `--save` directories. The schedule transcript is the user-visible plan.

## Gotchas

- `--kitchen home` looks up the kitchen named `home` in the package. Passing a path `kitchen.ozen` also works; a name that is not declared exits 2.
- `samples/curryRice` is a package. Drive it from the copied package directory, not by naming `samples/curryRice/curryRice.ozen` from the repository root if you also pass `--kitchen home` as a package kitchen name.
- Times in the schedule are seconds. Do not assert a specific total unless the fixture and kitchen match `samples/curryRice`.
