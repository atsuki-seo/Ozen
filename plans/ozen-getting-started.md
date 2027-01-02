# Getting started for a writer of recipes

- Written: 2027-01-02
- Source: the owner's request of 2027-01-02 to make one Getting started for a writer, starting from the published v0.10.0 assets, not from a parent inventory. The writer walk, the candidate reruns, and the help comparison are recorded under `.audit/getting-started/` (local, not committed).
- Repository: `atsuki-seo/Ozen`, on `main`. Range start: recorded in the Record section when work starts.
- Rules: `.rulesync/rules/overview.md`, `docs/gates.md`. Windows assets, Homebrew, LSP, the standard vocabulary, and the security policy stay out of this plan.

## 0. How to read this plan

Work proceeds in the stages of the Sequence section, in dependency order. Each stage ends in a commit after its checks pass. A new check and the documents it holds stay in that order: the check fails first, then the documents make it pass (`G-REPO-RED-FIRST`). The owner answered Q1 to Q4 on 2027-01-02. Implementation starts when the owner says to start.

## 1. Goal and scope

**Goal.** A writer who has not cloned the repository downloads the published archive, unpacks it, writes the first recipe, and reaches `ozen check` and `ozen render` at level 0.

Happy path:

1. Take the archive and `SHA256SUMS` from the published release.
2. Confirm `node` when the writer wants `ozen render`.
3. Write the soup recipe.
4. Run `ozen check` and `ozen render` at level 0.

The install steps are a how-to. The first recipe is a tutorial. The language and the commands stay in `reference/` and `cli/README.md`. Check levels are sequential: level 0 first, then today's conditions, then a kitchen.

### In scope

1. One Getting started whose commands run on the published binary.
2. An archive `README.md` whose relative links and image resolve inside the archive, or a packed Getting started that the archive README names.
3. A check that packs the Linux archive and reruns the happy path.
4. A lasting row of that check in `ci/goals.tsv`.
5. `G-DOCS-EXAMPLES` continues to run the README soup example. If Getting started carries its own `<!-- run: -->` line, it gets a row of the same goal.

### Out of scope

- Windows assets, Homebrew, LSP, the standard vocabulary, the security policy.
- New language features. `ozen new`, `ozen fix`, `ozen explain`, `ozen doc`, `ozen fmt`, `ozen diff`, and `--watch` stay out of the first steps while the published binary is v0.10.0.
- Estimates, schedules as the first success, bundles.

## 2. State at the writer walk

Taken on 2027-01-02 from `https://github.com/atsuki-seo/Ozen/releases/tag/v0.10.0`, without cloning. Machine: Linux x86_64. `node` v24.22.3 was present, then hidden. Evidence: `.audit/getting-started/friction/`.

| Step | Result | Evidence |
| --- | --- | --- |
| Empty work dir | empty | `01-empty-workdir`, exit 0 |
| Download `SHA256SUMS` and the Linux archive | both files arrived | `02`, `03`, exit 0 |
| `sha256sum -c SHA256SUMS` with only the Linux archive present | failed: the other two names are missing | `05`, exit 1 |
| `grep linux-x86_64 SHA256SUMS \| sha256sum -c -` | the Linux archive line succeeded | `58`, exit 0 |
| `sha256sum -c --ignore-missing SHA256SUMS` | the Linux line OK | `06`, exit 0 |
| `tar -xzf` | `ozen-0.10.0/` | `07`, exit 0 |
| `./bin/ozen --version` | `ozen 0.10.0` | `09`, exit 0 |
| `ozen --version` with `bin` not on `PATH` | `command not found` | `12`, exit 127 |
| `PATH` with `bin` prepended | `ozen 0.10.0`, check and render succeed | `18` to `20`, exit 0 |
| `./bin/ozen check` and `render` | same outputs as `PATH` | `21`, `22`, exit 0 |
| Archive `README.md` equals GitHub `README.md` at `v0.10.0` and at current `main` | identical | `46`, `47`, exit 0 |
| Soup copied from the README, `ozen check soup.ozen` | `result ok errors=0 warnings=0 infos=1` (`SCH009`) | `15`, exit 0 |
| `ozen render --kind recipe --lang en soup.ozen` with `node` | the README recipe text | `16`, exit 0 |
| `ozen check` with `node` hidden | same `result ok` | `60`, exit 0 |
| `ozen render` with `node` hidden | `sh: 1: exec: node: not found` | `59`, exit 141 |
| `ozen render --kind recipe --lang en soup.ozen` in a clean extract, no `soup.ozen` written | `ozen: no FILE given and no package.ozen in this folder` | `A-render-clean`, exit 2 |
| `scripts/build-core.sh --only core-gcc-release` in the archive | no such file | `30`, exit 127 |
| `site/favicon.svg` | missing | `33`, exit 2 |
| Relative links `cli/`, `core/`, `stdlib/`, `estimates/`, `bindings/`, `spec/`, `site/`, `CONTRIBUTING.md`, `toolchain.txt` | missing | `34-link-*`, exit 1 |
| Relative links `reference/README.md`, `renderers/README.md`, the three LICENSE files, `NOTICE` | present | `34-link-*`, exit 0 |
| `ozen new recipe soup` on the v0.10.0 binary | usage on stderr, no file written | `52`, exit 2 |
| `ozen new recipe soup` on the current `main` binary | `created soup.ozen` | `54`, exit 0 |
| `ozen check -k kitchen.ozen soup.ozen` with no kitchen file | `cli: kitchen not found: kitchen.ozen` | `D-check-without-kitchen-file`, exit 2 |
| Same check after copying `kitchen.ozen` from GitHub `cli/README.md` at `v0.10.0` | `result ok` | `D-kitchen-after-github-copy`, exit 0 |
| `ozen --help` on v0.10.0 vs current `main` | `main` adds `fix`, `explain`, `doc`, `fmt`, `diff`, `new`, and `--watch` | `57` |

The release page lists the assets and `SHA256SUMS`. It gives no extract command and no first `ozen` command. The GitHub README shows the soup and `ozen render`, then `## Build`. `CONTRIBUTING.md` has a heading `Getting started` for a clone and a build. `site/index.html` links Releases and does not give these steps. `cli/README.md` at `v0.10.0` does not list `ozen new`. Current `main` `cli/README.md` does. `VERSION` on `main` is still `0.10.0`. `scripts/make-release.sh` copies the root `README.md` into the archive. `G-DOCS-STRUCTURE` wants the root README headings to be exactly `Build`, `Documentation`, `License`. `G-DOCS-EXAMPLES` runs `scripts/check-readme-example.sh --readme README.md`. The `checks` job builds `core-gcc-release` before its goals. `.github/workflows/release.yml` already extracts the Linux archive and reruns the README render. That last sentence is from reading the workflow, not from the writer walk.

## 3. Design

The published archive is the writer's tree. Getting started names only files and commands that tree and the published `--help` hold.

The first success is level 0: one `soup.ozen`, `ozen check`, `ozen render`. The walk reached that success with `./bin/ozen` and with `bin` on `PATH`. A kitchen and today's conditions need files the archive does not contain. Those stay the next tutorial, after level 0. `--options today` looks up a block in a package; a lone `options.ozen` is passed as `--options options.ozen`.

`ozen new` is not a first step while the published binary is v0.10.0. The same command succeeded on the current `main` binary. First steps follow the published `--help`.

The current GitHub README cannot stay the archive README. That text sent the writer to `## Build` and to missing relative links, and `ozen render` of `soup.ozen` failed until the file was written. Candidate B, written for the archive and rerun on the public binary, reached `ozen 0.10.0`, `result ok`, and the soup recipe text. A rewritten shared how-to, with download, extract, write `soup.ozen`, `check`, and `render`, also reached those three outputs (candidate C rerun). Shared text still cannot keep the current relative links or `site/favicon.svg` unless the pack list grows.

`G-DOCS-EXAMPLES` keeps the README soup example. Getting started reuses that soup. If Getting started has a `<!-- run: -->` line, `scripts/check-readme-example.sh` gets a `--readme` row for that file.

The new check packs with `scripts/make-release.sh linux`, extracts into an empty folder, and reruns the happy path with the packed `bin/ozen`. It does not clone, and it does not read the GitHub release. The packed tree is the artifact the next release will publish. First-step commands stay inside the published v0.10.0 `--help`. The current `main` binary already has extra commands; those stay out of Getting started until a release prints them.

Data shape of the check: a temporary directory, the packed archive, an empty recipe folder, `soup.ozen` taken from the Getting started ` ```ozen ` block, stdout of `check` whose last line matches `result ok`, stdout of `render` equal to the tutorial's ` ```text ` block.

## 4. Sequence

Each stage is one concern. Stage 1 lands the failing check. Later stages make it pass.

1. Add `scripts/check-getting-started.sh` and its self-test. Pack the current tree. The happy path fails because Getting started is missing and the packed README does not carry the install commands. Add a `plan:plans/ozen-getting-started.md` row.
2. Write Getting started into the root `README.md`. Pack a different archive `README.md` whose relative links and image resolve. Keep `## Build` on the GitHub README for a clone. The packed README does not tell the writer to run `scripts/build-core.sh`.
3. Point the `site/` footer at the GitHub Getting started heading. Show the one-line checksum command. Do not make checksum a gate of the happy path. Keep first steps on v0.10.0 `--help`.
4. Turn the plan row into a lasting `checks` row. Keep `G-DOCS-EXAMPLES` on `README.md`. Run `scripts/goals.sh --push-local`, push, and read CI.

### Implementation grain

- `scripts/check-getting-started.sh`: the checker in the Goals section. It reads the soup from the packed `README.md`. Checksum is not a required step of this checker.
- `scripts/test-check-getting-started.sh`: empty input, missing binary, packed happy path.
- `scripts/selftests.txt`: one line for that self-test.
- `scripts/make-release.sh`: copy the packed README in place of the GitHub `README.md`.
- Packed README source, for example `docs/archive-README.md` or a file beside `scripts/make-release.sh`. Dead links listed in the State section are gone. `site/favicon.svg` is either packed or removed from the packed README. The packed README carries the same Getting started how-to and tutorial as the GitHub README, with archive paths.
- `scripts/test-make-release.sh`: the packed tree contains Getting started and no dead relative README link.
- Root `README.md`: Getting started how-to and tutorial, then the existing soup example, `## Build`, Documentation, License. `scripts/rules_docs.py` `structure` headings change to match. `G-DOCS-EXAMPLES` keeps the README soup row. If Getting started adds a second run line, raise that row's pass count.
- First steps: download, optional one-line checksum, extract, `./bin/ozen --version`, optional `PATH`, `node --version` before render. Write `soup.ozen`, `ozen check soup.ozen`, `ozen render --kind recipe --lang en soup.ozen`. Next: conditions, then kitchen. No `ozen new`, `fix`, `explain`, `doc`, `fmt`, `diff`, or `--watch`.
- `site/index.html` footer and `site/README.md`: point at the GitHub README Getting started heading. Do not copy the English how-to onto the Japanese page. `G-DOCS-SITE` stays on the page examples.
- `ci/goals.tsv`: plan row in stage 1, lasting `checks` row in stage 4.
- `.rulesync/rules/overview.md`: list this plan as `In progress.` when work starts, then generate agent files.

Until the next release, a writer who downloads the published v0.10.0 archive still sees the old packed README. GitHub `main` shows the new text as soon as it lands. The checker packs `HEAD`, so CI holds the archive of the next release.

## 5. Goals

Prerequisite goals: `G-DOCS-EXAMPLES`, `G-DOCS-LINKS`, `G-DOCS-STRUCTURE`, `G-DOCS-ENGLISH`, `G-REPO-SELFTEST-COVERAGE`.

Plan goals, run by hand as `plan:plans/ozen-getting-started.md` until the lasting row exists:

```bash
# G-DOCS-GETTING-STARTED: pack the Linux archive and rerun the writer happy path
scripts/check-getting-started.sh --ozen build/core-gcc-release/ozen
```

Pass line: `getting-started: N steps, 0 failed`, with `N` at least 1.

The checker:

1. Fails when `build/core-gcc-release/ozen` is missing.
2. Runs `scripts/make-release.sh linux --binary` of that `ozen` into a temporary `dist/`.
3. Extracts `ozen-$VERSION-linux-x86_64.tar.gz` into an empty folder.
4. Runs packed `bin/ozen --version` and wants `ozen $VERSION`.
5. Reads `soup.ozen` from the packed `README.md` Getting started tutorial.
6. Runs `ozen check soup.ozen` and wants exit 0 and a last line `result ok`.
7. Runs `ozen render --kind recipe --lang en soup.ozen` and wants the tutorial output.
8. Runs the same `check` with `node` hidden from `PATH` and wants exit 0.
9. Runs the same `render` with `node` hidden and wants a non-zero exit.
10. Wants every relative link and image of the packed `README.md` to exist in the extract.
11. Fails when the packed README still tells the writer to run `scripts/build-core.sh`.
12. Prints `getting-started: N steps, 0 failed`.

Empty input: no `--ozen` file, or a missing Getting started document, fails.

`G-DOCS-EXAMPLES` today:

```bash
scripts/check-readme-example.sh --readme README.md --ozen build/core-gcc-release/ozen
```

That row stays. The README soup `<!-- run: ozen render --kind recipe --lang en soup.ozen -->` remains the example that goal runs. If Getting started adds another `<!-- run: -->` line in `README.md`, raise the pass count of that row to the number of examples in the file.

Lasting row, after stage 4:

```
G-DOCS-GETTING-STARTED	checks	all	node,file:build/core-gcc-release/ozen	scripts/check-getting-started.sh --ozen build/core-gcc-release/ozen	^getting-started: ([1-9][0-9]*) steps, 0 failed$	^FAIL
```

Self-test line in `scripts/selftests.txt`, with an empty-input case.

## 6. Decisions

Taken from the reruns:

- D1. First success is level 0 `check` and `render`. Candidate B passed. Candidate D stopped until extra files were copied from GitHub.
- D2. Conditions and a kitchen are the next tutorial, not the first success.
- D3. First steps do not use `ozen new` while v0.10.0 is the published binary. Candidate E exited 2 on that binary.
- D4. The current GitHub README text is not kept as the archive README. Candidate A stopped at `## Build`, at missing links, and at `render` with no `soup.ozen`. A rewritten shared how-to reached level 0 (candidate C rerun). Archive-relative links still need a packed README that names only files in the archive, or GitHub URLs.
- D5. `./bin/ozen` is enough for the first success. `PATH` is optional. Both passed.
- D6. `ozen check` does not need `node`. `ozen render` does. The how-to says so, and the checker reruns both.
- D7. The checker packs the tree. It does not download the GitHub release. The writer walk already used the published assets.

The owner answered on 2027-01-02:

- Q1. Put Getting started in the root `README.md`. The packed archive gets its own README text. `G-DOCS-STRUCTURE` headings change.
- Q2. Show the checksum, do not make it required. Use `grep linux-x86_64 SHA256SUMS | sha256sum -c -`, not bare `sha256sum -c SHA256SUMS`.
- Q3. Point the `site/` footer at Getting started. Do not copy the English how-to onto the Japanese page.
- Q4. Match published v0.10.0. Do not put `ozen new` or the other `main` commands in the first steps.

## 7. Out of scope leftovers

macOS archive names may appear in the how-to as a download choice. This walk ran the Linux binary only. Windows remains out of scope.

## 8. Verification

Each stage runs `scripts/build-core.sh --only core-gcc-release`, `scripts/check-getting-started.sh --ozen build/core-gcc-release/ozen` once that script exists, `scripts/goals.sh G-DOCS-EXAMPLES`, `scripts/goals.sh --lint`, and the self-test of the new checker. Stage 4 runs `scripts/goals.sh --push-local`, pushes, and reads the CI runs of that push.

Live predicate: from a packed archive in an empty folder, the Getting started commands print `ozen $VERSION`, `result ok` from `check`, and the soup recipe text from `render`.

## 9. Record

- Range start: not started. The owner answered Q1 to Q4. Implementation starts on the owner's go.
- Q1 root README. Q2 checksum optional. Q3 site footer pointer. Q4 match v0.10.0.
