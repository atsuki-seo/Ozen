# Plan for moving the gates forward and making them speak and stop

- Created: 2026-12-08
- Source: none (no upstream code). The starting point is the fifth revision of a review of the repository, made on 2026-12-08 outside this repository at `6ab21667`–`4c0456b2`, while the estimates rest plan (`plans/ozen-estimates-rest.md`) was in its last phase. Its records (each CI failure since 2026-12-04 with its cause, an inventory of every goal and its gate, and trials of each change below in a throwaway copy of the tree) are cited here as "review r5".
- Target: this repository (`atsuki-seo/Ozen`), `main`. The facts in §3 were read at `4c0456b2` and checked again at `d9e61801` by an independent audit. The plan starts after the estimates rest plan has ended (D300); P0-2 reads the facts again there.
- Rules: `CLAUDE.md` (work on `main`, committed files in English, `G-REPO-NOREPLY` before every push, the pre-commit hook runs the lint goals, the goals of a plan are retired when it ends). The lint goals of `scripts/lint.txt` and the standing goals of `scripts/goals.sh` are prerequisite goals of this plan (§5).

## 0. How to read this plan

- Numbers: design decisions start at **D300** and spec items at **S1900**. The estimates rest plan ends at D292 and S1830 today; the gap leaves room for numbers it may still add.
- Every completion condition is a command whose result decides pass or fail. Checks by people are not tasks; they go to the hand-over list in §8.
- Completion conditions refer to the prerequisite goals of §5, to the standing goals this plan changes (§5.1), and to the `G-GF-*` goals defined in §5.2. The code block in §5.2 holds the authoritative commands of the `G-GF-*` goals.
- The criteria and the questions of the review (G3 widened, G4–G6; Q39–Q49) were decided by the user on 2026-12-08, before this plan was written ("この基準で進める", then "すべて推奨で"). They are facts of §1, not decisions of §2. The decisions of §2 were decided on 2026-12-08, all as recommended, with no question per decision (the user: "すべて推奨で確定").
- "Today" in §3 and in the examples means the state at `4c0456b2`.
- Each checkable claim in §4 has a spec item ID. The coverage table in §5.3 assigns each S item a test, a goal, or a hand-over in §8 with its reason. An independent audit of the draft (2026-12-08) is folded in; §5.3 ends with what it found and what was taken.
- Words used in this plan are those of the earlier gate plans (§0 of `plans/ozen-gates-repair.md` and `plans/ozen-gate-escapes.md`): **goal**, **gate**, **gate list**, **push class**, **schedule class**, **zero pass**, **escape**. In addition:
  - **detail line**: a line printed under a `FAIL` line that names the failed item (a test, a symbol, a file and line, an input). It starts with six spaces and `| `.
  - **local push class**: the push-class goals of `ci/jobs.txt` that this machine can run, run by `scripts/goals.sh --push-local` (§4.5).
  - **red main**: the newest decisive `ci.yml` push run of `main` failed (§4.6).
  - **tier 1, tier 2**: the two parts of `scripts/lint.txt` (§4.2). Tier 1 needs git, bash and Python's standard library; tier 2 needs other tools.

---

## 1. Purpose and scope

**Purpose**: Make the gates catch a fault at the earliest gate whose inputs exist, name the failed item when they fail, and stop work from piling onto a failing `main`. Of the 16 causes of CI failures since 2026-12-04, 11 could have been caught at commit time (5) or on this machine before the push (6); the logs named the failed item for 2 of them; 15 pushes went onto a red `main`, which was red for more than 22 hours in all (review r5; §3). The compiler, the CLI, the standard library, the estimates and every output do not change, except two calls in `core/src` that the new check of P1-2 finds, which are rewritten without changing any output (S1903).

### In scope

- **K20** A commit-time check that `core/` calls no C library function outside the allowed list, read from the sources (G5).
- **K21** `G-CORE-PURE` reads the libraries of all four CI configurations, not only the two release ones (G5).
- **K22** Goals decided by the sources also run at commit time, in tier 2 of the lint: `G-CORE-NOFLOAT` (rewritten to `-O0`, in parallel), `G-API-HEADER`, `G-CORE-C23-SUBSET`, `G-REPO-WORKFLOWS`, and the fast part of `G-VOCAB-CHECK`. They stay in CI, where the pinned toolchain decides (Q42); the vocabulary unit tests run at commit time only when the staged paths touch the frozen folders (G5, Q47).
- **K23** A failing goal prints detail lines: a new helper `want_last`, the summary-only sites of `scripts/goals.sh` rewritten and each one's pick checked, the pre-commit hook passing detail lines through, and the full output of each goal kept in the artifacts of `--job` (G4).
- **K24** Self-tests are skipped by name when a tool they need is missing, not all or nothing; `G-REPO-SELFTESTS` no longer needs `cmake` or `ctest`; a goal may use a tool when it is present without failing when it is missing (G5).
- **K25** `scripts/goals.sh --push-local` runs the local push class in a temporary worktree of `HEAD`, with the four configurations built without CMake and the unit tests run without CTest (G5, Q41, Q43).
- **K26** A CI job whose upstream job failed reports that failure instead of being skipped, and the goals steps run after a failed build step; one hand run that fails on purpose shows it (G3).
- **K27** A hand run or a scheduled run of `ci.yml` is never cancelled by another run (G3, Q44).
- **K28** The gates read no tag but `v*`; a plan's range starts at a commit recorded in the plan, not at a tag. The existing check of plan dependencies is widened to every tag (G3, Q45).
- **K29** The pre-push hook stops a push onto red `main` unless a pushed commit carries `CI-Fix: <run id>` of that red run (G6, Q40).
- **K30** `publish` of `release.yml` creates the release only when the `ci.yml` run of the tag succeeded (G6).
- **K31** Each phase gate of a plan runs the local push class, pushes, and reads the CI runs of that push; the rule is written in `.rulesync/rules/overview.md` and in the user's verifiable-plan skill (G6, Q46).
- **K32** The check of red `main` reads, besides the push runs, the newest decisive scheduled or hand run of `ci.yml` on `main`, but not a hand run with `fail_job` (G6, Q54).
- **K33** The pre-commit hook stops a commit when more than 30 commits of the branch are not pushed, so that work does not pile up without CI (G6; replaced at P2-2, D321).
- **K34** The template of the verifiable-plan skill (`template.md`) holds the rule of phase gates too, as `SKILL.md` does (K31).
- **K35** The pre-commit hook runs the fast self-tests of the checkers whose files are staged (G5, Q53).
- **K36** `has` and the `!TOOL` field count a tool as present only when it runs, not only when `command -v` finds it (G5, Q57).
- **B-O5** of review r5: the statements that compare a file list with `""` and pass when the folder is missing are rewritten (the leftover of the gate escapes plan's audit).
- The decisions of the review, taken as given (2026-12-08, the user, "すべて推奨で"):
  - **Q39**: this plan comes after the estimates rest plan and before the judgment consistency plan (C2).
  - **Q42**: the gap between this machine's compilers (gcc 16, clang 23) and CI's (gcc 13.3, clang 17) stays; CI decides.
  - **Q43**: CMake is not installed on this machine.
  - **Q48**: the hole that the estimates rest plan opened (`nominalCutSize`) is closed inside that plan, not here.
  - **Q49**: coverage measurement (gcov) is not planned.
  - Q32 (an earlier review): the commit-time checks may grow by at most 2 s over the time measured at P0-2.
- The decisions of revision 6 of the structure review, added at P1-6 (2026-12-10, the user, "すべて推奨で"; the text came from the session of that review, which does not write this file):
  - **Q53**, **Q54**, **Q57**: K35, K32 and K36; K33 and K34 come with them (D316–D320).
  - **Q55**: the rule of asking before a push stays; D300 adds that a fix of red `main` is offered for a push at once.
  - **Q56**: no lint of the forms that differ between compiler versions; `G-CORE-C23-SUBSET` and the `c2x` case of `scripts/test-compare-outputs.sh` keep them.
- The decision QS9 of the review of simpler gates and plans (`~/Documents/ipsj89-review/ozen-gate-simplify.md`, "案 6"; 2026-12-11, the user, "すべて推奨で"; sent by the session of that review at P2-2): K33 becomes a limit on the commits not pushed (D321). The other decisions of that review come after this plan and leave its scope as it is.
- `CONTRIBUTING.md`, where it describes the gates, the helpers and the lists.

### Out of scope (reasons)

- **Any change of the compiler's behavior or output**: the purpose. The two calls of S1903 are rewritten with the core's own string functions, and `G-GF-SAME` checks that no output changes.
- **The faults of the language found by review r5** (`--emit` changing a verdict, people 0, reversed ranges, an unregistered or missing code of a `check`, the diagnostic layers): the judgment consistency plan (C2).
- **Running the CI's exact toolchain on this machine**: Q42. A version-dependent result stays a CI result; tier 2 and the local push class say what they did not run.
- **GitHub rulesets or branch protection**: required status checks need the commit to pass CI before it reaches `main`, which does not fit pushing to `main` directly (review r5); K29 and K30 stand in their place (Q40).
- **Passing a C library function by name without calling it** (`qsort(…, strcmp)`): K20 reads calls; K21's symbol check covers the rest.
- **The scheduled run's delay** (10 h 14 min on 2026-12-07): GitHub's matter; `scripts/check-schedule-age.sh` already warns after 8 days.
- **Checks by people**: handed over in §8.

---

## 2. Design decisions

### D300. Where to work, when to start, pushes and hand starts [decided]

- **Decision:** Work on `main`; start after the estimates rest plan has ended, when the user says so; ask before every push and every hand start; self-tests before checkers. (2026-12-08, the user: all as recommended)
- **Recommendation**: work on `main`. P0-2 starts when the user says so, after the estimates rest plan has ended (its tag `er-end` exists, `scripts/plan-goals.txt` holds its header only, and the list of plans says every plan has ended), on a clean working tree. Commits are per task or smaller. The self-test cases of a new or changed checker are committed before the checker, in a commit of their own, and fail there; the commits that add or remove this plan's goals have a subject starting with `Plan goals:`. Ask the user before every push and every hand start of a workflow (the user's rule in `~/.claude/CLAUDE.md`), and run `G-REPO-NOREPLY` before a push. From P2-3 on, the new pre-push hook decides red `main`; a push that fixes it carries `CI-Fix:`. While `main` is red, ask about the push as soon as the commit that fixes it exists, and do not bundle it with other work (Q55, 2026-12-10).
  - Reason: the estimates rest plan changes `scripts/goals.sh`, the workflows and the hooks until its end, the same files as this plan. The estimates rest plan's amendment ("pushes are done by the agent with no question") was in force while 15 pushes went onto red `main`; asking keeps a person at each push until K29 stands.
- Alternative: let the agent push at each phase gate without asking, as the amendment of the estimates rest plan did.

### D301. Where a plan's range starts, and the check of tag reads [decided]

- **Decision:** A plan's range starts at a commit recorded in §9 and in `# range-start` of `scripts/plan-goals.txt`; the existing `plans` check is widened to every tag but `v*`. (2026-12-08, the user: all as recommended)
- **Recommendation**: a plan's range starts at a commit, recorded in the plan's §9 as `- Range start: <40-hex SHA>` at P0-2, and, while the plan is in progress, in `scripts/plan-goals.txt` as a line `# range-start PLAN-FILE SHA`. Plan goals read that line, not a tag. The sentence of `.rulesync/rules/overview.md` "Each plan's history range starts at its tag" becomes "starts at the commit recorded in its §9"; the list of plans keeps the old tag names of ended plans as history. Tags may still be set as labels. The existing check `scripts/check-gates.py plans` (`G-REPO-NO-PLAN-DEPS`, F15), which today finds the tags that match its pattern, is widened to every tag but `v*` (the names of `git tag -l` and its pattern) and to the positions it does not read today (`scripts/build-plain.sh TAG`, `git show TAG:`, `git worktree add … TAG`); its exception list `scripts/plan-deps-exceptions.txt` stays the one list.
  - Reason: a commit on `main` is always on `origin`; a tag is not unless pushed, and 7 of today's tags are local only (F9). Two CI failures came from that (F9). Widening the existing check keeps one rule and one exception list.
- Alternative: keep tags and check in the pre-push hook that every tag the gates read is on `origin` (needs the network at every push; a tag set and not pushed still breaks CI).

### D302. The source check of C library calls [decided]

- **Decision:** A new `scripts/check-libc-calls.py` with `scripts/core-libc-allowed.txt`, shared with `check-pure.sh`, in tier 1; the two calls are rewritten first. (2026-12-08, the user: all as recommended)
- **Recommendation**: a new script `scripts/check-libc-calls.py` (Python's standard library only) reads `core/src/*.c`, `*.h`, `*.def` and `core/include/*.h`, finds every call of a name that the core does not define (a prototype is not a definition), and fails on a name outside a new list `scripts/core-libc-allowed.txt` (`NAME<TAB>REASON`), which `scripts/check-pure.sh` reads too. The list holds today's names of `check-pure.sh` and `__asan_poison_memory_region`, `__asan_unpoison_memory_region` (called only when `OZNI_ASAN` is set). The goal `G-CORE-LIBC-CALLS` is in tier 1 of the lint. P1-1 rewrites `parse.c:708` and `plan.c:1177` with `ozni_strcmp` and `ozni_strncmp` first.
  - Reason: `-O2` folds both calls away, so `G-CORE-PURE` passes on them, and the same fault reached CI twice (F4). The trial finds all three historic cases and nothing else at `4c0456b2` in 0.17 s.
- Alternative: compile each file at `-O0` and read `nm -u` in the lint (0.5–0.8 s and a compiler; a header-only call would still need a source read).

### D303. Tier 2 of the lint [decided]

- **Decision:** Tier 2 of the lint runs here and skips a missing tool; in CI `--lint` leaves tier 2 to `ci/goals.txt`. (2026-12-08, the user: all as recommended)
- **Recommendation**: `scripts/lint.txt` gets a line `# tier 2`; the goals after it need tools. On this machine (`GITHUB_ACTIONS` not `true`), `--lint` runs them, and a goal whose `need` or `need_py` finds a tool missing prints `goal GOAL: skipped (need TOOL)`, which is neither a pass nor a failure and does not stop the commit; the pre-commit hook shows the skip lines even when the lint passes. In CI (`agents`), `--lint` does not run tier 2 and prints `tier 2: N goals, run by ci/goals.txt`: every tier-2 goal is also in a push-class job of `ci/goals.txt`, where the pinned toolchain decides, and `scripts/check-gates.py lists` finds one that is not. The first tier keeps today's rule (git, bash and Python's standard library). Outside `--lint`, a tier-2 goal behaves as today (a missing tool fails).
  - Reason: G5 wants the checks at commit time and "run what can run"; D248 of the gate escapes plan fails a goal with no checks, so a skip needs its own outcome that only the commit hook accepts. The `agents` job installs Node.js only (F16), and a version-dependent check must be decided by the pinned toolchain (Q42), so CI keeps them in `checks`.
- Alternative: move them out of `ci/goals.txt` and install the pinned gcc, clang and Python modules in the `agents` job (one place per goal; about a minute more per push in `agents`, and a second place to keep the toolchain pinned).

### D304. Which goals go to tier 2 [decided]

- **Decision:** Tier 2 gets `G-CORE-NOFLOAT` (`-O0`), `G-API-HEADER`, `G-CORE-C23-SUBSET`, `G-REPO-WORKFLOWS` and `G-VOCAB-CHECK-FAST`; all stay in `checks`. (2026-12-08, the user: all as recommended)
- **Recommendation**: tier 2 gets `G-CORE-NOFLOAT` (rewritten to compile at `-O0` in parallel: 0.43 s against 6.4 s; a float type in the source fails the same at `-O0`), `G-API-HEADER`, `G-CORE-C23-SUBSET` (with `need gcc clang`, which it lacks today, and at least two toolchains), `G-REPO-WORKFLOWS`, and a new `G-VOCAB-CHECK-FAST` (the six fast checks of `G-VOCAB-CHECK`, 0.5 s). All five stay in `checks` of `ci/goals.txt` too (D303). In `--lint`, `G-VOCAB-CHECK-FAST` also runs the vocabulary unit tests when a staged path is under a folder of `FROZEN` (Q47).
  - Reason: each is decided by the sources; together they add 1.25 s to the lint (trial: 5.0 s → 6.3 s), inside Q32.
- Alternative: add only `G-CORE-LIBC-CALLS` to the lint and leave the rest in CI.

### D305. How a failing goal names the failed item [decided]

- **Decision:** `want_last` with a pick per site, details from `want_ok`, full logs under `--job`, each pick checked once, and the rules of `nonempty` and `need` widened. (2026-12-08, the user: all as recommended)
- **Recommendation**: a new helper `want_last LABEL REGEX PICK -- COMMAND…` runs the command with its output kept in a temporary file, decides pass or fail by its last line against `REGEX` (as `want_re` on `tail -n 1` does today), and on failure prints up to `OZEN_DETAIL_LINES` (default 40) detail lines: the lines matching `PICK` (an ERE), else the first lines; more lines end with `      | ... N more`. `want_ok` prints its first 40 lines of output on failure the same way. Under `--job JOB`, every goal's full output goes to `out/goals/JOB/GOAL.N.log` (N the check's number), which the job's artifact uploads. Every summary-only site of `scripts/goals.sh` is rewritten (F2: the form `"$(COMMAND 2>&1 | tail -n 1)"`, the same through a variable, the summary taken with `grep`, and those that drop stderr), one goal per commit, and the pick of each rewritten site is checked once against a failing output of its command (§9). `scripts/check-gates.py nonempty` finds a new summary-only site (S1922) and applies its rules on `want_re` to the `REGEX` of `want_last` (S1961); the tool scan of `check-gates.py need` reads the command of `want_last` (S1962). The pre-commit hook passes detail lines through.
  - Reason: 13 of 16 CI failures could not be read from the logs (F2); the scripts below already print the item, and `goals.sh` drops it. A pick that matches nothing falls back to the first lines and would never fail, so each pick is checked once.
- Alternative: print the whole output of a failing goal (no per-site `PICK`; a failing golden run prints hundreds of lines).

### D306. Self-tests, goals and tools that may be missing [decided]

- **Decision:** `!TOOL` right after the checker in `scripts/selftests.txt`, a skip by name, `has TOOL` for optional tools, and no `cmake ctest` in `G-REPO-SELFTESTS`. (2026-12-08, the user: all as recommended)
- **Recommendation**: a line of `scripts/selftests.txt` (`CHECKER [@JOB] COMMAND…` today) may carry `!TOOL[,TOOL…]` right after the checker, before `@JOB`: the tools the self-test needs beyond the base tools. `scripts/check-selftests.sh` skips a line whose tool is missing with `skip: CHECKER (need TOOL)` and adds `, N skipped` to its summary; under `GITHUB_ACTIONS=true` a skip is a failure. The readers of the list in `scripts/check-gates.py` (`selftest_commands`, `workflows`) skip the field. The tool `ozen-release` stands for the file `build/core-gcc-release/ozen`. A new helper `has TOOL` returns whether a tool is present without failing; `check-gates.py need` accepts a tool that a goal guards with `has`. `G-REPO-SELFTESTS` drops `cmake` and `ctest` from its `need`.
  - Reason: no self-test runs CMake (they fake it), so the goal's `need` keeps all of them from running here (F6); two of the 16 CI causes were in self-tests that run here. Without `has`, dropping a tool from `need` is a finding of `G-REPO-GATES-NEED` (F18).
- Alternative: drop `cmake` and `ctest` from the goal's `need` with an exception line, and keep the all-or-nothing form for the other tools.

### D307. The local push class [decided]

- **Decision:** `--push-local` in a temporary worktree of `HEAD`, with the four configurations built without CMake and the unit tests run without CTest; not in the pre-push hook. (2026-12-08, the user: all as recommended)
- **Recommendation**: `scripts/goals.sh --push-local` makes a temporary `git worktree` of `HEAD`, builds there the four configurations of CI without CMake with a new `scripts/build-configs.sh` (the sources, definitions and options of `core/CMakeLists.txt`, read from it; the options that CMake adds by build type, `-O3 -DNDEBUG` and `-g`, written in the script), runs the unit tests without CTest with a new `scripts/run-unit.sh` (the tests of `core/CMakeLists.txt` with their arguments and `WILL_FAIL`, each failing test named with the last 5 lines of its output), then runs: every push-class goal of `ci/jobs.txt` and `ci/goals.txt` whose tools are present, the self-tests of the `gate` and `wasm` jobs (`check-selftests.sh --job`) whose tools are present, and `--lint` with `OZEN_PUSH_RANGE=origin/main..HEAD` as `agents` runs it. Goals run 8 at a time (`-j N` sets it). It prints one line per goal and ends with `push-local: N goals, P passed, F failed, S not run` (N = P + F, the goals run), followed by `not run: GOAL (need TOOL)` lines; it exits 0 only when `F = 0` and `N ≥ 1`. `G-CORE-UNIT` uses the new runner where CTest is missing; `G-CLI-TESTS` runs every case whose tools are present, with the tools of a case listed in a new `scripts/cli-case-tools.txt` (today `init-rebuild` needs `cmake`). `G-CORE-UNIT-LIST` keeps `scripts/run-unit.sh` in step with `core/CMakeLists.txt` (S1931). Not in the pre-push hook (Q41).
  - Reason: 43 of the 50 push-class goals run here in about 200 s (trial), against 19.7 min for the push run; a worktree of `HEAD` checks what will be pushed and leaves no residue of earlier runs (cause #7 of F1).
- Alternative: run in the working tree (faster by the build time; an uncommitted file or an old `build/` can make it pass, as cause #7 did).

### D308. Results hidden by `needs` and failed steps [decided]

- **Decision:** `platforms` runs under `!cancelled()` and names the failed upstream jobs; goals steps and later steps run under `!cancelled()`. (2026-12-08, the user: all as recommended)
- **Recommendation**: in `ci.yml`, `platforms` runs under `${{ !cancelled() && (<today's condition>) }}`; its first step after the checkout runs a new `scripts/check-needs.py` with `NEEDS: ${{ toJSON(needs) }}`, which fails naming each upstream job whose result is not `success`; every later step has `if: ${{ !cancelled() }}`. `scripts/check-gates.py lists`, which today wants the condition of a schedule-class job to be exactly the schedule condition, accepts this one form for `platforms`. In `checks` and the other jobs of `ci/goals.txt`, the goals step and the steps after it run under `!cancelled()`; `linux` uploads its digest whenever the file exists. In `agents.yml`, the `--job agents` step runs under `!cancelled()` after the lint step. `scripts/check-gates.py workflows` requires these conditions (S1943).
  - Reason: a failed `linux` skipped `platforms`, so the iOS and Android goals were not judged (F7); a failed build step in `checks` leaves its 35 goals with no result.
- Alternative: drop `needs` from `platforms` and let it wait for the artifacts in its own steps.

### D309. Cancelled runs [decided]

- **Decision:** Push runs keep their group and are cancelled by the next push; hand and scheduled runs get a group of their own. (2026-12-08, the user: all as recommended)
- **Recommendation**: the concurrency group of `ci.yml` becomes `ci-${{ github.ref }}-${{ github.event_name }}-${{ github.event_name == 'push' && 'push' || github.run_id }}` with `cancel-in-progress: true`: a push run is still cancelled by the next push to the same ref, and a hand run or a scheduled run is in a group of its own and is never cancelled. `G-REPO-WORKFLOWS` checks the group.
  - Reason: two hand runs that held a failed job ended cancelled (F7); the next push run checks the same jobs as a cancelled push run, so nothing is hidden there (Q44).
- Alternative: `cancel-in-progress: false` with `queue: max` for every event (push runs queue too: about 20% more runner time and later results).

### D310. The pre-push check of red `main` [decided]

- **Decision:** `scripts/check-ci-green.sh` in the pre-push hook for `main`, with the trailer `CI-Fix: <run id>` and `OZEN_CI_UNKNOWN_OK=1`. (2026-12-08, the user: all as recommended)
- **Recommendation**: a new `scripts/check-ci-green.sh --main --range RANGE` runs in the pre-push hook for a push to `refs/heads/main`. It reads the newest `ci.yml` push runs of `main` with `gh`, skips a run that is in progress or cancelled with no failed job, and decides on the first run that succeeded (green) or has a failed job (red). On red it stops the push unless a commit of the range carries the trailer `CI-Fix: <id of that run>`. When `gh` gives no answer it stops, unless `OZEN_CI_UNKNOWN_OK=1` is set, and says so. It does not wait for a run in progress. The existing cases of `scripts/test-pre-push.sh` that push to `main` get a fake `gh`.
  - Reason: G6; the trailer names the red run, so an old trailer cannot pass a new red, and the history shows which commits were pushed as fixes. The trial decided today's runs in 4.7 s.
- Alternative: an environment variable `OZEN_FIXING_RED=1` instead of the trailer (leaves nothing in the history).

### D311. What `publish` waits for [decided]

- **Decision:** `publish` gets a job token and waits for the tag's `ci.yml` run before it downloads the artifacts and creates the release. (2026-12-08, the user: all as recommended)
- **Recommendation**: the `publish` job of `release.yml` gets `GH_TOKEN` for the job, and runs `scripts/check-ci-green.sh --sha "$GITHUB_SHA" --ref "$GITHUB_REF" --wait 3600` right after the tag check, before the artifacts are downloaded and before `gh release create` (F11): it waits up to 60 min for the `ci.yml` run of the tag push (`headBranch` is the tag's name) and goes on only when it succeeded; failure, a cancelled run, or no run within the time stop the release before anything is published. `scripts/check-gates.py workflows` applies its rule "a step that calls `gh` has `GH_TOKEN`" to `release.yml` too.
  - Reason: a release ships binaries of every platform, which only the run of the tag checks with the schedule class. No `ci.yml` run of a tag has been seen yet (F14), so the first release after this plan is the first time; the wait fails safe.
- Alternative: wait for the `main` push run of the same commit only (push class; seen many times, but does not check the platforms).

### D312. Where the rule of phase gates lives [decided]

- **Decision:** The rule of phase gates goes into `.rulesync/rules/overview.md` and, in general words, into the verifiable-plan skill, committed only on the user's yes. (2026-12-08, the user: all as recommended)
- **Recommendation**: the paragraph on plans of `.rulesync/rules/overview.md` gets: "Each phase gate of a plan runs `scripts/goals.sh --push-local`, pushes, and reads the CI runs of that push before the next phase starts; a plan does not leave its first CI run to its last phase." The user's verifiable-plan skill (`~/Documents/Personal/dotfiles/claude/skills/verifiable-plan/`) gets the same rule in general words (each phase gate runs the project's local checks of the push class, pushes, and reads that push's CI before the next phase), in a commit of the dotfiles repository that the user confirms (Q46).
  - Reason: the estimates rest plan ran CI first at P4-2, 60 commits in (F8); the skill does not ask for CI at phase gates.
- Alternative: the repository's rule only.

### D313. Version number [decided]

- **Decision:** Unchanged (0.3.0). (2026-12-08, the user: all as recommended)
- **Recommendation**: unchanged (0.3.0). Nothing a user runs changes.
- Alternative: none.

### D314. What stays after the plan [decided]

- **Decision:** K20–K31, `fail_job` and the three new standing goals stay; every `G-GF-*` goal is removed at the end. (2026-12-08, the user: all as recommended)
- **Recommendation**: K20–K31 stay: the new scripts and lists, their self-tests, the rules in `scripts/check-gates.py`, the workflows and the hooks, and the new standing goals `G-CORE-LIBC-CALLS`, `G-CORE-UNIT-LIST` and `G-VOCAB-CHECK-FAST`. The input `fail_job` of D315 stays. At the end every `G-GF-*` goal is removed, `scripts/plan-goals.txt` keeps its header only, and the list of plans says that this plan has ended.
- Alternative: keep `G-GF-SAME` as a standing goal (it repeats the goldens and the CLI tests for the two rewritten calls).

### D315. How to see K26 on GitHub [decided]

- **Decision:** A hand-run input `fail_job`, and two failing hand runs at P3-5 read by `G-GF-CI`. (2026-12-08, the user: all as recommended)
- **Recommendation**: `ci.yml` gets a hand-run input `fail_job` (`none`, the default; `linux`; `checks-build`). With `linux`, the first step of `linux` after the checkout exits 1; with `checks-build`, the build step of `checks` exits 1 before building. Both steps run only when `github.event_name == 'workflow_dispatch'`, which `G-REPO-WORKFLOWS` checks. At P3-5, one hand run with `fail_job=linux` shows that `platforms` runs, fails naming `linux`, and still judges the iOS and Android goals; one with `fail_job=checks-build` shows that the goals of `checks` print their results. `G-GF-CI` reads both.
  - Reason: S1942 and S1943 check the text of the workflows only; whether GitHub runs the steps as written is seen only in a run whose upstream job failed, and a red `main` must not be made for that.
- Alternative: hand the real path of K26 over (§8), and see it at the next real failure.

### D316. Which runs decide red `main` [decided]

- **Decision:** The red check reads the newest decisive push run and the newest decisive scheduled or hand run of `ci.yml` on `main`, leaving out a hand run with `fail_job`. (2026-12-10, the user: all as recommended)
- **Recommendation**: `scripts/check-ci-green.sh --main` reads, as S1936 does, the newest push run of `main` that succeeded or has a failed job, and also the newest run of `main` whose event is `schedule` or `workflow_dispatch` and that succeeded or has a failed job, leaving out a hand run whose input `fail_job` is not `none` (D315; `ci.yml` names it in its `run-name`). `main` is red when either run is red; the trailer `CI-Fix: ID` names the red run. Placed in P2-3.
  - Reason: S1936 reads push runs only, so a red run of the schedule class (`fuzz`, `ios`, `android`, `platforms`) does not stop a push; a hand run that fails on purpose must not.
- Alternative: read the push runs only, as S1936.

### D317. A check that a plan reads its CI runs [decided]

- **Decision:** `check-gates.py lists` finds a plan of `scripts/plan-goals.txt` none of whose goals reads the `ci.yml` runs. (2026-12-10, the user: all as recommended)
- **Recommendation**: for each plan named in `scripts/plan-goals.txt`, `lists` (tier 1) wants at least one goal of that plan whose name ends in `-CI` and whose text, with its helpers, calls `gh run`; otherwise `PLAN: in progress, but none of its goals reads the CI runs (G-*-CI)`. Placed in P4-1.
  - Reason: K31 is a sentence only; after this plan no check keeps a plan from leaving CI to its end.
- Alternative: keep K31 as text only.
- Replaced by D321 (2026-12-11).

### D318. The template of the skill [decided]

- **Decision:** The rule of S1953 goes into `template.md` of the verifiable-plan skill too, and `G-GF-RULES` reads both files. (2026-12-10, the user: all as recommended)
- **Recommendation**: the sentence of `template.md` that says a task does not push (`push はしない`, line 182 on 2026-12-10) is replaced by the rule of phase gates in general words, as in `SKILL.md`; `G-GF-RULES` wants the rule in both files and `push はしない` in neither. Placed in P4-1; the skill is the user's file, so no standing gate keeps it.
  - Reason: a change of `SKILL.md` alone leaves the template saying the opposite.
- Alternative: change `SKILL.md` only.

### D319. Fast self-tests at commit time [decided]

- **Decision:** The pre-commit hook runs the fast self-tests (`fast` in `scripts/selftests.txt`) of the checkers whose files are staged. (2026-12-10, the user: all as recommended)
- **Recommendation**: a line of `scripts/selftests.txt` may hold the field `fast` when its self-test takes at most 5 s here (`test-goals.sh` is about 3 s). When the index holds a change of `scripts/goals.sh` or of a checker of a `fast` line, the hook runs those self-tests after the lint and refuses the commit when one fails, showing its `FAIL` lines. A commit that touches no such file runs none. The time is outside the budget of S1916, which is measured with a clean index. Placed in P2-1, after K24.
  - Reason: two faults of the review's C1 (#17d, #17e) were self-tests left behind by a checker change, found only in CI.
- Alternative: keep self-tests in CI and at `--push-local` only.

### D320. A tool is present when it runs [decided]

- **Decision:** `has` and the `!TOOL` field want `command -v` and a light call of the tool that exits 0. (2026-12-10, the user: all as recommended)
- **Recommendation**: `has TOOL` and the `!TOOL` field of S1926 count a tool as present only when `command -v` finds it and its light call exits 0: `TOOL --version` for most tools, `java -version` for `java`; `ozen-release` stays the file test. A tool found but not running is missing: `skip: CHECKER (need TOOL)` here, a failure under `GITHUB_ACTIONS=true`. Placed in P2-1.
  - Reason: on 2026-12-10 `node` failed to start here (a missing shared library) while `command -v node` found it, so the goals and self-tests that need `node` failed instead of being skipped.
- Alternative: `command -v` only, as S1926.

### D321. A limit on the commits not pushed, in place of the CI goal of a plan [decided]

- **Decision:** K33 becomes a check of the pre-commit hook: more than 30 commits not pushed stop the commit and ask for a push. (2026-12-11, the user: all as recommended, QS9)
- **Recommendation**: the pre-commit hook counts `git rev-list --count @{upstream}..HEAD`; above 30 it refuses the commit with `pre-commit: N commits are not pushed (limit 30); push them, or commit with OZEN_UNPUSHED_OK=1`. `OZEN_UNPUSHED_OK=1` lets the commit through and the hook says so. A branch without an upstream is not stopped, and the hook says why. A push lets K29 and K32 read the CI result. The rule of `lists` of D317 is not made. This plan's own goals (`G-GF-CI`) and the gate records stay. The check always runs; a maintainer level (`OZEN_MAINTAINER=1`) comes after this plan. Placed in P4-1.
  - Reason: the rule of K31 (no work piles up without CI, F61) is kept by the state of git, not by the text of a plan, and holds for work outside plans too.
- Alternative: keep D317.

---

## 3. Facts checked (2026-12-08)

Review r5 is kept outside the repository: `ci-failures.md` (each failed `ci.yml` run since 2026-12-04, its cause and the earliest gate that could catch it), `gates-inventory.md` (each goal, its gate, its tools and what it prints on failure), `gates-design-probes.md` with `probes-gates/` (trials of K20–K30 in a copy of the tree), `inventory-update.md`. Line numbers are at `4c0456b2` unless stated; P0-2 reads them again.

- **F1** 16 `ci.yml` runs of `main` failed between 2026-12-04 and 2026-12-07 (10 push, 5 hand, 1 scheduled), and 2 more ended `cancelled` with a failed `checks` job. The 16 distinct causes: tests, expected outputs or fixtures not updated with a change 6; the core calling the C library (`G-CORE-PURE`) 2; a tag not on `origin` 2; a self-test's execute bit and a build flag 2; side effects of `pipefail` in the workflows 2; an order dependence on files left by earlier runs 1 (cause #7); a core fault 1. `agents.yml` never failed; `release.yml` did not run.
- **F2** The earliest gate that could have caught each cause: the lint 5, this machine before the push 6, CI only 5. The log named the failed item for 2 of 16. `scripts/goals.sh` keeps only a summary line of the scripts below it, for example `G-REPO-SELFTESTS`, `G-CORE-UNIT` (a `grep` of `ctest --output-on-failure`), `G-CORE-PURE`, `G-CORE-OOM` (through a variable), `G-CLI-TESTS`, `G-REND-TESTS` (the TAP counts through `grep`). Of 107 goals, 24 leave the failed item's name on failure. At `d9e61801` there are 73 lines of the form `2>&1 | tail -n 1)`, and more that drop stderr, use a variable, or take the summary with `grep`. `want_ok` drops all output. The artifact `out/goals/JOB.txt` holds `GOAL pass|fail` only. The pre-commit hook shows only lines matching `^(== |FAIL|goal .*: FAIL|unknown goal)` (`.githooks/pre-commit:16`), and nothing when the lint passes.
- **F3** `main` was red 7 times for more than 22 hours in all; 15 pushes went onto red `main`. There is no branch protection (the API answers 404; no rulesets). The pre-push hook checks addresses and third-party names only. `release.yml` does not wait for `ci.yml`.
- **F4** `G-CORE-PURE` reads `nm` of `build/core-gcc-release/libozen.a` and `build/core-clang-release/libozen.a`. At `-O2` the calls of `core/src/parse.c:708` (`strcmp`) and `core/src/plan.c:1177` (`strncmp`) against constants are folded away; at `-O0` both remain as undefined symbols (gcc 16 and clang 23, checked twice). The Debug builds of CI pass no `-O`. The same fault reached CI on 2026-12-05 (`estimate.c`) and on 2026-12-07 (`estimate_check.c`); the first fix changed one file and added no check. `scripts/check-pure.sh:28` holds the allowed symbols: `memcpy memmove memset memcmp __stack_chk_fail bcmp strlen`, and it reports every other undefined symbol (`:48-58`); a sanitizer build leaves many (`__asan_report_*`, `__ubsan_handle_*`). `core/src/text.h:9-10` declares `ozni_strcmp` and `ozni_strncmp`.
- **F5** The lint has 32 goals and takes 4.95 s (`G-REPO-SPDX` about 2.2 s); it is limited to git, bash and Python's standard library (`scripts/lint.txt:2-3`). Goals decided by the sources that are in CI only: `G-CORE-NOFLOAT` (6.4 s, `-O2`), `G-API-HEADER` (25 ms), `G-CORE-C23-SUBSET` (192 ms; it calls no `need`, and its pattern `[1-9][0-9]* toolchains` passes with one), `G-REPO-WORKFLOWS` (85 ms, pyyaml), `G-VOCAB-CHECK` (12.8 s, 11.9 s of it the unit tests). `need` fails a goal when a tool is missing (`scripts/goals.sh:92-98`).
- **F6** On this machine (gcc 16.2.1, clang 23.1.5, node, nm, objdump; no cmake, ctest, emcc, java, swiftc, chrome, container), 36 of the 50 push-class goals pass with the outputs of `scripts/build-plain.sh` (122 s, 8 at a time); with the four configurations built without CMake and the unit tests run without CTest, 39; with the `need` of three goals fixed, 43 (199 s in all with the builds). CMake would add 2 (`G-CORE-BUILD`, `G-CORE-FLAGS`). 5 never run here (`G-PLAT-LINUX`, `G-PLAT-WASM`, `G-REND-BROWSER-SAFE`, `G-REPO-TOOLS`, `G-REPO-TOOLS-CI`). `G-REPO-SELFTESTS` needs `gcc clang cmake ctest nm objdump ar node`; no self-test runs CMake. Of the 71 lines of `scripts/selftests.txt`, 8 carry `@gate` or `@wasm` and run only in those jobs; the others pass here without `cmake ctest` in 96 s. About 8 self-tests read `build/core-gcc-release/ozen`; P0-2 lists them by name. `core/CMakeLists.txt` has 4 `add_test` lines with properties (`WILL_FAIL` of `arena_poison_detects` and `stack_return_detects` in the sanitizer configurations, arguments of `span_nesting`; `:76-86`), builds `libozen.so` (`:54-61`, read by `G-API-EXPORTS`) and generates the embedded sources with `cmake -P` (`:29-41`); the unit tests are 29 in each configuration. `scripts/run-cli-tests.sh` has no way to name a tool per case.
- **F7** `platforms` has `needs: [linux, ios, android]`; when `linux` failed on `09ee754c`, `platforms` was skipped and `G-PLAT-IOS`, `G-PLAT-ANDROID` were not judged although `ios` and `android` succeeded. In `checks`, a failed build step leaves its 35 goals with no result. In `agents.yml`, a failed lint step skips the `--job agents` step. The concurrency group of `ci.yml` is `ci-${{ github.ref }}-${{ github.event_name }}` with `cancel-in-progress: true` (`.github/workflows/ci.yml:17-19`); hand runs of about 51 min were cancelled by the next hand run 3 times, 2 of them with a failed job inside. `scripts/check-gates.py lists` wants the condition of a schedule-class job to be exactly `SCHEDULE_IF` (`:13-14`).
- **F8** The estimates rest plan ran its first CI at P4-2, about 60 commits after its start; 4 goals failed, and its record named 3. Its D-decision on pushes was amended on 2026-12-07 so that the agent pushes with no question. The verifiable-plan skill does not ask for CI at phase gates.
- **F9** Tags on this machine but not on `origin`: `base`, `er-start`, `es-start`, `ge-start`, `gr-start`, `plan-start`, `rc-end`. `er-start` is read about 42 times by the goals of the estimates rest plan. CI failed twice on 2026-12-04 for a tag not on `origin` (`plan-start` certain, `lr-start` inferred). Tags not ending in `-start` or `-end` exist (`proto-final`).
- **F10** The CI's toolchain (`toolchain.txt`): gcc 13.3.0, clang 17.0.0, cmake 3.28.3. `scripts/build-plain.sh`'s `-std=c23` passed here and failed in CI (2026-12-06, fixed to fall back to `c2x`).
- **F11** `release.yml`'s `publish` checks the tag (`check-release-tag.sh`), downloads the artifacts, writes the checksums, creates the release with `gh release create`, and then runs `scripts/goals.sh --job publish`; `GH_TOKEN` is set per step for the two `gh` steps, not for the job. It has `actions: read`.
- **F12** The leftover of the gate escapes plan's audit (B-O5 of review r5): statements of the form `want_eq "LABEL" "" "$(grep -rl … DIR)"` pass when `DIR` is missing; review r5 did not find `grep -r` in `scripts/goals.sh` at `5a6ca94c`, so their present form is not known. P0-2 lists them.
- **F13** Existing self-tests that the new rules change: `scripts/test-goals.sh` (the helpers and `--lint`), `scripts/test-pre-commit.sh` (the hook's output), `scripts/test-pre-push.sh` (the hook; its cases at `:144`, `:155`, `:161` push to `main`), `scripts/test-check-gates.sh` (`lists`, `nonempty`, `need`, `plans`, `workflows`), `scripts/test-check-selftests.sh` (the list format), `scripts/test-check-pure.sh` (the allowed list), `scripts/test-run-cli-tests.sh`, `scripts/test-bump-version.sh` (calls `goals.sh` with all output dropped; it calls `scripts/build-core.sh`, which needs `cmake`, and runs in the `gate` job). A self-test ends with `NAME: N cases, M failed` and prints `FAIL CASE` lines on stderr.
- **F14** `ci.yml` has run on `v*` tags since `e9d0b352` (2026-12-06); `v0.1.0` and `v0.2.0` came before, so no `ci.yml` run of a tag has been seen (135 runs: 110 push, 24 hand, 1 scheduled). `ci.yml` ignores pushes that change `plans/**` only.
- **F15** `scripts/check-gates.py plans` (`G-REPO-NO-PLAN-DEPS`) already finds reads of plan files and of tags matching its patterns (`PLAN_TAG`, `REVISION_TAG`; `:16-17`) in the gates, with the exceptions of `scripts/plan-deps-exceptions.txt`.
- **F16** The `agents` job of `agents.yml` sets up Node.js only and has `GH_TOKEN` for the job.
- **F17** `scripts/check-gates.py nonempty` applies its rules (a literal pattern, a first count of `[1-9]`, the comparisons with 0 and `scripts/zero-count-exceptions.txt`) to `want_re` and `want_eq` only, and follows an assignment for `want_eq` only. Its tool scan (`need`) reads the arguments of `want_ok` as a command.
- **F18** `scripts/check-gates.py need` finds a goal that uses a tool without `need` (`:1205-1250`).
- **F19** The estimates rest plan's `G-ER-TEST-FIRST` and `G-ER-CI` (`scripts/goals.sh:1381-1440` at `d9e61801`) check the self-test at the parent by its summary (`N cases, ≥1 failed`), a checker never changed, the files of a `Plan goals:` commit, and walk back over commits that change `plans/` only before reading a push run. This plan's goals take the same forms.

---

## 4. Behaviour spec

Each checkable claim has one item ID. A goal "fails" when `scripts/goals.sh GOAL` prints `goal GOAL: FAIL …` and exits 1. A check of `check-gates.py` "finds" something when it prints a finding line and its summary ends with `N findings` for `N ≥ 1`.

### 4.1 C library calls (K20, K21; D302)

- **S1900** `scripts/check-libc-calls.py` reads every `*.c`, `*.h` and `*.def` under `core/src` and every `*.h` under `core/include`, and prints `libc-calls: N files, M findings`; it exits 0 only when `N ≥ 1` and `M = 0`.
- **S1901** A finding is a call (a name followed by `(`, not after `.` or `->`, not a keyword, not a declarator `(*name)`) of a name that no file of the core defines as a function, a macro, a function pointer or a parameter, and that is not a name of `scripts/core-libc-allowed.txt`; it prints `PATH:LINE: NAME`.
- **S1902** A prototype alone does not define a name: `int strcmp(const char *, const char *);` followed by a call of `strcmp` is a finding.
- **S1903** At the end of P1-1, `core/src/parse.c` and `core/src/plan.c` call `ozni_strcmp` and `ozni_strncmp` where they called `strcmp` and `strncmp`, and every output is the same as at the range start (`G-GF-SAME`).
- **S1904** Comments, string literals, character literals and the bodies of `#if 0` are not read; a call split across lines (`name\n(`) and a call inside a macro body are read.
- **S1905** Each line of `scripts/core-libc-allowed.txt` is `NAME<TAB>REASON` with a non-empty reason; a line whose name no file of the core calls, and that `scripts/check-pure.sh` does not need, is a finding; the file missing or empty fails.
- **S1906** `scripts/check-pure.sh` reads its allowed symbols from `scripts/core-libc-allowed.txt`.
- **S1907** `G-CORE-LIBC-CALLS` is a goal of tier 1 of `scripts/lint.txt`.
- **S1908** `G-CORE-PURE` reads the libraries of `core-gcc-debug-san`, `core-clang-debug-san`, `core-gcc-release` and `core-clang-release`, and fails when any of the four is missing. For the two sanitizer configurations it runs `scripts/check-pure.sh --san`, which also accepts undefined symbols starting with `__asan_`, `__ubsan_`, `__lsan_` or `__sanitizer_`; without `--san` those symbols are findings.

### 4.2 Tier 2 of the lint (K22; D303, D304)

- **S1909** `scripts/lint.txt` has one line `# tier 2`; the goals after it are tier 2.
- **S1910** In `--lint` with `GITHUB_ACTIONS` not `true`, a tier-2 goal whose `need` or `need_py` finds a tool missing prints `goal GOAL: skipped (need TOOL)` and does not count as a failure; `--lint` exits 0 when no goal failed.
- **S1911** In `--lint` with `GITHUB_ACTIONS=true`, no tier-2 goal runs, and the output has the line `tier 2: N goals, run by ci/goals.txt`.
- **S1912** `scripts/check-gates.py lists` finds a tier-1 goal that calls `need` or `need_py`, a tier-2 goal that calls neither, and a tier-2 goal that is in no push-class job of `ci/goals.txt`.
- **S1913** `G-CORE-NOFLOAT` compiles each file at `-O0` with `-mgeneral-regs-only`, in parallel, and still fails on a `float` or `double` in a core file.
- **S1914** `G-CORE-NOFLOAT`, `G-API-HEADER`, `G-CORE-C23-SUBSET`, `G-REPO-WORKFLOWS` and `G-VOCAB-CHECK-FAST` are tier-2 goals and are in `checks` of `ci/goals.txt`; `G-VOCAB-CHECK` (with the unit tests) stays in `checks`.
- **S1915** In `--lint`, `G-VOCAB-CHECK-FAST` runs the vocabulary unit tests when a staged path is under a folder of `FROZEN`, and not otherwise; run by `--job`, it never runs them.
- **S1916** The lint exits 0 and takes at most `LINT_BASE_MS + 2000` ms, the median of three runs with a clean index, on this machine with every tier-2 tool present (Q32; `G-GF-LINT-TIME`).

### 4.3 Failure details (K23; D305)

- **S1917** `want_last LABEL REGEX PICK -- COMMAND…` passes when the last line of the command's output (stdout and stderr) matches `REGEX`, and prints `ok    LABEL: LINE` as `want_re` does.
- **S1918** On failure it prints the `FAIL` line, then the lines of the output that match `PICK`, each as `      | LINE`, at most `OZEN_DETAIL_LINES` (default 40), then `      | ... N more` when more matched.
- **S1919** When no line matches `PICK`, it prints the first lines of the output the same way; a failing `want_last` never prints no detail line, and an empty output prints `      | (no output)`.
- **S1920** `want_ok` prints the first lines of the command's output as detail lines on failure.
- **S1921** Under `--job JOB`, each check's full output is written to `out/goals/JOB/GOAL.N.log`, and the job's artifact holds the folder.
- **S1922** `scripts/check-gates.py nonempty` finds, in a goal or a helper, a `want_re` or `want_eq` whose compared side is a summary line of a command: a command substitution ending in `tail -n 1`, `tail -1` or a `grep` of a summary, directly or through a variable assigned in the goal: `GOAL: want_re "LABEL": a summary line only; use want_last`.
- **S1923** After P1-4, `nonempty` has 0 findings; each rewritten goal passes, here with `--local` or in its CI job (§9 records where).
- **S1924** The pre-commit hook shows the detail lines of a failing goal, and `scripts/test-bump-version.sh` shows the output of the goal it runs when the goal fails.
- **S1925** A failing `G-CORE-UNIT`, `G-CORE-PURE`, `G-REPO-SELFTESTS`, `G-CLI-TESTS`, `G-REND-TESTS` and `G-CORE-OOM` each print a detail line that names the failed test, symbol, self-test, case, TAP test or allocation.

### 4.4 Self-tests and tools (K24; D306)

- **S1926** A line of `scripts/selftests.txt` may hold `!TOOL[,TOOL…]` right after the checker; `scripts/check-selftests.sh` skips a line whose tool is missing (`command -v`, or for `ozen-release` the file `build/core-gcc-release/ozen`) with `skip: CHECKER (need TOOL)` and ends its summary with `, N skipped`.
- **S1927** Under `GITHUB_ACTIONS=true`, a skipped self-test makes `scripts/check-selftests.sh` exit 1.
- **S1928** `G-REPO-SELFTESTS` does not need `cmake` or `ctest`, and wants `0 failed` and a count of at least 1 run.

### 4.5 The local push class (K25; D307)

- **S1929** `scripts/build-configs.sh ROOT CONFIG` builds, without CMake, `libozen.a`, `libozen.so`, `ozen`, `ozen_unit`, `ozen_oom_test` and `ozen_stdcheck_test` of a configuration of `CCFGS`, with the generated embedded sources, the options of `core/CMakeLists.txt`, and the options of the build type written in the script.
- **S1930** `scripts/run-unit.sh BUILD-DIR` runs the tests that `core/CMakeLists.txt` and `tests.def` define, prints `unit: N tests, F failed` and, for each failed test, `FAIL NAME` and the last 5 lines of its output; it exits 0 only when `N ≥ 1` and `F = 0`.
- **S1931** A test of `core/CMakeLists.txt` that `scripts/run-unit.sh` does not run, or the reverse, or one whose arguments differ, is a finding of `G-CORE-UNIT-LIST` (tier 1).
- **S1932** `scripts/goals.sh --push-local` runs in a temporary worktree of `HEAD`, removed at the end, and does not read the working tree or `build/` of the repository.
- **S1933** It runs each push-class goal of `ci/jobs.txt` and `ci/goals.txt` whose tools are present, the self-tests of the `gate` and `wasm` jobs whose tools are present, and `--lint` with `OZEN_PUSH_RANGE=origin/main..HEAD`; it prints `push-local: N goals, P passed, F failed, S not run` with `N = P + F`, and one `not run: GOAL (need TOOL)` line per goal not run; it exits 0 only when `F = 0` and `N ≥ 1`.
- **S1934** On this machine, `--push-local` runs at least 43 goals and takes at most 900 s (300 s until P2-4; the user raised it on 2026-12-11, §9).
- **S1935** `G-CORE-UNIT` uses `scripts/run-unit.sh` where `ctest` is missing; `G-CLI-TESTS` runs every case whose tools are present and names a case not run.

### 4.6 Red `main` (K29; D310)

- **S1936** `scripts/check-ci-green.sh --main --range RANGE` decides on the newest `ci.yml` push run of `main` that succeeded or has a failed job, skipping runs in progress and runs cancelled with no failed job; it prints `main is green: run ID of SHA` or `main is red: run ID of SHA failed: JOBS`.
- **S1937** On red, it exits 1 with `push only a fix, with the trailer 'CI-Fix: ID'`, unless a commit of `RANGE` has the trailer `CI-Fix: ID` with the ID of that red run; a trailer with another ID does not pass.
- **S1938** When `gh` is missing or gives no answer, it exits 1 with `unknown: …`; with `OZEN_CI_UNKNOWN_OK=1` it exits 0 and prints `going on without the CI result`.
- **S1939** The pre-push hook runs it for a ref pushed to `refs/heads/main` only, with the range of S1653 of the gate escapes plan.
- **S1940** The check takes at most 10 s when `gh` answers.

### 4.7 CI (K26, K27, K30; D308, D309, D311, D315)

- **S1941** `scripts/check-needs.py` reads `NEEDS` (the JSON of `toJSON(needs)`), prints `needs: JOB: RESULT` for each job whose result is not `success`, and exits 1 when there is one or the input is empty or not JSON.
- **S1942** `platforms` runs when an upstream job failed, its first step after the checkout runs `scripts/check-needs.py`, and its later steps run under `!cancelled()`.
- **S1943** In each job of `ci/goals.txt`, the goals step and every step after it have `if:` `${{ !cancelled() }}` or `${{ always() }}`; `scripts/check-gates.py workflows` finds one that does not, and a later step without it in `platforms` and in `agents`.
- **S1944** `linux` uploads its digest when the digest file exists, whatever the goals step's result.
- **S1945** The concurrency group of `ci.yml` is the one of D309, with `cancel-in-progress: true`; `G-REPO-WORKFLOWS` checks the text.
- **S1946** In `publish`, the step `scripts/check-ci-green.sh --sha "$GITHUB_SHA" --ref "$GITHUB_REF" --wait 3600` comes after `check-release-tag.sh` and before the download of the artifacts and `gh release create`.
- **S1947** `check-ci-green.sh --sha SHA --ref REF` exits 0 only when the `ci.yml` run of that commit and ref succeeded; a failure, a cancelled run, or no run within `--wait` seconds exits 1, naming the run or the time.

### 4.8 Tags and ranges (K28; D301)

- **S1948** `scripts/check-gates.py plans` finds, in the gates, a read of every tag of `git tag -l` but `v*` and of every name its patterns match, in the positions it reads today and in `scripts/build-plain.sh TAG`, `git show TAG:` and `git worktree add … TAG`; the exceptions stay those of `scripts/plan-deps-exceptions.txt`.
- **S1949** `G-REPO-NO-PLAN-DEPS` passes with 0 findings after P1-5.
- **S1950** A line `# range-start PLAN-FILE SHA` of `scripts/plan-goals.txt` names a commit (40 hex digits) that `git merge-base --is-ancestor SHA HEAD` accepts; `lists` finds a malformed line, a missing commit, or a plan in progress without one.
- **S1951** `.rulesync/rules/overview.md` says that a plan's range starts at the commit recorded in its §9, and no longer that it starts at its tag.

### 4.9 Plans and documents (K31; D312)

- **S1952** `.rulesync/rules/overview.md` holds the sentence of D312 on phase gates, and the generated files hold it.
- **S1953** The verifiable-plan skill (`~/Documents/Personal/dotfiles/claude/skills/verifiable-plan/SKILL.md`) requires, for each phase gate, the local checks of the push class, a push and the reading of its CI runs, in general words.
- **S1954** `CONTRIBUTING.md` names `want_last`, `has`, `scripts/core-libc-allowed.txt`, `scripts/cli-case-tools.txt`, `--push-local`, `scripts/check-ci-green.sh`, `CI-Fix:`, `# tier 2`, `# range-start` and the `!TOOL` field of `scripts/selftests.txt`.

### 4.10 Leftover of the gate escapes plan (B-O5)

- **S1955** No goal compares with `""` a command substitution that lists files of a folder (`grep -rl`, `find`, `ls`) without also checking that the folder exists; `nonempty` finds one (`GOAL: an empty list compared with ""; use want_grep0 or want_none`).

### 4.11 Boundaries of the plan

- **S1956** In the range of this plan, nothing under `cli/`, `stdlib/`, `estimates/`, `phrases/`, `schemas/`, `renderers/lib/`, `bindings/`, `tests/` or `samples/` changes, and under `core/` only `core/src/parse.c` and `core/src/plan.c` change, at the two calls of S1903 and the include of `text.h` that `parse.c` needs for them (`G-GF-UNCHANGED`).
- **S1957** Every output of every input and path is the same at the range start and at `HEAD` (`scripts/compare-outputs.py` of the layer boundaries plan; `G-GF-SAME`).
- **S1958** Each commit that changes a checker, except those with the subject `Plan goals:` and those with the subject `Show the failed items of GOAL` that change `scripts/goals.sh` only, follows a commit after the checker's previous change that changed its self-test, and that self-test fails at the commit's parent (`G-GF-TEST-FIRST`).
- **S1959** The self-tests of the new and changed scripts that run here end with `NAME: <n> cases, 0 failed` on this machine (`G-GF-SELFTESTS`).
- **S1960** Each phase gate of this plan ran `--push-local`, pushed, and the push run of `ci.yml` and the `agents` run of that push succeeded; the hand runs at P3-5 succeeded with every schedule-class job; no hand run or scheduled run of the range was cancelled (`G-GF-CI`).

### 4.12 Rules the other checks keep (found by the audit)

- **S1961** `scripts/check-gates.py nonempty` applies to the `REGEX` of `want_last` the rules it applies to `want_re`: a literal pattern, a first count of `[1-9]`, and the exceptions of `scripts/zero-count-exceptions.txt`.
- **S1962** The tool scan of `scripts/check-gates.py need` reads the command after `--` of `want_last`.
- **S1963** `has TOOL` returns 0 when the tool is present and 1 otherwise, prints nothing and does not fail the goal; `check-gates.py need` accepts a tool used under `has TOOL` without `need`.
- **S1964** `G-REPO-SELFTEST-COVERAGE` and every other reader of the summary of `scripts/check-selftests.sh` accept `, N skipped` at its end.
- **S1965** `scripts/check-gates.py lists` accepts for `platforms` the condition `!cancelled() && (SCHEDULE_IF)` and no other form but `SCHEDULE_IF`.
- **S1966** `scripts/run-unit.sh` counts a test marked `WILL_FAIL` in the configuration as passed when it fails and as failed when it passes, and passes the arguments of `core/CMakeLists.txt` to `span_nesting`.
- **S1967** The pick of each `want_last` of `scripts/goals.sh` was checked once against a failing output of its command, and §9 has one line `- Pick check: GOAL "LABEL": <detail line>` per site (`G-GF-PICKS`).
- **S1968** The pre-commit hook shows the `skipped (need TOOL)` lines of the lint when the lint passes.
- **S1969** `--push-local -j 1` gives the same result per goal as the default run (§9, P2-2).
- **S1970** The `publish` job has `GH_TOKEN` for the job, and `scripts/check-gates.py workflows` finds a step of `release.yml` that calls `gh` with no `GH_TOKEN`.
- **S1971** `check-ci-green.sh --sha SHA --ref refs/tags/vX` reads the push runs of `ci.yml` whose `headBranch` is `vX` and whose `headSha` is `SHA`.
- **S1972** The cases of `scripts/test-pre-push.sh` never call the real `gh`: each runs with a fake `gh` on `PATH`.
- **S1973** `scripts/cli-case-tools.txt` holds `CASE<TAB>TOOL[,TOOL…]`; `scripts/run-cli-tests.sh` skips a case whose tool is missing with `skip: CASE (need TOOL)` and adds `, N skipped` to its summary; under `GITHUB_ACTIONS=true` a skip is a failure; a line naming no case is a finding.
- **S1974** A hand run of `ci.yml` with `fail_job=linux` ends with `platforms` failed, its log has `needs: linux: failure` and a result line of `G-PLAT-IOS` and of `G-PLAT-ANDROID`; a hand run with `fail_job=checks-build` has a result line of each goal of `checks` in its log; the steps of `fail_job` run only on `workflow_dispatch` (`G-REPO-WORKFLOWS`).
- **S1975** `G-CORE-C23-SUBSET` needs `gcc` and `clang` and wants at least 2 toolchains.

### 4.13 Added at P1-6 (K32–K36; D316–D320)

- **S1976** `scripts/check-ci-green.sh --main` also reads the newest `ci.yml` run of `main` whose event is `schedule` or `workflow_dispatch` and that succeeded or has a failed job, leaving out a hand run whose title names `fail_job=` other than `none`; when that run is red it prints `main is red: run ID of SHA (EVENT)` and exits 1, unless a commit of `RANGE` has the trailer `CI-Fix: ID` of that run.
- **S1977** A red push run with a green scheduled run, or a green push run with a red scheduled run, is red; a red hand run with `fail_job` and a green push run is green.
- **S1978** The pre-commit hook refuses a commit when `git rev-list --count @{upstream}..HEAD` is above 30, with `pre-commit: N commits are not pushed (limit 30); push them, or commit with OZEN_UNPUSHED_OK=1`; with `OZEN_UNPUSHED_OK=1` it lets the commit through and prints that it did; without an upstream it lets the commit through and prints `pre-commit: no upstream; the count of commits not pushed is not checked` (D321).
- **S1979** `template.md` of the verifiable-plan skill holds the rule of S1953 and no sentence that a task or a gate does not push (`push はしない`); `G-GF-RULES` reads it with `SKILL.md`.
- **S1980** A line of `scripts/selftests.txt` may hold the field `fast`; when the index holds a change of the checker of a `fast` line, the pre-commit hook runs those self-tests after the lint and refuses the commit when one fails, showing its `FAIL` lines, and shows a skipped one; with no such staged path it runs none. (`scripts/goals.sh` is such a checker only while its self-test is `fast`; §9 of P2-1.)
- **S1981** Each self-test of a `fast` line ends within 5 s here (`G-GF-FAST`).
- **S1982** `has TOOL` and the `!TOOL` field count a tool as present only when `command -v` finds it and its light call exits 0; a tool whose call fails gives `skip: CHECKER (need TOOL)` here and a failure under `GITHUB_ACTIONS=true`.

---

## 5. Machine-checked goals

### 5.1 Prerequisite and standing goals

Every goal of `scripts/lint.txt` and `ci/goals.txt` is a prerequisite: it passes at the range start (here with `--local` where its tools are present, otherwise in the CI run of P1-6) and after each task. This plan changes these standing goals; the S items they check after the plan:

| Goal | Gate | Checks after this plan |
| --- | --- | --- |
| `G-CORE-LIBC-CALLS` (new) | lint tier 1 | S1900–S1906 |
| `G-CORE-UNIT-LIST` (new) | lint tier 1 | S1931 |
| `G-CORE-PURE` | CI `linux` | S1908 |
| `G-CORE-NOFLOAT`, `G-API-HEADER`, `G-CORE-C23-SUBSET`, `G-REPO-WORKFLOWS`, `G-VOCAB-CHECK-FAST` (new) | lint tier 2 and CI `checks` | S1913–S1915, S1944–S1946, S1970, S1974, S1975 |
| `G-REPO-SETUP` | lint | S1909, S1912, S1943, S1950, S1965 (through `check-gates.py lists` and `workflows`) |
| `G-REPO-GATES-NONEMPTY` | lint | S1922, S1955, S1961 |
| `G-REPO-GATES-NEED` | lint | S1962, S1963 |
| `G-REPO-NO-PLAN-DEPS` | lint | S1948, S1949 |
| `G-REPO-SELFTEST-COVERAGE` | lint | S1964 |
| `G-REPO-SELFTESTS` | CI `checks` | S1926–S1928 |
| `G-CORE-UNIT`, `G-CLI-TESTS` | CI `linux` | S1935, S1973 |
| `G-REPO-RULESYNC` | CI `agents` | S1951, S1952 |

### 5.2 Goals of this plan

Placed in `scripts/plan-goals.txt` while the plan is in progress (`GOAL plans/ozen-gate-feedback.md`, and the line `# range-start plans/ozen-gate-feedback.md SHA`), run by hand at each task and phase gate, removed in P4-4. `GF_BASE` is the SHA of that line; each goal fails when it is empty.

```bash
GF=plans/ozen-gate-feedback.md
GF_BASE=$(awk -v p="$GF" '$1 == "#" && $2 == "range-start" && $3 == p { print $4 }' scripts/plan-goals.txt)
[ -n "$GF_BASE" ] && git merge-base --is-ancestor "$GF_BASE" HEAD   # else the goal fails: "no range start"

# G-GF-DECISIONS: every decision of §2 is decided and recorded (P0-1)
grep -c '^### D[0-9]*\. .*\[decided\]' $GF      # 22
grep -c '^### D[0-9]*\. .*\[open\]' $GF         # 0
grep -c '^- \*\*Decision:\*\*' $GF              # 22

# G-GF-COVERAGE: every S item has a row in §5.3; every §8 item has a reason (P4-2)
diff <(sed -n '/^## 4\./,/^## 5\./p' $GF | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' $GF | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)   # empty
sed -n '/^## 8\./,/^## 9\./p' $GF | grep '^- ' | grep -vc 'Reason a command cannot decide:'  # 0

# G-GF-SELFTESTS: the self-tests of the new and changed scripts that run here pass (S1959)
for t in test-check-libc-calls test-check-pure test-goals test-check-gates test-pre-commit test-pre-push \
         test-check-selftests test-build-configs test-run-unit test-run-cli-tests test-check-ci-green test-check-needs; do
  bash scripts/$t.sh 2>/dev/null | tail -n 1    # each /^[a-z-]+: [1-9][0-9]* cases, 0 failed$/
done
# test-bump-version.sh needs cmake (F13); it runs in the gate job, read by G-GF-CI.

# G-GF-TEST-FIRST: self-test before checker, failing at the parent (S1958); the form of G-ER-TEST-FIRST (F19)
pairs="scripts/test-check-libc-calls.sh:scripts/check-libc-calls.py scripts/test-check-pure.sh:scripts/check-pure.sh
       scripts/test-goals.sh:scripts/goals.sh scripts/test-check-gates.sh:scripts/check-gates.py
       scripts/test-pre-commit.sh:.githooks/pre-commit scripts/test-pre-push.sh:.githooks/pre-push
       scripts/test-check-selftests.sh:scripts/check-selftests.sh scripts/test-build-configs.sh:scripts/build-configs.sh
       scripts/test-run-unit.sh:scripts/run-unit.sh scripts/test-run-cli-tests.sh:scripts/run-cli-tests.sh
       scripts/test-check-ci-green.sh:scripts/check-ci-green.sh scripts/test-check-needs.sh:scripts/check-needs.py"
body() { git show "${1}:scripts/goals.sh" 2>/dev/null | awk '/^goal_G_GF_/ {s=1} !s && !/^LINT_BASE_MS=/ {print} s && /^}/ {s=0}'; }
bad=0 commits=0; declare -A changed last
for pair in $pairs; do last[${pair##*:}]=$GF_BASE; done
for c in $(git rev-list --reverse "$GF_BASE"..HEAD); do
  commits=$((commits + 1)); s=$(git log -1 --format=%s "$c")
  if [[ $s == "Plan goals:"* ]]; then
    diff -qB <(body "$c^") <(body "$c") >/dev/null || { echo "plan goals commit $c changes more of goals.sh"; bad=1; }
    extra=$(git diff --name-only "$c^" "$c" -- . ':!scripts/goals.sh' ':!scripts/plan-goals.txt' ':!.rulesync' ':!plans' \
            ':!CLAUDE.md' ':!AGENTS.md' ':!.cursor' ':!.github/copilot-instructions.md')
    [ -z "$extra" ] || { echo "plan goals commit $c changes other files"; bad=1; }
    continue
  fi
  site=0
  if [[ $s == "Show the failed items of "* ]]; then
    [ "$(git diff --name-only "$c^" "$c" -- . ':!plans')" = scripts/goals.sh ] || { echo "$c changes more than goals.sh"; bad=1; }
    site=1
  fi
  for pair in $pairs; do
    t=${pair%%:*} k=${pair##*:}
    git diff --quiet "$c^" "$c" -- "$k" && continue
    prev=${last[$k]}; last[$k]=$c; changed[$k]=1
    [ $site = 1 ] && [ "$k" = scripts/goals.sh ] && continue
    [ -n "$(git log --format=%H "$prev..$c^" -- "$t")" ] || { echo "$c changes $k with no self-test change before"; bad=1; continue; }
    w=$(mktemp -d); git worktree add -q --detach "$w" "$c^" 2>/dev/null || { echo "cannot check out the parent of $c"; bad=1; continue; }
    o=$(cd "$w" && bash "$t" 2>/dev/null | tail -n 1)
    [[ $o =~ ^([A-Za-z0-9-]+:\ )?[0-9]+\ cases,\ [1-9][0-9]*\ failed$ ]] || { echo "$t at the parent of $c: '$o'"; bad=1; }
    git worktree remove --force "$w"
  done
done
for pair in $pairs; do k=${pair##*:}; [ -n "${changed[$k]:-}" ] || { echo "never changed: $k"; bad=1; }; done
echo "test-first: $commits commits, ${#changed[@]} checkers, $bad"   # /^test-first: [1-9][0-9]* commits, 12 checkers, 0$/

# G-GF-UNCHANGED: no product file changed but the two calls (S1956)
git diff --name-only "$GF_BASE" HEAD -- core cli stdlib estimates phrases schemas renderers/lib bindings tests samples
                                                # core/src/parse.c and core/src/plan.c, nothing else
git diff -U0 "$GF_BASE" HEAD -- core/src/parse.c core/src/plan.c | grep -cE '^[-+][^-+]'   # 5: the two calls and the include of text.h

# G-GF-SAME: every output is the same at GF_BASE and HEAD (S1903, S1957)
w=$(mktemp -d)
scripts/build-plain.sh "$GF_BASE" "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null   # else fail
python3 -B scripts/compare-outputs.py "$w/base/ozen" "$w/new/ozen" tests/golden samples 2>&1 | tail -n 1
                                                # /^compare: [1-9][0-9]* contexts, [1-9][0-9]* runs, 0 differ, 0 allowed, 0 stale$/
rm -rf "$w"

# G-GF-LINT-TIME: the lint passes within the budget of Q32 (S1916); LINT_BASE_MS is the median recorded at P0-2
git diff --cached --quiet                       # exit 0 (a clean index; else the goal fails: "index not clean")
for i in 1 2 3; do s=$(date +%s%N); scripts/goals.sh --lint >/dev/null || echo fail; echo $(( ($(date +%s%N) - s) / 1000000 )); done \
  | sort -n | sed -n 2p                         # <= LINT_BASE_MS + 2000, and no "fail" line
scripts/goals.sh --lint 2>&1 | grep -c 'skipped (need'   # 0 (every tier-2 tool present)

# G-GF-DETAILS: each goal of S1925 names the failed item (the cases of test-goals.sh, P1-4)
grep -oE '\bdetails-(unit|pure|selftests|cli|rend|oom)\b' scripts/test-goals.sh | sort -u | wc -l   # 6
bash scripts/test-goals.sh 2>&1 | grep -cE '^FAIL details-'                                         # 0
bash scripts/test-goals.sh 2>/dev/null | tail -n 1                                                  # /^test-goals: [1-9][0-9]* cases, 0 failed$/

# G-GF-PICKS: the pick of every want_last site was checked (S1967)
n=$(grep -cE '^\s+want_last "' scripts/goals.sh); r=$(grep '^- Pick check: ' $GF | sed 's/: `.*//' | sort -u | wc -l)
echo "$n $r"                                    # n >= 1 and r >= n

# G-GF-LOCAL: the local push class (S1932–S1934)
s=$(date +%s); scripts/goals.sh --push-local | grep '^push-local:'; echo $(( $(date +%s) - s ))
                                                # /^push-local: (4[3-9]|[5-9][0-9]) goals, \1 passed, 0 failed, [0-9]+ not run$/; <= 900

# G-GF-RULES: the rules of K28, K31 and K34 are written (S1951–S1953, S1979)
grep -c 'starts at the commit recorded in its §9' .rulesync/rules/overview.md CLAUDE.md                  # 1 each
grep -c 'runs `scripts/goals.sh --push-local`, pushes, and reads the CI runs' .rulesync/rules/overview.md CLAUDE.md  # 1 each
SK=~/Documents/Personal/dotfiles/claude/skills/verifiable-plan/SKILL.md
TP=~/Documents/Personal/dotfiles/claude/skills/verifiable-plan/template.md
grep -cE 'フェーズゲート.*(push|プッシュ).*CI|フェーズゲート.*CI.*(push|プッシュ)' $SK              # >= 1
grep -cE 'フェーズゲート.*(push|プッシュ).*CI|フェーズゲート.*CI.*(push|プッシュ)' $TP              # >= 1
cat $SK $TP | grep -c 'push はしない'                                                              # 0
if grep -q '^- Skill commit: yes' $GF; then
  git -C ~/Documents/Personal/dotfiles status --porcelain -- claude/skills/verifiable-plan/SKILL.md \
    claude/skills/verifiable-plan/template.md                                                         # empty
fi

# G-GF-FAST: each fast self-test ends within 5 s here (S1981)
awk '$1 !~ /^#/ && / fast( |$)/' scripts/selftests.txt | wc -l                   # >= 1
# for each such line, the self-test (the fields after the checker that are not @JOB, !TOOL or fast): <= 5000 ms

# G-GF-DOCS: CONTRIBUTING.md names the new helpers, lists and scripts (S1954)
for w in want_last 'has TOOL' scripts/core-libc-allowed.txt scripts/cli-case-tools.txt --push-local \
         scripts/check-ci-green.sh 'CI-Fix:' '# tier 2' '# range-start' '!TOOL'; do
  grep -cF -- "$w" CONTRIBUTING.md
done                                            # each >= 1

# G-GF-CI: the CI runs of each phase gate recorded so far, and the hand runs (S1960, S1974)
gates=$(sed -n 's/^- \(P[0-9]-[0-9]\) gate: pushed `[0-9a-f]\{40\}`.*/\1/p' $GF)
[ -n "$gates" ]                                 # else fail: "no gate record"
for g in $gates; do
  sha=$(sed -n "s/^- $g gate: pushed \`\\([0-9a-f]\\{40\\}\\)\`.*/\\1/p" $GF)
  for wf in ci.yml agents.yml; do
    s=$sha; c=$(gh run list --workflow $wf --event push --commit "$s" -L 1 --json conclusion --jq '.[0].conclusion // "none"')
    while [ "$c" = none ] && [ -z "$(git diff --name-only "$s^" "$s" -- . ':!plans')" ]; do   # ci.yml ignores a push of plans/** only
      s=$(git rev-parse "$s^"); c=$(gh run list --workflow $wf --event push --commit "$s" -L 1 --json conclusion --jq '.[0].conclusion // "none"')
    done
    echo "$c"
  done
done                                            # each success
if grep -q '^- P3-5 gate: pushed' $GF; then
  for h in 'hand run' 'second hand run' 'failing run linux' 'failing run checks-build'; do
    grep -c "^- P3-5 $h: \`[0-9]*\`" $GF       # 1 each
  done
  # the createdAt of the second hand run is before the updatedAt of the first (gh run view ID --json …)   # true
fi
for h in hand 'second hand'; do
  id=$(sed -n "s/^- P3-5 $h run: \`\\([0-9]*\\)\`.*/\\1/p" $GF)
  [ -n "$id" ] && gh run view "$id" --json conclusion,jobs --jq '.conclusion, ([.jobs[] | select(.conclusion != "success")] | length)'
done                                            # once P3-5 is recorded: success, 0 for each
id=$(sed -n 's/^- P3-5 failing run linux: `\([0-9]*\)`.*/\1/p' $GF)
[ -n "$id" ] && { gh run view "$id" --json jobs --jq '.jobs[] | select(.name == "platforms") | .conclusion'   # failure
                  gh run view "$id" --log | awk -F '\t' '$1 == "platforms"' |
                    grep -cE 'needs: linux: failure' / 'goal G-PLAT-IOS: ' / 'goal G-PLAT-ANDROID: ' ; }   # >= 1 each
id=$(sed -n 's/^- P3-5 failing run checks-build: `\([0-9]*\)`.*/\1/p' $GF)
[ -n "$id" ] && gh run view "$id" --log | awk -F '\t' '$1 == "checks"' | grep -cE 'goal G-[A-Z0-9-]+: (pass|FAIL)'   # >= the goals of checks in ci/goals.txt
since=$(git log -1 --format=%cI "$GF_BASE")
gh run list --workflow ci.yml -L 100 --json event,conclusion,createdAt \
  --jq "[.[] | select(.event != \"push\" and .conclusion == \"cancelled\" and .createdAt >= \"$since\")] | length"   # 0

# G-GF-ALL: the lint, the standing goals of §5.1 that run here, every G-GF-* above, and all four gates recorded
scripts/goals.sh --lint; echo $?                # 0
scripts/goals.sh --local G-REPO-SETUP G-REPO-GATES-NONEMPTY G-REPO-GATES-NEED G-REPO-NO-PLAN-DEPS G-REPO-SELFTEST-COVERAGE \
  G-CORE-LIBC-CALLS G-CORE-UNIT-LIST G-REPO-SELFTESTS; echo $?   # 0
grep -cE '^- P(1-6|2-4|3-5|4-3) gate: pushed `[0-9a-f]{40}`' $GF   # 4
```

- When a test fails, the test is not loosened: the cause is found, and a mismatch with the spec is reported to the user.
- `G-GF-SELFTESTS`, `G-GF-DETAILS`, `G-GF-PICKS` and `G-GF-LOCAL` check K20–K29 on this machine; `G-GF-CI` checks K26, K27, the push-class jobs and `test-bump-version.sh` (in `gate`) on GitHub. Only the first real wait of `publish` (no release is made in this plan), the reading of the detail lines by a person, the choice of committing the skill, and the cost of `--push-local` go to §8.

### 5.3 Coverage table

| S item | Aspect | Test or goal | Way to break | Main task |
| --- | --- | --- | --- | --- |
| S1900 | normal, empty input | `test-check-libc-calls.sh` `clean-tree` (0 findings), `empty-input` (no core files: exit 1) | exit 0 with no file read | P1-2 |
| S1901 | finding | `test-check-libc-calls.sh` `strcmp-call`, `strtol-call`, `header-inline-call`, `initializer-call`, `builtin-strcmp`; `own-static`, `function-pointer-param`, `struct-member-call`, `cast-paren`, `allowed-memcpy` (no finding each) | treat every unknown name as defined | P1-2 |
| S1902 | escape | `test-check-libc-calls.sh` `prototype-then-call` | count a prototype as a definition | P1-2 |
| S1903 | real path | `G-CORE-LIBC-CALLS` passes at `HEAD`; `G-GF-SAME` 0 differ; the historic trees (`dbbc7c19`, `6f91e85f^`) give their findings (§9) | keep `strcmp` in `parse.c` | P1-1, P1-2 |
| S1904 | parsing | `test-check-libc-calls.sh` `in-comment`, `in-string`, `in-char`, `in-if0` (no findings); `split-line-call`, `macro-body-call`, `continued-macro-call` (findings) | read comments | P1-2 |
| S1905 | list format | `test-check-libc-calls.sh` `allowed-no-reason`, `allowed-unused`, `allowed-missing`, `allowed-empty` | ignore the reason field | P1-2 |
| S1906 | one list | `test-check-pure.sh` `allowed-from-list` (a name added to the list is accepted by `check-pure.sh`) | keep the inline list | P1-2 |
| S1907 | placement | `G-REPO-SETUP` (`lists`, S1912) | place it in tier 2 | P1-2 |
| S1908 | real path, all configs, sanitizer runtime | `test-goals.sh` `pure-four-configs` (a symbol only in a debug library fails), `pure-config-missing`; `test-check-pure.sh` `san-runtime-ok` (`--san`), `asan-in-release` (finding without `--san`); `G-GF-CI` (`linux`) | read the release libraries only; accept the prefixes without `--san` | P3-1 |
| S1909 | list format | `test-check-gates.sh` `tier2-marker`, `tier2-marker-twice` | accept any comment | P1-3 |
| S1910 | skip here | `test-goals.sh` `tier2-skip-local` (a fake missing tool: `skipped (need X)`, exit 0) | fail as today | P1-3 |
| S1911 | CI | `test-goals.sh` `tier2-ci` (`GITHUB_ACTIONS=true`: the goal does not run, the `tier 2:` line is there) | run tier 2 in CI | P1-3 |
| S1912 | consistency | `test-check-gates.sh` `tier1-needs-tool`, `tier2-no-need`, `tier2-not-in-ci` | skip the check | P1-3 |
| S1913 | normal, failure | `test-goals.sh` `nofloat-double` (a `double` in a copy fails), `nofloat-clean`; §9 records the time | compile only one file | P1-3 |
| S1914 | placement | `G-REPO-SETUP` (`lists`); the five goals after `# tier 2` and in `checks` | leave one out of `ci/goals.txt` | P1-3 |
| S1915 | condition | `test-goals.sh` `vocab-frozen-staged` (unit tests run), `vocab-not-staged` (not run), `vocab-job` (not run) | always run them | P1-3 |
| S1916 | cost | `G-GF-LINT-TIME` | add a `sleep 3` to a tier-2 goal | P1-3, P1-6 |
| S1917 | normal | `test-goals.sh` `want-last-pass` | print another text | P1-4 |
| S1918 | failure, limit | `test-goals.sh` `want-last-pick`, `want-last-limit` (41 matching lines: 40 and `... 1 more`) | print all lines | P1-4 |
| S1919 | no match, empty | `test-goals.sh` `want-last-no-pick` (first lines), `want-last-empty` (`(no output)`) | print nothing when no line matches | P1-4 |
| S1920 | `want_ok` | `test-goals.sh` `want-ok-details` | drop the output as today | P1-4 |
| S1921 | artifact | `test-goals.sh` `job-logs` (a fake job writes `out/goals/JOB/GOAL.1.log`); the artifact names the folder (`G-REPO-WORKFLOWS`) | write the log to a temporary folder | P1-4 |
| S1922 | escape | `test-check-gates.sh` `summary-tail`, `summary-tail-1`, `summary-tail-var`, `summary-grep`, `summary-helper`; `want-last-ok` (no finding) | match `tail -n 1` only | P1-4 |
| S1923 | real path | `G-REPO-GATES-NONEMPTY` 0 findings; §9 lists each rewritten site and where its goal passed | restore one old site | P1-4, P1-6 |
| S1924 | hook, other caller | `test-pre-commit.sh` `details-shown`; `test-bump-version.sh` `goal-output-shown` (in `gate`, read by `G-GF-CI`) | keep the old `grep` | P1-4 |
| S1925 | real path, each goal | `G-GF-DETAILS`: `test-goals.sh` `details-unit`, `details-pure`, `details-selftests`, `details-cli`, `details-rend`, `details-oom` (each a fake tool output with one failure; the detail line names it) | drop `PICK` for one goal | P1-4 |
| S1926 | skip | `test-check-selftests.sh` `tool-missing-skip`, `tool-present-run`, `ozen-release-file`, `tool-and-job` (`!TOOL` before `@gate`), `ozen-wasm-file`, `ozen-wasm-missing` | run every line | P2-1 |
| S1927 | fail in CI | `test-check-selftests.sh` `skip-fails-ci` | skip in CI | P2-1 |
| S1928 | real path | `G-REPO-SELFTESTS` passes here with `--local` (§9: count and time); `goal_G_REPO_SELFTESTS` has no `cmake`; `test-goals.sh` `selftests-local-all-skipped` (the lines of `@JOB` do not count as runs here) | keep `cmake` in `need` | P2-1 |
| S1929 | normal, empty | `test-build-configs.sh` `four-configs` (each output exists, `libozen.so` too; a release `-O3 -DNDEBUG` and a san `-fsanitize` in the compile lines; the embedded sources generated), `bad-config`, `empty-input` | build release only; skip the shared library | P2-2 |
| S1930 | normal, failure | `test-run-unit.sh` `all-pass`, `one-fails` (name and 5 lines), `empty-input` | exit 0 with no test | P2-2 |
| S1931 | drift | `test-goals.sh` `unit-list-extra`, `unit-list-missing`, `unit-list-args` | compare counts only | P2-2 |
| S1932 | target | `test-goals.sh` `push-local-worktree` (an uncommitted change is not seen; the worktree is gone after) | run in the working tree | P2-2 |
| S1933 | summary, empty, coverage | `test-goals.sh` `push-local-not-run` (a fake missing tool), `push-local-failure`, `push-local-no-goals`, `push-local-gate-selftests`, `push-local-lint-range`, `push-local-skips-shown` (the skips of the lint and of the self-tests of `gate` and `wasm` are `not run:` lines), `tools-push-local`, `skip-missing-ci` (`--skip-missing` refused under `GITHUB_ACTIONS=true`) | drop the `not run` lines; leave out the `gate` self-tests | P2-2 |
| S1934 | real path, cost | `G-GF-LOCAL` | add a `sleep 400` | P2-2, P2-4 |
| S1935 | real path | `test-goals.sh` `unit-without-ctest`; `test-run-cli-tests.sh` `case-tool-missing`; `G-GF-LOCAL` runs both goals | keep `need ctest` | P2-2 |
| S1936 | decide | `test-check-ci-green.sh` `green`, `red`, `in-progress-skipped`, `cancelled-no-failure-skipped`, `cancelled-with-failure-red` (a fake `gh`), `gh-args-main` (`--workflow ci.yml --branch main`), `gh-view-error` (a failed `gh run view` is unknown) | take the newest run | P2-3 |
| S1937 | fix | `test-check-ci-green.sh` `red-with-trailer`, `red-old-trailer`, `red-trailer-in-second-commit` | accept any trailer | P2-3 |
| S1938 | unknown | `test-check-ci-green.sh` `gh-missing`, `gh-error`, `unknown-ok` | pass when `gh` fails | P2-3 |
| S1939 | hook | `test-pre-push.sh` `red-main-stops`, `red-main-fix-passes`, `other-branch-not-checked`, `tag-not-checked`, `red-main-weakened-checker` (the remote's check decides), `red-main-no-checker` (the hook says so) | check every ref | P2-3 |
| S1940 | cost | `test-check-ci-green.sh` `time` (fake `gh`, fails above 10 s) | sleep in the loop | P2-3 |
| S1941 | normal, empty | `test-check-needs.sh` `all-success`, `one-failure`, `skipped`, `empty-input`, `not-json` | exit 0 on skipped | P3-2 |
| S1942 | rule, real path | `test-check-gates.sh` `platforms-no-not-cancelled`, `platforms-needs-step`; `G-GF-CI` (S1974) | drop `!cancelled()` from `platforms` | P3-2, P3-5 |
| S1943 | rule | `test-check-gates.sh` `goals-step-no-condition`, `later-step-no-condition`, `agents-job-step` | check the goals step only | P3-2 |
| S1944 | artifact | `test-goals.sh` `workflows-digest-upload` (a copy of `ci.yml` whose upload step has no `if:` fails `G-REPO-WORKFLOWS`) | upload only on success | P3-2 |
| S1945 | concurrency | `test-goals.sh` `workflows-concurrency` (a copy with today's group fails `G-REPO-WORKFLOWS`); `G-GF-CI` (no cancelled run) | keep today's group | P3-3 |
| S1946 | release order | `test-goals.sh` `workflows-publish-order` (copies of `release.yml` with the step after `gh release create`, after the download, or missing, each fail `G-REPO-WORKFLOWS`) | put the step after the release is created | P3-4 |
| S1947 | tag run | `test-check-ci-green.sh` `sha-success`, `sha-failure`, `sha-cancelled`, `sha-timeout`; P3-4 runs it on a real green `main` commit (§9), `gh-args-sha` (`--event push`), `sha-wait-then-success` (the loop polls again) | accept a cancelled run | P3-4 |
| S1948 | finding, exceptions | `test-check-gates.sh` `tag-any-name` (a tag of `git tag -l` with no `-start`), `tag-build-plain`, `tag-git-show`, `tag-worktree-add`, `tag-v-ok` (no finding), `tag-exception-used` | read the old patterns only | P1-5 |
| S1949 | real path | `G-REPO-NO-PLAN-DEPS` 0 findings | rewrite one tag read back | P1-5 |
| S1950 | range line | `test-check-gates.sh` `range-start-ok`, `range-start-malformed`, `range-start-unknown`, `range-start-missing` | accept any word | P1-5 |
| S1951 | rule text | `G-GF-RULES` | keep the old sentence | P1-5 |
| S1952 | rule text | `G-GF-RULES`; `G-REPO-RULESYNC` in `agents` | write the overview only | P4-1 |
| S1953 | skill | `G-GF-RULES` (the skill lines) | leave the skill | P4-1 |
| S1954 | documents | `G-GF-DOCS` | drop one name from `CONTRIBUTING.md` | P4-1 |
| S1955 | leftover | `test-check-gates.sh` `empty-list-grep-rl`, `empty-list-find`, `empty-list-guarded` (no finding); `G-REPO-GATES-NONEMPTY` | accept `""` comparisons | P1-4 |
| S1956 | invariant | `G-GF-UNCHANGED` | change a file under `cli/` | each task |
| S1957 | invariant | `G-GF-SAME` | change one diagnostic text | P1-1, each phase gate |
| S1958 | order | `G-GF-TEST-FIRST` | commit a checker change before its self-test change | each task |
| S1959 | self-tests | `G-GF-SELFTESTS` | break one case's expectation | each task |
| S1960 | real path, schedule class | `G-GF-CI` | make one schedule-class job fail in the hand run | P1-6, P2-4, P3-5, P4-3 |
| S1961 | escape | `test-check-gates.sh` `want-last-zero-count`, `want-last-nonliteral`, `want-last-exception-used` | check `want_re` only | P1-4 |
| S1962 | tool scan | `test-check-gates.sh` `need-sees-want-last` | read `want_ok` only | P1-4 |
| S1963 | optional tool | `test-goals.sh` `has-present`, `has-missing-no-fail`; `test-check-gates.sh` `need-has-optional` (no finding), `need-has-other-tool` (finding) | let `has` fail the goal | P2-1 |
| S1964 | other readers | `test-goals.sh` `selftest-coverage-skipped` | keep `0 failed$` | P2-1 |
| S1965 | rule | `test-check-gates.sh` `platforms-if-not-cancelled` (no finding), `platforms-if-other` (finding) | accept any condition | P3-2 |
| S1966 | test properties | `test-run-unit.sh` `will-fail-san`, `will-fail-passes`, `span-nesting-args` | ignore `WILL_FAIL` | P2-2 |
| S1967 | picks | `G-GF-PICKS` | rewrite a site with no pick check | P1-4 |
| S1968 | hook | `test-pre-commit.sh` `skip-shown` | show nothing on success | P1-3 |
| S1969 | order, parallel | §9 record of P2-2 (`- Serial check: same results`, both outputs compared with `diff`) | write a shared file under `build/` from two goals | P2-2 |
| S1970 | token | `test-check-gates.sh` `release-gh-no-token`, `release-job-token` (no finding) | look at `ci.yml` only | P3-4 |
| S1971 | tag ref | `test-check-ci-green.sh` `sha-tag-ref` (a fake run with `headBranch` `v9.9.9`) | read `main` runs only | P3-4 |
| S1972 | real `gh` | `test-pre-push.sh` `no-real-gh` (a `gh` that records calls is first on `PATH` for every case; no call reaches the real one) | call `gh` from the old cases | P2-3 |
| S1973 | CLI case tools | `test-run-cli-tests.sh` `case-tool-missing`, `case-tool-ci-fails`, `case-tool-unknown-case` | run every case | P2-2 |
| S1974 | real path on GitHub | `G-GF-CI` (the two failing hand runs of P3-5); `test-goals.sh` `workflows-fail-job-push` (a `fail_job` step without the event condition fails `G-REPO-WORKFLOWS`) | drop `!cancelled()` from a later step of `platforms` | P3-2, P3-5 |
| S1975 | tools | `test-goals.sh` `c23-one-toolchain` (fails), `c23-no-clang` (fails with `need`) | keep `[1-9][0-9]* toolchains` | P1-3 |
| S1976 | other run classes | `test-check-ci-green.sh` `main-schedule-red` (stops), `main-schedule-red-fixed` (the trailer of that run passes), `main-dispatch-red` (stops) | read push runs only | P2-3 |
| S1977 | combinations | `test-check-ci-green.sh` `main-push-red-schedule-green` (red), `main-fail-job-red` (green) | read the hand runs with `fail_job` too | P2-3 |
| S1978 | commits not pushed | `test-pre-commit.sh` `unpushed-31` (refused), `unpushed-30` (passes), `unpushed-ok` (`OZEN_UNPUSHED_OK=1` passes and says so), `unpushed-no-upstream` (passes and says why) | count from the root, not from the upstream | P4-1 |
| S1979 | rule text | `G-GF-RULES` | change `SKILL.md` only | P4-1 |
| S1980 | hook | `test-pre-commit.sh` `fast-selftest-fails` (a staged checker whose fast self-test fails is refused, with its `FAIL` line), `fast-selftest-goals` (the same with the line of `scripts/goals.sh`), `fast-selftest-passes`, `fast-selftest-not-staged` (no staged checker: none runs), `fast-selftest-slow-line` (a line without `fast` does not run), `fast-selftest-skip-shown` | run no self-test | P2-1, P4-2 |
| S1981 | time | `G-GF-FAST` | mark a slow self-test `fast` | P2-1 |
| S1982 | broken tool | `test-goals.sh` `has-broken-tool` (a `node` that exits 127: `has` returns 1); `test-check-selftests.sh` `tool-broken` (`skip: … (need node)`), `tool-broken-ci` (a failure under `GITHUB_ACTIONS=true`) | `command -v` only | P2-1 |

**Independent audit (2026-12-08)**: 38 findings (21 on missing aspects, 2 on hand-overs, 10 on the goal commands, 5 on the facts). 35 were taken whole and 3 in part:
- The audit's "check that the commit of the skill was made" is taken in part: `G-GF-RULES` reads the dotfiles repository only when §9 records the user's yes (`- Skill commit: yes`); whether to commit stays the user's choice (§8).
- "A schedule run is not cancelled" is checked through the cancelled runs of every event but `push` since the range start, not by waiting for a scheduled run inside the plan.
- The parallel runs of `--push-local` (S1969) are checked once by a record at P2-2, not by a goal: running the class twice costs about 7 min at every gate.

---

## 6. Phases and tasks

Status is reported per phase and per kind of check. Example: "Phase 1: the self-tests pass here; the lint passes in the hook; `--push-local` not yet; CI: push run 1234 success."

Each task commits the self-test cases of its checker before the checker (D300), and records in §9 the mutation checks of its rows. Each phase ends with a gate that runs the local push class (from P2-2 on), pushes after the user's answer, and reads the CI runs of the push (K31 applied to this plan).

### Phase 0 — Decisions and preparation (no change to the gates)

- **P0-1** Decide D300–D315 with the user and write the decisions into this file. Done when: `G-GF-DECISIONS` gives 16, 0, 16 (21, 0, 21 since D316–D320 were added at P1-6; 22, 0, 22 since D321 was added at P2-2).
- **P0-2** Start. Precondition: the user asked to start; the estimates rest plan has ended (`git tag -l er-end` prints `er-end`; `grep -c '^G-' scripts/plan-goals.txt` gives 0); `git status --short` is empty; `main` is green (the newest decisive `ci.yml` push run succeeded). Move this file from the review's drafts into `plans/` and commit it. Record in §9: `- Range start: <SHA of HEAD>`; three runs of `scripts/goals.sh --lint` and their median (`LINT_BASE_MS`); the summary-only sites of `scripts/goals.sh` with their lines and forms (F2 again); the statements of F12; the tag reads that the widened `plans` check of S1948 would find (a draft run outside the repository); the self-tests that read `build/core-gcc-release/ozen` (F6); the line numbers of §3 again; the count of contexts of `scripts/compare-outputs.py` on two builds of `HEAD` by `scripts/build-plain.sh` (0 differ). Done when: `grep -c '^- Range start: [0-9a-f]\{40\}$' plans/ozen-gate-feedback.md` gives 1; `grep -c '^- P0-2 record:' plans/ozen-gate-feedback.md` gives 1.
- **P0-3** Goals, in a commit whose subject starts with `Plan goals:`. Turn §5.2 into `goal_G_GF_*` with `LINT_BASE_MS` from P0-2; write `scripts/plan-goals.txt` with the `# range-start` line; add this plan to the list of plans in `.rulesync/rules/overview.md` with the in-progress sentence and the prefix `G-GF-*`; copy into the generated files by hand. Done when: `scripts/goals.sh --list` lists every `G-GF-*` of §5.2; `G-GF-DECISIONS` passes; `scripts/goals.sh --lint` exits 0.

### Phase 1 — Commit time

- **P1-1** Rewrite `core/src/parse.c:708` and `core/src/plan.c:1177` with `ozni_strcmp` and `ozni_strncmp`. Done when: `G-GF-SAME` gives 0 differ; `G-GF-UNCHANGED` lists the two files only with 5 changed lines (the two calls and `#include "text.h"` in `parse.c`).
- **P1-2** K20: `scripts/test-check-libc-calls.sh` with the cases of S1900–S1905 and `scripts/test-check-pure.sh` `allowed-from-list`; then `scripts/core-libc-allowed.txt`, `scripts/check-libc-calls.py`, `scripts/check-pure.sh` reading the list, `G-CORE-LIBC-CALLS` in tier 1 of `scripts/lint.txt`, the lines of `scripts/selftests.txt`. Run the checker on the trees of `dbbc7c19` and `6f91e85f^` and record the findings. Done when: `G-CORE-LIBC-CALLS` passes; the self-tests pass; mutations recorded.
- **P1-3** K22: the cases of S1909–S1915, S1968 and S1975; then the tier in `scripts/goals.sh`, `scripts/check-gates.py lists` and `.githooks/pre-commit`, `G-CORE-NOFLOAT` at `-O0` in parallel, `G-CORE-C23-SUBSET` with `need`, `G-VOCAB-CHECK-FAST`, the lines of `scripts/lint.txt` and `ci/goals.txt`. Done when: `G-REPO-SETUP` passes; `scripts/goals.sh --lint` exits 0 with the five tier-2 goals run (not skipped); `GITHUB_ACTIONS=true scripts/goals.sh --lint | grep -c '^tier 2: 5 goals, run by ci/goals.txt$'` gives 1; `G-GF-LINT-TIME` passes; mutations recorded.
- **P1-4** K23 and B-O5: the cases of S1917–S1922, S1924, S1925, S1955, S1961 and S1962; then `want_last`, `want_ok`'s details, the logs of `--job`, the rules of `nonempty` and `need`, the pre-commit hook, `scripts/test-bump-version.sh`; then each summary-only site and each statement of F12, one goal per commit with the subject `Show the failed items of GOAL`, changing `scripts/goals.sh` only (each goal passing before and after, here with `--local` or, for the goals that need tools missing here, at the CI run of P1-6), and for each site one pick check: run the site's command on a failing input (a copy with one failure, or a fake tool output), and record the detail line in §9. Done when: `G-REPO-GATES-NONEMPTY` and `G-REPO-GATES-NEED` pass; `G-GF-DETAILS` and `G-GF-PICKS` pass; §9 lists each rewritten site; mutations recorded.
- **P1-5** K28: the cases of S1948 and S1950; then the widened `plans` check and the `# range-start` rule of `lists` in `scripts/check-gates.py`; rewrite the tag reads it finds to commits, or add exception lines with reasons; the sentence of S1951 in `.rulesync/rules/overview.md` and the generated files. Done when: `G-REPO-NO-PLAN-DEPS` and `G-REPO-SETUP` pass; `G-GF-RULES` passes its first line; mutations recorded.
- **P1-6** Gate: run every `G-GF-*` that does not need CI, every lint goal and the standing goals of §5.1 that run here; ask the user; run `G-REPO-NOREPLY`; push; read the push run of `ci.yml` and the `agents` run; record `- P1-6 gate: pushed \`<SHA>\` …` with the run IDs. If a goal fails in CI, the task stops, and §9 records the cause and the user's answer before the next push. Done when: `G-GF-SELFTESTS`, `G-GF-TEST-FIRST`, `G-GF-UNCHANGED`, `G-GF-SAME`, `G-GF-LINT-TIME` and `G-GF-CI` pass.

### Phase 2 — Before the push

- **P2-1** K24: the cases of S1926, S1927, S1963 and S1964; then `has`, `scripts/check-selftests.sh`, the readers in `scripts/check-gates.py`, the `!TOOL` fields of `scripts/selftests.txt`, `G-REPO-SELFTESTS` without `cmake ctest`, `G-REPO-SELFTEST-COVERAGE`. Then K36: the cases of S1982; then the light calls of `has` and of `!TOOL`. Then K35: the cases of S1980; then the field `fast` in `scripts/selftests.txt` and in `scripts/check-selftests.sh`, and the hook. Done when: `G-REPO-SELFTESTS`, `G-REPO-SELFTEST-COVERAGE` and `G-REPO-GATES-NEED` pass here with `--local` (§9: count, skipped and time); `G-GF-FAST` passes; the self-tests pass; mutations recorded.
- **P2-2** K25: `scripts/test-build-configs.sh`, `scripts/test-run-unit.sh`, the cases of S1931–S1933, S1935, S1966 and S1973; then `scripts/build-configs.sh`, `scripts/run-unit.sh`, `scripts/cli-case-tools.txt` and `scripts/run-cli-tests.sh`, `G-CORE-UNIT-LIST`, `--push-local`, the fallbacks of `G-CORE-UNIT` and `G-CLI-TESTS`. Run `--push-local -j 1` once and compare its result per goal with the default run (S1969). Done when: `G-GF-LOCAL` and `G-CORE-UNIT-LIST` pass; §9 has `- Serial check: same results`; mutations recorded.
- **P2-3** K29 and K32: `scripts/test-check-ci-green.sh` with the cases of S1976 and S1977, the cases of S1939 and S1972 in `scripts/test-pre-push.sh`; then `scripts/check-ci-green.sh` and `.githooks/pre-push`. Done when: the self-tests pass; `scripts/check-ci-green.sh --main --range HEAD~1..HEAD` prints `main is green` or `main is red` (a real answer, recorded in §9); mutations recorded.
- **P2-4** Gate: `G-GF-LOCAL`; ask the user; push (the new pre-push hook runs on this push; §9 records its output); read the runs; record `- P2-4 gate: pushed \`<SHA>\` …`. Done when: `G-GF-LOCAL`, `G-GF-SELFTESTS`, `G-GF-TEST-FIRST`, `G-GF-SAME` and `G-GF-CI` pass.

### Phase 3 — CI and release

- **P3-1** K21: the cases of S1908 in `scripts/test-goals.sh` and `scripts/test-check-pure.sh`; then `--san` of `scripts/check-pure.sh` and `G-CORE-PURE` over the four configurations. Done when: the cases pass; `G-CORE-PURE` passes here with the outputs of `scripts/build-configs.sh`; mutations recorded.
- **P3-2** K26: `scripts/test-check-needs.sh`, the cases of S1942, S1943, S1965 in `scripts/test-check-gates.sh`, and S1944, S1974 in `scripts/test-goals.sh`; then `scripts/check-needs.py`, the rules of `lists` and `workflows`, the conditions of `ci.yml` and `agents.yml`, and the input `fail_job` (D315). Done when: `G-REPO-SETUP` and `G-REPO-WORKFLOWS` pass; mutations recorded.
- **P3-3** K27: the case of S1945; then the group of D309 in `ci.yml` and its check in `G-REPO-WORKFLOWS`. Done when: `G-REPO-WORKFLOWS` passes; mutation recorded.
- **P3-4** K30: the cases of S1946, S1947, S1970 and S1971; then `--sha`, `--ref`, `--wait` of `scripts/check-ci-green.sh`, the token rule of `workflows` over `release.yml`, and the step and the job token of `publish`. Done when: the self-tests pass; `G-REPO-SETUP` and `G-REPO-WORKFLOWS` pass; `scripts/check-ci-green.sh --sha <SHA of the newest green main push run> --ref refs/heads/main --wait 0` exits 0 (§9); mutations recorded.
- **P3-5** Gate: `G-GF-LOCAL`; ask the user; push; start one hand run of `ci.yml` and, while it runs, a second one (D309: neither is cancelled); then one hand run with `fail_job=linux` and one with `fail_job=checks-build` (D315); read the runs; record `- P3-5 gate: pushed \`<SHA>\` …`, `- P3-5 hand run: \`<ID>\` …`, `- P3-5 second hand run: \`<ID>\` …`, `- P3-5 failing run linux: \`<ID>\` …` and `- P3-5 failing run checks-build: \`<ID>\` …`. Done when: `G-GF-CI` passes for P1-6, P2-4 and P3-5 and the four hand runs.

### Phase 4 — Rules, documents and the end

- **P4-1** K31, K33, K34 and documents: the cases of S1978; then the limit of D321 in the pre-commit hook; the sentence of D312 in `.rulesync/rules/overview.md` and the generated files; `CONTRIBUTING.md` (S1954); the change of the verifiable-plan skill in `~/Documents/Personal/dotfiles/claude/skills/verifiable-plan/SKILL.md` and `template.md` (S1979); ask the user whether to commit it in that repository, and record the answer in §9 as `- Skill commit: yes|no`. Done when: `G-GF-RULES` and `G-GF-DOCS` pass; `scripts/goals.sh --lint` exits 0.
- **P4-2** Coverage audit: compare §9 with the S items and §5.3; judge each §8 item again; ask an independent subagent the audit question of the verifiable-plan method, with the sources of the self-tests; add tests or write the reason in §9. Done when: `G-GF-COVERAGE` gives empty and 0; §9 has a line `- Coverage audit: <k> findings, <m> taken`.
- **P4-3** Final gate: `G-GF-LOCAL`; ask the user; push; run every goal of §5; record `- P4-3 gate: pushed \`<SHA>\` …`. Done when: `G-GF-ALL` and `G-GF-CI` pass and §9 has the record.
- **P4-4** End, in a commit whose subject starts with `Plan goals:`: remove every `goal_G_GF_*` and `LINT_BASE_MS`; leave `scripts/plan-goals.txt` with its header only; in `.rulesync/rules/overview.md`, drop the in-progress sentence and put back "Every plan below has ended"; copy into the generated files; record `- Retired goals: <date>, <commit>` in §9; ask the user before the push. Done when: `grep -c '^goal_G_GF_' scripts/goals.sh` gives 0; `grep -c '^G-' scripts/plan-goals.txt` gives 0; `G-REPO-SETUP` passes; after the push, `scripts/goals.sh G-REPO-RULESYNC` passes (read from the `agents` run).

---

## 7. Dependencies between tasks

- P0-1 → P0-2 → P0-3 → Phase 1. P0-2 waits for the end of the estimates rest plan (D300).
- P1-1 before P1-2: the new check fails on the two calls.
- P1-3, P1-4 and P1-5 change `scripts/goals.sh` and `scripts/check-gates.py`: one after another, in this order (P1-4's rewrite of the sites relies on the tier of P1-3 for the goals that run in the lint).
- P2-1 before P2-2 (`--push-local` runs `G-REPO-SELFTESTS` and uses `has`). P2-3 is independent of P2-1 and P2-2 but changes `.githooks/pre-push` and `scripts/test-pre-push.sh`, which no other task of the phase changes; it may run in parallel with them in a session of its own.
- P3-1 needs P2-2 (the four configurations here). P3-2, P3-3 and P3-4 change `ci.yml`, `release.yml` or `scripts/check-gates.py`: one after another. P3-4 needs P2-3 (`check-ci-green.sh`).
- Each phase gate after its phase; P4-1 after P3-5; P4-2, P4-3 and P4-4 last, in this order.

---

## 8. Checks handed to the user

- Each push and each hand start of a workflow — Reason a command cannot decide: a push publishes and a hand start spends CI time, which the user decides (D300).
- Whether the detail lines of a failing goal are enough to find the cause without running it again — Reason a command cannot decide: S1925 and S1967 check that each line names the failed item; whether that is enough to act on is a reader's judgment.
- Whether to commit the change of the verifiable-plan skill in the dotfiles repository — Reason a command cannot decide: the user's rule asks before each commit of that repository; once the answer is recorded, `G-GF-RULES` checks that it was carried out.
- Whether the first real release after this plan waits for the tag's `ci.yml` run and goes on — Reason a command cannot decide: no `ci.yml` run of a tag has ever happened (F14), and making a release is the user's decision; S1946, S1947, S1970 and S1971 check the step, the token and the reading of a tag run with fakes.
- Whether the time of `--push-local` at each phase gate is acceptable in daily work — Reason a command cannot decide: S1934 bounds it at 900 s; whether that cost is worth it is a judgment of the user.

---

## 9. Facts to record during the work

- P0-2: `- Range start: <SHA>`, then one line `- P0-2 record: <SHA>` with the lint times and `LINT_BASE_MS`; the summary-only sites and the statements of F12; the tag reads found by the widened check; the self-tests that read the release `ozen`; the line numbers of §3 again; the count of contexts of `scripts/compare-outputs.py`.
- Each task: the mutation checks, one line each: `- Mutation check: <test> — <S item>, <way to break>: <how it failed>. Restored: pass`.
- P1-2: the findings of the checker on `dbbc7c19` and `6f91e85f^`.
- P1-4: each rewritten site, `<goal>: <old form> → want_last … PICK`, and where the goal passed; one `- Pick check: GOAL "LABEL": <detail line>` per site.
- P2-1: the count and the time of the self-tests here, and the skipped ones with their tools.
- P2-2: `- Serial check: same results` (or the goals that differ, which stop the task).
- P1-6, P2-4, P3-5, P4-3: the gate results, as `- PX-Y gate: pushed \`<SHA>\`, ci.yml push <ID> <result>, agents <ID> <result>`; at P2-4, the output of the pre-push hook; at P3-5, the four hand runs in the forms of P3-5.
- P4-1: `- Skill commit: yes|no`, the user's answer.
- P4-2: `- Coverage audit: <k> findings, <m> taken`, and each finding not taken with its reason.
- P4-4: `- Retired goals: <date>, <commit>`, then the goals removed.

### Records

- Range start: b32fe62d596fa5d815f4152e52cb8b1bb76f27c5
- P0-2 record: b32fe62d596fa5d815f4152e52cb8b1bb76f27c5 (2026-12-10; `er-end` exists, `scripts/plan-goals.txt` holds its header only, the working tree is clean, and the newest `ci.yml` push run of `main`, 48100334304, succeeded).
  - Lint: three runs of `scripts/goals.sh --lint` with a clean index took 4939, 4945 and 4972 ms; `LINT_BASE_MS` = 4945.
  - Outputs: `scripts/compare-outputs.py` on two builds of `HEAD` by `scripts/build-plain.sh`: `compare: 1885 contexts, 54809 runs, 0 differ, 0 allowed, 0 stale`.
  - Summary-only sites of `scripts/goals.sh` (F2), 59 goals, as `GOAL: LINE(form)`; "direct" is `"$(COMMAND 2>&1 | tail -n 1)"`, "stderr dropped" the same with `2>/dev/null`, "variable" a summary kept in a variable first, "grep summary" a summary taken with `grep`: G-API-ESTIMATES-LAYER: 530(direct), 534(direct), 539, 542, 549, 552(stderr dropped), 544(variable); G-API-FORMATS: 504(variable); G-API-IR-INVARIANT: 513(variable); G-API-SARIF: 908; G-API-SCHEMA: 897, 899(stderr dropped), 900(variable); G-BUNDLE-STABLE: 1143; G-CLI-TESTS: 913; G-CORE-BUILD: 687, 689; G-CORE-C23-SUBSET: 701; G-CORE-CURRENT-SYNTAX: 393(variable); G-CORE-DIAG-REGISTRY: 771(variable); G-CORE-ESTIMATES-SEPARATE: 383; G-CORE-FLAGS: 696; G-CORE-GOLDEN: 724; G-CORE-GRAMMAR: 730; G-CORE-LANG-ITEMS: 367(stderr dropped); G-CORE-LAYERS: 378; G-CORE-LIMIT-PAIRS: 362(stderr dropped); G-CORE-NOGLOBAL: 742; G-CORE-OOM: 764(variable); G-CORE-PROPS: 798; G-CORE-PURE: 736; G-CORE-TABLES: 373; G-CORE-UNIT: 711(grep summary of `ctest --output-on-failure`); G-DOCS-EMPTY-PARENS: 341(stderr dropped); G-DOCS-ENGLISH: 336; G-DOCS-EXAMPLES: 466, 468, 470, 472, 474; G-DOCS-REFERENCE: 479; G-DOCS-SITE: 494(stderr dropped); G-EST-ORACLE: 859(variable); G-PLAT-LINUX: 920, 921; G-PLAT-WASM: 927, 928; G-REND-BROWSER-SAFE: 1128; G-REND-OUTPUTS: 1118, 1120, 1122; G-REND-TESTS: 1102(grep summary of the TAP counts); G-REND-VENDOR: 1133; G-REPO-GATES-NEED: 203; G-REPO-GATES-NONEMPTY: 195; G-REPO-NO-PLAN-DEPS: 199; G-REPO-RED-FIRST: 581; G-REPO-SELFTESTS: 569; G-REPO-SELFTEST-COVERAGE: 574; G-REPO-SEPARATION: 417; G-REPO-SETUP: 190, 191; G-REPO-SPDX: 135(variable); G-REPO-TEST-NAMES: 409, 412(stderr dropped); G-REPO-TOOLS: 559(variable); G-REPO-TOOLS-CI: 1023; G-SAMPLE-CHECK: 1029; G-SCHED-CHECK: 873; G-STD-CHECK: 498; G-STD-LISTS: 832; G-STD-PHRASES: 868; G-STD-PREHEAT: 346(variable); G-STD-PROVENANCE: 843, 845; G-STD-SOURCES: 852, 854; G-STD-STATIC: 838; G-TYPE-SEVERITY-TABLE: 821; G-VOCAB-CHECK: 597, 598, 600, 602, 604, 606, 609 (609 reads `tail -n 3` of the unit tests). `want_ok` drops all output at its 7 sites (423, 430, 791, 792, 888, 1132, 1141).
  - Statements of F12: none. No goal of `scripts/goals.sh` compares with `""` a list of the files of a folder (`grep -rl`, `find`, `ls`). The nearest forms are `want_none "fuzz artifacts"` (816), which counts `ls build/fuzz-core/artifacts` and passes when the folder is missing (no artifact is the passing case), and `want_eq "jobs that ran without tools-*" ""` (1022), whose list is guarded by `want_ge1` on the jobs it reads.
  - Tag reads of the widened `plans` check (a draft run outside the repository over every tag of `git tag -l` but `v*`, with the position rules of today and `scripts/build-plain.sh TAG`): no read of a real tag in any goal. The hits are fixtures and words that equal the local-only tag `base`: `scripts/test-check-commit-separation.sh` (`git tag base`, `base..HEAD`), `scripts/test-check-red-first.sh` (`git tag base`, `base..HEAD`), `scripts/test-check-gates.sh` (`fb-start..HEAD`, `gr-start..HEAD`, `"$base"..HEAD`), `scripts/test-check-estimates-layer.sh` (`--ir-base base`), the `commit -q -m base` lines of `scripts/test-check-clean-tree.sh`, `scripts/test-check-push-range.sh`, `scripts/test-goals.sh` and `scripts/test-pre-commit.sh`, the word "base tool" in `.githooks/pre-push` and `scripts/test-goals.sh`, and Python names `base` before `:` or `[` in `scripts/check-estimates-layer.py` and `scripts/check-gates.py`. `scripts/build-plain.sh` is called with `HEAD` only (G-API-ESTIMATES-LAYER); `git worktree add` with a SHA only (`scripts/check-red-first.sh`); `git show REV:` with a remote SHA only (`.githooks/pre-push`).
  - Self-tests that read the real `build/core-gcc-release/ozen` (F6): `scripts/test-collect-schedules.sh`, `scripts/test-stdcheck.sh` (4 lines of `scripts/selftests.txt`), `tests/samples/test-check.sh`; in the `gate` and `wasm` jobs also `scripts/test-bridge-tests.sh`, `scripts/test-emulator-test.sh` (the folder `build/core-gcc-release`) and `scripts/test-browser-test.sh`. `scripts/test-goals.sh` fakes the file.
  - Line numbers of §3 at the range start: `core/src/parse.c:708` (`strcmp`), `core/src/plan.c:1177` (`strncmp`), `core/src/text.h:9-10`, `scripts/check-pure.sh:28` (allowed symbols) and `:50-60` (the symbol report), `scripts/goals.sh:92-98` (`need`), `scripts/lint.txt:1-3` (the header), `.githooks/pre-commit:16`, `.github/workflows/ci.yml:17-19`, `scripts/check-gates.py:14-15` (`SCHEDULE_IF`), `:16-17` (`PLAN_TAG`, `REVISION_TAG`) and `:1205-1261` (`need`), `core/CMakeLists.txt:29-41` (the embedded sources), `:53` (`libozen.so`), `:68`, `:79-84`, `:93` (the tests and `WILL_FAIL`). The cases of `scripts/test-pre-push.sh` that push to `main` are at `:86-173` (`push_case … main` and `hook_case` on `refs/heads/main`).
  - The draft was copied from the review's drafts (`ipsj89-review/plans-draft/`) into `plans/`; the copy in the drafts was left in place.
- P1-1: `parse.c` did not include `text.h`, so the rewrite adds `#include "text.h"`; `G-GF-UNCHANGED` counted 4 changed lines and counts 5 (the plan's count left out the include; changed in a `Plan goals:` commit with S1956 and P1-1). `G-GF-SAME` at `e8169215`: `compare: 1885 contexts, 54809 runs, 0 differ, 0 allowed, 0 stale`.
- P1-2: the checker on the tree of `dbbc7c19`: `core/src/estimate.c:8: strncmp`, `core/src/estimate.c:8: strcmp`, `libc-calls: 45 files, 2 findings`; on the tree of `6f91e85f^`: `core/src/estimate_check.c:42: strcmp`, `core/src/parse.c:708: strcmp`, `core/src/plan.c:1177: strncmp`, `libc-calls: 62 files, 3 findings` (both with the list of `21e92f3d`). At `faa4f169`: `libc-calls: 62 files, 0 findings`. The names the core calls are `memcpy`, `memset`, `memcmp`, `strlen`, `UINT32_C` and the two `__asan_` calls; `memmove`, `bcmp` and `__stack_chk_fail` are listed as `emitted:`, which `scripts/check-pure.sh` needs and no source calls.
- Mutation check: test-check-libc-calls.sh empty-input — S1900, exit 0 with no file read (`return 0 if not findings`): `got 'libc-calls: 0 files, 0 findings' (0)`. Restored: pass
- Mutation check: test-check-libc-calls.sh strcmp-call — S1901, treat every unknown name as defined: 21 of 24 cases failed (`strcmp-call: got 'libc-calls: 3 files, 2 findings'`, the two allowed names then unused). Restored: pass
- Mutation check: test-check-libc-calls.sh prototype-then-call — S1902, count a prototype as a definition (every declarator at file scope defines): `prototype-then-call: got 'libc-calls: 3 files, 2 findings'`, 21 cases failed. Restored: pass
- Mutation check: G-CORE-LIBC-CALLS — S1903, keep `strcmp` in `parse.c`: the checker on the tree of `6f91e85f^` (the calls before P1-1) gives `core/src/parse.c:708: strcmp` and exits 1. Restored: pass at `faa4f169`
- Mutation check: test-check-libc-calls.sh in-comment — S1904, read comments (`//` not blanked): `in-comment: got 'libc-calls: 3 files, 1 findings' (1)`. Restored: pass
- Mutation check: test-check-libc-calls.sh allowed-no-reason — S1905, ignore the reason field (a line without a tab taken as a name): `no line /want NAME<TAB>REASON/`, the line read as `memmove` with an unused finding. Restored: pass
- Mutation check: test-check-pure.sh allowed-from-list — S1906, keep the inline list: `allowed-from-list: got 'pure: 1 disallowed symbols, 1 disallowed includes'`. Restored: pass
- P1-3: at `2b57bd21`, `GITHUB_ACTIONS=true scripts/goals.sh --lint` prints `tier 2: 5 goals, run by ci/goals.txt`; here the lint ran G-CORE-NOFLOAT (the 51 files at `-O0`, 8 at a time, in about 0.5 s), G-API-HEADER and G-CORE-C23-SUBSET, and skipped G-REPO-WORKFLOWS (`need yaml`) and G-VOCAB-CHECK-FAST (`need yaml jsonschema`): this machine has no `yaml`, `jsonschema` or `openpyxl` for its Python 3.14, and its `node` fails to load `libsimdjson.so.39`. `G-GF-LINT-TIME` with the two goals skipped: median 6038 ms (6055, 6038, 6032) against 6945 ms.
- Mutation check: G-REPO-SETUP — S1907, place G-CORE-LIBC-CALLS in tier 2: `lists: 104 goals, 2 findings` (a tier-2 goal without need, and in no push-class job). Restored: pass
- Mutation check: test-check-gates.sh tier2-marker-twice — S1909, accept any comment as the marker: `tier2-marker-twice: status 0 (want 1)`, and `tier2-marker-missing`. Restored: pass
- Mutation check: test-goals.sh tier2-skip-local — S1910, fail as today (need fails in tier 2): `tier2-skip-local` got the FAIL of `need: clang missing`. Restored: pass
- Mutation check: test-goals.sh tier2-ci — S1911, run tier 2 in CI: `tier2-ci` got `== G-API-HEADER` and no `tier 2:` line. Restored: pass
- Mutation check: test-check-gates.sh tier1-needs-tool — S1912, skip the check of tier 1: `tier1-needs-tool: status 0 (want 1)`. Restored: pass
- Mutation check: test-goals.sh nofloat-double — S1913, compile only one file: `nofloat-double` got `goal G-CORE-NOFLOAT: pass (3 checks)`. Restored: pass
- Mutation check: G-REPO-SETUP — S1914, leave G-VOCAB-CHECK-FAST out of `ci/goals.txt`: `lists: 104 goals, 1 findings`. Restored: pass
- Mutation check: test-goals.sh vocab-not-staged — S1915, always run the unit tests: `vocab-not-staged` and `vocab-job` got the `unittest` line. Restored: pass
- Mutation check: G-GF-LINT-TIME — S1916, `sleep 3` in G-API-HEADER: `median 9154 ms <= 6945 ms`. Restored: pass
- Mutation check: test-pre-commit.sh skip-shown — S1968, show nothing on success: `the hook did not show the skipped goal: ''`. Restored: pass
- Mutation check: test-goals.sh c23-one-toolchain — S1975, keep `[1-9][0-9]* toolchains`: `c23-one-toolchain` got `pass (1 checks)`. Restored: pass
- Site: G-API-ESTIMATES-LAYER: the sites of P0-2 (530, 534, 539, 542, 544, 549, 552) become seven `want_last` (the goldens and their variants through `count_is`; the plain run keeps its stderr). Here with `--local`: the nine checks before `need_py yaml` pass after the rewrite with a build of HEAD in `build/core-gcc-release/ozen` (the older build there gave the two differences of the pick check); the sample checks run at the CI run of P1-6 (`yaml`).
- Pick check: G-API-ESTIMATES-LAYER "broken package": `      | warning EST008 estimatesValueRange estimates/ingredients.ozen:25:13-25:17 args=["at", "0 mm"]: estimates value range` (the broken variant's output with a second EST008 line)
- Pick check: G-API-ESTIMATES-LAYER "goldens": `      | tests/golden/estimates/expect-mixed.ozen: missing with the estimates off: warning NAM018 expectUnfulfilled expect-mixed.ozen:7:34-7:46 args=["ASM"]: expect unfulfilled` (a real run with the older build)
- Pick check: G-API-ESTIMATES-LAYER "goldens, variant $v": `      | tests/golden/estimates/expect-mixed.ozen: only with the estimates off: warning ASM010 durationUnknown expect-mixed.ozen:7:3-7:20: duration unknown`
- Pick check: G-API-ESTIMATES-LAYER "goldens, blanked inputs": `      | tests/golden/estimates/heat.ozen: the lines other than diagnostics differ`
- Pick check: G-API-ESTIMATES-LAYER "samples": `      | samples/menuD dinner: reported with the estimates off: warning ASM010 durationUnknown menu.ozen:4:3-4:9: duration unknown`
- Pick check: G-API-ESTIMATES-LAYER "samples, variant $v": `      | samples/menuD dinner: reported with the estimates off: warning ASM010 durationUnknown menu.ozen:4:3-4:9: duration unknown`
- Pick check: G-API-ESTIMATES-LAYER "samples, blanked inputs": `      | samples/menuD dinner: the lines other than diagnostics differ`
- Site: G-API-FORMATS: line 504 of P0-2 (variable) becomes one `want_last`; the count check reads `last_line`. It needs `yaml`: it runs at the CI run of P1-6.
- Pick check: G-API-FORMATS "formats": `      | tests/golden/menu/two-days.ozen: only in json: warning SCH005 scheduleOverlap [3, 4]` (a fake output in the form of `first_difference`)
- Site: G-API-IR-INVARIANT: line 513 of P0-2 (variable) becomes one `want_last`; the count check reads `last_line`. It needs `jsonschema`: it runs at the CI run of P1-6.
- Pick check: G-API-IR-INVARIANT "ir-invariant": `      | tests/golden/menu/two-days.ozen: dinner node 4 (simmer): an op without an output type` (a fake output in the form of `problems`)
- Site: G-API-SARIF: line 908 of P0-2 becomes one `want_last`. Here with `--local`: passed before and after (`sarif: 869 files, 0 invalid`).
- Pick check: G-API-SARIF "sarif": `      | invalid: …/sarif/actiondef-convert-no-args.json: $: missing version` (a copy of two outputs, one with its version key renamed)
- Site: G-API-SCHEMA: lines 897, 899 and 900 of P0-2 (900 a variable) become three `want_last`; the count check reads `last_line`. It needs `jsonschema`: it runs at the CI run of P1-6.
- Pick check: G-API-SCHEMA "json": `      | invalid: …/json/actiondef-convert-no-args.result.json: $.outcome: not object` (a copy of two outputs, one with its outcome replaced by a string)
- Pick check: G-API-SCHEMA "schema of the goldens and samples": `      | tests/golden/menu/two-days.ozen: ir/0/nodes/3: 'type' is a required property` (a fake output in the form of the validator's lines)
- Pick check: G-API-SCHEMA "record-origins": `      | tests/golden/record/sources.ozen: dinner 0 salt : null origin`, then `      | unseen origin: supplied` (a fake output in the form of `problems` and the unseen values)
- Site: G-BUNDLE-STABLE: line 1143 of P0-2 becomes one `want_last`. Here with `--local`: passed before and after.
- Pick check: G-BUNDLE-STABLE "order-by-name golden": `      | FAIL bundle/order-by-name`, after the diff lines `      | < xbundle {` and `      | > bundle {` (a copy of the golden with its expected output changed)
- Site: G-CLI-TESTS: line 913 of P0-2 becomes one `want_last`. It needs `cmake` and `node`: it runs at the CI run of P1-6.
- Pick check: G-CLI-TESTS "cli": `      | FAIL bundle-phrases-quote: ozen exited 2, want 0` (a copy of one case that fails at its start)
- Site: G-CORE-BUILD: lines 687 and 689 of P0-2 become two `want_last`. It needs `cmake`: it runs at the CI run of P1-6.
- Pick check: G-CORE-BUILD "core-build": `      | build failed: core-clang-release (see build/core-clang-release/build.log)`, then the compiler's error line (a fake output in the form of `build-core.sh`; the first pick, `^(build failed|unknown config) `, missed the colon and matched only the error line)
- Pick check: G-CORE-BUILD "README build command": `      | unknown config core-bad` (`build-core.sh --only core-bad`)
- Site: G-CORE-C23-SUBSET: line 701 of P0-2 becomes one `want_last`. Here with `--local`: passed before and after.
- Pick check: G-CORE-C23-SUBSET "c23": `      | banned: …/c23/api.c:51:static char *dup_probe(const char *s) { return strdup(s); }` (a copy of `core/src/api.c` with a call of `strdup`)
- Site: G-CORE-CURRENT-SYNTAX: line 393 of P0-2 (variable) becomes one `want_last`; the check that every file is checked reads `last_line`. Here with `--local`: passed before and after.
- Pick check: G-CORE-CURRENT-SYNTAX "annotations": `      | no result: tests/golden/core/sample.ozen`, then `      | NAM022: tests/golden/record/switch-off-marked.ozen` (`check-annotations.sh` on a missing file and on a golden that gives NAM022)
- Site: G-CORE-DIAG-REGISTRY: line 771 of P0-2 (variable) becomes one `want_last`; the count check reads `last_line`. Here with `--local`: passed before and after.
- Pick check: G-CORE-DIAG-REGISTRY "diag": `      | unlisted: SYN:invalidUtf8` (`--names` with the first name left out)
- Site: G-CORE-ESTIMATES-SEPARATE: line 383 of P0-2 becomes one `want_last`. Here with `--local`: passed before and after.
- Pick check: G-CORE-ESTIMATES-SEPARATE "model words in core/src and cli/src": `      | stale: core/src/plan.c: simmer` (an exceptions file with one line that matches nothing)
- Site: G-CORE-FLAGS: line 696 of P0-2 (one per configuration) becomes one `want_last`. Its compile databases come from the CMake builds, which this machine lacks (`compile_commands.json` missing, before and after, and the detail line names the missing file): it runs at the CI run of P1-6.
- Pick check: G-CORE-FLAGS "flags $c": `      | missing in /r/core/src/plan.c: -Wshadow -Wswitch-enum` (a compile database of two files, one without two flags)
- Site: G-CORE-FUZZ (found by the new rule of `nonempty`, not in the list of P0-2): its `want_re "fuzz-core"` checked the `fuzz-` lines taken with `grep` from the output; `want_re` now reads the whole output, so a `fuzz-T: build failed` or `configure failed` line fails it and shows in its message. It needs `cmake` and runs in the fuzz job of the schedule; `test-goals.sh` `fuzz-*` pass. With a fake `fuzz-core.sh` (a build failure and a crash): `FAIL  fuzz-core: got 'fuzz-parse: 900 execs in 600 s, 3 seeds, 0 crashes, 0 leaks, 0 timeouts;fuzz-typecheck: build failed;fuzz-schedule: 900 execs in 600 s, 3 seeds, 1 crashes, 0 leaks, 0 timeouts;', want …`
- Site: G-CORE-GOLDEN: line 724 of P0-2 (one per configuration) becomes one `want_last` through `count_is`. Here with `--local`, before and after: `core-gcc-release` passes (the build of HEAD); the three other builds here are old and fail every golden (after the rewrite: 40 `FAIL` lines and `... 1222 more` each): it runs at the CI run of P1-6.
- Pick check: G-CORE-GOLDEN "golden $c": `      | FAIL bundle/annotation-scope` (a copy of two goldens, one with its expected output changed)
- Test change: `test-goals.sh` `golden-empty` now wants `FAIL (5 of 5 checks)`: each configuration of G-CORE-GOLDEN wants at least one passed golden (`[1-9][0-9]*`, as `nonempty` asks), where the old `want_eq` passed `golden: 0 passed` against `n` = 0.
- Site: G-CORE-GRAMMAR: line 730 of P0-2 becomes one `want_last`. Here with `--local`: passed before and after.
- Pick check: G-CORE-GRAMMAR "grammar": `      | not covered: local_decl` (the goldens cut to one file: 71 rules not covered, 40 shown and `... 31 more`)
- Site: G-CORE-LANG-ITEMS: line 367 of P0-2 (stderr dropped) becomes one `want_last`, which keeps stderr. Here with `--local`: passed before and after.
- Pick check: G-CORE-LANG-ITEMS "lang-items": `      | literal: core/src/sema.c:5204: "combine"` (the allow list without its first line)
- Site: G-CORE-LAYERS: line 378 of P0-2 becomes one `want_last`; its pick matches the tab of a finding with `[[:cntrl:]]` (GNU `grep -E` reads `\t` as `t`). Here with `--local`: passed before and after.
- Pick check: G-CORE-LAYERS "layers": `      | ask<TAB>core/src/sema.c<TAB>printing<TAB>printing reads the output request out` (the exceptions without their first line); with a stale line added instead: `      | stale exception: dir<TAB>core/src/plan.c<TAB>noSuchName`
- Site: G-CORE-LIBC-CALLS (added at P1-2 in the summary form): its `want_re` becomes one `want_last`. Here with `--local`: passed before and after.
- Pick check: G-CORE-LIBC-CALLS "libc-calls": `      | core/src/plan.c:1181: strcmp` (a copy of the core with a call of `strcmp` appended)
- Site: G-CORE-LIMIT-PAIRS: line 362 of P0-2 (stderr dropped) becomes one `want_last`, which keeps stderr. Here with `--local`: passed before and after.
- Pick check: G-CORE-LIMIT-PAIRS "limit pairs": `      | not exact: …/lp/kitchen-exact: --max-input-bytes 116 gives no SYN010` (a copy of `limits-shared/kitchen-exact` with its limit raised by one)
- Site: G-CORE-NOGLOBAL: line 742 of P0-2 becomes one `want_last`. This machine has no `libozen.a` (no CMake build): it failed before with `got ''` and fails after with the detail line `      | objdump: 'build/core-gcc-release/libozen.a': No such file`; it runs at the CI run of P1-6.
- Pick check: G-CORE-NOGLOBAL "noglobal": `      | writable section: …/ng/lib.a: a.o: .bss (4 bytes)` (an archive of two objects, one with a writable global)
- Site: G-CORE-OOM: line 764 of P0-2 (variable) becomes one `want_last`; the count check reads `last_line`. This machine has no `ozen_oom_test` (no CMake build): it runs at the CI run of P1-6; `test-goals.sh` `oom-*` and `details-oom` pass.
- Pick check: G-CORE-OOM "oom": `      | tests/golden/core/sample.ozen: failing allocation 12 of 40: leaked`, then `      | cannot read tests/golden/x.ozen` (a fake output in the form of the `fprintf` lines of `core/tests/oom/oom_test.c`)
- Site: G-CORE-PROPS: line 798 of P0-2 (one per property) becomes one `want_last`. Here with `--local`: passed before and after (8 checks).
- Pick check: G-CORE-PROPS "prop $t": `      | difference: tests/golden/core/sample.ozen variant 2` (with `t=reindent`, a fake output in the form of `tests/props/reindent.py`)
- Site: G-CORE-PURE: line 736 of P0-2 becomes one `want_last`. This machine has no `libozen.a` (before and after: `pure: library missing or without symbols`): it runs at the CI run of P1-6; `test-goals.sh` `details-pure` passes.
- Pick check: G-CORE-PURE "pure": `      | disallowed include: …/pu/c.c: stdio.h`, then `      | disallowed symbol: …/pu/lib.a: fopen` (a source and an archive that use `fopen`)
- Site: G-CORE-TABLES: line 373 of P0-2 becomes one `want_last`; its pick also matches the summary, which ends the detail lines. Here with `--local`: passed before and after.
- Pick check: G-CORE-TABLES "tables": `      | concept: docs/concept.md §4.8 does not link to the removed syntax of reference/language.md` (a worktree of HEAD with the link of §4.8 changed)
- Site: G-CORE-UNIT: line 711 of P0-2 (a `grep` summary of `ctest --output-on-failure`) becomes one `want_last` per configuration through `count_is` and a new helper `ctest_run`, which prints the whole output of `ctest` and ends it with `unit: N tests, F failed, P% passed`. It needs `ctest`: it runs at the CI run of P1-6; `test-goals.sh` `details-unit` passes, and a fake `ctest` with two passing tests gives `pass (5 checks)`.
- Pick check: G-CORE-UNIT "unit $c": `      | 2/2 Test #2: unit_parse ...............***Failed    0.02 sec`, then `      | <TAB>  2 - unit_parse (Failed)` (a fake output in the form of `ctest --output-on-failure` with one failed test)
- Site: G-DOCS-EMPTY-PARENS: line 341 of P0-2 (stderr dropped) becomes one `want_last` through `count_is` (the count of `DOCS`), which keeps stderr. Here with `--local`: passed before and after.
- Pick check: G-DOCS-EMPTY-PARENS "empty parens": `      | …/README.md: recipe soup()` (a copy of README.md with an `ozen` block that declares `recipe soup()`)
- Site: G-DOCS-ENGLISH: line 336 of P0-2 becomes one `want_last`. Here with `--local`: passed before and after.
- Pick check: G-DOCS-ENGLISH "english": `      | core/README.md:45:これは日本語の行です。` (a worktree of HEAD with a Japanese line in core/README.md)
- Site: G-DOCS-EXAMPLES: lines 466, 468, 470, 472 and 474 of P0-2 become five `want_last`. It needs `node` (two examples render): it runs at the CI run of P1-6; here `reference/estimates.md` gives `readme: 2 examples, 0 mismatches`.
- Pick check: G-DOCS-EXAMPLES "reference/estimates.md": `      | example 0 differs:` (a copy of reference/estimates.md with `warnings=1` in its first expected output; the full output stays in the log of `--job`)
- Pick check: G-DOCS-EXAMPLES "README.md": `      | example 0 differs:` (the same pick and checker as "reference/estimates.md")
- Pick check: G-DOCS-EXAMPLES "cli/README.md": `      | example 0 differs:` (the same pick and checker as "reference/estimates.md")
- Pick check: G-DOCS-EXAMPLES "renderers/README.md": `      | example 0 differs:` (the same pick and checker as "reference/estimates.md")
- Pick check: G-DOCS-EXAMPLES "reference/language.md": `      | example 0 differs:` (the same pick and checker as "reference/estimates.md")
- Site: G-DOCS-REFERENCE: line 479 of P0-2 becomes one `want_last`. Here with `--local`: passed before and after (with the build of HEAD).
- Pick check: G-DOCS-REFERENCE "refgen": `      | differs: reference/std.md` (a worktree of HEAD with a line added to reference/std.md)
- Site: G-DOCS-SITE: line 494 of P0-2 (stderr dropped) becomes one `want_last`, which keeps stderr. It needs `node`: here the two render examples mismatch, before and after; it runs at the CI run of P1-6.
- Pick check: G-DOCS-SITE "site examples": `      | mismatched output: ozen render --kind recipe --lang ja teishoku.ozen` (the real run here, whose `node` does not start)
- Site: G-EST-ORACLE: line 859 of P0-2 (variable, stderr dropped) becomes one `want_last`, which keeps stderr; the count check reads `last_line`. Here with `--local`: passed before and after.
- Pick check: G-EST-ORACLE "oracle": `      | Egg simmer uncut until par: want ["simmer", "420..1080 s", "heating"], got [["simmer", "60..120 s", "heating"]]` (the oracle on the scaled variant of the package, run by a build of the broken variant: 49 differ, 40 shown and `... 9 more`)
- Site: G-PLAT-LINUX: lines 920 and 921 of P0-2 become two `want_last`. It needs `swiftc` and `java`: it runs at the CI run of P1-6.
- Pick check: G-PLAT-LINUX "swift": `      | mismatch: tests/golden/menu/two-days.ozen` (a fake output in the form of `bindings/linux/swift-test.sh`)
- Pick check: G-PLAT-LINUX "jni": `      | Main.java:12: error: cannot find symbol` (a fake output in the form of the `javac failed` path of `bindings/android/jvm-test.sh`)
- Site: G-PLAT-WASM: lines 927 and 928 of P0-2 become two `want_last`, the goldens through `count_is`. It needs `node`, `google-chrome` and the wasm build: it runs at the CI run of P1-6.
- Pick check: G-PLAT-WASM "wasm golden": `      | FAIL bundle/annotation-scope` (the output of `run-golden.sh` on the changed copy of the G-CORE-GOLDEN check)
- Pick check: G-PLAT-WASM "worker": `      | mismatch: 3 (schedule, steps)` (a fake output in the form of `bindings/wasm/worker-test.sh`)
- Site: G-REND-BROWSER-SAFE: line 1128 of P0-2 becomes one `want_last`. It needs `node` and `google-chrome`: it runs at the CI run of P1-6.
- Pick check: G-REND-BROWSER-SAFE "browser": `      | mismatch: 7 (recipe-ja, shopping-en)` (a fake output in the form of `renderers/tools/browser-test.sh`)
- Site: G-REND-OUTPUTS: lines 1118, 1120 and 1122 of P0-2 become three `want_last`. `htmlcheck.py` prints no line for a form input without a label or unit, so such a failure shows only its counts. It needs `node` and `yaml`: it runs at the CI run of P1-6.
- Pick check: G-REND-OUTPUTS "render-phrases": `      | fallback: ja/step-simmer` (a fake output in the form of `renderers/tools/render-all.mjs`)
- Pick check: G-REND-OUTPUTS "html": `      | not well-formed: b.html: mismatched tag: line 1, column 23` (three pages, one not well-formed)
- Pick check: G-REND-OUTPUTS "selfcontained": `      | external: c.html: https://x.example/a.js` (three pages, one with an external script)
- Site: G-REND-TESTS: line 1102 of P0-2 (a `grep` summary of the TAP counts) becomes one `want_last` through a new helper `tap_run`, which prints the whole TAP output and ends it with `tap: fail F, skipped S, todo T, tests N`; the count of tests is checked against the `test(` calls on `last_line`. The goal has four checks now, not six (`test-goals.sh` was changed first); it needs `node`: it runs at the CI run of P1-6; `test-goals.sh` `rend-tests-*` and `details-rend` pass.
- Pick check: G-REND-TESTS "renderer tests": `      |     not ok 2 - en`, then `      | not ok 3 - render recipe` (a fake output in the form of `node --test --test-reporter=tap` with a failing subtest)
- Site: G-REND-VENDOR: line 1132 of P0-2 becomes one `want_last`. Here with `--local`: passed before and after (2 checks).
- Pick check: G-REND-VENDOR "vendor": `      | mismatch: renderers/vendor/fluent-bundle/ast.js: sha256 c718fc…` (a worktree of HEAD with a line added to the vendored `ast.js`)
- Site: G-REPO-GATES-NONEMPTY: line 207 of P0-2 becomes one `want_last`. Here with `--local`: passed before and after.
- Pick check: G-REPO-GATES-NONEMPTY "nonempty": `      | G-REPO-SPDX: want_re "spdx": the first count is [0-9]+` (a worktree of HEAD whose `G-REPO-SPDX` pattern starts with `[0-9]+`); and `      | scripts/zero-count-exceptions.txt:2: G-REPO-SPDX nothing is not a [0-9]+ count of a goal` (a worktree of HEAD with an exception for no check). The first pick, `^G-[A-Z0-9-]+: |^check-gates: `, missed the lines of the exceptions file; the second check found it and the pick was widened before the commit.
- Site: G-REPO-GATES-NEED: line 215 of P0-2 becomes one `want_last`. Here with `--local`: passed before and after.
- Pick check: G-REPO-GATES-NEED "need": `      | G-REND-OUTPUTS: uses node without need` (a worktree of HEAD without the `need node` of `G-REND-OUTPUTS`); and `      | scripts/need-exceptions.txt:14: G-REPO-SPDX does not use node without a declaration` (a worktree of HEAD with an exception for a tool the goal does not use)
- Site: G-REPO-NO-PLAN-DEPS: line 211 of P0-2 becomes one `want_last`. Here with `--local`: passed before and after.
- Pick check: G-REPO-NO-PLAN-DEPS "plans": `      | G-REPO-SPDX: plans/` (a worktree of HEAD whose `G-REPO-SPDX` tests a file under `plans/`)
- Site: G-REPO-RED-FIRST: line 559 of P0-2 becomes one `want_last`. It needs `node`, `gh`, `cmake`, `clang`, `yaml` and `jsonschema`: it runs at the CI run of P1-6.
- Pick check: G-REPO-RED-FIRST "red-first": `      | not red: 1a2b3c4 Add a golden for cracking eggs: tests/golden/fb/crack.out` (a fake output in the form of `scripts/check-red-first.sh`); and `      | red-first: no successful ci.yml run on main before HEAD`, the one-line failure, shown with the pick that matches it
- Site: G-REPO-SELFTESTS: line 548 of P0-2 becomes one `want_last`. It needs every tool of the self-tests: it runs at the CI run of P1-6; `test-goals.sh` `details-selftests` passes now (it failed before this commit).
- Pick check: G-REPO-SELFTESTS "selftests": `      | without empty-input: scripts/test-bump-version.sh`, then `      | failed: renderers/tools/phrases-check.mjs -> renderers/tools/test-phrases-check.sh` and the `FAIL` lines of each failed test (a worktree of HEAD whose `test-bump-version.sh` fails without an empty-input case, run on this machine, where 16 self-tests fail for missing tools and for the cases of P1-4 still ahead)
- Site: G-REPO-SELFTEST-COVERAGE: line 553 of P0-2 becomes one `want_last`. Here with `--local`: passed before and after.
- Pick check: G-REPO-SELFTEST-COVERAGE "coverage": `      | without test: scripts/check-new-thing.sh` (a worktree of HEAD with a tracked checker that has no test)
- Site: G-REPO-SEPARATION: line 400 of P0-2 becomes one `want_last`. Here with `--local`: passed before and after.
- Pick check: G-REPO-SEPARATION "separation": `      | mixed: the staged files` (a worktree of HEAD with a golden output and a file of `core/src` staged together)
- Site: G-REPO-SETUP: lines 202 and 203 of P0-2 become two `want_last`; every line of `check-gates.py` but its summary is a finding, so the pick takes each `NAME: ` line and the summary with them. Here with `--local`: passed before and after (5 checks).
- Pick check: G-REPO-SETUP "lists": `      | G-REPO-SPDX: in no list`, then `      | linux: the call of scripts/goals.sh --job linux is not a bare line: bash scripts/goals.sh --job linux && true` (a worktree of HEAD without `G-REPO-SPDX` in `scripts/lint.txt` and with `&& true` after the call of job `linux`)
- Pick check: G-REPO-SETUP "workflows": `      | scripts/workflow-exceptions.txt:3: want WORKFLOW<TAB>JOB<TAB>TEXT<TAB>REASON` (a worktree of HEAD with an exception of two fields)
- Site: G-REPO-SPDX: line 160 of P0-2 (variable) becomes one `want_last`; the count check reads `last_line`. Here with `--local`: passed before and after (2 checks).
- Pick check: G-REPO-SPDX "spdx": `      | missing: scripts/check-english.sh` (a worktree of HEAD without the SPDX line of `scripts/check-english.sh`)
- Site: G-REPO-TEST-NAMES: lines 389 and 392 of P0-2 (stderr dropped) become two `want_last`, which keep stderr. Here with `--local`: passed before and after (2 checks).
- Pick check: G-REPO-TEST-NAMES "names": `      | …/tn/a.ozen: r`, then `      | …/tn/a.ozen: x` (a test with the one-letter names `r` and `x`)
- Pick check: G-REPO-TEST-NAMES "empty parens": `      | …/tn/a.ozen: recipe r()` (the same test)
- Site: G-REPO-TOOLS: line 541 of P0-2 (variable) becomes one `want_last`; the count check reads `last_line`. It needs `cmake` and `node`: it runs at the CI run of P1-6.
- Pick check: G-REPO-TOOLS "tools": `      | mismatch: gcc 16.2.1 (want 13.3.0)` and seven more `mismatch:` lines (the real run on this machine, whose tools are not the pinned ones)
- Site: G-REPO-TOOLS-CI: line 1018 of P0-2 becomes one `want_last`. It reads the artifacts of a CI run: it runs at the CI run of P1-6.
- Pick check: G-REPO-TOOLS-CI "ci-tools": `      | mismatch: linux: clang 16.0.0 (want 17.0.0)` (a `tools.txt` of job `linux` with another clang)
- Site: G-SAMPLE-CHECK: line 1023 of P0-2 becomes one `want_last`. It needs `yaml`: it runs at the CI run of P1-6.
- Pick check: G-SAMPLE-CHECK "samples": `      | FAIL samples/miso-soup: schedule.total: got 1200 s, want 900 s` (a fake output in the form of `tests/samples/check.py`, whose failures are printed as `FAIL LINE`)
- Site: G-SCHED-CHECK: line 871 of P0-2 becomes one `want_last`. Here with `--local`: passed before and after.
- Pick check: G-SCHED-CHECK "schedcheck": `      | violation: …/sch/broken.json: deps: task 3 starts before task 2 ends`, then the `people:` violation (a copy of the schedule of `actiondef-takes-call-1` whose task 3 starts at 0)
- Site: G-STD-CHECK: line 507 of P0-2 becomes one `want_last`. Here with `--local`: passed before and after.
- Pick check: G-STD-CHECK "std-check": `      | error NAM012 arity …/bad.ozen:2:3-2:23 args=["boil", "time"]: arity` and two more `error` lines (the output of `ozen check` on a recipe with three errors, in the form that `debug std-check` prints)
- Site: G-STD-LISTS: line 832 of P0-2 becomes one `want_last`. It needs `yaml`: it runs at the CI run of P1-6.
- Pick check: G-STD-LISTS "lists": `      | missing: cutStyle.julienne`, then `      | value mismatch: Heat.medium.level` (a fake output in the form of `tools/stdcheck/lists.py`)
- Site: G-STD-PHRASES: line 860 of P0-2 becomes one `want_last`. It needs `node`: it runs at the CI run of P1-6.
- Pick check: G-STD-PHRASES "phrases": `      | missing in en: action-simmer`, then `      | unknown arg in ja: step-boil: $minutes` (a fake output in the form of `renderers/tools/phrases-check.mjs`)
- Site: G-STD-PREHEAT: lines 345 to 348 of P0-2 (variable, stderr dropped; a `want_ge1` and a `want_eq` on the summary) become one `want_last` through a new helper `preheat_run`, which prints the whole output of `check-std-preheat.py` and ends it with `preheat: N oven kinds, M without preheatTime`. Two `want_eq` would pass or fail with no details on an oven kind without `preheatTime`; one `want_last` shows its `no preheatTime:` line. The goal has one check now, not two. Here with `--local`: passed before and after.
- Pick check: G-STD-PREHEAT "oven kinds": `      | no preheatTime: steamOven` (a copy of `scripts/goals.sh` whose `preheat_run` reads a fake output in the form of `scripts/check-std-preheat.py`, with three oven kinds and two times)
- Site: G-STD-PROVENANCE: lines 847 and 848 of P0-2 become two `want_last`. Here with `--local`: passed before and after (2 checks).
- Pick check: G-STD-PROVENANCE "provenance": `      | without source: traits.RoundFish.parts.head.props.yield = 15..20 %` (a copy of `build/definitions.json` with one `source` annotation of `std` renamed)
- Pick check: G-STD-PROVENANCE "provenance of estimates": `      | without source: ingredients.Egg.estimates.heating.simmer.par = 1..2 min` (the same copy, with one of `estimates` renamed)
- Site: G-STD-SOURCES: lines 855 and 857 of P0-2 become two `want_last`. A PDF in the repository has no line of its own in `sources.py`, so that failure shows only its count. It needs `yaml`: it runs at the CI run of P1-6.
- Pick check: G-STD-SOURCES "sources": `      | quote mismatch: Rice.water = '1.2 L'` (a fake output in the form of `tools/stdcheck/sources.py`)
- Pick check: G-STD-SOURCES "sources of estimates": `      | provisional without search: Egg.estimates.heating.simmer.par`, then `      | missing field: mextEggs.page` (a fake output in the same form)
- Site: G-STD-STATIC: line 839 of P0-2 becomes one `want_last`. Here with `--local`: passed before and after.
- Pick check: G-STD-STATIC "std-static": `      | naming: Simmer_Now` (a copy of `build/definitions.json` with one `std` action renamed `Simmer_Now`)
- Site: G-TYPE-SEVERITY-TABLE: line 823 of P0-2 becomes one `want_last`. Here with `--local`: passed before and after.
- Pick check: G-TYPE-SEVERITY-TABLE "severity": `      | mismatch: 量の不足: LIN:insufficient is error, want warning` (a copy of `core/tests/severity-examples.txt` whose second example wants `warning`)
- Site: G-VOCAB-CHECK-FAST: lines 590 to 600 of P0-2, in the helper `vocab_fast`, become six `want_last`; `G-VOCAB-CHECK` calls the same helper, so its six checks change with this commit. The picks of "schema" and "check" take the `error` lines only, since warnings do not fail them. It needs `yaml` and `jsonschema`: it runs at the CI run of P1-6.
- Pick check: G-VOCAB-CHECK-FAST "schema": `      | error schemaViolation spec/vocab/units.yaml /units/3 required: dimension` (a fake output in the form of `vocabcheck.py`, with a warning line that the pick leaves out)
- Pick check: G-VOCAB-CHECK-FAST "check": `      | error unknownState spec/vocab/actions.yaml /actions/12/after peeled` (a fake output in the same form)
- Pick check: G-VOCAB-CHECK-FAST "lists": `      | missing: cutStyle.julienne` (a fake output in the form of `vocabcheck.py lists`)
- Pick check: G-VOCAB-CHECK-FAST "sample": `      | expectation failed: steps: want 12, got 11` (a fake output in the form of `vocabcheck.py sample`)
- Pick check: G-VOCAB-CHECK-FAST "sources": `      | quote mismatch: actions.simmer.time = '10 min', quote '15 min'` (a fake output in the form of `tools/vocabcheck/sources.py`)
- Pick check: G-VOCAB-CHECK-FAST "prior-work": `      | unmapped: pw-cookml-7` (a fake output in the form of `tools/vocabcheck/priorwork.py`)
- Site: G-VOCAB-CHECK: lines 604 to 606 of P0-2, in the helper `vocab_unit` (variable; the summary of `unittest` taken from its last three lines), become one `want_last` through `count_is` (the count of `scripts/vocab-frozen.txt`) and a new helper `unittest_run`, which prints the whole output of `unittest` and ends it with `unittest: N tests ran, S skipped, OK` or `FAILED`; the frozen count of skips is in the pattern. The goal keeps nine checks; `test-goals.sh` `vocab-check-*` pass. It needs `yaml`, `jsonschema` and `openpyxl`: it runs at the CI run of P1-6.
- Pick check: G-VOCAB-CHECK "unittest": `      | FAIL: test_b (tools.one.test_one.One.test_b)`, then `      | AssertionError: 1 != 2` (the output of `unittest` on a test that fails, with the summary of `unittest_run`)

---
- P1-4 `nonempty` and `need`: the change of `scripts/check-gates.py` came in two commits. The first (`059fb3d5`) read `want_last` and `count_is` in the scan of `need`, put the rules on patterns to the `REGEX` of `want_last` (S1961, S1962), and added the readers of the second; the second, after the sites, adds the findings of S1922 and S1955, since with the old sites in place the lint would have refused every commit of a site. A test commit (`720a3baf`) stands between them.
- P1-4 S1922 widened: the rule reads the compared sides of `want_ge1` and `want_none` too, and follows a variable that a compared word reads (`G-STD-PREHEAT` took its summary through `sed` on a variable, `G-CORE-FUZZ` through a variable); S1922 names `want_re` and `want_eq` only. A `grep` that takes its patterns from a file (`-f`, `--file`) filters a list and is not a summary: the second commit found `G-REPO-TOOLS-CI` (`gh run view … | grep -xFf <(awk …)`, the names of the jobs that ran) and the case `summary-grep-list` was added before the rule was narrowed.
- Test change: the six `details-*` cases of `test-goals.sh` also want a line that the pick leaves out (`not_line`) to stay out of the details. The mutation of S1925 (the pick of `G-REPO-SELFTESTS` dropped) passed the old cases, since the fake outputs are shorter than 40 lines and the first lines then hold the failure too.
- P1-4 `count_is`: a helper that the plan does not name. `count_is N COMMAND…` prints the output of the command and, when the first number of its last line is not `N`, a last line `count: got G, want N`. The sites whose old `want_eq` also compared a count (the goldens, `G-CORE-UNIT`, `G-DOCS-EMPTY-PARENS`, `G-VOCAB-CHECK`) keep that comparison as one `want_last` with details, not as a second check without details; the scan of `need` reads its command (S1962, `need-sees-count-is`).
- P1-4 `G-GF-CI`: the plan's §5.2 counts the lines `goal G-…: (ok|FAIL)` of the failing run of `checks-build`; `scripts/goals.sh` ends each goal with `goal GOAL: pass (N checks)` or `FAIL (…)`, and `ok` begins the lines of single checks, so the goal reads `(pass|FAIL)`.
- Mutation check: test-goals.sh want-last-pass — S1917, print the label alone on a pass: `no line 'ok    sum: sum: 3 ok'`, and `count-is-same`. Restored: pass
- Mutation check: test-goals.sh want-last-limit — S1918, print all lines (no `head`): `42 detail lines, want 41`. Restored: pass
- Mutation check: test-goals.sh want-last-no-pick — S1919, print nothing when no line matches: `0 detail lines, want 3`, and `want-ok-details`, `count-is-other`. Restored: pass
- Mutation check: test-goals.sh want-ok-details — S1920, drop the output of `want_ok`: `no line '      | x.c:3: error: bad'`. Restored: pass
- Mutation check: test-goals.sh job-logs — S1921, write the logs to a temporary folder: `out/goals/linux holds ''`. Restored: pass
- Mutation check: test-check-gates.sh summary-tail-1 — S1922, match `tail -n 1` only: `summary-tail-1`, `summary-grep` and `summary-none` got status 0 (want 1). Restored: pass
- Mutation check: G-REPO-GATES-NONEMPTY — S1923, the old site of `G-DOCS-ENGLISH` restored: `G-DOCS-ENGLISH: want_re "english": a summary line only; use want_last`, `nonempty: 90 goals, 1 findings`. Restored: pass
- Mutation check: test-pre-commit.sh details-shown — S1924, the old `grep` of the hook: `the hook did not show the detail line of the failing goal`. Restored: pass. `test-bump-version.sh` needs `cmake` and does not run here; its `goal_case` with the output dropped, run alone on a fake `goals.sh`, did not show `  FAIL  ozen --version: …`, and showed it restored.
- Mutation check: test-goals.sh details-selftests — S1925, the pick of `G-REPO-SELFTESTS` dropped: with the stronger cases (the test change above), `details-selftests` got the summary line among the details. Restored: pass
- Mutation check: test-check-gates.sh empty-list-grep-rl — S1955, accept `""` comparisons: `empty-list-grep-rl` and `empty-list-find` got status 0 (want 1). Restored: pass
- Mutation check: test-check-gates.sh want-last-zero-count — S1961, check `want_re` only: `want-last-zero-count`, `want-last-nonliteral` and `want-last-exception-used` failed. Restored: pass
- Mutation check: test-check-gates.sh need-sees-want-last — S1962, read `want_ok` only (no state for `want_last`): `need-sees-want-last` and `need-sees-count-is` got status 0 (want 1). Restored: pass
- Mutation check: G-GF-PICKS — S1967, a site with no pick check (`want_ok "fluent license"` of `G-REND-VENDOR` as a `want_last`): `pick checks >= sites (87 of 88)` failed. Restored: pass
- P1-5 tags: the widened `plans` check found 15 reads of the local tag `base` (`cc90c6a08dc01a5b1984692dfe8600a2e63d352d`, a lightweight tag of 2026-10-30 that the remote does not have, the words listed at P0-2). The user's answer (2026-12-11): delete the tag; `git tag -d base` here. No goal read a real tag, so no read was rewritten and no exception was added. In CI the checkout fetches no tags, and the check reads the names of its patterns only.
- Mutation check: test-check-gates.sh tag-any-name — S1948, read the old patterns only (no names of `git tag -l`): `tag-any-name`, `tag-git-show` and `tag-worktree-add` got status 0 (want 1); without the position `build-plain.sh TAG`, `tag-build-plain`. Restored: pass
- Mutation check: G-REPO-NO-PLAN-DEPS — S1949, a read of the tag `proto-final` (`git show proto-final:VERSION`) in `G-REPO-SPDX`: `G-REPO-SPDX: proto-final`, `plans: 90 goals, 1 findings`. Restored: pass
- Mutation check: test-check-gates.sh range-start-malformed — S1950, accept any word as the commit: `range-start-malformed` got no line `want # range-start PLAN-FILE SHA` (its finding then is that `1234567` is not a commit). Restored: pass
- Mutation check: G-GF-RULES — S1951, the old sentence kept in `.rulesync/rules/overview.md`: `range rule in .rulesync/rules/overview.md: got '0', want '1'`. Restored: pass. The generated files came from `scripts/rulesync.sh generate` once the user had fixed `node` here (2026-12-11).
- P1-6 `G-CORE-UNIT`: the first run of the goal here (cmake 4.5.1 present since 2026-12-11) failed all four configurations with `count: got 1, want 29`: `ctest` 4 ends a run without failures with `100% tests passed out of 29`, without `, 0 tests failed`, and `ctest_run` read the form of `ctest` 3.28 only. The case `unit-ctest-4` came first; `ctest_run` now reads both forms. The old site, an exact `want_eq` on the line of 3.28, would have failed here too.
- P1-6 `G-VOCAB-CHECK`: fails here with `unittest: 122 tests ran, 0 skipped, OK` against the frozen `skipped 1`: the test of `tools/fct/test_extract.py` that reads the MEXT Excel file runs here, where `data/mext-fct-2023/source/` (ignored by git) holds the file, and is skipped in CI. The old site failed the same way (`Ran 122 tests OK` against `Ran 122 tests OK (skipped=1)`).
- P1-6 lint time: `G-GF-LINT-TIME` measured 6969 ms (7026 6913 6969) once and failed by 24 ms, then 6854 ms (6900 6854 6845) and passed. The lint of the range start takes 4848 ms here now (4856 4848 4839); the tier-2 goals cost about 1.5 s since `yaml`, `jsonschema` and `openpyxl` are present (`G-REPO-WORKFLOWS` and `G-VOCAB-CHECK-FAST` were skipped at P1-3). The margin is under 100 ms; `G-REPO-SPDX` alone takes 2.2 s (two runs of `scripts/check-spdx.sh`, the same as at the range start).
- P1-6 `G-GF-SELFTESTS` and `G-GF-TEST-FIRST`: their commands of §5.2 cover the whole plan (12 self-tests, 12 checkers), so they cannot pass at P1-6, which names them in its "Done when". Here: `G-GF-SELFTESTS` passes the eight self-tests that exist and fails the four of P2 and P3 (`test-build-configs`, `test-run-unit`, `test-check-ci-green`, `test-check-needs`: no such script); `G-GF-TEST-FIRST` finds no commit at fault and fails on the seven checkers that P2 and P3 change (`never changed`).
- P1-6 here: the lint passes (38 goals; tier 2 runs, every tool present). Of the 50 goals of the jobs `linux`, `checks`, `determinism` and `agents` with `--local` (11 min 46 s), 46 passed; `G-CORE-UNIT` failed and was fixed (above); `G-VOCAB-CHECK` fails for the MEXT file (above); `G-PLAT-LINUX` needs `swiftc`, `java` and `javac`, which are not here; `G-REPO-TOOLS` fails since the tools here are not the pinned ones (gcc 16.2.1, clang 23.1.5, cmake 4.5.1, node 24.22.3, python3 3.14.10, pyyaml 6.0.4, jsonschema 4.26.0). `G-GF-UNCHANGED`, `G-GF-SAME`, `G-GF-DETAILS` and `G-GF-PICKS` pass.
- P1-6 amendment: K32–K36 with D316–D320 and S1976–S1982, the addition of Q55 to D300 and the record of Q56 (§1), from revision 6 of the structure review (`~/Documents/ipsj89-review/ozen-structure-redesign.md`, R6.4.1 and R6.8; decided on 2026-12-10, the user: "すべて推奨で"). The session of that review sent the text; this session wrote it here. New plan goal `G-GF-FAST`; `G-GF-DECISIONS` counts 21; `G-GF-RULES` reads `template.md` too. The fact of K36 is seen here: on 2026-12-10 `node` did not start while `command -v node` found it; the user fixed it on 2026-12-11.
- P1-6 gate: pushed `b84fdddaf70ec20a67520676d0f64f2f0f897ecd`, ci.yml push 48777533801 success, agents 48777533699 success (2026-12-11; the user said yes to the push). Every job that a push runs succeeded (`linux`, `checks`, `wasm`, `determinism`, `gate`, `tools`); `gate` ran `scripts/test-bump-version.sh` with `goal-output-shown`. `--push-local` comes at P2-2, so this gate ran the goals with `--local` instead (above).
- P1-6 `G-GF-CI`: the command of §5.2 went back from the pushed commit to the newest one that changes a file outside `plans/` before it read the runs; GitHub decides `paths-ignore` on the whole push, so the run of a push of many commits is on its head even when the head changes `plans/` only, and the goal found no run for `ced23e32`. The goal now reads the run of the recorded commit first and goes back only while there is none and the commit changes `plans/` only (a `Plan goals:` commit).
- P2-1 tools: the fields `!TOOL` of `scripts/selftests.txt` come from runs here with each candidate tool left out of `PATH` (the candidates from the tool scan of `need`, whose words also count the tools that a self-test fakes): `test-goals.sh` needs `gcc`, `clang` and `nm` (not `cmake` or `ctest`); `test-check-tools.sh` `gcc`; `test-check-pure.sh` `gcc`, `ar`, `nm`; `test-check-noglobal.sh` `gcc`, `ar`, `objdump`; `test-phrases-check.sh` `node`; `test-compare-outputs.sh` `gcc` (two lines); `test-stdcheck.sh` (four lines), `test-collect-schedules.sh` and `tests/samples/test-check.sh` the file of `ozen-release`. `G-REPO-SELFTESTS` keeps `need gcc clang nm objdump ar node` and the modules (S1928 drops `cmake` and `ctest` only); `scripts/need-exceptions.txt` has two lines for `cmake` and `ctest`, which `test-goals.sh` names to fake them or to leave them out of `PATH`.
- P2-1 light call: `has` and the field `!TOOL` try `--version`, `-version` and `-v` in turn, not a table per tool as D320 says: the names of a table are tool uses for `need` (`java`, `unzip`, `xcodebuild` in `scripts/check-selftests.sh`), and a broken tool fails all three.
- P2-1 here: `G-REPO-SELFTESTS` passes with `--local`: `selftests: 72 scripts, 0 without test, 0 without empty-input, 0 failed, 0 skipped`, 72 run, 115 s for the three goals of the task (`G-REPO-SELFTEST-COVERAGE` and `G-REPO-GATES-NEED` pass too). With a `node` that exits 127 first on `PATH` (the fault of 2026-12-10): `skip: renderers/tools/phrases-check.mjs (need node)`, `0 failed, 1 skipped`, exit 0, 136 s.
- Mutation check: test-check-selftests.sh tool-missing-skip — S1926, run every line (no tool test): seven cases with tools failed (`tool-missing-skip` got `1 failed, 0 skipped`). Restored: pass
- Mutation check: test-check-selftests.sh skip-fails-ci — S1927, skip in CI too: `skip-fails-ci` and `tool-broken-ci` got status 0. Restored: pass
- Mutation check: test-goals.sh selftests-no-cmake — S1928, `cmake ctest` back in `need`: `FAIL  need: cmake missing`. Restored: pass
- Mutation check: test-goals.sh has-missing-no-fail — S1963, `has` through `need`: `FAIL  need: nosuchtool-x missing`; in `need` of `check-gates.py`, `has` not read: `need-has-optional` got status 1; the field `!TOOL` not read: `need-selftest-tool-field` got status 1. Restored: pass
- Mutation check: test-goals.sh selftest-coverage-skipped — S1964, keep `0 failed$`: `selftest-coverage-skipped` got `FAIL (1 of 1 checks)`. Restored: pass
- Mutation check: test-check-selftests.sh tool-broken — S1982, `command -v` only: `tool-broken` and `tool-broken-ci` got `1 failed, 0 skipped`; in `has` of `scripts/goals.sh`: `has-broken-tool` got `FAIL (no checks)`. Restored: pass
- P2-1 fast self-tests: the times of the 66 self-tests that run here without a job (`scripts/selftests.txt`, 2026-12-11): 58 end within 4 s and are marked `fast` (the slowest, `test-check-estimates-layer.sh`, 3.9 s); the others take 6.6 s (`test-digest.sh`), 7.7 s (`test-goals.sh`), 11.3 s (`test-check-gates.sh`), 12.0 s (the unit tests of `tools/vocabcheck`) and 21.5 s (`test-compare-outputs.sh`, two lines). D319 counted `test-goals.sh` as about 3 s; it has 179 cases now and takes 7.7 s, over the limit of 5 s, so a commit of `scripts/goals.sh` runs no fast self-test (a mismatch with the reason of D319, not loosened). `G-GF-FAST` passes (59 checks). The hook with a clean index takes 8.2 s here, 8.4 s with `scripts/check-spdx.sh` staged; with that checker and a failing self-test staged, it refuses the commit with `failed: scripts/check-spdx.sh -> scripts/test-check-spdx.sh` and the `FAIL` line of the test.
- P2-1 the field `fast` comes after `@JOB` (`CHECKER [!TOOL] [@JOB] [fast] COMMAND…`); `scripts/check-selftests.sh --fast CHECKER…` runs the `fast` lines of the checkers named, without the checks of coverage; it runs each self-test without `GIT_DIR`, `GIT_WORK_TREE` and `GIT_INDEX_FILE`, which the hook sets for its copy of the index. The hook passes it the paths of `git diff --cached --name-only HEAD`, and does nothing when the tree has no `scripts/check-selftests.sh`.
- Mutation check: test-pre-commit.sh fast-selftest-fails — S1980, run no self-test: `fast-selftest-fails` and `fast-selftest-goals` passed (want refused); run every staged line, `fast` or not: `fast-selftest-slow-line` was refused. Restored: pass
- Mutation check: G-GF-FAST — S1981, `test-compare-outputs.sh` marked `fast`: `fast: scripts/test-compare-outputs.sh (22806 ms) <= 5000 ms` failed. Restored: pass
- P2-2 goals: `G-CORE-UNIT-LIST` (new, tier 1 of `scripts/lint.txt`) reads `core/CMakeLists.txt` with a small reader of its forms (the top-level `add_test`, the `foreach` over `tests.def` with its `if`, `else` and `set_tests_properties … WILL_FAIL`) and compares it with `scripts/run-unit.sh --list`; it passes here, `unit-list: 29 tests, 0 differ`. `G-CORE-UNIT` keeps CTest when `has ctest`, and else runs `scripts/run-unit.sh` per configuration through `count_is` with the count of `--list`. `G-CLI-TESTS` needs no tool now and accepts `, N skipped`; `scripts/cli-case-tools.txt` lists `init-rebuild` (`cmake`) and `record-modes`, `render-dep-phrases`, `render-entry`, `render-stage`, `render` (`node`), the cases that failed here with `cmake` and `node` left out of `PATH` (`es-flag-commands` fakes `node`).
- Pick check: G-CORE-UNIT-LIST "unit list": `      | only in core/CMakeLists.txt: extra_one`, then `      | differs: span_nesting: core/CMakeLists.txt 'ozen_unit span_nesting', scripts/run-unit.sh 'ozen_unit span_nesting tests/golden/**/*.ozen'` (a copy with one test added and the arguments of `span_nesting` dropped). The first pick, `^(only in|differs): `, missed the line `only in core/CMakeLists.txt:`; this check found it and the pick became `^(only in [^:]+|differs): ` before the commit.
- Pick check: G-CORE-UNIT "unit $c" (the runner without CTest): `      | FAIL arena_poison_detects`, then `      | exit 0, but the test is marked WILL_FAIL in this configuration` (a fake output in the form of `scripts/run-unit.sh`; the pick `.` takes every line, since the runner prints the failed tests only)
- Pick check: G-CLI-TESTS "cli" (the pick widened to `^skip: ` and `no case `): `      | skip: init-rebuild (need cmake)`, `      | FAIL render: FAIL: html status: got 141, want 0`, `      | scripts/cli-case-tools.txt:7: no case render-old` (a fake output in the form of `scripts/run-cli-tests.sh`)
- P2-2 amendment: QS9 of the review of simpler gates and plans (`~/Documents/ipsj89-review/ozen-gate-simplify.md`; 2026-12-11, the user: "すべて推奨で") replaces K33: D321, a new S1978 and its row, P4-1; D317 stays as the record of what was decided first. `G-GF-DECISIONS` counts 22. The session of that review sent the text; this session wrote it here.
- P2-2 builds: `scripts/build-configs.sh` builds the four configurations of `HEAD` here in 2–6 s each (gcc `-std=c2x`, clang `-std=c23`, as `G-CORE-FLAGS` wants); on its output `check-flags.py` gives `flags: 62 files, 0 missing` for each, the exports of `libozen.a` and `libozen.so` are the three `recipe_*`, `run-golden.sh` passes 1262 goldens for `core-gcc-debug-san` and `core-clang-release`, and `scripts/run-unit.sh` gives `unit: 29 tests, 0 failed` for each (CTest counts 29).
- P2-2 `--push-local` here (2026-12-11): `push-local: 51 goals, 51 passed, 0 failed, 5 not run`, with `not run: G-PLAT-LINUX (need swiftc java javac)`, `G-REPO-TOOLS (need the pinned toolchain of CI)`, `G-PLAT-WASM (need google-chrome)`, `G-REND-BROWSER-SAFE (need google-chrome)`, `G-REPO-TOOLS-CI (need the artifacts of a CI run)`; 663 s. The first run failed the self-tests of `gate` and `wasm`: their lines had no `!TOOL` (now `!swiftc,javac,java`, `!javac,java`, `!emcc,google-chrome`, `!node,google-chrome`, `!emcc,node,unzip`), `test-bump-version.sh` read the CI results without `OZEN_GOALS_LOCAL=1` (the self-tests of the push class now get it), and the case `failing-probe` of `test-check-c23-subset.sh` wanted `_BitInt(128)` to fail, which gcc 16 and clang 23 accept (now a probe that no compiler accepts). `G-REPO-TOOLS` compares the tools with the pins of CI, which this machine does not have (Q42), so under `--skip-missing` it says `need the pinned toolchain of CI`; `need_artifacts` says `need the artifacts of a CI run` the same way.
- P2-2 time: S1934 wants at most 300 s; the run took 663 s, and the slowest goals were `G-CORE-DETERMINISM` 162 s, `G-CORE-OOM` 131 s, `G-API-SCHEMA` 120 s, `G-REPO-SELFTESTS` 109 s, `G-CORE-GOLDEN` 89 s (each while seven others ran). The 50 goals took 705 s one after another at P1-6, so the work is bound by the CPU, not by the order. D307 counted 43 goals in about 200 s on a machine without `cmake`, `node`, `yaml` and the other tools that are present here since 2026-12-11; 51 goals run now. A mismatch with S1934, left for the user at P2-4.
- Serial check: same results (`--push-local -j 1`, 871 s: the lines `pass`, `FAIL` and `not run:` of both runs compared with `diff`, no difference).
- Mutation check: test-build-configs.sh four-configs-outputs — S1929, skip the shared library: `four-configs-outputs` and `four-configs-shared-exports` failed; the options of release for every configuration: `four-configs-san-flags` failed (no ` -g `). Restored: pass
- Mutation check: test-run-unit.sh empty-input — S1930, exit 0 with no test: `empty-input` failed. Restored: pass
- Mutation check: test-goals.sh unit-list-args — S1931, compare the names only: `unit-list-args` passed the goal (want FAIL). Restored: pass
- Mutation check: test-goals.sh push-local-worktree — S1932, run in the working tree (a link to the repository in place of the worktree): `push-local-worktree` failed (the uncommitted `marker` was seen). Restored: pass
- Mutation check: test-goals.sh push-local-not-run — S1933, drop the `not run` lines: `push-local-not-run` failed; leave out the self-tests of `gate`: five `push-local-*` cases failed. Restored: pass
- Mutation check: test-goals.sh unit-without-ctest — S1935, keep `need ctest`: `unit-without-ctest` and `unit-without-ctest-fails` got `FAIL  need: ctest missing`. Restored: pass
- Mutation check: test-run-unit.sh will-fail-san — S1966, ignore `WILL_FAIL`: `will-fail-san` and `will-fail-passes` failed; no arguments for `span_nesting`: `span-nesting-args` failed. Restored: pass
- Mutation check: test-run-cli-tests.sh case-tool-missing — S1973, run every case: `case-tool-missing`, `case-tool-ci-fails` and `case-tool-unknown-case` failed. Restored: pass
- P2-3 real answer (2026-12-11): `scripts/check-ci-green.sh --main --range HEAD~1..HEAD` printed `main is green: run 48777533801 of b84fdddaf70ec20a67520676d0f64f2f0f897ecd` and `main is green: run 48089353573 of eb1c726c9a3d1f86b9d5d256d24c63e6e888d746 (workflow_dispatch)`, exit 0, in 1447 ms. It reads `gh run list` once (50 runs of `ci.yml` on `main`) and `gh run view` for a run that did not succeed; the names of the failed jobs come from the JSON, not from `-q`. The hook runs it for `refs/heads/main` only, with the range of the hook, and with the version of the remote commit when it has one (as for `check-push-range.sh`).
- Mutation check: test-check-ci-green.sh cancelled-no-failure-skipped — S1936, take the newest completed run: `cancelled-no-failure-skipped` failed. Restored: pass
- Mutation check: test-check-ci-green.sh red-old-trailer — S1937, accept any trailer: seven cases of red passed (status 0). Restored: pass
- Mutation check: test-check-ci-green.sh gh-error — S1938, pass when `gh` fails: `gh-error`, `gh-missing` and `empty-input` got status 0. Restored: pass
- Mutation check: test-pre-push.sh other-branch-not-checked — S1939, check every ref: `other-branch-not-checked` and `tag-not-checked` were refused. Restored: pass
- Mutation check: test-check-ci-green.sh time — S1940, `sleep 11` in the loop: `the check took 11018 ms, want at most 10000`. Restored: pass
- Mutation check: test-pre-push.sh no-real-gh — S1972, the fake `gh` not on `PATH`: `noreply-push` was refused (the real `gh` found no run for the fixture). Restored: pass
- Mutation check: test-check-ci-green.sh main-schedule-red — S1976, read push runs only: `main-schedule-red`, `main-schedule-red-fixed`, `main-dispatch-red` and `main-fail-job-red` failed. Restored: pass
- Mutation check: test-check-ci-green.sh main-fail-job-red — S1977, read the hand runs with `fail_job` too: `main-fail-job-red` got status 1. Restored: pass
- P2-4 time: the user's answer (2026-12-11) to the mismatch of P2-2: raise the bound of S1934 to 900 s and keep every push-class goal in `--push-local` (not: leave the heaviest goals to CI). `G-GF-LOCAL` and §5.2 changed in a `Plan goals:` commit. The run of `G-GF-LOCAL` at this gate: `push-local: 51 goals, 51 passed, 0 failed, 5 not run`, 660 s.
- P2-4 goals: `G-GF-SAME` passes (`compare: 1885 contexts, 54809 runs, 0 differ, 0 allowed, 0 stale`); `G-GF-SELFTESTS` passes 11 of 12 self-tests and `G-GF-TEST-FIRST` finds no commit at fault; both fail only on `test-check-needs.sh` and `check-needs.py`, which P3-2 adds (the mismatch recorded at P1-6).
- P3-1: `G-CORE-PURE` reads the four libraries, the two of the sanitizer configurations with `scripts/check-pure.sh --san`; it passes here on the CMake builds and on the outputs of `scripts/build-configs.sh` in a worktree of HEAD. Without `--san`, the sanitizer libraries give 46 findings each, all with the prefixes `__ubsan_` and `__asan_`. The goal has two checks now; `test-goals.sh` `details-pure` and `pure-without-libraries` were changed in the commit of the cases to want two.
- Pick check: G-CORE-PURE "pure" (the pick widened to `^pure: library `): `      | pure: library missing or without symbols: build/core-gcc-release/libozen.a` (a worktree with that library removed)
- Pick check: G-CORE-PURE "pure with sanitizers": `      | disallowed symbol: build/core-clang-debug-san/libozen.a: fopen` (`test-goals.sh` `pure-four-configs`, a debug library with `fopen`)
- Mutation check: test-check-pure.sh asan-in-release — S1908, accept the sanitizer prefixes without `--san`: `asan-in-release` got `pure: 0 disallowed symbols`; read the release libraries only (the check of the sanitizer libraries dropped from `G-CORE-PURE`): `pure-four-configs`, `pure-config-missing` and three more cases of `test-goals.sh` failed. Restored: pass
- P3-2: `ci.yml` has the input `fail_job` (`none`, `linux`, `checks-build`) and a `run-name` that names it on a hand run (`ci fail_job=X`); the step of `fail_job=linux` follows the checkout of `linux`, the step of `fail_job=checks-build` comes before the build of `checks`, both under `github.event_name == 'workflow_dispatch'`. The goals steps of the eight jobs of `ci/goals.txt` and every later step run under `!cancelled()` or `always()`; `linux` uploads its digest under `${{ !cancelled() && hashFiles('out/digest/digest.txt') != '' }}`; `platforms` runs under `${{ !cancelled() && (SCHEDULE_IF) }}` and its first step after the checkout runs `scripts/check-needs.py` with `NEEDS: ${{ toJSON(needs) }}`. `G-REPO-SETUP` and `G-REPO-WORKFLOWS` pass here. The fixture of `test-check-gates.sh` got `if: ${{ !cancelled() }}` on its goals step, and `goals-if-false` and `goals-if-not-cancelled` change that line instead of adding one; the first `later-step-no-condition` wanted step 4 where the fixture has the upload as step 3 (corrected in a commit of the test).
- Mutation check: test-check-needs.sh skipped — S1941, take `skipped` as success: `skipped` got status 0. Restored: pass
- Mutation check: test-check-gates.sh platforms-needs-step — S1942, no rule for `platforms`: `platforms-needs-step` and `platforms-no-not-cancelled` got status 0; in `ci.yml`, the goals step of `platforms` without `!cancelled()`: `platforms: step 8 (Run the goals of this job (ci/goals.txt)) after the check of needs has no if: …` and `platforms: the goals step has no if: …`. Restored: pass
- Mutation check: test-check-gates.sh later-step-no-condition — S1943, check the goals step only: `later-step-no-condition` got status 0. Restored: pass
- Mutation check: test-goals.sh workflows-digest-upload — S1944, no check of the digest upload: `workflows-digest-upload` passed the goal. Restored: pass
- Mutation check: test-check-gates.sh platforms-if-other — S1965, accept any condition for `platforms`: `platforms-if-other` got status 0. Restored: pass
- Mutation check: test-goals.sh workflows-fail-job-push — S1974, no check of the event of a step of `fail_job`: `workflows-fail-job-push` and `workflows-fail-job-checks-push` passed the goal. Restored: pass
- P2-4 first push: `436e6f6f72f49b2adad59ee774810bdef1d0730c`, ci.yml push 48796756271 failure, agents 48796756283 success (2026-12-11; the user said yes to the push). The pre-push hook ran the check of red `main` for the first time: `main is green: run 48777533801 …` and `… (workflow_dispatch)`. `wasm` failed: its self-tests skipped `worker-test.sh` and `make-release.sh` with `need emcc`, since the job has `emcc` under `EMSDK` and not on `PATH`, and a skip fails in CI (S1927). Cause: the fields `!emcc` of P2-2 named the compiler where the self-tests need the wasm build. Fix: a pseudo tool `ozen-wasm` (the file `build/core-wasm/ozen_bridge.js`, as `ozen-release`), in a commit with `CI-Fix: 48796756271`; the other jobs of the run succeeded.
- P3-3: the concurrency group of `ci.yml` is `ci-${{ github.ref }}-${{ github.event_name }}-${{ github.event_name == 'push' && 'push' || github.run_id }}` with `cancel-in-progress: true`; `G-REPO-WORKFLOWS` checks both.
- Mutation check: test-goals.sh workflows-concurrency — S1945, keep today's group (the check of the group dropped): `workflows-concurrency` passed the goal. Restored: pass
- P3-4: `publish` has `GH_TOKEN: ${{ github.token }}` for the job (the two step tokens of `secrets.GITHUB_TOKEN` dropped) and runs `bash scripts/check-ci-green.sh --sha "$GITHUB_SHA" --ref "$GITHUB_REF" --wait 3600` right after `check-release-tag.sh`; `check-ci-green.sh --sha` polls every 30 s. `scripts/check-ci-green.sh --sha b84fdddaf70ec20a67520676d0f64f2f0f897ecd --ref refs/heads/main --wait 0` (the newest green push run of `main`) printed `ci.yml run 48777533801 of b84fdddaf70ec20a67520676d0f64f2f0f897ecd on main succeeded`, exit 0. The case `release-no-gh-token` of `test-check-gates.sh` (a plan before this one: `release.yml` not under the token rule) was removed in a commit of its own, since S1970 puts `release.yml` under the rule and `release-gh-no-token` wants the finding. `G-REPO-SETUP` and `G-REPO-WORKFLOWS` pass.
- Mutation check: test-goals.sh workflows-publish-order-after-release — S1946, want the wait after the tag check only: `workflows-publish-order-after-release` and `workflows-publish-order-after-download` passed the goal. Restored: pass
- Mutation check: test-check-ci-green.sh sha-cancelled — S1947, accept a cancelled run: `sha-cancelled` got status 0. Restored: pass
- Mutation check: test-check-gates.sh release-gh-no-token — S1970, look at `ci.yml` only: `release-gh-no-token` got status 0. Restored: pass
- Mutation check: test-check-ci-green.sh sha-tag-ref — S1971, read `main` runs only: `sha-tag-ref`, `sha-tag-ref-success` and `sha-other-ref` failed. Restored: pass
- P2-4 gate: pushed `02060cf16f0af1bd64564773268e050b4de176f5`, ci.yml push 48799354436 success, agents 48799354367 success (2026-12-11; the fix of the red run 48796756271 with `CI-Fix: 48796756271`, pushed at once with the commits of P3-1 and P3-2 after the user's yes, Q55). The pre-push hook printed `main is red: run 48796756271 … failed: wasm; a commit of the push has CI-Fix: 48796756271` and let the push through. `main` was red for about an hour.
- P4-1 K33 (D321): the pre-commit hook counts `git rev-list --count @{upstream}..HEAD` before the lint; above 30 it stops the commit, `OZEN_UNPUSHED_OK=1` lets it through with a line, and without an upstream it says that the count is not checked.
- P4-1 rules: `.rulesync/rules/overview.md` and the generated files hold the sentence of D312; `CONTRIBUTING.md` names the helpers, lists and scripts of S1954. The skill (`SKILL.md`, `template.md`) holds the rule of phase gates in general words; its two sentences `push はしない` became "計画を書く段階では push しない（push は計画を実行するときのフェーズゲートで行う）" in `SKILL.md`, a statement about writing the plan, and a line of the gate rule in `template.md`. `G-GF-RULES` and `G-GF-DOCS` pass; `scripts/goals.sh --lint` exits 0.
- Skill commit: yes (2026-12-11, the user; `b90b4ef` of the dotfiles repository, the two files only; its other changes left as they were)
- Mutation check: G-GF-RULES — S1952, the sentence of D312 not in `CLAUDE.md`: `gate rule in CLAUDE.md: got '0', want '1'`. Restored: pass
- Mutation check: G-GF-RULES — S1953, the skill as it was: `skill: phase gates push and read CI` and `no 'push はしない'` failed. Restored: pass
- Mutation check: G-GF-DOCS — S1954, `has TOOL` dropped from `CONTRIBUTING.md`: `CONTRIBUTING.md names has TOOL` failed. Restored: pass
- Mutation check: test-pre-commit.sh unpushed-30 — S1978, count from the root (`git rev-list --count HEAD`): `unpushed-30`, `unpushed-31` and `unpushed-ok` failed. Restored: pass
- Mutation check: G-GF-RULES — S1979, the template as it was: `template: phase gates push and read CI` and `no 'push はしない'` failed. Restored: pass
- Coverage audit: 15 findings, 13 taken (2026-12-12; an independent subagent read §1, §4, §8, the lists and the self-tests). Taken, each with its cases first: (1) `G-GF-CI` counted the result lines of every job of the failing runs; it reads the lines of `checks` and of `platforms` only, each pattern at least once; (2) S1980 said that a staged `scripts/goals.sh` runs its self-test, which is not `fast`; the text and the row now say what the hook does; (3) the four hand runs of P3-5 must be recorded once the gate is, and the second must start while the first runs; (4) `--skip-missing` is refused under `GITHUB_ACTIONS=true`; (5) `G-GF-PICKS` counts the pairs of goal and label, not the lines; (6) the fake `gh` records its arguments (`--workflow ci.yml --branch main`, `--event push`); (7) the hand runs of the cases are titled `ci fail_job=none` as the real ones; (8) a failed `gh run view` is unknown, and the wait of `--sha` polls again in a case (`OZEN_CI_POLL`); (9) a push that weakens `check-ci-green.sh` onto red `main` is refused, and the hook says when it has no such script; (10) `G-GF-LINT-TIME` wants no skipped tier-2 goal; (12) the pre-commit hook shows a skipped fast self-test (the lines of `!ozen-release` skip at commit time, where the copy of the index has no build); (13) `G-REPO-SELFTESTS` counts the runs here without the lines of `@JOB`. (11) in part: the skips of the lint and of the self-tests of `gate` and `wasm` are now `not run:` lines; the count `N` keeps the two self-test entries and the lint, so S1934's 43 is 40 goals of `ci/goals.txt` and 3 entries (51 here: 48 and 3).
- Coverage audit, not taken: (14) `need` keeps `command -v`: D320 and S1982 name `has` and `!TOOL` only, and a goal that needs a tool that does not run fails, which shows the fault; the three copies of the light call (`has`, `runs` of `check-selftests.sh` and of `run-cli-tests.sh`) try the same three flags. (15) whether `--wait 3600` covers a run of a tag is judged by the times of the hand runs of P3-5, recorded there; a release stays the user's decision (§8).
- P4-3 lint time: before the final gate the lint took 7316 ms (7316 7292 7365), over 6945 ms; `G-REPO-SPDX` took 2.4 s of it, `scripts/check-spdx.sh` starting `head` and `grep` and a subshell for each of 1232 files. It now reads the first five lines with `mapfile` and matches them in bash: the outputs of the full run and of `--list` are the same before and after (`diff`), `test-check-spdx.sh` passes, the run takes 0.12 s, and `G-GF-LINT-TIME` measures 5197 ms (5197 5191 5258).
- P3-5 gate: pushed `68f967dd96e37412058e945b0bd50e6120762edb`, ci.yml push 48805922888 success, agents 48805922825 success (2026-12-11; the user said yes to the push and to the four hand runs). `G-GF-LOCAL`, `G-GF-SELFTESTS`, `G-GF-TEST-FIRST` and `G-GF-SAME` passed before the push.
- P3-5 hand run: `48805945389` success, every job of both classes succeeded (14:46:11Z–15:37:42Z).
- P3-5 second hand run: `48805974678` success, started at 14:46:21Z while the first ran; neither was cancelled (D309).
- P3-5 failing run linux: `48806003723` failure: `linux` failed on purpose, `platforms` ran, failed and printed `needs: linux: failure`, `goal G-PLAT-ANDROID: pass (3 checks)` and `goal G-PLAT-IOS: pass (4 checks)`; `tools` failed too, since `linux` left no record of its tools.
- P3-5 failing run checks-build: `48806032227` failure: the build step of `checks` failed on purpose, and the goals step printed a result line for each of the 36 goals of `checks`.
- P3-5 times (finding 15 of the audit): the four hand runs took 51 to 62 minutes each while they ran together with a push run (the two of `fail_job=none` 51.5 and 51.3 min). The wait of `publish` is 60 minutes, so a tag run under such load may come near it; the wait fails safe (no release), and whether to raise it is left with the first release (§8).
- P4-3 first push: `69628b277f01d4dc1677de1ea72218e7d8da8e85`, ci.yml push 48818310537 failure, agents 48818310495 success (2026-12-12; the user said yes to the push). `checks` failed `G-REPO-SELFTESTS`: under `GITHUB_ACTIONS=true` of CI, five cases of `test-goals.sh` (the local push class, whose `--skip-missing` is refused in CI since the audit, finding 4) and `fast-selftest-skip-shown` of `test-pre-commit.sh` (a skip fails in CI, S1927) failed; the runs here had no `GITHUB_ACTIONS`. Fix: these cases of local work run with `env -u GITHUB_ACTIONS`, in a commit with `CI-Fix: 48818310537`; both self-tests and every self-test of `check-selftests.sh` now pass here with `GITHUB_ACTIONS=true` too.
- P4-3 gate: pushed `8aa9dc969ca51e88a82ad10e702e2fc2c3f6a51c`, ci.yml push 48821184066 success, agents 48821184313 success (2026-12-12; the fix of the red run 48818310537 with `CI-Fix: 48818310537`, pushed at once after the user's yes, Q55). Before the first push of this gate, here: the lint, the standing goals of §5.1 that run here, `G-GF-LOCAL` (`push-local: 51 goals, 51 passed, 0 failed, 11 not run`) and every `G-GF-*` but `G-GF-ALL` and `G-GF-CI` passed.
- Retired goals: 2026-12-12, 2389b38a (the 15 goals `G-GF-ALL`, `G-GF-CI`, `G-GF-COVERAGE`, `G-GF-DECISIONS`, `G-GF-DETAILS`, `G-GF-DOCS`, `G-GF-FAST`, `G-GF-LINT-TIME`, `G-GF-LOCAL`, `G-GF-PICKS`, `G-GF-RULES`, `G-GF-SAME`, `G-GF-SELFTESTS`, `G-GF-TEST-FIRST`, `G-GF-UNCHANGED`, and `LINT_BASE_MS`; to run them again, use a4415cd0, the commit before the removal). `scripts/plan-goals.txt` holds its header only, and the list of plans says that every plan has ended.
- Result (2026-12-12): K20–K36 stand, with K33 as the limit on the commits not pushed (D321). The rules stay in the checkers, hooks and workflows and in the standing goals; the new standing goals are `G-CORE-LIBC-CALLS` and `G-CORE-UNIT-LIST` (tier 1 of the lint) and `G-VOCAB-CHECK-FAST` (tier 2), as D314 says. The four gates pushed `b84fddda`, `02060cf1`, `68f967dd` and `8aa9dc96`; the gates P2-4 and P4-3 each turned `main` red once (the fields `!emcc` of the wasm self-tests; cases of local work under `GITHUB_ACTIONS=true`), and each fix went out at once with `CI-Fix:`, through the new pre-push check. Outputs are the same as at the range start (`G-GF-SAME`). Left with the user (§8): the first real release, which will be the first `ci.yml` run of a tag and waits at most 60 min for it; the time of `--push-local` (660 s here) in daily work.
- P0-2 move completed (2026-12-12, the user's yes): the draft `ipsj89-review/plans-draft/ozen-gate-feedback.md`, which P0-2 had copied and left in place, was removed; it was the version of 4447d7aa without the records of P0-2.

## 10. Risks

- **R1** The call parser of K20 reads a subset of C; a form it does not know (a call through a macro that expands to a name) gives a false finding or none. Detection: the trial found 0 false findings at `4c0456b2` and the historic cases; K21's symbol check of all four configurations stays in CI.
- **R2** Rewriting the summary-only sites changes goals that need tools missing here (`G-CORE-OOM`, `G-CORE-FUZZ`, the platform goals). Detection: the CI run of P1-6; each rewritten goal is named in §9 with where it passed, and its pick is checked with a fake output.
- **R3** K29 stops a push when another session made `main` red; the fix must then come from whoever owns the cause, or carry `CI-Fix:`. Mitigation: the message names the run and the trailer; `OZEN_CI_UNKNOWN_OK=1` only for an unknown state.
- **R4** `scripts/build-configs.sh` and `scripts/run-unit.sh` copy what `core/CMakeLists.txt` says, and the options of the build types are written in the script; a new option, test or property in CMake drifts from them. Detection: `G-CORE-UNIT-LIST` (tests, arguments) and the options read from `core/CMakeLists.txt`; CI still builds with CMake, and `G-CORE-FLAGS` checks the CMake builds there.
- **R5** `publish` waits up to 60 min for the tag's run, and no tag run has been seen (F14); a slow, delayed or missing run stops the release before it is created. Mitigation: the message names the run or the time; the release can be started again by hand.
- **R6** `CLAUDE.md` and the other agent files are generated by `npx`; `G-REPO-RULESYNC` decides in the `agents` job. Detection: `G-REPO-RULESYNC` after each push.
- **R7** The estimates rest plan may change `scripts/goals.sh`, the hooks or the workflows before it ends; §3's line numbers move. Mitigation: P0-2 reads them again; the plan starts only after that plan ended (D300).
- **R8** Goals run 8 at a time in one worktree may write the same files under `build/` (`build/definitions.json`, `build/results/`). Detection: the serial check of P2-2 (S1969); a goal that differs is run alone, and `--push-local` lists it as serial.
- **R9** The input `fail_job` makes a red run on purpose; a scheduled or push run never takes it (S1974), and its runs are hand runs, which K29 does not read (push runs only).
