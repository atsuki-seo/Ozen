---
name: verify-ozen
description: Drive the Ozen compiler CLI the way a user does — check, render, schedule, init, and bundle recipes — and capture transcripts as proof. Use when a change may alter ozen check, render, schedule, init, bundle, or diagnostics.
---

# Verify Ozen

Ozen is a language and compiler for cooking procedures. The primary surface is the `ozen` CLI. Secondary surfaces, not driven here: the static introduction page under `site/`, and the platform bindings.

This skill launches an isolated CLI run, checks that the binary is worth driving, exercises a mapped feature, and keeps transcripts after cleanup.

## Launch

From the repository root:

```bash
export OZEN_VERIFY_RUN="verify-$(date +%s)-$$"
.cursor/skills/verify-ozen/control-ozen launch
```

`launch` builds `build/core-gcc-release/ozen` with `scripts/build-core.sh --only core-gcc-release` when that binary is missing. Pass `--rebuild` to force a rebuild. Ready means `ozen --version` prints `ozen` and the contents of `VERSION`. There is no server: each drive is a short-lived CLI process.

The run directory is `/tmp/ozen-verify-$OZEN_VERIFY_RUN/`. It holds `work/` (scratch cookbooks) and `artifacts/` (proof). `launch` prints `state=` — export that path as `OZEN_VERIFY_STATE` for later commands.

Two launches need two `OZEN_VERIFY_RUN` values. Do not drive a binary or cookbook that this run did not start. `ozen build` writes `out/` in the process cwd, so every drive uses the run `work/` directory, never the repository root.

Teardown is **Cleanup** below.

## Doctor

```bash
.cursor/skills/verify-ozen/control-ozen doctor
```

Read-only. Passes only when the launched binary is executable, `ozen --version` matches `VERSION`, the work and artifacts directories exist, and `node` is on `PATH` (`ozen render` needs it). Run doctor first whenever a drive looks wrong.

## Drive

Put `.cursor/skills/verify-ozen` on `PATH`, or call `control-ozen` by its path. Read [features/README.md](features/README.md), then the feature file. Every recipe uses `control-ozen cli --save NAME -- ozen ...`.

Copy fixtures from `.cursor/skills/verify-ozen/fixtures/` into `$WORK` before a drive. Do not edit `samples/` in the repository.

Stable handles: CLI flags and diagnostic codes (`LIN001`, `LIN006`, `NAM010`), not line wrapping of human text. Prefer `--format json` when asserting codes.

## Evidence

Proof lives in `/tmp/ozen-verify-$OZEN_VERIFY_RUN/artifacts/`. Capture the command, cwd, stdout, stderr, and exit code (`--save`). For a mutation (`init`, `build`, `bundle`, `unbundle`), also capture a second read of the written files.

Standards:

- Drive the real `ozen` binary, not internal C APIs or golden-test harnesses.
- Capture the action and the resulting state, not only the last line.
- Check files written (`package.ozen`, `out/index.json`, a `.ozenb` bundle) beside stdout.
- There is no dry-run flag. A command that prints success still has to leave the files it claims.

## Cleanup

```bash
.cursor/skills/verify-ozen/control-ozen cleanup
```

Removes `work/` and `state.json` for this run. Does not delete `artifacts/`. Never `killall ozen`; the CLI does not stay resident. After cleanup, confirm the artifact files named by the feature still exist.

## Helpers

`control-ozen` is executable. Invocations:

```bash
.cursor/skills/verify-ozen/control-ozen launch [--rebuild]
.cursor/skills/verify-ozen/control-ozen doctor
.cursor/skills/verify-ozen/control-ozen cli [--cwd DIR] [--save NAME] -- ozen-args...
.cursor/skills/verify-ozen/control-ozen cleanup
```

`cli` prints stdout, stderr, and a final `exit N` line, and exits with the `ozen` status.
