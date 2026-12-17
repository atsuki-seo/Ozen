# The gates' exceptions and lasting rules: dead lines fail, counts name what was examined (plan A)

- Written: 2026-12-17
- Source: the eighth revision of the structure review (outside the repository), its plan A, decided by the owner on
  2026-12-17 with all of its questions answered as recommended. Its inventory of the gates (cited here as "the
  inventory", the findings `K8-1` to `K8-12`) and its probes (`g01` to `g14`, cited as "probe `gNN`") are kept outside
  the repository; every fact used here was taken again at `HEAD` `7afe2769` (§3).
- Repository: `atsuki-seo/Ozen`, on `main`, after plan 8 and its release `0.8.0` (estimates `0.4.0`).
- Rules: `.rulesync/rules/overview.md` (language, "every new check runs at a gate", plans, publishing), `docs/gates.md`
  (goals, tiers, hooks, CI, releases). The standing goals of the earlier plans are prerequisites and are not redefined
  here.
- Runs beside plan G (`plans/ozen-docs-one-place.md`, goals `G-DX-*`), which changes the documents; the two share
  `ci/goals.tsv` and a few lists of `scripts/` (D5).

## 0. How to read this plan

- This plan changes only the gates: `scripts/`, `ci/`, `.githooks/`, `.github/workflows/`, `docs/gates.md` and
  `plans/README.md`. No output of the product (the core, the command, the std, the estimates, the renderers) changes,
  and no version changes (D2): `G-GX-SAME` compares every output of the range start and `HEAD` with no allowed line of
  this plan, `G-GX-SURFACE` and `G-GX-VERSIONS` keep the product's files and versions as they were.
- It has three parts, ordered by what they depend on (D4). **The count and the runner** (Phase 1): a subcommand's
  summary names the items it examined, and examining nothing fails (K8-1, D7); the commit-time lint reports its own
  time against a budget of 10 seconds (Q12, D8); `--push-local` runs the checks with CI's variables (K8-10, D9).
  **Exceptions** (Phase 2): the 176 dead lines of the red-first list leave, a line that excuses nothing fails, and each
  list of exceptions says how many things it excused (Q11, G7, D10, D11); the comparison of outputs refuses a line that
  allows a whole path of every input with no rule (K8-9, D12); the property tests get a self-test (K8-6). **Lasting
  rules** (Phase 3): the rules every plan made again in its §5 become rows of `ci/goals.tsv` (K8-5, D13 to D15), the
  scheduled run's age fails (K8-2, D16), the release's wait is derived from CI (K8-4, D17), duplicated work is removed
  (K8-3, D18), hand-written lists that a registry gives are made from it (K8-7, D19), and the index of ended plans is
  one table that a gate keeps (K8-12, D20). Phase 4 audits and ends.
- Each task ends in a command whose result decides it. The goals `G-GX-*` (§5) run by hand and leave with this file;
  every check this plan adds is a row of `ci/goals.tsv` with a gate (§5.1), as the eighth revision's placement of the
  gates asks.
- §2 holds 22 decisions: 7 settled by the repository's rules, the owner's answers of 2026-12-17 and the plan's brief,
  and 15 (D7 to D21) decided by the owner on 2026-12-17 as recommended, each with its alternatives and the reason;
  P0-1 checks them again against the facts at the range start.
- A mutation check is kept as a self-test case, or as one line of the commit message when it breaks the
  implementation. §9 holds only the range start, the phase gates, the changed outputs (none are expected) and the end.
- Words: an **exception list** is a file of lines, each of which takes something out of a rule (a commit out of
  red-first, a file out of a check, a literal out of the lang items); a line is **dead** (or stale) when taking it out
  would change no result of the rule; an **item** is one thing a check examined (a file, a row, a commit, an input),
  not one call of a check.

---

## 1. Goal and scope

**Goal.** A gate that passes says what it examined: a subcommand that examined nothing fails, whatever its checks
returned. An exception list holds only lines that still excuse something, each line says why it is needed, and the
gate prints how much of its rule the list excused. The rules that each plan wrote again in its §5 (no personal path
in what is published, the estimates' version raised with their definitions, no slower product) run at a gate after
the plans end. The checks that could not fail (the age of the scheduled run) fail, the release waits as long as the
tag's CI can take, and the commit-time lint stays within 10 seconds or says so.

### In scope

- **K8-1** (D7): the summary of a subcommand of `scripts/rulelib.py` counts the items examined; zero fails; a `want`
  over a collection names its size; the self-test has an empty-input case.
- **K8-2, Q11** (D10, D16): `scripts/check-schedule-age.sh` fails past 14 days; the 176 dead lines of
  `scripts/red-first-exceptions.txt` leave; a dead line fails; a reason says why the test cannot fail first.
- **G7 for every list, Q10** (D11): a dead-line rule for each exception list, a gate that keeps every list under one,
  and the count of excused things in each summary.
- **K8-3** (D8, D18): `G-CORE-DIAG-REGISTRY` runs its script once; the `agents` job runs the lint once; the overlap of
  `G-CORE-DETERMINISM` and `G-CORE-GOLDEN` is measured and settled by the rule of D18.
- **K8-4** (D17): the wait of `.github/workflows/release.yml` derived from CI and checked by `G-REPO-WORKFLOWS`.
- **K8-5** (D13 to D15): `G-REPO-PUBLIC` at commit time and push time, `G-REPO-EST-VERSION` at commit time,
  `G-CORE-SPEED` in CI (the previous release within 1.5 times).
- **K8-6**: a self-test of the eight property tests of `G-CORE-PROPS`.
- **K8-7** (D19): the lists a registry gives: the property tests, the four configurations, the goals the pre-push hook
  runs, the count of `G-CORE-BUILD`.
- **K8-9** (D12): `scripts/compare-outputs.py` refuses a line of every context with no rule, gains the rules
  `same-diff` and `mask` (which plan G's removal of std definitions needs), and prints the share of runs it allowed.
- **K8-10** (D9): `--push-local` gives the checks CI's variables.
- **K8-12** (D20): one table in `plans/README.md`, kept by a gate.
- **Red-first's runners** (D21, found while plan C was written): a new CLI case or sample is no longer counted red
  because its runner refused its arguments.
- **Q12** (D8): the lint's time printed, a notice past 10 seconds at commit time, at most 6 new lint goals.

### Out of scope (why)

- **`G-VOCAB-CHECK` and `G-VOCAB-CHECK-FAST`** (K8-2's unit branch, K8-3's six commands run twice): plan G removes the
  frozen vocabulary and these goals with it (Q9). This plan does not change their rows except the pass pattern that
  D7 changes for every subcommand (D5).
- **The fixed counts of the documents' goals** (`G-DOCS-EXAMPLES` 1, 2, 1 and 3; `G-DOCS-REFERENCE` 3; the vocabulary's
  11 and 4) and **the file list of `G-DOCS-EMPTY-PARENS`**: plan G widens the checks of the documents' examples and
  owns those rows (D5, D19).
- **`G-CORE-TABLES`' 10, `G-CORE-C23-SUBSET`'s 12, `ci/jobs.txt` and `G-REPO-WORKFLOWS`' fixed values**: no registry
  gives them; the literal is the pin against a checker that drops a table, a probe or a job (D19).
- **A budget of lines for the gates' code** (K8-8): Q10 decided none; the dead lines and the excused counts show the
  growth instead.
- **The CI time of a run** (plan 6's `G-EV-CI-TIME`): not among the rules the eighth revision's placement makes
  lasting; the job times stay a reading of `gh run view`.
- **GitHub's runner shortages** (K8-11): a re-run, not a gate; D16 allows one missed week.
- **The model code of the estimates in `core/`** for `G-REPO-EST-VERSION`: a text comparison cannot tell a refactor
  from a change of a model (D14, §8).
- **Any change of the product's outputs, versions or a release** (D2).

---

## 2. Decisions

### D1. Where to work, commits and pushing [decided]

- **Decision:** on `main`, as `.rulesync/rules/overview.md` says. Each phase ends with a gate that runs
  `scripts/goals.sh --push-local`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads the CI runs of the push before
  the next phase. A case of a self-test and the change of the checker it pins are separate commits, the case first
  (`G-REPO-SEPARATION`, `G-REPO-RED-FIRST`); a case that passes at its parent is a commit of its own whose line in
  `scripts/red-first-exceptions.txt` (in D10's form) comes in a later commit. (2026-12-17, settled by the repository's
  rules and plan 8's D1.)

### D2. Versions and release [decided]

- **Decision:** no commit of this plan changes `VERSION`, `stdlib/package.ozen` (`0.8.0`) or `estimates/package.ozen`
  (`0.4.0`), and the plan makes no release; `G-GX-VERSIONS` checks it. Plan G, beside this plan, raises the
  estimates to `0.5.0` when it removes their unused data (the cross-plan decision X1, 2026-12-17); the release
  `0.9.0` at the end of plan B2 carries estimates `0.5.0`, and plan F's `0.10.0` estimates `0.6.0`. So
  `G-GX-VERSIONS`, like `G-GX-SURFACE`, leaves out the commits that touch plan G's folders. (2026-12-17, settled by
  the plan's brief: the product's outputs and versions do not change; Q7 puts the next release `0.9.0` at the end of
  plan B2.)

### D3. Goal prefix, range start, the comparison and the form of the goals [decided]

- **Decision:** the goals are `G-GX-*`; the range start is the `HEAD` of `origin/main` just before the commit that
  starts this plan, recorded in §9. `G-GX-SAME` compares the range start's build on the inputs of a worktree of the
  range start with `HEAD`'s build on `HEAD`'s inputs, over `tests/golden`, `samples` and `renderers/test/inputs`
  (`scripts/compare-outputs.py --base-inputs`), with no `- Changed output:` line of this plan; while plan G is in
  progress, the lines of plan G's §9 are its `--changed` file, since G may change an output this plan must not be
  blamed for (D5). The plan's goals run by hand at the tasks and the phase gates; none is a row of `ci/goals.tsv`, and
  they leave with this file. (2026-12-17, settled by the form of plans 7 and 8, whose gates ran green, and the brief.)

### D4. Order of the stages [decided]

- **Decision:** the count and the runner (Phase 1: D7 to D9) → exceptions (Phase 2: D10 to D12, K8-6) → lasting rules
  (Phase 3: D13 to D20) → the audit and the end (Phase 4: D22); D21 goes with D10 in Phase 2, in the same script. (2026-12-17, settled by the overview's rule "order the
  work by what it depends on": every subcommand Phase 2 and 3 add or change ends in D7's summary, so D7 comes first;
  D9 makes each later `--push-local` see what CI sees; Phase 3's rules are written on top of Phase 2's rule for lists,
  so a list Phase 3 adds is held to it from its first commit.)

### D5. Beside plan G: the shared files and taking in again [decided]

- **Decision:** plans A and G run at the same time on `main` (Q14). Their folders do not overlap: this plan writes
  `scripts/`, `ci/`, `.githooks/`, `.github/workflows/`, `docs/gates.md` and `plans/README.md`; G writes `docs/` but
  `docs/gates.md`, `reference/`, `spec/`, `tools/` and `plans/ozen-authoring-support.md`. Both may write these shared
  files: `ci/goals.tsv`, `scripts/selftests.txt`, `scripts/selftest-exceptions.txt`, `scripts/japanese-allowed.txt`,
  `scripts/plan-deps-exceptions.txt`, `scripts/red-first-exceptions.txt`, `scripts/rules_build.py` and
  `scripts/test-rules-build.sh` (G's removal of `vocab-check`, `vocab-check-fast` and `vocab-frozen`), and
  `scripts/rules_docs.py` (G's wider checks of the documents' examples). The rules:
  - Each commit that writes a shared file is made on top of a fresh `git pull --rebase origin main`; a conflict is
    resolved line by line, keeping both plans' lines, and the task's done condition is run again after the rebase.
  - Rows and subcommands of `G-VOCAB-*`, `G-DOCS-EXAMPLES`, `G-DOCS-REFERENCE` and `G-DOCS-EMPTY-PARENS` are G's: this
    plan changes them only where D7 changes every subcommand's summary (the pass pattern `checks` → `items`), and when
    G has already removed one, there is nothing to change. A row G adds after P1-1 is written in D7's form; P1-1 writes
    that form into `docs/gates.md` and `check-gates.py lists` refuses the old one, so G's next commit learns it.
  - A dead line of a shared list that G's change makes dead (a `selftest-exceptions.txt` line of `tools/vocabcheck`)
    is removed by the plan whose commit makes it dead, since `G-REPO-EXCEPTIONS` fails that commit (D11).
  - `G-GX-SAME` reads G's `- Changed output:` lines while G's file exists, and `G-GX-SURFACE` leaves out the commits
    that touch G's folders (§5). From P2-3 on, a line of G's §9 of every context is written in D12's form, or the
    comparison refuses it; P2-3's commit message and `docs/gates.md` say so.
  - A rebase changes the SHA of a commit not yet pushed; a line of `scripts/red-first-exceptions.txt` that names it is
    then refused by `check-red-first.sh --lint` (S20), and the line is rewritten with the new SHA (the commit of the
    same subject) before the push.
  - (2026-12-17, settled by the brief and the eighth revision's split, which runs A and G together and has the later
    of the two take `ci/goals.tsv` in again, and Q9, which gives the vocabulary to G.)

### D6. What plan A does and leaves [decided]

- **Decision:** the findings K8-1 to K8-7, K8-9, K8-10 and K8-12 of the inventory and the gates' rows of the eighth
  revision's placement (G7's dead lines, G7's comparison lines, G2's count, the plans' rules, the scheduled run, the
  release's wait) are done here, each as a lasting row of `ci/goals.tsv` or a case of a standing self-test; §1's "Out
  of scope" is left, with its reason. `G-CORE-DIAG-REGISTRY` runs `scripts/check-diag-registry.sh` once: its second
  run, inside `rules_core.py diag-registry`, keeps the whole pass pattern and the first row leaves (S53).
  (2026-12-17, settled by the brief's scope for plan A and Q10 to Q12.)

### D7. The count of a subcommand (K8-1) [decided]

- **Decision:** a subcommand's summary becomes `NAME: N items, F failed`, where `N` sums the items each primitive
  examined: `none` its `examined`, `grep0` the files it read, `ge1` its number, `last` the count its pattern captured,
  `eq` and `same` 1, `want` its new argument `of` (1 unless given), `exits0` 0. `finish` fails when `N` is 0
  (`NAME: 0 items, 0 failed` exits 1), and a `want` given `of=0` fails as "examined nothing". `G-REPO-RULES-COUNT`
  (lint, `scripts/check-gates.py rules`) reads `scripts/rules_*.py` with Python's `ast` and refuses a `want` without
  `of=` whose condition holds a call of `all`, a comprehension, or `not NAME` where `NAME` is bound to a list, a set,
  a dict or a comprehension in the same function; `any(…)` and `len(…) == K` with `K` at least 1 are allowed, since
  they fail on an empty collection. So a condition that is true on an empty collection states the collection's size. Every row of a subcommand in `ci/goals.tsv` passes on
  `^NAME: ([1-9][0-9]*) items, 0 failed$`. The five subcommands with no counting primitive at `HEAD` (§3) are given
  one: `api-header` counts the compilers and standards it compiled, `lint-budget` the lint's goals (D8),
  `std-embed` and `bundle-stable` the files they compared, `rend-vendor` the vendored files. Reason: the runner's
  "count of at least 1" (`scripts/goals.py:179-184`) then means a count of things for every row, which A4 meant by G2;
  the hole is exactly the `want` over a collection whose `all(...)` is true on an empty one, and the scan closes it
  where it is written; the 73 subcommands keep their structure. (Decided by the owner, as recommended, 2026-12-17.)
- Alternative: every primitive takes a mandatory `examined` argument (`want(label, cond, of)` for all 78 calls), and
  the summary keeps `checks`. Every check states its count, but 78 call sites change, and a `want` about one file
  must write `of=1`, which says nothing.
- Alternative: keep `checks` and add a self-test case per subcommand on an empty target (73 cases). Each case pins
  one subcommand, but a new subcommand without its case is not refused.

### D8. Where the commit-time budget is measured (Q12, the lint run twice in `agents`) [decided]

- **Decision:** `scripts/goals.sh --lint` ends with `lint: N goals, T ms`. The pre-commit hook prints
  `pre-commit: the lint took T ms, over the budget of 10000 ms; move a goal to lint2 or CI (docs/gates.md)` when `T`
  exceeds 10,000, and does not stop the commit for it. The budget is read from `OZEN_LINT_BUDGET_MS` (default 10,000), so the hook's
  self-test can lower it. The `agents` job runs the lint once, writing `HEAD`'s SHA and the lint's time to
  `out/goals/lint-time.txt`; `--push-local` runs its lint before the push-class goals and writes the same file in its
  worktree. `G-REPO-LINT-BUDGET` reads that file instead of running the lint again, fails when the file is missing or
  names another commit, and fails when the runner's time exceeds 20,000 ms, twice the commit-time budget, since the runner's lint took 9 s at `HEAD` against 7.3
  s here (§3). Reason: the budget is the maintainer's waiting time at a commit, which only the maintainer's machine
  measures; a notice there keeps the commit going while it names the fix; the runner's own limit catches a lint that
  grew past any machine's budget, and the one run removes K8-3's duplicate.
  (Decided by the owner, as recommended, 2026-12-17.)
- Alternative: fail the commit when the lint exceeds 10 s. The budget is held at once, but the hook then depends on
  the machine's load, and a busy machine refuses a commit for a reason that is not in the change.
- Alternative: measure only on the runner, with 10 s. One number for every machine, but the runner took 9 s before
  this plan's five lint goals, so the first of them would fail it.

### D9. CI's variables under `--push-local` (K8-10) [decided]

- **Decision:** `--push-local` runs each check's command and each self-test with `GITHUB_ACTIONS=true`, `CI=true`,
  `GITHUB_REPOSITORY=atsuki-seo/Ozen` and `GITHUB_EVENT_NAME=push` in its environment, and with
  `OZEN_CI_SKIPS_OK=1`, which `scripts/check-selftests.sh` and `scripts/run-cli-tests.sh` read so that a skip for a
  missing tool stays a skip here (in CI, where it is unset, a skip fails as before). The runner's own choices
  (`in_ci()`, `maintainer()`, `--skip-missing`, the tier-2 lint) do not read the simulated variables: `--push-local`
  gives its child runners `OZEN_SIMULATE_CI=1` only, and a runner that sees it adds the variables to the environment
  of each check command it starts, with `OZEN_MAINTAINER` set to its own decision (`1` or `0`, which `maintainer()`
  reads first), so a contributor's clone still runs no maintainer-tier goal and `noreply` keeps the contributor's rule.
  `G-REPO-WORKFLOWS` refuses `OZEN_CI_SKIPS_OK` in any workflow. Reason: two of the five failures of the gates that
  `--push-local` could have caught were a self-test that read `GITHUB_ACTIONS` (the inventory, K8-10); giving every
  command the same variables as CI catches that kind, and the one escape variable keeps a contributor's machine
  without Swift usable. (Decided by the owner, as recommended, 2026-12-17.)
- Alternative: run the self-tests twice under `--push-local`, once with and once without the variables. Catches the
  same failures at twice the self-tests' time (197 s in CI).
- Alternative: remove the reads of `GITHUB_ACTIONS` from the checkers, keeping one in `scripts/goals.py`. Removes the
  kind at its root, but the "a skip fails in CI" rule of `check-selftests.sh` and `run-cli-tests.sh` must then come
  from an argument the workflows pass, a change of every job's call.

### D10. The red-first list: when a line is dead, and its reason (Q11) [decided]

- Settled by Q11 (2026-12-17): the 176 dead lines leave, a dead line fails, and a line's reason says why the test
  cannot fail first.
- **Decision:** `--since-success` starts its range at the newer of the newest commit of `main` whose `ci.yml` push
  run succeeded and the newest `v*` tag that is an ancestor of `HEAD` (a tag is made after its commit's run is green,
  `docs/gates.md`'s Releases), so a commit older than the newest release is never read again. A line is dead when its
  commit is an ancestor of that tag, or when its commit adds no expectation (none of the kinds of
  `check-red-first.sh:52-62`). The new `scripts/check-red-first.sh --lint` (no network, every tier, a row of
  `G-REPO-EXCEPTIONS`) reports a dead line as `stale:` and fails, and refuses a line not written
  `SHA cannot fail first because REASON` (the full 40 hexadecimal digits of a commit of `HEAD`'s history, at least 6
  words after `because`), a SHA that does not resolve or is not in `HEAD`'s history, and a SHA twice. The 176 lines
  are all ancestors of `v0.8.0` and leave in P2-1; afterwards the plan that pushes a release tag removes the lines the
  tag made dead in its next commit, its end. Reason: the rule reads only git, so it is a lint as Q11 asks; it makes
  lines dead at one moment the owner chooses (a release) instead of after every green run, when the next push of
  anyone, plan G's included, would fail for lines it did not write (the audit's finding H3); the fixed lead makes the
  reason a sentence about failing first, which a bare kind word ("golden") is not.
  (Decided by the owner, as recommended, 2026-12-17.)
- Alternative: a line is dead when its commit is an ancestor of the start of the range of `--since-success` (the last
  green run), checked in CI by `G-REPO-RED-FIRST`. Lines leave sooner, but after each green run the next push, by
  whoever makes it, fails until someone removes them.
- Alternative: no list. A green commit carries the trailer `Red-first: cannot fail first because REASON`, and the
  checker reads the trailer of each commit in its range; no line can be dead. A pushed commit that lacks its trailer
  can no longer be mended, so a list would come back for it; and this replaces Q11's lint, so the owner revisits Q11
  to choose it.

### D11. The dead lines of the other lists, and the list of lists (G7, Q10) [decided]

- **Decision:** each checker of an exception list reports a dead line of its own list and fails, by the rule of
  §4.4's table; the lists whose checkers already do (`unknown-exceptions.txt`, `diag-order-exceptions.txt`,
  `workflow-exceptions.txt`, `unread-fields.txt`, `core-libc-allowed.txt`, `japanese-allowed.txt`) keep theirs, and
  six lists gain one (`red-first-exceptions.txt` D10, `selftest-exceptions.txt`, `plan-deps-exceptions.txt`,
  `empty-parens-exceptions.txt` with `test-names-exceptions.txt`, `lang-items-allow.txt`, `limit-bounds.txt`). Each checker's summary
  names the count it excused (`K excused`). `G-REPO-EXCEPTIONS` (lint, `scripts/check-gates.py exceptions`) keeps the
  set: a table in `check-gates.py` names each exception list with the goal whose checker reads it, and the tracked
  files `scripts/*-exceptions.txt`, `scripts/*-allow.txt`, `scripts/*-allowed.txt` and `scripts/unread-fields.txt`
  are each a key or one of the named policy lists (`email-allowed.txt`, the addresses allowed; `agent-allow.txt`, the
  agents' permissions), with a reason; each key's goal is a row with a lint, lint2 or CI gate, and the self-test of its
  checker has a case named `stale-STEM`, `STEM` the list's file name without `.txt` (P2-2 renames the three cases §3
  names and adds the one `test-check-libc-calls.sh` lacks). `scripts/limit-bounds.txt` is a key (a row that names no
  row of `core/src/limits.def`, or a row that has its pair of goldens, is dead), and `scripts/separation-rules.txt` a
  named policy. Reason: whether a line is dead depends on what the rule examines, so
  only the checker that reads the list can tell; the table makes a new list without that rule a finding at commit
  time, which a convention alone would not. (Decided by the owner, as recommended, 2026-12-17.)
- Alternative: one exception file for all rules (`ci/exceptions.tsv`, `RULE<TAB>KEY<TAB>REASON`) read through one
  helper. One format and one place to count, but every checker (bash and Python) is rewritten to read it, and the
  red-first list's history moves.
- Alternative: no table; only the per-list rules. Less code, but the next list is held to nothing.

### D12. The comparison's wide lines (K8-9) [decided]

- A use to serve (plan G's writer, 2026-12-17): plan G removes definitions of the std (`ChocolateSauce`,
  `beforeMelts`, Q9), which moves the spans of every later std definition in every output that prints them, so G
  needs lines of every context for those paths; G checks the definitions themselves outside the comparison
  (`G-DX-DEFS`) and reads this plan's form when it starts (G's D21 and R2).
- **Decision:** a `--changed` line whose context is `*` (any path, `*` included) needs a rule: its reason begins
  with `except REGEX: `, `info-only CODES: `, or one of two new rules, `same-diff: ` and `mask REGEX: `; another reason
  is a bad line (`changed: line N: a line of every context needs except, info-only, same-diff or mask`, exit 1).
  `same-diff:` accepts the runs it takes only when each has the same difference: the same exit status, and, for
  stdout, stderr and each written file, the same multiset of removed lines and of added lines as the first run it
  takes. `mask REGEX:` removes every match of `REGEX` from both builds' outputs (each part) and then wants them equal;
  `mask REGEX: same-diff: REASON` masks and then applies `same-diff`. A mask's pattern follows `except`'s rules (it
  may not match the empty text or a line break, `docs/gates.md:131-133`), so it removes only the text it names, such
  as the numbers of a span of `stdlib/prelude.ozen`. The summary gains the share:
  `compare: N contexts, M runs, D differ, K allowed, S stale, P% allowed`. A `CONTEXT | *` line or an exact line keeps a
  plain reason. Reason: plan 8's eleven plain lines of context `*` (the definitions, the signatures, `render`) printed
  a change of the std that is the same in every context, which `same-diff` states while refusing any other change;
  plan G's removal adds spans that move, which differ by context only where a context prints a std span, and a mask
  of the span's numbers, followed by `same-diff` for the removed definitions, states exactly that; an `except`
  pattern cannot cross the lines of a multi-line output and removes text from one side only.
  (Decided by the owner, as recommended, 2026-12-17.)
- Alternative: keep a plain line of context `*` but give it a cap: `at most N runs: REASON`, which fails when more
  runs differ. Simple to write, and plan G could count its runs; but within the cap any change passes, which is the
  width K8-9 names.
- Alternative: refuse a plain line of context `*` with no new rule, so such a change is written per context
  (about 2,500 lines per path) or as `except` patterns. Smaller tool, much longer §9 lists, and plan G's span shifts
  could not be written at all.
- Alternative: keep the plain line and print the share only. The share shows the width but does not refuse it.

### D13. Personal paths: the patterns and the gate at push (K8-5, K8-7) [decided]

- **Decision:** a new list `scripts/personal-patterns.txt` (`REGEX<TAB>REASON`, extended regular expressions,
  each written so that it does not match its own line: `/hom[e]/`, the review folder's name with one letter in
  brackets) is read by `rules_repo.py public` (`G-REPO-PUBLIC`, lint: no tracked file but the list matches; with
  `OZEN_PUSH_RANGE`, no commit message of the range matches) and by `scripts/check-push-range.sh` (an added line or a
  commit message that matches is a finding `a personal path`). The pre-push hook copies the list from the remote's
  commit with the checker, as it does `rc-third-party.txt`, and takes the IDs of the `prepush` rows from the remote's
  `ci/goals.tsv` when the remote has the branch, so a push cannot drop its own gate. A pattern uses literal characters
  and bracket expressions only, which `grep -E` and Python's `re` read alike; an empty list or a pattern that does not
  compile fails. A new gate `prepush` marks the rows the pre-push hook
  runs: `scripts/goals.sh --prepush` runs them, and the hook names no goal; `G-REPO-NOREPLY`,
  `G-REPO-NO-THIRD-PARTY` and `G-REPO-PUBLIC` get it. Reason: a personal path is not a third party's name, and its
  own list keeps each reason true; the gate makes the hook's goals a column of the table (K8-7) and lets a later rule
  join the push with one row. (Decided by the owner, as recommended, 2026-12-17.)
- Alternative: add the patterns to `scripts/rc-third-party.txt`, which both checks already read. No new file or hook
  change, but the list then says "third-party names" of things that are not.
- Alternative: keep the hook's two goal names and add `G-REPO-PUBLIC` as a third name. No new gate, but K8-7's
  hand-written list stays.

### D14. The estimates' version as a lint (K8-5) [decided]

- **Decision:** `G-REPO-EST-VERSION` (lint, `rules_repo.py est-version`) compares `HEAD` with the newest `v*` tag
  that is an ancestor of `HEAD`. When `VERSION` is the tag's, no release is being prepared and the goal passes
  (the `ok` line says `no release prepared`; the summary is D7's `est-version: N items, 0 failed`, `N` the definition
  files compared). When `VERSION` differs (the release commit of
  `scripts/bump-version.sh`), and the estimates' definitions (every `estimates/*.ozen` but `package.ozen` and
  `sources.ozen`, with comments and `@source` annotations removed) differ from the tag's, the version of
  `estimates/package.ozen` must be greater than the tag's; when they are the same, it must equal the tag's. With no `v*` tag in `HEAD`'s history it fails
  (`est-version: no v* tag; fetch the tags`). Reason:
  plans 7 and 8 raise the estimates' version after the last comparison, just before the release (plan 8's D2), so a
  rule that held at every commit would fail in the middle of a plan; the release commit is where the version must be
  right, and it is a commit, so the lint holds it without a build. (Decided by the owner, as recommended, 2026-12-17.)
- Alternative: compare the definitions printed by two builds (`debug definitions`, as plan 8's `G-LE-EST-VERSION`)
  in a CI job. Exact, but it needs two builds, and it fails only after the release commit is pushed.
- Alternative: also count the model code (`core/src/estimate*.c`). Closer to `estimates/README.md:43-45` ("a model or a
  value"), but a refactor that keeps every estimate would demand a version.

### D15. The speed comparison (K8-5, Q12) [decided]

- Settled by Q12: in CI, within 1.5 times the previous version.
- **Decision:** `G-CORE-SPEED` (CI `gate`, `rules_core.py speed`) builds the newest `v*` tag that is an ancestor of
  `HEAD` and is not at `HEAD` (`scripts/build-plain.sh`) and `HEAD`, and times, best of 5 each, `build` in
  `samples/T1` and `check tests/golden/menus/output-contains.ozen`, each build on its own commit's inputs (a worktree
  of the tag); it passes when each time of `HEAD` is at most 1.5 times the tag's plus 0.01 s and the exit statuses
  agree (`speed: 2 commands, 0 slower`). The `gate` job gains the step `scripts/goals.sh --job gate` and the upload
  `goals-gate` (it has neither at `HEAD`), and `--push-local` runs `G-CORE-SPEED` alone after the other goals, so no
  other goal shares its CPUs. Reason: the two commands are plan 8's `G-LE-TIME`, which ran at every gate of
  plans 7 and 8; the `gate` job is the shortest push-class job that already checks out the history (median 8.3 min
  against `checks`' 18.1, §3), so the added builds do not lengthen the run.
  (Decided by the owner, as recommended, 2026-12-17.)
- Alternative: run it in `checks`, beside the other goals of the built command. One job fewer to set up, but `checks`
  is the run's longest push-class job.
- Alternative: compare with the range start of the plan in progress. Closer to the plans' goals, but a gate may not
  read a plan (`G-REPO-NO-PLAN-DEPS`).

### D16. The age of the scheduled run (K8-2) [decided]

- **Decision:** `scripts/check-schedule-age.sh` becomes the goal `G-REPO-SCHEDULE-AGE` (gate `agents`, tool `gh`),
  replacing the step of `.github/workflows/agents.yml:42-44`. It reads the newest successful `ci.yml` run on `main`
  whose event is `schedule` or `workflow_dispatch` (a hand run runs the schedule class too, `docs/gates.md:245-249`)
  and fails when it is more than 14 days old (whole days, rounded down, computed in Python rather than GNU `date`),
  when there is none, and when `gh` fails or its answer cannot be read (`schedule: gh failed (exit N)`); it ends
  `schedule: N runs read, the newest success D days old`. Its tier is `maintainer`, so a contributor's pull request is
  not red for the owner's schedule. Reason: the slow
  checks (fuzz, iOS, Android) are the only ones the push runs skip; 14 days allows one missed Monday (a runner
  shortage, K8-11) and fails on the second (P3-4 counts, from `gh run list --event schedule`, how often the gap between
  successes exceeded 14 days since November, and writes it in §3); a gate that passes when it cannot ask is the check
  that could not fail. (Decided by the owner, as recommended, 2026-12-17.)
- Alternative: on a `gh` failure, warn and pass. A GitHub outage then does not turn every push red, but the check
  can again pass without having checked.

### D17. The release's wait (K8-4) [decided]

- **Decision:** the wait of `release.yml`'s `publish` (`scripts/check-ci-green.sh --wait`) is derived from
  `ci.yml`: at least 60 times the longest chain of `timeout-minutes` over the jobs that run on a tag, following
  `needs` (a job without `timeout-minutes` counts GitHub's 360; a job whose `if` does not run on a tag is left out),
  plus 600 seconds for the queue; with `HEAD`'s jobs that chain is `ios` or `android` (90) → `platforms` (15)
  → `tools` (15), 120 minutes, so the wait becomes 7,800 s. `publish` gets `timeout-minutes` at least the wait plus 10
  minutes. `G-REPO-WORKFLOWS` computes the chain from `ci.yml` and checks both numbers, instead of the literal
  `--wait 3600` (`scripts/rules_repo.py:253`). Reason: the tag runs took 51 to 73 minutes (§3), and the one that
  failed the release was the longest; a bound from the timeouts cannot be passed by a run that GitHub does not cancel,
  and it moves with a job's `timeout-minutes` without a second edit. (Decided by the owner, as recommended, 2026-12-17.)
- Alternative: the wait from the measured runs: 1.5 times the longest tag run (110 minutes). Closer to reality, but
  the number must be measured again when a job grows.
- Alternative: start the release from the tag's `ci.yml` run (`on: workflow_run`), so nothing waits. No wait at all,
  but the release workflow's trigger, its checks in `G-REPO-WORKFLOWS` and `scripts/check-release-tag.sh`'s first
  steps all change.

### D18. Determinism beside golden (K8-3) [decided]

- **Decision:** P3-6 measures, at the range start's builds, (a) the runs of `scripts/digest.sh` that
  `G-CORE-GOLDEN` also compares in all four configurations (the same input and the same arguments), and (b) the time
  of `G-CORE-DETERMINISM` with `digest.sh --jobs N`. Then: `G-CORE-DETERMINISM` keeps its two runs per configuration
  (the only check of run-to-run differences) and `samples`, runs `digest.sh` with `--jobs` set to the runner's CPUs,
  and leaves out the golden inputs whose every run (a) found compared, if (a) is at least nine in ten of its golden
  runs; otherwise it keeps them and only gains `--jobs`. The measured counts are written in §3. Reason: a golden input
  whose expected output all four configurations match is already the same in all four; the job (1,040 s, the push run's
  longest at times) is serial today (`digest.sh` defaults to one job).
  (Decided by the owner, as recommended, 2026-12-17.)
- Alternative: keep `G-CORE-DETERMINISM` as it is and only add `--jobs`. No measurement and no lost coverage, but the
  four configurations still digest each golden run that `G-CORE-GOLDEN` compares.

### D19. Lists made from their registries (K8-7) [decided]

- **Decision:** (1) `G-CORE-PROPS` becomes one row, `scripts/run-props.sh`, which runs every `tests/props/*.py`
  but the helper `irprops.py` and ends `props: N tests, C cases, 0 differences`; (2) the four configurations are the
  lines of a new `scripts/core-configs.txt` (`NAME<TAB>CC<TAB>STD`), read by `scripts/build-core.sh`,
  `scripts/build-configs.sh` (its compiler and standard), `scripts/goals.py` (`CCFGS` and the compiler of each),
  `scripts/rules_core.py` and one row of `G-CORE-FLAGS`
 (`check-flags.py --configs scripts/core-configs.txt`), in
  place of their four copies and four rows; (3) `G-CORE-BUILD`'s pass pattern reads the count from the list
  (`core-build: N configs of N listed, 0 failed`, a back-reference in the pattern) instead of the literal 4; (4) the
  pre-push hook's goals are the gate `prepush` (D13). The fixed literals with no registry stay (§1's "Out of scope").
  Reason: each is a list written twice where one copy can be left behind (plan 8 edited `ci/goals.tsv` to count its
  examples); a property test added to `tests/props` runs without a row.
  (Decided by the owner, as recommended, 2026-12-17.)
- Alternative: only (1) and (4). Fewer files touched; the configurations stay in four places.

### D20. The index of ended plans (K8-12) [decided]

- **Decision:** move the paragraph on the gate simplification plan (`plans/README.md:44-46`) above the table, so
  the rows of plans 7 and 8 join it and the next row is appended at the end of the file; and add
  `G-REPO-PLANS-INDEX` (lint, `scripts/check-gates.py ended`): under `## Ended plans` there is one table of five cells
  per row, no line beginning with `| ` outside it, and no file it names is a file of `plans/`. Reason: the table broke
  because the last line of the file was not a row; with the paragraph above, appending is right, and the check holds
  it at the commit that ends a plan. (Decided by the owner, as recommended, 2026-12-17.)
- Alternative: fix the table only. No new goal, but the next plan's end may break it again.

### D21. Red-first's runners that cannot run a test [decided]

- Found while plan C was written (2026-12-17) and confirmed here at `HEAD`: `check-red-first.sh:94` passes `--only` to
  `scripts/run-cli-tests.sh`, which takes no such argument and exits 2 with its usage (`run-cli-tests.sh:6,16`), and
  `:89` passes `--only` to `tests/samples/check.py`, which refuses it too (exit 2, "unrecognized arguments"); the
  check counts any non-zero exit at the parent as red (`:127`), so every new CLI case and every new sample has been
  "red" whatever it pins. The kind `fixture` counts a `unittest` run that selected no test (exit 5) as red the same
  way. Plan C's D22 fixes it in C's P1-1 if this plan has not; this plan fixes it in P2-1, so C's D22 finds it done.
- **Decision:** `run-cli-tests.sh` gains `--only NAME` (S105); the kind `sample` copies the new sample alone into a
  scratch folder for `check.py` (S107), since `tests/` is outside this plan's folders; and `check-red-first.sh` runs
  each new test first at the end of its range, where it must pass, then at its own commit, and reports `cannot run`
  when it does not pass at the end (S106; P2-1 and P4-1). Reason: the
  first two mend the two runners; the third closes the kind of hole (a check that cannot fail is counted as one that
  failed), whatever the next runner's arguments are, at the cost of one more run per new test (the check took 4.7 s in
  CI). (Decided by the owner, as recommended, 2026-12-17.)
- Alternative: mend the two runners only. Fewer runs, but the next runner whose arguments drift is counted red again.

### D22. The end [decided]


- **Decision:** after the last gate, the last commit writes §9's end, moves this file to a line of `plans/README.md`
  (in the table of D20) and removes the overview item, with `scripts/rulesync.sh generate`; the goals `G-GX-*` leave
  with the file, and every goal of §5.1 stays. (Settled by the overview's Plans.)

---

## 3. Facts (2026-12-17, at writing, `HEAD` `7afe2769`; taken again by P0-1 at the range start)

- **The tree.** `main` at `7afe2769` (plan 8 ended, `v0.8.0`, estimates `0.4.0`); no plan in progress. `VERSION` and
  `stdlib/package.ozen:3` are `0.8.0`, `estimates/package.ozen:3` is `0.4.0`. Tags: `v0.1.0` to `v0.8.0` and `v0.6.1`.
  No tracked file and no commit message matches `/hom[e]/` or the review folder's name (`git grep`, `git log`).
- **The table.** `ci/goals.tsv` has 145 rows of 97 goals; 44 goals have the gate `lint` or `lint2` (39 and 5). The
  lint took 7.3 s here (16 CPUs, `scripts/goals.sh --lint`, exit 0) and 9 s on the runner (the step "Run the lint
  goals" of `agents.yml` run 49730624787, 05:57:31 to 05:57:40). The runner's step after it, "Run the goals of this
  job", took 14 s: it runs the lint again inside `G-REPO-LINT-BUDGET` (`scripts/rules_repo.py:274-278`,
  `ci/goals.tsv:44`, budget 60,000 ms).
- **K8-1.** `scripts/rulelib.py:9-123`: `Report.finish` prints `NAME: N checks, F failed` with `N` the number of
  primitive calls and fails only when `N` is 0 (`:121-123`). `none` (`:62-76`), `grep0` (`:78-92`), `ge1` (`:51-60`)
  and `last` (`:94-109`) fail on an empty target; `eq` refuses a wanted 0 (`:31-38`); `want` (`:24-29`) passes on any
  true condition. `scripts/goals.py:179-184` passes a row when its group, here `N`, is at least 1. The four checkers
  `scripts/rules_{repo,docs,core,build}.py` define 73 subcommands (80 functions) with 78 calls of `want`. An `ast`
  scan finds 18 of them whose condition holds `all`, `any`, `len` or a comprehension (`rules_repo.py:111` to `:266`,
  `rules_docs.py:155` to `:254`, `rules_build.py:273`); most are `len(x) == 1` or `any(…)`, which fail on an empty
  collection, and three more read a collection through a name (`rules_repo.py:83` `not bad_tags`,
  `rules_build.py:477` `not miss`, `:491` `not diff`), which a scan of `all`, `any` and `len` does not see. Five
  subcommands use no counting primitive: `lint-budget` (`exits0`, `want`), `std-embed` and `bundle-stable` (`want`,
  `same`), `api-header` (`exits0`), `rend-vendor` (`want`). `scripts/test-rulelib.sh` runs 19 cases
  (`test-rulelib: 19 cases, 0 failed`), among them `empty-input` (`nothing: 0 checks`).
- **K8-1, found by P1-1.** The `ast` scan finds 9 `want`s that need `of=`, not 18 and 3: most of the 18 are `len(…) == K`,
  `any(…)` or an `all` with no comprehension inside, and `rules_build.py`'s `not miss` is a bool. The 9: `noreply`'s
  taggers, three of `workflows` (needles, oom, the release's first steps), `rulesync`'s pins, `reference`'s codes,
  `fuzz`'s `not bad`, `nofloat`'s `not failed` and plan G's `vocab-frozen` (`of=len(files)`, one argument beyond D5's
  pass pattern, since `G-REPO-RULES-COUNT` refuses it otherwise). `noreply` reads the taggers only when an annotated
  tag exists (a shallow clone has none). `std-embed` and `bundle-stable` count their files with `want(…, of=N)` in
  place of `same`; `api-header` is one `want` per compiler and standard; `lint-budget` counts the lint's goals plus
  its time until P1-2 rewrites it.
- **K8-2.** `scripts/check-schedule-age.sh:6-22` exits 0 on every path (a `gh` failure, no run, an unreadable time,
  more than 14 days); its self-test `scripts/test-check-schedule-age.sh:35-37` pins those passes. It is a step of
  `.github/workflows/agents.yml:42-44`, not a goal. `scripts/check-red-first.sh:13-31` reads only the commits after
  the newest successful `ci.yml` run of `main`; `:36-42` reads the list; `:111-113` skips an excused commit.
  `scripts/red-first-exceptions.txt` has 176 lines, each `SHA REASON` with a short or full SHA, and every one is an
  ancestor of `7afe2769`, whose push run succeeded (probe `g13`); 62 of the 163 commits that added an expectation
  after `27b460c8` are lines of it.
- **The other lists** (probe `g10`, the checkers read at `HEAD`):

  | List | Lines | Read by (goal) | A dead line today |
  | --- | --- | --- | --- |
  | `selftest-exceptions.txt` | 29 (10 with a kind word only, 8 of them `tests/props`) | `check-selftests.sh:73-88` (`G-REPO-SELFTEST-COVERAGE`) | not seen: only "not a tracked file" |
  | `plan-deps-exceptions.txt` | 23 | `check-gates.py:458-467` (`G-REPO-NO-PLAN-DEPS`) | partly: a text gone from its file |
  | `unknown-exceptions.txt` | 9 | `check-unknowns.py:67-73` (`G-CORE-UNKNOWNS`) | seen: `stale:` |
  | `diag-order-exceptions.txt` | 4 | `rules_core.py:61-72` (`G-CORE-DIAG-APPEND`) | seen: "inserts no code" |
  | `empty-parens-exceptions.txt` | 2 | `check-test-names.py:36-47,113-126` (`G-REPO-TEST-NAMES`, `G-DOCS-EMPTY-PARENS`) | not seen |
  | `test-names-exceptions.txt` | 2 | `check-test-names.py:36-47,73-95` (`G-REPO-TEST-NAMES`) | not seen |
  | `workflow-exceptions.txt` | 0 | `check-gates.py:501-545` (`G-REPO-SETUP`) | seen: "allows nothing" |
  | `japanese-allowed.txt` | 26 (a kind word each) | `check-english.sh:60-75` (`G-DOCS-ENGLISH`) | seen: "matches no tracked file with Japanese" |
  | `lang-items-allow.txt` | 15 | `check-lang-items.py:181-228` (`G-CORE-LANG-ITEMS`); form in `rules_core.py:166-169` | not seen |
  | `unread-fields.txt` | 6 | `rules_core.py:474-498` (`G-CORE-UNREAD-FIELDS`) | seen: "listed fields that are read" |
  | `core-libc-allowed.txt` | 10 | `check-libc-calls.py:174-226` (`G-CORE-LIBC-CALLS`) | seen: "called by no file of the core" |
  | `email-allowed.txt` | 5 | `rules_repo.py noreply`, `check-push-range.sh` | a policy, not exceptions |
  | `agent-allow.txt` | 14 | `rules_repo.py agent-settings` | the agents' permissions, not exceptions |
  | `limit-bounds.txt` | 1 | `check-limit-pairs.py:40-69` (`G-CORE-LIMIT-PAIRS`, CI `checks`) | not seen: a row of `core/src/limits.def` taken out of the rule of golden pairs |
  | `separation-rules.txt` | 2 | `check-commit-separation.sh` (`G-REPO-SEPARATION`) | the rules of separation, whose third field excepts paths; a policy |

  The self-tests name their dead-line cases otherwise: `diag-append-excuse-unused` (`test-rules-core.sh:107`),
  `unread-listed-read` (`:489`), `workflow-exception-unused` (`test-check-gates.sh:295`); `test-check-libc-calls.sh`
  has no case of a function called by no file.

- **Found by P2-1.** The 176 lines held one pair for one commit (a short and a full SHA); all are ancestors of
  `v0.8.0`. Removing them made the line `red-first-exceptions.txt	at lb-start` of `plan-deps-exceptions.txt` dead, and
  P2-1 removed it with them (D5). `check-red-first.sh --lint` ends `red-first-exceptions: F files, L lines, R refused,
  S stale` (the list may be empty, so its count is the files); `--since-success` reads push runs only.
- **Found by P2-2.** No line of the lists was dead at the range start. Five cases were renamed `stale-STEM` (the three
  above, `test-check-english.sh`'s `stale-pathspec` and `test-check-unknowns.sh`'s `stale`); `test-check-libc-calls.sh`'s
  `allowed-unused` was the dead-line case and was renamed `stale-core-libc-allowed`. `G-DOCS-EMPTY-PARENS` reads the
  READMEs only, so its row no longer passes `empty-parens-exceptions.txt` (`--exceptions` is optional). The subcommands
  of `rules_core.py` keep D7's summary and name the excused count in their labels. `rules_repo.py selftests` reads the
  new summary of `check-selftests.sh`. `G-REPO-EXCEPTIONS` ends `exceptions: 13 lists, 126 lines, 0 findings`.
- **Found by P3-3 to P3-5.** `G-CORE-SPEED` stays in `gate` (§3.1: ubuntu-24.04 has gcc, the job already builds
  with gcc and Python, `build-plain.sh` defaults `CC` to gcc and the checkout fetches the tags); its summary is D7's
  `speed: 2 items, 0 failed`, one `want` per command. `check-gates.py lists` already wants a `--job JOB` step and a
  `goals-JOB` upload for every job a row names, so the row of `G-CORE-SPEED` is what gives `gate` its step and
  `check-gates.py` did not change. The gaps between successful scheduled or hand runs of `ci.yml` on `main` since
  November: none over 14 days (18 successes; the hand runs began on 12-04 and the cron on 12-06; before them the slow
  jobs ran at every push). `G-REPO-WORKFLOWS` checks the row of `G-REPO-SCHEDULE-AGE` (gate, tier, tool), since
  `G-REPO-SETUP`'s checkers read no tier. The chain of tag jobs is `linux -> platforms -> tools`, 120 minutes, so
  `release.yml` waits 7,800 s with `timeout-minutes: 140`.
- **Found by P3-6 and P3-7 (D18's measurement).** No file of `core cli tests/golden samples stdlib estimates` changed
  since the range start, so `HEAD`'s builds were measured. (a) The golden inputs are 1,678 and their runs of
  `digest.sh` 1,949; `run-golden.sh --keep` left all 1,678 outputs in each of the four configurations and
  `digest.sh --reuse` of them matched fresh digests, so golden compares 1,949 of 1,949 (all) in all four
  configurations, and D18's rule leaves the golden inputs out: `G-CORE-DETERMINISM` digests `samples` (12 inputs)
  twice per configuration with `--jobs` the CPUs. (b) Golden and samples together took 117.2 s with `--jobs 4` and
  71.9 s with 16 here; samples alone 5.8 s and 4.0 s. `rules_docs.py structure` also read a configuration's name (from
  `build-core.sh`) and now reads the list. `rules_core.py` still names `core-gcc-debug-san` twice, each a choice of one
  configuration (the OOM test binary, the `ctest` listing), not a copy of the list; S65's check is that no file names
  all four.
- **K8-3.** `G-CORE-DIAG-REGISTRY` is two rows (`ci/goals.tsv:121-122`): `scripts/check-diag-registry.sh`, and
  `rules_core.py diag-registry`, which runs the same script again and reads its count only (`rules_core.py:85-87`),
  besides its own checks of the `EST` codes' weight, the names and the retired codes (`:88-110`).
  `G-CORE-DETERMINISM` (`rules_core.py:40-48`) runs `scripts/digest.sh` on `tests/golden` and `samples` twice for each
  of the four configurations, serially (`digest.sh` defaults to one job); it took 1,040 s in run 49730624778 and
  `G-CORE-GOLDEN` 561 s (probe `g08`).
- **K8-4.** `.github/workflows/release.yml:166`: `check-ci-green.sh --wait 3600`; `publish` has no `timeout-minutes`.
  `scripts/rules_repo.py:251-256` wants that literal step. The tag runs of `ci.yml` (`gh run list --branch vX`):
  `v0.4.0` 51.3 min (an earlier attempt failed), `v0.5.0` 61.1, `v0.6.0` 73.3 (its release's wait ran out), `v0.7.0`
  51.8, `v0.8.0` 51.4. The jobs' `timeout-minutes` of `ci.yml`: `linux`, `checks`, `determinism`, `fuzz`, `ios`,
  `android` 90; `oom-1`, `oom-2`, `wasm`, `gate` 60; `platforms` 15 (needs `linux`, `ios`, `android`); `tools` 15
  (needs every other job).
- **K8-5.** No row of `ci/goals.tsv` checks a personal path, the estimates' version or the speed. Plan 8's
  `G-LE-PUBLIC`, `G-LE-EST-VERSION` and `G-LE-TIME` (`git show 14d9a08b:plans/ozen-lid-evaporation.md`, §5) ran by
  hand. `scripts/check-push-range.sh:32-62` reads the lines every pushed commit adds and the messages, for addresses
  and third-party names only. `estimates/README.md:43-45` raises the version "whenever a model or a value changes", by
  hand.
- **K8-6.** The eight property tests of `G-CORE-PROPS` (`ci/goals.tsv:144-151`) are `coverage … test` lines of
  `scripts/selftest-exceptions.txt`; `tests/props/irprops.py:9-11` finds the repository from its own path and
  `:35-51` reads the corpus under `tests/golden`, so a copy of `tests/props` in a scratch tree reads that tree's corpus.
- **K8-7.** The four configurations are written in `scripts/build-core.sh:15`, `scripts/goals.py:16`,
  `scripts/rules_core.py:11`, `scripts/build-configs.sh:11` and the four rows of `G-CORE-FLAGS`
  (`ci/goals.tsv:139-142`); `G-CORE-BUILD`'s pass pattern holds `(4)` (`:23`); the pre-push hook names
  `G-REPO-NOREPLY G-REPO-NO-THIRD-PARTY` (`.githooks/pre-push:36-37`) and copies the remote's
  `check-push-range.sh`, `rc-third-party.txt` and `email-allowed.txt` (`:45-47`).
- **K8-9.** `scripts/compare-outputs.py:451-480` reads `CONTEXT | PATH | REASON`; a reason that is not `except` or
  `info-only` allows any difference of its runs. Plan 8's §9 had 310 lines: 27 of context `*` with `except`, 11 of
  context `*` with a plain reason, 40 of path `*`, 232 exact (probe `g11`). Its last comparison allowed 17,533 of
  80,582 runs (22%). `ozen check --format json --emit definitions` prints 448 lines on a golden: a change of the std's
  definitions is a multi-line block.
- **K8-10.** `scripts/goals.py:110-111` (`in_ci`), `:368-472` (`push_local`): the children run with
  `OZEN_GOALS_LOCAL=1` only; `scripts/check-selftests.sh:209` and `scripts/run-cli-tests.sh:70` fail on a skip when
  `GITHUB_ACTIONS` is `true`; `scripts/goals.py:490-492` refuses `--skip-missing` then; `scripts/rules_repo.py:71`
  reads it. The two self-test failures of 12-11 and 12-12 (runs 48818310537, 48937293110) read `GITHUB_ACTIONS`
  (probe `g12`).
- **K8-12.** `plans/README.md:19-42` is the table; `:44-46` a paragraph; `:47-48` the rows of plans 7 and 8, outside
  the table. No gate reads the file's form; `scripts/plan-deps-exceptions.txt` holds the plan paths that gates name.
- **CI's jobs** (probe `g06`, 15 push runs): medians `checks` 18.1 min, `oom-2` 13.4, `determinism` 12.0, `oom-1`
  11.1, `linux` 8.4, `gate` 8.3, `wasm` 7.6. `gate` checks out with `fetch-depth: 0` (`ci.yml:376-378`).

- **At the range start** (P0-1, `34560695`): since `7afe2769` only `plans/`, the overview and its generated files
  changed; `red-first-exceptions.txt` 176 lines, `ci/goals.tsv` 145 rows of 97 goals, as above. Plan G is not in
  progress: the campaign of the eighth revision runs A before G (not side by side), so D5's rules for a plan G in
  progress do not apply until G starts; D7 to D21 hold.

### 3.1 To confirm at the start of a phase

- P0-1: the facts above at the range start; plan G's state (in progress or not, its §9's `Changed output:` lines),
  and which shared files of D5 it has changed since `7afe2769`; that D7 to D21, decided on 2026-12-17, still hold
  against those facts (a decision a fact overturns goes back to the owner before P0-2).
- P1-2 (done: agents run 49944810575's lint step took 9 s, 8,941 ms inside `G-REPO-LINT-BUDGET`; the limit stays
  20,000 ms): the runner's lint time at the range start's `agents` run; if it exceeds 15 s, D8's CI limit is raised to the
  nearest 5 s above 1.5 times it, written in §4.2.
- P2-2: whether any line of the lists of §3's table is dead at the range start under §4.4's rules (each is removed in
  the commit that adds the rule, with its reason in the commit message).
- P3-3: that `gate` has `gcc` and Python without the pinned clang, and that `scripts/build-plain.sh` builds the newest
  tag there; otherwise D15's job is `checks`.
- P3-6: D18's measurement.

---

## 4. Behaviour

Each claim that can be checked is one item `S<n>`.

### 4.1 The count of a subcommand (K8-1, D7)

- **S1** A subcommand's last line is `NAME: N items, F failed`, `N` the sum of the items its primitives examined
  (D7's table).
- **S2** A subcommand that examined no item fails with `NAME: 0 items, 0 failed`, exit 1.
- **S3** `want(label, cond, of=0)` fails with `label: examined nothing`.
- **S4** `G-REPO-RULES-COUNT` reports each `want` of `scripts/rules_*.py` without `of=` whose condition holds `all(`, a
  comprehension, `not any(`, `not len(…) == K`, or `not NAME`, `not len(NAME)` or `len(NAME) == 0` with `NAME` bound
  to a collection (by an assignment, an annotated assignment, a tuple of targets, or arithmetic on a collection other
  than `%`) in its outermost function, by file and line, and fails (P4-1).
- **S79** `G-REPO-RULES-COUNT` does not report a `want` whose condition is `any(…)` or `len(…) == K` with `K` at least 1.
- **S5** Every row of `ci/goals.tsv` that runs `scripts/rules_*.py` passes on `^NAME: ([1-9][0-9]*) items, 0 failed$`;
  `scripts/check-gates.py lists` reports a row that still wants `checks`.
- **S6** `api-header`, `lint-budget`, `std-embed`, `bundle-stable` and `rend-vendor` each report the count of the
  things they examined (`api-header` its compilers times standards, `lint-budget` its lint goals and the two fields of its file, the others their files), not 1 per call.
- **S7** Each `test-rules-*.sh` and `test-rulelib.sh` passes with the new summary; `test-rulelib.sh` has the cases
  `empty-input` (no primitive), `want-of-zero`, `items-sum` (`none` over 3 and `grep0` over 2 files: `5 items`) and
  `exits0-only` (fails: 0 items).

### 4.2 The runner, the lint's time and CI's variables (Q12, K8-3, K8-10, D8, D9)

- **S8** `scripts/goals.sh --lint` ends with `lint: N goals, T ms`, `N` the lint goals it ran and `T` its wall time.
- **S9** The pre-commit hook prints the notice of D8 when `T` exceeds the budget (`OZEN_LINT_BUDGET_MS`, default
  10,000) and still exits 0 when the goals pass.
- **S10** The pre-commit hook prints no notice when `T` is at most the budget, the budget itself included.
- **S11** The `agents` job runs the lint once, before `--job agents`; `goals.py --lint` itself writes `HEAD`'s SHA and
  its last line to `out/goals/lint-time.txt` on every run (P1-2).
- **S12** `G-REPO-LINT-BUDGET` reads `out/goals/lint-time.txt`, runs no lint, and fails over D8's CI limit or when
  the file is missing.
- **S80** `out/goals/lint-time.txt` holds `HEAD`'s SHA; `G-REPO-LINT-BUDGET` fails on a file of another commit.
- **S81** `--push-local` runs its lint before the push-class goals, so `G-REPO-LINT-BUDGET` reads this run's file.
- **S82** `N` of S8 counts the goals the lint ran: at commit time the lint2 goals whose tools are present, in CI the
  lint goals only (their lint2 goals run in their jobs).
- **S13** Under `--push-local`, each check's command and self-test sees `GITHUB_ACTIONS=true`, `CI=true`,
  `GITHUB_REPOSITORY=atsuki-seo/Ozen`, `GITHUB_EVENT_NAME=push` and `OZEN_CI_SKIPS_OK=1`.
- **S14** Under `--push-local`, the runner's `--skip-missing` still skips a goal whose tool is missing.
- **S83** Under `--push-local`, a check command sees `OZEN_MAINTAINER` set to the child runner's own decision, so a
  contributor's clone runs no maintainer-tier goal (listed `not run: GOAL (the maintainer's rule)`) and `noreply`
  holds a contributor to the contributor's rule; `maintainer()` reads `OZEN_MAINTAINER=0` as well as `1`.
- **S84** Under `--push-local`, the lint runs its lint2 goals whose tools are present, as at commit time.
- **S15** A self-test that passes without `GITHUB_ACTIONS` and fails with it makes `--push-local` report it as `FAIL`.
- **S16** With `GITHUB_ACTIONS=true` and no `OZEN_CI_SKIPS_OK`, a skip still fails `check-selftests.sh` and
  `run-cli-tests.sh`.
- **S17** No workflow, and no tracked file of `scripts/`, `ci/` or `.githooks/` but `scripts/goals.py`,
  `scripts/check-selftests.sh`, `scripts/run-cli-tests.sh`, `scripts/rules_repo.py` (the rule's own pattern) and the
  self-tests `scripts/test-*.sh` (which set and unset it), names `OZEN_CI_SKIPS_OK` (`G-REPO-WORKFLOWS`).

### 4.3 The red-first list (K8-2, Q11, D10)

- **S18** After P2-1, no line of `scripts/red-first-exceptions.txt` names a commit that is an ancestor of the range
  start.
- **S19** `check-red-first.sh --lint` fails on a line that is not `SHA cannot fail first because REASON` (40
  hexadecimal digits, at least 6 words after `because`).
- **S20** `check-red-first.sh --lint` fails on a SHA that does not resolve, is not in `HEAD`'s history, or is written
  twice.
- **S21** `check-red-first.sh --lint` reports a line whose commit is an ancestor of the newest `v*` tag that is an
  ancestor of `HEAD` as `stale:` and fails.
- **S85** `check-red-first.sh --lint` reports a line whose commit adds no expectation as `stale:` and fails.
- **S86** `check-red-first.sh --since-success` starts its range at the newer of the newest green `ci.yml` push run of
  `main` and the newest `v*` tag that is an ancestor of `HEAD`.
- **S22** Its summary is `red-first: N commits, E with expectations, X excused, 0 not red, 0 stale`, `X` the commits of
  the range a line excused.
- **S23** A commit in the range that a line excuses is still not run (as at `HEAD`).
- **S105** `scripts/run-cli-tests.sh OZEN DIR --only NAME` runs only the case `NAME` and fails when no case has that
  name.
- **S106** `check-red-first.sh` runs each new test at the end of its range (usually `HEAD`, where it must pass; P2-1:
  the commit that adds a case fails it by red-first) before the commit that adds it; a test that does not pass at
  its commit is reported `cannot run: KIND PATH at SHA` and fails the check, so a runner that cannot run it (a usage
  error, no test selected) is never counted as red.
- **S111** A new test that a later commit of the range removes is reported `gone: KIND PATH at SHA` and is not run; a
  rename is not a new test (`git diff-tree -M`) (P4-1).
- **S107** The kind `sample` runs `tests/samples/check.py` on a scratch folder that holds only the new sample.

### 4.4 The other lists (G7, Q10, D11)

| List | Dead when |
| --- | --- |
| `selftest-exceptions.txt` | a `coverage` line whose path has a line in `scripts/selftests.txt` or is not runnable; an `empty-input` line whose path is not the test of a line of `scripts/selftests.txt`, or whose test has an empty-input case |
| `plan-deps-exceptions.txt` | a line whose text is in its file, but no line of the file holding it would be a finding without it |
| `empty-parens-exceptions.txt`, `test-names-exceptions.txt` | a listed source that the run does not read, or in which it finds nothing |
| `lang-items-allow.txt` | a literal that no file it names (any file of the core, when it names none) holds as a string literal |
| the six lists already checked (§3) | as at `HEAD` |

- **S24** `check-selftests.sh` reports a dead line of `selftest-exceptions.txt` (`stale: LIST:N: …`) and fails; an
  `empty-input` line is dead when its path is not the test of a line of `scripts/selftests.txt` or its test has an
  empty-input case (P4-1).
- **S25** A `coverage` or `empty-input` line has a reason of at least 3 words after its kind word.
- **S87** `check-limit-pairs.py` reports a row of `limit-bounds.txt` that names no row of `core/src/limits.def`, or
  whose row has a pair of goldens that reaches the limit exactly, and fails (P2-2: `allergens` has its goldens, but
  since `9ef90c42` they stop at `TYP013` before `MAC005`, which is why the row is there).
- **S26** `check-gates.py plans` reports a dead line of `plan-deps-exceptions.txt` and fails.
- **S27** `check-test-names.py` reports a dead line of the list it was given (`stale exception:`) and fails, in both
  modes.
- **S28** `check-lang-items.py` reports a dead line of `lang-items-allow.txt` and fails.
- **S29** Each checker of §3's table prints the count of what its list excused (`K excused`) in its summary, or, for the
  subcommands of `rules_core.py`, in a label, and each row's pass pattern still wants `0` dead lines.
- **S30** `G-REPO-EXCEPTIONS` fails on a tracked file `scripts/*-exceptions.txt`, `*-allow.txt` or `*-allowed.txt`
  that is neither a key of its table nor a named policy list.
- **S31** `G-REPO-EXCEPTIONS` fails on a key whose goal is missing, has no lint, lint2 or CI gate, or whose checker's
  self-test has no case named `stale-STEM` for that list.
- **S32** `G-REPO-EXCEPTIONS` ends `exceptions: L lists, N lines, 0 findings`, `L` the keys.

### 4.5 The comparison's wide lines (K8-9, D12)

- **S33** A `--changed` line of context `*` with a plain reason is a bad line: exit 1, naming the line.
- **S34** A `* | *` line with a plain reason is a bad line too.
- **S35** A `same-diff:` line accepts its runs when each has the same change of exit status (the status is one more
  part, compared like stdout) and the same multisets of removed and added lines in each part as the first it takes;
  a run that timed out is never accepted. (P2-3: the same status in every run would refuse a change of the std across
  contexts that exit 0 and 1, plan G's use.)
- **S36** A `same-diff:` line reports a run whose difference is another one as `differ:`.
- **S88** The first run of a `same-diff:` line is the smallest by (context, path) among the runs it takes, chosen after
  all runs end, whatever `--jobs` is.
- **S89** A key (context and path) written twice in `--changed` is a bad line.
- **S108** A `mask REGEX:` line accepts a run when removing every match of `REGEX` from both builds' outputs, in each
  part, leaves them equal with the same exit status, and reports any other difference as `differ:`.
- **S109** A `mask REGEX: same-diff: REASON` line accepts a run that the mask makes equal with the same exit status,
  and applies `same-diff` to the other runs it takes, the first of them chosen as in S88 (P4-1).
- **S110** A mask's pattern that matches the empty text or may match a line break is a bad line.
- **S37** A `same-diff:` line that no run takes is `stale:`.
- **S38** The summary ends with `P% allowed`, `P` the allowed runs over all runs, one decimal.
- **S39** A `CONTEXT | *` line and an exact line still accept a plain reason.

### 4.6 The rules the plans made again (K8-5, D13 to D15)

- **S40** `G-REPO-PUBLIC` fails when a tracked file other than `scripts/personal-patterns.txt` matches a pattern of it.
- **S41** With `OZEN_PUSH_RANGE`, `G-REPO-PUBLIC` fails when a commit message of the range matches; a range whose start
  is not an ancestor of its end reads the end's message only.
- **S42** No pattern of `scripts/personal-patterns.txt` matches any line of the list (P3-1: wider than its own line, so
  `check-push-range.sh` need not leave the list out of the added lines).
- **S90** An empty `personal-patterns.txt`, a pattern that does not compile, or a pattern outside literal characters
  and bracket expressions fails `G-REPO-PUBLIC` and `check-push-range.sh`.
- **S91** The maintainer's home folder and the clone's path match a pattern (P3-1's done condition, run by hand).
- **S43** `check-push-range.sh` reports an added line or a commit message that matches a personal pattern.
- **S44** The pre-push hook runs `goals.sh --prepush` and names no goal; the rows with the gate `prepush` are
  `G-REPO-NOREPLY`, `G-REPO-NO-THIRD-PARTY` and `G-REPO-PUBLIC`.
- **S45** The pre-push hook copies `personal-patterns.txt` from the remote's commit with its checker.
- **S92** The pre-push hook takes the IDs of the `prepush` rows from the remote's `ci/goals.tsv` when the remote has
  the branch, so a push that drops a row's gate still runs the goal.
- **S46** `goals.py` and `check-gates.py lists` accept the gate `prepush`, and `--prepush` with no such row fails.
- **S47** `G-REPO-EST-VERSION` passes when `VERSION` equals the newest ancestor tag's.
- **S48** When `VERSION` differs and the definitions differ, it fails unless the estimates' version is greater than
  the tag's.
- **S49** When `VERSION` differs and the definitions are the same, it fails unless the estimates' version equals the
  tag's.
- **S50** A change of a comment, of a `@source` annotation or of white space alone (P3-2) is not a change of the
  definitions.
- **S93** A new file `estimates/NAME.ozen` is compared as a definition file.
- **S94** With no `v*` tag in `HEAD`'s history, `G-REPO-EST-VERSION` fails.
- **S51** `G-CORE-SPEED` passes when each of its two commands is at most 1.5 times the previous tag's plus 0.01 s,
  with the same exit status.
- **S52** `G-CORE-SPEED` fails when one is slower, or the exit statuses differ, or no previous tag is found.
- **S95** `--push-local` runs `G-CORE-SPEED` alone, after the other goals.
- **S96** The `gate` job runs `scripts/goals.sh --job gate` and uploads `goals-gate`.

### 4.7 Duplicates and the scheduled run (K8-2, K8-3, D6, D16, D18)

- **S53** `G-CORE-DIAG-REGISTRY` runs `check-diag-registry.sh` once, and still fails on each finding the script
  reports and on each of its own checks (the `EST` codes' weight, the names, the retired codes).
- **S54** `G-REPO-SCHEDULE-AGE` fails when the newest successful scheduled or hand run of `ci.yml` on `main` is more
  than 14 days old.
- **S55** It passes at 14 days or fewer.
- **S56** It fails when there is no such run.
- **S57** It fails when `gh` fails or answers something it cannot read.
- **S97** A newer successful push run does not count as a scheduled run.
- **S98** The age is whole days rounded down, computed without GNU `date` (14 days and 23 hours pass).
- **S99** Its tier is `maintainer`.
- **S58** `agents.yml` has no step that runs `check-schedule-age.sh`; `G-REPO-SCHEDULE-AGE` is a row with the gate
  `agents`.
- **S59** `G-CORE-DETERMINISM` runs `digest.sh` with `--jobs` and, per D18's rule, on the inputs it settles; its two
  runs per configuration stay.

### 4.8 The release's wait (K8-4, D17)

- **S60** `G-REPO-WORKFLOWS` computes the longest chain of `timeout-minutes` of the jobs of `ci.yml` that run on a tag
  and fails when `publish`'s `--wait` is below 60 times it plus 600.
- **S61** It fails when `publish`'s `timeout-minutes` is below the wait in minutes plus 10.
- **S100** A job without `timeout-minutes` counts 360 minutes in the chain; a job whose `if` does not run on a tag is
  left out.
- **S62** The wait covers every tag run of §3 (73.3 minutes the longest).

### 4.9 Registries (K8-7, D19)

- **S63** `scripts/run-props.sh` runs every `tests/props/*.py` but `irprops.py` and ends
  `props: N tests, C cases, 0 differences`.
- **S64** A file added to `tests/props` runs under `G-CORE-PROPS` with no change of `ci/goals.tsv`.
- **S65** `scripts/core-configs.txt` (`NAME<TAB>CC<TAB>STD`) is the one list of the four configurations: no other
  tracked file of `scripts/`, `ci/` or `.github/workflows/` but the self-tests' fixtures names all four, and `build-configs.sh` and `goals.py` take
  a configuration's compiler and standard from it.
- **S66** `G-CORE-BUILD`'s first row passes only when the configurations built equal those listed.

### 4.10 The property tests' self-test (K8-6)

- **S67** `scripts/test-props.sh`, for each property test, runs it in a scratch tree with a small corpus and a fake
  `ozen` that breaks the property, and wants a difference and a failing exit.
- **S68** On an empty corpus each property test fails (`empty-input`).
- **S69** `scripts/selftests.txt` names each property test with `scripts/test-props.sh`, and
  `selftest-exceptions.txt` keeps only `irprops.py` of `tests/props`.
- **S101** `scripts/test-props.sh` lists `tests/props/*.py` but `irprops.py` and fails when one has no fake.

### 4.11 The index of ended plans (K8-12, D20)

- **S70** `plans/README.md` has one table under `## Ended plans`, holding the rows of plans 7 and 8.
- **S71** `G-REPO-PLANS-INDEX` fails on a row outside the table, a row of other than five cells, or a file of the
  table that is a file of `plans/`.

### 4.12 Invariants

- **S72** No output of the product differs between the range start and `HEAD` (`G-GX-SAME`).
- **S73** No file outside both plans' folders, `.rulesync/` and the generated agent files changes in a commit of this
  plan (`G-GX-SURFACE`).
- **S74** No commit of this plan changes `VERSION`, `stdlib/package.ozen` or `estimates/package.ozen`; plan G's
  raise of the estimates to `0.5.0` (D2) is a commit that touches plan G's folders and is left out.
- **S75** The lint takes at most 10,000 ms on the maintainer's machine at the end, and has at most 6 more goals than at
  the range start (Q12).
- **S76** No commit message of the range and no line it adds outside `plans/` holds a personal path.
- **S77** Every goal this plan adds is a row with a gate that is not `plan:`.
- **S78** `docs/gates.md` names each goal this plan adds and the gate `prepush`.
- **S102** `docs/gates.md` no longer says `N checks, F failed`, `within 60 seconds`, `a warning when the last
  scheduled run` or `--wait 3600`.
- **S103** No commit of this plan changes both a file only this plan writes (`.githooks`, `.github/workflows`,
  `docs/gates.md`, `plans/README.md`, this file) and a file of plan G's folders.
- **S104** The rows of the jobs that run only on a schedule or a tag (`G-CORE-FUZZ`, `G-PLAT-IOS`, `G-PLAT-ANDROID`,
  `G-REPO-RELEASE-PUBLISHED`) pass with the summary of S1.


### 4.13 What changes

| Kind | Paths |
| --- | --- |
| New goals | `G-REPO-RULES-COUNT`, `G-REPO-EXCEPTIONS`, `G-REPO-PUBLIC`, `G-REPO-EST-VERSION`, `G-REPO-PLANS-INDEX` (lint); `G-REPO-SCHEDULE-AGE` (`agents`); `G-CORE-SPEED` (`gate`) |
| Changed goals | every row of a `rules_*.py` subcommand (pass pattern), `G-REPO-LINT-BUDGET`, `G-REPO-RED-FIRST`, `G-CORE-DIAG-REGISTRY` (one row), `G-CORE-PROPS` (one row), `G-CORE-FLAGS` (one row), `G-CORE-BUILD`, `G-CORE-DETERMINISM`, `G-REPO-WORKFLOWS`, the rows of the checkers of §4.4 (their summaries), `G-REPO-NOREPLY` and `G-REPO-NO-THIRD-PARTY` (gate `prepush`) |
| New files | `scripts/personal-patterns.txt`, `scripts/core-configs.txt`, `scripts/run-props.sh`, `scripts/test-props.sh`, `scripts/test-run-props.sh` |
| Changed files | `scripts/rulelib.py`, `scripts/rules_{repo,docs,core,build}.py` and their self-tests, `scripts/goals.py`, `scripts/check-gates.py`, `scripts/check-red-first.sh`, `scripts/check-selftests.sh`, `scripts/check-test-names.py`, `scripts/check-lang-items.py`, `scripts/check-limit-pairs.py`, `scripts/check-unknowns.py` and the other checkers of §4.4 (summaries), `scripts/check-schedule-age.sh`, `scripts/check-push-range.sh`, `scripts/compare-outputs.py`, `scripts/run-cli-tests.sh`, `scripts/build-core.sh`, `scripts/build-configs.sh`, the lists of §3's table, `scripts/selftests.txt`, `ci/goals.tsv`, `.githooks/pre-commit`, `.githooks/pre-push`, `.github/workflows/agents.yml`, `.github/workflows/release.yml`, `.github/workflows/ci.yml` (`gate`), `scripts/check-flags.py`, the self-tests of each changed script, `docs/gates.md`, `plans/README.md`; P0-1's overview item and its generated files (the start and the end, D22) |
| Removed | the 176 dead lines of `scripts/red-first-exceptions.txt`; the eight `tests/props` lines of `selftest-exceptions.txt`; the step of `check-schedule-age.sh` in `agents.yml`; the first row of `G-CORE-DIAG-REGISTRY`; seven rows of `G-CORE-PROPS` and three of `G-CORE-FLAGS` |

---

## 5. Goals

`START` is the range start of §9. The commands run from the repository root, by hand, at the tasks and phase gates
of §6.

| ID | Command | Passes when |
| --- | --- | --- |
| `G-GX-LINT` | `scripts/goals.sh --lint` | exit 0, no `FAIL` line; from P1-2 on, the last line is `lint: N goals, T ms` |
| `G-GX-PUSH` | `scripts/goals.sh --push-local` | `push-local: N goals, N passed, 0 failed, S not run`, and the `not run:` lines are those of §9 |
| `G-GX-CI` | the third block below | `ci: ok` |
| `G-GX-SAME` | the first block below | `same: exit 0` and one line `compare: N contexts, M runs, 0 differ, K allowed, 0 stale…`, with no `removed:`, `stale:`, `differ:` or `changed:` line; `K` is 0 while plan G's file has no `Changed output:` line (S72) |
| `G-GX-SURFACE` | the second block below | `surface: 0, mixed: 0` (S73, S103) |
| `G-GX-VERSIONS` | the second block below | `versions: 3 files, 0 changed` (S74) |
| `G-GX-PUBLIC` | the third block below | `public: 0 0` (S76) |
| `G-GX-LINT-TIME` | the second block below | `lint-time: T ms, N0 -> N1 goals` with `T` at most 10000 and `N1` at most `N0 + 6` (S75); from P1-2 on |
| `G-GX-DEAD` | the second block below | `dead: 0 of N` (S18); from P2-1 on |
| `G-GX-STANDING` | the second block below | `standing: 7 goals, 0 missing, 0 plan rows` (S77); at P4-2 |

```bash
GX=plans/ozen-gate-exceptions.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$GX")
w=$(mktemp -d)
scripts/build-plain.sh "$START" "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null
git worktree add --detach "$w/start" "$START" >/dev/null
# G-GX-SAME (S72): the range start's build on its own inputs, HEAD's build on HEAD's; only plan G's lines allowed
G=plans/ozen-docs-one-place.md
{ [ -f "$G" ] && sed -n 's/^- Changed output: //p' "$G"; } > "$w/changed.txt"
python3 -B scripts/compare-outputs.py --base-inputs "$w/start" --changed "$w/changed.txt" \
  "$w/base/ozen" "$w/new/ozen" tests/golden samples renderers/test/inputs > "$w/out.txt"
echo "same: exit $?"
grep -E '^(removed|stale|differ|changed|compare): ' "$w/out.txt"
git worktree remove --force "$w/start"
rm -rf "$w"
```

```bash
GX=plans/ozen-gate-exceptions.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$GX")
# G-GX-SURFACE (S73, S103): files outside both plans' folders, changed by a commit that touches none of plan G's
# folders; and the commits that touch both a folder of plan G and a file only this plan writes
n=0; mx=0
for c in $(git rev-list "$START..HEAD"); do
  g=$(git diff-tree --no-commit-id --name-only -r "$c" -- docs reference spec tools plans/ozen-docs-one-place.md \
    plans/ozen-authoring-support.md ':!docs/gates.md' | wc -l)
  a=$(git diff-tree --no-commit-id --name-only -r "$c" -- .githooks .github/workflows docs/gates.md plans/README.md \
    plans/ozen-gate-exceptions.md | wc -l)
  [ "$g" -gt 0 ] && [ "$a" -gt 0 ] && mx=$((mx + 1))
  [ "$g" -gt 0 ] && continue
  n=$((n + $(git diff-tree --no-commit-id --name-only -r "$c" -- . ':!scripts' ':!ci' ':!.githooks' \
    ':!.github/workflows' ':!docs/gates.md' ':!plans' ':!.rulesync' $(sed 's/^/:!/' scripts/agent-outputs.txt) | wc -l)))
done
echo "surface: $n, mixed: $mx"
# G-GX-VERSIONS (S74): the three files of the versions, changed by a commit that touches none of plan G's folders
v=0
for c in $(git rev-list "$START..HEAD"); do
  [ -n "$(git diff-tree --no-commit-id --name-only -r "$c" -- docs reference spec tools plans/ozen-docs-one-place.md \
    plans/ozen-authoring-support.md ':!docs/gates.md')" ] && continue
  v=$((v + $(git diff-tree --no-commit-id --name-only -r "$c" -- VERSION stdlib/package.ozen estimates/package.ozen \
    | wc -l)))
done
echo "versions: 3 files, $v changed"
# G-GX-LINT-TIME (S75): the middle of three runs of the lint, and the count of lint goals
t=$(for i in 1 2 3; do scripts/goals.sh --lint | sed -n 's/^lint: [0-9]* goals, \([0-9]*\) ms$/\1/p'; done | sort -n | sed -n 2p)
lg() { awk -F '\t' '!/^#/ && NF == 7 && $2 ~ /(^|,)lint2?(,|$)/ { print $1 }' | sort -u | wc -l; }
echo "lint-time: ${t:-none} ms, $(git show "$START:ci/goals.tsv" | lg) -> $(lg < ci/goals.tsv) goals"
# G-GX-DEAD (S18): no line of the red-first list names an ancestor of the range start
n=0; d=0
while read -r s _; do case $s in ''|'#'*) continue ;; esac; n=$((n + 1))
  git merge-base --is-ancestor "$s" "$START" 2>/dev/null && d=$((d + 1)); done < scripts/red-first-exceptions.txt
echo "dead: $d of $n"
# G-GX-STANDING (S77): the new goals are rows with a gate, and no row has a plan gate
m=0; for g in G-REPO-RULES-COUNT G-REPO-EXCEPTIONS G-REPO-PUBLIC G-REPO-EST-VERSION G-REPO-PLANS-INDEX \
  G-REPO-SCHEDULE-AGE G-CORE-SPEED; do
  awk -F '\t' -v g="$g" '$1 == g && $2 !~ /plan:/' ci/goals.tsv | grep -q . || m=$((m + 1)); done
echo "standing: 7 goals, $m missing, $(awk -F '\t' '!/^#/ && $2 ~ /plan:/' ci/goals.tsv | wc -l) plan rows"
```

```bash
GX=plans/ozen-gate-exceptions.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$GX")
# G-GX-CI: the ci.yml run of the newest pushed commit with HEAD's files outside plans/, and the agents.yml run of HEAD
B=""; for c in $(gh run list --workflow ci.yml --branch main --event push -L 20 --json headSha -q '.[].headSha'); do
  git merge-base --is-ancestor "$c" HEAD 2>/dev/null && git diff --quiet "$c" HEAD -- ':!plans' && { B=$c; break; }; done
scripts/check-ci-green.sh --sha "$B" --ref refs/heads/main --wait 3000 >/dev/null && c1=ok || c1=failed
c2=$(gh run list --workflow agents.yml --commit "$(git rev-parse HEAD)" --json conclusion -q '.[0].conclusion')
[ "$c1" = ok ] && [ "$c2" = success ] && echo "ci: ok" || echo "ci: ci.yml $c1, agents.yml $c2"
# G-GX-PUBLIC (S76): no personal path in a commit message or in a line the range adds outside plans/
p1=$(git log "$START..HEAD" --format=%B | grep -cE '/hom[e]/|ipsj[8]9')
p2=$(git diff "$START" HEAD -- ':!plans' | grep '^+' | grep -cE '/hom[e]/|ipsj[8]9')
echo "public: $p1 $p2"
```

`G-GX-SAME` runs `HEAD`'s comparison tool, whose summary gains `, P% allowed` at P2-3; the pass condition reads the
prefix `compare: N contexts, M runs, D differ, K allowed, S stale`, which both forms print. `G-GX-PUBLIC` stays a goal of the plan after
P3-1 adds `G-REPO-PUBLIC`: the plan's goal reads the whole range at each gate, the standing one each commit and push.

### 5.1 Standing goals this plan adds or changes

| Goal | Gate | What it checks after this plan |
| --- | --- | --- |
| `G-REPO-RULES-COUNT` (new) | `lint` | S4: no `want` over a collection without `of=` (P1-1) |
| every `rules_*.py` row | as before | S1, S2, S5, S6: `N items` (P1-1) |
| `G-REPO-SETUP` | `lint` | S5, S46: `check-gates.py lists` refuses `checks` and knows `prepush` |
| `G-REPO-SELFTESTS`, `G-REPO-SELFTEST-COVERAGE` | `checks`, `lint` | S7, S15, S24, S25, S67–S69: the cases of every self-test this plan changes |
| `G-REPO-LINT-BUDGET` | `agents` | S11, S12: the lint's time from its one run (P1-2) |
| `G-REPO-WORKFLOWS` | `lint2`, `checks` | S17, S58, S60, S61, S99: no `OZEN_CI_SKIPS_OK`; the row of `G-REPO-SCHEDULE-AGE`; the schedule step gone; the wait from the timeouts |
| `G-REPO-RED-FIRST` | `checks` (maintainer) | S21–S23: stale lines and the excused count (P2-1) |
| `G-REPO-EXCEPTIONS` (new) | `lint` | S19, S20, S30–S32: the red-first list's form and the list of lists (P2-1, P2-2) |
| `G-REPO-NO-PLAN-DEPS`, `G-REPO-TEST-NAMES`, `G-CORE-LANG-ITEMS`, `G-CORE-UNKNOWNS`, `G-CORE-DIAG-APPEND`, `G-DOCS-ENGLISH`, `G-CORE-UNREAD-FIELDS`, `G-CORE-LIBC-CALLS` | `lint` | S26–S29: dead lines and the excused count (P2-2) |
| `G-REPO-PUBLIC` (new) | `lint`, `prepush` | S40–S43 (P3-1) |
| `G-REPO-NOREPLY`, `G-REPO-NO-THIRD-PARTY` | `lint`, `prepush` | S44 (P3-1) |
| `G-REPO-EST-VERSION` (new) | `lint` | S47–S50 (P3-2) |
| `G-CORE-SPEED` (new) | `gate` | S51, S52 (P3-3) |
| `G-REPO-SCHEDULE-AGE` (new) | `agents` | S54–S57 (P3-4) |
| `G-CORE-DIAG-REGISTRY` | `lint` | S53 (P3-6) |
| `G-CORE-DETERMINISM` | `determinism` | S59 (P3-6) |
| `G-CORE-PROPS`, `G-CORE-FLAGS`, `G-CORE-BUILD` | `checks`, `linux` | S63–S66 (P3-7) |
| `G-REPO-PLANS-INDEX` (new) | `lint` | S70, S71 (P3-8) |

A failing test is not weakened; its cause is found, and a disagreement with §4 is fixed in §4 with its reason.

### 5.2 Self-tests

The cases are written first, at the parent of the change they pin, and fail there (`G-REPO-RED-FIRST`); a case green
when added is a commit of its own (D1). Each case's expected line is written by hand from §4.

| Test | What it decides | Task |
| --- | --- | --- |
| `scripts/test-rulelib.sh`: the 17 cases with `items` for `checks`, and `empty-input`, `want-of-zero`, `items-sum`, `exits0-only` | S1–S3, S7 | P1-1 |
| `scripts/test-check-gates.sh`: `rules-want-all` (a fixture `rules_x.py` with `r.want("x", all(…))`: a finding), `rules-want-comprehension`, `rules-want-indirect` (`bad = [...]` then `r.want("x", not bad)`: a finding), `rules-want-of` (the same with `of=len(xs)`: none), `rules-want-plain` (a `want` on one value: none), `rules-want-any-len` (`any(…)`, `len(x) == 1`: none), `lists-checks-pattern` (a row wanting `checks`: a finding) | S4, S5, S79 | P1-1 |
| `scripts/test-rules-{repo,docs,core,build}.sh` with `items`; for each of the five subcommands of S6, a case on a fixture whose count is known (`api-header` with 2 compilers and 2 standards: `api-header: 4 items, 0 failed`), red at the parent, which prints `checks`; `release-published`, `fuzz`, `plat-ios`, `plat-android` with the new summary on their fixtures (S104) | S6, S7, S104 | P1-1 |
| `scripts/test-goals.sh`: `lint-time-line` (`--lint` ends `lint: N goals, T ms`), `lint-time-lint2` (a present lint2 goal is counted at commit time), `push-local-lint-budget` (the lint runs first and writes the file), `push-local-ci-env` (a fixture checker that fails when `GITHUB_ACTIONS` is `true`: `FAIL`), `push-local-skip` (a missing tool stays `not run`), `push-local-contributor` (no `ozen.maintainer`: a push-class maintainer goal is `not run (the maintainer's rule)`), `push-local-lint2` (a lint2 goal runs) | S8, S13–S15, S81–S84 | P1-2, P1-3 |
| `scripts/test-pre-commit.sh`: `budget-notice` (a fixture lint that sleeps past a budget lowered by `OZEN_LINT_BUDGET_MS`: the notice, exit 0), `budget-quiet`, `budget-exact` (a time equal to the budget: no notice) | S9, S10 | P1-2 |
| `scripts/test-rules-repo.sh`: `lint-budget-file` (reads the file; over the limit fails; a missing file fails), `lint-budget-stale` (a file of another SHA fails), `workflows-skips-ok` (a fixture workflow, and a fixture script of `scripts/`, that sets `OZEN_CI_SKIPS_OK`: fails), `noreply-simulated-ci` (a contributor's clone with the CI variables and `OZEN_MAINTAINER=0`: passes with a contributor's address) | S11, S12, S17, S80, S83 | P1-2, P1-3 |
| `scripts/test-check-selftests.sh` and `scripts/test-run-cli-tests.sh`: `ci-skip-fails` (`GITHUB_ACTIONS=true`, a skip: fails), `ci-skip-ok` (with `OZEN_CI_SKIPS_OK=1`: passes) | S16 | P1-3 |
| `scripts/test-check-red-first.sh`: `stale-red-first-exceptions` (a line naming an ancestor of a fixture tag `v0.1.0`), `stale-no-expectation`, `since-success-after-tag` (the range starts at a tag newer than the green run), `excused-count`, `lint-form-kind-word`, `lint-short-sha`, `lint-five-words`, `lint-six-words` (passes), `lint-unknown-sha`, `lint-not-in-history`, `lint-twice`, `lint-ok` | S19–S23, S85, S86 | P2-1 |
| `scripts/test-check-selftests.sh` `stale-selftest-exceptions` (a covered path; an empty-input line of a test with the case), `reason-two-words` (fails), `reason-three-words` (passes); `scripts/test-check-gates.sh` `stale-plan-deps-exceptions`, the renamed `stale-workflow-exceptions`, `exceptions-unlisted`, `exceptions-no-goal`, `exceptions-no-stale-case`, `exceptions-ok`; `scripts/test-check-test-names.sh` `stale-empty-parens-exceptions`, `stale-test-names-exceptions`; `scripts/test-check-lang-items.sh` `stale-lang-items-allow`; `scripts/test-check-libc-calls.sh` `stale-core-libc-allowed` (new); `scripts/test-rules-core.sh` the renamed `stale-diag-order-exceptions`, `stale-unread-fields`; `scripts/test-check-limit-pairs.sh` `stale-limit-bounds`; the excused count in each of those and in `test-check-unknowns.sh`, `test-check-english.sh` | S24–S32, S87 | P2-2 |
| `scripts/test-compare-outputs.sh`: `mask-span-shift` (two builds whose outputs differ only in a span's numbers: allowed), `mask-other-change` (a change besides the mask: `differ:`), `mask-same-diff` (a removed line in every context plus moved spans: allowed), `mask-bad-pattern` (`.*` or `\s`: a bad line), `star-plain-refused`, `star-star-plain-refused`, `same-diff-pass`, `same-diff-other`, `same-diff-status`, `same-diff-stale`, `same-diff-order` (`--jobs 1` and `--jobs 4` report alike), `key-twice`, `share-line`, `share-rounding` (21 of 63 runs, the fewest one input gives: `33.3% allowed`), `context-star-plain-ok` | S33–S39, S88, S89, S108–S110 | P2-3 |
| `scripts/test-props.sh` (new): a case per property test with its fake `ozen`, `empty-input`, and `unlisted-test` (a copy of `tests/props` with one more test and no fake: fails) | S67–S69, S101 | P2-4 |
| `scripts/test-rules-repo.sh`: `public-file`, `public-message`, `public-self`, `public-empty-list`, `public-bad-regex`, `public-outside-subset`, `est-version-no-release`, `est-version-raised`, `est-version-not-raised`, `est-version-raised-alone`, `est-version-comment-only`, `est-version-new-file`, `est-version-no-tag`; `scripts/test-check-push-range.sh` `personal-line`, `personal-message`, `personal-empty-list`; `scripts/test-pre-push.sh` `prepush-goals`, `remote-patterns`, `prepush-gate-dropped`; `scripts/test-goals.sh` `prepush-gate`, `prepush-none` | S40–S50, S90, S92–S94 | P3-1, P3-2 |
| `scripts/test-rules-core.sh`: `speed-ok`, `speed-slower`, `speed-status`, `speed-no-tag` (fixture builds: scripts that sleep); `scripts/test-goals.sh` `push-local-speed-alone`; `scripts/test-check-gates.sh` `gate-job-without-goals` (a fixture `ci.yml` whose `gate` job lacks `--job gate`: a finding) | S51, S52, S95, S96 | P3-3 |
| `scripts/test-check-schedule-age.sh`: `recent`, `fourteen-days` (14 days and 23 hours: passes), `old` (15 days: fails), `empty-input` (no run: fails), `gh-fails` (fails), `unreadable` (fails), `hand-run`, `push-run-only` (only a newer push run: fails); `test-rules-repo.sh` `workflows-schedule-tier`, `workflows-schedule-no-row` (the row's tier) | S54–S57, S97–S99 | P3-4 |
| `scripts/test-rules-repo.sh`: `wait-short` (a fixture `ci.yml` whose chain exceeds the wait: fails), `wait-ok`, `publish-timeout-short`, `wait-no-timeout` (a tag job without `timeout-minutes`: 360), `wait-tag-if` (a job that does not run on a tag is left out) | S60–S62, S100 | P3-5 |
| `scripts/test-rules-core.sh`: `diag-registry-finding` (a fixture script's finding fails the subcommand), and its existing cases of the `EST` weight, the names and the retired codes | S53 | P3-6 |
| `scripts/test-run-props.sh` (new): `all-tests` (a fixture `tests/props` with two tests: both run), `empty-input`; `scripts/test-build-configs.sh` and `test-rules-core.sh` read the list; `test-goals.sh` reads it | S63–S66 | P3-7 |
| `scripts/test-check-gates.sh`: `ended-row-outside`, `ended-cells`, `ended-file-present`, `ended-ok` | S70, S71 | P3-8 |
| `G-GX-SAME`, `G-GX-SURFACE`, `G-GX-VERSIONS`, `G-GX-PUBLIC`, `G-GX-LINT-TIME`, `G-GX-DEAD` at each gate | S18, S72–S76 | every gate |
| `G-GX-STANDING`; `grep -c` of each new goal ID and of `prepush` in `docs/gates.md` at least 1; `grep -cE 'N checks, F failed|within 60 seconds|a warning when the last scheduled run|--wait 3600' docs/gates.md` is 0 | S77, S78, S102 | P4-2 |
| a hand run of `ci.yml` (`gh workflow run ci.yml --ref main`) after the gate P1-4's push, its `fuzz` and `platforms` jobs read | S104 | P1-4 |
| `printf '%s\n' "$HOME" "$PWD" \| grep -cEf <(grep -v '^#' scripts/personal-patterns.txt \| cut -f1)` is 2 | S91 | P3-1 |
| `grep -lE 'core-gcc-debug-san' -r scripts ci .github/workflows \| xargs grep -lE 'core-clang-debug-san' \| xargs grep -lE 'core-gcc-release' \| xargs grep -lE 'core-clang-release'` lists only `scripts/core-configs.txt` and the self-tests' fixtures | S65 | P3-7 |


The machine checks cover every rule this plan adds, its documents and the product's outputs; §8 holds the owner's
readings of the numbers (the budget, the 14 days, the wait) and of the reasons written in the lists.

### 5.3 Coverage

| S | Aspect | Test or goal | Break it by | Task |
| --- | --- | --- | --- | --- |
| S1 | normal | `test-rulelib.sh` `items-sum` | count one per call, as at `HEAD` | P1-1 |
| S1 | path | every `rules_*.py` row of `ci/goals.tsv` (`G-GX-LINT`, `G-GX-PUSH`) | leave a row on `checks` | P1-1 |
| S2 | empty | `test-rulelib.sh` `empty-input`, `exits0-only` | let `finish` pass on 0 items | P1-1 |
| S3 | boundary | `test-rulelib.sh` `want-of-zero` | ignore `of` | P1-1 |
| S4 | normal | `test-check-gates.sh` `rules-want-comprehension` | skip comprehensions in the scan | P1-1 |
| S4 | not applying | `rules-want-of`, `rules-want-plain` | report every `want` | P1-1 |
| S4 | path | `G-REPO-RULES-COUNT` on `HEAD`'s checkers | remove its row | P1-1 |
| S5 | data | `test-check-gates.sh` `lists-checks-pattern`; `grep -c 'checks, 0 failed\$' ci/goals.tsv` is 0 | accept `checks` in `lists` | P1-1 |
| S6 | normal | the five fixture cases of known counts (`api-header: 4 items, 0 failed`) | drop the `of=` given to one of the five | P1-1 |
| S6 | path | `G-API-HEADER`, `G-REND-VENDOR`, `G-CORE-STD-EMBED`, `G-BUNDLE-STABLE`, `G-REPO-LINT-BUDGET` pass on `HEAD` | remove the counting primitive given to one of the five | P1-1 |
| S7 | data | the self-tests of the four checkers and `test-rulelib.sh` (`G-REPO-SELFTESTS`) | write `checks` in one expected line | P1-1 |
| S8 | normal | `test-goals.sh` `lint-time-line` | drop the line | P1-2 |
| S9 | boundary | `test-pre-commit.sh` `budget-notice` | compare with `>=` 10 times the budget | P1-2 |
| S9 | side effects | `budget-notice` wants exit 0 | exit 1 on the notice | P1-2 |
| S10 | not applying | `test-pre-commit.sh` `budget-quiet` | print the notice always | P1-2 |
| S11 | path | `G-REPO-WORKFLOWS` (one lint step writing the file); the `agents` run of the gate P1-4 | keep the second lint | P1-2 |
| S12 | normal, empty | `test-rules-repo.sh` `lint-budget-file` | run the lint again; pass on a missing file | P1-2 |
| S13 | path | `test-goals.sh` `push-local-ci-env` | pass the variables to the runner only | P1-3 |
| S14 | not applying | `test-goals.sh` `push-local-skip` | let the runner read `GITHUB_ACTIONS` | P1-3 |
| S15 | normal | `test-goals.sh` `push-local-ci-env` | run the self-tests without the variables | P1-3 |
| S16 | not applying | `ci-skip-fails` in both self-tests | read `OZEN_CI_SKIPS_OK` without `GITHUB_ACTIONS` | P1-3 |
| S17 | data | `test-rules-repo.sh` `workflows-skips-ok` | drop the rule | P1-3 |
| S18 | data | `G-GX-DEAD` | keep one old line | P2-1 |
| S19 | data | `lint-form-kind-word`, `lint-short-sha`, `lint-five-words`, `lint-six-words` | accept a short SHA | P2-1 |
| S20 | data | `lint-unknown-sha`, `lint-not-in-history`, `lint-twice` | skip the history test | P2-1 |
| S21 | normal | `test-check-red-first.sh` `stale-red-first-exceptions` | compare with the newest green run instead of the tag | P2-1 |
| S21 | path | `G-REPO-EXCEPTIONS` (its row `--lint`) at commit time | remove the row | P2-1 |
| S22 | normal | `excused-count` | count excused commits as expecting | P2-1 |
| S23 | not applying | `excused-count` (the excused commit's test is not run) | run it | P2-1 |
| S24 | normal | `stale-selftest-exceptions` and its variants | skip the dead rule | P2-2 |
| S25 | data | `reason-kind-only` | accept a bare kind | P2-2 |
| S26 | normal | `stale-plan-deps-exceptions` and its `-unread` | test only that the text is in its file | P2-2 |
| S27 | normal | `stale-test-names-exceptions`, `stale-empty-parens-exceptions` and their `-unread` (both modes) | test only in `--empty-parens` | P2-2 |
| S28 | normal | `stale-lang-items-allow` and its `-named-file` | skip literals of named files | P2-2 |
| S29 | data | the excused counts in each self-test; the rows' pass patterns | print 0 excused | P2-2 |
| S30 | data | `exceptions-unlisted` | match only `*-exceptions.txt` | P2-2 |
| S31 | data | `exceptions-no-goal`, `exceptions-no-stale-case` | skip the self-test test | P2-2 |
| S32 | normal | `exceptions-ok`; `G-REPO-EXCEPTIONS` on `HEAD` | count lines as lists | P2-2 |
| S33 | normal | `star-plain-refused` | accept a plain reason of context `*` | P2-3 |
| S34 | boundary | `star-star-plain-refused` | test only `* \| PATH` | P2-3 |
| S35 | normal | `same-diff-pass` | compare with positions | P2-3 |
| S36 | normal | `same-diff-other`, `same-diff-status` | accept any difference | P2-3 |
| S37 | data | `same-diff-stale` | not count `same-diff` lines as taken | P2-3 |
| S38 | normal | `share-line` | round to integers | P2-3 |
| S39 | not applying | `context-star-plain-ok` | refuse every plain reason | P2-3 |
| S40 | normal | `public-file` | read only `scripts/` | P3-1 |
| S41 | path | `public-message` | ignore `OZEN_PUSH_RANGE` | P3-1 |
| S42 | data | `public-self` | write a pattern as the literal text | P3-1 |
| S43 | path | `personal-line`, `personal-message` | read only the added lines | P3-1 |
| S44 | path | `test-pre-push.sh` `prepush-goals` | keep the two names in the hook | P3-1 |
| S45 | path | `test-pre-push.sh` `remote-patterns` | read the pushed commit's list | P3-1 |
| S46 | data | `test-goals.sh` `prepush-gate`, `prepush-none`; `G-REPO-SETUP` | accept `--prepush` with no row | P3-1 |
| S47 | not applying | `est-version-no-release` | read only the estimates | P3-2 |
| S48 | normal | `est-version-raised`, `est-version-not-raised` | compare with `>=` | P3-2 |
| S49 | boundary | `est-version-raised-alone` | allow any version | P3-2 |
| S50 | not applying | `est-version-comment-only` | compare the raw text | P3-2 |
| S51 | normal | `speed-ok` | compare the sums of 5 | P3-3 |
| S52 | boundary | `speed-slower`, `speed-status`, `speed-no-tag` | pass when no tag | P3-3 |
| S51 | path | `G-CORE-SPEED` in `gate` of the gate P3-9 | lower the factor to 0.5 in a scratch run of the job's command | P3-3 |
| S53 | normal | `diag-registry-finding` | read only the count | P3-6 |
| S54 | boundary | `old` (15 days) | compare with `>= 15` days on dates | P3-4 |
| S55 | boundary | `recent`, `fourteen-days`, `hand-run` | read only `schedule` runs | P3-4 |
| S56 | empty | `empty-input` | exit 0 on no run | P3-4 |
| S57 | not applying | `gh-fails`, `unreadable` | exit 0 on a `gh` failure | P3-4 |
| S58 | path | `G-REPO-WORKFLOWS` (no step, the row's gate) | keep the step | P3-4 |
| S59 | path | `G-CORE-DETERMINISM` in the gate P3-9; D18's counts in §3 | drop `--jobs` | P3-6 |
| S60 | normal | `wait-short`, `wait-ok` | read the literal 3600 | P3-5 |
| S61 | boundary | `publish-timeout-short` | skip the timeout test | P3-5 |
| S62 | data | `G-REPO-WORKFLOWS` on `HEAD` (7,800 ≥ 60 × 73.3) | set the wait back to 3600 | P3-5 |
| S63 | normal | `test-run-props.sh` `all-tests` | skip the second test | P3-7 |
| S63 | empty | `test-run-props.sh` `empty-input` | pass on no test | P3-7 |
| S64 | path | `all-tests` (the fixture adds a test with no row) | list the tests in the script | P3-7 |
| S65 | data | §5.2's last `grep` lists only `scripts/core-configs.txt` and the self-tests' fixtures (`scripts/test-run-unit.sh`) | leave one copy | P3-7 |
| S66 | boundary | `test-build-configs.sh` (three of four built: fails) | keep the literal 4 | P3-7 |
| S67 | normal | `test-props.sh` per test | a fake `ozen` that keeps the property | P2-4 |
| S68 | empty | `test-props.sh` `empty-input` | let a property test's copy pass with 0 cases | P2-4 |
| S69 | data | `G-REPO-SELFTEST-COVERAGE` | keep a `tests/props` exception | P2-4 |
| S70 | data | `G-REPO-PLANS-INDEX` on `HEAD` | leave the paragraph between rows | P3-8 |
| S71 | data | `ended-row-outside`, `ended-cells`, `ended-file-present` | read only the first table row | P3-8 |
| S72 | invariant | `G-GX-SAME` | change one phrase of `phrases/en.ftl` in a scratch commit | every gate |
| S73 | invariant | `G-GX-SURFACE` | touch a file of `core/` | every gate |
| S74 | invariant | `G-GX-VERSIONS` | run `scripts/bump-version.sh` | every gate |
| S75 | cost | `G-GX-LINT-TIME` | add a lint goal that sleeps 3 s | every gate from P1-4 |
| S76 | invariant | `G-GX-PUBLIC` | a message with a path under `/hom[e]/` | every gate |
| S77 | data | `G-GX-STANDING` | give a new goal the gate `plan:` | P4-2 |
| S78 | documents | §5.2's `grep -c` of `docs/gates.md` | leave out a goal's paragraph | P4-2 |
| S79 | not applying | `test-check-gates.sh` `rules-want-any-len` | report `any(` too | P1-1 |
| S80 | persistence | `test-rules-repo.sh` `lint-budget-stale` | read the time without the SHA | P1-2 |
| S81 | order | `test-goals.sh` `push-local-lint-budget` | run the lint after the goals | P1-2 |
| S82 | data | `test-goals.sh` `lint-time-lint2` | count the goals of the table, not those run | P1-2 |
| S83 | path | `test-goals.sh` `push-local-contributor`; `test-rules-repo.sh` `noreply-simulated-ci` | pass `GITHUB_REPOSITORY` without `OZEN_MAINTAINER` | P1-3 |
| S84 | path | `test-goals.sh` `push-local-lint2` | give the child runner `GITHUB_ACTIONS` | P1-3 |
| S85 | data | `test-check-red-first.sh` `stale-no-expectation` | skip the expectation test in `--lint` | P2-1 |
| S86 | order | `test-check-red-first.sh` `since-success-after-tag` | start at the green run only | P2-1 |
| S87 | normal | `test-check-limit-pairs.sh` `stale-limit-bounds` | skip the dead rule | P2-2 |
| S88 | order | `test-compare-outputs.sh` `same-diff-order` | take the first run to finish | P2-3 |
| S89 | data | `test-compare-outputs.sh` `key-twice` | keep the last line, as at `HEAD` | P2-3 |
| S108 | normal | `mask-span-shift`, `mask-other-change` | mask the second build only | P2-3 |
| S109 | path | `mask-same-diff` | ignore the text after the mask | P2-3 |
| S110 | boundary | `mask-bad-pattern` | skip `except`'s pattern rules for a mask | P2-3 |
| S90 | empty, data | `public-empty-list`, `public-bad-regex`, `public-outside-subset`, `personal-empty-list` | pass on an empty list | P3-1 |
| S91 | data | §5.2's `printf … \| grep -cEf` by hand at P3-1 | write the patterns without the home folder | P3-1 |
| S92 | path | `test-pre-push.sh` `prepush-gate-dropped` | read the pushed tree's table | P3-1 |
| S93 | data | `est-version-new-file` | read two named files | P3-2 |
| S94 | empty | `est-version-no-tag` | pass with no tag | P3-2 |
| S95 | cost | `test-goals.sh` `push-local-speed-alone` | run it in the pool | P3-3 |
| S96 | path | `test-check-gates.sh` `gate-job-without-goals`; the `gate` job's run of the gate P3-9 | drop the step | P3-3 |
| S97 | not applying | `test-check-schedule-age.sh` `push-run-only` | read every event | P3-4 |
| S98 | boundary | `fourteen-days` (14 days 23 hours) | round up | P3-4 |
| S99 | data | `G-REPO-WORKFLOWS` reads the row's tier; `grep -P '^G-REPO-SCHEDULE-AGE\tagents\tmaintainer\t' ci/goals.tsv` | give it the tier `all` | P3-4 |
| S100 | boundary | `wait-no-timeout`, `wait-tag-if` | count a job without a timeout as 0 | P3-5 |
| S101 | data | `test-props.sh` `unlisted-test` | list the tests in the script | P2-4 |
| S102 | documents | §5.2's `grep -cE` of the old phrases | leave `within 60 seconds` | P4-2 |
| S103 | invariant | `G-GX-SURFACE`'s `mixed` | one commit of `docs/x.md` and `docs/gates.md` | every gate |
| S104 | path | the fixture cases of `release-published`, `fuzz`, `plat-ios`, `plat-android`; the hand run of P1-4 | leave one of their rows on `checks` | P1-1, P1-4 |
| S105 | normal, empty | `test-run-cli-tests.sh` `only-case`, `only-unknown` | run every case under `--only` | P2-1 |
| S106 | path | `test-check-red-first.sh` `cannot-run-at-commit` (a fixture runner that exits 2 at the commit and at its parent) | count any non-zero exit at the parent as red, as at `HEAD` | P2-1 |
| S107 | path | `test-check-red-first.sh` `sample-alone` (a fixture of two samples, one new) | pass `--only` to `check.py` | P2-1 |


Aspects that do not apply: time and order apply to S9, S54 and S60 (the budget, the 14 days, the wait), covered
above; persistence applies to the lists, the table and the lint's time file (S80), whose rows are read again at each
run. Platforms: the jobs run on Linux runners, but the commit-time lint also runs on a contributor's macOS
(`scripts/setup.sh` supports Darwin); the new lint goals read files and git only, in Python, and
`check-schedule-age.sh` leaves GNU `date` (S98), so no new check depends on GNU tools; a macOS run of the lint is not
part of any gate and is handed on nowhere, since no job runs on macOS for the lint.

The audit at writing (2026-12-17, a subagent that read §1, §3, §4, §8 and the gates' code at `HEAD`, and ran
`G-GX-SURFACE`, `G-GX-VERSIONS`, `G-GX-DEAD`, `G-GX-STANDING` and `G-GX-PUBLIC` with `START` at `HEAD~8`) gave 36
findings: 6 high, 15 medium, 11 low and 4 items of §8. Each is a row of the table above or answered here:

- High: the simulated variables reached the child runners and made a contributor a maintainer (H1): D9, S83, S84.
  `G-REPO-LINT-BUDGET` failed under `--push-local` and read a stale file (H2): D8, S80, S81. A dead line after every
  green run turned the next push of anyone red (H3): D10 rewritten (a release makes lines dead), S21, S86, R1. The
  self-tests' dead-line cases were not named `stale` (H4): D11, S31, P2-2. The rows of the schedule and tag jobs ran at
  no gate of the plan (H5): S104, P1-4. "No file names a configuration" could not hold (H6): D19, S65.
- Medium: a `want` over a collection through a name (M1): D7, S4, S79, §3. The counts of S6 (M2): S6, its cases.
  Mixed commits (M3): S103; a commit of plan G that also changes a product file is still left out of `surface`, since
  this plan cannot tell plan G's commits but by their folders. The scheduled run's tier, its push run and its route
  (M4): D16, S97, S99. `G-CORE-SPEED`'s CPUs and the `gate` job's step (M5): D15, S95, S96. `G-REPO-EST-VERSION`'s
  files and tags (M6): D14, S93, S94. The patterns' list (M7): D13, S90. The pre-push hook's table (M8): D13, S92.
  `limit-bounds.txt` and `separation-rules.txt` (M9): D11, S87, §3. A line that excuses no expectation (M10): D10,
  S85. A SHA changed by a rebase (M11): D5. Old phrases of `docs/gates.md` (M12): S102. macOS (M13): the paragraph
  above, S98. `G-GX-SAME`'s exit status and lines (M14): §5. Property tests without a fake (M15): S101.
- Low: the 19 cases of `test-rulelib.sh` (L1): §3. Boundaries (L2): `lint-five-words`, `lint-six-words`,
  `reason-two-words`, `reason-three-words`, `budget-exact`, `share-rounding`, `fourteen-days`. `OZEN_LINT_BUDGET_MS`
  (L3): D8, S9. The lint2 goals in `N` (L4): S82. The first run of `same-diff` (L5): S88. A key twice (L6): S89. The
  first push after P3-1 runs the remote's older checker without the patterns (L7): answered: `G-GX-PUBLIC` reads the
  whole range at each gate, P3-1's push included. `G-GX-PUBLIC` writes its patterns again (L8): answered: the plan's
  goal must hold before the list exists, and it leaves with this file. `OZEN_CI_SKIPS_OK` set by a script (L9): S17. A
  job without a timeout, or not run on a tag (L10): S100. `diag-registry`'s own checks (L11): §3, S53.
- §8: the reasons' history (E1): S85 and the first item of §8 narrowed. How often 14 days bites (E2): P3-4 counts the
  gaps. The estimates' model code (E3): the item's reason rewritten as the cost the owner weighs. The home folder and
  the clone's path (E4): S91, the last item of §8 narrowed.

After the audit, plan C's writer found that `check-red-first.sh` passes `--only` to two runners that refuse it, so
every new CLI case and sample was counted red; it is D21, S105 to S107, P2-1. Plan G's writer then named a use of
the wide lines: its removal of std definitions moves spans in every context; D12 gained `mask` for it (S108 to S110).

| S4 | data | `test-check-gates.sh` `rules-want-tuple`, `rules-want-annotated`, `rules-want-binop`, `rules-want-binop-set`, `rules-want-nested` | bind a name by a plain assignment only, in the innermost function | P4-1 |
| S4 | boundary | `rules-want-not-any`, `rules-want-not-len-eq`, `rules-want-len-zero-name`, `rules-want-not-len`; `rules-want-format` (a `%` of a string: none) | stop at `any(` without reading the `not` | P4-1 |
| S15 | path | `test-goals.sh` `push-local-selftest-ci-fails` | report the self-tests as passed | P4-1 |
| S17 | data | `test-rules-repo.sh` `workflows-skips-ok-stale-exclude` | exclude by a pathspec, which matches nothing silently | P4-1 |
| S21 | order | `test-check-red-first.sh` `stale-red-first-exceptions-newest-tag` (`v0.9.0`, `v0.10.0`) | sort the tags ascending, or as text | P4-1 |
| S24 | data | `test-check-selftests.sh` `stale-selftest-exceptions-empty-input-not-a-test` | read an empty-input line only against the tests that have the case | P4-1 |
| S35 | normal | `test-compare-outputs.sh` `same-diff-status-mixed` | compare the new build's status, not its change | P4-1 |
| S35 | boundary | `test-compare-outputs.sh` `same-diff-timeout` | give a run that timed out an empty difference | P4-1 |
| S41 | path | `test-rules-repo.sh` `public-message-older` | read the range's last message only | P4-1 |
| S43 | data | `test-check-push-range.sh` `personal-after-tab`, `address-after-tab` | keep an added line up to its first tab | P4-1 |
| S47 | order | `test-rules-repo.sh` `est-version-two-digit` | take the newest tag by text | P4-1 |
| S48 | boundary | `test-rules-repo.sh` `est-version-two-digit-raised` | compare the versions as text | P4-1 |
| S59 | normal | `test-rules-core.sh` `determinism-second-run`, `determinism-samples-jobs` | digest once per configuration; drop `--jobs` | P4-1 |
| S71 | data | `test-check-gates.sh` `ended-escaped-bar` | split the cells on every bar | P4-1 |
| S83 | path | `test-goals.sh` `push-local-lint-maintainer` | read only the lint's `skipped (need …)` lines | P4-1 |
| S86 | order | `test-check-red-first.sh` `since-success-after-run`, `since-success-push-runs` | always start at the tag; read the runs of every event | P4-1 |
| S106 | path | `test-check-red-first.sh` `removed-later-in-range`, `renamed-later-in-range` | run a test that a later commit removed at the end of the range | P4-1 |
| S108 | boundary | `test-compare-outputs.sh` `mask-status` | skip the exit status when both outputs are masked | P4-1 |
| S109 | path | `test-compare-outputs.sh` `mask-same-diff-mask-only` (the run the mask makes equal first by (context, path), and not first) | take a run the mask makes equal as a run of `same-diff` | P4-1 |
| S111 | path | `test-check-red-first.sh` `removed-later-in-range`, `renamed-later-in-range` | run a removed test; count a rename as a new test | P4-1 |

The audit P4-1 (2026-12-17, four subagents over §4.1–§4.12 and the range's code, each break tried in a scratch copy)
found seven faults, each fixed with its case first: a personal path or an address after a tab of an added line
(S43); a run the mask makes equal taken as a run of `same-diff` (S109); a new test removed or renamed later in the
range reported `cannot run` (S106, S111); the lint's maintainer-tier goals missing from `--push-local`'s list (S83); an
`empty-input` line that excuses no self-test (S24); `want`s over a collection bound by a tuple, an annotation, an
operation or an outer function, and `not any(`, `not len(`, `len(NAME) == 0` (S4); an exclusion of the
`OZEN_CI_SKIPS_OK` rule that matches no file (S17). It pinned S15, S21, S35, S41, S47, S48, S59, S71, S86 and S108,
which a break left green. Left as they are: `v*` names a release tag here, as `release.yml`'s trigger does (S21);
`lang-items-allow.txt`'s weaker dead rule (S28, `allow-literal-not-a-name`); file names are not read for personal
paths (S40, none match today); white space inside a string literal of the estimates is normalised (S50); the speed's
factor and slack are not pinned near the boundary, since a timed case would be noisy (S51, S52); `run-props.sh` passes
a test with 0 cases when the sum is at least 1, which `test-props.sh`'s `empty-input` holds (S63).

---

## 6. Phases and tasks

Each phase gate runs `G-GX-PUSH`, `G-GX-SAME`, `G-GX-SURFACE`, `G-GX-VERSIONS`, `G-GX-PUBLIC`, `G-GX-LINT-TIME` (from
P1-4), `G-GX-DEAD` (from P2-5), `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads `G-GX-CI` before the next phase.
Reports name each place: "Linux here: goals pass. The CI jobs: in CI". A test's mutation check (§5.3, "Break it by")
is part of each task's done condition: the break makes the test fail and the undo makes it pass, recorded as a
self-test case or one line of the commit message. A task that writes `docs/gates.md` writes only the paragraph of
its rule.

### Phase 0 — start

| ID | Task | Done when |
| --- | --- | --- |
| P0-1 | D7 to D21 were decided on 2026-12-17 (§2); P0-1 checks them again against the facts at the range start (§3.1); commit this file and the overview item (``- `plans/ozen-gate-exceptions.md`: the gates' exceptions, dead lines, counts of items and the rules the plans made again (plan A); goals `G-GX-*`. In progress.``, generated files included); record the range start and the not-run goals in §9; §3.1's confirmation for P0-1 | `grep -c '^### D[0-9]*\. .*\[decided\]' plans/ozen-gate-exceptions.md` is 22, `grep -c '^### D[0-9]*\. .*\[open\]'` on the same is 0, `grep -c '^- \*\*Decision:\*\*'` is 22; the range start equals `git rev-parse HEAD~1` at that commit; the two commands of §5.3's check give nothing and 0; `G-GX-LINT` |
| P0-2 | Phase gate (push of the start) | `G-GX-CI` |

### Phase 1 — the count and the runner

| ID | Task | Done when |
| --- | --- | --- |
| P1-1 | D7: the cases of `test-rulelib.sh`, `test-check-gates.sh` and the four `test-rules-*.sh` first; `rulelib.py` (`items`, `of`), the five subcommands of S6, the `want`s over collections given `of`, `check-gates.py rules` and `lists`, every row of `ci/goals.tsv` (D5), `G-REPO-RULES-COUNT`, `docs/gates.md`'s paragraph on subcommands (`:48-52`) (S1–S7) | its cases fail at the parent and pass; `G-GX-LINT`; `scripts/goals.sh --local G-REPO-SELFTESTS`; `G-REPO-RULES-COUNT` |
| P1-2 | D8: the cases first; the `lint:` line in `goals.py`, the notice in `.githooks/pre-commit`, the one lint run and the file in `agents.yml`, `lint_budget` reading it, `G-REPO-WORKFLOWS`' check of the step; `docs/gates.md` (hooks, the `agents` job); §3.1's confirmation for P1-2 (S8–S12) | its cases fail at the parent and pass; `G-GX-LINT`; `G-REPO-WORKFLOWS` |
| P1-3 | D9: the cases first; `goals.py`'s `push_local` environment, `OZEN_CI_SKIPS_OK` in `check-selftests.sh` and `run-cli-tests.sh`, `G-REPO-WORKFLOWS`' refusal; `docs/gates.md` (`--push-local`) (S13–S17) | its cases fail at the parent and pass; `G-GX-PUSH` |
| P1-4 | Phase gate; then a hand run of `ci.yml` (`gh workflow run ci.yml --ref main`), whose `fuzz` and `platforms` run the rows of S104 (S104) | `G-GX-PUSH`, `G-GX-SAME`, `G-GX-SURFACE`, `G-GX-VERSIONS`, `G-GX-PUBLIC`, `G-GX-LINT-TIME`, `G-GX-CI`; the hand run's `fuzz` and `platforms` succeeded |

### Phase 2 — exceptions

| ID | Task | Done when |
| --- | --- | --- |
| P2-1 | D10, D21: the cases of `test-check-red-first.sh` and `test-run-cli-tests.sh` first; `check-red-first.sh` (`--lint`, stale lines, the range after the newest tag, the excused count, the run at the commit, the sample alone), `run-cli-tests.sh --only`; remove the 176 lines and write the form's header comment; `G-REPO-RED-FIRST`'s pass pattern; `G-REPO-EXCEPTIONS`' second row; `docs/gates.md` (the two tiers) (S18–S23, S85, S86, S105–S107) | its cases fail at the parent and pass; `G-GX-DEAD`; `check-red-first.sh --lint`; `G-REPO-EXCEPTIONS` |
| P2-2 | D11: the cases first, the three cases §3 names renamed `stale-STEM`; the dead rules of `check-selftests.sh`, `check-gates.py plans`, `check-test-names.py`, `check-lang-items.py`, `check-limit-pairs.py`; the excused counts of the checkers of §3's table and their rows; `check-gates.py exceptions` and `G-REPO-EXCEPTIONS`' first row; reasons of at least 3 words in `selftest-exceptions.txt`; §3.1's confirmation for P2-2; `docs/gates.md` (writing goals) (S24–S32) | its cases fail at the parent and pass; `G-REPO-EXCEPTIONS`; `G-GX-LINT` |
| P2-3 | D12: the cases of `test-compare-outputs.sh` first; `same-diff`, `mask`, the refusal, the share in `compare-outputs.py`; `docs/gates.md` (the comparison, `:117-134`) (S33–S39, S88, S89, S108–S110) |
 its cases fail at the parent and pass; `scripts/goals.sh --local G-REPO-SELFTESTS`; `G-GX-SAME` |
| P2-4 | K8-6: `scripts/test-props.sh` with its fakes; the lines of `scripts/selftests.txt`; the eight lines of `selftest-exceptions.txt` removed (S67–S69) | the test passes and each fake that keeps its property makes its case fail; `G-REPO-SELFTEST-COVERAGE`; `G-REPO-EXCEPTIONS` |
| P2-5 | Phase gate | `G-GX-PUSH`, `G-GX-SAME`, `G-GX-SURFACE`, `G-GX-VERSIONS`, `G-GX-PUBLIC`, `G-GX-LINT-TIME`, `G-GX-DEAD`, `G-GX-CI` |

### Phase 3 — lasting rules

| ID | Task | Done when |
| --- | --- | --- |
| P3-1 | D13: the cases first; `scripts/personal-patterns.txt`, `rules_repo.py public`, `check-push-range.sh`, the gate `prepush` in `goals.py` and `check-gates.py`, `.githooks/pre-push` (the remote's rows), the rows; `docs/gates.md` (hooks and addresses) (S40–S46, S90–S92) | its cases fail at the parent and pass; `G-REPO-PUBLIC`; `G-REPO-SETUP`; `scripts/goals.sh --prepush`; `printf '%s\n' "$HOME" "$PWD" \| grep -cEf <(grep -v '^#' scripts/personal-patterns.txt \| cut -f1)` is 2 |
| P3-2 | D14: the cases first; `rules_repo.py est-version` and its row; `docs/gates.md` (releases) (S47–S50) | its cases fail at the parent and pass; `G-REPO-EST-VERSION` |
| P3-3 | D15: §3.1's confirmation for P3-3; the cases first; `rules_core.py speed`, the row, the steps `goals.sh --job gate` and the upload `goals-gate` in `ci.yml`'s `gate`, `G-CORE-SPEED` alone in `push_local`; `docs/gates.md` (CI) (S51, S52, S95, S96) | its cases fail at the parent and pass; `scripts/goals.sh --local G-CORE-SPEED` |
| P3-4 | D16: the count of gaps of more than 14 days written in §3; the cases first; `check-schedule-age.sh` (in Python's dates), its row (tier `maintainer`), the step removed from `agents.yml`, `G-REPO-WORKFLOWS`; `docs/gates.md` (the `agents` job) (S54–S58, S97–S99) | its cases fail at the parent and pass; `G-REPO-WORKFLOWS`; `scripts/goals.sh --local G-REPO-SCHEDULE-AGE` |
| P3-5 | D17: the cases first; `release.yml`'s wait and `timeout-minutes`, `rules_repo.py workflows`; `docs/gates.md` (releases) (S60–S62) | its cases fail at the parent and pass; `G-REPO-WORKFLOWS` |
| P3-6 | D6, D18: the case of `test-rules-core.sh` first; `diag-registry` with the whole pattern and the first row removed; D18's measurement written in §3, then `G-CORE-DETERMINISM` by D18's rule (S53, S59) | its case fails at the parent and passes; `G-CORE-DIAG-REGISTRY`; `scripts/goals.sh --local G-CORE-DETERMINISM` |
| P3-7 | D19: the cases first; `scripts/core-configs.txt`, its readers, `scripts/run-props.sh`, the rows of `G-CORE-PROPS`, `G-CORE-FLAGS`, `G-CORE-BUILD` (S63–S66) | its cases fail at the parent and pass; `G-GX-PUSH` (which builds the four configurations) |
| P3-8 | D20: the cases of `test-check-gates.sh` first; `check-gates.py ended`, its row, its line of `plan-deps-exceptions.txt`; `plans/README.md`'s paragraph above the table (S70, S71) | its cases fail at the parent and pass; `G-REPO-PLANS-INDEX` |
| P3-9 | Phase gate | `G-GX-PUSH`, `G-GX-SAME`, `G-GX-SURFACE`, `G-GX-VERSIONS`, `G-GX-PUBLIC`, `G-GX-LINT-TIME`, `G-GX-DEAD`, `G-GX-CI` |

### Phase 4 — the audit and the end

| ID | Task | Done when |
| --- | --- | --- |
| P4-1 | Audit: a subagent reads §1, §4, §8, the lists of §3 and §4.13, the cases written, and lists claims and aspects missing from §5.3 and items of §8 a command could decide; each is added or answered at the end of §5.3, and a fault it finds is fixed with its case first | the two commands of §5.3's check give nothing and 0; the goals of each fix |
| P4-2 | Last gate: `G-GX-PUSH`, `G-GX-SAME`, `G-GX-SURFACE`, `G-GX-VERSIONS`, `G-GX-PUBLIC`, `G-GX-LINT-TIME`, `G-GX-DEAD`, `G-GX-STANDING`, §5.2's two `grep -c` of `docs/gates.md`; push (S77, S78, S102) | the goals; `G-GX-CI` |
| P4-3 | The commit that records the end in §9, moves this file to a row of `plans/README.md`'s table and removes the overview item; push (D22) | after it, `test ! -e plans/ozen-gate-exceptions.md`, `grep -c 'ozen-gate-exceptions' .rulesync/rules/overview.md` is 0, `G-REPO-PLANS-INDEX`, `grep -c 'G-GX-' ci/goals.tsv` is 0, `G-GX-PUBLIC`, and `G-GX-CI` |

The check of §5.3 (the S items of §4 each have a row of §5.3; each item of §8 has its reason):

```bash
P=plans/ozen-gate-exceptions.md
diff <(sed -n '/^## 4\./,/^## 5\./p' "$P" | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' "$P" | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)
sed -n '/^## 8\./,/^## 9\./p' "$P" | grep '^- ' | grep -vc 'Reason a command cannot decide:'
```

---

## 7. Dependencies and files

| ID | Depends on | Files |
| --- | --- | --- |
| P0-1 | — | this file, `.rulesync/rules/overview.md`, the generated agent files |
| P0-2 | P0-1 | — (push) |
| P1-1 | P0-2, D7 | `scripts/rulelib.py`, `scripts/test-rulelib.sh`, `scripts/rules_{repo,docs,core,build}.py`, `scripts/test-rules-{repo,docs,core,build}.sh`, `scripts/check-gates.py`, `scripts/test-check-gates.sh`, `ci/goals.tsv`, `docs/gates.md` |
| P1-2 | P1-1, D8 | `scripts/goals.py`, `scripts/test-goals.sh`, `.githooks/pre-commit`, `scripts/test-pre-commit.sh`, `.github/workflows/agents.yml`, `scripts/rules_repo.py`, `scripts/test-rules-repo.sh`, `ci/goals.tsv`, `docs/gates.md` |
| P1-3 | P1-2, D9 | `scripts/goals.py`, `scripts/test-goals.sh`, `scripts/check-selftests.sh`, `scripts/test-check-selftests.sh`, `scripts/run-cli-tests.sh`, `scripts/test-run-cli-tests.sh`, `scripts/rules_repo.py`, `scripts/test-rules-repo.sh`, `docs/gates.md` |
| P1-4 | P1-3 | this file (§9) |
| P2-1 | P1-4, D10, D21 | `scripts/check-red-first.sh`, `scripts/test-check-red-first.sh`, `scripts/run-cli-tests.sh`, `scripts/test-run-cli-tests.sh`, `scripts/red-first-exceptions.txt`, `ci/goals.tsv`, `docs/gates.md` |
| P2-2 | P2-1, D11 | `scripts/check-selftests.sh`, `scripts/test-check-selftests.sh`, `scripts/selftest-exceptions.txt`, `scripts/check-gates.py`, `scripts/test-check-gates.sh`, `scripts/check-test-names.py`, `scripts/test-check-test-names.sh`, `scripts/check-lang-items.py`, `scripts/test-check-lang-items.sh`, `scripts/check-unknowns.py`, `scripts/test-check-unknowns.sh`, `scripts/check-english.sh`, `scripts/test-check-english.sh`, `scripts/check-libc-calls.py`, `scripts/test-check-libc-calls.sh`, `scripts/check-limit-pairs.py`, `scripts/test-check-limit-pairs.sh`, `scripts/rules_core.py`, `scripts/test-rules-core.sh`, the lists of §3's table (dead lines), `ci/goals.tsv`, `docs/gates.md`, this file (§3) |
| P2-3 | P1-4, D12 | `scripts/compare-outputs.py`, `scripts/test-compare-outputs.sh` |
| P2-4 | P2-2 | `scripts/test-props.sh`, `scripts/selftests.txt`, `scripts/selftest-exceptions.txt` |
| P2-5 | P2-1–P2-4 | this file (§9) |
| P3-1 | P2-5, D13 | `scripts/personal-patterns.txt`, `scripts/rules_repo.py`, `scripts/test-rules-repo.sh`, `scripts/check-push-range.sh`, `scripts/test-check-push-range.sh`, `scripts/goals.py`, `scripts/test-goals.sh`, `scripts/check-gates.py`, `scripts/test-check-gates.sh`, `.githooks/pre-push`, `scripts/test-pre-push.sh`, `ci/goals.tsv`, `docs/gates.md` |
| P3-2 | P3-1, D14 | `scripts/rules_repo.py`, `scripts/test-rules-repo.sh`, `ci/goals.tsv`, `docs/gates.md` |
| P3-3 | P3-1, D15 | `scripts/rules_core.py`, `scripts/test-rules-core.sh`, `scripts/goals.py`, `scripts/test-goals.sh`, `scripts/check-gates.py`, `scripts/test-check-gates.sh`, `ci/goals.tsv`, `.github/workflows/ci.yml` (`gate`), `docs/gates.md` |
| P3-4 | P3-2, D16 | `scripts/check-schedule-age.sh`, `scripts/test-check-schedule-age.sh`, `.github/workflows/agents.yml`, `scripts/rules_repo.py`, `scripts/test-rules-repo.sh`, `ci/goals.tsv`, `docs/gates.md` |
| P3-5 | P3-4, D17 | `.github/workflows/release.yml`, `scripts/rules_repo.py`, `scripts/test-rules-repo.sh`, `docs/gates.md` |
| P3-6 | P3-3, D18 | `scripts/rules_core.py`, `scripts/test-rules-core.sh`, `ci/goals.tsv`, `.github/workflows/ci.yml` (`determinism`, if its CPUs need it), this file (§3) |
| P3-7 | P3-6, D19 | `scripts/core-configs.txt`, `scripts/build-core.sh`, `scripts/build-configs.sh`, `scripts/test-build-configs.sh`, `scripts/goals.py`, `scripts/test-goals.sh`, `scripts/rules_core.py`, `scripts/test-rules-core.sh`, `scripts/run-props.sh`, `scripts/test-run-props.sh`, `scripts/selftests.txt`, `ci/goals.tsv`, `docs/gates.md` |
| P3-8 | P3-3, D20 | `scripts/check-gates.py`, `scripts/test-check-gates.sh`, `scripts/plan-deps-exceptions.txt`, `ci/goals.tsv`, `plans/README.md` |
| P3-9 | P3-1–P3-8 | this file (§9) |
| P4-1 | P3-9 | this file; for its findings, the files of the part they concern |
| P4-2 | P4-1 | this file (§9) |
| P4-3 | P4-2 | this file, `plans/README.md`, `.rulesync/rules/overview.md`, the generated agent files |

Beside each other, each in its own worktree: P2-3 with P2-1 and P2-2 (it touches only the comparison tool and its
self-test); after P3-3, P3-8 with P3-6 and P3-7, and the chain P3-2 → P3-4 → P3-5 with the chain P3-6 → P3-7, each
writing `ci/goals.tsv` on different rows (the later one rebases, D5). Phase 1's tasks run in order: P1-2 and P1-3 both change `scripts/goals.py`, and P1-1 changes every row.
Phase 3's chain P3-1 → P3-2 → P3-4 → P3-5 shares `scripts/rules_repo.py`; P3-1 → P3-3 → P3-6 → P3-7 share
`scripts/goals.py` and `scripts/rules_core.py`; P3-8 waits for P3-1 and P3-3 too, which write `check-gates.py`.

---

## 8. Handed to the user

- Whether the reasons written in `scripts/red-first-exceptions.txt` after P2-1 say truly why each test cannot fail first; `--lint` holds their form (S19) and that each line's commit adds an expectation (S85), and `G-REPO-RED-FIRST` that the test is green at its parent — Reason a command cannot decide: whether a sentence explains a test's history is a person's reading.
- Whether the commit-time budget of 10,000 ms and D8's runner limit are the right numbers once the five new lint goals run (`G-GX-LINT-TIME` measures them) — Reason a command cannot decide: the budget is how long the owner is willing to wait at a commit, a preference that Q12 set and the owner may change.
- Whether 14 days (D16) and the wait of 7,800 s (D17) are acceptable as they bite: a red `agents` run on every push after two missed Mondays, and a release that may wait two hours — Reason a command cannot decide: they trade the owner's waiting time against the risk of a skipped check, which is a choice, not a fact.
- Whether `G-REPO-EST-VERSION` should also see the estimates' model code in `core/` (D14's alternative): two builds compared with `scripts/compare-outputs.py` would tell a change of an estimate from a refactor, at the cost of two builds in CI for each push — Reason a command cannot decide: whether that cost is worth a version rule on the model code is the owner's choice, not a fact a run shows.
- Whether the patterns of `scripts/personal-patterns.txt` cover every private name the owner uses beyond the home folder and the clone's path, which P3-1 checks (S91) — Reason a command cannot decide: which other names are private is the owner's knowledge.


---

## 9. Record

Only four kinds of line: the range start, the phase gates, the changed outputs (`- Changed output: CONTEXT | PATH |
REASON`; none are expected, D2) and the end. Facts found while working change §3, §4 and §5 directly.

- Range start: 345606957e9a854738a98afccf4edea4384fafa8
- Not run on this machine (`G-GX-PUSH`), the 11 goals of CI-only tools:
  - `G-REPO-TOOLS (need pinned)`
  - `G-REPO-TOOLS-CI (need env:OZEN_ARTIFACTS)`
  - `G-PLAT-LINUX (need swiftc java javac)`
  - `G-PLAT-WASM (need google-chrome)`
  - `G-REND-BROWSER-SAFE (need google-chrome)`
  - `self-test bindings/android/emulator-test.sh of gate (need javac)`
  - `self-test bindings/android/jvm-test.sh of gate (need swiftc)`
  - `self-test bindings/linux/swift-test.sh of gate (need swiftc)`
  - `self-test bindings/wasm/worker-test.sh of wasm (need ozen-wasm)`
  - `self-test renderers/tools/browser-test.sh of wasm (need google-chrome)`
  - `self-test scripts/make-release.sh of wasm (need ozen-wasm)`
- Phase gate P0: push `e078f8a9` (the start); ci.yml run 49947585237 and agents.yml run 49947585378 succeeded.
- Phase gate P1-4: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-GX-SAME` `compare: 2561 contexts, 80582 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; `G-GX-SURFACE` `surface: 0, mixed: 0`; `G-GX-VERSIONS` `versions: 3 files, 0 changed`; `G-GX-PUBLIC` `public: 0 0`; `G-GX-LINT-TIME` `lint-time: 6677 ms, 44 -> 45 goals`; push `f63a68ac`; ci.yml run 49969430518 and agents.yml run 49969430560 succeeded.
- Hand run after P1-4 (S104): ci.yml run 49972770842 (`workflow_dispatch`, `f63a68ac`) succeeded, `fuzz`, `ios`, `android` and `platforms` included.
- Phase gate P2-5 (with P3-1 and P3-2 taken in before it): `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-GX-SAME` `compare: 2561 contexts, 80582 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; `G-GX-SURFACE` `surface: 0, mixed: 0`; `G-GX-VERSIONS` `versions: 3 files, 0 changed`; `G-GX-PUBLIC` `public: 0 0`; `G-GX-LINT-TIME` `lint-time: 6914 ms, 44 -> 48 goals`; `G-GX-DEAD` `dead: 0 of 0`; push `097d8581`; ci.yml run 49979783909 and agents.yml run 49979783771 succeeded.
- Phase gate P3-9: `push-local: 54 goals, 54 passed, 0 failed, 11 not run` (the two new goals of `G-CORE-SPEED` and `G-REPO-SCHEDULE-AGE` count; `G-CORE-SPEED` ran last and alone); `G-GX-SAME` `compare: 2561 contexts, 80582 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; `G-GX-SURFACE` `surface: 0, mixed: 0`; `G-GX-VERSIONS` `versions: 3 files, 0 changed`; `G-GX-PUBLIC` `public: 0 0`; `G-GX-LINT-TIME` `lint-time: 6415 ms, 44 -> 49 goals`; `G-GX-DEAD` `dead: 0 of 0`; push `107c79c8`; ci.yml run 49988836609 (of `13f6bfea`, the newest commit outside `plans/`) and agents.yml run 49991049218 succeeded.
- Phase gate P4-2 (after the audit P4-1's seven repairs): `push-local: 54 goals, 54 passed, 0 failed, 11 not run`; `G-GX-SAME` `compare: 2561 contexts, 80582 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; `G-GX-SURFACE` `surface: 0, mixed: 0`; `G-GX-VERSIONS` `versions: 3 files, 0 changed`; `G-GX-PUBLIC` `public: 0 0`; `G-GX-LINT-TIME` `lint-time: 6378 ms, 44 -> 49 goals`; `G-GX-DEAD` `dead: 0 of 0`; `G-GX-STANDING` `standing: 7 goals, 0 missing, 0 plan rows`; `docs/gates.md` names each new goal and `prepush`, and none of S102's phrases; push `1e509683`; ci.yml run 49996808966 and agents.yml run 49996809112 succeeded.
- End (2026-12-17): a subcommand's summary counts the items it examined and fails on none, and `G-REPO-RULES-COUNT` refuses a `want` over a collection without `of=`; the lint prints its time against a budget of 10 s and runs once in `agents`; `--push-local` gives the checks CI's variables; the 176 dead lines of the red-first list left, a line is held to `SHA cannot fail first because REASON` and a dead line of any exception list fails, with `G-REPO-EXCEPTIONS` keeping the list of lists; the comparison refuses a plain line of every context and gains `same-diff` and `mask`; the property tests have a self-test and one runner; `G-REPO-PUBLIC` (with the gate `prepush`), `G-REPO-EST-VERSION`, `G-CORE-SPEED`, `G-REPO-SCHEDULE-AGE` and `G-REPO-PLANS-INDEX` are lasting goals; the release waits 7,800 s; the four configurations are one list; no product output or version changed.

---

## 10. Risks

- **R1. Red-first lines between releases**: D10 keeps a line until the next release tag, though a green run already
  made it unread; the list grows by the green tests of one release cycle (62 lines in the four days after
  `27b460c8`), and the release plan removes them in its end commit. The excused count of S22 shows the share at each
  run.
- **R9. A new test that cannot run at its commit** (D21): the check now fails on it with `cannot run`, where it was
  counted red; a commit that adds a test meant to fail at its own commit is not a test this check reads.

- **R2. Plan G in the same files**: a rebase may drop one plan's row of `ci/goals.tsv`; each task's done condition is
  run again after its rebase (D5), and `G-GX-STANDING` checks this plan's rows at the end.
- **R3. Plan G changes an output**: `G-GX-SAME` reads G's `Changed output:` lines while G's file exists; when G ends
  before this plan and has changed an output after `START`, the comparison reports it as `differ:`, and this plan's
  §9 then records G's line with G's reason and plan G's name, the only kind of `Changed output:` line this plan writes.
- **R4. The new summary of every subcommand**: a row of a contributor's branch or of plan G written before P1-1 fails
  at once with `checks`; `check-gates.py lists` names the row and `docs/gates.md` the form (D5).
- **R5. The runner's lint time**: the runner took 9 s before this plan; if the five new lint goals bring it past D8's
  limit, `G-REPO-LINT-BUDGET` fails in `agents` and §3.1 for P1-2 sets the limit from the measurement.
- **R6. A slower CI runner for `G-CORE-SPEED`**: both builds run in the same job on the same runner, best of 5, so a
  slow runner slows both; a noisy run can still fail once, and the goal names both times so that a re-run is a
  reading, not a guess.
- **R7. `G-REPO-SCHEDULE-AGE` turns red for GitHub's reasons** (K8-11): two missed Mondays in a row (runner shortage)
  fail every push's `agents` run until a hand run succeeds (`gh workflow run ci.yml --ref main`); D16 states it.
- **R8. D18 reduces determinism's inputs**: a golden input left out is one whose every run golden compares in all four
  configurations, by measurement; the two runs per configuration, which golden does not do, stay.
