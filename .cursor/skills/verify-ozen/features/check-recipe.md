# Check a recipe

Check lets a user type-check a recipe file, see a passing result, and see `LIN001` or `LIN006` when a value is used twice or never ended.

## Sub-features

- `check-ok` accepts a recipe whose values each end once.
- `check-double-use` reports `LIN001` when a consumed ingredient is used again.
- `check-unended` reports `LIN006` when an ingredient is never used.
- `check-json` reports the same outcome under `--format json`.

## How to get to it (user POV)

- Run `ozen check FILE` in a folder that is not a package, naming the `.ozen` file.
- Run `ozen check --format json FILE` for the JSON result.

## Driving it with control-ozen

Preconditions:

- `control-ozen doctor` reports ready.
- `$WORK/check/` exists and holds copies of `fixtures/tea.ozen`, `fixtures/double-use.ozen`, and `fixtures/unended.ozen`.

- **Passing check.** Check the tea recipe. Run `control-ozen cli --cwd "$WORK/check" --save check-ok -- check tea.ozen`. Exit code `0`. Stdout contains `result ok errors=0`.
- **JSON passing check.** Run `control-ozen cli --cwd "$WORK/check" --save check-ok-json -- check --format json tea.ozen`. Exit code `0`. Stdout is JSON whose `outcome.status` is `ok` and `outcome.errors` is `0`.
- **Double use.** Check the rice recipe that washes `rice` twice. Run `control-ozen cli --cwd "$WORK/check" --save check-double-use -- check double-use.ozen`. Exit code `1`. Stdout contains `error LIN001 doubleUse` and `args=["rice"]`.
- **Unended value.** Check the soup that never uses `onion`. Run `control-ozen cli --cwd "$WORK/check" --save check-unended -- check unended.ozen`. Exit code `1`. Stdout contains `error LIN006 unended` and `onion`.
- **Proof.** Keep the four `--save` directories under artifacts. Each holds `command.txt`, `stdout.txt`, `stderr.txt`, and `exit.txt`.

## Gotchas

- From the repository root, `ozen check samples/curryRice` fails with `no FILE given and no package.ozen in this folder`. Check a file, or `cd` into a package.
- Inside a package, a `FILE` that is not a module of that package is `NAM010`, not a check of that file. Drive standalone files from a folder with no `package.ozen`.
- A double-use recipe can also report `SAF001`. Assert `LIN001`; do not require it to be the only diagnostic.
- `ozen check` without `--format json` prints human text. Use JSON when a later step must parse codes.
