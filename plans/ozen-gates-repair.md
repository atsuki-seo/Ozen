# Plan for repairing the verification gates

- Created: 2026-12-05
- Source: none (no upstream code). The starting point is a review of the repository at `ceaac5e` (version 0.3.0), made on 2026-12-05 outside this repository after the estimates split ended. Its gate records (g01–g22, measured logs; g30, a row-by-row classification of every goal and of every other check) are kept with the review and are cited here as "review g01" and so on.
- Target: this repository (`atsuki-seo/Ozen`), `main`. The facts in §3 were read and run at `ceaac5e`, with `build/core-gcc-release/ozen` (`ozen 0.3.0`, built by hand with an untracked script; the working machine has no CMake).
- Rules: `CLAUDE.md` (work on `main`, committed files in English, `G-REPO-NOREPLY` before every push, the pre-commit hook runs the lint goals, the goals of a plan are retired when it ends). Every earlier plan has ended; the lint goals of `scripts/lint.txt` and the standing goals of `scripts/goals.sh` are prerequisite goals of this plan (§5).

## 0. How to read this plan

- This plan follows the estimates split and continues its numbers. Design decisions start at **D216** and spec items at **S1509** (the estimates split ends at D215 and S1508).
- Every completion condition is a command whose result decides pass or fail. Checks by people are not tasks; they go to the hand-over list in §8.
- Completion conditions refer to the prerequisite goals of §5, to the new standing goals listed in §5.1 (their checks are the S items named there), and to the `G-GR-*` goals defined in §5. The code block in §5 holds the authoritative commands of the `G-GR-*` goals.
- The scope and five questions of the review (Q15–Q19) were decided by the user on 2026-12-05, before this plan was written, in one answer ("decide them all as recommended"). They are facts of §1, not decisions of §2. The thirty-one decisions of §2 (D216–D246) were decided on 2026-12-05, after the plan was written, by one answer of the user: "decide them all as recommended"; none of them was confirmed one by one. D243–D246, and the changes of D219, D222–D225, D227, D228, D230–D233, D237 and D239, come from the audit of the plan (§5.3, end).
- "Today" in §3 and in the examples means the state at `ceaac5e`.
- Each checkable claim in §4 has a spec item ID. The coverage table in §5.3 assigns each S item a test, a goal, or a hand-over in §8 with its reason.
- Words used in this plan:
  - **goal**: a function `goal_G_*` of `scripts/goals.sh`; `scripts/goals.sh --list` prints them.
  - **gate**: a place that runs checks without anyone asking: the pre-commit hook, the pre-push hook, a CI job on push, a scheduled CI job, a job on a release tag.
  - **gate list**: a file that puts goals on a gate: `scripts/lint.txt` (the pre-commit hook and the `agents` job), `ci/goals.txt` (a CI job each), and, while a plan is in progress, `scripts/plan-goals.txt` (D218).
  - **push class** and **schedule class**: the jobs of `ci.yml` that run on every trigger of the workflow, and those that run only on the weekly schedule, on a hand start and on a release tag (Q15, Q16).
  - **zero pass**: a check that passes when its input is empty, has no matches because its path or pattern is wrong, or when a tool is missing (the criterion G2 of the review).
  - **frozen vocabulary**: `spec/vocab/`, `tools/vocabcheck/` and the files that only they read (Q17, D231).

---

## 1. Purpose and scope

**Purpose**: Make every check that the repository defines run at some gate on its own (criterion G1), and make every check fail when it has no input, finds nothing to count, or lacks a tool (criterion G2). The compiler, the CLI, the standard library and the estimates (`core/`, `cli/`, `stdlib/`, `estimates/`) do not change, and neither does any output.

Today 56 of the 94 goals run nowhere unless someone runs them by hand, among them 20 of the 36 goals that earlier plans named as the successors of their lasting rules; about ten checks cannot fail; the CI fuzz job does not mutate; and several standing goals read the text of the finished roadmap or tags that are not on GitHub (§3).

```
$ scripts/goals.sh --list | grep -vxFf <(grep '^G-' scripts/lint.txt; awk '{print $2}' ci/goals.txt) | wc -l
56                                  # today
0                                   # after this plan (plan goals excepted while a plan is in progress)
```

### In scope

- The classification of every goal and of every other check (review g30): keep, fix, move, merge, remove; the table of §4.2 and §4.3. The goals removed are `G-PLAT-CI` and `G-VOCAB-LISTS-COPY`; the other checks removed are the CI trigger on `*-end` tags, `scripts/check-lists-copy.py` and, at the end, `scripts/check-plan-tests.sh` (D239).
- The checks that guard the gates (review g30 §3): the lists cover every goal (3-A, D220); no zero pass, through one helper (3-B, D221); a missing tool fails, with `need` declarations, and `scripts/check-red-first.sh` stops on a failed build instead of counting it red (3-C, D222); no standing goal reads a plan or a plan's tag (3-D, D223); every runnable script has a self-test (3-E, D226); CI leaves the working tree clean (3-F, D227); lint and `G-REPO-NOREPLY` run on every push in a workflow without path filters (3-G); the checks that read history start from the last successful run (3-H, D224); a stalled schedule gives a warning in the `agents` job (3-I, D236).
- The goals that read a plan's text or the tag `plan-start`, rewritten (review g30 §4).
- `G-CORE-ESTIMATES-SEPARATE` widened to all of `core/src` and `cli/src` except the files of the estimates, with a list of exceptions that each name their reason and the later plan that removes them (D233).
- The iOS and Android digests compared with the Linux digest inside CI (D234).
- The checks that cannot fail (`G-VOCAB-READONLY`, `G-CORE-PURE`, `G-REND-HTML`, the lint goals that pass with 0, the `grep` checks that pass on 0 matches, `G-REND-TESTS`) and the CI fuzz that does not mutate; the hidden order between goals (`G-REND-HTML` and `G-REND-SELFCONTAINED` read what `G-REND-PHRASES-RENDER` writes, which reads what `G-API-SCHEMA` and `G-SAMPLE-CHECK` write), resolved (D229).
- The decisions of the review, taken as given (2026-12-05, the user, "all as recommended"):
  - **Q15**: the 42 goals that run nowhere run on every push in a new `checks` job (two if it is too slow) beside the `linux` job; `wasm` and the determinism check run on every push beside them; `ios` and `android` run only on the schedule and on `v*` tags.
  - **Q16**: a weekly schedule runs every platform and the fuzz targets for 600 s each; the CI no longer starts on `*-end` tags; the `agents` job warns when the schedule has not succeeded for 14 days.
  - **Q17**: `spec/vocab/` and `tools/vocabcheck/` are a frozen vocabulary table; the `G-VOCAB-*` goals become two, "the checkers pass" and "the content does not change"; the MEXT food composition table is not fetched, and `data/mext-fct-2023/refuse.csv` is fixed data.
  - **Q18**: `G-DOCS-ENGLISH` reads every tracked file; the files allowed to hold Japanese are listed, each with a reason.
  - **Q19**: the commit-time checks grow (G1, G2, no plan reliance, self-test coverage; about +0.5 s); `G-REPO-SEPARATION` reads only the staged changes at commit time and the range since the last successful run in CI; the lint time has a budget in §4 and a goal (today 5.2–5.7 s).
- The documents that describe the gates (`CONTRIBUTING.md`, `scripts/lint.txt`, the comments of `ci.yml`, `spec/README.md`), and the translation of `docs/concept.md` that the widened English check requires (D232).

### Out of scope (reasons)

- **Any change of the compiler's behavior or output**: the purpose. `core/`, `cli/`, `stdlib/`, `estimates/`, `phrases/`, `schemas/`, `renderers/lib/`, `bindings/`, the goldens, the CLI tests and the samples do not change (S1599).
- **The layer direction (`grep` of calls across layers) and the check of duplicated tables** (built-in names, removed syntax, emit kinds, `Options` and CLI flags, reserved words, `@needs`): they need the files split first, which is the next plan of the review (B). Adding them now would mean exception lists as long as the checks.
- **Comparing outputs with changed estimates data, the internal limits that cut silently, and the retired diagnostics in the generated reference**: they change outputs, which is the plan after next (C). The bare name `heating` that `resolve.c` still accepts stays, as an exception of `G-CORE-ESTIMATES-SEPARATE` (D233).
- **Publishing `v0.3.0`**: the user's decision. `G-REPO-RELEASE-PUBLISHED` still fails until then; this plan only moves it to the release workflow, where it runs after a release (D238).
- **Fetching the MEXT workbook**: Q17.
- **Checks by people**: handed over in §8.

---

## 2. Design decisions

### D216. Plan name, goal prefix and start tag [decided]

- **Decision:** As recommended: `plans/ozen-gates-repair.md`, the goal prefix `G-GR-`, the start tag `gr-start`, the range `GR=gr-start..HEAD`. (2026-12-05, confirmed by the user)
- **Recommendation**: the file `plans/ozen-gates-repair.md`, the goal prefix `G-GR-`, the start tag `gr-start`, the range `GR=gr-start..HEAD`, and the records of the plan under `tests/gr/` if any are needed (none are planned).
  - Reason: "gates repair" says what the plan does; `GR` is used by no plan.
- Alternative: `plans/ozen-gates.md`, `G-GT-`, `gt-start`. Shorter, but it does not say that the plan repairs rather than adds.

### D217. Where to work, when to start, and pushing [decided]

- **Decision:** As recommended: work on `main`; P0-2 starts when the user says so; the self-test of a new or changed checker is committed before the checker; the user is asked before every push. (2026-12-05, confirmed by the user)
- **Recommendation**: work on `main`. P0-2 starts when the user says so, on a clean working tree that contains `ceaac5e` and the commit of this file; it sets the tag `gr-start`. Commits are per task or smaller; the self-test of a new or changed checker is committed before the checker, in a commit of its own, failing. Ask the user before every push and run `G-REPO-NOREPLY` before it (`~/.claude/CLAUDE.md`, "Git / GitHub"). The tasks that need a CI run (P2-3, P2-6) say so and wait for the user's answer.
  - Reason: `CLAUDE.md` says work happens on `main`; many goals of this plan can only be decided in CI, so pushes are part of the work, and each is the user's decision.
- Alternative: one permission for all pushes of this plan, asked once at P2-3. Fewer questions, but the estimates split had this only after the user offered it.

### D218. Where the plan's own goals run [decided]

- **Decision:** As recommended: the `G-GR-*` goals are listed in `scripts/plan-goals.txt`, run by hand in each task and phase gate, and removed at the end. (2026-12-05, confirmed by the user)
- **Recommendation**: the `G-GR-*` goals are listed in a new file `scripts/plan-goals.txt` (`GOAL PLAN-FILE` per line). The placement check (S1509) accepts a goal there as placed, and the check of plan reliance (S1538) exempts it. They run by hand: each task runs the goals of its completion condition, and each phase gate runs all of them (`scripts/goals.sh $(awk '{print $1}' scripts/plan-goals.txt)`). `G-GR-CI` reads the CI runs of a pushed commit. When the plan ends (P2-7) every `G-GR-*` goal is removed and `scripts/plan-goals.txt` keeps only its header.
  - Reason: plan goals compare with the plan's text and its start tag, and most fail until the plan is done, so no automatic gate can run them; listing them makes "every goal is placed" hold during the plan as well, and makes the exemption visible.
- Alternative: run the plan goals in a CI job that may fail. Every push would show a red run until the end, and the tag `gr-start` would have to be pushed.
- Alternative: keep plan goals out of `scripts/goals.sh` (a separate file). The placement check would not need the third list, but every earlier plan used `scripts/goals.sh`, and `CLAUDE.md` says so.

### D219. The shape of the CI [decided]

- **Decision:** As recommended: one workflow `ci.yml` with a weekly schedule; the push class and the schedule class of jobs as listed in the recommendation. (2026-12-05, confirmed by the user)
- **Recommendation**: one workflow `ci.yml` with the triggers push to `main`, `v*` tags, a hand start and a weekly schedule (Monday 03:17 UTC). Push class: `linux` (as today, without the lint step, with a Linux digest as an artifact), `checks` (the moved goals, building `core-gcc-release` and `core-clang-release`), `wasm`, `determinism` (the goal of today's `gate` job), `gate` (the `@gate` self-tests) and `tools` (runs in every run after every other job, with `if: ${{ !cancelled() }}`, and compares the tool versions of every job that ran, the schedule class included). Schedule class: `fuzz` (600 s per target), `ios`, `android` and `platforms` (compares the platform digests). If the first push run shows `checks` slower than `linux`, split it into `checks-a` (API, CORE, STD, properties) and `checks-b` (REND, VOCAB, self-tests, history), and record it in §9.
  - Reason: one workflow keeps one list of jobs and one artifact space, so a collecting job can read the artifacts of the same run, and a scheduled run is a whole run of every job. Splitting `gate` keeps every push job at or under the time of `linux` (§3, F7).
- Alternative: a separate `weekly.yml` that runs only the schedule class. Cleaner triggers, but the collecting job could not read the Linux digest of the same run without building it again, and the jobs and their steps would be written twice.

### D220. The gate lists and `ci/jobs.txt` [decided]

- **Decision:** As recommended: three gate lists (`scripts/lint.txt`, `ci/goals.txt`, `scripts/plan-goals.txt`) and `ci/jobs.txt` as `JOB WORKFLOW CLASS`. (2026-12-05, confirmed by the user)
- **Recommendation**: three gate lists: `scripts/lint.txt` (one goal per line, as today), `ci/goals.txt` (`JOB GOAL`, as today) and `scripts/plan-goals.txt` (D218). `ci/jobs.txt` gets three fields per line, `JOB WORKFLOW CLASS`, with `CLASS` one of `push`, `schedule` and `tag`, and lists every job of `ci.yml` and `agents.yml` and the job `publish` of `release.yml`. Every reader of `ci/jobs.txt` reads the first field (`scripts/goals.sh`, `scripts/check-selftests.sh`, `G-DOCS-STRUCTURE`). The placement checks live in `scripts/check-gates.py` and run in `G-REPO-SETUP`.
  - Reason: the class column is what lets a command check that a job runs where the list says; one file of jobs keeps one place for that fact.
- Alternative: derive the classes from the workflow files only. No new column, but then nothing states the intent, and a changed `if:` would silently move a job.

### D221. Zero counts [decided]

- **Decision:** As recommended: first counts of `[1-9][0-9]*`, the helper `want_grep0`, `scripts/zero-count-exceptions.txt` with reasons, and a static check in the lint. (2026-12-05, confirmed by the user)
- **Recommendation**: (1) the first count of a `want_re` pattern is `[1-9][0-9]*`; a goal whose count may truly be 0 is a line of `scripts/zero-count-exceptions.txt` with its label and reason; (2) every check that passes on zero matches of `git grep` uses a new helper `want_grep0 LABEL GREP-ARGS -- PATHSPEC...`, which fails when the pathspec matches no tracked file and when `git grep` exits 2; (3) a count compared with another count is also at least 1. `scripts/check-gates.py nonempty` checks (1) and that no `git grep ... | wc -l` is compared with 0 outside `want_grep0`; it runs in a new lint goal `G-REPO-GATES-NONEMPTY`.
  - Reason: one helper and one static check fix the twenty goals of review g30 and keep new goals from repeating them.
- Alternative: fix each goal by hand without a static check. Smaller now; the next goal written with `| wc -l` is a zero pass again.

### D222. Tool declarations [decided]

- **Decision:** As recommended: `need` and `need_py` declarations, a static check of them, and `scripts/check-red-first.sh` stopping on a failed build. (2026-12-05, confirmed by the user)
- **Recommendation**: `scripts/goals.sh` gets `need CMD...` and `need_py MODULE...`; each goal starts with the declarations of what it uses; a missing tool gives one `FAIL  need: <name> missing` line and the goal's other checks do not run. `scripts/check-gates.py need` reads each goal's body and the scripts it calls (one level; for `G-REPO-SELFTESTS`, also each command of `scripts/selftests.txt` and the scripts it calls), and wants a declaration for each tool of a fixed list (`node`, `npx`, `cmake`, `ctest`, `gh`, `gcc`, `clang`, `swiftc`, `javac`, `java`, `emcc`, `emcmake`, `nm`, `objdump`, `unzip`, `google-chrome`, `adb`, `xcodebuild`, `xcrun`; §3, F38) and each import of `yaml`, `jsonschema` or `openpyxl`; it runs in a new lint goal `G-REPO-GATES-NEED`. `scripts/check-red-first.sh` stops with status 2 when the build of a commit fails.
  - Reason: today a missing `node` shows as a mismatch of an example and a missing CMake as a red commit (§3, F17, F28); the declaration turns both into one clear failure.
- Alternative: check the tools once at the start of a CI job only. Shorter, but a local run still reads a missing tool as a mismatch.

### D223. What "relying on a plan" means [decided]

- **Decision:** As recommended: no standing goal, called script or run self-test holds `plans/` or a plan's tag, through any variable; a string searched in another file is a `text` exception. (2026-12-05, confirmed by the user)
- **Recommendation**: a standing goal, every script it calls, and every self-test that `G-REPO-SELFTESTS` runs, contain none of: the path `plans/`, a tag of a plan (`plan-start`, `refresh-start`, `es-start`, `rewrite-*`, `mixture-*`, any `*-start` or `*-end`), and no variable whose value holds one of them, whatever its name (today `R`, `RF`, `MIX` and `PLAN`; a later plan's `GR` too). A goal listed in `scripts/plan-goals.txt` is exempt. Exceptions are lines of `scripts/plan-deps-exceptions.txt` (`FILE<TAB>TEXT<TAB>REASON`); the reason `text` is for a string that a goal looks for in another file's text, not a path it reads. At `ceaac5e` that is `G-REPO-README-LICENSE` (the licence row of `README.md`) and `G-DOCS-STRUCTURE` (the plan names that `README.md` must not hold). The other hits are fixed: `scripts/check-estimates-layer.py` loses its default `--since es-start` (its base modes want `--since` and fail when `git diff` fails), and `scripts/test-check-record-origins.sh` writes its own lists file instead of reading `plans/ozen-record-checks.md` (§3, F35). P0-2 runs a first version of the check and records its hits. The check is `scripts/check-gates.py plans` in a new lint goal `G-REPO-NO-PLAN-DEPS`.
  - Reason: a finished plan's text is a record, and a tag that is not on GitHub (§3, F20) cannot be read in CI.
- Alternative: allow reading a plan's §9 as a fixed record. Fewer changes, but the record then works as a hidden test input.

### D224. The range of the checks that read history [decided]

- **Decision:** As recommended: `G-REPO-SEPARATION` reads the staged changes at commit time and the push range in `agents`; `G-REPO-RED-FIRST` reads the range since the last successful run. (2026-12-05, confirmed by the user)
- **Recommendation**: `G-REPO-SEPARATION` stays a lint goal and reads, in the pre-commit hook, the staged changes; in the `agents` job, the commits of the push (`OZEN_PUSH_RANGE`, set from the push event's `before` and `sha`); elsewhere, the commit `HEAD` alone. When the push range is unusable (a `before` of zeros for a new branch, or a commit that a forced push made unreachable), it checks the pushed head alone and says so. Its rule pairs move to `scripts/separation-rules.txt` (the goldens against the implementation, and the vocabulary's fixtures and sample against its checker). `G-REPO-RED-FIRST` runs in `checks` over the commits from the newest successful `ci.yml` run on `main` whose head is a proper ancestor of `HEAD`, to `HEAD`. Both fail when they looked at no commit or no staged file; neither fails when none of them adds an expectation.
  - Reason: `agents` runs on every push and is never cancelled, so its push range is complete; `ci.yml` runs are cancelled by the next push (§3, F8), so `RED-FIRST` must start from the last run that passed. The whole history is not read again (it rebuilds every commit).
- Alternative: keep the full history from a fixed SHA written in a file. No `gh` in CI, but the check grows with every commit and the full red-first run would take 30–100 minutes (review g30, estimate).

### D225. What the pre-commit hook checks [decided]

- **Decision:** As recommended: the pre-commit hook lints a copy of the index it is given. (2026-12-05, confirmed by the user)
- **Recommendation**: the hook copies the index file it is given (`GIT_INDEX_FILE`, which `git commit PATH` and `git commit -a` point at a temporary index, or else the repository's index) to a temporary file, writes the files of that copy into a temporary folder (`git checkout-index -a --prefix=`), runs the lint goals there with `GIT_DIR` of the repository, `GIT_WORK_TREE` of the folder and `GIT_INDEX_FILE` of the copy, and removes both. The repository's index is never written. A staged violation that the working tree fixes is then reported.
  - Reason: the commit is what the index holds; committing part of the changes is common (`~/.claude/CLAUDE.md` asks for the smallest logical commits).
- Alternative: refuse the commit when a lint-checked file has unstaged changes. Simpler, but it blocks every partial commit.

### D226. The rule of self-test coverage [decided]

- **Decision:** As recommended: every executable or `.sh`, `.py` or `.mjs` file of the listed folders has a self-test or a line with a reason in `scripts/selftest-exceptions.txt`. (2026-12-05, confirmed by the user)
- **Recommendation**: every tracked file under `scripts/`, `tools/`, `bindings/`, `renderers/tools/`, `tests/samples/`, `tests/props/` and `.githooks/` that is executable or ends in `.sh`, `.py` or `.mjs`, and is not itself a test (`test-*`, `test_*`, `*.test.mjs`, `__init__.py`), is a line of `scripts/selftests.txt` or of `scripts/selftest-exceptions.txt` (`coverage PATH REASON`, with a reason of `library`, `helper`, `build` or `test`). Every self-test file named in `scripts/selftests.txt` has a case named `empty-input` that gives the checker no input and wants it to fail, or is a line `empty-input PATH REASON` of the exceptions (`no-input` or `frozen`). `build-core.sh` and `build-wasm.sh` are exceptions (`build`); `concat-std.sh`, `golden-entries.sh` and `fuzz-core.sh` get self-tests. The static part runs in a new lint goal `G-REPO-SELFTEST-COVERAGE` (`scripts/check-selftests.sh --no-run`).
  - Reason: today the checker picks scripts by name (§3, F6), which misses five; and no self-test covered "no input", which is how the zero passes went unseen.
- Alternative: only the executable files (mode 755). Smaller list, but most Python checkers are not executable and would drop out.

### D227. A clean tree after CI [decided]

- **Decision:** As recommended: `out/` in `.gitignore`, the Android emulator log in `out/`, and `scripts/check-clean-tree.sh` as the last step of every job. (2026-12-05, confirmed by the user)
- **Recommendation**: `out/` joins `.gitignore` (CI writes there), and `android` writes its emulator log to `out/emulator.log` instead of the top of the tree (§3, F36); a new script `scripts/check-clean-tree.sh` fails when `git status --porcelain` prints a line, and is the last step of every job of `ci.yml` and `agents.yml`, run even when an earlier step failed. It takes the role of `G-VOCAB-READONLY`.
  - Reason: one general check covers every goal that might write into tracked files, instead of one goal for one tool.
- Alternative: a goal in `ci/goals.txt` of each job. The placement rule wants a goal in exactly one list, so it would need copies.

### D228. `G-DOCS-SITE` and the site [decided]

- **Decision:** As recommended: `G-DOCS-SITE` keeps the examples check only, and the `paths-ignore` of `ci.yml` keeps only `plans/**`. (2026-12-05, confirmed by the user)
- **Recommendation**: `G-DOCS-SITE` keeps only the check of the site's examples; the checks that ask GitHub for the reference folder and for the Pages run go (GitHub shows both); the `paths-ignore` of `ci.yml` keeps only `plans/**`, so a change of the site, of `docs/` (which `$DOCS` and the English check read) or of `pages.yml` (which `G-REPO-WORKFLOWS` reads) runs `checks`. Since no standing goal reads `plans/` (D223), ignoring it skips no check.
  - Reason: the check reads `site/`, so it must run when `site/` changes; the two network checks are not tests of this repository.
- Alternative: build `ozen` in `pages.yml` and check the examples there. Keeps `ci.yml`'s filters, but builds twice and puts a goal in a deploy workflow.

### D229. The renderer outputs goal [decided]

- **Decision:** As recommended: `G-REND-OUTPUTS` replaces `G-REND-PHRASES-RENDER`, `G-REND-HTML` and `G-REND-SELFCONTAINED` and writes its own JSON. (2026-12-05, confirmed by the user)
- **Recommendation**: a new goal `G-REND-OUTPUTS` replaces `G-REND-PHRASES-RENDER`, `G-REND-HTML` and `G-REND-SELFCONTAINED`: it writes its own JSON from the goldens and the samples into `build/rend-outputs/`, renders it in both languages, and checks the phrases, the HTML and that the HTML is self-contained, each with at least one file.
  - Reason: the hidden order between four goals goes away, and none reads files left by an older run (§3, F11).
- Alternative: keep the three goals and declare the order (`G-REND-HTML` runs `G-REND-PHRASES-RENDER` first). Keeps the IDs, but the dependency chain still reaches `G-API-SCHEMA` and `G-SAMPLE-CHECK`.

### D230. The count of the renderer tests [decided]

- **Decision:** As recommended: `G-REND-TESTS` wants `# tests` equal to the `test(` calls, and no failure, skip or todo. (2026-12-05, confirmed by the user)
- **Recommendation**: `G-REND-TESTS` wants node's `# tests` to equal the number of `test(` calls in `renderers/test/*.test.mjs` (83 today, at least 1), and `# fail 0`, `# skipped 0` and `# todo 0`.
  - Reason: the number comes from the tests themselves, not from the roadmap (§3, F12).
- Alternative: only `# tests` at least 1 and `# fail 0`. Simpler, but a test file that node stops loading would go unseen.

### D231. The frozen vocabulary [decided]

- **Decision:** As recommended: the nine folders are frozen by the manifest `scripts/vocab-frozen.txt`, checked by two goals. (2026-12-05, confirmed by the user)
- **Recommendation**: the frozen set is `spec/vocab/`, `spec/schema/`, `spec/fixtures/`, `spec/samples/`, `spec/notes/`, `tools/vocabcheck/`, `tools/fct/`, `tools/std-from-vocab/` and `data/mext-fct-2023/`. `scripts/vocab-frozen.txt` holds the output of `git ls-files -s` for that set and a first line `ran N skipped K` (the tests that `unittest` runs under `tools/`, and those it skips because the workbook is absent, §3, F39). `G-VOCAB-FROZEN` (lint) compares the two; `G-VOCAB-CHECK` (`checks`) runs every checker of the table (`schema`, `check`, `lists`, `sample`, `sources`, the prior-work check) and the unit tests, and wants `Ran N` with `N` at least 1 and `OK (skipped=K)`. `G-VOCAB-CHECK` keeps its ID; the other `G-VOCAB-*` goals go. A deliberate change of a frozen file updates the manifest in the same commit. `spec/coverage/` and `spec/sources/` are not frozen: `std` and the estimates still read them.
  - Reason: the table is not the language (estimates split, §1), but its checkers still read `spec/sources/search-log.yaml`, which the standard library changes; a hash keeps the table fixed, and one run of its checkers keeps them honest.
- Alternative: freeze only `spec/vocab/` and `tools/vocabcheck/`. Smaller manifest, but the fixtures and the sample could change without notice.

### D232. The English check and `docs/concept.md` [decided]

- **Decision:** As recommended: `scripts/check-english.sh` reads every tracked file outside `scripts/japanese-allowed.txt`, and `docs/concept.md` is translated. (2026-12-05, confirmed by the user)
- **Recommendation**: a new script `scripts/check-english.sh` reads every tracked file not matched by `scripts/japanese-allowed.txt` (`PATHSPEC<TAB>REASON`, reasons `ja-phrases`, `site`, `mext`, `japanese-plan`, `source-quote`, `test-data`, `checker-literal`, `plan-record`, `ja-example`). No line names a file of `$DOCS`, `reference/` or a README. `docs/concept.md` is allowed only as `ja-example` (it shows Japanese phrase files and a Japanese schedule), after its prose and its code comments are translated in this plan (about 130 lines, §3, F27). Japanese has one definition, in the script: a character of Han, Hiragana or Katakana, of the CJK symbols and punctuation (U+3000–U+303F) or of the halfwidth and fullwidth forms (U+FF00–U+FFEF). Binary files are skipped (`git grep -I`). Each pathspec is evaluated with `git ls-files`, so a glob matches what it matches in git. `scripts/check-english.sh --prose FILE` prints the Japanese lines of a Markdown file outside its fenced blocks (a fence is three backticks or tildes after any indentation) and the Japanese comment lines inside them; the goals use it rather than a pattern of their own.
  - Reason: Q18; the documents under `docs/` are English by `CLAUDE.md`, and a file-level list cannot tell a comment from an example, so the comments are fixed now and the file keeps one reason.
- Alternative: allow `docs/concept.md` as `pending-translation` and translate it in a later piece of work. Smaller now, but the list then holds a known breach of `CLAUDE.md`.

### D233. The exceptions of `G-CORE-ESTIMATES-SEPARATE` [decided]

- **Decision:** As recommended: the 17 matching lines are exceptions, each assigned to plan B or C with its reason. (2026-12-05, confirmed by the user)
- **Recommendation**: the goal greps the words `heating`, `hardness`, `Hardness` and `nominalCutSize` in every tracked file of `core/src` and `cli/src` except `estimate.c` and `estimate.h`. Each match is a line of `scripts/estimates-separate-exceptions.txt` (`FILE<TAB>TEXT<TAB>PLAN<TAB>REASON`, `TEXT` the whole line without surrounding blanks, `PLAN` `B` or `C`). At `gr-start` that is 17 lines in five files, not one (§3, F25): `resolve.c` (plan C: the bare name `heating` passes), `parse.c` (plan C: the message of the removed `heating()`), `defcheck.c` and `fields.def` (plan B: the fields of the estimates move to their own table), `lang_items.def` (plan B: the descriptions of language items that only the estimates read). An exception that matches no line, or two, fails, and so does a malformed line; the goal checks its list itself, so the rule outlives this plan.
  - Reason: the user asked for one exception line for `resolve.c`; the other 16 matches are real, and each names the plan that removes it, so the list shrinks to 0.
- Alternative: grep only `.c` and `.h` files and only `resolve.c` as the exception. One line, as asked, but `parse.c` and `defcheck.c` still match (6 lines), and the tables that hold the fields would be outside the check.

### D234. The platform digests in CI [decided]

- **Decision:** As recommended: the schedule-class job `platforms` compares the iOS and Android digests with the Linux digest of the same run. (2026-12-05, confirmed by the user)
- **Recommendation**: `linux` uploads `digest-linux` (`scripts/digest.sh` over `tests/golden` and `samples`). A schedule-class job `platforms` downloads `digest-linux`, `digest-ios`, `digest-android`, `xcframework`, `swift-macos` and `android-libs` of the same run and runs `G-PLAT-IOS` and `G-PLAT-ANDROID`, which read the folder in `OZEN_ARTIFACTS` and fail without it.
  - Reason: today nothing in CI compares them (§3, F23); a comparison inside the run needs no `gh` and no local build.
- Alternative: compare inside the `ios` and `android` jobs, building the Linux digest there. No collecting job, but iOS runs on macOS, where the Linux digest is not the Linux one.

### D235. Fuzzing [decided]

- **Decision:** As recommended: 600 s per target weekly, failing when the executions are not more than the seeds plus one. (2026-12-05, confirmed by the user)
- **Recommendation**: `scripts/fuzz-core.sh` prints the number of seeds per target and fails when the executions are not more than the seeds plus one; `G-CORE-FUZZ` runs 600 s per target in the `fuzz` job (schedule class, timeout 90 min), and wants at least 600 s, more executions than seeds plus one, and no crash, leak or timeout. `fuzz-core.sh` gets a mode `--judge DIR` that reads the logs of a folder, so its self-test needs no clang.
  - Reason: with 60 s, four of five targets only replayed their 1342 seeds (§3, F16).
- Alternative: fewer seeds (only the inputs of one golden folder) and keep 60 s on push. Cheaper, but Q16 decided the weekly 600 s.

### D236. A stalled schedule [decided]

- **Decision:** As recommended: `scripts/check-schedule-age.sh` warns after 14 days without failing, and the concurrency group of `ci.yml` includes the event name. (2026-12-05, confirmed by the user)
- **Recommendation**: a new script `scripts/check-schedule-age.sh` in the `agents` job prints a GitHub warning (`::warning::`) and exits 0 when the newest successful scheduled run of `ci.yml` is older than 14 days, when there is none, or when `gh` fails. The concurrency group of `ci.yml` includes the event name, so a push does not cancel the scheduled run.
  - Reason: Q16 asks for a warning; GitHub stops a schedule after 60 days without activity, and today's group would let any push cancel it (§3, F8).
- Alternative: fail the `agents` job. Louder, but a push of a document would fail for a reason it did not cause.

### D237. The lint time budget [decided]

- **Decision:** As recommended: the median of three lint runs at `gr-start` plus 1.0 s, rounded up to 0.5 s. (2026-12-05, confirmed by the user)
- **Recommendation**: the budget of the pre-commit hook on this machine is the median of three runs of `scripts/goals.sh --lint` at `gr-start` (recorded at P0-2) plus 1.0 s, rounded up to the next 0.5 s; from today's runs of 5.1–5.7 s that is about 6.5 s. P0-3 writes it into `LINT_BUDGET_MS`, and `G-GR-LINT-TIME` checks it during the plan; after the plan, a standing goal `G-REPO-LINT-BUDGET` in the `agents` job wants `scripts/goals.sh --lint` to finish within 60 s on the runner (today's lint step: 0.3 min).
  - Reason: Q19; the local budget is what keeps the hook from being skipped, and the runner budget keeps it from growing unseen after the plan.
- Alternative: a fixed 6.0 s. Simpler, but today's slowest run (5.7 s) plus the expected +0.5 s already reaches it, so the goal would pass or fail by chance.

### D238. Where `G-REPO-RELEASE-PUBLISHED` runs [decided]

- **Decision:** As recommended: in the job `publish` of `release.yml`, class `tag`. (2026-12-05, confirmed by the user)
- **Recommendation**: in the job `publish` of `release.yml`, after the release is created (`scripts/goals.sh --job publish`), with the class `tag`.
  - Reason: it checks a release, so it can pass only right after one; on a push it would fail until `v0.3.0` exists.
- Alternative: in the schedule class. It would fail every week until the user publishes `v0.3.0`.

### D239. `scripts/check-plan-tests.sh` [decided]

- **Decision:** As recommended: `scripts/check-plan-tests.sh`, its self-test and `scripts/retired-tests.txt` are removed at P2-7; `scripts/plan-labels.tsv` stays. (2026-12-05, confirmed by the user)
- **Recommendation**: remove it and its self-test at the end of this plan (P2-7), as review g30 says, with `scripts/retired-tests.txt`, which only it and `scripts/check-lists-copy.py` read; until then `G-GR-PLAN-TESTS` uses it. `scripts/plan-labels.tsv` stays: the method that writes plans reads it for the English labels. `scripts/check-record-origins.py --lists` stays, as a mode that reads the file it is given. A later plan that wants it restores it from the commit before the removal, as the estimates split restored `check-golden-accounted.py`.
  - Reason: after §4 no standing goal reads it; keeping it would keep a script whose only inputs are plans.
- Alternative: keep it as plan tooling, with its self-test in `checks`. Every plan of this repository used it, so a later plan would not need to restore it.

### D240. The agent files without node [decided]

- **Decision:** As recommended: changes of `.rulesync/rules/overview.md` are copied by hand into the generated files, and `G-REPO-RULESYNC` decides in CI. (2026-12-05, confirmed by the user)
- **Recommendation**: this machine has no `node` or `npx`, so `scripts/rulesync.sh generate` cannot run here (§3, F29). A change of `.rulesync/rules/overview.md` is copied by hand into the four generated files (`CLAUDE.md`, `AGENTS.md`, `.cursor/rules/overview.mdc`, `.github/copilot-instructions.md`), as at `52f893b`, and `G-REPO-RULESYNC` in the `agents` job decides after the push.
  - Reason: the generated files are what the agents read; the CI check is the authority.
- Alternative: install node locally for this plan. The user's machine setup is the user's to change.

### D241. Which goals outlive the plan [decided]

- **Decision:** As recommended: the standing goals of §4.2 and the seven new ones stay; every `G-GR-*` goal and its variables go at P2-7. (2026-12-05, confirmed by the user)
- **Recommendation**: every standing goal of §4.2 with a destination stays; the new standing goals `G-REND-OUTPUTS`, `G-VOCAB-FROZEN`, `G-REPO-GATES-NONEMPTY`, `G-REPO-GATES-NEED`, `G-REPO-NO-PLAN-DEPS`, `G-REPO-SELFTEST-COVERAGE` and `G-REPO-LINT-BUDGET` stay. Every `G-GR-*` goal is removed at P2-7, with the variables `GR`, `PLAN_GR` and `LINT_BUDGET_MS`.
  - Reason: the lasting rules of this plan are the standing goals it makes; the `G-GR-*` goals compare with `gr-start` or with this file.
- Alternative: keep `G-GR-PLACED` as a standing goal. It reads this plan's table, which D223 forbids.

### D242. The version [decided]

- **Decision:** As recommended: `VERSION` stays `0.3.0`. (2026-12-05, confirmed by the user)
- **Recommendation**: `VERSION` stays `0.3.0`; this plan changes no output.
- Alternative: none sensible; a version marks a change of the language or its outputs.

### D243. Mutation checks of the rows that only CI decides [decided]

- **Decision:** As recommended: static substitutes for the rows that only CI decides, checked without a push; the two rows without one are recorded as not run. (2026-12-05, confirmed by the user)
- **Recommendation**: a row of §5.3 whose test only a CI run decides gets a static substitute where one exists: `scripts/check-gates.py workflows` (S1513–S1515, S1566, S1574, S1608, S1609) and the greps of `G-GR-WORKFLOWS` (S1556–S1561, S1568, S1573). Their breaks are made in a local commit and checked without a push. The two rows with no static substitute (S1570, `G-REPO-WORKFLOWS` with pyyaml; S1597, the document examples with node) record `- Mutation check: <row> — not run (CI only): <reason>`, which `G-GR-PLAN-TESTS` counts. No push is made to break something.
  - Reason: each break of a CI-only row would otherwise need a push and its question (D217), and a broken commit on `main`.
- Alternative: one commit on a temporary branch holding every CI-only break, pushed once after the user's answer and started by hand, with the failing jobs it should give listed before the run; the branch is deleted after. One push, but `CLAUDE.md` says work happens on `main`.

### D244. Reading the results of jobs outside `ci.yml` [decided]

- **Decision:** As recommended: `ci_job_run` takes a job's workflow from `ci/jobs.txt`. (2026-12-05, confirmed by the user)
- **Recommendation**: `ci_job_run` takes the workflow of a job from `ci/jobs.txt`. For a job of `agents.yml` the run is the successful push run whose head is `HEAD` (the workflow has no path filter); for `publish`, the newest successful run of `release.yml`. A goal of `ci/goals.txt` read without `--local` from such a job then passes when its run passed.
  - Reason: today `ci_job_run` asks only for runs of `ci.yml` (§3, F37), so `G-REPO-RULESYNC`, `G-REPO-LINT-BUDGET` and `G-REPO-RELEASE-PUBLISHED` would always read "no successful run".
- Alternative: mark the jobs of other workflows as local in `ci/jobs.txt` and run their goals on this machine. Simpler, but `G-REPO-RULESYNC` needs node, which this machine lacks.

### D245. When the zero-count and tool checks join the lint [decided]

- **Decision:** As recommended: the zero-count and tool checks join the lint at the end of P1-6; `G-GR-INTERIM` decides the state before. (2026-12-05, confirmed by the user)
- **Recommendation**: P1-2 writes `G-REPO-GATES-NONEMPTY` and `G-REPO-GATES-NEED` and fixes the goals that stay; the goals that P1-4 and P1-6 remove or merge are not fixed. P1-2 is done when every finding of the two checks names such a goal (a `merge` or `removed` row of §4.2; `G-GR-INTERIM`). The two goals join `scripts/lint.txt` at the end of P1-6, when those goals are gone.
  - Reason: fixing goals that go a task later is wasted work, and the order of the tasks makes the interim state commandable without an exception list.
- Alternative: temporary lines in `scripts/zero-count-exceptions.txt` with a column `until P1-6`, the two goals in the lint from P1-2, and a check at P2-6 that no such line is left. The goals guard earlier, at the price of a list that must be emptied.

### D246. Proof that the schedule fires [decided]

- **Decision:** The alternative: the plan ends without the first scheduled run, which §8 hands to the user; `G-GR-SCHEDULE` is removed. (2026-12-06, changed by the user at P2-6; decided as recommended on 2026-12-05)
- **Recommendation**: `G-GR-SCHEDULE` wants a successful scheduled run of `ci.yml` whose head contains the commit that added the `schedule:` trigger; P2-6 waits for it (the first Monday 03:17 UTC after the push of P2-3, at most a week).
  - Reason: a hand start runs the same jobs, but only a scheduled run shows that the trigger fires and that the concurrency group lets it finish (S1557).
- Alternative: hand the first scheduled run to the user in §8 and end the plan without it. Faster, but the warning of D236 would then be the first sign of a trigger that never fires.

---

## 3. Facts checked (2026-12-05, `ceaac5e`)

### 3.1 Where the goals run

- **F1** `scripts/goals.sh --list` prints 94 goals. `scripts/lint.txt` names 25 and `ci/goals.txt` 13 (`linux` 10, `wasm` 2, `gate` 1); 56 are in neither list (recounted with the command of §1; review g01).
- **F2** `ci.yml` starts on a push to `main`, on the tags `*-end` and `v*`, and by hand (`.github/workflows/ci.yml:6-16`); a push that changes only `site/**`, `plans/**`, `docs/**` or `pages.yml` starts nothing (`:11-15`). The jobs `fuzz`, `wasm`, `ios`, `android` and `gate` run only on a hand start or a tag (`:75`, `:112`, `:173`, `:302`, `:428`). The lint goals run in CI only in the `linux` job (`:57-58`). `agents.yml` has no path filter and runs `G-REPO-NOREPLY` and `scripts/rulesync.sh generate --check` (`agents.yml:23-26`). The pre-push hook runs only `G-REPO-NOREPLY` (`.githooks/pre-push:5`).
- **F3** Outside CI and without `--local`, a goal of `ci/goals.txt` is not run but read from the artifact `goals-<job>` of the newest successful run that covers `HEAD`, through `gh` (`scripts/goals.sh:773-821`, `:936-944`); `ci/jobs.txt` holds only job names (6 lines), and the readers are `goals.sh:922`, `goals.sh:196-197` (`G-DOCS-STRUCTURE`) and `scripts/check-selftests.sh:40-44`.
- **F4** `G-REPO-SETUP` (`goals.sh:138-149`) checks that the names of the two lists are known goals and that no lint goal is in `ci/goals.txt`; nothing checks that a goal is in some list.
- **F5** Of the 36 goals that the §9 records of earlier plans name as successors of lasting rules, 20 run nowhere (review g22), among them `G-API-ESTIMATES-LAYER` and `G-EST-ORACLE` (`plans/ozen-estimates-split.md`, §9, "Retired goals").
- **F6** `scripts/selftests.txt` has 60 lines; 5 are marked `@gate` and 3 `@wasm`, which their CI jobs run (`ci.yml:157-159`, `:467-469`); the other 52 run only in `G-REPO-SELFTESTS`, which runs nowhere. `scripts/check-selftests.sh:46-53` picks the scripts to cover by name (`check-*`, `run-*`, `*check*.py`, ...), so `build-core.sh`, `build-wasm.sh`, `concat-std.sh`, `fuzz-core.sh` and `golden-entries.sh` have no self-test and none is reported (review g15). On this machine 14 of the 60 self-tests fail for want of node, pyyaml, jsonschema or openpyxl (review g19).
- **F7** Times. `scripts/goals.sh --lint` took 5428, 5102 and 5213 ms in three runs here (median 5.2 s; review g03: 5.7 s). Per goal (review g04): `G-REPO-SPDX` 2.6 s, `G-REPO-SEPARATION` 1.9 s, `G-REPO-NO-THIRD-PARTY` 0.4 s, `G-CORE-DIAG-REGISTRY` 0.3 s, the rest 0.1 s or less. CI (run `47473096900`, hand start at `ceaac5e`; review g05, g06): `linux` 10.7 min (lint 0.3, goals 9.6), `wasm` 5.2, `android` 4.4, `ios` 17.1, `fuzz` 12.0, `gate` 14.1 (goals 8.0, self-tests 5.3), `agents` 0.3.
- **F8** `gh run list --workflow ci.yml -L 100` lists 96 runs: pushes 62 succeeded, 21 were cancelled by a later push and 5 failed; hand starts 8 (6 succeeded, 2 failed) (recounted on 2026-12-05; review g07 counted 60, 21, 5 and 6). No workflow has a `schedule:` trigger. The concurrency group is `ci-${{ github.ref }}` with `cancel-in-progress: true` (`ci.yml:18-20`), so a run on `main` is cancelled by any later run on `main`.

### 3.2 Checks that cannot fail

- **F9** `G-VOCAB-READONLY` (`goals.sh:476-492`) runs the vocabulary checkers with their output and status thrown away and compares the tree before and after. Run here, where `vocabcheck.py check` stops at `ModuleNotFoundError: No module named 'jsonschema'`: it passes.
- **F10** `G-CORE-PURE` (`goals.sh:599-602`) passes here, where neither `build/core-gcc-release/libozen.a` nor `build/core-clang-release/libozen.a` exists (`pure: 0 disallowed symbols, 0 disallowed includes`; review g18).
- **F11** `G-REND-HTML` (`goals.sh:885-888`) accepts `[0-9]+ files` and reads `build/results/html`; only `render-all.mjs` in `G-REND-PHRASES-RENDER` (`:890-893`) writes it, from `build/results/json`, which `G-API-SCHEMA` (`:741`) and `G-SAMPLE-CHECK` (`:858`) write. `G-REND-SELFCONTAINED` (`:870-872`) reads the same folder. Run here, `G-REND-HTML` passes on 76 files left by an older run, though node is missing and nothing could have written them now.
- **F12** `G-REND-TESTS` (`goals.sh:861-868`) takes its floor from `scripts/check-plan-tests.sh` over `plans/ozen-roadmap.md` (`rtest`, 26) and uses `${rtest:-0}` when that fails. `renderers/test/` has 83 `test(` calls in 47 files.
- **F13** Zero inputs (review g13): `check-test-names.py` on an empty folder passes (`0 declarations`), `check-severity-table.py` on `/dev/null` gives `0 examples` and passes the goal's pattern, `run-golden.sh` on an empty folder gives `golden: 0 passed, 0 failed, 0 timed out`, which `G-CORE-GOLDEN` (`goals.sh:586-592`) accepts when `golden-entries.sh` also counts 0. `git grep` over a pathspec that matches nothing, or with a broken pattern (exit 2), prints nothing, so `| wc -l` gives 0: seven checks compare that with 0 (`goals.sh:124`, `:275`, `:292`, `:614`, `:618`, `:876`, `:897`) and an eighth when a global address is set (`:534`). `G-DOCS-ENGLISH` greps with `-s`, which is silent on a missing file (`:238-239`).
- **F14** `G-CORE-OOM` (`goals.sh:623`) globs `tests/golden/*/*.ozen`: 1203 of the 1337 `.ozen` files under `tests/golden`; the 134 deeper ones are not run (review g13).
- **F15** Twenty goals have a first count of `[0-9]+` and pass with 0 (review g30 §2): `G-REPO-SPDX`, `G-DOCS-EMPTY-PARENS`, `G-REPO-TEST-NAMES`, `G-REPO-SELFTESTS`, `G-CORE-FLAGS`, `G-CORE-NOGLOBAL`, `G-CORE-OOM`, `G-CORE-GRAMMAR`, `G-TYPE-SEVERITY-TABLE`, `G-STD-LISTS`, `G-STD-STATIC`, `G-STD-PROVENANCE`, `G-STD-PHRASES`, `G-STD-SOURCES`, `G-VOCAB-SOURCES`, `G-VOCAB-PRIORWORK`, `G-VOCAB-LISTS`, `G-VOCAB-FCT`, `G-REND-HTML`, `G-CORE-DIAG-REGISTRY`.
- **F16** In the `fuzz` job of run `47473096900` (60 s per target), four of the five targets ran 1343 executions, the 1342 seeds that `scripts/fuzz-core.sh:19-21` copies plus the empty input, and stopped after 100–202 s without a single mutation; `fuzz-core.sh:33` fails only when the count is missing or an artifact exists (review g14). `G-CORE-FUZZ` (`goals.sh:662-667`, 600 s) runs nowhere.
- **F17** `scripts/check-red-first.sh:44-52` builds `core-gcc-release` once per commit; when the build fails, `run_one` (`:66-79`) returns non-zero, so the added expectation counts as red. Here, without CMake, `G-REPO-RED-FIRST` passed in 32.1 s with all 134 commits counted red (review g12).
- **F18** The pre-commit hook runs the lint goals on the working tree (`.githooks/pre-commit:5`), and the goals read the files of the working tree (for example `G-DOCS-ENGLISH`, `goals.sh:238`); a violation that is staged and fixed only in the working tree is therefore not reported. Read from the code, not run (review F25 calls it an inference).

### 3.3 Plans and tags

- **F19** `goals.sh:35` sets `R=plan-start..HEAD`, `:37` `PLAN=plans/ozen-roadmap.md`, `:38` `RF=refresh-start..HEAD` and `:41` `MIX=mixture-start..mixture-end`. They are read by `G-REPO-RED-FIRST` (`:418`, `R`), `G-VOCAB-EXPECT-INDEPENDENT` (`:506`, `R`), `G-REPO-SEPARATION` (`:308`, `RF` and `MIX`), `G-VOCAB-LISTS-COPY` (`:454`), `G-VOCAB-SAMPLE` (`:461`), `G-VOCAB-TESTS` (`:470`) and `G-REND-TESTS` (`:866`), the last four through `$PLAN`.
- **F20** The tags `plan-start`, `es-start`, `base` and `rc-end` exist here and not on `origin` (`git ls-remote --tags origin`, 2026-12-05), so a CI checkout cannot resolve `R`.
- **F21** `G-VOCAB-TESTS` fails: `Ran` is 122 in CI, and the roadmap gives `fx + py` = 17 (`plans/ozen-estimates-split.md`, §9, P2-4).
- **F22** `G-REPO-WORKFLOWS` wants the tag triggers `'*-end' 'v*'` (`goals.sh:159`) and the lint step in `ci.yml` (`:158`) and the `generate --check` step in `agents.yml` (`:157`); it reads `release.yml` with pyyaml through `scripts/check-release-tag.sh` (`:162`).

### 3.4 Platforms

- **F23** `ios` and `android` upload their digests (`ci.yml:272`, `:397`), and no step of CI compares them with the Linux digest; only `G-PLAT-IOS` and `G-PLAT-ANDROID` do (`goals.sh:823-839`), by downloading the artifacts with `gh`, and they run nowhere. `G-PLAT-CI` (`:841-846`) wants a run in which every job of `ci/jobs.txt` succeeded.
- **F24** `G-PLAT-WASM` compares the WebAssembly digest with a `core-gcc-release` built in the same job (`goals.sh:770`, `ci.yml:148-152`).

### 3.5 Other facts

- **F25** `G-CORE-ESTIMATES-SEPARATE` (`goals.sh:273-276`) greps only `core/src/sema.c`. Outside `estimate.c` and `estimate.h`, the four words match 17 lines in five files of `core/src` and none in `cli/src`: `defcheck.c:727`, `:751`, `:752`, `:798`; `fields.def:15-20`; `lang_items.def:10`, `:33`, `:36`, `:66`, `:67`, `:87`; `parse.c:701`, `:702`; `resolve.c:943` (the review cites `:942`; the line is `:943` at `ceaac5e`). The review also found that `boil(water, heating)` passes with no diagnostic (review r01): the name is a built-in of `resolve.c:943`.
- **F26** `.gitignore` lists `build/`, `__pycache__/`, `data/mext-fct-2023/source/` and `dist/`, not `out/`, where CI writes the goal results and the tool versions (`ci.yml:54`, `goals.sh:925-926`).
- **F27** Of the 103 tracked files with Japanese characters, the ones outside the exceptions of `CLAUDE.md` are in `renderers/` (42), `tests/` (16), `samples/` (11, the `phrases/ja.ftl` of each sample), `plans/` (8 English plans that quote Japanese labels), `scripts/` (6), `spec/` (5) and a few others (review g21); one of them, `site/og.png`, is binary. Among them is `docs/concept.md`, with 132 Japanese lines by the kana and kanji ranges (133 when CJK punctuation counts too): 43 in prose, 86 in unlabelled code blocks (87 lines with a Japanese comment after `//` or `#` in all), 3 in C blocks; some of its fences are indented (`docs/concept.md:91`, `:212`, `:309`). `G-DOCS-ENGLISH` reads only the 10 files of `$DOCS` (`goals.sh:42`) and `reference/*.md`.
- **F28** Here `G-DOCS-EXAMPLES` fails on three documents and `G-DOCS-SITE` on two examples (review g12, g16, and run again). Every mismatching example is an `ozen render` line (`README.md`, `renderers/README.md`, `reference/language.md` lines 30, 109 and 161, and the site's two `render` lines), and `ozen render` starts node (`cli/src/main.c:1160-1164`), which this machine lacks. So the failures are most likely the missing node, not a mismatch (inference; P2-3 confirms it in CI).
- **F29** This machine has no `cmake`, `node`, `npx`, pyyaml, jsonschema or openpyxl. `scripts/rulesync.sh generate` runs `npx` (`scripts/rulesync.sh:27`); the end of the estimates split changed the generated agent files in the same commit as `.rulesync/rules/overview.md` (`52f893b`).
- **F30** The vocabulary table changed last on 2026-12-04 (`spec/vocab/`, `0407399`); `tools/vocabcheck/` on 2026-10-26 (`c454eab`); `data/mext-fct-2023/` on 2026-11-03 (`980a244`). The MEXT workbook is not tracked (`.gitignore`), and `G-VOCAB-FCT` and `G-VOCAB-FCT-STABLE` read it (`goals.sh:45-49`, `:494-502`).
- **F31** `scripts/lint.txt:1-3` says the pre-commit hook and the `linux` CI job run the lint goals; `CONTRIBUTING.md:51-89` describes the three kinds of goals, today's jobs and the `*-end` trigger; `ci.yml:4-5` says the same in a comment. `G-DOCS-STRUCTURE` wants every line of `ci/jobs.txt` named in `CONTRIBUTING.md` (`goals.sh:196-197`).
- **F32** `scripts/check-plan-tests.sh:34-40` returns no unit test names when `ctest` is missing, so a plan's `cunit/` names then count as missing rather than as a missing tool; `scripts/check-plan-tests.sh` and `scripts/check-lists-copy.py` read `scripts/plan-labels.tsv`.
- **F33** `G-REPO-RELEASE-PUBLISHED` fails because `v0.3.0` is not published (`plans/ozen-estimates-split.md`, §9, P2-4).
- **F34** What a new plan can break, and where this plan handles it: the list of plans in `.rulesync/rules/overview.md` and its sentence "Every plan below has ended" (P0-3, P2-7, D240); `G-REPO-CLAUDEMD` (it greps two words of `CLAUDE.md`, unaffected); `G-DOCS-STRUCTURE` and `G-DOCS-LINKS` (`CONTRIBUTING.md` must name every job, P2-4); `G-REPO-SPDX` (every new script and workflow line needs an SPDX line; `scripts/check-spdx.sh:36-38` covers `scripts/*` and `.github/*` by extension, not `*.txt`); `G-REPO-TEST-NAMES` (reads `tests`, `core/tests/unit`, `bindings/inputs`; this plan adds none there); `G-REPO-SEPARATION` and `G-REPO-RED-FIRST` (their kinds of expectations are goldens, samples, CLI and renderer tests, properties and the vocabulary's fixtures; this plan adds none, and the self-tests of its checkers are committed before the checkers, D217); `scripts/red-first-exceptions.txt` (`SHA REASON`; unchanged); `scripts/selftests.txt` (`SCRIPT [@JOB] COMMAND`, P1-5); `ci/goals.txt` and `ci/jobs.txt` (P2-1); `G-REPO-SETUP` (P2-1); `G-REPO-WORKFLOWS` (P2-1, P2-2).
- **F35** Plan reliance beyond F19 (audit of the plan, checked in the repository): `G-REPO-README-LICENSE` (`goals.sh:106`) and `G-DOCS-STRUCTURE` (`:173-180`) name `plans/` in patterns they look for in `README.md`; `scripts/check-estimates-layer.py:332` defaults `--since` to `es-start`, and `changed_paths` (`:199-208`) returns an empty set when `git diff` fails; `scripts/test-check-record-origins.sh:76` reads `plans/ozen-record-checks.md`, and `G-REPO-SELFTESTS` runs it.
- **F36** `android` writes `emulator.log` at the top of the working tree (`ci.yml:365`, uploaded from there at `:404`), and `.gitignore` does not cover it.
- **F37** `ci_job_run` asks only for runs of `ci.yml`, and `ci_covering` is built from the `paths-ignore` of `ci.yml` (`goals.sh:773-806`, `:812-821`).
- **F38** Tools used beyond the first list of D222: `java` (`bindings/android/jvm-test.sh:25`), `google-chrome` (`renderers/tools/browser-test.sh:10`), and `adb`, `xcodebuild`, `xcrun` and `emcmake` in the platform jobs. `G-REPO-SELFTESTS` needs every tool of every self-test it runs (F6).
- **F39** `tools/fct/test_extract.py:91` skips a test when the workbook is absent, so with Q17 `unittest` always reports at least one skip.
- **F40** `G-DOCS-STRUCTURE` looks for each job with `grep -w` (`goals.sh:196-197`); `checks`, `tools`, `gate`, `agents`, `platforms` and `determinism` already occur as words in `CONTRIBUTING.md` (6, 3, 3, 4, 1 and 1 times).
- **F41** `ci/goals.txt` lists `G-CORE-BUILD` first in `linux`, and `scripts/goals.sh --job` runs the lines in file order (`goals.sh:921-928`), so the goals after it rely on its build.

---

## 4. Behaviour spec

Each checkable claim has one item ID. "Today" is the state at `ceaac5e`. A goal "fails" when `scripts/goals.sh GOAL` prints `goal GOAL: FAIL` and exits 1.

### 4.1 Placement of the goals (G1; D218, D220)

- **S1509** Every goal that `scripts/goals.sh --list` prints is named in exactly one of `scripts/lint.txt`, `ci/goals.txt` and `scripts/plan-goals.txt` (`G-REPO-SETUP`).
- **S1510** Each line of `scripts/plan-goals.txt` other than comments is `GOAL PLAN-FILE`, and `PLAN-FILE` is a tracked file under `plans/` (`G-REPO-SETUP`).
- **S1511** Every job that `ci/goals.txt` names is the first field of a line of `ci/jobs.txt` (`G-REPO-SETUP`).
- **S1512** Each line of `ci/jobs.txt` is `JOB WORKFLOW CLASS`, `WORKFLOW` a file in `.github/workflows/`, `CLASS` one of `push`, `schedule` and `tag`, and no `JOB` is repeated (`G-REPO-SETUP`).
- **S1513** Every job of `ci/jobs.txt` is a job of its workflow; each job that `ci/goals.txt` names has a step that runs `scripts/goals.sh --job JOB` and uploads the artifact `goals-JOB`; every reader of `ci/jobs.txt` reads its first field (`scripts/goals.sh --job`, `G-DOCS-STRUCTURE`, `scripts/check-selftests.sh`).
- **S1514** A job of class `push` is in a workflow that starts on a push to `main`, and has no `if:` or exactly `if: ${{ !cancelled() }}`; a job of class `schedule` has exactly `if: github.event_name == 'schedule' || github.event_name == 'workflow_dispatch' || startsWith(github.ref, 'refs/tags/v')`; a job of class `tag` is in a workflow whose only trigger is `push` of `v*` tags (`G-REPO-SETUP`).
- **S1515** Every job of `ci.yml` and `agents.yml` is a line of `ci/jobs.txt` (`G-REPO-SETUP`).
- **S1516** After the plan, every goal of the table of §4.2 is at its destination: `lint` in `scripts/lint.txt`; `ci JOB` a line `JOB GOAL` of `ci/goals.txt`; `removed` not printed by `--list`; `merged GOAL2` not printed, and `GOAL2` printed (`G-GR-PLACED`).
- **S1517** After the plan, `scripts/goals.sh --list` prints 86 goals, each a row of the table of §4.2 (`G-GR-PLACED`).
- **S1518** `scripts/check-lists-copy.py` and `scripts/test-check-lists-copy.sh` are deleted with `G-VOCAB-LISTS-COPY`.
- **S1519** `G-PLAT-CI` is removed; no goal wants a run in which every job of `ci/jobs.txt` succeeded, since the schedule-class jobs do not run on a push (`G-GR-PLACED`).
- **S1602** In each job of `ci/goals.txt` that lists `G-CORE-BUILD`, it is the first line of the job (`G-REPO-SETUP`); `G-CORE-PURE` is in `linux`.
- **S1603** `ci_job_run` reads the workflow of a job from `ci/jobs.txt`: a goal of `agents` is read from the successful push run of `agents.yml` whose head is `HEAD`, a goal of `publish` from the newest successful run of `release.yml` (D244).

### 4.2 Every goal and its destination

The 94 goals of `ceaac5e` and the 7 new standing goals. Class: `keep` (no change but placement), `fix` (it could pass wrongly, or relied on a plan), `move` (placement only), `merge` (joins another goal), `removed`, `new`. Destination as in S1516. Review g30 counted 21 keep, 23 fix, 42 move, 6 merge and 2 remove; Q17 turns eight of its vocabulary rows (two fixes, six moves) into merges, and D229 turns `G-REND-PHRASES-RENDER` (a fix) into a merge, which gives 21, 20, 36, 15 and 2. The audit of the plan moved `G-DOCS-STRUCTURE` (keep), `G-API-ESTIMATES-LAYER` and `G-EST-ORACLE` (move) to fix, which gives 20 keep, 23 fix, 34 move, 15 merge and 2 removed. Class `fix` means that the body of the goal changes beyond the `need` declarations and the count floor of S1520, which P1-2 gives every goal that stays. At the end: 30 lint goals (25 + 5 new), 56 CI goals.

| Goal | Class | Destination | Note |
| --- | --- | --- | --- |
| `G-REPO-NOREPLY` | keep | lint | also the pre-push hook and the agents job's own step |
| `G-REPO-SPDX` | keep | lint | both counts must be at least 1 (S1525) |
| `G-REPO-NO-THIRD-PARTY` | move | lint | also the pre-push hook (S1577) |
| `G-REPO-AGENT-SETTINGS` | keep | lint | tracked files only |
| `G-REPO-SETUP` | fix | lint | holds the placement checks (S1509–S1515) |
| `G-REPO-NO-OLD-FORMS` | fix | lint | `want_grep0` (S1521) |
| `G-REPO-TEST-NAMES` | fix | lint | fails on 0 declarations (S1527) |
| `G-REPO-SEPARATION` | fix | lint | staged changes or the push range (S1540–S1544) |
| `G-REPO-LICENSE-TEXT` | keep | lint | tracked files only |
| `G-REPO-README-LICENSE` | keep | lint | tracked files only; a `text` exception of S1539 |
| `G-REPO-NOTICE` | keep | lint | tracked files only |
| `G-REPO-CLAUDEMD` | keep | lint | tracked files only |
| `G-DOCS-STRUCTURE` | fix | lint | job names in backticks with their class (S1595); the first field of `ci/jobs.txt` (S1513); a `text` exception of S1539 |
| `G-DOCS-LINKS` | keep | lint | `G-DOCS-STRUCTURE` checks that the files exist |
| `G-DOCS-ENGLISH` | fix | lint | every tracked file (S1585–S1589) |
| `G-DOCS-EMPTY-PARENS` | fix | lint | as many sources as `$DOCS` (S1526) |
| `G-CORE-ARENA-ACCESS` | fix | lint | `want_grep0` (S1521) |
| `G-CORE-NOINT128` | fix | lint | `want_grep0` (S1521) |
| `G-CORE-DIAG-APPEND` | keep | lint | guards its count already |
| `G-CORE-DIAG-REGISTRY` | keep | lint | the count equals `diag-names.txt`, at least 1 (S1520) |
| `G-CORE-LANG-ITEMS` | keep | lint | guards its count already |
| `G-CORE-ESTIMATES-SEPARATE` | fix | lint | all of `core/src` and `cli/src` (S1590–S1594) |
| `G-SAMPLE-STD-ONLY` | fix | lint | `want_grep0` (S1521) |
| `G-TYPE-SEVERITY-TABLE` | fix | lint | fails on 0 examples (S1527) |
| `G-REND-VENDOR` | keep | lint | guards its count already |
| `G-CORE-BUILD` | keep | ci linux | the four configurations |
| `G-CORE-UNIT` | keep | ci linux | the count comes from `ctest -N` |
| `G-CORE-GOLDEN` | fix | ci linux | fails on 0 inputs (S1524) |
| `G-CORE-OOM` | fix | ci linux | every depth (S1529) |
| `G-CORE-FLAGS` | keep | ci linux | `need` and the count floor of S1520 |
| `G-CORE-NOGLOBAL` | keep | ci linux | `need` and the count floor of S1520 |
| `G-API-EXPORTS` | keep | ci linux | a fixed string |
| `G-CLI-TESTS` | keep | ci linux | guards its count already |
| `G-PLAT-LINUX` | keep | ci linux | shared library, Swift, JNI |
| `G-REPO-TOOLS` | keep | ci linux | equals the lines of `toolchain.txt` |
| `G-PLAT-WASM` | move | ci wasm | the job runs on every push (S1558) |
| `G-REND-BROWSER-SAFE` | move | ci wasm | the job runs on every push (S1558) |
| `G-CORE-DETERMINISM` | move | ci determinism | its own job on every push (S1558) |
| `G-API-ESTIMATES-LAYER` | fix | ci checks | without its self-test run (S1553); no default `--since` in its script (S1604) |
| `G-API-FORMATS` | move | ci checks | needs pyyaml |
| `G-API-HEADER` | move | ci checks | needs gcc and clang |
| `G-API-IR-INVARIANT` | move | ci checks | needs jsonschema |
| `G-API-SARIF` | move | ci checks | needs jsonschema |
| `G-API-SCHEMA` | move | ci checks | needs jsonschema |
| `G-BUNDLE-STABLE` | move | ci checks | needs a build |
| `G-CORE-C23-SUBSET` | move | ci checks | needs gcc and clang |
| `G-CORE-CURRENT-SYNTAX` | move | ci checks | needs a build |
| `G-CORE-FUZZ` | fix | ci fuzz | 600 s and mutations (S1564, S1565) |
| `G-CORE-GRAMMAR` | move | ci checks | needs a build |
| `G-CORE-LIMIT-PAIRS` | move | ci checks | needs a build |
| `G-CORE-NOFLOAT` | move | ci checks | needs gcc |
| `G-CORE-PROPS` | move | ci checks | runs `tests/props` |
| `G-CORE-PURE` | fix | ci linux | fails without the libraries (S1528) |
| `G-CORE-STD-EMBED` | move | ci checks | needs a build |
| `G-DOCS-EXAMPLES` | move | ci checks | needs node (S1597) |
| `G-DOCS-REFERENCE` | move | ci checks | needs a build |
| `G-DOCS-SITE` | fix | ci checks | the site examples only (S1571) |
| `G-EST-ORACLE` | fix | ci checks | without its self-test run (S1553) |
| `G-PLAT-ANDROID` | fix | ci platforms | compared inside the run (S1562) |
| `G-PLAT-CI` | removed | removed | the placement checks replace it (S1509) |
| `G-PLAT-IOS` | fix | ci platforms | compared inside the run (S1562) |
| `G-REND-HTML` | merge | merged G-REND-OUTPUTS | read output of another goal (S1530) |
| `G-REND-PHRASES-RENDER` | merge | merged G-REND-OUTPUTS | read output of other goals (S1530) |
| `G-REND-SELFCONTAINED` | merge | merged G-REND-OUTPUTS | read output of another goal (S1530) |
| `G-REND-TESTS` | fix | ci checks | counts the tests, not the roadmap (S1532) |
| `G-REPO-RED-FIRST` | fix | ci checks | range from the last successful run (S1545–S1547) |
| `G-REPO-RELEASE-PUBLISHED` | move | ci publish | after the release is created (S1572) |
| `G-REPO-RULESYNC` | merge | ci agents | replaces the agents job's `generate --check` step (S1568) |
| `G-REPO-SELFTESTS` | move | ci checks | the unmarked self-tests (S1552) |
| `G-REPO-TOOLS-CI` | move | ci tools | artifacts of the same run (S1563) |
| `G-REPO-VERSION` | move | ci checks | needs a build |
| `G-REPO-WORKFLOWS` | move | ci checks | needs pyyaml; checks the new shape (S1570) |
| `G-SAMPLE-CHECK` | move | ci checks | needs pyyaml |
| `G-SAMPLE-UNUSED` | move | ci checks | needs a build |
| `G-SCHED-CHECK` | move | ci checks | needs a build |
| `G-STD-CHECK` | move | ci checks | needs a build |
| `G-STD-LISTS` | move | ci checks | needs pyyaml |
| `G-STD-PHRASES` | move | ci checks | needs node |
| `G-STD-PREHEAT` | move | ci checks | needs a build |
| `G-STD-PROVENANCE` | move | ci checks | needs a build |
| `G-STD-SOURCES` | move | ci checks | needs pyyaml |
| `G-STD-STATIC` | move | ci checks | needs a build |
| `G-VOCAB-CHECK` | merge | ci checks | runs every checker of the frozen table (S1582) |
| `G-VOCAB-EXPECT-INDEPENDENT` | merge | merged G-VOCAB-FROZEN | the frozen files cannot change (S1580) |
| `G-VOCAB-FCT` | merge | merged G-VOCAB-FROZEN | `refuse.csv` is fixed data (S1583) |
| `G-VOCAB-FCT-STABLE` | merge | merged G-VOCAB-FROZEN | `refuse.csv` is fixed data (S1583) |
| `G-VOCAB-LISTS` | merge | merged G-VOCAB-CHECK | one checker run (S1582) |
| `G-VOCAB-LISTS-COPY` | removed | removed | compares the roadmap's text (S1518) |
| `G-VOCAB-PRIORWORK` | merge | merged G-VOCAB-CHECK | one checker run (S1582) |
| `G-VOCAB-READONLY` | merge | merged G-VOCAB-FROZEN | the clean-tree step and the manifest (S1566, S1580) |
| `G-VOCAB-SAMPLE` | merge | merged G-VOCAB-CHECK | one checker run, no roadmap (S1582) |
| `G-VOCAB-SCHEMA` | merge | merged G-VOCAB-CHECK | one checker run (S1582) |
| `G-VOCAB-SOURCES` | merge | merged G-VOCAB-CHECK | one checker run (S1582) |
| `G-VOCAB-TESTS` | merge | merged G-VOCAB-CHECK | `Ran` from the manifest (S1582) |
| `G-REND-OUTPUTS` | new | ci checks | makes its own inputs (S1530, S1531) |
| `G-VOCAB-FROZEN` | new | lint | the manifest of the frozen files (S1580, S1581) |
| `G-REPO-GATES-NONEMPTY` | new | lint | zero counts (S1520–S1523) |
| `G-REPO-GATES-NEED` | new | lint | tool declarations (S1535) |
| `G-REPO-NO-PLAN-DEPS` | new | lint | no plan text or plan tag (S1537–S1539) |
| `G-REPO-SELFTEST-COVERAGE` | new | lint | self-test coverage (S1548–S1550) |
| `G-REPO-LINT-BUDGET` | new | ci agents | the lint time on the runner (S1579) |

### 4.3 The checks that are not goals

The 28 rows of review g30 §1b (keep 7, fix 7, move 9, merge 2, remove 3).

| Check | Class | After this plan | S items |
| --- | --- | --- | --- |
| `.githooks/pre-commit` (the lint goals) | fix | runs them on a copy of the index | S1575, S1576 |
| `.githooks/pre-push` (`G-REPO-NOREPLY`) | fix | adds `G-REPO-NO-THIRD-PARTY` | S1577 |
| `agents.yml`: check commit addresses | keep | unchanged | S1568 |
| `agents.yml`: `rulesync.sh generate --check` | merge | replaced by `scripts/goals.sh --job agents` (`G-REPO-RULESYNC`) | S1568 |
| `ci.yml` `linux`: record the tool versions | keep | unchanged | S1560 |
| `ci.yml` `linux`: the lint goals | move | to `agents.yml` | S1560, S1568 |
| `ci.yml` `linux`: the goals of the job | keep | unchanged, plus `G-CORE-PURE` | S1560 |
| `ci.yml` `fuzz`: 60 s per target | fix | 600 s on the schedule, with mutations | S1564, S1565 |
| `ci.yml` `wasm` | move | push class | S1558 |
| `ci.yml` `ios` | fix | schedule class; digest compared in `platforms` | S1559, S1562 |
| `ci.yml` `android` | fix | schedule class; digest compared in `platforms`; emulator log under `out/` | S1559, S1562, S1607 |
| `ci.yml` `gate`: `G-CORE-DETERMINISM` | move | job `determinism`, push class | S1558 |
| `ci.yml` `gate`: the `@gate` self-tests | move | job `gate`, push class | S1552, S1558 |
| `ci.yml` trigger on `*-end` tags | removed | gone | S1555 |
| `pages.yml`: stamp | keep | unchanged | S1573 |
| `release.yml`: the tag matches `VERSION` | keep | unchanged | S1573 |
| `release.yml`: run the packed `ozen` | keep | unchanged | S1573 |
| `scripts/selftests.txt`: the 52 unmarked self-tests | move | `checks` (`G-REPO-SELFTESTS`) | S1552 |
| `scripts/selftests.txt`: the 5 `@gate` self-tests | move | job `gate`, push class | S1552, S1608 |
| `scripts/selftests.txt`: the 3 `@wasm` self-tests | move | job `wasm`, push class | S1552 |
| `scripts/check-selftests.sh`: which scripts need a self-test | fix | every runnable script | S1548–S1550 |
| the self-test runs inside `G-API-ESTIMATES-LAYER` and `G-EST-ORACLE` | merge | `scripts/selftests.txt` only | S1553 |
| `scripts/check-plan-tests.sh` and its self-test | removed | deleted at the end of this plan | S1601 |
| `scripts/check-lists-copy.py` and its self-test | removed | deleted | S1518 |
| `tests/props` (8 properties) | move | `checks` (`G-CORE-PROPS`) | S1516 |
| `renderers/test` (47 files) | move | `checks` (`G-REND-TESTS`) | S1532 |
| `tests/cli-selftest` | keep | input of `scripts/test-run-cli-tests.sh` | S1552 |
| `scripts/fuzz-core.sh` | fix | mutations and a self-test | S1551, S1565 |

### 4.4 Zero counts (G2; D221, D229, D230)

- **S1520** The first count in the pattern of every `want_re` of a standing goal is `[1-9][0-9]*`, unless the goal and the label are a line of `scripts/zero-count-exceptions.txt` with a reason (`G-REPO-GATES-NONEMPTY`). A count is a `[0-9]+` group not followed by `.`, so a version pattern such as `^[0-9]+\.` is not one. `scripts/check-gates.py nonempty` prints one line per finding, starting with the goal's ID.
- **S1521** `want_grep0` fails when any one of its pathspecs matches no tracked file.
- **S1522** `want_grep0` fails when `git grep` exits 2 (a broken pattern), and passes only when it exits 1.
- **S1523** No standing goal compares the output of `git grep ... | wc -l` with 0 outside `want_grep0` (`G-REPO-GATES-NONEMPTY`).
- **S1524** `G-CORE-GOLDEN` fails when `tests/golden` holds no input.
- **S1525** `G-REPO-SPDX` fails when both of its counts are 0.
- **S1526** `G-DOCS-EMPTY-PARENS` wants as many sources as `$DOCS` names files.
- **S1527** `G-REPO-TEST-NAMES` fails on 0 declarations, and `G-TYPE-SEVERITY-TABLE` on 0 examples.
- **S1528** `G-CORE-PURE` fails when either library is missing or `nm` lists no defined symbol in it.
- **S1529** `G-CORE-OOM` runs every `.ozen` file under `tests/golden`, at any depth, and wants the count of files in its output to equal their number (1337 at `ceaac5e`).
- **S1530** `G-REND-OUTPUTS` writes its own JSON from `tests/golden` and `samples` into `build/rend-outputs/` and renders it there; its result does not change when `build/results` is deleted before it runs.
- **S1531** `G-REND-OUTPUTS` fails when it rendered no HTML file, when the phrase check counted no sample, and when the self-contained check counted no file.
- **S1532** `G-REND-TESTS` wants node's `# tests` to equal the number of `test(` calls in `renderers/test/*.test.mjs`, at least 1, and `# fail 0`, `# skipped 0` and `# todo 0`; it reads no plan.

### 4.5 Missing tools (G2; D222)

- **S1533** `need CMD...` in a goal gives `FAIL  need: CMD missing` for each command that `command -v` does not find, and the goal's other checks are not run.
- **S1534** `need_py MODULE...` does the same for each module that `python3 -c 'import MODULE'` cannot import.
- **S1535** Every standing goal whose body, or a script it calls directly (for `G-REPO-SELFTESTS`, also each command of `scripts/selftests.txt` and the scripts it calls), uses a tool of the list of D222, or imports `yaml`, `jsonschema` or `openpyxl`, declares it with `need` or `need_py` (`G-REPO-GATES-NEED`).
- **S1536** `scripts/check-red-first.sh` exits 2 and prints `red-first: build failed at <short sha>` when the build of a commit fails; it never counts that commit red.

### 4.6 No reliance on plans (D223)

- **S1537** No standing goal, no script that a standing goal calls, and no self-test that `G-REPO-SELFTESTS` runs contains `plans/`, a tag of a plan (`plan-start`, `refresh-start`, `es-start`, `rewrite-`, `mixture-`, `-start` or `-end` in a revision argument), or a variable whose value holds one of them, whatever its name (`G-REPO-NO-PLAN-DEPS`).
- **S1538** A goal listed in `scripts/plan-goals.txt` is not read by that check.
- **S1539** Each line of `scripts/plan-deps-exceptions.txt` is `FILE<TAB>TEXT<TAB>REASON`, matches a line of `FILE`, and has the reason `text` (a string looked for in another file) or another reason in words (`G-REPO-NO-PLAN-DEPS`).
- **S1604** `scripts/check-estimates-layer.py` has no default for `--since`; `--ir-base` and `--until-base` want it, and fail when `git diff` fails.
- **S1605** `scripts/test-check-record-origins.sh` reads no file under `plans/`.

### 4.7 The checks that read history (D224)

- **S1540** `G-REPO-SEPARATION` reads its rule pairs from `scripts/separation-rules.txt` (`EXPECT-RE<TAB>IMPL-RE`): today's pair (`^tests/golden/.*\.out$` against `^(core/src|core/include|cli/src|stdlib|phrases|schemas|tools/schedcheck|renderers/lib)/`) and the pair of `G-VOCAB-EXPECT-INDEPENDENT` (`^spec/(fixtures|samples)/` against `^tools/vocabcheck/`).
- **S1541** When the index differs from `HEAD` (the pre-commit hook), it checks the staged files and fails when they match both sides of a pair.
- **S1542** When `OZEN_PUSH_RANGE` is set (the `agents` job), it checks each commit of that range as today's check does.
- **S1543** Otherwise it checks the commit `HEAD` alone.
- **S1544** It prints `separation: <n> commits, <e> with expectations, 0 mixed` (`staged: <n> files, ...` for the index) and fails when `n` is 0.
- **S1545** `G-REPO-RED-FIRST` checks the commits from the newest successful run of `ci.yml` on `main` whose head is a proper ancestor of `HEAD`, to `HEAD`.
- **S1546** It fails when there is no such run, and when the range holds no commit.
- **S1547** It prints `red-first: <n> commits, <e> with expectations, 0 not red`, passes with `e` = 0, and still skips the commits of `scripts/red-first-exceptions.txt`.
- **S1606** When `OZEN_PUSH_RANGE` starts with a commit of zeros, or with one that `HEAD` does not reach, `G-REPO-SEPARATION` checks the last commit of the range alone and prints `separation: push range unusable, checking <short sha>` before its count.

### 4.8 Self-tests (D226)

- **S1548** Every file that D226 names is a line of `scripts/selftests.txt` or a `coverage` line of `scripts/selftest-exceptions.txt` (`G-REPO-SELFTEST-COVERAGE`).
- **S1549** Every line of `scripts/selftest-exceptions.txt` names a tracked file and a reason of its kind's list (`G-REPO-SELFTEST-COVERAGE`).
- **S1550** Every self-test file named in `scripts/selftests.txt` contains a case named `empty-input`, or is an `empty-input` line of the exceptions (`G-REPO-SELFTEST-COVERAGE`).
- **S1551** `scripts/concat-std.sh`, `scripts/golden-entries.sh` and `scripts/fuzz-core.sh` have self-tests; `scripts/build-core.sh` and `scripts/build-wasm.sh` are `build` exceptions.
- **S1552** `G-REPO-SELFTESTS` runs in `checks`; the `@gate` self-tests run in `gate` and the `@wasm` ones in `wasm`, both push class.
- **S1553** `G-API-ESTIMATES-LAYER` and `G-EST-ORACLE` no longer run their self-tests; `scripts/selftests.txt` still lists them.

### 4.9 CI (Q15, Q16; D219, D227, D228, D234–D236, D238)

- **S1554** `ci.yml` starts on a push to `main`, on `v*` tags, by hand and on `schedule: cron: '17 3 * * 1'`.
- **S1555** `ci.yml` does not start on `*-end` tags.
- **S1556** The `paths-ignore` of `ci.yml` holds only `plans/**`.
- **S1557** The concurrency group of `ci.yml` is `ci-${{ github.ref }}-${{ github.event_name }}`.
- **S1558** The push-class jobs of `ci.yml` are `linux`, `checks` (or `checks-a` and `checks-b`), `wasm`, `determinism`, `gate` and `tools`.
- **S1559** The schedule-class jobs of `ci.yml` are `fuzz`, `ios`, `android` and `platforms`.
- **S1560** `linux` has no lint step, records the tool versions as today, runs its goals, and uploads `digest-linux`.
- **S1561** `checks` checks out with `fetch-depth: 0`, builds `core-gcc-release` and `core-clang-release`, installs the pinned node and Python packages, and runs `scripts/goals.sh --job checks`.
- **S1562** `platforms` needs `linux`, `ios` and `android`, downloads their artifacts into one folder and runs `G-PLAT-IOS` and `G-PLAT-ANDROID` with `OZEN_ARTIFACTS` set to it; each fails when `OZEN_ARTIFACTS` is unset or a file it reads is missing, and passes when the digest equals `digest-linux`.
- **S1563** `tools` needs every other job of `ci.yml`, runs with `if: ${{ !cancelled() }}`, downloads the `tools-*` artifacts of the run, and runs `G-REPO-TOOLS-CI`, which compares the versions of every job that ran, the schedule class included, and fails when a job that ran has no `tools-*` artifact.
- **S1564** `fuzz` runs `G-CORE-FUZZ` (600 s for each of the five targets) with `timeout-minutes: 90`.
- **S1565** `scripts/fuzz-core.sh` prints `fuzz-<t>: <x> execs in <s> s, <k> seeds, <c> crashes, <l> leaks, <o> timeouts` and fails when `x` is not more than `k + 1`.
- **S1566** The last step of every job of `ci.yml` and `agents.yml` runs `scripts/check-clean-tree.sh` with `if: ${{ always() }}`, once per job (`check-gates.py workflows`), and `.gitignore` lists `out/`.
- **S1567** `scripts/check-clean-tree.sh` prints `clean-tree: <n> changed` and fails when `git status --porcelain` prints a line.
- **S1568** `agents.yml` keeps its push trigger without a path filter and its step "Check commit addresses", checks out with `fetch-depth: 0`, and runs `scripts/goals.sh --lint` with `OZEN_PUSH_RANGE: ${{ github.event.before }}..${{ github.sha }}`, `scripts/goals.sh --job agents` and `scripts/check-schedule-age.sh`; it has no `generate --check` step.
- **S1569** `scripts/check-schedule-age.sh` prints a line starting `::warning::` and exits 0 when the newest successful scheduled run of `ci.yml` is older than 14 days, when there is none, and when `gh` fails; otherwise it prints `schedule: last success <n> days ago` and exits 0.
- **S1570** `G-REPO-WORKFLOWS` checks the shape of S1554–S1569 and S1572 instead of today's (`*-end`, the lint step in `ci.yml`, the `generate --check` step).
- **S1571** `G-DOCS-SITE` runs only the check of the site's examples.
- **S1572** The job `publish` of `release.yml` runs `scripts/goals.sh --job publish` (`G-REPO-RELEASE-PUBLISHED`) after the release is created and uploads `goals-publish`; `release.yml` keeps its only trigger, `v*` tags.
- **S1573** `pages.yml` does not change, and the jobs `linux`, `macos` and `wasm` of `release.yml` do not change.
- **S1574** Every job that runs `gh` sets `GH_TOKEN: ${{ github.token }}`, and `ci.yml` and `agents.yml` grant `actions: read`.
- **S1607** `android` writes its emulator log to `out/emulator.log` and uploads it from there.
- **S1608** Every job named after `@` in `scripts/selftests.txt` has exactly one step that runs `scripts/check-selftests.sh --job JOB` (`check-gates.py workflows`).
- **S1609** `platforms` downloads only artifacts of its own run: no step of `ci.yml` passes `run-id` (`check-gates.py workflows`).

### 4.10 Hooks and the lint time (D225, D237)

- **S1575** The pre-commit hook runs the lint goals on a copy of the index it is given: a violation that is staged and fixed only in the working tree is reported, a violation only in the working tree is not, and with `GIT_INDEX_FILE` set (as `git commit PATH` and `git commit -a` set it) the hook reads that index.
- **S1576** The pre-commit hook leaves no temporary folder or file behind, whether the lint passes or fails, and `git ls-files -s` and `git status --porcelain` print the same before and after it.
- **S1577** The pre-push hook runs `G-REPO-NOREPLY` and `G-REPO-NO-THIRD-PARTY`.
- **S1578** The budget of the pre-commit hook on this machine is that of D237 (`LINT_BUDGET_MS`), against the median of three runs (`G-GR-LINT-TIME`).
- **S1579** `G-REPO-LINT-BUDGET` (the `agents` job) runs `scripts/goals.sh --lint` and fails when it takes more than 60 s.

### 4.11 The frozen vocabulary (Q17; D231)

- **S1580** `G-VOCAB-FROZEN` (lint) wants `git ls-files -s` of the frozen set to equal the lines of `scripts/vocab-frozen.txt` after its first line, and at least one line.
- **S1581** The frozen set is the nine folders of D231.
- **S1582** `G-VOCAB-CHECK` runs `vocabcheck.py schema`, `check`, `lists`, `sample`, `sources.py`, `priorwork.py` and the unit tests under `tools/`, each passing, and wants `Ran N` and `OK (skipped=K)` with `N` (at least 1) and `K` from the first line of `scripts/vocab-frozen.txt`.
- **S1583** No goal reads the MEXT workbook; `fct_source`, `G-VOCAB-FCT` and `G-VOCAB-FCT-STABLE` are gone.
- **S1584** `spec/README.md` says that the table is frozen and that a change updates `scripts/vocab-frozen.txt` in the same commit.

### 4.12 English (Q18; D232)

- **S1585** `G-DOCS-ENGLISH` runs `scripts/check-english.sh`, which reads every tracked text file not matched by `scripts/japanese-allowed.txt` and fails on any line with a Japanese character as D232 defines it; binary files are skipped.
- **S1586** Each line of `scripts/japanese-allowed.txt` is `PATHSPEC<TAB>REASON` with a reason of D232's list.
- **S1587** Each pathspec of `scripts/japanese-allowed.txt`, evaluated with `git ls-files`, matches at least one tracked file that holds Japanese.
- **S1588** No pathspec of `scripts/japanese-allowed.txt`, evaluated with `git ls-files`, matches a file of `$DOCS`, a file under `reference/` or a `README.md` other than `data/mext-fct-2023/README.md` (§9), and `docs/concept.md` is matched only with `ja-example`.
- **S1589** `scripts/check-english.sh --prose docs/concept.md` prints nothing.
- **S1610** `scripts/check-english.sh --prose FILE` prints each Japanese line of FILE outside its fenced blocks and each Japanese comment line (after `//` or `#`) inside them; a fence is three backticks or three tildes after any indentation.

### 4.13 The estimates in the core (D233)

- **S1590** `G-CORE-ESTIMATES-SEPARATE` greps the words `heating`, `hardness`, `Hardness` and `nominalCutSize` in every tracked file of `core/src` and `cli/src` except `core/src/estimate.c` and `core/src/estimate.h`.
- **S1591** It fails on a matching line that is not an exception of `scripts/estimates-separate-exceptions.txt`; at `gr-start` the list has the 19 lines that §3, F25 names (F25 and D233 count them as 17; §9).
- **S1592** It fails on an exception that matches no line of its file, or more than one.
- **S1593** Each exception has four fields, the plan `B` or `C`, and a reason; a malformed line fails the goal (`G-CORE-ESTIMATES-SEPARATE`).
- **S1594** It still fails when `stdlib/` holds a `heating` section, a `hardness` field, `enum Hardness` or `nominalCutSize`.

### 4.14 Documents and agent rules

- **S1595** `CONTRIBUTING.md` names each job of `ci/jobs.txt` in backticks on a line that also names its class (`G-DOCS-STRUCTURE`), and describes the three gate lists, `scripts/plan-goals.txt`, the weekly schedule and the warning of the `agents` job.
- **S1596** `scripts/lint.txt` and the comment at the top of `ci.yml` say where the lint goals and the jobs run after this plan, and `ci.yml` holds no `*-end`.
- **S1597** `G-DOCS-EXAMPLES` and `G-DOCS-SITE` pass in `checks`.
- **S1598** `.rulesync/rules/overview.md` and the files generated from it list this plan while it is in progress, and say that it has ended after P2-7.

### 4.15 Invariants and the end

- **S1599** Nothing changes since `gr-start` under `core/`, `cli/`, `stdlib/`, `estimates/`, `phrases/`, `schemas/`, `renderers/lib/`, `renderers/vendor/`, `renderers/test/`, `bindings/`, `tests/` (except `tests/samples/test-check.sh`), `samples/`, `pages.yml` and `VERSION` (`G-GR-UNCHANGED`), except `core/src/estimate.c` (§9, P2-3).
- **S1600** Only the files of §4.16 change (`G-GR-SCOPE`, which reads the list of §4.16 itself).
- **S1601** At the end, `scripts/check-plan-tests.sh`, `scripts/test-check-plan-tests.sh` and `scripts/retired-tests.txt` are deleted (D239).

### 4.16 Files that change

`scripts/goals.sh`, `scripts/lint.txt`, `scripts/selftests.txt`, `scripts/check-selftests.sh`, `scripts/check-red-first.sh`, `scripts/check-commit-separation.sh`, `scripts/check-pure.sh`, `scripts/check-ci-tools.py`, `scripts/fuzz-core.sh`, the self-tests of `scripts/` (`scripts/test-*.sh`, for the `empty-input` cases), the new scripts `scripts/check-gates.py`, `scripts/check-clean-tree.sh`, `scripts/check-schedule-age.sh` and `scripts/check-english.sh` with their self-tests `scripts/test-check-gates.sh`, `scripts/test-check-clean-tree.sh`, `scripts/test-check-schedule-age.sh` and `scripts/test-check-english.sh`, and `scripts/test-concat-std.sh`, `scripts/test-golden-entries.sh`, `scripts/test-fuzz-core.sh`, the new lists `scripts/plan-goals.txt`, `scripts/zero-count-exceptions.txt`, `scripts/plan-deps-exceptions.txt`, `scripts/separation-rules.txt`, `scripts/selftest-exceptions.txt`, `scripts/estimates-separate-exceptions.txt`, `scripts/japanese-allowed.txt`, `scripts/vocab-frozen.txt`, `scripts/need-exceptions.txt` (added in P1-1, §9), the deleted `scripts/check-lists-copy.py`, `scripts/test-check-lists-copy.sh`, `scripts/check-plan-tests.sh`, `scripts/test-check-plan-tests.sh` and `scripts/retired-tests.txt`; `scripts/check-estimates-layer.py`, `scripts/test-check-estimates-layer.sh` and `scripts/test-check-record-origins.sh` (D223); the scripts that passed on no input and were fixed with their `empty-input` cases, `scripts/concat-std.sh`, `scripts/golden-entries.sh`, `scripts/check-annotations.sh`, `scripts/check-c23-subset.sh`, `scripts/check-ir-invariant.py`, `scripts/check-lang-items.py`, `scripts/check-severity-table.py`, `scripts/check-spdx.sh`, `scripts/check-test-names.py`, `scripts/collect-schedules.sh`, `scripts/digest.sh`, `scripts/run-cli-tests.sh`, `scripts/rulesync.sh`, `scripts/setup.sh`, `renderers/tools/phrases-check.mjs`, `tools/refgen/refgen.py`, `tools/stdcheck/lists.py`, `tools/stdcheck/provenance.py`, `tools/stdcheck/sources.py` and `tools/stdcheck/static.py` (added in P1-5, §9); `ci/goals.txt`, `ci/jobs.txt`; `.github/workflows/ci.yml`, `.github/workflows/agents.yml`, `.github/workflows/release.yml`; `.githooks/pre-commit`, `.githooks/pre-push`; `.gitignore`; `renderers/tools/test-phrases-check.sh` and `tests/samples/test-check.sh` (the `empty-input` cases); `core/src/estimate.c` (its two libc calls, P2-3, §9); `CONTRIBUTING.md`, `spec/README.md`, `docs/concept.md`; `.rulesync/rules/overview.md` and the files generated from it (`CLAUDE.md`, `AGENTS.md`, `.cursor/rules/overview.mdc`, `.github/copilot-instructions.md`); and `plans/ozen-gates-repair.md`.

---

## 5. Machine-checked goals

**Prerequisite goals** (implied in every completion condition): the lint goals of `scripts/lint.txt` and the standing goals of `scripts/goals.sh` at `gr-start`, as far as they run on this machine or in CI; P0-2 records which pass where. The self-test of a new or changed checker is committed before the checker, failing (D217); `G-REPO-RED-FIRST` and `G-REPO-SEPARATION` do not see self-tests of `scripts/`, so `G-GR-TEST-FIRST` checks the order and §9 records that the self-test failed.

When a goal fails, report which goal and which check failed. A failing check is not loosened; its cause is found, and a difference from the spec is reported to the user.

- `GR=gr-start..HEAD`, `PLAN_GR=plans/ozen-gates-repair.md`, `LINT_BUDGET_MS` (D237, written in P0-3). `OZ` and `DOCS` are today's variables of `scripts/goals.sh`. Every `G-GR-*` goal that reads `gr-start` checks first that the tag exists.
- P0-3 turns the code block below into `goal_G_GR_*` functions in `scripts/goals.sh` and lists them in `scripts/plan-goals.txt` (D218). They run by hand, at each task and at each phase gate.

### 5.1 Goals

New standing goals (they outlive the plan, D241; their checks are the S items named, and their tests are those of §5.3 for these items):

| ID | List | S items |
| --- | --- | --- |
| `G-REPO-GATES-NONEMPTY` | lint (from P1-6, D245) | S1520, S1523 |
| `G-REPO-GATES-NEED` | lint (from P1-6, D245) | S1533–S1535 |
| `G-REPO-NO-PLAN-DEPS` | lint | S1537–S1539 |
| `G-REPO-SELFTEST-COVERAGE` | lint | S1548–S1550 |
| `G-VOCAB-FROZEN` | lint | S1580, S1581 |
| `G-REND-OUTPUTS` | ci checks | S1530, S1531 |
| `G-REPO-LINT-BUDGET` | ci agents | S1579 |

Goals of this plan:

| ID | What it decides | Pass condition |
| --- | --- | --- |
| `G-GR-DECISIONS` | D216–D246 decided | decided 31, open 0, decision lines 31 |
| `G-GR-COVERAGE` | every S item has a row; every §8 item has a reason | empty diff; 102 S items; 0 |
| `G-GR-PLAN-TESTS` | test names exist; one mutation record per row | `plan-tests: <n> names, 0 missing`; `mutations: <m> rows, <m − p> recorded`, `p` the rows whose main task is P2-7 |
| `G-GR-PLACED` | S1509, S1516, S1517 | 101 rows; 0 misplaced; 0 goals without a row; 86 goals other than `G-GR-*` |
| `G-GR-GATES` | the new lint goals pass; every goal is placed | the eight goals pass; 0 unplaced goals |
| `G-GR-INTERIM` | the interim state of D245 | 0 findings outside the `merge` and `removed` rows |
| `G-GR-SELFTESTS` | the self-tests of this plan | each ends with `<n> cases, 0 failed`, `n` at least 1; 7 new lines in `scripts/selftests.txt` |
| `G-GR-TEST-FIRST` | each self-test is committed before its checker | 0 pairs out of order |
| `G-GR-CI` | S1554–S1574 run as written | the hand run of `HEAD`: every job of `ci.yml` in `ci/jobs.txt` `success`; the push run of `HEAD`: push class `success`, schedule class `skipped`; the goals of `agents` pass when read from CI |
| `G-GR-WORKFLOWS` | the shape of the workflows and the hooks | the counts and sets of the code block |
| `G-GR-VOCAB` | Q17 | 2 `G-VOCAB-*` goals; `G-VOCAB-FROZEN` passes; 0 readers of the workbook; the old checker gone; the manifest covers the nine folders |
| `G-GR-ENGLISH` | Q18 | `G-DOCS-ENGLISH` passes; 0 unknown reasons; 0 forbidden files; `--prose` prints nothing for `docs/concept.md` |
| `G-GR-SEPARATE` | D233 | `G-CORE-ESTIMATES-SEPARATE` passes; at most 19 exceptions; 0 malformed |
| `G-GR-LINT-TIME` | S1578 | the hook exits 0 three times; the median at most `LINT_BUDGET_MS` |
| `G-GR-UNCHANGED` | S1599 | `gr-start` exists; empty diff |
| `G-GR-SCOPE` | S1600 | `gr-start` exists; 0 files outside the paths of §4.16 |
| `G-GR-DOCS` | S1584, S1595, S1596, S1598 | the documentation goals pass and the counts of the code block |
| `G-GR-ALL` | every standing goal at the end | all pass but `G-REPO-RELEASE-PUBLISHED` (out of scope, §1) |
| `G-GR-AUDIT` | P2-5 | at least 1 audit record in §9 |

```bash
# G-GR-DECISIONS (31, 0, 31)
grep -c '^### D[0-9]*\. .*\[decided\]' $PLAN_GR
grep -c '^### D[0-9]*\. .*\[open\]' $PLAN_GR
grep -c '^- \*\*Decision:' $PLAN_GR

# G-GR-COVERAGE (empty, 102, then 0)
diff <(sed -n '/^## 4\./,/^## 5\./p' $PLAN_GR | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' $PLAN_GR | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)
sed -n '/^## 4\./,/^## 5\./p' $PLAN_GR | grep -oE '\*\*S[0-9]+\*\*' | sort -u | wc -l
sed -n '/^## 8\./,/^## 9\./p' $PLAN_GR | grep '^- ' | grep -vc 'Reason a command cannot decide:'

# G-GR-PLAN-TESTS
scripts/check-plan-tests.sh $PLAN_GR | tail -n 1                  # plan-tests: <n> names, 0 missing
scripts/check-plan-tests.sh --mutations $PLAN_GR | tail -n 1      # mutations: <m> rows, <m - p> recorded
sed -n '/^### 5\.3/,/^## 6\./p' $PLAN_GR | grep -cE '^\| S[0-9]+ .*\| P2-7 \|$'   # p
comm -23 <(sed -n '/^### 5\.3/,/^## 6\./p' $PLAN_GR | grep -E '^\| S[0-9]+ ' | grep -vE '\| P2-7 \|$' | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u) \
         <(grep -E '^- Mutation check: ' $PLAN_GR | grep -oE 'S1[0-9]{3}' | sort -u)   # empty (added in P2-5, §9)

# G-GR-PLACED (101, 0, 0, then 86)
rows=$(sed -n '/^### 4\.2/,/^### 4\.3/p' $PLAN_GR | grep -E '^\| `G-' |
       awk -F'|' '{ g = $2; d = $4; gsub(/[ `]/, "", g); gsub(/^ +| +$/, "", d); print g "\t" d }')
grep -c . <<< "$rows"                                              # 101
list=$(scripts/goals.sh --list)
while IFS=$'\t' read -r g d; do
  case "$d" in
    lint) grep -qx "$g" scripts/lint.txt ;;
    ci\ *) grep -qx "${d#ci } $g" ci/goals.txt ;;
    removed) ! grep -qx "$g" <<< "$list" ;;
    merged\ *) ! grep -qx "$g" <<< "$list" && grep -qx "${d#merged }" <<< "$list" ;;
    *) false ;;
  esac || echo "$g"
done <<< "$rows" | wc -l                                           # 0
grep -v '^G-GR-' <<< "$list" | grep -vxFf <(cut -f1 <<< "$rows") | wc -l   # 0
grep -vc '^G-GR-' <<< "$list"                                      # 86

# G-GR-GATES (pass, then 0)
scripts/goals.sh G-REPO-SETUP G-REPO-GATES-NONEMPTY G-REPO-GATES-NEED G-REPO-NO-PLAN-DEPS \
  G-REPO-SELFTEST-COVERAGE G-VOCAB-FROZEN G-CORE-ESTIMATES-SEPARATE G-DOCS-ENGLISH
scripts/goals.sh --list | grep -vxFf <(grep '^G-' scripts/lint.txt; awk '{print $2}' ci/goals.txt; awk '/^G-/ {print $1}' scripts/plan-goals.txt) | wc -l   # 0

# G-GR-INTERIM (0)
later=$(sed -n '/^### 4\.2/,/^### 4\.3/p' $PLAN_GR | awk -F'|' '$3 ~ /merge|removed/ { g = $2; gsub(/[ `]/, "", g); print g }')
{ python3 -B scripts/check-gates.py nonempty; python3 -B scripts/check-gates.py need; } 2>&1 |
  grep -oE '^G-[A-Z0-9-]+' | sort -u | grep -vxFf <(echo "$later") | wc -l   # 0

# G-GR-SELFTESTS (0, then 7)
for t in test-check-gates test-goals test-check-commit-separation test-check-red-first test-check-selftests \
         test-concat-std test-golden-entries test-fuzz-core test-check-clean-tree test-check-schedule-age \
         test-check-pure test-check-english test-check-estimates-layer test-pre-commit test-pre-push; do
  printf '%s: %s\n' "$t" "$(bash scripts/$t.sh 2>&1 | tail -n 1)"
done | grep -vcE ' [1-9][0-9]* cases, 0 failed$'                   # 0
grep -cE '^scripts/(check-gates\.py|check-clean-tree\.sh|check-schedule-age\.sh|check-english\.sh|concat-std\.sh|golden-entries\.sh|fuzz-core\.sh) ' scripts/selftests.txt   # 7

# G-GR-TEST-FIRST (0)
git rev-parse -q --verify gr-start > /dev/null || echo 'no gr-start'
while read -r tst chk; do
  a=$(git rev-list --reverse $GR -- "$tst" | head -n 1); b=$(git rev-list --reverse $GR -- "$chk" | head -n 1)
  { [ -n "$a" ] && [ -n "$b" ] && [ "$a" != "$b" ] && git merge-base --is-ancestor "$a" "$b"; } || echo "$chk"
done <<'PAIRS' | wc -l                                             # 0
scripts/test-check-gates.sh scripts/check-gates.py
scripts/test-check-clean-tree.sh scripts/check-clean-tree.sh
scripts/test-check-schedule-age.sh scripts/check-schedule-age.sh
scripts/test-check-english.sh scripts/check-english.sh
scripts/test-check-commit-separation.sh scripts/check-commit-separation.sh
scripts/test-check-red-first.sh scripts/check-red-first.sh
scripts/test-check-selftests.sh scripts/check-selftests.sh
scripts/test-fuzz-core.sh scripts/fuzz-core.sh
scripts/test-check-pure.sh scripts/check-pure.sh
scripts/test-check-estimates-layer.sh scripts/check-estimates-layer.py
scripts/test-pre-commit.sh .githooks/pre-commit
scripts/test-pre-push.sh .githooks/pre-push
PAIRS

# G-GR-CI (0, 0, then pass)
h=$(git rev-parse HEAD)
id=$(gh run list --workflow ci.yml --commit "$h" --event workflow_dispatch --status success --json databaseId --jq '.[0].databaseId')
diff <(gh run view "$id" --json jobs --jq '.jobs[] | .name + " " + .conclusion' | sort) \
     <(awk '$2 == "ci.yml" { print $1 " success" }' ci/jobs.txt | sort) | grep -c '^[<>]'   # 0
p=$(git log -1 --format=%H HEAD -- . ':(exclude,glob)plans/**')   # a push run of p or later covers HEAD (changed in P2-6, §9)
pid=$(gh run list --workflow ci.yml --event push -L 50 --json databaseId,headSha --jq '.[] | .headSha + " " + (.databaseId | tostring)' |
      grep -F -f <(git rev-list "$p^..HEAD") | head -n 1 | cut -d' ' -f2)
diff <(gh run view "$pid" --json jobs --jq '.jobs[] | .name + " " + .conclusion' | sort) \
     <(awk '$2 == "ci.yml" { print $1 " " ($3 == "push" ? "success" : "skipped") }' ci/jobs.txt | sort) | grep -c '^[<>]'   # 0
scripts/goals.sh G-REPO-RULESYNC G-REPO-LINT-BUDGET                # pass, read from the agents run of HEAD (D244)

# G-GR-WORKFLOWS
c=.github/workflows/ci.yml a=.github/workflows/agents.yml
grep -cF '*-end' $c                                                # 0
grep -cE '^  schedule:' $c                                         # 1
sed -n '/paths-ignore:/,/^  [a-z_]*:/p' $c | grep -cE '^ +- '      # 1
grep -cE "^ +- '?plans/\*\*'?$" $c                                 # 1
grep -cF 'group: ci-${{ github.ref }}-${{ github.event_name }}' $c # 1
for k in push schedule tag; do echo "$k: $(awk -v k=$k '$3 == k { print $1 }' ci/jobs.txt | sort | tr '\n' ' ')"; done
# push: agents checks determinism gate linux tools wasm    (checks-a checks-b in place of checks after a split, D219)
# schedule: android fuzz ios platforms
# tag: publish
grep -cE 'goals\.sh --lint|goals\.sh --job agents|check-schedule-age\.sh' $a   # 3
grep -cF 'OZEN_PUSH_RANGE: ${{ github.event.before }}..${{ github.sha }}' $a   # 1
grep -c 'fetch-depth: 0' $a                                        # >= 1
sed -n '/^  checks[a-z-]*:$/,/^  [a-z]/p' $c | grep -c 'fetch-depth: 0'   # >= 1
grep -c 'goals.sh --lint' $c                                       # 0
grep -c 'generate --check' $a                                      # 0
grep -c 'actions: read' $c $a                                      # 1 each
grep -cE '[ >]emulator\.log' $c                                    # 0
grep -c 'goals.sh --job publish' .github/workflows/release.yml     # 1
diff <(git show gr-start:.github/workflows/release.yml | sed '/^  publish:/,$d') \
     <(sed '/^  publish:/,$d' .github/workflows/release.yml)       # empty
grep -cx 'out/' .gitignore                                         # 1
grep -c 'G-REPO-NOREPLY G-REPO-NO-THIRD-PARTY' .githooks/pre-push  # 1

# G-GR-VOCAB (2, pass, 0, 1, empty)
scripts/goals.sh --list | grep -c '^G-VOCAB-'                      # 2
scripts/goals.sh G-VOCAB-FROZEN
grep -cE 'fct_source|mext-fct-2023/source' scripts/goals.sh        # 0
test -e scripts/check-lists-copy.py || test -e scripts/test-check-lists-copy.sh; echo $?   # 1
diff <(tail -n +2 scripts/vocab-frozen.txt | cut -f2 | cut -d/ -f1-2 | LC_ALL=C sort -u) \
     <(printf '%s\n' data/mext-fct-2023 spec/fixtures spec/notes spec/samples spec/schema spec/vocab tools/fct tools/std-from-vocab tools/vocabcheck)

# G-GR-ENGLISH (pass, 0, 0, 0)
scripts/goals.sh G-DOCS-ENGLISH
grep -vE '^\s*(#|$)' scripts/japanese-allowed.txt | cut -f2 | sort -u |
  grep -vxE 'ja-phrases|site|mext|japanese-plan|source-quote|test-data|checker-literal|plan-record|ja-example' | wc -l   # 0
grep -vE '^\s*(#|$)' scripts/japanese-allowed.txt | cut -f1 | while IFS= read -r p; do git ls-files -- "$p"; done |
  grep -xFf <(printf '%s\n' $DOCS; git ls-files 'reference/*' '*README.md' ':!data/mext-fct-2023/README.md') | wc -l   # 0
scripts/check-english.sh --prose docs/concept.md | wc -l           # 0

# G-GR-SEPARATE (pass, <= 19, 0)
scripts/goals.sh G-CORE-ESTIMATES-SEPARATE
grep -vcE '^\s*(#|$)' scripts/estimates-separate-exceptions.txt   # <= 19
grep -vE '^\s*(#|$)' scripts/estimates-separate-exceptions.txt | awk -F'\t' 'NF != 4 || ($3 != "B" && $3 != "C") || $4 == ""' | wc -l   # 0

# G-GR-LINT-TIME (0, then <= LINT_BUDGET_MS)
t=$(for i in 1 2 3; do s=$(date +%s%N); .githooks/pre-commit > /dev/null 2>&1 || echo FAIL; echo $(( ($(date +%s%N) - s) / 1000000 )); done)
grep -c FAIL <<< "$t"                                              # 0
grep -v FAIL <<< "$t" | sort -n | sed -n 2p                        # <= $LINT_BUDGET_MS

# G-GR-UNCHANGED (ok, then empty)
git rev-parse -q --verify gr-start > /dev/null && echo ok
git diff --stat gr-start -- core cli stdlib estimates phrases schemas renderers/lib renderers/vendor renderers/test bindings \
  tests ':!tests/samples/test-check.sh' ':!core/src/estimate.c' samples .github/workflows/pages.yml VERSION

# G-GR-SCOPE (ok, >= 30, then 0)
git rev-parse -q --verify gr-start > /dev/null && echo ok
scope=$(sed -n '/^### 4\.16/,/^## 5\./p' $PLAN_GR | grep -oE '`[^`$ ]+`' | tr -d '`')
grep -c . <<< "$scope"
git diff --name-only $GR | while IFS= read -r f; do
  ok=; for g in $scope; do [[ $f == $g ]] && { ok=1; break; }; done; [ -n "$ok" ] || echo "$f"
done | wc -l

# G-GR-DOCS (pass, 0, >= 1, >= 1, >= 1, 0, 1)
scripts/goals.sh G-DOCS-STRUCTURE G-DOCS-LINKS
grep -cF 'linux CI job' scripts/lint.txt                           # 0
grep -cF 'scripts/plan-goals.txt' CONTRIBUTING.md                  # >= 1
grep -ciE 'schedule|weekly' CONTRIBUTING.md                        # >= 1
grep -ciF 'frozen' spec/README.md                                  # >= 1
grep -cF '*-end' .github/workflows/ci.yml                          # 0
grep -c 'ozen-gates-repair' CLAUDE.md                              # 1

# G-GR-ALL (pass)
scripts/goals.sh $(scripts/goals.sh --list | grep -v '^G-GR-' | grep -vx 'G-REPO-RELEASE-PUBLISHED')

# G-GR-AUDIT (>= 1)
sed -n '/^## 9\./,/^## 10\./p' $PLAN_GR | grep -c '^- Coverage audit:'
```

### 5.2 Tests

The tests of this plan are self-tests of scripts, in `scripts/test-*.sh`. Each builds a small repository or folder in a temporary place, runs the checker or `scripts/goals.sh` there, and compares the last line and the exit status, as `scripts/test-goals.sh` does today. They run with git, bash and python3 only: a tool that a case needs (`node`, `gh`, `cmake`, `nm`) is a fake script on `PATH` that prints a fixed answer, and a case about a missing tool removes it from `PATH`. Each new self-test has an `empty-input` case (S1550). Names in the tests have more than one letter.

Conditions of the fixtures, so that each break of §5.3 fails for the reason it names: the goal body of the `nonempty` case spans several lines (S1523); the uncovered script of `test-check-selftests.sh` has a name that the old name patterns do not match, such as `tidy.py` (S1548); the `need` cases want the line `FAIL  need: <tool> missing` and that no other check of the goal ran (S1533, S1534); the workflow case of S1515 is a job of `agents.yml`; the pathspec case of S1521 has two pathspecs, one matching and one not; the English cases include an indented fence, a tilde fence, a line of CJK punctuation only, a binary file and a glob pathspec (S1585, S1587, S1588, S1610).

| Test | What it decides | Main task |
| --- | --- | --- |
| `sh/test-check-gates.sh` | `lists`: a goal in two lists, a goal in none, a plan goal with and without its plan file, a job of `ci/goals.txt` missing from `ci/jobs.txt`, a malformed line of `ci/jobs.txt`, a job without its `--job` step or artifact, an `if:` that does not match the class, a push-class job in a workflow without a push to `main`, a job of `agents.yml` missing from `ci/jobs.txt`, `G-CORE-BUILD` not first (S1509–S1515, S1602); `nonempty`: a `[0-9]+` first count, an excepted one, a version pattern that is not a count, a bare `git grep \| wc -l` against 0 in a multi-line body (S1520, S1523); `need`: `node` used without `need`, a script importing `yaml` without `need_py`, a tool used only by a self-test that `G-REPO-SELFTESTS` runs (S1535); `plans`: `plans/` in a goal, a tag range in a called script, a variable `GR` holding a tag range, `plans/` in a self-test, the same in a plan goal (exempt), a `text` exception and a stale one (S1537–S1539); `workflows`: the clean-tree step twice in one job and missing in another, not last, without `always()` (S1566), a `@gate` self-test without its job step (S1608), a `run-id` (S1609), a job running `gh` without `GH_TOKEN` (S1574); `empty-input`: an empty `goals.sh` | P1-1 |
| `sh/test-goals.sh` | `want_grep0` with an unmatched pathspec among two and a broken pattern (S1521, S1522); `G-CORE-GOLDEN` with an empty `tests/golden` (S1524); `G-REPO-SPDX`, `G-DOCS-EMPTY-PARENS`, `G-REPO-TEST-NAMES`, `G-TYPE-SEVERITY-TABLE` with empty inputs (S1525–S1527); `G-CORE-PURE` without libraries (S1528); `G-CORE-OOM` with a nested input (S1529); `G-REND-OUTPUTS` with a fake node, after `build/results` is deleted, and with no output (S1530, S1531); `G-REND-TESTS` with one `test(` more than node runs, with node running more (subtests), with 0 tests and with one skipped (S1532); `need` and `need_py` with a tool removed (S1533, S1534); `--job` on three-field lines (S1513); `ci_job_run` with a fake `gh` that has runs of `agents.yml` and `release.yml` only (S1603); `G-PLAT-IOS` with and without `OZEN_ARTIFACTS` and with a different digest (S1562); `G-REPO-TOOLS-CI` with the `tools-*` artifact of a schedule-class job missing (S1563); `G-CORE-FUZZ` on judged logs (S1564); `G-REPO-LINT-BUDGET` with a slow fake lint (S1579); `G-VOCAB-FROZEN` with a changed frozen file and an empty manifest (S1580); `G-VOCAB-CHECK` with `Ran` one less than the manifest, with `Ran 0`, and with one skip more (S1582); `G-CORE-ESTIMATES-SEPARATE` with a new match in a CLI source file, a stale exception, a duplicated exception, a line without a plan and `stdlib` data (S1590–S1594); `G-DOCS-STRUCTURE` with a job named only as a common word, and on a line without its class (S1595); `G-DOCS-SITE` with a `gh` that fails (S1571); `G-EST-ORACLE` with a failing fake self-test (S1553) | P1-2 |
| `sh/test-check-commit-separation.sh` | the rules file with two pairs (S1540); staged files mixed and not mixed (S1541); a push range (S1542); `HEAD` alone (S1543); nothing staged and an empty range (S1544); a range from zeros and one from an unreachable commit (S1606) | P1-3 |
| `sh/test-check-red-first.sh` | a fake build that fails (S1536); the range from a fake `gh` that names a successful run (S1545); no successful run, and a run at `HEAD` itself (S1546); a range without expectations and an excepted commit (S1547) | P1-3 |
| `sh/test-check-estimates-layer.sh` | `--ir-base` without `--since`, and with a `--since` that `git diff` cannot resolve (S1604) | P1-4 |
| `sh/test-check-selftests.sh` | a runnable script without a self-test or exception, a `.py` checker that is not executable, a test file that needs none (S1548); an exception with an unknown reason or a missing path (S1549); a self-test without `empty-input` (S1550) | P1-5 |
| `sh/test-concat-std.sh` | the concatenation of a two-file package, and an empty folder (S1551) | P1-5 |
| `sh/test-golden-entries.sh` | the entries of a folder with one and two `args` lines, and an empty folder (S1551) | P1-5 |
| `sh/test-fuzz-core.sh` | `--judge` on logs where executions equal the seeds plus one, exceed them, and on a missing log (S1565, S1551) | P1-5 |
| `sh/test-check-pure.sh` | a missing library and a library without symbols (S1528) | P1-2 |
| `sh/test-check-clean-tree.sh` | a clean clone, a changed file, an untracked file, an ignored `out/` file (S1566, S1567) | P2-1 |
| `sh/test-check-schedule-age.sh` | a fake `gh` that gives a run 3 days old, 15 days old, none, and an error (S1569) | P2-2 |
| `sh/test-check-english.sh` | a Japanese line in an English file, the same file allowed, an unknown reason, a stale pathspec, a glob pathspec that matches a README, a binary file, an empty repository (S1585–S1588); `--prose` with an indented fence, a tilde fence, a comment inside a fence and a punctuation-only line (S1589, S1610) | P1-7 |
| `sh/test-pre-commit.sh` | a staged violation fixed only in the working tree, a violation only in the working tree, `git commit PATH` with its temporary index, no temporary folder or file left, the index and the status unchanged (S1575, S1576) | P1-8 |
| `sh/test-pre-push.sh` | a third-party pattern in a pushed file (S1577) | P1-8 |

The machine checks cover every S item except the reading of the translated `docs/concept.md`, the acceptance of the CI time, the warnings that people read and the first scheduled run (§8, D246). The goals that only CI can decide (`G-GR-CI`, S1570, S1597) read the runs after a push that the user allowed; D243 says how their rows are broken on purpose.

### 5.3 Coverage table

| S item | Perspective | Test or goal | How to break it | Main task |
| --- | --- | --- | --- | --- |
| S1509 | Normal | `sh/test-check-gates.sh` (in two lists, in none), `G-GR-GATES` | let `lists` accept a goal in two lists | P1-1 |
| S1509 | Real path | `G-GR-GATES` (the repository's own lists) | leave `G-CORE-PROPS` out of `ci/goals.txt` | P2-1 |
| S1510 | Data completeness | `sh/test-check-gates.sh` (plan file missing) | skip the existence check of the plan file | P1-1 |
| S1511 | Data completeness | `sh/test-check-gates.sh` (job missing from `ci/jobs.txt`) | read only `ci/goals.txt` | P1-1 |
| S1512 | Boundary | `sh/test-check-gates.sh` (two fields, an unknown class, a repeated job) | accept any class word | P1-1 |
| S1513 | Real path | `sh/test-check-gates.sh` (no `--job` step, no artifact), `sh/test-goals.sh` (`--job` on a three-field line) | let `goals.sh --job` match the whole line again | P2-1 |
| S1514 | No-effect condition | `sh/test-check-gates.sh` (a push job with the schedule `if:`; a push-class job in a workflow without a push to `main`) | accept a push-class job in any workflow | P1-1 |
| S1515 | Data completeness | `sh/test-check-gates.sh` (a workflow job not in `ci/jobs.txt`) | read the jobs of `ci.yml` only | P1-1 |
| S1516 | Real path | `G-GR-PLACED` | move `G-STD-LISTS` to `linux` in `ci/goals.txt` | P2-1 |
| S1517 | Data completeness | `G-GR-PLACED` | keep `G-REND-HTML` | P2-1 |
| S1518 | Side effects | `G-GR-VOCAB` (the checker and its self-test gone), `G-GR-PLACED` (`G-VOCAB-LISTS-COPY` removed) | keep `scripts/check-lists-copy.py` | P1-4 |
| S1519 | No-effect condition | `G-GR-PLACED` (`G-PLAT-CI` removed) | keep `G-PLAT-CI` in `ci/goals.txt` | P2-1 |
| S1520 | Normal | `sh/test-check-gates.sh` (`nonempty`: a `[0-9]+` count; a version pattern not flagged), `G-GR-GATES` | let `nonempty` accept `[0-9]+` | P1-2 |
| S1521 | Boundary | `sh/test-goals.sh` (two pathspecs, one unmatched) | check only that the pathspecs together match a file | P1-2 |
| S1522 | Boundary | `sh/test-goals.sh` (broken pattern) | treat exit 2 as 0 matches | P1-2 |
| S1523 | Normal | `sh/test-check-gates.sh` (bare `git grep \| wc -l`) | skip multi-line goal bodies | P1-2 |
| S1524 | Boundary | `sh/test-goals.sh` (empty `tests/golden`) | drop the `n >= 1` check | P1-2 |
| S1525 | Boundary | `sh/test-goals.sh` (both SPDX counts 0) | compare only the two counts | P1-2 |
| S1526 | Boundary | `sh/test-goals.sh` (one file of `$DOCS` missing) | go back to `[0-9]+ sources` | P1-2 |
| S1527 | Boundary | `sh/test-goals.sh` (0 declarations, 0 examples) | keep `[0-9]+` in one of the two | P1-2 |
| S1528 | No-effect condition | `sh/test-check-pure.sh`, `sh/test-goals.sh` (no libraries) | drop the existence check | P1-2 |
| S1529 | Data completeness | `sh/test-goals.sh` (a nested input) | go back to `tests/golden/*/*.ozen` | P1-2 |
| S1530 | Side effects | `sh/test-goals.sh` (`build/results` deleted) | read `build/results/json` instead of its own folder | P1-6 |
| S1531 | Boundary | `sh/test-goals.sh` (a fake node that renders nothing) | accept `0 files` for the HTML | P1-6 |
| S1532 | Normal | `sh/test-goals.sh` (node runs more than the `test(` count, as with subtests; 0 tests; one skipped) | want `# tests` at least the count, not equal | P1-4 |
| S1533 | No-effect condition | `sh/test-goals.sh` (`node` removed from `PATH`) | run the other checks after a failed `need` | P1-2 |
| S1534 | No-effect condition | `sh/test-goals.sh` (`yaml` hidden) | make `need_py` a no-op | P1-2 |
| S1535 | Data completeness | `sh/test-check-gates.sh` (`need`, a tool used only by a self-test), `G-GR-GATES` | skip the commands of `scripts/selftests.txt` | P1-2 |
| S1536 | No-effect condition | `sh/test-check-red-first.sh` (failing build) | let `build_once` failure count as red again | P1-3 |
| S1537 | Normal | `sh/test-check-gates.sh` (`plans/` in a goal, a tag range in a script, a variable `GR`, `plans/` in a self-test), `G-GR-GATES` | look only for the names `R`, `RF`, `MIX` and `PLAN` | P1-4 |
| S1538 | No-effect condition | `sh/test-check-gates.sh` (a plan goal) | ignore `scripts/plan-goals.txt` | P1-4 |
| S1539 | Data completeness | `sh/test-check-gates.sh` (a `text` exception; a stale exception) | accept exceptions that match nothing | P1-4 |
| S1540 | Normal | `sh/test-check-commit-separation.sh` (two pairs) | read only the first pair | P1-3 |
| S1541 | Real path | `sh/test-check-commit-separation.sh` (staged), `sh/test-pre-commit.sh` | read the working tree instead of the index | P1-3 |
| S1542 | Real path | `sh/test-check-commit-separation.sh` (push range) | ignore `OZEN_PUSH_RANGE` | P1-3 |
| S1543 | Normal | `sh/test-check-commit-separation.sh` (`HEAD` alone) | read the whole history | P1-3 |
| S1544 | Boundary | `sh/test-check-commit-separation.sh` (nothing staged, empty range) | pass with `n` = 0 | P1-3 |
| S1545 | Real path | `sh/test-check-red-first.sh` (fake `gh`) | start from `HEAD~1` | P1-3 |
| S1546 | Boundary | `sh/test-check-red-first.sh` (no run, run at `HEAD`) | accept the run at `HEAD` | P1-3 |
| S1547 | No-effect condition | `sh/test-check-red-first.sh` (no expectations, an excepted commit) | require `e >= 1` | P1-3 |
| S1548 | Data completeness | `sh/test-check-selftests.sh`, `G-GR-GATES` | go back to the name patterns | P1-5 |
| S1549 | Data completeness | `sh/test-check-selftests.sh` (unknown reason, missing path) | accept any reason | P1-5 |
| S1550 | Boundary | `sh/test-check-selftests.sh` (no `empty-input`) | skip the `empty-input` check | P1-5 |
| S1551 | Data completeness | `sh/test-concat-std.sh`, `sh/test-golden-entries.sh`, `sh/test-fuzz-core.sh`, `G-GR-SELFTESTS` | drop the line of `golden-entries.sh` from `scripts/selftests.txt` | P1-5 |
| S1552 | Real path | `sh/test-check-gates.sh` (`workflows`: a `@gate` self-test without its step), `G-GR-CI` | remove the self-test step of `gate` | P2-1 |
| S1553 | Side effects | `sh/test-goals.sh` (a fake self-test that fails does not fail `G-EST-ORACLE`) | keep the self-test run in `G-EST-ORACLE` | P1-6 |
| S1554 | Time and order | `G-GR-WORKFLOWS` (schedule), `G-REPO-WORKFLOWS` | remove the `schedule:` trigger | P2-2 |
| S1555 | No-effect condition | `G-GR-WORKFLOWS` (`*-end`), `G-REPO-WORKFLOWS` | keep `'*-end'` | P2-1 |
| S1556 | Real path | `G-GR-WORKFLOWS` (`paths-ignore` holds `plans/**` only) | keep `docs/**` in `paths-ignore` | P2-1 |
| S1557 | Time and order | `G-GR-WORKFLOWS` (group) | keep `ci-${{ github.ref }}` | P2-2 |
| S1558 | Real path | `G-GR-WORKFLOWS` (the class sets), `G-GR-CI` (the push run) | mark `wasm` as schedule class in `ci/jobs.txt` and in its `if:` | P2-1 |
| S1559 | Real path | `G-GR-WORKFLOWS` (the class sets), `G-GR-CI` (the push run) | mark `android` as push class in `ci/jobs.txt` and drop its `if:` | P2-1 |
| S1560 | Real path | `G-GR-WORKFLOWS` (no lint in `ci.yml`), `G-GR-CI` (`digest-linux`) | keep the lint step in `linux` | P2-1 |
| S1561 | Platform path | `G-GR-WORKFLOWS` (`fetch-depth: 0` in `checks`), `G-GR-CI` (`checks` succeeds) | drop `fetch-depth: 0` from `checks` | P2-1 |
| S1562 | Platform path | `sh/test-goals.sh` (`G-PLAT-IOS` without `OZEN_ARTIFACTS`, with a different digest), `G-GR-CI` (`platforms`) | pass when `OZEN_ARTIFACTS` is unset | P2-2 |
| S1563 | Platform path | `sh/test-goals.sh` (`G-REPO-TOOLS-CI` without a schedule-class job's artifact), `G-GR-CI` (`tools`) | compare only the push-class jobs | P2-2 |
| S1564 | Time and order | `sh/test-goals.sh` (`G-CORE-FUZZ` on judged logs), `G-GR-CI` (`fuzz`) | accept 60 s | P2-2 |
| S1565 | Boundary | `sh/test-fuzz-core.sh` (executions = seeds + 1) | compare with `k` instead of `k + 1` | P1-5 |
| S1566 | Side effects | `sh/test-check-gates.sh` (`workflows`: the step twice in one job and missing in another; not last; without `always()`), `sh/test-check-clean-tree.sh` (ignored `out/`), `G-GR-WORKFLOWS` (`out/`) | count the steps over the whole file instead of per job | P2-1 |
| S1567 | Side effects | `sh/test-check-clean-tree.sh` | ignore untracked files | P2-1 |
| S1568 | Real path | `G-GR-WORKFLOWS` (three steps, `OZEN_PUSH_RANGE`, `fetch-depth: 0`), `G-GR-CI` (the goals of `agents` pass) | drop `OZEN_PUSH_RANGE` from the lint step | P2-1 |
| S1569 | Time and order | `sh/test-check-schedule-age.sh` | exit 1 on a stale schedule | P2-2 |
| S1570 | Docs match | `G-REPO-WORKFLOWS` in `G-GR-CI` (the `checks` job; CI only, D243) | leave `G-REPO-WORKFLOWS` wanting `'*-end'` | P2-1 |
| S1571 | No-effect condition | `sh/test-goals.sh` (`G-DOCS-SITE` with a `gh` that fails) | keep the `gh` checks | P1-6 |
| S1572 | Real path | `G-GR-WORKFLOWS` (`--job publish`), `sh/test-check-gates.sh` (tag class) | put `publish` in the push class | P2-1 |
| S1573 | Side effects | `G-GR-WORKFLOWS` (`release.yml` before `publish:` unchanged), `G-GR-UNCHANGED` (`pages.yml`) | change the `macos` job of `release.yml` | P2-1 |
| S1574 | Platform path | `sh/test-check-gates.sh` (a job running `gh` without `GH_TOKEN`), `G-GR-WORKFLOWS` (`actions: read`) | drop `actions: read` | P2-2 |
| S1575 | Real path | `sh/test-pre-commit.sh` (a staged violation; `git commit PATH`) | read the repository's index instead of `GIT_INDEX_FILE` | P1-8 |
| S1576 | Side effects | `sh/test-pre-commit.sh` (nothing left; index and status unchanged) | run `git status` with the repository's index while the copy is checked out | P1-8 |
| S1577 | Real path | `sh/test-pre-push.sh`, `G-GR-WORKFLOWS` | drop `G-REPO-NO-THIRD-PARTY` from the hook | P1-8 |
| S1578 | Cost | `G-GR-LINT-TIME` | add a `sleep 1` to a lint goal | P1-8 |
| S1579 | Cost | `sh/test-goals.sh` (slow fake lint), `G-GR-CI` (`agents`) | let the goal pass on any time | P2-1 |
| S1580 | Normal | `sh/test-goals.sh` (`G-VOCAB-FROZEN`), `G-GR-VOCAB` | change one byte of `spec/vocab/units.yaml` | P1-4 |
| S1581 | Data completeness | `G-GR-VOCAB` (the top folders of the manifest are the nine) | leave `tools/fct/` out of the manifest | P1-4 |
| S1582 | Normal | `sh/test-goals.sh` (`Ran` one less; `Ran 0`; one skip more), `G-GR-CI` (`checks`) | drop the skip comparison | P1-4 |
| S1583 | No-effect condition | `G-GR-VOCAB` (workbook readers) | keep `fct_source` | P1-4 |
| S1584 | Docs match | `G-GR-DOCS` (`frozen` in `spec/README.md`) | leave `spec/README.md` as is | P2-4 |
| S1585 | Normal | `sh/test-check-english.sh` (Japanese in an English file; a binary file), `G-GR-ENGLISH` | read only `$DOCS` again | P1-7 |
| S1586 | Data completeness | `sh/test-check-english.sh` (unknown reason), `G-GR-ENGLISH` | accept any reason | P1-7 |
| S1587 | Data completeness | `sh/test-check-english.sh` (a stale pathspec), `G-GR-ENGLISH` | compare pathspecs as text instead of with `git ls-files` | P1-7 |
| S1588 | No-effect condition | `sh/test-check-english.sh` (a glob pathspec that matches a README), `G-GR-ENGLISH` | compare pathspecs as text instead of with `git ls-files` | P1-7 |
| S1589 | Docs match | `G-GR-ENGLISH` (`--prose` on `docs/concept.md`) | leave one Japanese comment in an indented fence | P1-7 |
| S1590 | Layer separation | `sh/test-goals.sh` (a match in a CLI source file), `G-GR-SEPARATE` | grep only `core/src` | P1-6 |
| S1591 | Normal | `sh/test-goals.sh` (a new match), `G-GR-SEPARATE` | accept any match in an excepted file | P1-6 |
| S1592 | Boundary | `sh/test-goals.sh` (stale and duplicated exceptions) | skip the stale check | P1-6 |
| S1593 | Data completeness | `sh/test-goals.sh` (a line without a plan), `G-GR-SEPARATE` | move the format check out of the goal | P1-6 |
| S1594 | No-effect condition | `sh/test-goals.sh` (`stdlib` data) | drop the `stdlib` check | P1-6 |
| S1595 | Docs match | `sh/test-goals.sh` (`G-DOCS-STRUCTURE`: a job named only as a common word; a job without its class), `G-GR-DOCS` | go back to `grep -w` | P1-6 |
| S1596 | Docs match | `G-GR-DOCS` (`linux CI job` gone; no `*-end` in `ci.yml`) | keep the comment of `ci.yml` that names `*-end` | P2-4 |
| S1597 | Real path | `G-GR-CI` (`checks` runs both goals; CI only, D243) | remove node from `checks` | P2-3 |
| S1598 | Docs match | `G-GR-DOCS` (`CLAUDE.md`), `G-REPO-RULESYNC` in `G-GR-CI` (`agents`) | edit only `.rulesync/rules/overview.md` | P0-3 |
| S1599 | Side effects | `G-GR-UNCHANGED` | change one byte of `core/src/sema.c` | P1-9 |
| S1600 | Side effects | `G-GR-SCOPE` | change `README.md` | P1-9 |
| S1601 | Side effects | P2-7 done condition (the three files gone) | keep `scripts/retired-tests.txt` | P2-7 |
| S1602 | Time and order | `sh/test-check-gates.sh` (`G-CORE-BUILD` not first) | let `lists` ignore the order of a job | P2-1 |
| S1603 | Real path | `sh/test-goals.sh` (`ci_job_run` with runs of `agents.yml` and `release.yml` only), `G-GR-CI` (`G-REPO-RULESYNC` read from CI) | ask only for runs of `ci.yml` | P2-2 |
| S1604 | No-effect condition | `sh/test-check-estimates-layer.sh` (no `--since`; a `--since` that `git diff` cannot resolve) | return an empty set when `git diff` fails | P1-4 |
| S1605 | Data completeness | `G-GR-GATES` (`G-REPO-NO-PLAN-DEPS` reads the self-tests) | keep the plan path in the self-test | P1-4 |
| S1606 | Boundary | `sh/test-check-commit-separation.sh` (a range from zeros; an unreachable commit) | fail on an unusable range | P1-3 |
| S1607 | Side effects | `G-GR-WORKFLOWS` (no `emulator.log` outside `out/`), `G-GR-CI` (`android` with its clean-tree step) | write the log at the top of the tree again | P2-1 |
| S1608 | Real path | `sh/test-check-gates.sh` (`workflows`: a `@wasm` self-test without its step) | check only the `gate` job | P2-1 |
| S1609 | Platform path | `sh/test-check-gates.sh` (`workflows`: a `run-id`) | allow `run-id` in `platforms` | P2-1 |
| S1610 | Normal | `sh/test-check-english.sh` (`--prose`: an indented fence, a tilde fence, a comment inside a fence) | match fences only at the start of a line | P1-7 |

Coverage check (run after P0 and in P2-5): the commands of `G-GR-COVERAGE`.

**Audit of the plan.** An independent audit read the plan on 2026-12-05 and gave 38 findings; the plan was changed for each, except as listed.

- Coverage audit (plan review): 38 findings, 37 taken
- Not taken: #31 (an `empty-input` case could expect success and still pass the name check of S1550). Reading the direction of each case's expectation needs a shared helper that the 60 self-tests do not have; rewriting them all is outside this plan. Instead P1-5 records, for each `empty-input` case it adds, a mutation check that makes the checker pass on empty input and sees the case fail (§9).

---

## 6. Phases and tasks

Status is reported per phase and per kind of check. Example: "Phase 1: the self-tests of this plan pass locally; the lint goals pass in the hook. CI: not pushed."

Each task commits the self-test of its checker before the checker (D217), and records in §9 that the self-test failed before the checker and the mutation checks of its rows. A lint goal joins `scripts/lint.txt` only in a commit where it passes, since the pre-commit hook runs it.

### Phase 0 — Decisions and preparation (no change to the gates)

- **P0-1** Decide D216–D246 with the user and write the decisions into this file. Done when: `G-GR-DECISIONS` gives 31, 0, 31.
- **P0-2** Start. Precondition: the user asked to start; `git status --short` is empty; `git merge-base --is-ancestor ceaac5e HEAD` exits 0. Set the tag `gr-start`. Record in §9: the goals that pass here and those that fail, with the reason (tool or real); three runs of `scripts/goals.sh --lint` and the budget of D237; the files with Japanese characters; the runnable scripts that D226 names; the hits of a first version of the plan check of D223 (a `git grep` over `scripts/goals.sh`, the scripts it calls and the self-tests); the `want_re` patterns whose first count can be 0, each with its goal. Done when: `git tag -l gr-start` prints `gr-start`; `grep -c '^- P0-2 record:' plans/ozen-gates-repair.md` gives 1; the record names 94 goals.
- **P0-3** Goals. Turn the §5 code block into `goal_G_GR_*`, with `LINT_BUDGET_MS` from P0-2; write `scripts/plan-goals.txt` with the `G-GR-*` goals; add this plan to the list of plans in `.rulesync/rules/overview.md`, change "Every plan below has ended" to say that this plan is in progress, and copy the change into the generated files by hand (D240). Done when: `scripts/goals.sh --list` lists every `G-GR-*` of §5.1; `G-GR-DECISIONS`, `G-GR-COVERAGE` and `G-GR-SCOPE` pass; `grep -c 'ozen-gates-repair' CLAUDE.md AGENTS.md .cursor/rules/overview.mdc .github/copilot-instructions.md` gives 1 for each; `scripts/goals.sh --lint` exits 0.

### Phase 1 — The checks (tracked files and local runs)

- **P1-1** `scripts/check-gates.py` with the subcommands `lists`, `nonempty`, `need`, `plans` and `workflows`, reading `scripts/goals.sh`, the gate lists, `scripts/selftests.txt` and the workflows with the standard library only; its self-test. It joins no goal yet. Done when: `sh/test-check-gates.sh` ends with `<n> cases, 0 failed`; the line of `G-GR-TEST-FIRST` for `scripts/check-gates.py` passes (its pair alone); `scripts/selftests.txt` lists it; the mutations of its rows are recorded.
- **P1-2** `scripts/goals.sh`: `need`, `need_py` and `want_grep0`; the zero passes of S1520–S1529 fixed and `need` declarations added in every goal that stays (D245); `scripts/zero-count-exceptions.txt`; `scripts/check-pure.sh` checks its libraries; the goals `G-REPO-GATES-NONEMPTY` and `G-REPO-GATES-NEED`, not yet in `scripts/lint.txt`. Done when: the cases of P1-2 in `sh/test-goals.sh` and `sh/test-check-pure.sh` pass; `G-GR-INTERIM` gives 0; `scripts/goals.sh --lint` exits 0; mutations recorded.
- **P1-3** History: `scripts/check-commit-separation.sh` with `--staged`, a push range, the unusable range of S1606 and the rules file; `scripts/separation-rules.txt`; `scripts/check-red-first.sh` with the build failure (status 2) and `--since-success`; `G-REPO-SEPARATION` and `G-REPO-RED-FIRST` without `RF`, `MIX` and `R`. Done when: `sh/test-check-commit-separation.sh` and `sh/test-check-red-first.sh` end with `<n> cases, 0 failed`; with a change staged, `.githooks/pre-commit` exits 0; mutations recorded.
- **P1-4** No plans, and the vocabulary: remove `R`, `PLAN`, `RF` and `MIX` from `scripts/goals.sh`; `scripts/check-estimates-layer.py` without a default `--since` (S1604); `scripts/test-check-record-origins.sh` with its own lists file (S1605); `G-REND-TESTS` counts the tests (D230); `G-VOCAB-FROZEN` with `scripts/vocab-frozen.txt` and the merged `G-VOCAB-CHECK` (D231); remove `G-VOCAB-LISTS-COPY` with `scripts/check-lists-copy.py` and its self-test, `fct_source`, and the other `G-VOCAB-*`; `scripts/plan-deps-exceptions.txt` with the two `text` lines; the lint goals `G-REPO-NO-PLAN-DEPS` and `G-VOCAB-FROZEN`. Done when: `G-GR-VOCAB` passes; `G-REPO-NO-PLAN-DEPS` passes and is in `scripts/lint.txt`; the cases of P1-4 pass; mutations recorded.
- **P1-5** Self-tests: `scripts/check-selftests.sh` with the rule of D226 and `scripts/selftest-exceptions.txt`; an `empty-input` case in every self-test or an exception; self-tests for `concat-std.sh`, `golden-entries.sh` and `fuzz-core.sh` (with `--judge` and the seed count of D235); the lint goal `G-REPO-SELFTEST-COVERAGE`. For each `empty-input` case added, §9 records one mutation check: its checker made to pass on empty input, and the case failing. Done when: the tests of P1-5 end with `<n> cases, 0 failed`; `G-REPO-SELFTEST-COVERAGE` passes and is in `scripts/lint.txt`; mutations recorded.
- **P1-6** Other goals: `G-REND-OUTPUTS` (D229) replacing three goals; `G-DOCS-SITE` without the network checks; `G-DOCS-STRUCTURE` with job names in backticks and their class (S1595); `G-API-ESTIMATES-LAYER` and `G-EST-ORACLE` without their self-tests; `G-CORE-OOM` at every depth; `G-CORE-ESTIMATES-SEPARATE` widened with `scripts/estimates-separate-exceptions.txt` and its format check (D233); then `G-REPO-GATES-NONEMPTY` and `G-REPO-GATES-NEED` join `scripts/lint.txt` (D245). Done when: `G-GR-SEPARATE` passes; `G-REPO-GATES-NONEMPTY` and `G-REPO-GATES-NEED` pass and are in `scripts/lint.txt`; the cases of P1-6 pass; mutations recorded.
- **P1-7** English: `scripts/check-english.sh` (with `--prose`) and its self-test; `scripts/japanese-allowed.txt` from the record of P0-2, each file with a reason or translated; the prose and comments of `docs/concept.md` translated (D232); `G-DOCS-ENGLISH` runs the script. Done when: `G-GR-ENGLISH` passes; `sh/test-check-english.sh` ends with `<n> cases, 0 failed`; mutations recorded.
- **P1-8** Hooks: the pre-commit hook on a copy of the index it is given (D225); the pre-push hook with `G-REPO-NO-THIRD-PARTY`. Done when: `sh/test-pre-commit.sh` and `sh/test-pre-push.sh` end with `<n> cases, 0 failed`; `G-GR-LINT-TIME` passes; mutations recorded.
- **P1-9** Gate: run every `G-GR-*` that does not need CI and every lint goal; record in §9. Done when: `G-GR-SELFTESTS`, `G-GR-TEST-FIRST`, `G-GR-VOCAB`, `G-GR-ENGLISH`, `G-GR-SEPARATE`, `G-GR-LINT-TIME`, `G-GR-UNCHANGED` and `G-GR-SCOPE` pass, and `scripts/goals.sh --lint` exits 0.

### Phase 2 — CI, documents and the end

- **P2-1** The lists and every job: `ci/jobs.txt` with three fields and its readers; every goal placed in `scripts/lint.txt` or `ci/goals.txt` as §4.2 says, `G-CORE-BUILD` first in its job; `G-PLAT-CI` removed; the placement and workflow checks (`check-gates.py lists` and `workflows`) in `G-REPO-SETUP`; `ci.yml`: triggers without `*-end`, `paths-ignore` with `plans/**` only, the push-class jobs `linux` (no lint, `digest-linux`), `checks`, `wasm`, `determinism`, `gate` and `tools`, the schedule-class jobs `fuzz`, `ios`, `android` (emulator log under `out/`) and `platforms` with the `if:` of S1514, each with its `--job` step and artifact; `release.yml`'s `publish` running `--job publish`; `agents.yml` with the lint and its push range, `--job agents`, `fetch-depth: 0` and `G-REPO-LINT-BUDGET`; `scripts/check-clean-tree.sh` as the last step of every job, `out/` in `.gitignore`; `G-REPO-WORKFLOWS` for the new shape. Done when: `G-GR-PLACED` and `G-GR-GATES` pass; `sh/test-check-clean-tree.sh` ends with `<n> cases, 0 failed`; mutations recorded.
- **P2-2** The rest of the CI: the `schedule:` trigger and the concurrency group; `fuzz` at 600 s with `timeout-minutes: 90`; the artifact mode of `G-PLAT-IOS`, `G-PLAT-ANDROID` and `G-REPO-TOOLS-CI`; `ci_job_run` by the workflow of `ci/jobs.txt` (D244); `scripts/check-schedule-age.sh` in `agents.yml`; `GH_TOKEN` and `actions: read`. Done when: `G-GR-WORKFLOWS` gives the values of its code block; `sh/test-check-schedule-age.sh` ends with `<n> cases, 0 failed`; the cases of P2-2 in `sh/test-goals.sh` pass; mutations recorded.
- **P2-3** First CI runs. Ask the user before the push (D217); run `G-REPO-NOREPLY`; push; start `gh workflow run ci.yml --ref main`; read the runs. Record in §9 the time of each job from `gh run view <id> --json jobs --jq '.jobs[] | [.name, .startedAt, .completedAt] | @tsv'`; if `checks` took longer than `linux`, split it (D219) and run again after asking. If `G-DOCS-EXAMPLES` or `G-DOCS-SITE` fails with node present, the mismatch is real: report it to the user before any document changes. When a job fails, the task stops; §9 records the cause and the user's answer before the next push. Done when: `G-GR-CI` passes.
- **P2-4** Documents: `CONTRIBUTING.md` (the gate lists, `scripts/plan-goals.txt`, each job in backticks with its class, the schedule and its warning, `--local`), the header of `scripts/lint.txt`, the comment of `ci.yml`, `spec/README.md`. Done when: `G-GR-DOCS` passes; `scripts/goals.sh --lint` exits 0.
- **P2-5** Coverage audit: compare §9's facts with the S items and the tables of §4.2 and §4.3; judge each §8 item again; ask an independent subagent the audit question of the verifiable-plan method with the sources of the tests; add tests or write the reason. Write the mutation records of D243 for the rows that only CI decides. Done when: `G-GR-COVERAGE` gives empty, 102 (or the new count, with the change recorded in §9) and 0; `G-GR-PLAN-TESTS` passes; `G-GR-AUDIT` passes.
- **P2-6** Final gate and hand-over: ask the user before the push; push; start a hand run; run every goal; record the result in §9; present §8. Done when: every `G-GR-*` passes, `G-GR-ALL` included, and §9 has the record.
- **P2-7** End of the plan (D241, `CLAUDE.md`): record the mutation check of S1601; remove every `goal_G_GR_*` and the variables `GR`, `PLAN_GR` and `LINT_BUDGET_MS`, `scripts/check-plan-tests.sh`, its self-test and `scripts/retired-tests.txt` (D239); leave `scripts/plan-goals.txt` with its header only; say in `.rulesync/rules/overview.md` that this plan has ended and copy it into the generated files (D240); record the change in §9; ask the user before the push. Done when: `grep -cE '^goal_G_GR_|^(GR|PLAN_GR|LINT_BUDGET_MS)=' scripts/goals.sh` gives 0; `grep -c '^G-' scripts/plan-goals.txt` gives 0; `test -e scripts/check-plan-tests.sh || test -e scripts/test-check-plan-tests.sh || test -e scripts/retired-tests.txt` exits 1; `scripts/goals.sh --list | wc -l` gives 86; `G-REPO-SETUP`, `G-REPO-NO-PLAN-DEPS` and `G-REPO-SELFTEST-COVERAGE` pass; `grep -c 'Every plan below has ended' CLAUDE.md` gives 1; `grep -c '^- Retired goals' plans/ozen-gates-repair.md` gives 1; `grep -c '^- Mutation check: .*S1601' plans/ozen-gates-repair.md` gives 1; after the push, `scripts/goals.sh G-REPO-RULESYNC` passes (read from the `agents` run, D244).

---

## 7. Dependencies between tasks

- P0-1 → P0-2 → P0-3 → Phase 1.
- P1-1 comes first: P1-2, P1-4 and P2-1 wire its subcommands into goals.
- P1-2 before P1-3 to P1-6: they use `need` and `want_grep0`.
- P1-3 before P1-4: `R`, `RF` and `MIX` can go only after the history checks stop reading them.
- P1-5, P1-6, P1-7 and P1-8 are independent of one another once P1-2 is done; they touch different goals of `scripts/goals.sh`, so they run one after another.
- P1-4 and P1-6 before the zero-count and tool checks join the lint at the end of P1-6 (D245).
- P2-1 needs Phase 1 (the goals it places must pass where they go) and places every goal and every job, so `G-GR-PLACED` and `G-GR-GATES` pass at its end; P2-2 needs P2-1; P2-3 needs P2-2 and the user's answer about the push.
- P2-4 can start after P2-2; P2-5, P2-6 and P2-7 come last, in this order.
- The mutation records of the rows whose main task is P2-7 (S1601) are written in P2-7, before `scripts/check-plan-tests.sh` goes; `G-GR-PLAN-TESTS` in P2-5 counts the rows without them.

---

## 8. Checks handed to the user

- Each push — Reason a command cannot decide: a push publishes, which the user decides (D217).
- Whether the added CI time is acceptable (P2-3 measures it by command; about 23 runner minutes per push and a weekly run of about an hour are expected) — Reason a command cannot decide: the measurement is a fact, but its acceptance is a judgment of cost.
- Whether the translated prose and comments of `docs/concept.md` read as the Japanese did — Reason a command cannot decide: whether a translation keeps the meaning is a judgment of a reader.
- Whether the warning of a stalled schedule is noticed where the user looks — Reason a command cannot decide: it depends on how the user reads GitHub's notices.
- Whether the first scheduled run of `ci.yml` (Monday 2026-12-07, 03:17 UTC) starts and succeeds, so that the trigger fires and the concurrency group lets it finish (S1557, D246) — Reason a command cannot decide: the plan ends before it, by the user's choice; if no scheduled run comes, the warning of `scripts/check-schedule-age.sh` in the `agents` job shows it.

---

## 9. Facts to record during the work

- P0-2: one line `- P0-2 record: <commit of gr-start>, <n> goals`, then the goals that pass and fail here, each failure with its cause; the three lint times and the budget of D237; the files with Japanese characters; the runnable scripts of D226; the hits of the first plan check (D223); the `want_re` patterns whose first count can be 0.
- Each task: that the self-test failed before its checker was committed (`G-GR-TEST-FIRST` checks the order).
- Each task: mutation checks, one line each: `- Mutation check: <test> — <S item>, <way to break>: <how it failed>. Restored: pass`. For the rows that only CI decides, D243.
- P1-5: for each `empty-input` case added, a mutation check that makes its checker pass on empty input.
- P1-7: each file with Japanese and its reason or its translation; the Japanese lines left in `docs/concept.md` (inside examples).
- P2-1 to P2-3: the job times of each run (the command of P2-3); whether `checks` was split.
- P2-3: the result of `G-DOCS-EXAMPLES` and `G-DOCS-SITE` in CI, and the user's answer if they failed.
- P2-5: `- Coverage audit: <k> findings, <m> taken`, and each finding not taken with its reason.
- P1-9, P2-6: the gate results.
- P2-7: `- Retired goals: <date>, <commit>`, then the goals removed.
- To confirm in P1-1: that the workflows can be read with regular expressions for the checks of S1512–S1515 (jobs at two spaces, `if:` and `runs:` at four); if not, the check moves to `G-REPO-WORKFLOWS` (pyyaml, `checks`) and the change is told to the user.
- To confirm in P1-3: that `gh run list --workflow ci.yml --branch main --status success --json headSha` works with the token of a job in `checks`; if not, `G-REPO-RED-FIRST` takes `github.event.before` and the gap is recorded.
- To confirm in P1-5: how many scripts get `empty-input` cases and how many exceptions; the frozen self-tests of `tools/vocabcheck/` and `tools/fct/` are `frozen` exceptions.
- To confirm in P2-1: that `ci.yml` without `permissions:` gives the token read access to actions; S1574 sets it either way.
- To confirm in P2-1: where each job writes in the working tree (`git status --porcelain` before the clean-tree step), beyond the emulator log of §3, F36.

### Records

- P0-2 record: c60c40a, 94 goals (the tag `gr-start` set on 2026-12-06 on `c60c40a`, which contains `ceaac5e` and the commit of this file; each goal run with `scripts/goals.sh --local GOAL` on this machine, which has no `cmake`, `node`, `npx`, pyyaml, jsonschema or openpyxl, and only `build/core-gcc-release/ozen`, built by hand).
  - Pass here (55): `G-API-HEADER`, `G-API-IR-INVARIANT`, `G-API-SARIF`, `G-BUNDLE-STABLE`, `G-CORE-ARENA-ACCESS`, `G-CORE-C23-SUBSET`, `G-CORE-CURRENT-SYNTAX`, `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, `G-CORE-ESTIMATES-SEPARATE`, `G-CORE-GRAMMAR`, `G-CORE-LANG-ITEMS`, `G-CORE-LIMIT-PAIRS`, `G-CORE-NOFLOAT`, `G-CORE-NOINT128`, `G-CORE-PROPS`, `G-CORE-PURE`, `G-CORE-STD-EMBED`, `G-DOCS-EMPTY-PARENS`, `G-DOCS-ENGLISH`, `G-DOCS-LINKS`, `G-DOCS-REFERENCE`, `G-DOCS-STRUCTURE`, `G-EST-ORACLE`, `G-PLAT-ANDROID`, `G-PLAT-CI`, `G-PLAT-IOS`, `G-REND-HTML`, `G-REND-SELFCONTAINED`, `G-REND-VENDOR`, `G-REPO-AGENT-SETTINGS`, `G-REPO-CLAUDEMD`, `G-REPO-LICENSE-TEXT`, `G-REPO-NOREPLY`, `G-REPO-NOTICE`, `G-REPO-NO-OLD-FORMS`, `G-REPO-NO-THIRD-PARTY`, `G-REPO-README-LICENSE`, `G-REPO-RED-FIRST`, `G-REPO-SEPARATION`, `G-REPO-SETUP`, `G-REPO-SPDX`, `G-REPO-TEST-NAMES`, `G-REPO-TOOLS-CI`, `G-REPO-VERSION`, `G-SAMPLE-STD-ONLY`, `G-SAMPLE-UNUSED`, `G-SCHED-CHECK`, `G-STD-CHECK`, `G-STD-PREHEAT`, `G-STD-PROVENANCE`, `G-STD-STATIC`, `G-TYPE-SEVERITY-TABLE`, `G-VOCAB-EXPECT-INDEPENDENT`, `G-VOCAB-READONLY`. Among them `G-CORE-PURE` and `G-REND-HTML` pass without their inputs (§3, F10, F11), `G-REPO-RED-FIRST` counts every failed build red (F17), and `G-PLAT-ANDROID`, `G-PLAT-IOS`, `G-PLAT-CI` and `G-REPO-TOOLS-CI` pass by reading the artifacts of run `47473096900` with `gh`.
  - Fail here, tool (37): `G-API-ESTIMATES-LAYER`, `G-API-FORMATS`, `G-API-SCHEMA`, `G-SAMPLE-CHECK`, `G-STD-LISTS`, `G-STD-SOURCES`, `G-REPO-WORKFLOWS`, `G-VOCAB-LISTS-COPY`, `G-VOCAB-PRIORWORK`, `G-VOCAB-SOURCES` (pyyaml); `G-VOCAB-CHECK`, `G-VOCAB-LISTS`, `G-VOCAB-SAMPLE`, `G-VOCAB-SCHEMA`, `G-VOCAB-TESTS` (jsonschema); `G-VOCAB-FCT`, `G-VOCAB-FCT-STABLE` (openpyxl and the workbook); `G-REND-PHRASES-RENDER`, `G-REND-TESTS`, `G-STD-PHRASES`, `G-REND-BROWSER-SAFE`, `G-DOCS-EXAMPLES`, `G-DOCS-SITE` (node; every mismatch is an `ozen render` line, F28); `G-REPO-RULESYNC` (npx); `G-CLI-TESTS` (6 of 55 cases: `cmake` in `init-rebuild`, node in five `render` cases); `G-CORE-BUILD`, `G-CORE-FUZZ`, `G-CORE-UNIT`, `G-CORE-FLAGS`, `G-CORE-OOM`, `G-CORE-NOGLOBAL`, `G-CORE-GOLDEN`, `G-CORE-DETERMINISM`, `G-API-EXPORTS`, `G-PLAT-LINUX`, `G-REPO-TOOLS` (`cmake` and the configurations it builds; the versions differ from `toolchain.txt`); `G-PLAT-WASM` (node, emcc). `G-REPO-SELFTESTS` fails 14 of 60 self-tests for want of node, pyyaml, jsonschema or openpyxl.
  - Fail here, real (2): `G-REPO-RELEASE-PUBLISHED` (`v0.3.0` is not published, §3, F33; out of scope); `G-VOCAB-TESTS` also wants `Ran` = 17 from the roadmap (F21).
  - Lint times (`scripts/goals.sh --lint`, exit 0 each): 6283, 6012 and 5863 ms; median 6012 ms; budget of D237: 6012 + 1000 = 7012 ms, rounded up to the next 0.5 s: `LINT_BUDGET_MS=7500`.
  - Files with Japanese characters (D232's definition, `git grep -I`): 102 text files, and the binary `site/og.png`. `NOTICE`; `bindings/inputs/utf8.ozen`; `core/tests/severity-examples.txt`; `data/mext-fct-2023/README.md`, `refuse.csv`; `docs/concept.md`; `phrases/ja.ftl`; `plans/` (11: the eight English plans and the three Japanese ones); `renderers/` (42: `lib/recipe.mjs`, `tools/test-phrases-check.sh`, `test/expected/recipe-text.ja.txt` and 39 `test/*.test.mjs`); `samples/*/phrases/ja.ftl` (11); `scripts/check-site-examples.py`, `goals.sh`, `plan-labels.tsv`, `test-check-lists-copy.sh`, `test-check-plan-tests.sh`, `test-check-site-examples.sh`; `site/index.html`; `spec/` (5: `fixtures/vocab-ng/fct-unknown-food/refuse.csv`, two `fixtures/vocab-ng/*/vocab/sources.yaml`, `sources/search-log.yaml`, `vocab/sources.yaml`); `stdlib/sources.ozen`; `tests/` (16: five `cli/*.sh`, eleven goldens); `tools/fct/extract.py`, `tools/fct/test_extract.py`.
  - Runnable scripts of D226: 85; 60 are lines of `scripts/selftests.txt`, 25 are not: `bindings/android/adb-run.sh`, `bindings/apple/sim-run.sh`, `bindings/wasm/node-run.mjs`, `bindings/wasm/ozen.mjs`, `renderers/tools/browser-cases.mjs`, `browser-run.mjs`, `bundle.mjs`, `render-all.mjs`, `scripts/build-core.sh`, `build-wasm.sh`, `concat-std.sh`, `fuzz-core.sh`, `golden-entries.sh`, the ten files of `tests/props/`, `tools/std-from-vocab/convert.py`, `tools/stdcheck/common.py`, `tools/vocabcheck/qty.py`.
  - First plan check (D223; `scripts/check-gates.py plans` of P1-1, run before it was committed): `R` in `G-REPO-RED-FIRST` and `G-VOCAB-EXPECT-INDEPENDENT`; `RF` and `MIX` in `G-REPO-SEPARATION`; `PLAN` in `G-REND-TESTS`, `G-VOCAB-LISTS-COPY`, `G-VOCAB-SAMPLE`, `G-VOCAB-TESTS`; `plans/` in `G-REPO-README-LICENSE` and `G-DOCS-STRUCTURE` (text); `es-start` in `scripts/check-estimates-layer.py` and `scripts/test-check-estimates-layer.sh` (through `G-API-ESTIMATES-LAYER` and `G-REPO-SELFTESTS`); `plans/` in `scripts/test-check-record-origins.sh`; the tags `skip-start` and `skip-end` that `scripts/test-check-commit-separation.sh` makes for its excluded range.
  - `want_re` patterns whose first count is `[0-9]+` (27 in 25 goals): `G-API-ESTIMATES-LAYER` (samples), `G-API-SCHEMA` (record-origins), `G-CORE-C23-SUBSET` (c23), `G-CORE-DIAG-REGISTRY` (diag), `G-CORE-FLAGS` (flags), `G-CORE-GRAMMAR`, `G-CORE-NOGLOBAL`, `G-CORE-OOM`, `G-DOCS-EMPTY-PARENS`, `G-EST-ORACLE`, `G-REND-HTML`, `G-REPO-SELFTESTS`, `G-REPO-SPDX`, `G-REPO-TEST-NAMES` (names, empty parens), `G-REPO-TOOLS`, `G-STD-LISTS`, `G-STD-PHRASES`, `G-STD-PROVENANCE`, `G-STD-STATIC`, `G-TYPE-SEVERITY-TABLE`, `G-VOCAB-FCT`, `G-VOCAB-LISTS`, `G-VOCAB-LISTS-COPY`, `G-VOCAB-PRIORWORK`, `G-VOCAB-SAMPLE`, `G-VOCAB-SOURCES`. And eight `git grep | wc -l` against 0 outside a helper (§3, F13): `G-CORE-ARENA-ACCESS`, `G-CORE-ESTIMATES-SEPARATE`, `G-CORE-NOINT128`, `G-REND-BROWSER-SAFE`, `G-REPO-NO-OLD-FORMS`, `G-REPO-NO-THIRD-PARTY`, `G-REPO-NOREPLY`, `G-SAMPLE-STD-ONLY`.
- Change of scope (P1-1, 2026-12-06): `scripts/need-exceptions.txt` (`GOAL<TAB>TOOL<TAB>REASON`) joins §4.16. `scripts/check-gates.py need` reads the scripts that a goal calls, and some of them name tools that the goal never runs: `scripts/check-tools.sh` holds the version probe of every platform's tools (`emcc`, `java`, `google-chrome`, `xcodebuild`) and runs only those of `toolchain.txt` for its host. A static check cannot tell the two apart, so such a tool is a line of this list with its reason; a line that excuses no finding fails, as in the other lists (R12). The self-tests that write a fake of a tool (a file named after it, put on `PATH`) do not need the real one, and the check reads that from the self-test.
- P1-1 (2026-12-06): `scripts/test-check-gates.sh` committed in `c1747aa`, before `scripts/check-gates.py` (`a593002`); run without the checker it gave `test-check-gates: 59 cases, 59 failed`. With the checker: `59 cases, 0 failed`.
- Confirmed in P1-1: the workflows can be read with regular expressions (jobs at two spaces, `if:` at four, steps at six); `check-gates.py lists` reads the seven jobs of `ci.yml` and `agents.yml` at `gr-start`.
- Mutation check: sh/test-check-gates.sh — S1509, let `lists` accept a goal in two lists: `two-lists` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1510, skip the existence check of the plan file: `plan-file-missing` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1511, read only `ci/goals.txt` (no lookup of its jobs in `ci/jobs.txt`): `job-not-in-jobs` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1512, accept any class word: `jobs-unknown-class` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1514, accept a push-class job in any workflow: `push-job-without-push` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1515, read the jobs of `ci.yml` only: `agents-job-unlisted` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1523 (found while writing P1-1), stop the search for `| wc -l` at the first `|`, as the first version did and so missed five of the eight goals of §3, F13: `bare-grep-count` (a pattern with `|`) failed. Restored: pass
- P1-2 (2026-12-06): the cases of `scripts/test-goals.sh` and `scripts/test-check-pure.sh` committed in `40f784c` and failing there (`test-goals: 41 cases, 11 failed`; `test-check-pure: 6 cases, 3 failed`), before `scripts/check-pure.sh` (`e073000`) and `scripts/goals.sh` (`8286156`). Two changes of `scripts/check-gates.py` found while declaring the tools, each with its case first: a tool in Python or JavaScript counts only where it is called (`ff751d3`, then `8f83eb7`), and a tool named after `=` or `:-` counts (`9284281`, then `a92140c`). After P1-2: `G-GR-INTERIM` passes (0 findings outside the 17 `merge` and `removed` rows); `scripts/goals.sh --lint` exits 0; `scripts/zero-count-exceptions.txt` holds no line, since every count of a goal that stays starts at 1; `scripts/need-exceptions.txt` holds 9 lines (`G-REPO-TOOLS` and `G-REPO-SELFTESTS`: `emcc`, `java`, `google-chrome`, `xcodebuild`; `G-CORE-C23-SUBSET`: `emcc`). `G-CORE-PURE` now fails here, where the two libraries are missing.
- Difference from the spec (P1-2): S1522 says `git grep` exits 2 on a broken pattern; it exits 128 (`fatal: ... ( または \( が不一致です`, git on this machine). `want_grep0` passes only when `git grep` exits 1, as S1522 wants, so it fails on 128 as on 2; the mutation of the row treats 128 as 0 matches.
- Mutation check: sh/test-check-gates.sh — S1520, let `nonempty` accept `[0-9]+`: `zero-first-count` and `zero-first-count-excepted` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1521, check only that the pathspecs together match a file: `grep0-unmatched-pathspec` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1522, treat the exit of a broken pattern (128) as 0 matches: `grep0-broken-pattern` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1523, skip multi-line statements: `bare-grep-count` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1524, drop the `n >= 1` check of `G-CORE-GOLDEN`: `golden-empty` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1525, compare only the two counts (`[0-9]+ files checked` again): `spdx-empty` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1526, go back to `[0-9]+ sources`: `empty-parens-short` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1527, keep `[0-9]+` in the names count: `names-empty` failed. Restored: pass
- Mutation check: sh/test-check-pure.sh — S1528, drop the existence check of the libraries: `missing-library` and `library-without-symbols` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1529, go back to `tests/golden/*/*.ozen`: `oom-every-depth` failed (the first version of the case did not decide it: its fake counted whatever it was given; `5469a9e` makes the fake fail without the nested input). Restored: pass
- Mutation check: sh/test-goals.sh — S1533, run the other checks after a failed `need` (`need node` without `|| return` in `G-STD-PHRASES`): `need-tool-missing` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1534, make `need_py` a no-op: `need-module-missing` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1535, skip the commands of `scripts/selftests.txt`: `selftest-tool-undeclared` and `plan-path-in-selftest` failed. Restored: pass
- P1-3 (2026-12-06): `scripts/test-check-commit-separation.sh` committed in `349feb0` and failing there (`21 cases, 21 failed`), before `scripts/check-commit-separation.sh` (`dfba351`); `scripts/test-check-red-first.sh` committed in `001319d` and failing there (`12 cases, 12 failed`), before `scripts/check-red-first.sh` (`a495f8a`). The separation check picks its mode itself when it gets no argument (the staged files when the index differs from `HEAD`, else `OZEN_PUSH_RANGE`, else `HEAD`), so its self-test covers S1541–S1543; the goal passes no mode. For the staged files, `e` counts the files with expectations and `mixed` is 0 or 1. `G-VOCAB-EXPECT-INDEPENDENT` was removed in `dfba351` rather than in P1-4, since its pair moved to `scripts/separation-rules.txt` there (S1540) and its old call no longer matched the checker. With the change of `dfba351` staged, `.githooks/pre-commit` exited 0 (`separation: staged: 3 files, 0 with expectations, 0 mixed`). `G-REPO-RED-FIRST` declares `node gh cmake` and fails here on `node` and `cmake`.
- Confirmed in P1-3, in part: `gh run list --workflow ci.yml --branch main --status success --json headSha` works here with the user's token (newest head `ceaac5e`). The token of a job in `checks` is confirmed at the first run of P2-3.
- Mutation check: sh/test-check-commit-separation.sh — S1540, read only the first pair: `second-pair-mixed` and `pairs-not-crossed` failed. Restored: pass
- Mutation check: sh/test-check-commit-separation.sh — S1541, read the working tree (`git diff HEAD`) instead of the index: `staged-ignores-the-working-tree` failed. Restored: pass. The part of `sh/test-pre-commit.sh` comes with its index copy in P1-8 (S1575).
- Mutation check: sh/test-check-commit-separation.sh — S1542, ignore `OZEN_PUSH_RANGE`: `auto-push-range` failed. Restored: pass
- Mutation check: sh/test-check-commit-separation.sh — S1543, read the whole history for `HEAD`: `head-alone`, `head-mixed` and `auto-head` failed. Restored: pass
- Mutation check: sh/test-check-commit-separation.sh — S1544, pass with `n` = 0 for the staged files: `empty-input` failed; for a range: `empty-range` failed. Restored: pass
- Mutation check: sh/test-check-commit-separation.sh — S1606, fail on an unusable range: `range-from-zeros` and `range-from-unreachable` failed. Restored: pass
- Mutation check: sh/test-check-red-first.sh — S1536, let a failed build count as red again: `build-failed` failed. Restored: pass
- Mutation check: sh/test-check-red-first.sh — S1545, start from `HEAD~1`: `since-success` and `since-newest-proper-ancestor` failed. Restored: pass
- Mutation check: sh/test-check-red-first.sh — S1546, accept the run at `HEAD`: `since-newest-proper-ancestor` and `run-at-head` failed. Restored: pass
- Mutation check: sh/test-check-red-first.sh — S1547, require `e >= 1`: `no-expectations` failed; read the excepted commits: `exception-skipped` failed. Restored: pass
- P1-4 (2026-12-06): each self-test committed failing before its change: `scripts/test-check-estimates-layer.sh` in `d80d448` (`46 cases, 4 failed`) before `a1c5de8`; the `G-REND-TESTS` cases of `scripts/test-goals.sh` in `bd42244` (`45 cases, 4 failed`) before `c9868e2`; the `G-VOCAB-FROZEN` and `G-VOCAB-CHECK` cases in `8ae2e93` (`52 cases, 7 failed`) before `e918414`. `scripts/test-check-record-origins.sh` (`dfcf3d8`) writes its six rows from the schema and gained a case where they compare equal; its checker did not change. After P1-4: `G-GR-VOCAB`, `G-REPO-NO-PLAN-DEPS` (`plans: 87 goals, 0 findings`) and `G-GR-INTERIM` pass; `scripts/goals.sh --lint` exits 0 with `G-VOCAB-FROZEN` and `G-REPO-NO-PLAN-DEPS` in `scripts/lint.txt`; the variables `R`, `PLAN`, `RF` and `MIX` are gone (`RF` and `MIX` in `dfba351`, `R` in `a495f8a`, `PLAN` in `e918414`).
- Difference from the plan (P1-4): D230 counted 83 `test(` calls, but eight of them sit in top-level loops over the two languages, so node runs 91 tests and `# tests` cannot equal a plain count. A first fix, `a00b79c`, moved each loop into its test's body under `renderers/test/`, which S1599 forbids; `50554d4` reverts it. `9d8f590` counts instead: a `test(` call inside a top-level `for (const ... of X) {` counts once for each element of `X`, an array literal or a top-level `const` array, and a loop of unknown size fails the new check "top-level loops of unknown size" (6 checks). The count is 91 here (`# tests 91` is decided in CI, as this machine has no node).
- Difference from the plan (P1-4): `scripts/plan-deps-exceptions.txt` holds 11 lines, not the two `text` lines. The other nine are the patterns of `scripts/check-gates.py` (2) and the fixtures of `scripts/test-check-gates.sh` (7), which `G-REPO-SELFTESTS` runs; each names its reason in words (S1539).
- `G-VOCAB-CHECK` (P1-4): the first line of `scripts/vocab-frozen.txt` is `ran 122 skipped 1`. `pyyaml`, `jsonschema` and `openpyxl` are missing here, so the unit tests were counted, not run: `unittest`'s loader over `tools` with empty stand-ins for the three modules gives 122 tests (112 in `tools.vocabcheck.test_vocabcheck`, 6 in `test_qty`, 4 in `tools.fct.test_extract`); the tests are made from file names, not from YAML, and the only skip is `test_extract.py:91` without the workbook (F39). The `checks` job confirms the line at P2-3.
- `G-GR-VOCAB` (P1-4): its check "workbook readers" greps `scripts/goals.sh`, where the goal itself holds the pattern; `baaf420` writes the same expression as `fct[_]source|mext-fct-2023/[s]ource` so that it does not match its own line. The command of §5, run by hand, is unchanged.
- Mutation check: G-GR-VOCAB, G-GR-PLACED — S1518, keep `scripts/check-lists-copy.py`: `G-GR-VOCAB` failed (`lists-copy checker gone: got '0'`). Restored: pass
- Mutation check: sh/test-goals.sh — S1532, want `# tests` at least the count, not equal: `rend-tests-more` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1537, look only for the names `R`, `RF`, `MIX` and `PLAN`: `plan-path-in-goal`, `tag-range-in-script`, `plan-variable` and `plan-path-in-selftest` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1538, ignore `scripts/plan-goals.txt`: `baseline-plans` and `text-exception` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1539, accept exceptions that match nothing: `stale-exception` failed. Restored: pass
- Mutation check: G-VOCAB-FROZEN, G-GR-VOCAB — S1580, change one byte of `spec/vocab/units.yaml` (staged): `G-VOCAB-FROZEN fail`, `G-GR-VOCAB fail`; `sh/test-goals.sh` `frozen-byte-changed` covers the same. Restored: pass
- Mutation check: G-GR-VOCAB — S1581, leave `tools/fct/` out of the manifest: `manifest folders` and `G-VOCAB-FROZEN` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1582, drop the skip comparison: `vocab-check-skip-more` failed. Restored: pass
- Mutation check: G-GR-VOCAB — S1583, keep `fct_source`: `workbook readers: got '2'` failed. Restored: pass
- Mutation check: sh/test-check-estimates-layer.sh — S1604, return an empty set when `git diff` fails: `base-since-unknown` failed; keep a default `--since`: `base-without-since` and `until-without-since` failed. Restored: pass
- Mutation check: G-REPO-NO-PLAN-DEPS — S1605, keep the plan path in `scripts/test-check-record-origins.sh`: `plans: 87 goals, 1 findings` (`G-REPO-SELFTESTS: plans/ (scripts/test-check-record-origins.sh)`). Restored: pass
- Mutation check: sh/test-check-selftests.sh — S1548, go back to the name patterns: `uncovered-python`, `uncovered-executable`, `hook-uncovered`, `exception-unknown-reason` and `exception-unknown-kind` failed. Restored: pass
- Mutation check: sh/test-check-selftests.sh — S1549, accept any reason: `exception-unknown-reason` failed; accept a path that is not tracked: `exception-missing-path` failed. Restored: pass
- Mutation check: sh/test-check-selftests.sh — S1550, skip the `empty-input` check: `no-empty-input` and `empty-input-wrong-reason` failed. Restored: pass
- Mutation check: sh/test-fuzz-core.sh — S1565, compare with `k` instead of `k + 1`: `seeds-plus-one` failed. Restored: pass
- Mutation check: sh/test-check-selftests.sh — empty input, pass when no script was covered: `empty-input` failed. Restored: pass
- Mutation check: sh/test-concat-std.sh — empty input, pass on a folder without `.ozen` files: `empty-input` failed. Restored: pass
- Mutation check: sh/test-golden-entries.sh — empty input, pass when no entry was found: `empty-input` and `missing-folder` failed. Restored: pass
- Mutation check: sh/test-fuzz-core.sh — empty input, pass a target without seeds: `empty-input` failed. Restored: pass
- Mutation check: sh/test-check-english.sh — S1585, read only the README files and CONTRIBUTING.md again: `japanese-line`, `fullwidth-punctuation`, `allowed`, `glob-allowed`, `unknown-reason`, `stale-pathspec`, `pathspec-without-japanese`, `glob-matches-readme`, `reference-allowed`, `concept-not-example` and `concept-example` failed. Restored: pass
- Mutation check: sh/test-check-english.sh — S1586, accept any reason: `unknown-reason` failed. Restored: pass
- Mutation check: sh/test-check-english.sh — S1587 and S1588, compare pathspecs as text instead of with `git ls-files`: `glob-allowed` and `glob-matches-readme` failed (`stale-pathspec` still fails, as a text pathspec matches no file with Japanese either). Restored: pass
- Mutation check: sh/test-check-english.sh — S1610, match fences only at the start of a line: `prose-fences` failed. Restored: pass
- Mutation check: sh/test-check-english.sh — empty input, pass with no file read: `empty-input` failed. Restored: pass
- P1-5 (2026-12-06): `scripts/test-check-selftests.sh` committed in `465218b` and failing there, before `scripts/check-selftests.sh` (`b48eacb`); `scripts/test-concat-std.sh` (`bfa9c7c`), `scripts/test-golden-entries.sh` (`807f8b4`) and `scripts/test-fuzz-core.sh` (`a63cfa0`) before `b587e26`, `35ec5ff` and `d2c893c`. The `empty-input` cases: 64 self-tests are lines of `scripts/selftests.txt`; 57 have the case and 7 are `empty-input` exceptions (`frozen`: the three unit tests of `tools/vocabcheck/` and `tools/fct/`, `scripts/test-priorwork.sh`, and the three self-tests of `bindings/`). Twenty scripts passed on no input and were fixed, each after its case was committed failing (`e07ef21` to `9f5414d`): `scripts/check-annotations.sh`, `check-c23-subset.sh`, `check-ir-invariant.py`, `check-lang-items.py`, `check-plan-tests.sh`, `check-severity-table.py`, `check-spdx.sh`, `check-test-names.py`, `collect-schedules.sh`, `digest.sh`, `run-cli-tests.sh`, `rulesync.sh`, `setup.sh`, `renderers/tools/phrases-check.mjs`, `tools/refgen/refgen.py` and the four checks of `tools/stdcheck/`, besides `concat-std.sh` and `golden-entries.sh`; the cases of the others, whose checkers already failed, are in `200883e`. `scripts/check-selftests.sh --no-run`: `selftests: 64 scripts, 0 without test, 0 without empty-input, 0 failed`.
- Change of scope (P1-5, R14): the eighteen scripts above that are outside §4.16 join it (`concat-std.sh` and `golden-entries.sh` get self-tests by D226; the others failed to fail on no input). Each change adds one failing condition and a message on standard error, and keeps the last line; every goal that calls them already wants a count of at least 1. `refgen.py` no longer prints its summary line on no input, as on an oversized `ai-guide.md`.
- Difference from the plan (P1-5): the reasons `no-input` and `frozen` do not fit the self-tests of `bindings/` (`scripts/test-bridge-tests.sh`, `test-emulator-test.sh`, `test-worker-test.sh`): their checkers pass on an empty `BRIDGE_INPUTS`, and `bindings/` does not change in this plan (S1599). They are `frozen` exceptions whose words say so; the goals that run them want `[1-9][0-9]* inputs`. The CI steps of `ci.yml` that run `swift-test.sh` and `emulator-test.sh` directly do not check the count; P2-1 runs them through the goals.
- Not run here (P1-5), for want of node, cmake, pyyaml or jsonschema: `renderers/tools/test-phrases-check.sh` (its fix and mutation are decided in CI), `scripts/test-bump-version.sh` and `test-make-release.sh` past their `empty-input` cases, `tests/samples/test-check.sh` (run on a copy with a stand-in `yaml`). Failures here that predate this plan: `test-check-format-same.sh` (12, pyyaml), `test-check-ir-invariant.sh` (3, jsonschema), `test-check-c23-subset.sh` `failing-probe` (`_BitInt(128)` is accepted by gcc and clang here), `test-check-release-tag.sh` `workflow-first` (pyyaml).
- Mutation check: G-GR-SELFTESTS — S1551, drop the line of `scripts/golden-entries.sh` from `scripts/selftests.txt`: `new lines in scripts/selftests.txt: got '4'` failed (5 before the break; the lines of `check-clean-tree.sh` and `check-schedule-age.sh` come in P2-1). Restored: pass
- Mutation check: sh/test-goals.sh — S1550 at the goal, report one self-test without `empty-input`: `coverage-no-empty-input` failed; report 0 scripts: `coverage-no-scripts` failed. Restored: pass
- Mutation check: sh/test-check-annotations.sh — empty input, drop the file count from the final test: `empty-input` failed. Restored: pass
- Mutation check: sh/test-check-c23-subset.sh — empty input, drop the source count: `empty-input` failed. Restored: pass
- Mutation check: sh/test-check-ir-invariant.sh — empty input, `return 1 if bad else 0` again: `empty-input` failed. Restored: pass
- Mutation check: sh/test-check-lang-items.sh — empty input, drop the check for no row: `empty-input` failed. Restored: pass
- Mutation check: sh/test-check-diag-registry.sh — empty input, drop `and entries`: `empty-input` failed. Restored: pass
- Mutation check: sh/test-check-flags.sh — empty input, pass when there is no file: `empty-input` failed. Restored: pass
- Mutation check: sh/test-check-format-same.sh — empty input, drop `or not jobs`: `empty-input` failed. Restored: pass
- Mutation check: sh/test-check-grammar-coverage.sh — empty input, drop `rules and`: `empty-input` failed. Restored: pass
- Mutation check: sh/test-check-limit-pairs.sh — empty input, drop `pairs and`: `empty-input` failed. Restored: pass
- Mutation check: sh/test-check-noglobal.sh — empty input, drop `objects and`: `empty-input` failed. Restored: pass
- Mutation check: sh/test-check-readme-example.sh — empty input, drop `examples and`: `empty-input` failed. Restored: pass
- Mutation check: sh/test-check-record-origins.sh — empty input, pass when there is no entry: `empty-input` failed (dropping `and outputs > 0` alone does not decide it: the 33 enum values never seen still fail the checker). Restored: pass
- Mutation check: sh/test-check-severity-table.sh — empty input, drop the example count: `empty-input` failed. Restored: pass
- Mutation check: sh/test-check-site-examples.sh — empty input, drop `examples > 0`: `none` and `empty-input` failed. Restored: pass
- Mutation check: sh/test-check-spdx.sh — empty input, drop the file count: `not-targets` and `empty-input` failed. Restored: pass
- Mutation check: sh/test-check-std-preheat.sh — empty input, drop `ovens and`: `none` and `empty-input` failed. Restored: pass
- Mutation check: sh/test-check-test-names.sh — empty input, drop `files and`: `empty-input` and `empty-input-names` failed; drop `samples and`: `empty-input-samples` failed. Restored: pass
- Mutation check: sh/test-collect-schedules.sh — empty input, drop the final count test: `empty-input` failed. Restored: pass
- Mutation check: sh/test-digest.sh — empty input, drop `exit 1` after no entry: `empty-input` and `empty-input-second-dir` failed. Restored: pass
- Mutation check: sh/test-es-oracle.sh — empty input, drop `and found`: `empty` and `empty-input` failed. Restored: pass
- Mutation check: sh/test-run-cli-tests.sh — empty input, drop `[ "$cases" -gt 0 ]`: `empty-input` failed. Restored: pass
- Mutation check: sh/test-run-golden.sh — empty input, drop `[ "$passed" -ge 1 ]`: `empty-input` failed. Restored: pass
- Mutation check: tests/samples/test-check.sh — empty input, drop `samples > 0` (on a copy with a stand-in `yaml`): `no-samples` and `empty-input` failed. Restored: pass
- Mutation check: sh/test-check-estimates-layer.sh — empty input, drop `and jobs`: `empty-input` failed. Restored: pass
- Mutation check: sh/test-htmlcheck.sh — empty input, drop `files > 0 and` in `htmlcheck.py`, then in `selfcontained.py`: `empty-input` failed for each. Restored: pass
- Mutation check: sh/test-validate.sh — empty input, drop `and count > 0`: `empty-input` failed. Restored: pass
- Mutation check: sh/test-refgen.sh — empty input, skip the new check: `empty-input` failed. Restored: pass
- Mutation check: sh/test-schedcheck.sh — empty input, drop `and paths`: `empty-input` failed. Restored: pass
- Mutation check: sh/test-stdcheck.sh — empty input, drop the new check of `lists.py`, `static.py`, `provenance.py` and `sources.py` in turn: `empty-input` failed for each (and `sh/test-stdcheck-takes.sh` `empty-input` for `provenance.py`). Restored: pass
- Mutation check: sh/test-vendorcheck.sh — empty input, drop `and files > 0`: `empty-input` failed. Restored: pass
- Mutation check: sh/test-check-plan-tests.sh — empty input, drop `and total > 0`, then `and rows > 0`: the matching `empty-input` case failed for each. Restored: pass
- Mutation check: sh/test-goals.sh — empty input, let `--job` and `--lint` run with no goal: `empty-input` failed. Restored: pass
- Mutation check: sh/test-pre-commit.sh — empty input, let the hook pass when `scripts/lint.txt` lists no goal: `empty-input` failed. Restored: pass
- Mutation check: sh/test-pre-push.sh — empty input, let the hook pass in a repository without commits: `empty-input` failed. Restored: pass
- Mutation check: sh/test-browser-test.sh — empty input, drop `n > 0 and` (the case's command run with a stand-in node, as node and chrome are missing here): it exited 0 on no input, so `empty-input` fails. Restored: pass
- Mutation check: sh/test-bump-version.sh — empty input, exit 0 with no argument (in the case's worktree): `empty-input` failed. Restored: pass
- Mutation check: sh/test-make-release.sh — empty input, `ls ... || true` in `sums`: `empty-input` failed. Restored: pass
- Mutation check: sh/test-rulesync.sh — empty input, drop the check of an empty `scripts/agent-outputs.txt`: `empty-input` failed. Restored: pass
- Mutation check: sh/test-setup.sh — empty input, do not set the status on an empty `toolchain.txt`: `empty-input` failed. Restored: pass
- Mutation check: sh/test-check-release-tag.sh — empty input, exit 0 on an empty tag: `empty-input` failed. Restored: pass
- Mutation check: sh/test-check-tools.sh — empty input, drop `[ "$checked" -ge 1 ]`: `empty-input` failed. Restored: pass
- Mutation check: sh/test-check-ci-tools.sh — empty input, accept no `TOOLS.txt`: `empty-input` failed. Restored: pass
- Mutation check: renderers/tools/test-phrases-check.sh — empty input, drop `report.keys > 0 &&`: not run here (no node); decided in CI (D243).
- Mutation check: sh/test-goals.sh — S1532 with loops, count each call in a loop once: `rend-tests-loops` and `rend-tests-loop-unknown` failed; ignore loops of unknown size: `rend-tests-loop-unknown` failed. Restored: pass
- Difference from the plan (P1-7): `data/mext-fct-2023/README.md` holds the attribution that MEXT requires in Japanese (`出典: ...`) and the Japanese names of the columns it reads, and it is part of the frozen vocabulary (`G-VOCAB-FROZEN`), so it can be neither translated nor left out of `scripts/japanese-allowed.txt`. It is allowed as `mext`; `scripts/check-english.sh` accepts a README under `data/` only with that reason, S1588 names it, and the README check of `G-GR-ENGLISH` and of its §5 command leaves it out (`':!data/mext-fct-2023/README.md'`).
- P1-7 (2026-12-06): `scripts/test-check-english.sh` committed in `6601d1f` and failing there, before `scripts/check-english.sh` (`0e03dcf`). `scripts/japanese-allowed.txt` (`3dec64a`) allows 103 files under 28 pathspecs: `test-data` 66 (goldens, CLI tests, renderer tests, `scripts/test-*.sh`, the vocabulary's fixtures, `core/tests/severity-examples.txt`, `bindings/inputs/utf8.ozen`, `renderers/tools/test-phrases-check.sh`, `tools/fct/test_extract.py`), `ja-phrases` 13 (`phrases/ja.ftl`, `samples/*/phrases/ja.ftl`, `renderers/lib/recipe.mjs`), `plan-record` 9 and `japanese-plan` 3 (`plans/`), `checker-literal` 4 (`scripts/check-site-examples.py`, `goals.sh`, `plan-labels.tsv`, `tools/fct/extract.py`), `mext` 3 (`NOTICE`, `data/mext-fct-2023/README.md`, `refuse.csv`), `source-quote` 3 (`stdlib/sources.ozen`, `spec/vocab/sources.yaml`, `spec/sources/search-log.yaml`), `site` 1 and `ja-example` 1 (`docs/concept.md`). Translated: the prose and code comments of `docs/concept.md` (`605d04b`, 98 lines; the attribution wording of its licence table now points to `NOTICE`) and its pipeline diagram and folder listings (`8c672d7`); `scripts/test-check-lists-copy.sh` left with its checker in P1-4. `scripts/check-english.sh`: `english: 3995 files, 103 allowed, 0 findings`.
- P1-7: the Japanese lines left in `docs/concept.md` are inside examples: the Japanese phrases of the bundled module (line 1035), the schedule in Japanese (1311–1318) and the phrase files `phrases/ja.ftl` (1335–1369); 22 lines.
- Mutation check: G-GR-ENGLISH — S1589, put one Japanese comment back in the indented fence of `package.ozen` (line 958): `Japanese prose in docs/concept.md: got '1'` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1585 at the goal, report one finding: `english-findings` failed; report no file: `english-no-files` failed. Restored: pass
- Difference from the plan (P1-6): F25 and D233 count 17 lines, but the lines F25 names are 19: four in `defcheck.c`, six in `fields.def` (`:15-20`), six in `lang_items.def`, two in `parse.c` and one in `resolve.c`; the grep of D233 at `gr-start` gives the same 19. `scripts/estimates-separate-exceptions.txt` (`5815ed9`) lists the 19 (plan B: `defcheck.c`, `fields.def`, `lang_items.def`; plan C: `parse.c`, `resolve.c`), and the bound of `G-GR-SEPARATE`, S1591 and the §5 command are 19.
- P1-6 (2026-12-06): each change after its cases of `scripts/test-goals.sh`, committed failing: `G-CORE-ESTIMATES-SEPARATE` (`017e186`, `57c11f4`, `4d876c8`; `scripts/estimates-separate-exceptions.txt` in `5815ed9`) before `eb8e30a`; `G-DOCS-SITE`, `G-EST-ORACLE` and `G-API-ESTIMATES-LAYER` (`7ee632b`, `73 cases, 3 failed`) before `775d00a` and `8ec42f6`; `G-DOCS-STRUCTURE` (`5a4602b`) before `510a3c3`; `G-REND-OUTPUTS` (`2d1bfa9`, `79 cases, 3 failed`) before `af9c9e7`, which removes `G-REND-HTML`, `G-REND-PHRASES-RENDER` and `G-REND-SELFCONTAINED`. `G-CORE-OOM` reads every depth since P1-2 (S1529). `G-REPO-GATES-NONEMPTY` (`nonempty: 86 goals, 0 findings`) and `G-REPO-GATES-NEED` (`need: 85 goals, 0 findings`) joined `scripts/lint.txt` in `5dc3a1b`. `G-REND-OUTPUTS` needs node and is decided in CI.
- Difference from the plan (P1-6): `G-PLAT-CI` is removed here (`37bb0b8`), not in P2-1: it runs `gh` without `need`, so `G-REPO-GATES-NEED` could not pass in `scripts/lint.txt` while it stayed, and §4.2 removes it anyway (S1519).
- P1-6: until P2-1 gives `ci/jobs.txt` its three fields, a line of one field has no class, and `G-DOCS-STRUCTURE` asks only that the job be named in backticks; `G-GR-DOCS` decides the class at P2-4.
- Mutation check: sh/test-goals.sh — S1530, let the HTML check read `build/results/html` again: `outputs-own-inputs` and `outputs-stale-results` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1531, accept 0 HTML files: `outputs-stale-results` and `outputs-none` failed; accept 0 self-contained files: the same two failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1553, keep the self-test in `G-EST-ORACLE` and `G-API-ESTIMATES-LAYER` (the state before `8ec42f6`): `oracle-selftest-fails` and `layer-selftest-fails` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1571, keep the `gh` checks (the state before `775d00a`): `site-gh-fails` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1590, read `core/src` only: `separate-cli-match` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1591, accept every matching line: `separate-cli-match` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1592, accept a stale exception: `separate-stale` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1593, accept any plan: `separate-no-plan` failed; accept an empty reason: `separate-no-reason` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1594, skip the `stdlib/` check: `separate-stdlib` failed (and the other `separate-*` cases, whose check count drops to 1). Restored: pass
- Mutation check: sh/test-goals.sh — S1595, go back to `grep -w`: `structure-job-common-word` and `structure-job-without-class` failed; drop the class: `structure-job-without-class` failed. Restored: pass
- P1-8 (2026-12-06): `scripts/test-pre-commit.sh` committed in `55c333c` and failing there (`9 cases, 3 failed`: `staged-violation`, `working-tree-violation`, `commit-path`), before the hook (`720ff1a`); `scripts/test-pre-push.sh` in `839aaaf` (`4 cases, 1 failed`: `third-party-push`) before `95b6f6a`. With the hooks: `pre-commit: 9 cases, 0 failed`, `pre-push: 4 cases, 0 failed`. The hook runs the lint goals with the `scripts/goals.sh` of the index copy. Three runs of `.githooks/pre-commit` after `95b6f6a`: 4302, 4093 and 4099 ms; median 4099 ms, within `LINT_BUDGET_MS=7500` (`G-GR-LINT-TIME` passes).
- Mutation check: sh/test-pre-commit.sh — S1575, lint the working tree (the hook before `720ff1a`): `staged-violation`, `working-tree-violation` and `commit-path` failed; read `.git/index` whatever `GIT_INDEX_FILE` says: `commit-path` failed. Restored: pass
- Mutation check: sh/test-pre-commit.sh — S1576, drop the removal of the temporary folder: `temporary-files` and `index-unchanged` failed. Restored: pass
- Mutation check: sh/test-pre-push.sh — S1577, run `G-REPO-NOREPLY` alone (the hook before `95b6f6a`): `third-party-push` failed. Restored: pass
- P1-9 gate (2026-12-06, at `5265791`): `scripts/goals.sh --lint` exits 0 (29 goals, 4237 ms). Pass: `G-GR-DECISIONS`, `G-GR-COVERAGE`, `G-GR-INTERIM`, `G-GR-VOCAB`, `G-GR-ENGLISH`, `G-GR-SEPARATE`, `G-GR-LINT-TIME`, `G-GR-UNCHANGED`, `G-GR-SCOPE`. Fail, for work of phase 2 only: `G-GR-SELFTESTS` (`scripts/test-check-clean-tree.sh` and `test-check-schedule-age.sh` do not exist yet, so 2 self-tests and 2 of the 7 lines are missing; the other 13 self-tests end with `<n> cases, 0 failed`), `G-GR-TEST-FIRST` (the same two pairs; the other 14 pairs are in order), `G-GR-PLAN-TESTS` (the same two names), `G-GR-PLACED` and `G-GR-GATES` (the placements of P2-1; 85 goals other than `G-GR-*` until `G-REPO-LINT-BUDGET` comes), `G-GR-DOCS` (P2-4) and `G-GR-WORKFLOWS` (P2-1, P2-2). `G-GR-CI`, `G-GR-SCHEDULE`, `G-GR-ALL` and `G-GR-AUDIT` need CI or the end of the plan.
- Difference from the plan (P1-9): its condition names `G-GR-SELFTESTS` and `G-GR-TEST-FIRST`, whose lists include the self-tests of `check-clean-tree.sh` (P2-1) and `check-schedule-age.sh` (P2-2); they pass at P1-9 for every part that phase 1 owns and are decided again at P2-6.
- P2-1 (2026-12-06): the cases of `scripts/test-goals.sh` for the three-field `ci/jobs.txt`, the workflow of each job (D244) and `G-REPO-LINT-BUDGET` committed in `d8b2087`, failing there (`test-goals: 87 cases, 8 failed`), before `goals.sh` read them (`96a8f0a`). The workflows, `ci/jobs.txt`, `ci/goals.txt` and the CI part of `CONTRIBUTING.md` in `e9d0b35`; `G-REPO-SETUP` runs `check-gates.py lists` and `workflows` (`853d0d9`); `G-REPO-WORKFLOWS` checks the new shape with pyyaml (`2d65619`). `checks` is one job; P2-3 records whether it needs the split of D219.
- Difference from the spec (P2-1): `release.yml`'s `publish` job gets its own `permissions:` (`contents: write`, `actions: read`), because `G-REPO-RELEASE-PUBLISHED` reads the release runs with `gh run list` and the workflow grants only `contents: write`; nothing before `publish:` changes (S1573). `G-REPO-WORKFLOWS` counts only the workflow-level `contents: write`. The goal counts the release run it runs in as successful, since that run is still in progress inside `publish` (`ae49951`).
- Difference from the spec (P2-1): `G-REPO-WORKFLOWS` names `gh release create` and `plans/**` only as text it looks for in the workflows, so `scripts/need-exceptions.txt` and `scripts/plan-deps-exceptions.txt` (both in §4.16) get one line each.
- Difference from the spec (P2-1): `gate` builds only `core-gcc-release` before its self-tests (the bridge self-test reads it), and `determinism` builds the four configurations. `platforms` records its python3 as its tools, because `G-REPO-TOOLS-CI` wants a `tools-*` artifact from every job that ran.
- Not confirmed in P2-1: whether `ci.yml` without `permissions:` gives the token read access to actions; S1574 sets `actions: read` either way. Where each job writes in the working tree shows in the clean-tree steps of the first run (P2-3).
- Mutation check: sh/test-goals.sh — S1513, let `goals.sh --job` match the whole line again: `ci-job-results` and `ci-job-results-fail` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1579, let the goal pass on any time: `lint-budget-slow` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1603, ask only for runs of `ci.yml`: `ci-goal-agents`, `ci-goal-agents-ci-run` and `ci-goal-publish` failed. Restored: pass
- Mutation check: G-REPO-SETUP — S1509, leave `G-CORE-PROPS` out of `ci/goals.txt`: `lists` failed with 1 finding. Restored: pass
- Mutation check: G-GR-WORKFLOWS and G-REPO-WORKFLOWS — S1554, remove the `schedule:` trigger: `ci: schedule trigger` and `ci: triggers` failed. Restored: pass
- Mutation check: G-GR-WORKFLOWS and G-REPO-WORKFLOWS — S1555, keep `'*-end'`: `ci: *-end` and `ci: push to main and v* tags` failed. Restored: pass
- Mutation check: G-GR-WORKFLOWS and G-REPO-WORKFLOWS — S1556, keep `docs/**` in `paths-ignore`: `ci: paths-ignore lines` and `ci: paths-ignore` failed. Restored: pass
- Mutation check: G-GR-WORKFLOWS and G-REPO-WORKFLOWS — S1557, keep `ci-${{ github.ref }}`: `ci: concurrency group` failed in both. Restored: pass
- Mutation check: G-GR-WORKFLOWS — S1558, mark `wasm` as schedule class in `ci/jobs.txt` and in its `if:`: `classes` failed. Restored: pass
- Mutation check: G-GR-WORKFLOWS — S1559, mark `android` as push class and drop its `if:`: `classes` failed. Restored: pass
- Mutation check: G-GR-WORKFLOWS and G-REPO-WORKFLOWS — S1560, keep the lint step in `linux`: `ci: lint step` failed in both. Restored: pass
- Mutation check: G-GR-WORKFLOWS and G-REPO-WORKFLOWS — S1561, drop `fetch-depth: 0` from `checks`: `checks: full history` and `checks: history, builds and goals` failed. Restored: pass
- Mutation check: G-REPO-SETUP — S1566, remove the clean-tree step of `gate`: `workflows` failed (`gate: 0 clean-tree steps, want 1`). Restored: pass
- Mutation check: sh/test-check-gates.sh — S1566, count the clean-tree steps over the whole file instead of per job: `clean-tree-twice-and-missing` and `clean-tree-missing` failed. Restored: pass
- Mutation check: sh/test-check-clean-tree.sh — S1567, ignore untracked files: `untracked-files` failed. Restored: pass
- Mutation check: G-GR-WORKFLOWS and G-REPO-WORKFLOWS — S1568, drop `OZEN_PUSH_RANGE` from the lint step: `agents: push range` failed in both. Restored: pass
- Mutation check: G-REPO-WORKFLOWS — S1570, leave the goal wanting `'*-end'`: `ci and release shape` failed. Run here with the pyyaml of a local venv instead of in CI only as D243 expected. Restored: pass
- Mutation check: G-REPO-SETUP and G-GR-WORKFLOWS — S1572, put `publish` in the push class: `lists` and `classes` failed. Restored: pass
- Mutation check: G-REPO-SETUP, G-GR-WORKFLOWS and G-REPO-WORKFLOWS — S1574, drop `actions: read` from `ci.yml`: `workflows`, `actions: read` and `ci and release shape` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1574, accept a job that runs `gh` without `GH_TOKEN`: `gh-without-token` failed. Restored: pass
- Mutation check: G-GR-WORKFLOWS and G-REPO-WORKFLOWS — S1607, write the emulator log at the top of the tree again: `emulator log outside out/` and `ci and release shape` failed. Restored: pass
- Mutation check: G-REPO-SETUP — S1552 and S1608, remove the self-test step of `gate`: `workflows` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1608, check only the `gate` job: `selftest-job-without-step` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1609, allow `run-id` in `platforms`: no case failed, as the only `run-id` case was in `fuzz`; the case `run-id-in-platforms` was added (`eb6bb8a`), and then it failed. Restored: pass
- Mutation check: G-REPO-SETUP — S1609, pass `run-id` to a download of `platforms`: `workflows` failed. Restored: pass
- P2-2 (2026-12-06): `scripts/test-check-schedule-age.sh` committed in `7a03839`, failing there (`test-check-schedule-age: 6 cases, 6 failed`), before `scripts/check-schedule-age.sh` (`aa0afc6`): `6 cases, 0 failed`. The artifact cases of `scripts/test-goals.sh` committed in `b6f8a8d`, failing there (`test-goals: 101 cases, 11 failed`), before the goals read `OZEN_ARTIFACTS` (`48eac40`): `101 cases, 0 failed`.
- Mutation check: sh/test-goals.sh — S1562, pass when `OZEN_ARTIFACTS` is unset: `plat-ios-unset`, `plat-android-unset` and `tools-ci-unset` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1563, compare only the push-class jobs: `tools-ci-schedule-missing` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1564, accept 60 s (`fuzz-core.sh 60`): `fuzz-long` failed. Restored: pass
- Mutation check: sh/test-check-schedule-age.sh — S1569, exit 1 on a stale schedule: `old` failed. Restored: pass
- Found before the push (P2-3): `scripts/test-check-gates.sh` had been committed in P1-1 without its executable bit, so `scripts/check-selftests.sh`, which runs each self-test as a command, reported it failed; fixed in `be57edb`.
- P2-3 (2026-12-06): the user allowed the push and the hand run. `be57edb` pushed; runs: `agents` push `47542360469` success (1 min; the lint took 8.6 s on the runner; `G-REPO-RULESYNC` passed; the schedule check warned `no successful scheduled run of ci.yml`); `ci` push `47542360410`: `linux` 11 min failure, `checks` 8 min failure, `wasm` 5 min, `determinism` 6 min, `gate` 6 min, `tools` under 1 min success (`ci-tools: 5 jobs, 0 mismatched`), the schedule class skipped; `ci` hand run `47542370666`: `linux` 8 min failure, `checks` 8 min failure, `wasm` 7 min, `determinism` 9 min, `gate` 5 min, `ios` 26 min, `android` 4 min, `platforms` skipped as `linux` failed.
- P2-3: `checks` did not take longer than `linux` in either run, so it is not split (D219). `G-DOCS-EXAMPLES` and `G-DOCS-SITE` passed in `checks` with node.
- P2-3, failure 1: `G-CORE-PURE` (`linux`), new in CI, found `pure: 2 disallowed symbols`: `core/src/estimate.c:9` called `strncmp` and `strcmp` from libc. The user's answer: fix `estimate.c`. It uses `ozni_strncmp` and `ozni_strcmp` (`7514118`, equalities only, so the behavior does not change), and S1599, `G-GR-UNCHANGED` and §4.16 name the file (`056b415`).
- P2-3, failure 2: `G-REND-TESTS` (`checks`) gave `# fail 3`: three renderer tests read `build/definitions.json`, which only the `G-STD-*` goals wrote, and they run after `G-REND-TESTS` in `checks`; on this machine the file was left from earlier runs. The test committed in `a7b5a20`, failing there (6 cases), before the goal writes the definitions itself (`4e1f0a8`).
- Confirmed in P2-1 (from the runs of P2-3): the clean-tree step of every job that ran printed `clean-tree: 0 changed`; no job writes outside `out/` and the ignored folders. Not confirmed: whether `ci.yml` without `permissions:` gives the token read access to actions (S1574 sets it).
- Mutation check: sh/test-goals.sh — the definitions of G-REND-TESTS (P2-3), drop the call: the six `rend-tests-*` cases that want a pass or one failure failed. Restored: pass
- Coverage audit: 9 findings, 8 taken in full and 1 in part. Taken: `G-CORE-PROPS` accepted 0 cases in a double-quoted pattern that `nonempty` did not read (S1520; `f3d69e0`, `dc94229`, `a3a2e17`); `G-STD-SOURCES` had no count and no end of line and passed empty sources (`c3d2eae`, `32a1745`); twelve rows of §5.3 had no mutation record, and `G-GR-PLAN-TESTS` counted the records only in total (records below; the goal now wants each row); S1532 had no case with fewer tests than calls (`25604ef`); S1537 missed a tag held in a variable alone (`1c34a23`, `463a853`); `G-CLI-TESTS`, `G-DOCS-EXAMPLES` and `G-DOCS-SITE` run node or cmake through the CLI without `need` (`1dd14a4`); S1603 had no case of an `agents` run at another commit or of several release runs (`4daa8c3`); S1527 and S1531 lacked a mutation record each (below). In part: of the minor gaps, taken are a zero-count exception without a reason (`76e3700`), the missing android digests (`746c7f5`), the five fuzz targets (`746c7f5`, `382aba2`), `git commit -a` in the pre-commit test (`512b6af`), the MEXT README alone for the reason `mext` (`c49a480`, `a8eafd9`), and a header pattern of `G-CORE-NOFLOAT` that matches nothing (`60a0791`, `1377b4b`).
  - Not taken: S1519's second half (no goal wants every job of `ci/jobs.txt`) — `G-REPO-TOOLS-CI`, the only such reader, now reads the jobs that ran, and no check names a reader that does not exist.
  - Not taken: `release.yml`'s `publish` outside `check-gates.py workflows` (S1574) — S1574 names `ci.yml` and `agents.yml`; `publish` sets `GH_TOKEN` from `secrets.GITHUB_TOKEN`, which `G-REPO-WORKFLOWS` accepts as the only secret.
  - Not taken: the same-commit sentence of S1584, the warning of S1595 and the positive part of S1596 in `G-GR-DOCS` — the sentences are in the documents (`aab100a`, `e9d0b35`), and whether they read right is for a reader; `G-GR-DOCS` goes at the end of the plan.
- Mutation check: G-GR-PLACED — S1516, move `G-STD-LISTS` to `linux` in `ci/goals.txt`: `misplaced goals` failed. Restored: pass
- Mutation check: G-GR-PLACED — S1517, keep `G-REND-HTML` (a function before the goals run, and its line in `ci/goals.txt`): `misplaced goals` and `goals other than G-GR-*` (87) failed. Restored: pass
- Mutation check: G-GR-PLACED — S1519, keep `G-PLAT-CI` in the same way: `misplaced goals` and `goals other than G-GR-*` failed. Restored: pass
- Mutation check: G-GR-WORKFLOWS — S1573, change the `macos` job of `release.yml` (its timeout): `release before publish:` failed. Restored: pass
- Mutation check: G-GR-LINT-TIME — S1578, add a `sleep 1` to `G-REPO-SPDX` (staged): passed, as the median went from about 4.1 s to 5.6 s under the 7.5 s budget; with `sleep 4` the median was 8.7 s and `median <= 7500 ms` failed. Restored: pass
- Mutation check: G-GR-DOCS — S1584, leave `spec/README.md` as it was before `aab100a`: `frozen in spec/README.md` failed. Restored: pass
- Mutation check: G-GR-DOCS — S1596, a comment of `ci.yml` that names `*-end`: `*-end in ci.yml` failed. Restored: pass
- Mutation check: S1597 — not run (CI only): removing node from `checks` takes a push; in the runs of P2-3 `checks` had node and both goals passed, and `G-DOCS-EXAMPLES` and `G-DOCS-SITE` now `need node` (`1dd14a4`), so without node they fail by name.
- Mutation check: G-GR-DOCS — S1598, `CLAUDE.md` without the line of this plan (as if only `.rulesync/rules/overview.md` were edited): `this plan in CLAUDE.md` failed. Restored: pass
- Mutation check: G-GR-UNCHANGED — S1599, change one byte of `core/src/sema.c`: `changes under the unchanged paths` failed. Restored: pass
- Mutation check: G-GR-SCOPE — S1600, change `README.md` in a commit (then reset): `files outside the scope of 4.16` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1602, let `lists` ignore the order of a job: `build-not-first` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1527, keep `[0-9]+` for the examples of `G-TYPE-SEVERITY-TABLE`: `severity-empty` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1531, accept 0 samples in the phrase check of `G-REND-OUTPUTS`: `outputs-none` and `outputs-stale-results` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1520, read only single-quoted patterns (the checker before `a3a2e17`): `zero-first-count-double-quoted` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1520, the pattern of `G-STD-SOURCES` before `32a1745`: `std-sources-empty`, `std-sources-missing-field` and `std-sources-pdf` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1532, accept `# tests` up to the count of calls: `rend-tests-fewer` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1537, find a tag only next to a range or in a git command (the checker before `463a853`): `plan-variable-bare-tag` and `tag-variable-in-script` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1603, read an `agents` run at any commit: `ci-goal-agents-older-commit` failed; read the oldest successful release run: `ci-goal-publish-newest` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1562, drop the check that the linux digest is there from `G-PLAT-ANDROID`: `plat-android-digests-missing` passed the goal, so the case failed (and the other `plat-android-*` cases, whose count drops). Restored: pass
- Mutation check: sh/test-goals.sh — S1564, drop the count of five targets: `fuzz-two-targets` failed (and the other `fuzz-*` cases, whose check count drops). Restored: pass
- Mutation check: sh/test-pre-commit.sh — S1575, read `.git/index` whatever `GIT_INDEX_FILE` says: `commit-path` and `commit-all` failed. Restored: pass
- Mutation check: sh/test-check-english.sh — S1588, allow every README under `data/` for `mext` (the checker before `a8eafd9`): `mext-other-readme` failed. Restored: pass
- Mutation check: sh/test-goals.sh — `G-CORE-NOFLOAT` (found by the audit, no S item), drop the check of missing files: `nofloat-no-headers` failed (and the other `nofloat-*` cases, whose count drops). Restored: pass
- Change of a plan goal (P2-5): `G-GR-PLAN-TESTS` and its command in §5 also want every S item of §5.3, but those of P2-7, in at least one `- Mutation check:` line; before the records above it listed the twelve items of the audit.
- P2-3, the rest of the hand run `47542370666`: `fuzz` 51 min success (`G-CORE-FUZZ` passed, each target about 600 s, no crash, leak or timeout; at this commit the goal did not yet count the five targets); `tools` under 1 min success (`ci-tools: 8 jobs, 0 mismatched`, `ios`, `android` and `fuzz` included). Every clean-tree step printed `clean-tree: 0 changed`.
- P2-3, second runs (2026-12-06; the user allowed the push and the hand run): `59636df` pushed. `agents` push `47547528243` success; `ci` push `47547528256` success: `linux` 9 min, `checks` 9 min, `wasm` 5 min, `determinism` 6 min, `gate` 5 min, `tools` under 1 min, the schedule class skipped; `ci` hand run `47547527928` success: `linux` 8 min, `checks` 8 min, `wasm` 5 min, `determinism` 7 min, `gate` 6 min, `ios` 21 min, `android` 5 min, `fuzz` 51 min, `platforms` and `tools` under 1 min each. `platforms` found the digests of `ios` and `android` equal to `digest-linux`. `checks` again took no longer than `linux`, so it stays one job. `G-GR-CI` passes.
- Change of a plan goal (P2-6): `G-GR-CI` and its command in §5 take the push run from the newest push runs of `ci.yml` whose head is one of the commits that cover HEAD; before, they asked for a run of the last of them only, and a commit that touches only `plans/` starts no push run, so the goal found none while the run of 59636df covered HEAD.
- Change of a decision (P2-6, 2026-12-06): the user chose the alternative of D246, since the schedule can be reviewed later and the warning of `scripts/check-schedule-age.sh` shows a schedule that never fires. `G-GR-SCHEDULE` is removed from `scripts/goals.sh`, `scripts/plan-goals.txt` and §5; P2-6 no longer waits for the first scheduled run, which §8 hands to the user.
- P2-6 gate (2026-12-06, at `d32bc9d`): the push run `47562839618` (wasm 5, checks 7, linux 7, determinism 5, gate 4, tools 0 minutes; the four jobs of the schedule class skipped), the hand run `47566311069` (fuzz 51, ios 18, linux 9, checks 7, wasm 6, gate 6, determinism 6, android 3, platforms 0, tools 0 minutes) and the agents run `47562839628` succeeded. All 19 goals of `scripts/plan-goals.txt` pass: `G-GR-DECISIONS`, `G-GR-COVERAGE`, `G-GR-PLAN-TESTS`, `G-GR-PLACED`, `G-GR-GATES`, `G-GR-INTERIM`, `G-GR-SELFTESTS`, `G-GR-TEST-FIRST`, `G-GR-CI`, `G-GR-WORKFLOWS`, `G-GR-VOCAB`, `G-GR-ENGLISH`, `G-GR-SEPARATE`, `G-GR-LINT-TIME`, `G-GR-UNCHANGED`, `G-GR-SCOPE`, `G-GR-DOCS`, `G-GR-ALL` (85 goals) and `G-GR-AUDIT`. The runs of `502d4a1` (push `47561200978`, hand `47561200678`, agents `47561200918`) succeeded too. No scheduled run has started yet (D246, §8).
- Mutation check: P2-7 done condition — S1601, keep `scripts/retired-tests.txt` (restored from `821dcb6`): `test -e scripts/check-plan-tests.sh || test -e scripts/test-check-plan-tests.sh || test -e scripts/retired-tests.txt` exited 0 instead of 1. Restored: exit 1
- Retired goals: 2026-12-06, `821dcb6` (the goals and the variables `GR`, `PLAN_GR` and `LINT_BUDGET_MS`, with the helpers `gr_tag`, `gr_rows` and `gr_jobs_diff`); `fc79d55` removes `scripts/check-plan-tests.sh`, `scripts/test-check-plan-tests.sh`, `scripts/retired-tests.txt` and their line of `scripts/selftests.txt`; `ecc9702` says in `.rulesync/rules/overview.md` and the generated files that every plan has ended.
  - Removed: `G-GR-DECISIONS`, `G-GR-COVERAGE`, `G-GR-PLAN-TESTS`, `G-GR-PLACED`, `G-GR-GATES`, `G-GR-INTERIM`, `G-GR-SELFTESTS`, `G-GR-TEST-FIRST`, `G-GR-CI`, `G-GR-WORKFLOWS`, `G-GR-VOCAB`, `G-GR-ENGLISH`, `G-GR-SEPARATE`, `G-GR-LINT-TIME`, `G-GR-UNCHANGED`, `G-GR-SCOPE`, `G-GR-DOCS`, `G-GR-ALL`, `G-GR-AUDIT` (`G-GR-SCHEDULE` went in P2-6). To run them again, check out `1802c3a`.
  - Done condition of P2-7, before the push: 0 `goal_G_GR_*` and variables; 0 goals in `scripts/plan-goals.txt`; the three files gone (exit 1); `scripts/goals.sh --list` gives 86; `G-REPO-SETUP`, `G-REPO-NO-PLAN-DEPS` and `G-REPO-SELFTEST-COVERAGE` pass; `CLAUDE.md` has 1 "Every plan below has ended". `G-REPO-RULESYNC` and `G-REPO-SELFTESTS` are read from CI after the push.

---

## 10. Risks

- **R1. `checks` is slower than `linux`** and lengthens every push: P2-3 measures it and splits the job (D219).
- **R2. The schedule stops** after 60 days without activity in the repository: `scripts/check-schedule-age.sh` warns after 14 days (S1569).
- **R3. A push cancels the weekly run**: the concurrency group includes the event name (S1557).
- **R4. The frozen vocabulary blocks a change that is needed**: the manifest is changed in the same commit, which makes the change visible in review (S1584).
- **R5. Local runs fail more often**: a missing tool now fails with `need` instead of passing or mismatching. CI is the authority for the goals of `ci/goals.txt`, and `CONTRIBUTING.md` says so (S1595).
- **R6. The pre-commit hook gets slower** with the copy of the index and the new lint goals: `G-GR-LINT-TIME` against the measured budget of D237, and `G-REPO-LINT-BUDGET` (S1578, S1579).
- **R7. Red-first over a push range rebuilds once per commit**: a push of many commits takes longer in `checks`; P2-3 records the time.
- **R8. The Android emulator is unstable**: it runs only on the schedule, the hand start and release tags (Q15).
- **R9. `G-DOCS-EXAMPLES` or `G-DOCS-SITE` fail in CI for a real mismatch**: P2-3 reports it before any document changes.
- **R10. `gh` fails in CI** (rate limit, token): the goals that use it fail with a `need`-style message or, for the schedule age, warn (S1546, S1569).
- **R11. The weekly fuzz exceeds its timeout**: 600 s × 5 plus the build is about 55 minutes; the timeout is 90 (S1564).
- **R12. The exception lists grow without notice**: every list has a closed set of reasons and fails on a stale line (S1539, S1549, S1587, S1592).
- **R13. This plan's own goals run only by hand**: they are listed in `scripts/plan-goals.txt`, run at each task and gate, and removed at the end (D218).
- **R14. The widened English check finds files that no reason fits**: they are translated in P1-7, and a file outside the scope of §4.16 is told to the user before it changes.
