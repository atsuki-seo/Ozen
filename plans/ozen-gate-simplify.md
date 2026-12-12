# Simplifying the gates: a table of goals and one runner (A4)

- Written: 2026-12-12
- Source: the review `ozen-gate-simplify.md` (outside the repository), its proposals 2 and 3, decided as recommended
  (QS3: this plan, after the gate feedback plan and before C2; QS4: the runner in Python with the standard library
  only; QS5: full self-tests for the checkers of product rules, three-case smoke tests for the scripts of the
  process).
- Repository: `atsuki-seo/Ozen`, on `main`.
- Rules: `.rulesync/rules/overview.md` (gates, plans, publishing), `docs/gates.md` (goals, tiers, CI).

## 0. How to read this plan

- Each task ends in a command whose result decides it. This plan's goals (`G-GS-*`, §5) check only what the plan
  reaches: the standing gates pass, every goal keeps a verdict, no product file changes, and the gate code is
  smaller. None of them reads this file.
- §2's decisions were settled by the review and by the reasons given; none is left open.
- A mutation check is kept as a self-test case, or as one line of the commit message when it breaks the
  implementation. §9 holds only the range start, the phase gates, and the end.

---

## 1. Goal and scope

**Goal.** Today each goal is a hand-written bash function in `scripts/goals.sh` (91 goals, 1,604 lines), and the
promises every goal must keep (a count of zero fails, a failure is never swallowed, the lines that tell why are
printed, a missing tool is named) are guarded by parsing that bash in `scripts/check-gates.py` (1,608 lines) and
by 1,202 lines of `scripts/test-goals.sh`. The review found that this layer caught almost only its own defects.
This plan makes the goals rows of a table and keeps the promises in one runner, by construction:

- `ci/goals.tsv`: one row per check of a goal: the goal, its gates, its tier, the tools it needs, the command, the
  pattern of a passing last line (with the count it examined), and the pattern of the detail lines.
- `scripts/goals.py`: the runner. `scripts/goals.sh` stays as the entry point every caller uses and execs it.
- `scripts/rulelib.py` and four checkers (`rules_repo.py`, `rules_docs.py`, `rules_core.py`, `rules_build.py`): the
  checks that were inline bash, as subcommands that end in `NAME: N checks, F failed`.

### In scope

- The runner, the table and the checkers, with self-tests (D1–D5).
- Removing `scripts/lint.txt`, `ci/goals.txt`, `scripts/plan-goals.txt`, the goal functions of `scripts/goals.sh`,
  and the shell parsing of `scripts/check-gates.py` (`nonempty`, `need`, the shell texts).
- The self-tests of the process scripts as three-case smoke tests (proposal 3).
- `docs/gates.md`, `CONTRIBUTING.md` and `.rulesync/rules/overview.md` where they describe goals.

### Out of scope (why)

- **Product code, tests and outputs** (`core`, `cli`, `stdlib`, `estimates`, `renderers`, `bindings`, `tests`,
  `spec`, `tools`, `samples`, `phrases`, `schemas`): the plan moves checks, it does not change what they check.
- **The checkers of product rules** (`check-layers.py`, `check-libc-calls.py`, `run-golden.sh`, ...) and their
  self-tests: called from the table as they are.
- **The CI jobs and workflows**: they keep calling `scripts/goals.sh --job JOB`; `G-REPO-WORKFLOWS` keeps its checks.
- **The agent files and rulesync** (proposal 7, QS11: not now).

---

## 2. Decisions

### D1. The table holds checks, not goals [decided]

- **Decision:** one row per check; a goal is the rows that share its ID, and they must agree on gates, tier and
  tools. (2026-12-12, settled: the review's form, and today's goals are lists of checks.)
- A goal of today with four `want_last` calls becomes four rows; a goal with greps and comparisons becomes one row
  that calls a checker subcommand.

### D2. Commands run without a shell [decided]

- **Decision:** the command field is split with `shlex.split` and run without a shell; `sh -c` and `bash -c` are
  refused by the runner. A check that needs a pipe lives in a script. (2026-12-12, settled: a shell in the table
  would bring back the parsing this plan removes.)

### D3. A check passes on its exit status and its last line [decided]

- **Decision:** exit status 0 and a last non-empty line that fully matches the pass pattern, whose one group is a
  count of at least 1. (2026-12-12, settled: G2 and G3 by construction; today `want_last` ignores the exit status.)

### D4. The gates of a goal [decided]

- **Decision:** the gates field is a comma list of `lint` (commit time, base tools only), `lint2` (commit time
  when the tools are present, else skipped there; CI runs it in its job), a job of `ci/jobs.txt`, or
  `plan:<plan file>`. The tier field is `all` or `maintainer`. The `range-start` line and the sentence checks of
  the list of plans go: a plan's range start lives in its §9. (2026-12-12, settled: one place per fact.)

### D5. Where the inline checks go [decided]

- **Decision:** `scripts/rules_repo.py` (publishing, licenses, agents, setup, workflows, release, versions, tools),
  `scripts/rules_docs.py` (documents, links, reference, README, samples), `scripts/rules_core.py` (the core and its
  builds), `scripts/rules_build.py` (API, std, vocabulary, renderers, platforms), on the shared `scripts/rulelib.py`.
  (2026-12-12, settled: files of under 1,000 lines, split by what they read, so four people can write them at once;
  the core goals alone are 18.)

---

## 3. Facts (2026-12-12, at the range start)

- 91 goals: 38 lint (5 of them tier 2), 54 in CI jobs, 0 plan goals. 25 goals are only `want_last` calls; 66 mix
  `want_eq`, `want_ge1`, `want_none`, `want_grep0`, `want_ok`, `count_is`, `want_re` and inline Python.
- Callers of `scripts/goals.sh`: `ci.yml` and `release.yml` (`--job`), `agents.yml` (`--lint`, `--job agents`, one
  goal), the hooks (`--lint`, two goals), `check-selftests.sh` and `G-REPO-LINT-BUDGET` (`--lint`), and the docs.
- `--push-local` (bash, about 100 lines) builds the four configurations in a worktree and runs the push-class goals
  8 at a time; a CI goal run here without `--local` reads its result from the newest covering CI run (`gh`).
- `check-gates.py`: `lists` (the three lists, jobs, plans), `workflows`, `plans` (no gate reads a plan or a tag),
  `nonempty` and `need` (the bash parser, about 1,000 lines with the shell texts).

### 3.1 To confirm at the start

- Every summary line a `want_last` reads today ends with a status of 0 from its script. If one does not, the
  script is fixed to exit 0 on success, or the row keeps the old behaviour with the field `status=any` (§4.1).

---

## 4. Behaviour

### 4.1 The table

- **S1** `ci/goals.tsv` has lines `GOAL<TAB>GATES<TAB>TIER<TAB>TOOLS<TAB>COMMAND<TAB>PASS<TAB>PICK`; empty lines and
  lines starting with `#` are ignored.
- **S2** A line with another number of fields, an unknown gate, an unknown tier, or a `PASS` that does not compile
  or has not exactly one group is reported by the runner with its line number, and every command fails.
- **S3** Rows of one goal that differ in gates, tier or tools are reported in the same way.
- **S4** `TOOLS` is `-` or a comma list of commands, `py:MODULE`, `file:PATH` (a file the check reads, such as
  `file:build/core-gcc-release/ozen`), `env:NAME` (a variable that is set and not empty, such as `OZEN_ARTIFACTS`),
  or `pinned` (the toolchain of `toolchain.txt`, as `scripts/check-tools.sh` finds it).
- **S5** `PICK` is `-` (print the first 40 lines on failure) or a pattern of the detail lines.

### 4.2 One check

- **S6** A check runs `COMMAND` from the repository root without a shell; `sh -c` and `bash -c` are refused.
- **S7** It passes only when the exit status is 0, the last non-empty line fully matches `PASS`, and the group is a
  number of at least 1.
- **S8** On failure it prints `FAIL  GOAL: got 'LAST', want /PASS/`, then the lines that match `PICK` (at most 40,
  then `... N more`), or the first 40 lines when none match.
- **S9** Under `--job JOB` the whole output of each check is kept in `out/goals/JOB/GOAL.N.log`.
- **S10** A tool is present when the command is on `PATH` and one of `--version`, `-version`, `-v` exits 0; a
  module when `python3 -c 'import MODULE'` succeeds; a file when it exists.

### 4.3 A goal and a run

- **S11** A goal passes when all its checks pass; it prints `goal ID: pass (N checks)` or
  `goal ID: FAIL (F of N checks)`.
- **S12** A goal with a missing tool fails with `need: TOOL missing`, except under `--skip-missing` or for a
  `lint2` goal in `--lint` outside CI, where it prints `goal ID: skipped (need TOOL)`.
- **S13** In CI (`GITHUB_ACTIONS=true`) `--skip-missing` is refused, and a `lint2` goal is left to its job:
  `--lint` ends with `tier 2: N goals, run by their jobs`.
- **S14** A `maintainer` goal outside the maintainer tier prints `goal ID: not run (the maintainer's rule)`; the tier
  is the one of `docs/gates.md` (the git setting `ozen.maintainer`, `OZEN_MAINTAINER=1`, or a CI run of
  `atsuki-seo/Ozen` that is not a pull request).
- **S15** A goal whose gates name a CI job, run with neither `--local`, `--job` nor `--lint` outside CI, reads its
  verdict from the newest successful run of that job that covers `HEAD` (as today); with none it fails and names
  `gh workflow run ci.yml` and `--local`.
- **S16** `--lint` runs the goals of the gates `lint` and `lint2`; `--job JOB` the goals whose gates name `JOB`
  and writes `out/goals/JOB.txt` with `ID pass`, `ID fail` or `ID maintainer` lines; `--list` prints every goal ID.
- **S17** `--lint` and `--job` stop before the first goal when a tool of `scripts/base-tools.txt` is missing.
- **S18** The exit status is 0 only when no goal failed and at least one goal passed.
- **S19** `--push-local` keeps its behaviour and its last lines: `push-local: N goals, P passed, F failed, S not
  run` and a `not run:` line for each goal left out.
- **S20** `scripts/goals.sh` passes all its arguments to `python3 -B scripts/goals.py`.

### 4.4 The checkers

- **S21** `rulelib.Report` offers `eq`, `ge1`, `none(label, examined, found)`, `grep0(label, pattern, pathspec)`,
  `want(label, cond, detail)`; each prints `ok    LABEL: VALUE` or `FAIL  LABEL: ...`.
- **S22** `none` and `grep0` fail when nothing was examined (no tracked file matches the pathspec).
- **S23** `eq` with a wanted value of `0` or `"0"` raises, naming `none` or `grep0`.
- **S24** A subcommand ends with `NAME: N checks, F failed`; its row's pass pattern is
  `^NAME: ([1-9][0-9]*) checks, 0 failed$` and its pick pattern `^FAIL `.
- **S25** Every goal of the range start keeps every check it had, as a row or as a check of a subcommand.
- **S26** Every new checker script has a self-test with an empty-input case and at least one failing case for each
  subcommand (`G-REPO-SELFTEST-COVERAGE`).

### 4.5 What leaves

- **S27** `scripts/lint.txt`, `ci/goals.txt` and `scripts/plan-goals.txt` are gone; no tracked file names them but
  this plan and `plans/README.md`.
- **S28** `scripts/check-gates.py` has no `nonempty` or `need` command; `G-REPO-GATES-NONEMPTY` and
  `G-REPO-GATES-NEED` are gone. `lists` reads the table and `ci/jobs.txt`; `plans` reads the commands of the table
  and the scripts under `scripts/`.
- **S29** The self-tests of the process scripts (`.githooks/*`, `check-push-range.sh`, `check-red-first.sh`,
  `check-commit-separation.sh`, `check-clean-tree.sh`, `check-schedule-age.sh`, `check-release-tag.sh`,
  `setup.sh`, `rulesync.sh`, `check-ci-green.sh`, `check-selftests.sh`) have three cases each: a clean input
  passes, one planted violation fails, an empty input fails.

---

## 5. Goals

`START` is the range start of §9.

| ID | Command | Passes when |
| --- | --- | --- |
| `G-GS-LINT` | `scripts/goals.sh --lint` | exit 0, no `FAIL` line |
| `G-GS-PUSH` | `scripts/goals.sh --push-local` | last lines `push-local: N goals, N passed, 0 failed, 0 not run` on a machine with the tools |
| `G-GS-CI` | `scripts/check-ci-green.sh --main` after the phase gate push | the push run of `ci.yml` and `agents.yml` at the pushed SHA succeeded |
| `G-GS-PARITY` | `diff <(git show START:scripts/goals.sh \| sed -nE 's/^goal_(G_[A-Z0-9_]+)\(\).*/\1/p' \| tr _ - \| grep -vE '^G-REPO-GATES-(NONEMPTY\|NEED)$' \| sort) <(scripts/goals.sh --list \| sort)` | empty |
| `G-GS-SAME` | `git diff --stat START -- core cli stdlib estimates renderers bindings tests spec tools samples phrases schemas` | empty |
| `G-GS-SMALLER` | `wc -l` of the gate code (§5.1) at `START` and at `HEAD` | `HEAD` at least 2,000 lines fewer |

### 5.1 Gate code

`scripts/goals.sh scripts/goals.py scripts/rulelib.py scripts/rules_*.py scripts/check-gates.py scripts/test-goals.sh
scripts/test-check-gates.sh scripts/test-rules-*.sh scripts/test-rulelib.sh scripts/lint.txt ci/goals.txt
ci/goals.tsv scripts/plan-goals.txt` and the self-tests of S29 (those of them that exist).

### 5.2 Self-tests

| Self-test | What it decides | Task |
| --- | --- | --- |
| `scripts/test-goals.sh` (rewritten) | S1–S20 on fixture tables in a temporary repository | P1-1 |
| `scripts/test-rulelib.sh` | S21–S24 | P1-1 |
| `scripts/test-rules-repo.sh`, `-docs.sh`, `-core.sh`, `-build.sh` | each subcommand passes on a clean fixture, fails on one planted violation; empty input fails | P1-2–P1-4 |
| the smoke tests of S29 | three cases each | P3-1 |

A failing test is not weakened; its cause is found, and a disagreement with §4 is reported.

### 5.3 Coverage

| S | Aspect | Test or goal | Break it by | Task |
| --- | --- | --- | --- | --- |
| S1 | normal | `test-goals.sh` table-ok | read only the first column | P1-1 |
| S2 | bounds | `test-goals.sh` table-fields, table-gate, table-group | accept any field count | P1-1 |
| S3 | data | `test-goals.sh` table-disagree | skip the comparison of rows | P1-1 |
| S4 | normal | `test-goals.sh` tools-module, tools-file, tools-env-*, tools-pinned* | treat `py:` as a command | P1-1 |
| S5 | normal | `test-goals.sh` pick-none, pick-lines | ignore `PICK` | P1-1 |
| S6 | not applied | `test-goals.sh` shell-refused | run through `sh -c` | P1-1 |
| S7 | bounds | `test-goals.sh` zero-count, exit-1, last-line, empty-output | drop the count test | P1-1 |
| S8 | normal | `test-goals.sh` details-picked, details-more | print no details | P1-1 |
| S9 | path | `test-goals.sh` job-logs | keep no log | P1-1 |
| S10 | not applied | `test-goals.sh` tool-not-running | test only `PATH` | P1-1 |
| S11 | normal | `test-goals.sh` goal-pass, goal-fail | pass on the first check | P1-1 |
| S12 | not applied | `test-goals.sh` need-missing, lint2-skip, skip-missing | skip everywhere | P1-1 |
| S13 | path | `test-goals.sh` ci-skip-refused, ci-tier2-left | allow skips in CI | P1-1 |
| S14 | not applied | `test-goals.sh` maintainer-not-run, maintainer-runs | run every goal | P1-1 |
| S15 | path | `test-goals.sh` ci-result-read, ci-result-none (fake `gh`) | run the goal here | P1-1 |
| S16 | path | `test-goals.sh` lint-set, job-results, list | run every goal for `--lint` | P1-1 |
| S17 | not applied | `test-goals.sh` base-tool-missing | skip the base tools | P1-1 |
| S18 | bounds | `test-goals.sh` no-goal, all-skipped | exit 0 with no pass | P1-1 |
| S19 | path | `G-GS-PUSH` | — (the goal runs it whole) | P2-3 |
| S20 | path | `G-GS-LINT`, `G-GS-CI` | — (every caller goes through it) | P2-1 |
| S21 | normal | `test-rulelib.sh` report-lines | print nothing on pass | P1-1 |
| S22 | bounds | `test-rulelib.sh` none-empty, grep0-no-files | pass on nothing examined | P1-1 |
| S23 | not applied | `test-rulelib.sh` eq-zero | allow `eq(…, 0, …)` | P1-1 |
| S24 | normal | `test-rulelib.sh` summary | count only failures | P1-1 |
| S25 | data | `G-GS-PARITY`; the audit of P4-1 against each old goal body | drop a check from a subcommand | P1-2–P1-4, P4-1 |
| S26 | data | `G-REPO-SELFTEST-COVERAGE` | remove a failing case | P1-2–P1-4 |
| S27 | data | `git grep -lE 'scripts/lint\.txt\|ci/goals\.txt\|plan-goals\.txt' -- ':!plans'` is empty | leave a mention | P2-2 |
| S28 | data | `python3 -B scripts/check-gates.py nonempty` exits 2 (unknown command) | keep the command | P2-2 |
| S29 | data | the smoke tests pass, and `grep -c '^check\|^case'` style counts in each is 3 (P3-1) | keep the old cases | P3-1 |

```bash
diff <(sed -n '/^## 4\./,/^## 5\./p' plans/ozen-gate-simplify.md | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' plans/ozen-gate-simplify.md | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)
```

The audit of P4-1 (an independent subagent, 2026-12-12) found no lost check among the 89 goals, 3 weaker checks
that matter and 6 smaller ones. All are restored except where noted:

- Restored: the `plans` scan follows the scripts that scanned files name, to any depth (W1); an excluded path that
  matches no file fails `grep0` and `G-REPO-NO-OLD-FORMS` (W2); a blank line of the list fails
  `G-CORE-LANG-ITEMS` (W3); `sha256sum -c` must succeed (W4); the pass pattern of `G-REPO-SEPARATION` pairs
  `staged:` with files (W5); `G-PLAT-ANDROID` finds libraries at any depth (W7); a field line without a name
  counts as missing (W8); indented comments of `scripts/selftests.txt` are not self-tests (W9).
- Not restored: W6 (`G-PLAT-LINUX` no longer keeps duplicate dynamic symbols): a library has none.
- Changes kept: `G-VOCAB-CHECK-FAST` runs the unit tests of a staged frozen folder outside `--lint` too, and fails
  without `openpyxl` instead of skipping; `G-REPO-TOOLS` needs `pinned`, so a mismatch shows as
  `need: pinned missing` rather than the lines of `check-tools.sh`; the goals of a job run in table order; every
  check also wants exit 0; the check of `# range-start` lines went with D4.

---

## 6. Phases and tasks

Each phase gate runs `scripts/goals.sh --push-local`, pushes, and reads the CI runs of the push (`G-GS-CI`) before
the next phase. Reports name each platform: "Linux: goals pass. macOS, iOS, Android: in CI only."

### Phase 0 — start

| ID | Task | Done when |
| --- | --- | --- |
| P0-1 | Commit this file; record the range start in §9; add the plan to the list of plans in `.rulesync/rules/overview.md` | `grep -c '^- Range start: [0-9a-f]\{40\}$' plans/ozen-gate-simplify.md` gives 1 |

### Phase 1 — the new runner beside the old one (nothing calls it yet)

| ID | Task | Done when |
| --- | --- | --- |
| P1-1 | `scripts/goals.py`, `scripts/rulelib.py`, a table of the 25 `want_last`-only goals in `ci/goals.tsv`, the new runner self-test `scripts/test-goals-py.sh` and `scripts/test-rulelib.sh` | both self-tests pass; `python3 -B scripts/goals.py --root . GOAL` passes for each of the 25 |
| P1-2 | `scripts/rules_repo.py` and its rows, `scripts/test-rules-repo.sh` | the self-test passes; each of its goals passes with `goals.py` |
| P1-3 | `scripts/rules_docs.py` and its rows, `scripts/test-rules-docs.sh` | as P1-2 |
| P1-4 | `scripts/rules_core.py` and `scripts/rules_build.py` with their rows, `scripts/test-rules-core.sh`, `scripts/test-rules-build.sh` | as P1-2 |
| P1-5 | Phase gate | `G-GS-SAME`; every ID of the old `--list` passes with `goals.py` on `HEAD` (`--local` for CI goals with the tools here) |

### Phase 2 — switch

| ID | Task | Done when |
| --- | --- | --- |
| P2-1 | `scripts/goals.sh` becomes the wrapper (S20); `scripts/test-goals.sh` becomes the runner self-test of P1-1 | `G-GS-LINT`; `G-GS-PARITY` |
| P2-2 | Remove the three lists and the shell parsing of `check-gates.py`; `lists` and `plans` read the table; update `selftests.txt`, `docs/gates.md`, `CONTRIBUTING.md`, the overview and `plan-deps-exceptions.txt` | S27 and S28 commands; `G-GS-LINT` |
| P2-3 | Phase gate | `G-GS-PUSH`, `G-GS-CI`, `G-GS-SAME` |

### Phase 3 — the smoke tests of the process scripts

| ID | Task | Done when |
| --- | --- | --- |
| P3-1 | Cut the self-tests of S29 to three cases each | each passes; `G-REPO-SELFTESTS` |
| P3-2 | Phase gate | `G-GS-PUSH`, `G-GS-CI` |

### Phase 4 — end

| ID | Task | Done when |
| --- | --- | --- |
| P4-1 | Audit: a subagent compares each goal body of `START:scripts/goals.sh` with its rows and subcommands and lists any check that was lost; each is restored or its removal is written in §5.3 | the audit's findings are answered at the end of §5.3 |
| P4-2 | Final gate; the plan leaves `plans/` for a line in `plans/README.md` | `G-GS-PUSH`, `G-GS-CI`, `G-GS-PARITY`, `G-GS-SAME`, `G-GS-SMALLER` |

---

## 7. Dependencies and files

| ID | Depends on | Files |
| --- | --- | --- |
| P1-1 | P0-1 | `scripts/goals.py`, `scripts/rulelib.py`, `ci/goals.tsv`, `scripts/test-goals-py.sh`, `scripts/test-rulelib.sh` |
| P1-2 | P1-1 | `scripts/rules_repo.py`, `scripts/test-rules-repo.sh`, rows in `ci/goals.tsv` (handed back as a fragment) |
| P1-3 | P1-1 | `scripts/rules_docs.py`, `scripts/test-rules-docs.sh`, rows (fragment) |
| P1-4 | P1-1 | `scripts/rules_core.py`, `scripts/rules_build.py`, their self-tests, rows (fragment) |
| P2-1 | P1-5 | `scripts/goals.sh`, `scripts/test-goals.sh`, `scripts/test-goals-py.sh` |
| P2-2 | P2-1 | `scripts/check-gates.py`, `scripts/test-check-gates.sh`, the lists, docs, overview |
| P3-1 | P2-3 | the self-tests of S29 |
| P4-1 | P3-2 | this file |

P1-2, P1-3 and P1-4 run at the same time in separate worktrees; their rows come back as fragments and are joined
into `ci/goals.tsv` by the owner of this plan.

---

## 8. Handed to the user

- Whether the shorter self-tests of the process scripts (S29) still give enough confidence when one of those
  scripts changes — not decidable by a command: it is a judgement of risk against upkeep.

---

## 9. Record

- Range start: b04c1ce1c6b6b5c09cafdb8ddc7ffb8a93e69f7a
- Phase gate P0: push `7eb15501`; ci.yml run 48937293110 failed (the goals self-test ran its contributor cases as
  the maintainer, from the CI variables); push `17c5fd9f` with `CI-Fix: 48937293110`, ci.yml run 48939173033 and
  agents.yml run 48939172917 succeeded.
- Phase gate P1–P4-1: `scripts/goals.sh --push-local` gave `push-local: 51 goals, 51 passed, 0 failed, 11 not run`
  (the same 11 as before the switch: tools of CI only); push `3bcc7b7e`, ci.yml run 48943056084 and agents.yml run
  48943056030 succeeded; hand run 48943065016 of every job succeeded (linux, checks, wasm, determinism, gate, tools, fuzz, ios,
  android, platforms).
- Changed outputs: none (`G-GS-SAME` empty).
- End: `G-GS-PARITY` empty, `G-GS-SAME` empty, `G-GS-SMALLER` not met: the gate code went from 7,672 to 5,854
  lines (−1,818, want at least −2,000). The four checkers and their self-tests are 2,850 lines: the failing cases
  of the old goals moved into the self-tests of the checkers instead of going away, as QS5 keeps full self-tests
  for the checkers of product rules. Left to the user: accept the shortfall, or cut those cases.

---

## 10. Risks

- **R1. A check is lost in the move.** Detected by `G-GS-PARITY` (goal IDs), the failing cases of each subcommand,
  and the audit of P4-1 (checks inside goals).
- **R2. The exit status of a script was never 0 on success.** Found by P1-5; fixed in the script (§3.1).
- **R3. `--push-local` changes its timing.** The goal runs it whole; the time is reported at each gate.
