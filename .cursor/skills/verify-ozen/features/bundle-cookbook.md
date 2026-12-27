# Bundle a cookbook

Bundle packs a package into one shareable file. Unbundle writes the module files back.

## Sub-features

- `bundle-write` writes a `.ozenb` file from a package.
- `unbundle-restore` writes `package.ozen` and the recipe modules into a new directory.
- `unbundle-check` checks the restored package.

## How to get to it (user POV)

- From a package folder, run `ozen bundle -o FILE`.
- Run `ozen unbundle FILE -o DIR`.

## Driving it with control-ozen

Preconditions:

- `control-ozen doctor` reports ready.
- `$WORK/curryRice/` is a copy of `samples/curryRice/`.
- `$WORK/unbundled/` does not exist yet.

- **Write bundle.** Run `control-ozen cli --cwd "$WORK/curryRice" --save bundle-write -- bundle -o "$WORK/curryRice.ozenb"`. Exit code `0`. `$WORK/curryRice.ozenb` exists and is non-empty.
- **Restore.** Run `control-ozen cli --cwd "$WORK" --save unbundle-restore -- unbundle "$WORK/curryRice.ozenb" -o "$WORK/unbundled"`. Exit code `0`. `$WORK/unbundled/package.ozen`, `curryRice.ozen`, `curry.ozen`, and `cookedRice.ozen` exist.
- **Check restored.** Run `control-ozen cli --cwd "$WORK/unbundled" --save unbundle-check -- check --kitchen home --entry curryRice`. Exit code `0`. Stdout contains `result ok errors=0`.
- **Proof.** Keep the `--save` directories and record the bundle byte size in artifacts.

## Gotchas

- Bundle reads a package. Drive it from the copied `curryRice` directory.
- `-o` / `--output` belongs to `render`, `bundle`, and `unbundle`. Passing it to `check` exits 2.
- Unbundle does not prove the restored recipes still check. Run `unbundle-check`.
