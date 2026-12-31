# Contributing to Ozen

Bug reports and ideas are welcome as issues. A change comes as a pull request into `main`.

## Getting started

Fork the repository on GitHub, clone your fork, and set it up:

```bash
git clone https://github.com/<you>/Ozen.git
cd Ozen
git config user.email <id>+<you>@users.noreply.github.com
scripts/setup.sh
```

Use your GitHub noreply address (GitHub shows it under Settings, Emails): the checks refuse a
personal address in a commit. `scripts/setup.sh` installs nothing. It prints each tool of
[toolchain.txt](toolchain.txt) as `ok`, `differs` (another version, which is fine to start
with) or `missing`, fails only when gcc, CMake, Python 3 or Node.js is missing, and turns on
the hooks in `.githooks/`.

## Building and testing

```bash
scripts/build-plain.sh HEAD build/plain
scripts/run-golden.sh build/plain/ozen tests/golden
```

`scripts/build-plain.sh` needs only a C compiler. `scripts/build-core.sh --only
core-gcc-release` builds with CMake into `build/core-gcc-release/`, the build most goals read.

Most changes come with a golden test: a file `NAME.ozen` and the expected output `NAME.out`
beside it in a folder of [tests/golden](tests/golden). `--only NAME` runs one test.

## Before a pull request

```bash
scripts/goals.sh --lint
```

runs the rules of the repository in a few seconds; the pre-commit hook runs them on every
commit. `scripts/goals.sh GOAL-ID` runs one goal, and `scripts/goals.sh --list` lists them.
Fix what they report; do not skip the hook.

A pull request runs the push class of CI (`linux`, `oom-1`, `oom-2`, `checks`, `wasm`,
`determinism`, `gate`, `tools` and `agents`), within about 30 minutes. A failing goal prints the lines that tell why. The
pull request is squashed into one commit when it is taken.

## Where things are

| Path | What it holds |
| --- | --- |
| `core/`, `cli/` | The compiler core and the `ozen` command |
| `stdlib/`, `estimates/` | The standard library `std` and the package `estimates` |
| `renderers/`, `bindings/` | The recipe texts and HTML, and the platforms |
| `tests/` | The golden tests, the CLI tests and the properties |
| `docs/` | The design: [concept](docs/concept.md), the reasons of the language, and [prior work](docs/prior-work.md); [the gates](docs/gates.md): goals, hooks, CI, releases; [compatibility](docs/compatibility.md): what `0.y.z` keeps |
| `plans/` | The plan in progress, and the [index](plans/README.md) of ended plans |
| `reference/` | The reference for writing Ozen, and the guide for AI agents |
| `.rulesync/` | The source of `AGENTS.md` and the other agent files (`scripts/rulesync.sh generate`; project `CLAUDE.md` is not generated) |
