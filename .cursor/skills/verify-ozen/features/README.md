# Ozen verification map

This directory is the maintained source for verifying the user-facing behavior of the `ozen` CLI. Read this index before driving, then use the matching feature file as the recipe.

## Baseline preconditions

- Launch with `.cursor/skills/verify-ozen/control-ozen launch` and a unique `OZEN_VERIFY_RUN`.
- Export `OZEN_VERIFY_STATE` to the `state=` path that launch printed.
- Run `control-ozen doctor` and require `doctor: ready`.
- Drive only the binary and `work/` directory this run created.
- Copy fixtures from `.cursor/skills/verify-ozen/fixtures/` into `work/` as each feature says.

## Driving conventions

- Start every recipe from a fresh subdirectory of `work/` unless its preconditions say otherwise.
- Treat every command as literal. Keep quoted names and flags unchanged.
- Run CLI actions through `control-ozen cli --save FEATURE -- ozen ...`.
- Restore scratch files after a mutation. Do not remove proof artifacts during cleanup.

## Proof and skip reporting

- Capture the user action and the resulting state, not only the final line.
- CLI proof includes the command, stdout, stderr, and exit code.
- Mutation proof includes a read-only second view of the stored files.
- Record the feature ID and entry point used with every artifact.
- Report an unreachable path with the attempted command and the unmet precondition.
- Do not report a skipped entry point as verified through a different path.

## Feature entry contract

Each feature file starts with an H1 title and one paragraph describing the user-visible behavior. It then uses exactly four H2 sections in this order.

1. `Sub-features` lists short IDs with one line for each behavior.
2. `How to get to it (user POV)` lists every user entry point.
3. `Driving it with control-ozen` starts with `Preconditions:` and uses labeled bullets that pair each user action with an exact command and observable result.
4. `Gotchas` lists traps that can waste or invalidate a verification run.

Keep implementation details out of the map. Name only user paths, stable handles, required state, commands, and observable proof.

## Features

- [Check a recipe](./check-recipe.md) covers a passing check, `LIN001` double use, and `LIN006` unended values.
- [Render a recipe](./render-recipe.md) covers English recipe text from a checked file.
- [Schedule a menu](./schedule-menu.md) covers a level-2 schedule for `samples/curryRice`.
- [Init a cookbook](./init-cookbook.md) covers `ozen init` and the refusal to overwrite.
- [Bundle a cookbook](./bundle-cookbook.md) covers `ozen bundle` and `ozen unbundle`.
