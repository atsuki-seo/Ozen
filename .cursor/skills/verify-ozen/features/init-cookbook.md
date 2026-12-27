# Init a cookbook

`ozen init` writes a new package: `package.ozen` and `AGENTS.md`. A second init in the same folder writes nothing.

## Sub-features

- `init-create` creates `package.ozen` and `AGENTS.md`.
- `init-refuse-overwrite` exits 1 when `package.ozen` already exists.
- `init-check-empty` lets `ozen check` succeed on the empty package.

## How to get to it (user POV)

- Run `ozen init --name NAME` in an empty folder.
- Run `ozen init DIR --name NAME` to create `DIR` if needed.

## Driving it with control-ozen

Preconditions:

- `control-ozen doctor` reports ready.
- `$WORK/init/` exists and is empty.

- **Create package.** Run `control-ozen cli --cwd "$WORK/init" --save init-create -- init --name verifyBook`. Exit code `0`. Stdout contains `created package.ozen` and `created AGENTS.md`. `$WORK/init/package.ozen` contains `package verifyBook`.
- **Confirm files.** Read `$WORK/init/package.ozen` and `$WORK/init/AGENTS.md`. Both exist. `AGENTS.md` mentions `ozen check`.
- **Refuse overwrite.** Run `control-ozen cli --cwd "$WORK/init" --save init-refuse-overwrite -- init --name other`. Exit code `1`. Stderr contains `already exists`. `package.ozen` still names `verifyBook`.
- **Check empty package.** Run `control-ozen cli --cwd "$WORK/init" --save init-check-empty -- check`. Exit code `0`. Stdout contains `result ok errors=0`.
- **Proof.** Keep the `--save` directories and a copy of `package.ozen` under artifacts.

## Gotchas

- `ozen init` never overwrites. A failed second init is success of `init-refuse-overwrite`, not a broken launch.
- After init, the folder is a package. `ozen check FILE` then treats `FILE` as a module of that package.
