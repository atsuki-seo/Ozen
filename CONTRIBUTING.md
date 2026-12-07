# Contributing to Ozen

## Getting started

```bash
scripts/setup.sh
```

checks the tools against [toolchain.txt](toolchain.txt), turns on the hooks in
`.githooks/`, and generates the agent files. It installs nothing; each line says which
tool is missing or has another version. Then build and run the goals:

```bash
scripts/build-core.sh --only core-gcc-release
scripts/goals.sh G-CORE-GOLDEN G-CLI-TESTS
```

`CLAUDE.md`, `AGENTS.md` and the other agent files are generated from `.rulesync/` by
`scripts/rulesync.sh generate`; edit the source, not the generated files.

## Where things are

| Path | What it holds |
| --- | --- |
| `docs/` | The design: [concept](docs/concept.md) and the prototype report |
| `plans/` | The plans, each with its goals in §5, run by `scripts/goals.sh` |
| `reference/` | The reference for writing Ozen, and the guide for AI agents |
| `site/` | The introduction page |
| The folder README files | One per folder: [core](core/README.md), [cli](cli/README.md), [stdlib](stdlib/README.md), [estimates](estimates/README.md), [renderers](renderers/README.md), [bindings](bindings/README.md), [spec](spec/README.md), [site](site/README.md) |
| `.rulesync/` | The source of the instructions to AI agents |
| `CLAUDE.md`, `AGENTS.md` | The instructions to AI agents, generated from `.rulesync/` |

## Building

`scripts/build-core.sh` builds the [core](core/README.md) and the `ozen` command in
four configurations: gcc and clang, Debug with ASan and UBSan, and Release. To build
one configuration only:

```bash
scripts/build-core.sh --only core-gcc-release
```

The versions of the tools are listed in [toolchain.txt](toolchain.txt).

## Tests

```bash
scripts/run-golden.sh build/core-gcc-release/ozen tests/golden
```

runs the golden tests. The goals, which check the repository as a whole, run with
`scripts/goals.sh GOAL-ID...` (`scripts/goals.sh --list` lists them). They are of three kinds:

- Lint goals, listed in [scripts/lint.txt](scripts/lint.txt): rules the repository keeps,
  such as the SPDX lines, the noreply address and dead links. They read only tracked files
  and take a few seconds. The pre-commit hook runs them before every commit, and the
  `agents` job on every push: `scripts/goals.sh --lint`.
- Standing goals (`G-CORE-*`, `G-API-*`, `G-REPO-*`, `G-DOCS-*` and the like): the tests of
  the compiler, the standard library, the renderers and the platforms.
- Plan goals (`G-LR-*`, ...): what a plan in progress must reach, named in its §5 and
  listed in [scripts/plan-goals.txt](scripts/plan-goals.txt). They run by hand at each task
  and phase gate; no hook or CI job runs them. A plan is in progress while its item in the
  list of plans of `.rulesync/rules/overview.md` ends with
  `In progress: its goals are in scripts/plan-goals.txt.`; `G-REPO-SETUP` accepts plan goals
  only for such a plan, under the goal prefix its item names. When a plan ends, its §9
  records the result, the goals that keep a lasting rule become lint or standing goals, and
  the rest are removed. The removal commit, named in §9, is where to run them again.

Every goal is listed in exactly one of `scripts/lint.txt`, `ci/goals.txt` and
`scripts/plan-goals.txt`, and every CI job in `ci/jobs.txt`; `G-REPO-SETUP` checks both.

Locally the goals need only gcc, node and Python. The goals listed in
[ci/goals.txt](ci/goals.txt) need the tools pinned for CI (CMake, clang, Swift, Java,
Emscripten, Chrome), so they run in the CI job named there. Elsewhere `scripts/goals.sh`
reads their result from CI: from the newest successful run of `ci.yml` that covers `HEAD`,
from the push run of `agents.yml` at `HEAD`, or from the newest release run; `--local`
runs them on this machine instead. In the same way, a self-test whose line in
`scripts/selftests.txt` names a job (`@gate`, `@wasm`) runs only in that job.

## Layers and tables

Each file of the core and the command belongs to a layer of
[scripts/layers.txt](scripts/layers.txt) (see [core/README.md](core/README.md#layers)).
`scripts/check-layers.py` (`G-CORE-LAYERS`) checks that a file uses only its own layer and
the layers to its left; a use that a later plan removes is a line of
[scripts/layer-exceptions.txt](scripts/layer-exceptions.txt) with that plan and its reason,
and a line that no longer matches fails. A new file of `core/src` or `cli/src` needs its
line in `scripts/layers.txt`. `scripts/check-tables.py` (`G-CORE-TABLES`) compares the
tables of the core with the tables of the reference and the bindings that repeat them.

A change that must not change any output, such as a move between files, is checked with
`scripts/compare-outputs.py`: `scripts/build-plain.sh REV DIR` builds the command of a
commit without CMake, and the script runs two builds on the inputs it is given, in every
context and output path, and compares their outputs. A change that is meant to change some
outputs lists them in a file given with `--changed`, one `CONTEXT | PATH | REASON` per line,
where `*` as the context stands for every context; a listed output that does not differ is reported
as stale. `scripts/build-plain.sh --estimates DIR REV OUT` embeds the `.ozen` files of `DIR`
instead of the package `estimates` of `REV`.

`scripts/check-estimates-layer.py` (`G-API-ESTIMATES-LAYER`) checks that the estimates change
only `ASM010`, the codes of `EST` and the times: it compares each input with the estimates on
and off, and with `--variant NAME=OZEN` with a program built with other data. `--make-variants
DIR` writes the packages `empty`, `scaled` and `broken` for those programs, and
`--blank-input` compares each input with a copy whose estimates sections are blanked. The goal
also wants `ozen debug std-check` of the `broken` program to report its one `EST008`.

## Writing goals

- A goal that runs no check fails. A count that must be zero is checked with `want_grep0`
  (a search that must find nothing) or `want_none LABEL EXAMINED FOUND`, which fails as well
  when nothing was examined; `G-REPO-GATES-NONEMPTY` refuses a count compared with 0 by
  `want_eq`.
- A goal declares the tools of the fixed list of `scripts/check-gates.py` with `need` and the
  Python modules with `need_py`, for every script it calls, to any depth. Any other command
  it or those scripts run must be a line of [scripts/base-tools.txt](scripts/base-tools.txt)
  (`TOOL<TAB>REASON`), the commands every machine that runs a gate has;
  `G-REPO-GATES-NEED` checks both, and `scripts/goals.sh --lint` and `--job` stop before the
  first goal when a base tool is missing.
- A workflow step does not swallow a failure: no `continue-on-error`, `|| true`, `|| :`,
  `|| exit 0`, `|| echo`, `set +e` or `set +o pipefail`, and every workflow of
  `ci/jobs.txt` runs its steps in bash with pipefail. The call of `scripts/goals.sh --job JOB`
  is a line of its own. An exception that a job needs is a line of
  [scripts/workflow-exceptions.txt](scripts/workflow-exceptions.txt) with its reason.

## Hooks and addresses

`scripts/setup.sh` turns on two hooks:

- pre-commit: the lint goals on a copy of the index. Fix what it reports; do not skip it.
- pre-push: for each pushed ref, the tree of the pushed commit, read into a temporary
  folder, checks the tools of `scripts/base-tools.txt` and runs `G-REPO-NOREPLY` and
  `G-REPO-NO-THIRD-PARTY`, and [scripts/check-push-range.sh](scripts/check-push-range.sh)
  reads the lines that every pushed commit adds and the commit messages. Neither reads the
  working tree or the index, so a fix that is not committed does not count. When the
  remote already has the branch, the range is checked with the `check-push-range.sh` and
  the lists of the remote's commit, so a change to them counts from the next push.

Commits use the GitHub noreply address. Every address in a tracked file or a commit
message must match a line of [scripts/email-allowed.txt](scripts/email-allowed.txt): the
noreply address, addresses at `example.org` and `example.invalid`, and the noreply
addresses of GitHub and of the co-author line.

## CI

[ci/jobs.txt](ci/jobs.txt) lists every CI job with its workflow and its class. A push to
`main` runs the push-class jobs, unless it changes only `plans/`. The schedule-class jobs,
which are slow, run every Monday, on a release tag (`v*`) and when the workflow is started
by hand; the push-class jobs run then too. The tag-class job runs on a release tag.

[`.github/workflows/ci.yml`](.github/workflows/ci.yml):

- `linux` (push): the four configurations, the tests and the `linux` goals on Linux, and the digest of the outputs
- `checks` (push): the goals that read the built CLI and the repository: the standard library, the samples, the renderers, the documents and the self-tests
- `wasm` (push): the native and WebAssembly cores, compared with each other, and the renderer in a browser
- `determinism` (push): the same outputs from the four configurations
- `gate` (push): the self-tests of the platform checks and of the release scripts
- `tools` (push): the tool versions of every job that ran, against `toolchain.txt`
- `fuzz` (schedule): each fuzz target for 600 seconds
- `ios` (schedule): the XCFramework, called from Swift on macOS and on the iOS simulator
- `android` (schedule): the libraries, called through JNI on the Android emulator
- `platforms` (schedule): the digests of `ios` and `android` against that of `linux`, in the same run

[`.github/workflows/agents.yml`](.github/workflows/agents.yml):

- `agents` (push): the noreply address of every commit, the lint goals within 60 seconds, the agent files against `.rulesync/`, and a warning when the last scheduled run of `ci.yml` is more than 14 days old

[`.github/workflows/release.yml`](.github/workflows/release.yml):

- `publish` (tag): the release with its checksums, then `G-REPO-RELEASE-PUBLISHED` on it

Every job of `ci.yml` and `agents.yml` ends with `scripts/check-clean-tree.sh`, which fails
when the job changed a tracked file or left an untracked one outside `out/`. To run every
job of `ci.yml`, the schedule class included, start it by hand:

```bash
gh workflow run ci.yml --ref main
```

The [platform bindings](bindings/README.md) describe what each platform job checks.

## Releases

A release is made from a version tag:

```bash
scripts/bump-version.sh 0.2.0
git commit -am "Release 0.2.0"
git tag v0.2.0
git push origin main v0.2.0
```

`scripts/bump-version.sh` changes `VERSION` and the version of `std` only; golden
expectations write the version as `{{STD_VERSION}}`. The package `estimates` has a version of
its own, raised by hand when a model or a value changes ([estimates/README.md](estimates/README.md)). A pushed `v*` tag runs
[`.github/workflows/release.yml`](.github/workflows/release.yml): it checks the tag
against `VERSION`, packs the Linux, macOS and WebAssembly archives with
`scripts/make-release.sh`, runs each of them, and publishes them with `SHA256SUMS` on
GitHub Releases.
