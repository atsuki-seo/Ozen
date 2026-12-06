# Plan for closing the escapes of the gates

- Created: 2026-12-06
- Source: none (no upstream code). The starting point is the third revision of a review of the repository, made on 2026-12-06 outside this repository at `d32bc9d6`, while the gates repair was ending. Its gate records (an inventory of every goal and its gate, and a script that tried ten ways past the new checks in a throwaway clone) are cited here as "review r3".
- Target: this repository (`atsuki-seo/Ozen`), `main`. The facts in §3 were read at `c9461a06`, the commit that ended the gates repair; the escapes were tried at `d32bc9d6`, whose checkers are the same.
- Rules: `CLAUDE.md` (work on `main`, committed files in English, `G-REPO-NOREPLY` before every push, the pre-commit hook runs the lint goals, the goals of a plan are retired when it ends). Every earlier plan has ended; the lint goals of `scripts/lint.txt` and the standing goals of `scripts/goals.sh` are prerequisite goals of this plan (§5).

## 0. How to read this plan

- This plan follows the gates repair and continues its numbers. Design decisions start at **D247** and spec items at **S1611** (the gates repair ends at D246 and S1610).
- Every completion condition is a command whose result decides pass or fail. Checks by people are not tasks; they go to the hand-over list in §8.
- Completion conditions refer to the prerequisite goals of §5, to the standing goals this plan changes (§5.1), and to the `G-GE-*` goals defined in §5.2. The code block in §5.2 holds the authoritative commands of the `G-GE-*` goals.
- The order of the plans and two questions of the review (Q23, Q32) were decided by the user on 2026-12-06, before this plan was written, in one answer ("all as recommended"). They are facts of §1, not decisions of §2. The thirteen decisions of §2 (D247–D259) were decided on 2026-12-06, after the plan was written, by one answer of the user: "decide them all as recommended"; none of them was confirmed one by one.
- An independent audit of the first draft (12 findings, all taken) widened K2–K7 to the neighbouring forms of each escape, added D259 and S items for the existing self-tests, the tags, the commit messages and the schedule-class jobs (§5.3, end).
- "Today" in §3 and in the examples means the state at `c9461a06`.
- Each checkable claim in §4 has a spec item ID. The coverage table in §5.3 assigns each S item a test, a goal, or a hand-over in §8 with its reason.
- Words used in this plan are those of the gates repair (§0 of `plans/ozen-gates-repair.md`): **goal**, **gate**, **gate list**, **push class**, **schedule class**, **zero pass**. In addition:
  - **escape**: a change that breaks the intent of a gate and passes every check of the gates; the ten of review r3 are E1–E10 (§3, F2).
  - **source of a goal**: the text of the goal's function and of the helpers it calls, and every script the goal runs, directly or through other scripts (§4.5).
  - **command word**: the word that names the command of a simple command in a shell text (§4.5).

---

## 1. Purpose and scope

**Purpose**: Make the gates guard what they claim to guard (criterion G3 of the review): a gate looks at the thing it protects (the staged content at commit time, the pushed commits at push time), every goal reports at least one check, and no failure is swallowed. The ten escapes of review r3, the neighbouring forms of each, and two silent checks found with them (the personal address check that always skips, the missing declaration of second-level tools) are closed. The compiler, the CLI, the standard library, the estimates and every output do not change.

Review r3 tried ten escapes in a throwaway clone; each passed every check of the gates (§3, F2). After this plan, each of them, and each neighbouring form of §4, is a self-test case that expects a gate to fail (S1664).

### In scope

- **K1** A goal with no checks fails (E1).
- **K2** `scripts/check-gates.py nonempty` reads the helpers of each goal and finds a `want_re` pattern whose count is hidden in an expansion (E2) and any count by `wc -l` or `grep -c` compared with 0 outside `want_grep0` and the new `want_none` (E3); the 19 such statements of today are rewritten (§3, F5).
- **K3** `scripts/check-gates.py lists` accepts a line of `scripts/plan-goals.txt` only for a plan in progress and a goal of its prefix, and no plan may take a prefix of a standing goal (E4).
- **K4** `scripts/check-gates.py workflows` finds swallowed failures (E5, E6 and their neighbours), requires the goals step of each job to be the bare command, read without comments (E7), reads every workflow, and requires `pipefail` in the workflows of `ci/jobs.txt` (D259).
- **K5** `scripts/check-gates.py need` follows every script a goal calls, to any depth, without counting files that are only read (E9, the second-level tools of `G-REPO-RED-FIRST`), and finds command words that are neither base tools nor declared tools (E8); every gate checks that the base tools are present.
- **K6** The pre-push hook checks the pushed commits, not the working tree (E10).
- **K7** `G-REPO-NOREPLY` checks the addresses in tracked files against a list of allowed addresses, on every machine, without depending on `git config`; it also checks the addresses of annotated tags, and the pre-push hook checks the addresses in the pushed commit messages.
- The self-tests that the new rules would break are updated (`scripts/test-goals.sh`, `scripts/test-pre-commit.sh`, `scripts/test-pre-push.sh`).
- The decisions of the review, taken as given (2026-12-06, the user, "all as recommended"):
  - **Q23**: this plan is a small plan before the next plan of the review (B, the layer boundaries); B adds its goals on top of the closed checks.
  - **Q32**: the commit-time checks may grow by at most 2 s over the time measured at P0-2; the runner's budget of `G-REPO-LINT-BUDGET` (60 s) stays.
- `CONTRIBUTING.md`, where it describes the gate lists and the helpers.

### Out of scope (reasons)

- **Any change of the compiler's behavior or output**: the purpose. `core/`, `cli/`, `stdlib/`, `estimates/`, `phrases/`, `schemas/`, `renderers/lib/`, `bindings/`, the goldens, the CLI tests and the samples do not change (S1662).
- **Checks that compare constants** (`want_ok "x" true`, `want_eq x 1 1`, a direct `pass`): they count as checks under K1 and are not found. Telling a real check from a constant one needs to know what the goal means; review finds them, not a pattern. The helpers of `scripts/goals.sh` call `pass` themselves, and `G-CORE-NOFLOAT` calls it for a compile result.
- **Commands built at run time** (a command held in a variable, a word starting with `$`, a Python list built in a loop): `need` cannot know them without running the goal (S1643, S1645). Built programs such as `$OZ` are of this kind.
- **The layer direction, the duplicated tables, the comparison of outputs before and after a refactoring**: the next plan of the review (B).
- **The wasm C23 probes that run nowhere, the schedule that only warns, the loose runner budget of the lint**: review r3 found them; each is a decision of the gates repair (its exceptions in `scripts/need-exceptions.txt`, D236, D237) and is kept.
- **The first scheduled run of `ci.yml`**: handed over in §8 of the gates repair.
- **Checks by people**: handed over in §8.

---

## 2. Design decisions

### D247. Where to work, when to start, pushing and hand starts [decided]

- **Decision:** As recommended. (2026-12-06, confirmed by the user)
- **Recommendation**: work on `main`. P0-2 starts when the user says so, on a clean working tree that contains `c9461a06` and the commit of this file; it sets the tag `ge-start`. Commits are per task or smaller. The self-test cases of a new or changed checker are committed before the checker, in a commit of their own, and fail there; the commits that add or remove the goals of this plan have a subject starting with `Plan goals:` and change only those goals, and the commits of P1-2 that rewrite a standing goal's zero count have a subject starting with `Rewrite the zero count of`; `G-GE-TEST-FIRST` checks all three. Ask the user before every push and every hand start of a workflow, and run `G-REPO-NOREPLY` before a push.
  - Reason: as in the gates repair (D217); the failing cases are the proof that each escape was open and is closed, and the subjects let one command tell the commits that are not checker changes.
- Alternative: one permission for all pushes and hand starts of this plan, asked once at P2-2.

### D248. A goal that runs no check [decided]

- **Decision:** As recommended. (2026-12-06, confirmed by the user)
- **Recommendation**: `scripts/goals.sh` fails a goal that counted no check, in every mode (a goal by name, `--lint`, `--job`, `--summary`, the results file), with `goal GOAL: FAIL (no checks)`. A `skip` line is not a check, so a goal made only of skips fails too.
  - Reason: E1 passes today as `pass (0 checks)`. P0-2 records that every goal of today counts at least one check when it runs.
- Alternative: fail only the lint goals with no checks (the escape was tried in `scripts/lint.txt`); a CI goal with no checks would still pass.

### D249. A `want_re` pattern whose count is hidden [decided]

- **Decision:** As recommended. (2026-12-06, confirmed by the user)
- **Recommendation**: the pattern argument of `want_re` must be one quoted word; when it holds an expansion (`$name`, `${…}`, `$(…)` outside single quotes), its literal text must still hold the first count token that `nonempty` reads; otherwise it is a finding. A helper that passes one of its own parameters to `want_re` as the pattern is a finding.
  - Reason: E2 hides the count in a variable. `G-CORE-PROPS` builds its pattern as `"^$t: [1-9][0-9]* cases, …"`: the expansion names the property and the count stays literal, so it passes. A literal `$` anchor inside single quotes is not an expansion.
- Alternative: allow only patterns with no expansion at all; `G-CORE-PROPS` would be rewritten to one `want_re` per property.

### D250. Counts compared with 0 outside `want_grep0` [decided]

- **Decision:** As recommended. (2026-12-06, confirmed by the user)
- **Recommendation**: a comparison with 0 (`0`, `"0"` or `'0'`, as either argument of `want_eq`) whose other side is a command substitution, or a variable assigned one in the same function, ending in `wc -l` or in a `grep -c` that reads its input, is a finding of `nonempty`. A new helper `want_none LABEL EXAMINED FOUND` passes only when `EXAMINED` is a number of at least 1 and `FOUND` is 0. Each of the 19 statements of today (F5) is rewritten to `want_grep0` when it searches tracked files, and to `want_none` with the number of things it examined otherwise. No exception list.
  - Reason: `wc -l` of nothing is 0, and so is `grep -c` of an empty input, so a wrong path passes (E3). The 19 statements are few enough to rewrite; an exception list would keep the hole open with a reason.
- Alternative: keep the statements and allow each through `scripts/zero-count-exceptions.txt` with a reason (smaller change; the zero pass stays for each listed statement).

### D251. What marks a plan in progress [decided]

- **Decision:** As recommended. (2026-12-06, confirmed by the user)
- **Recommendation**: a plan is in progress when its item in the list of plans of `.rulesync/rules/overview.md` ends with the sentence `In progress: its goals are in scripts/plan-goals.txt.` and names its goal prefix as `` `G-XX-*` ``. `lists` accepts a line `GOAL PLAN-FILE` of `scripts/plan-goals.txt` only when `PLAN-FILE` is the file of such an item and `GOAL` starts with its prefix; a prefix that any goal of `scripts/lint.txt` or `ci/goals.txt` starts with cannot be a plan's prefix. The sentence "Every plan below has ended" is present exactly when no item is in progress.
  - Reason: E4 moves a standing goal into `scripts/plan-goals.txt` under a finished plan, and every check exempts it. The list of plans is already the place that says which plan is in progress (the gates repair changed it at its start and its end), and it is read at commit time without history. Without the rule on standing prefixes, a new item naming `G-CORE-*` would reopen E4.
- Alternative: read the plan file itself, and treat a plan as ended when its §9 has a line `- Retired goals:` (the gates repair's end record). It needs no new sentence, but plans before the gates repair have no such line.

### D252. Swallowed failures and the goals steps in the workflows [decided]

- **Decision:** As recommended. (2026-12-06, confirmed by the user)
- **Recommendation**: `workflows` reads every file of `.github/workflows/` and finds, with YAML comments removed: `continue-on-error:` with any value but `false`; `|| true`, `|| :`, `|| exit 0`, `|| echo`, `set +e` and `set +o pipefail` in a `run:` text. In each job of `ci/goals.txt`, the call of `scripts/goals.sh --job JOB` (and of `scripts/check-selftests.sh --job JOB` where `scripts/selftests.txt` names the job) must be a line of a `run:` text with nothing else on it but an optional `bash` before it, in a step whose `if:` is absent, `${{ !cancelled() }}` or `${{ always() }}`. Findings can be allowed in `scripts/workflow-exceptions.txt` (`WORKFLOW<TAB>JOB<TAB>TEXT<TAB>REASON`), empty today. The other rules of the gates repair (the clean-tree step, `actions: read`, `GH_TOKEN`, every job in `ci/jobs.txt`) stay limited to `ci.yml` and `agents.yml`.
  - Reason: E5–E7 pass today, and so do their neighbours (`--job X --list`, `echo scripts/goals.sh --job X`, a step with `if: false`, `|| echo`). None of the forms is used today (F7), so the rule removes no pass. `release.yml`'s `publish` runs a goal; its `linux`, `macos` and `wasm` jobs are not in `ci/jobs.txt` and its `publish` uses `secrets.GITHUB_TOKEN`, so the rules of the gates repair would give false findings there.
- Alternative: look only at the steps that run `scripts/goals.sh`, `scripts/check-selftests.sh` and `scripts/check-clean-tree.sh` (fewer findings to judge later, but a swallowed build step would pass).

### D253. Tools outside the fixed list [decided]

- **Decision:** As recommended. (2026-12-06, confirmed by the user)
- **Recommendation**: `need` reads the command words of every shell source of a goal (§4.5), the commands given as literal strings or lists in Python and JavaScript sources, and the command that `want_ok` runs after its label. A command word must be a shell keyword or builtin, a function defined in the same source (for a goal's text, also in `scripts/goals.sh`), a tracked file, a tool of the fixed list (declared with `need`), or a line of a new list `scripts/base-tools.txt` (`TOOL<TAB>REASON`: the tools every gate has, such as `git`, `python3`, `sed`). Anything else is a finding. A line of `scripts/base-tools.txt` that no source uses is a finding. `scripts/goals.sh --lint` and `--job` fail at their start when a base tool is missing on the machine.
  - Reason: E8 uses `jq` without a declaration; the fixed list cannot name every tool, but a list of the tools that are always there can be complete, and a new tool then has to be named once. Checking the list at every gate turns "every gate has it" into a fact.
- Alternative: add the tools found today (P0-2) to the fixed list and keep its form. Smaller, but the next tool outside the list escapes again.

### D254. Which scripts a goal runs [decided]

- **Decision:** As recommended. (2026-12-06, confirmed by the user)
- **Recommendation**: a script is called when its path stands where a command runs: as a command word, after `bash`, `sh`, `python3`, `node` or `exec` (with their options), or as the command of `want_ok LABEL`. A path given to another command as data (an argument of `grep`, `cat`, `sed`, `diff`, `test`, or after `<`) is not a call. The called scripts of every goal are sources, and the scripts they call are sources too, to any depth (paths after `$here/` relative to the script's folder). The existing exceptions of `scripts/need-exceptions.txt` and the fake tools of self-tests keep their meaning.
  - Reason: E9 hides `node` behind `want_ok`, and `G-REPO-RED-FIRST` uses pyyaml and jsonschema two scripts down (F9). Following every mention of a path instead would make `G-REPO-SETUP`, which greps `scripts/setup.sh`, need `gcc`, `cmake`, `node` and others (the audit tried it).
- Alternative: add the `want_ok` form to the calls and follow two levels. Fewer new findings, but a third level escapes.

### D255. What the pre-push hook checks [decided]

- **Decision:** As recommended. (2026-12-06, confirmed by the user)
- **Recommendation**: the hook reads the lines git passes on its input. For each pushed ref it checks (1) the tree of the pushed tip, read into a temporary index and folder, with the `scripts/goals.sh` of that tree running `G-REPO-NOREPLY` and `G-REPO-NO-THIRD-PARTY`; (2) every line added by the commits of the pushed range, and every address in their messages, with a new script `scripts/check-push-range.sh`. A ref that only deletes checks nothing; a ref with no new commits (a tag on a commit already pushed) checks its tip only. An empty input fails.
  - Reason: E10 commits a violation and fixes only the working tree, or removes it in a later commit of the same push; both reach GitHub. Reading the tip from the commit, not from the index or the working tree, also keeps uncommitted edits of `scripts/goals.sh` out of the check. Added lines catch a violation removed later in one pass.
- Alternative: check out every commit of the range and run the two goals on each (exact, but its time grows with the number of commits).

### D256. Addresses [decided]

- **Decision:** As recommended. (2026-12-06, confirmed by the user)
- **Recommendation**: a new list `scripts/email-allowed.txt` (`REGEX<TAB>REASON`, each a whole address) holds the addresses that may appear in tracked files and commit messages: the noreply address, any address at `example.org` or `example.invalid` (reserved names, RFC 2606 and RFC 6761), `noreply@github.com`, and `noreply@anthropic.com` (the co-author line of commits). `G-REPO-NOREPLY` finds every address in tracked files and fails on one that no line allows, on every machine, with no skip; it also wants the noreply address as the tagger of every annotated tag. The goal never needs to know a personal address.
  - Reason: today the check of tracked files compares with the global `git config` address and skips when it is unset or equal to the noreply address, which is the case on this machine and in CI (F10), so it runs nowhere. Today the tracked files hold seven distinct addresses, the commit messages one, and the one annotated tag has the noreply address (F10); the five lines allow them all.
- Alternative: keep the comparison with `git config` and fail instead of skipping when the address is unknown. It would fail in CI, where no personal address is set.

### D257. Version number [decided]

- **Decision:** As recommended. (2026-12-06, confirmed by the user)
- **Recommendation**: unchanged (0.3.0). Nothing a user runs changes.
- Alternative: none.

### D258. What stays after the plan [decided]

- **Decision:** As recommended. (2026-12-06, confirmed by the user)
- **Recommendation**: the rules of §4 stay in the standing goals that run them (`G-REPO-SETUP`, `G-REPO-GATES-NONEMPTY`, `G-REPO-GATES-NEED`, `G-REPO-NOREPLY`, `G-REPO-RED-FIRST`), in `scripts/goals.sh` itself (K1, the base tools) and in the self-tests that reproduce each escape (`G-REPO-SELFTESTS`, `checks`); the new lists (`scripts/base-tools.txt`, `scripts/email-allowed.txt`, `scripts/workflow-exceptions.txt`) and `scripts/check-push-range.sh` stay. At the end, every `G-GE-*` goal is removed, `scripts/plan-goals.txt` keeps its header only, and the list of plans says that this plan has ended.
- Alternative: keep `G-GE-ESCAPES` as a standing goal in `checks`. It repeats what the self-tests check.

### D259. A failure in the middle of a pipe in CI [decided]

- **Decision:** As recommended. (2026-12-06, confirmed by the user)
- **Recommendation**: every workflow named in `ci/jobs.txt` sets `defaults: run: shell: bash` at its top, so that GitHub runs each `run:` text with `bash --noprofile --norc -eo pipefail`; `workflows` finds a workflow of `ci/jobs.txt` without it.
  - Reason: without `shell:`, GitHub runs `bash -e` without `pipefail`, so `cmd | tee log` passes when `cmd` fails (F7: no workflow sets it, and steps such as the tool listing of `linux` pipe into `tee`). A failure hidden this way is the same escape as `|| true`.
- Alternative: find only the pipes whose last command is `tee` and leave the shell as it is. Smaller, but any other pipe still hides its first command's failure.

---

## 3. Facts checked (2026-12-06)

Review r3 is kept outside the repository: `gates/r3-gates-inventory.md` (the inventory), `gates/r3-goal-table.md` (each goal and its gate), `gates/r3-escape-experiments.sh` and `.out` (E1–E10 in a throwaway clone of `d32bc9d6`), `gates/r3-need-transitive.py`.

- **F1** After the gates repair, each of the 86 standing goals is on exactly one gate list (`check-gates.py lists`: 105 goals, 0 findings at `d32bc9d6`, 19 of them `G-GR-*`, removed at `821dcb6`). The lint has 30 goals and takes 4.1–4.7 s on this machine (16 cores), 3.0 s of it `G-REPO-SPDX` (review r3).
- **F2** The ten escapes, each passing `lists`, `nonempty`, `need`, `plans` and `workflows` with 0 findings (review r3, `r3-escape-experiments.out`): **E1** a goal with no checks in `scripts/lint.txt` prints `goal G-X-EMPTY: pass (0 checks)`; **E2** a `want_re` whose pattern `'^x: [0-9]+ files$'` is held in a local variable; **E3** `want_eq "bad" 0 "$(grep -rl FIXME no/such/dir 2>/dev/null | wc -l)"`; **E4** `G-CORE-NOINT128` moved from `scripts/lint.txt` to `scripts/plan-goals.txt` as `G-CORE-NOINT128 plans/ozen-roadmap.md`; **E5** `run: bash scripts/goals.sh --job checks || true`; **E6** `continue-on-error: true` on the goals step of `linux`; **E7** the goals step of `determinism` replaced by `run: echo skipped  # was: scripts/goals.sh --job determinism`; **E8** `jq` used in a goal without a declaration; **E9** a script that runs `node`, called by `want_ok "outer" bash scripts/outer-x.sh` (found when called inside `$(...)`); **E10** a commit that adds a line matching `scripts/rc-third-party.txt`, followed by a fix of the working tree only, or by a second commit that removes it: `.githooks/pre-push` exits 0 both times.
- **F3** `scripts/goals.sh` (`run_goal` and the loop at its end) prints `goal ID: pass (N checks)` when no check failed, with no lower bound on `N`; `skip` (defined before `goal_G_REPO_NOREPLY`) prints a line and counts nothing.
- **F4** `nonempty` (`scripts/check-gates.py`, `cmd_nonempty`) reads only the body of each goal (`goals.body`), not the helpers it calls; it reads `want_re "LABEL" 'PATTERN'` or `"PATTERN"` only, and `grep_counted` finds `git grep … | wc -l` only, in a `want_eq "LABEL" 0` written in that order.
- **F5** Today 19 statements in 13 standing goals compare a count by `wc -l` with 0 without `git grep`: 17 in the bodies of `G-CORE-CURRENT-SYNTAX`, `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, `G-CORE-FUZZ`, `G-DOCS-LINKS`, `G-DOCS-REFERENCE`, `G-DOCS-STRUCTURE`, `G-REPO-LICENSE-TEXT`, `G-REPO-RULESYNC`, `G-REPO-VERSION`, `G-SAMPLE-UNUSED` and `G-VOCAB-CHECK`, and two in the helper of `G-CORE-NOFLOAT` (`token files missing`, `float/double tokens`). The only `want_re` with an expansion in its pattern is `G-CORE-PROPS` (`"^$t: [1-9][0-9]* cases, 0 (differences|decreases)$"`), whose count is literal. P0-2 records the statements.
- **F6** `lists` accepts any line `GOAL PLAN-FILE` of `scripts/plan-goals.txt` whose plan file is tracked under `plans/`; every check (`nonempty`, `need`, `plans`) skips the goals of that file (`standing()`). The list of plans in `.rulesync/rules/overview.md` says "Every plan below has ended" today; during the gates repair, its sentence named the plan in progress and its prefix `G-GR-*`.
- **F7** `workflows` reads `ci.yml` and `agents.yml` only. `.github/workflows/` also holds `release.yml` (jobs `linux`, `macos`, `wasm`, `publish`; only `publish` is in `ci/jobs.txt`, and it uses `secrets.GITHUB_TOKEN`) and `pages.yml`. The match of `scripts/goals.sh --job JOB` in `lists` reads the whole job text, comments included. Every goals step is today a line `bash scripts/goals.sh --job JOB` (`run:` of one line, or a line of a block for `check-selftests.sh --job gate`). No workflow has `continue-on-error`, `|| true`, `|| :`, `|| exit 0`, `|| echo`, `set +e` or a `shell:` setting; `|| { …; exit 1; }` prints a log before failing (`ci.yml`, five places); `linux` pipes the tool listing into `tee`.
- **F8** `need` knows 19 tools (`TOOLS` in `scripts/check-gates.py`) and three Python modules; a tool outside the list is never looked for. Its sources (`goal_sources`) are the goal's text and the scripts it calls in the forms of `CALLED` (after `;`, `&`, `|`, `(`, `` ` ``, `$(`, `then`, `do`, `else`), one level down, except for `G-REPO-SELFTESTS`, whose self-test commands are followed one more level.
- **F9** Followed to any depth through calls, `G-REPO-RED-FIRST` reaches `tests/samples/check.py` (yaml) and `tools/vocabcheck/vocabcheck.py` (yaml, jsonschema) through `scripts/check-red-first.sh`, without `need_py`; the other deeper uses are self-tests of other jobs, which the exceptions of `scripts/need-exceptions.txt` and the `@JOB` lines of `scripts/selftests.txt` already cover (review r3). When a module is missing, `scripts/check-red-first.sh` counts the failed test as red. Following every mention of a path, not only calls, adds false uses (`G-REPO-SETUP` and `G-DOCS-STRUCTURE` would need compilers; the audit of the first draft tried it).
- **F10** `G-REPO-NOREPLY` checks the commit addresses of `git log --all` and the local `user.email`; its check of tracked files searches for the global `user.email` and skips when it is empty or equal to the noreply address. That is the case on this machine and on GitHub Actions, so the check runs nowhere. The tracked files hold seven distinct addresses: the noreply address, five at `example.org` or `example.invalid`, and `noreply@github.com`. The commit messages of `git log --all` hold one address, `noreply@anthropic.com` (1655 times). Of 28 tags, one is annotated, with the noreply address as tagger.
- **F11** `.githooks/pre-push` runs `scripts/goals.sh --root "$root" G-REPO-NOREPLY G-REPO-NO-THIRD-PARTY` on the working tree and does not read its input. `G-REPO-NO-THIRD-PARTY` runs `want_grep0 -nEi` with the 73 patterns of `scripts/rc-third-party.txt` over the tracked files, the list itself excepted. `scripts/test-pre-push.sh` has five cases; its `empty-input` case runs in a repository without commits, so it passes before and after this plan.
- **F12** Existing self-tests that the new rules change: `scripts/test-goals.sh` expects `skip personal email` and a failure for an address at `example.org`; the work repositories of `scripts/test-pre-commit.sh` and `scripts/test-pre-push.sh` copy a fixed set of files that does not hold the new lists or `scripts/check-push-range.sh`. `G-REPO-SELFTESTS` needs `cmake` and runs only in CI, so these self-tests are run by name in the tasks.
- **F13** `G-REPO-SEPARATION` and `G-REPO-RED-FIRST` read the rules of `scripts/separation-rules.txt`, which pair goldens and vocabulary fixtures with the code that makes them; self-tests of scripts are not in them, so the order "self-test first" is a plan goal here, as in the gates repair (`G-GE-TEST-FIRST`).
- **F14** The schedule-class jobs (`fuzz`, `ios`, `android`, `platforms`) run on a hand start of `ci.yml`, not on a push; `publish` runs only after a release, which this plan does not make.

---

## 4. Behaviour spec

Each checkable claim has one item ID. A goal "fails" when `scripts/goals.sh GOAL` prints `goal GOAL: FAIL …` and exits 1. A check of `check-gates.py` "finds" something when it prints a finding line and its summary ends with `N findings` for `N ≥ 1`.

### 4.1 Goal results (K1; D248)

- **S1611** A goal that counted no check prints `goal GOAL: FAIL (no checks)`, and `scripts/goals.sh` exits 1.
- **S1612** A `skip` line counts as no check: a goal whose function only skips fails as in S1611.
- **S1613** With `--summary`, a goal with no checks prints `GOAL fail`.
- **S1614** The results file of `--job` records `GOAL fail` for a goal with no checks.
- **S1615** Every standing goal counts at least one check when it runs, here with `--local` or in its CI job (P0-2, P1-8 and P2-2 record the counts).

### 4.2 Zero counts (K2; D249, D250)

- **S1616** `nonempty` reads each goal's body and the helpers it calls.
- **S1617** `nonempty` finds a `want_re` whose pattern argument is not one quoted word: `GOAL: want_re "LABEL": the pattern is not a literal`.
- **S1618** `nonempty` finds a `want_re` whose pattern holds an expansion outside single quotes and no count token in its literal text, with the same message.
- **S1619** `nonempty` finds a helper that passes one of its own parameters to `want_re` as the pattern.
- **S1620** `nonempty` finds a comparison of `want_eq` with 0 (`0`, `"0"` or `'0'`, in either argument) whose other side is a command substitution, or a variable assigned one in the same function, ending in `wc -l` or in a `grep -c` that reads its input: `GOAL: want_eq "LABEL": a count compared with 0; use want_grep0 or want_none`.
- **S1621** `want_none LABEL EXAMINED FOUND` passes when `EXAMINED` is an integer of at least 1 and `FOUND` is `0`, and prints `LABEL: 0 of EXAMINED`.
- **S1622** `want_none` fails when `EXAMINED` is empty, not a number or 0, with `LABEL: examined nothing`.
- **S1623** `want_none` fails when `FOUND` is not `0`, with `LABEL: FOUND of EXAMINED`.
- **S1624** After P1-2, `nonempty` has 0 findings; each of the 19 statements of F5 is rewritten, and each goal that held one passes, here with `--local` or in its CI job (§9 records where).

### 4.3 Plans in progress (K3; D251)

- **S1625** An item of the list of plans of `.rulesync/rules/overview.md` is in progress when it ends with `In progress: its goals are in scripts/plan-goals.txt.`
- **S1626** `lists` finds a line of `scripts/plan-goals.txt` whose plan file is not the file of an item in progress: `GOAL: plan PLAN-FILE is not in progress`.
- **S1627** `lists` finds a line whose goal does not start with the prefix `G-XX-` named as `` `G-XX-*` `` in its plan's item.
- **S1628** `lists` finds an item in progress that names no prefix or more than one.
- **S1629** `lists` finds a plan prefix that a goal of `scripts/lint.txt` or `ci/goals.txt` starts with.
- **S1630** `lists` finds the sentence `Every plan below has ended` when an item is in progress, and its absence when none is.
- **S1631** `lists` finds `.rulesync/rules/overview.md` missing or without a list of plans (G2).

### 4.4 Workflows (K4; D252, D259)

- **S1632** `workflows` reads every file of `.github/workflows/` for the rules S1633–S1635.
- **S1633** `workflows` finds `continue-on-error:` with any value other than `false`.
- **S1634** `workflows` finds `|| true`, `|| :`, `|| exit 0`, `|| echo`, `set +e` or `set +o pipefail` in a `run:` text.
- **S1635** `workflows` and `lists` ignore YAML comments (from `#` outside quotes to the end of the line) in every rule.
- **S1636** In each job of `ci/goals.txt`, `lists` finds the call of `scripts/goals.sh --job JOB` only as a line of a `run:` text that holds nothing else but an optional `bash` before it; anything else on the line (`--list`, `echo`, a pipe, `||`) is a finding. The same holds for `scripts/check-selftests.sh --job JOB`.
- **S1637** The step of S1636 has no `if:`, or exactly `${{ !cancelled() }}` or `${{ always() }}`; any other is a finding.
- **S1638** Every workflow named in `ci/jobs.txt` has `defaults:` → `run:` → `shell: bash` at its top; `workflows` finds one without it.
- **S1639** A line `WORKFLOW<TAB>JOB<TAB>TEXT<TAB>REASON` of `scripts/workflow-exceptions.txt` allows the findings of S1633 and S1634 in that job on a line containing `TEXT`; a line that allows nothing, or has an empty reason, is a finding.
- **S1640** The rules of the clean-tree step, of `actions: read`, of `GH_TOKEN` and of every job being in `ci/jobs.txt` apply to `ci.yml` and `agents.yml` only.

### 4.5 Tools and sources (K5; D253, D254)

- **S1641** A script is called by a goal when its path stands as a command word, after `bash`, `sh`, `python3`, `node` or `exec` (with options), or as the command of `want_ok LABEL`; a path given as data (an argument of another command, or after `<`) is not a call.
- **S1642** The scripts called by a source are sources too, to any depth (a path after `$here/` or `${here}/` is taken relative to the script's folder); `scripts/goals.sh` itself is not.
- **S1643** A command word is the first word of a simple command in a shell source: at the start of a line, or after `|`, `||`, `&&`, `;`, `(`, `$(`, `` ` ``, `then`, `do`, `else` or `!`, after any assignments `NAME=VALUE`; the word after `exec`, `command`, `time`, `env` (and its assignments), `timeout DURATION`, `nice` or `xargs` (and its options); the command after `want_ok LABEL`; and the command words of a literal string given to `sh -c` or `bash -c`. Other words inside quotes, here-documents and comments are not command words; a word that starts with `$` or `"$` is not checked.
- **S1644** `need` finds a command word that is not a shell keyword or builtin, not a function defined in the same source (for a goal's text, also in `scripts/goals.sh`), not a tracked file, not a tool of the fixed list, and not a line of `scripts/base-tools.txt`: `GOAL: uses COMMAND, neither a base tool nor a declared tool (ORIGIN)`.
- **S1645** In a Python source, the first element of a literal list given to `subprocess.*`, `Popen`, `check_output` or `check_call` is a command word, and so are the command words of a literal string given to `os.system` or to `subprocess.*` with `shell=True`; in a JavaScript source, those of the literal first argument of `spawn*`, `exec*`, `execSync` or `execFile*`.
- **S1646** Each line of `scripts/base-tools.txt` is `TOOL<TAB>REASON` with a non-empty reason; a tool of the fixed list cannot be a base tool; a line whose tool no source uses is a finding.
- **S1647** The tools of the fixed list and the modules still need `need` and `need_py` in the goal (the rule of the gates repair), now for every source to any depth.
- **S1648** `scripts/goals.sh --lint` and `--job JOB` fail before any goal when a tool of `scripts/base-tools.txt` is missing on the machine, with `need: base tool TOOL missing`.
- **S1649** After P1-5, `need` has 0 findings, and `G-REPO-RED-FIRST` declares every tool and module that its sources use (at least `need_py yaml jsonschema`; P0-2 records the list).

### 4.6 Pushes (K6; D255)

- **S1650** The pre-push hook reads lines `LOCAL-REF LOCAL-SHA REMOTE-REF REMOTE-SHA` from its input; with no line it fails with `pre-push: no refs on input`.
- **S1651** A line whose `LOCAL-SHA` is all zeros (a deletion) is checked for nothing.
- **S1652** For each other line, the hook reads the tree of `LOCAL-SHA` into a temporary index and folder, and the `scripts/goals.sh` of that folder runs `G-REPO-NOREPLY` and `G-REPO-NO-THIRD-PARTY` there; the repository's index and working tree are not read.
- **S1653** The range of a line is `REMOTE-SHA..LOCAL-SHA`, or `LOCAL-SHA --not --remotes` when `REMOTE-SHA` is all zeros or not an object of the local repository.
- **S1654** `scripts/check-push-range.sh RANGE…` reads the lines added by each commit of the range (a merge commit against its first parent), without case, against the patterns of `scripts/rc-third-party.txt` and the addresses of `scripts/email-allowed.txt`, leaving out those two files themselves, and fails on a match.
- **S1655** `scripts/check-push-range.sh` checks every address in the messages of the commits of the range against `scripts/email-allowed.txt`.
- **S1656** `scripts/check-push-range.sh` prints `push-range: N commits, M added lines, K findings`; it fails with no argument; it exits 0 only when `K = 0`.
- **S1657** A ref whose range has no commit (a tag on a commit already pushed) passes when its tip passes S1652.
- **S1658** A push of 50 commits is checked in at most 10 s on this machine.

### 4.7 Addresses (K7; D256)

- **S1659** Each line of `scripts/email-allowed.txt` is `REGEX<TAB>REASON`; the regular expression must match a whole address, and the reason must not be empty.
- **S1660** `G-REPO-NOREPLY` finds every string of the form `[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}` in tracked text files and fails on each that no line of `scripts/email-allowed.txt` matches whole, naming the file and line; it does not read `git config --global`, and it has no skip for this check.
- **S1661** `G-REPO-NOREPLY` wants the noreply address as the tagger of every annotated tag.
- **S1662** `G-REPO-NOREPLY` fails when it examined no tracked file or the list of allowed addresses is empty.

### 4.8 Boundaries of the plan

- **S1663** Nothing under `core/`, `cli/`, `stdlib/`, `estimates/`, `phrases/`, `schemas/`, `renderers/lib/`, `bindings/`, `tests/` or `samples/` changes in `ge-start..HEAD` (`G-GE-UNCHANGED`).
- **S1664** Each of E1–E10 and of the neighbouring forms of §4.2–§4.6 is a case of a self-test that expects a gate to fail; the cases of E1–E10 are named `escape-e1` … `escape-e10` (`G-GE-ESCAPES`).
- **S1665** Each commit that changes a checker, except those of D247's two subjects, follows a commit after the checker's previous change that changed its self-test, and that self-test fails at the commit's parent (`G-GE-TEST-FIRST`).
- **S1666** The commits with the subject `Plan goals:` change nothing in `scripts/goals.sh` but the `goal_G_GE_*` functions and `LINT_BASE_MS` (`G-GE-TEST-FIRST`).
- **S1667** The lint takes at most the median of P0-2 plus 2000 ms (Q32; `G-GE-LINT-TIME`).
- **S1668** `scripts/test-goals.sh`, `scripts/test-pre-commit.sh`, `scripts/test-pre-push.sh`, `scripts/test-check-gates.sh` and `scripts/test-check-push-range.sh` end with `<n> cases, 0 failed` on this machine.
- **S1669** The push-class jobs and, in a hand run, the schedule-class jobs of `ci.yml` succeed on a commit that differs from `HEAD` only under `plans/` (`G-GE-CI`).
- **S1670** `CONTRIBUTING.md` names `want_none`, `scripts/base-tools.txt`, `scripts/email-allowed.txt`, `scripts/workflow-exceptions.txt`, `scripts/check-push-range.sh` and the in-progress sentence of S1625 (`G-GE-DOCS`).

---

## 5. Machine-checked goals

### 5.1 Prerequisite and standing goals

Every goal of `scripts/lint.txt` and `ci/goals.txt` is a prerequisite: it passes at `ge-start` (on this machine with `--local` where its tools are present, otherwise in the CI run of P2-2) and after each task. This plan changes these standing goals; the S items they check after the plan:

| Goal | Gate | Checks after this plan |
| --- | --- | --- |
| `G-REPO-SETUP` | lint | S1625–S1640 (through `check-gates.py lists` and `workflows`) |
| `G-REPO-GATES-NONEMPTY` | lint | S1616–S1620 |
| `G-REPO-GATES-NEED` | lint | S1641–S1647 |
| `G-REPO-NOREPLY` | lint, pre-push | S1659–S1662 |
| `G-REPO-RED-FIRST` | CI `checks` | S1649 |
| `G-REPO-SELFTESTS` | CI `checks` | S1664 (the cases run there) |
| `G-REPO-SELFTEST-COVERAGE` | lint | `scripts/check-push-range.sh` has a self-test with an `empty-input` case |

The rewritten goals of F5 keep their checks; S1624 records them.

### 5.2 Goals of this plan

Placed in `scripts/plan-goals.txt` while the plan is in progress (`GOAL plans/ozen-gate-escapes.md`), run by hand at each task and phase gate, removed in P2-5.

```bash
GE=plans/ozen-gate-escapes.md

# G-GE-DECISIONS: every decision of §2 is decided and recorded (P0-1)
grep -c '^### D[0-9]*\. .*\[decided\]' $GE      # 13
grep -c '^### D[0-9]*\. .*\[open\]' $GE         # 0
grep -c '^- \*\*Decision:\*\*' $GE              # 13

# G-GE-COVERAGE: every S item has a row in §5.3; every §8 item has a reason (P2-3)
diff <(sed -n '/^## 4\./,/^## 5\./p' $GE | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' $GE | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)   # empty
sed -n '/^## 8\./,/^## 9\./p' $GE | grep '^- ' | grep -vc 'Reason a command cannot decide:'  # 0

# G-GE-ESCAPES: each escape is a self-test case (S1664) and the self-tests pass (S1668)
for e in 1 2 3 4 5 6 7 8 9 10; do
  git grep -lE "escape-e$e([^0-9]|\$)" -- scripts/test-goals.sh scripts/test-check-gates.sh scripts/test-pre-push.sh | wc -l
done                                            # each 1
for t in test-goals test-check-gates test-pre-commit test-pre-push test-check-push-range; do
  bash scripts/$t.sh | tail -n 1                # each /^[1-9][0-9]* cases, 0 failed$/
done

# G-GE-TEST-FIRST: self-test before checker, and failing at the parent (S1665, S1666)
pairs="scripts/test-goals.sh:scripts/goals.sh scripts/test-check-gates.sh:scripts/check-gates.py
       scripts/test-pre-push.sh:.githooks/pre-push scripts/test-check-push-range.sh:scripts/check-push-range.sh"
strip() { git show "$1:scripts/goals.sh" | awk '/^goal_G_GE_/{s=1} !s && !/^LINT_BASE_MS=/{print} s && /^}/{s=0}'; }
bad=0
for c in $(git rev-list --reverse ge-start..HEAD); do
  subj=$(git log -1 --format=%s "$c")
  case "$subj" in
    "Plan goals:"*) diff -q <(strip "$c^") <(strip "$c") >/dev/null || { echo "plan goals commit $c changes more"; bad=1; }; continue ;;
    "Rewrite the zero count of"*)
      [ -z "$(git diff --name-only "$c^" "$c" -- . ':!scripts/goals.sh' ':!scripts/test-goals.sh')" ] || { echo "rewrite commit $c changes more"; bad=1; }
      continue ;;
  esac
  for pair in $pairs; do
    t=${pair%%:*} k=${pair##*:}
    git diff --quiet "$c^" "$c" -- "$k" && continue
    prev=$(git log -n 1 --format=%H "$c^" ^ge-start -- "$k"); prev=${prev:-ge-start}
    [ -n "$(git log --format=%H "$prev..$c^" -- "$t")" ] || { echo "$c changes $k with no self-test change before"; bad=1; continue; }
    w=$(mktemp -d); git worktree add -q --detach "$w" "$c^" || { echo "cannot check out the parent of $c"; bad=1; continue; }
    (cd "$w" && bash "$t" >/dev/null 2>&1) && { echo "$t passes at the parent of $c"; bad=1; }
    git worktree remove --force "$w"
  done
done
echo $bad                                       # 0, and no other line

# G-GE-UNCHANGED: no product file changed (S1663)
git diff --quiet ge-start HEAD -- core cli stdlib estimates phrases schemas renderers/lib bindings tests samples; echo $?  # 0

# G-GE-LINT-TIME: the lint stays within the budget of Q32 (S1667); LINT_BASE_MS is the median recorded at P0-2
for i in 1 2 3; do s=$(date +%s%N); scripts/goals.sh --lint >/dev/null; echo $(( ($(date +%s%N) - s) / 1000000 )); done \
  | sort -n | sed -n 2p                         # <= LINT_BASE_MS + 2000

# G-GE-DOCS: CONTRIBUTING.md names the new helpers and lists (S1670)
for w in want_none scripts/base-tools.txt scripts/email-allowed.txt scripts/workflow-exceptions.txt \
         scripts/check-push-range.sh 'In progress: its goals are in scripts/plan-goals.txt.'; do
  grep -cF "$w" CONTRIBUTING.md
done                                            # each >= 1

# G-GE-CI: the newest push runs of ci.yml and agents.yml, and the newest hand run of ci.yml,
# on a commit that differs from HEAD only under plans/, succeeded (S1669; P2-2, P2-4)
for spec in "ci.yml push" "agents.yml push" "ci.yml workflow_dispatch"; do
  set -- $spec
  for sha in $(git log --format=%H -n 30 HEAD); do
    git diff --quiet "$sha" HEAD -- . ':!plans/' || continue
    r=$(gh run list --workflow "$1" --event "$2" --commit "$sha" --limit 1 --json conclusion --jq '.[0].conclusion')
    [ -n "$r" ] && { echo "$1 $2 $r"; break; }
  done
done                                            # three lines ending in success

# G-GE-ALL: the lint, the standing goals of §5.1 that run here, and every G-GE-* above pass
scripts/goals.sh --lint; echo $?                # 0
scripts/goals.sh --local G-REPO-SETUP G-REPO-GATES-NONEMPTY G-REPO-GATES-NEED G-REPO-NOREPLY; echo $?  # 0
```

- When a test fails, the test is not loosened: the cause is found, and a mismatch with the spec is reported to the user.
- `G-GE-ESCAPES` and the self-tests are the machine check of the escapes; `G-GE-CI` checks the CI jobs on a push and on a hand start. Only the presence of the base tools on machines not yet used, the choice of the allowed addresses, and the first run of `publish` go to §8.

### 5.3 Coverage table

| S item | Aspect | Test or goal | Way to break | Main task |
| --- | --- | --- | --- | --- |
| S1611 | normal, boundary (0) | `test-goals.sh` `escape-e1`: a goal with only `:` in `scripts/lint.txt` of a copy fails with `FAIL (no checks)` | print `pass` when `checks` is 0 | P1-1 |
| S1612 | not counted | `test-goals.sh` `only-skips` | count `skip` as a check | P1-1 |
| S1613 | other mode | `test-goals.sh` `summary-no-checks` | keep the old test in the `--summary` branch | P1-1 |
| S1614 | other mode | `test-goals.sh` `results-no-checks` (the results file of `--job`) | write `pass` to the results file for 0 checks | P1-1 |
| S1615 | real path | P0-2, P1-8 and P2-2 record the count of checks of each standing goal; `G-GE-ALL`; `G-GE-CI` | make one standing goal return before its first check | P0-2, P1-8, P2-2 |
| S1616 | real path (helpers) | `test-check-gates.sh` `helper-wc`: a zero comparison in a helper is a finding | read bodies only | P1-2 |
| S1617 | escape | `test-check-gates.sh` `escape-e2` (`"$re"`), `pattern-unquoted` | accept `"$re"` as a literal | P1-2 |
| S1618 | partial expansion | `test-check-gates.sh` `pattern-partial-expansion` (no finding, count literal), `pattern-expansion-hides-count` (finding), `literal-with-anchor` (no finding for `'…$'`); after the coverage audit `pattern-expansion-before-count` (finding), `pattern-expansion-no-count` | treat any `$` as an expansion | P1-2 |
| S1619 | wrapper | `test-check-gates.sh` `helper-wraps-want-re` | read only direct calls | P1-2 |
| S1620 | escape, forms | `test-check-gates.sh` `escape-e3`, `wc-find`, `wc-loop`, `wc-variable`, `zero-quoted`, `zero-swapped`, `grep-c-pipe`; `grep-c-file` (`grep -c x FILE`) gives no finding; after the coverage audit `wc-tr`, `want-re-zero`, `grep-c-e-file` (no finding) | look only for `grep` before `wc -l` | P1-2 |
| S1621 | normal | `test-goals.sh` `want-none-pass` | print a different text | P1-2 |
| S1622 | boundary (0, empty, text) | `test-goals.sh` `want-none-examined-0`, `want-none-examined-empty`, `want-none-examined-text` | treat an empty count as 1 | P1-2 |
| S1623 | failure | `test-goals.sh` `want-none-found`; after the coverage audit `want-none-found-empty` | compare `FOUND` with `EXAMINED` | P1-2 |
| S1624 | real path | `G-REPO-GATES-NONEMPTY` 0 findings; §9 lists the 19 statements and where each goal passed | restore one old statement: `nonempty` finds it | P1-2, P2-2 |
| S1625 | normal | `test-check-gates.sh` `plan-in-progress` (0 findings) | require another sentence | P1-3 |
| S1626 | escape | `test-check-gates.sh` `escape-e4` | accept any tracked plan file | P1-3 |
| S1627 | wrong prefix | `test-check-gates.sh` `plan-wrong-prefix` | skip the prefix test | P1-3 |
| S1628 | malformed | `test-check-gates.sh` `plan-no-prefix`, `plan-two-prefixes` | take the first prefix | P1-3 |
| S1629 | escape, neighbour | `test-check-gates.sh` `escape-e4-standing-prefix` (an item naming `G-CORE-*`); after the coverage audit `escape-e4-lint-prefix` | allow any prefix | P1-3 |
| S1630 | consistency | `test-check-gates.sh` `ended-and-in-progress`, `none-and-not-ended` | drop the sentence test | P1-3 |
| S1631 | empty input | `test-check-gates.sh` `no-overview`, `overview-no-list` | pass when the file is missing | P1-3 |
| S1632 | coverage of files | `test-check-gates.sh` `release-read`, `other-workflow-read`; after the coverage audit `other-workflow-yaml`, `other-workflow-indent-4`, `steps-not-indented` | read the two fixed files only | P1-4 |
| S1633 | escape | `test-check-gates.sh` `escape-e6`, `continue-on-error-step`, `continue-on-error-job`; `continue-on-error-false` (no finding) | accept any value | P1-4 |
| S1634 | escape, forms | `test-check-gates.sh` `escape-e5`, `or-colon`, `or-exit-0`, `or-echo`, `set-plus-e`, `set-plus-pipefail`; `or-exit-1-block` (`\|\| { …; exit 1; }`, no finding); after the coverage audit `set-plus-errexit`, `or-true-continuation` | match `\|\| true` only | P1-4 |
| S1635 | comments | `test-check-gates.sh` `comment-true` (`# x \|\| true`, no finding); after the coverage audit `comment-quoted-hash` | read comments | P1-4 |
| S1636 | escape, forms | `test-check-gates.sh` `escape-e7`, `goals-list-flag`, `goals-echo`, `goals-pipe`, `selftests-echo`; `goals-block-line` (a line of a block, no finding); after the coverage audit `goals-folded-list`, `goals-plain-continuation`, `goals-after-exit`, `goals-after-or`, `goals-after-trap`, `goals-in-if` | read the whole job text | P1-4 |
| S1637 | condition | `test-check-gates.sh` `goals-if-false`; `goals-if-not-cancelled` (no finding) | ignore `if:` | P1-4 |
| S1638 | pipefail | `test-check-gates.sh` `no-shell-default`; the three workflows of `ci/jobs.txt` have it (`G-REPO-SETUP`); after the coverage audit `step-shell-override`, `job-shell-override` | read the default of one workflow only | P1-4 |
| S1639 | exceptions | `test-check-gates.sh` `workflow-exception-used`, `workflow-exception-unused`, `workflow-exception-no-reason`; after the coverage audit `workflow-exception-other-job`, `workflow-exception-other-line` | ignore the reason field | P1-4 |
| S1640 | no false findings | `test-check-gates.sh` `release-no-clean-tree`, `release-no-gh-token`, `release-jobs-not-listed` (no findings) | apply every rule to every file | P1-4 |
| S1641 | escape, data | `test-check-gates.sh` `escape-e9`, `path-read-as-data` (a path given to `grep`, no source); after the coverage audit `sourced-dot`, `sourced-source`, `sourced-stdin` | count every mention | P1-5 |
| S1642 | depth | `test-check-gates.sh` `three-levels`, `here-relative`; `G-REPO-GATES-NEED` finds F9 before the declaration | stop at one level | P1-5 |
| S1643 | parsing | `test-check-gates.sh` `words-quoted`, `words-heredoc`, `words-assignment`, `words-after-then`, `words-env`, `words-timeout`, `words-xargs`, `words-sh-c`, `words-want-ok`, `words-dollar` (not checked); after the coverage audit `words-nice`, `words-command`, `words-exec`, `words-bang`, `words-backtick`, `words-and`, `words-do`, `words-else`, `here-braces` | read words inside quotes | P1-5 |
| S1644 | escape | `test-check-gates.sh` `escape-e8`, `goals-helper-ok` (a helper of `scripts/goals.sh`, no finding) | accept any command word | P1-5 |
| S1645 | other languages | `test-check-gates.sh` `py-subprocess-jq`, `py-os-system-jq`, `py-shell-true-jq`, `mjs-spawn-jq`, `mjs-execsync-jq` | read shell sources only | P1-5 |
| S1646 | list format | `test-check-gates.sh` `base-no-reason`, `base-fixed-tool`, `base-unused` | skip the unused test | P1-5 |
| S1647 | depth | `test-check-gates.sh` `module-two-levels`; after the coverage audit `module-m` | read modules at one level | P1-5 |
| S1648 | every gate | `test-goals.sh` `base-tool-missing-lint`, `base-tool-missing-job` (a fake base tool in a copy of the list); after the coverage audit `test-pre-push.sh` `base-tool-missing`, `base-tools-list-missing` | check the list only in `--lint` | P1-5 |
| S1649 | real path | `G-REPO-GATES-NEED` 0 findings; `goal_G_REPO_RED_FIRST` holds `need_py yaml jsonschema` | drop the declaration: `need` finds it | P1-5 |
| S1650 | empty input | `test-pre-push.sh` `empty-input`, now in a repository whose goals pass, matching the message; after the coverage audit `unreadable-sha` | exit 0 with no line | P1-7 |
| S1651 | deletion | `test-pre-push.sh` `delete-ref` | check the zero sha | P1-7 |
| S1652 | escape, index | `test-pre-push.sh` `escape-e10-worktree` (violation committed, working tree fixed), `staged-fix` (violation committed, fix staged), `goals-edited` (an uncommitted `scripts/goals.sh` that passes everything) | run on the working tree or the index | P1-7 |
| S1653 | new ref, unknown base | `test-pre-push.sh` `new-branch`, `unknown-remote-sha` | use `REMOTE-SHA..` when it is unknown | P1-7 |
| S1654 | escape, forms | `test-pre-push.sh` `escape-e10-removed`; `test-check-push-range.sh` `pattern`, `pattern-upper-case`, `address`, `merge-first-parent`, `list-files-left-out`, `clean`; after the coverage audit `test-pre-push.sh` `range-checker-edited`, `range-list-edited`, `two-refs-second-bad`; `test-check-push-range.sh` `address-after-allowed`, `address-allowed-prefix`, `email-list-bad-regex` | read only the tip's tree | P1-7 |
| S1655 | messages | `test-check-push-range.sh` `message-address`, `message-co-author` (no finding) | skip the messages | P1-7 |
| S1656 | empty input | `test-check-push-range.sh` `empty-input` | exit 0 with no argument | P1-7 |
| S1657 | tag on a pushed commit | `test-pre-push.sh` `tag-at-pushed-commit` | fail when the range is empty | P1-7 |
| S1658 | cost | `test-pre-push.sh` `range-50-commits` (times the hook, fails above 10 s); after the coverage audit `range-50-commits-calls` (the goals run once per ref) | check out each commit | P1-7 |
| S1659 | list format | `test-goals.sh` `email-list-no-reason`, `email-list-partial`; after the coverage audit `email-list-bad-regex`, `email-list-bad-regex-addresses` | accept partial matches | P1-6 |
| S1660 | normal, not allowed | `test-goals.sh` `email-not-allowed`, `email-allowed`, `email-no-global-config`; the old cases of F12 changed | search for the global address | P1-6 |
| S1661 | tags | `test-goals.sh` `tagger-not-noreply`; lightweight tags give no finding (`lightweight-tag`) | read commits only | P1-6 |
| S1662 | empty input | `test-goals.sh` `email-empty-list`, `email-no-files` | pass with an empty list | P1-6 |
| S1663 | invariant | `G-GE-UNCHANGED` | change a file under `core/` | each task |
| S1664 | escapes stay closed | `G-GE-ESCAPES` | rename one `escape-e*` case | each task |
| S1665 | order | `G-GE-TEST-FIRST` | commit a checker change before its self-test change | each task |
| S1666 | plan goal commits | `G-GE-TEST-FIRST` | change a standing goal in a `Plan goals:` commit | P0-3, P2-5 |
| S1667 | cost | `G-GE-LINT-TIME` | add a `sleep 3` to a lint goal | P1-8, P2-4 |
| S1668 | existing self-tests | `G-GE-ESCAPES` (the second loop) | leave `skip personal email` in `test-goals.sh` | P1-6, P1-7 |
| S1669 | real path, schedule class | `G-GE-CI` | make `G-CORE-FUZZ` count no check | P2-2, P2-4 |
| S1670 | documents | `G-GE-DOCS` | drop one name from `CONTRIBUTING.md` | P2-1 |

Audit of the first draft (2026-12-06, an independent subagent, 12 findings, all taken): the order check of `G-GE-TEST-FIRST` (S1665, S1666); calls against data reads (S1641, F9); `G-CORE-PROPS` (S1618, F5); helpers and the other zero forms (S1616, S1619, S1620, F5); the neighbours of E5–E7 and the release workflow (S1636–S1640, D259); the pre-push details (S1652–S1658); the self-tests the rules break (S1668, F12); the schedule-class jobs (S1669, F14); the standing prefixes (S1629); the hidden command forms (S1643, S1645, §1); constant checks (§1, out of scope); the count of addresses, the tags and messages, and the §8 items that a command decides (F10, S1655, S1661, S1658, S1648).

---

## 6. Phases and tasks

Status is reported per phase and per kind of check. Example: "Phase 1: the self-tests of this plan pass locally; the lint goals pass in the hook. CI: not pushed."

Each task commits the self-test cases of its checker before the checker (D247), and records in §9 the mutation checks of its rows.

### Phase 0 — Decisions and preparation (no change to the gates)

- **P0-1** Decide D247–D259 with the user and write the decisions into this file. Done when: `G-GE-DECISIONS` gives 13, 0, 13.
- **P0-2** Start. Precondition: the user asked to start; `git status --short` is empty; `git merge-base --is-ancestor c9461a06 HEAD` exits 0. Set the tag `ge-start`. Record in §9: three runs of `scripts/goals.sh --lint` and their median (`LINT_BASE_MS`); the count of checks of each standing goal run with `--local` (and which fail for want of a tool); the 19 statements of F5 with their goals and lines; with a draft of the new `need` run outside the repository, the command words of every goal's sources that are not in the fixed list (the first draft of `scripts/base-tools.txt`) and the tools and modules of `G-REPO-RED-FIRST`'s sources; the addresses in tracked files and in commit messages with their counts (an address outside the five of D256 is reported to the user before anything else). Done when: `git tag -l ge-start` prints `ge-start`; `grep -c '^- P0-2 record:' plans/ozen-gate-escapes.md` gives 1.
- **P0-3** Goals, in a commit whose subject starts with `Plan goals:`. Turn §5.2 into `goal_G_GE_*` with `LINT_BASE_MS` from P0-2; write `scripts/plan-goals.txt`; add this plan to the list of plans in `.rulesync/rules/overview.md` with the sentence of S1625 and the prefix `G-GE-*`, remove "Every plan below has ended" from the paragraph above the list, and copy the change into the generated files by hand (as D240 of the gates repair; `G-REPO-RULESYNC` decides it in the `agents` job). Done when: `scripts/goals.sh --list` lists every `G-GE-*` of §5.2; `G-GE-DECISIONS` passes; `scripts/goals.sh --lint` exits 0.

### Phase 1 — The checks

- **P1-1** K1: the cases of S1611–S1614 in `scripts/test-goals.sh`; then `scripts/goals.sh`. Done when: `bash scripts/test-goals.sh | tail -n 1` matches `^[1-9][0-9]* cases, 0 failed$`; `scripts/goals.sh --lint` exits 0; mutations of S1611–S1614 recorded.
- **P1-2** K2: the cases of S1616–S1623; then `want_none` in `scripts/goals.sh` and the new rules of `nonempty`; then the 19 statements of F5, one goal per commit with the subject `Rewrite the zero count of GOAL` (each goal passing before and after, here with `--local` or, for the goals that need tools missing here, at the CI run of P2-2). Done when: `G-REPO-GATES-NONEMPTY` passes; the cases pass; §9 lists the 19 statements and their new forms; mutations recorded.
- **P1-3** K3: the cases of S1625–S1631; then `lists`. Done when: `G-REPO-SETUP` passes with this plan's lines in `scripts/plan-goals.txt`; the cases pass; mutations recorded.
- **P1-4** K4: the cases of S1632–S1640; then `workflows` and `lists` (S1635–S1637), an empty `scripts/workflow-exceptions.txt` with its header, and `defaults: run: shell: bash` in `ci.yml`, `agents.yml` and `release.yml` (D259). Done when: `G-REPO-SETUP` passes; the cases pass; mutations recorded.
- **P1-5** K5: the cases of S1641–S1648; then `need`, the base-tool check of `scripts/goals.sh`, `scripts/base-tools.txt` from the record of P0-2 (each line with a reason), and the declarations that `G-REPO-RED-FIRST` lacks. Done when: `G-REPO-GATES-NEED` passes; the cases pass; `scripts/goals.sh --lint` exits 0; mutations recorded.
- **P1-6** K7: the cases of S1659–S1662 in `scripts/test-goals.sh`, and the old cases of F12 changed to the new rule; then `scripts/email-allowed.txt` and `G-REPO-NOREPLY`. Done when: `G-REPO-NOREPLY` passes and its output has no `skip` line for tracked files; `bash scripts/test-goals.sh` and `bash scripts/test-pre-commit.sh` end with `<n> cases, 0 failed`; mutations recorded.
- **P1-7** K6: `scripts/test-check-push-range.sh` (with an `empty-input` case) and the cases of S1650–S1658 in `scripts/test-pre-push.sh`, whose work repository now holds the new lists and script; then `scripts/check-push-range.sh`, its line in `scripts/selftests.txt`, and `.githooks/pre-push`. Done when: `bash scripts/test-check-push-range.sh`, `bash scripts/test-pre-push.sh` and `bash scripts/test-pre-commit.sh` end with `<n> cases, 0 failed`; `G-REPO-SELFTEST-COVERAGE` passes; mutations recorded.
- **P1-8** Gate: run every `G-GE-*` that does not need CI, every lint goal and the standing goals of §5.1 that run here; record the count of checks of each standing goal again (S1615) and the lint times. Done when: `G-GE-ESCAPES`, `G-GE-TEST-FIRST`, `G-GE-UNCHANGED` and `G-GE-LINT-TIME` pass; `scripts/goals.sh --lint` exits 0.

### Phase 2 — Documents, CI and the end

- **P2-1** `CONTRIBUTING.md`: `want_none`, the three new lists, `scripts/check-push-range.sh`, the in-progress sentence, what the pre-push hook checks. Done when: `G-GE-DOCS` passes; `scripts/goals.sh --lint` exits 0.
- **P2-2** First CI runs. Ask the user before the push and before the hand start (D247); run `G-REPO-NOREPLY`; push (the new pre-push hook runs on this push, and §9 records its output); start `gh workflow run ci.yml --ref main`; read the runs and record the count of checks of each goal from the job logs (S1615). If a goal fails in CI, the task stops, and §9 records the cause and the user's answer before the next push. Done when: `G-GE-CI` passes; `git rev-parse origin/main` equals `git rev-parse HEAD`.
- **P2-3** Coverage audit: compare §9 with the S items and §5.3; judge each §8 item again; ask an independent subagent the audit question of the verifiable-plan method, with the sources of the self-tests; add tests or write the reason in §9. Done when: `G-GE-COVERAGE` gives empty and 0; §9 has a line `- Coverage audit: <k> findings, <m> taken`.
- **P2-4** Final gate: ask the user before the push; push; run every goal of §5; record in §9. Done when: `G-GE-ALL` and `G-GE-CI` pass and §9 has the record.
- **P2-5** End, in a commit whose subject starts with `Plan goals:`: remove every `goal_G_GE_*` and `LINT_BASE_MS`; leave `scripts/plan-goals.txt` with its header only; in `.rulesync/rules/overview.md`, drop the sentence of S1625 from this plan's item and put back "Every plan below has ended"; copy into the generated files; record `- Retired goals: <date>, <commit>` in §9; ask the user before the push. Done when: `grep -c '^goal_G_GE_' scripts/goals.sh` gives 0; `grep -c '^G-' scripts/plan-goals.txt` gives 0; `G-REPO-SETUP` passes; `grep -c 'Every plan below has ended' CLAUDE.md` gives 1; after the push, `scripts/goals.sh G-REPO-RULESYNC` passes (read from the `agents` run).

---

## 7. Dependencies between tasks

- P0-1 → P0-2 → P0-3 → Phase 1.
- P1-1 first: the rewritten goals of P1-2 and the new cases rely on goals failing with no checks.
- P1-2 to P1-5 change `scripts/check-gates.py` and its self-test, and P1-2 and P1-5 change `scripts/goals.sh`: they run one after another, in this order. P1-3 comes before P1-4 because both change `lists`.
- P1-6 before P1-7: the push range uses the address list.
- P1-8 after Phase 1; P2-1 after P1-8; P2-2 after P2-1 and the user's answer; P2-3, P2-4 and P2-5 last, in this order.

---

## 8. Checks handed to the user

- Each push and each hand start of a workflow — Reason a command cannot decide: a push publishes and a hand start spends CI time, which the user decides (D247).
- Whether every tool of `scripts/base-tools.txt` is present on machines the user has not used yet for the gates — Reason a command cannot decide: S1648 checks every machine that runs a gate (`--lint`, `--job` and, after the coverage audit, the pre-push hook), but no command here can list the machines the user will use later.
- Whether the five address forms of D256 are the only addresses the user wants in the repository — Reason a command cannot decide: a command can compare `scripts/email-allowed.txt` with the five forms of D256, and the pre-push hook checks a range with the list of the remote, but which addresses may be published is the user's choice.
- Whether the first run of `publish` after this plan passes — Reason a command cannot decide: the rule of K1 is checked already (`G-REPO-RELEASE-PUBLISHED`, 4 checks at P0-2), but `publish` runs only after a release, and making a release is the user's decision (the gates repair's out-of-scope item for `v0.3.0`).

---

## 9. Facts to record during the work

- P0-2: one line `- P0-2 record: <commit of ge-start>`, then the lint times and `LINT_BASE_MS`; the count of checks of each standing goal; the 19 statements of F5; the first draft of the base tools; the tools and modules of `G-REPO-RED-FIRST`'s sources; the addresses in tracked files and commit messages.
- Each task: the mutation checks, one line each: `- Mutation check: <test> — <S item>, <way to break>: <how it failed>. Restored: pass`.
- P1-2: each rewritten statement, `<goal>: <old form> → <new form>`, and where the goal passed.
- P1-8, P2-2, P2-4: the gate results; at P2-2, the output of the pre-push hook and the count of checks of each CI goal.
- P2-3: `- Coverage audit: <k> findings, <m> taken`, and each finding not taken with its reason.
- P2-5: `- Retired goals: <date>, <commit>`, then the goals removed.

---

## 10. Risks

- **R1** The command words of S1643 are read by a parser of a subset of the shell; a form it does not know (a `case` pattern, a function in a here-document) gives a false finding. Detection: the first run at P0-2 lists every command word; a false finding is fixed in the parser with a case, not allowed in the list of base tools.
- **R2** Rewriting the 19 statements of F5 changes goals that need tools missing on this machine (`G-CORE-FUZZ`, `G-VOCAB-CHECK`, `G-REPO-RULESYNC`, `G-CORE-NOFLOAT` and others). Detection: the CI run of P2-2; each rewritten goal is named in §9 with where it passed.
- **R3** `pipefail` (D259) makes a pipe that hides a failure today fail in CI. That is the purpose, but the first run of P2-2 may fail for a reason outside this plan. Mitigation: P2-2 stops and reports, as its condition says.
- **R4** `CLAUDE.md` and the other agent files are generated by `npx`, which this machine lacks; the change of P0-3 and P2-5 is copied by hand (as in the gates repair). Detection: `G-REPO-RULESYNC` in the `agents` job after each push.
- **R5** Commands built at run time and constant checks stay open (§1, out of scope). Mitigation: §1 names them with the reason; review finds them.
- **R6** `G-GE-TEST-FIRST` runs each self-test at a parent commit in a temporary worktree; a self-test that needs a tool missing here fails for that reason and looks red. Mitigation: the five self-tests of the pairs run here today (F12); a failure for a missing tool is read from the output and recorded.

### Records

- P0-2 record: 50f70dd (the tag `ge-start` set on 2026-12-06 on `50f70dd`, which contains `c9461a06` and the commit of this file; the working tree was clean).
  - This machine has `node`, `npx`, `gh`, `gcc`, `clang`, `nm`, `objdump`, `unzip` and `jq`; it lacks `cmake`, `ctest`, `swiftc`, `java`, `javac`, `emcc`, `google-chrome`, pyyaml, jsonschema and openpyxl. `build/core-gcc-release/ozen` was built by hand (`build/manual-build.sh`, untracked); the other configurations and the libraries are missing.
  - Lint times (`scripts/goals.sh --lint`, exit 0 each): 4588, 4399 and 4432 ms; median 4432 ms: `LINT_BASE_MS=4432`, and the budget of Q32 is 6432 ms.
  - Count of checks of each standing goal (86; `scripts/goals.sh --local GOAL`): every goal counts at least one check (S1615). Pass here (55): `G-REPO-NOREPLY` 2, `G-REPO-SPDX` 2, `G-REPO-NO-THIRD-PARTY` 2, `G-REPO-AGENT-SETTINGS` 4, `G-REPO-SETUP` 5, `G-REPO-NO-OLD-FORMS` 1, `G-REPO-TEST-NAMES` 2, `G-REPO-SEPARATION` 1, `G-REPO-LICENSE-TEXT` 5, `G-REPO-README-LICENSE` 3, `G-REPO-NOTICE` 6, `G-REPO-CLAUDEMD` 2, `G-DOCS-STRUCTURE` 28, `G-DOCS-LINKS` 1, `G-DOCS-ENGLISH` 1, `G-DOCS-EMPTY-PARENS` 1, `G-CORE-ARENA-ACCESS` 2, `G-CORE-NOINT128` 1, `G-CORE-DIAG-APPEND` 2, `G-CORE-DIAG-REGISTRY` 4, `G-CORE-LANG-ITEMS` 2, `G-CORE-ESTIMATES-SEPARATE` 2, `G-SAMPLE-STD-ONLY` 1, `G-TYPE-SEVERITY-TABLE` 1, `G-REND-VENDOR` 2, `G-VOCAB-FROZEN` 2, `G-REPO-NO-PLAN-DEPS` 1, `G-REPO-SELFTEST-COVERAGE` 1, `G-REPO-GATES-NONEMPTY` 1, `G-REPO-GATES-NEED` 1, `G-API-HEADER` 4, `G-API-SARIF` 1, `G-BUNDLE-STABLE` 2, `G-CORE-C23-SUBSET` 1, `G-CORE-CURRENT-SYNTAX` 4, `G-CORE-GRAMMAR` 1, `G-CORE-LIMIT-PAIRS` 1, `G-CORE-NOFLOAT` 3, `G-CORE-PROPS` 8, `G-CORE-STD-EMBED` 2, `G-DOCS-EXAMPLES` 5, `G-DOCS-REFERENCE` 7, `G-DOCS-SITE` 1, `G-EST-ORACLE` 2, `G-REND-TESTS` 6, `G-REPO-VERSION` 5, `G-SAMPLE-UNUSED` 3, `G-SCHED-CHECK` 1, `G-STD-CHECK` 1, `G-STD-PHRASES` 1, `G-STD-PREHEAT` 2, `G-STD-PROVENANCE` 2, `G-STD-STATIC` 1, `G-REPO-LINT-BUDGET` 2, `G-REPO-RULESYNC` 8. Fail here (31), each for a missing tool, module, configuration or input: `G-CORE-BUILD` 1, `G-CORE-UNIT` 1, `G-CLI-TESTS` 1, `G-REPO-TOOLS` 1, `G-REPO-RED-FIRST` 1, `G-CORE-FUZZ` 1, `G-REPO-SELFTESTS` 2 (`cmake`, `ctest`); `G-PLAT-LINUX` 3 (`swiftc`, `java`, `javac`); `G-PLAT-WASM` 1, `G-REND-BROWSER-SAFE` 1 (`google-chrome`); `G-API-ESTIMATES-LAYER` 1, `G-API-FORMATS` 1, `G-REND-OUTPUTS` 1, `G-REPO-WORKFLOWS` 1, `G-SAMPLE-CHECK` 1, `G-STD-LISTS` 1, `G-STD-SOURCES` 1 (pyyaml); `G-API-IR-INVARIANT` 1, `G-API-SCHEMA` 1 (jsonschema); `G-VOCAB-CHECK` 3 (the three modules); `G-CORE-GOLDEN` 5, `G-CORE-OOM` 3, `G-CORE-FLAGS` 4, `G-CORE-NOGLOBAL` 1, `G-CORE-PURE` 1, `G-API-EXPORTS` 1, `G-CORE-DETERMINISM` 1 (the configurations and libraries other than the hand-built program); `G-PLAT-ANDROID` 1, `G-PLAT-IOS` 1, `G-REPO-TOOLS-CI` 1 (`OZEN_ARTIFACTS`, set only in CI); `G-REPO-RELEASE-PUBLISHED` 4 (`v0.3.0` is not published, as in the gates repair).
  - Zero counts of D250, read by hand with the rule of S1620 (F5 counted 19; the rule finds 22): `wc -l` compared with 0 in 20 statements: `G-REPO-LICENSE-TEXT` "MIT placeholders"; `G-DOCS-STRUCTURE` "documents without a link from README", "documents without a title", "license file links missing", "CI jobs missing from CONTRIBUTING.md", "run lines missing"; `G-DOCS-LINKS` "dead links"; `G-SAMPLE-UNUSED` "unusedValue in samples"; `G-CORE-CURRENT-SYNTAX` "files that give SYN018"; `G-REPO-RULESYNC` "changes after generate", "untracked outputs"; `G-DOCS-REFERENCE` "fields missing in the reference"; `G-VOCAB-CHECK` "pdf in repo"; the helper `nofloat` of `G-CORE-NOFLOAT` "token files missing", "float/double tokens"; `G-REPO-VERSION` "literal ozenVersion in golden outputs", "literal SARIF tool version in golden outputs"; `G-CORE-DIAG-REGISTRY` "retired codes named in the code"; `G-CORE-DIAG-APPEND` "deleted registry lines"; `G-CORE-FUZZ` "fuzz artifacts". A `grep -c` that reads its input, compared with 0, in 2: `G-REPO-WORKFLOWS` "release: other secrets"; `G-CORE-DIAG-REGISTRY` "EST codes that are errors". The three that F5 did not count are "CI jobs missing from CONTRIBUTING.md" and the two `grep -c` statements.
  - First draft of `scripts/base-tools.txt` (the command words of every standing goal's sources, followed to any depth by a draft of the new `need` run outside the repository, that are neither builtins, functions, tracked files nor tools of the fixed list): `awk`, `basename`, `bash`, `cat`, `chmod`, `cmp`, `cp`, `curl`, `cut`, `date`, `diff`, `dirname`, `env`, `find`, `git`, `grep`, `head`, `ln`, `ls`, `mkdir`, `mktemp`, `mv`, `nproc`, `python3`, `realpath`, `rm`, `sed`, `seq`, `setsid`, `sh`, `sha256sum`, `sleep`, `sort`, `tail`, `tar`, `tee`, `timeout`, `tr`, `uname`, `wc`, `xargs`. The draft also found `ar` (in `scripts/test-check-noglobal.sh` and `scripts/test-check-pure.sh`, with `nm` and `objdump` of the fixed list) and `swift` (in `scripts/check-tools.sh`, the probe of the macOS host); both go to the fixed list, `ar` declared by `G-REPO-SELFTESTS` and `swift` an exception of `scripts/need-exceptions.txt` like `swiftc`'s neighbours. It found `proto/scripts/build-all.sh` and `proto/scripts/run-golden.sh` in `scripts/check-red-first.sh`: the branch for `proto/`, which the syntax refresh removed; nothing calls it, and P1-5 removes it. No command word outside the fixed list was found in a Python or JavaScript source but `git`.
  - Tools and modules of `G-REPO-RED-FIRST`'s sources (to any depth: `scripts/check-red-first.sh`, `scripts/build-core.sh`, `tools/vocabcheck/vocabcheck.py`, `scripts/run-golden.sh`, `tests/samples/check.py`, `scripts/run-cli-tests.sh`, `scripts/golden-entries.sh`): tools `node`, `gh` (declared), `cmake` (declared), `gcc` and `clang` (`scripts/build-core.sh`, not declared); modules `yaml` (`tools/vocabcheck/vocabcheck.py`, `tests/samples/check.py`) and `jsonschema` (`tools/vocabcheck/vocabcheck.py`), not declared.
  - Addresses: the tracked text files hold eight distinct addresses: `146819854+atsuki-seo@users.noreply.github.com` (16 times), `someone@example.invalid` (5), `t@example.org` (4), `test@example.invalid` (3), `noreply@github.com` (3), `me@example.org` (3), `someone@example.org` (2) and `noreply@anthropic.com` (2, in this plan). The commit messages of `git log --all` hold one, `noreply@anthropic.com` (1656 times). Of 29 tags, one (`proto-final`) is annotated, with the noreply address as tagger. Every address is one of the five forms of D256; none is reported.
- P1-1 (2026-12-06): the cases of S1611-S1614 committed in `8e11727` and failing there (`test-goals: 118 cases, 4 failed`), before `scripts/goals.sh`; with it, `118 cases, 0 failed` and `scripts/goals.sh --lint` exits 0.
- Mutation check: sh/test-goals.sh — S1611, print `pass` when `checks` is 0: `escape-e1`, `only-skips`, `summary-no-checks` and `results-no-checks` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1612, count `skip` as a check: `only-skips` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1613, keep the old test in the `--summary` branch: `summary-no-checks` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1614, write `pass` to the results file for 0 checks: `results-no-checks` failed. Restored: pass
- P1-2 (2026-12-06): the cases of S1616-S1623 committed in `adabb07` and failing there (`test-goals: 123 cases, 5 failed`; `test-check-gates: 82 cases, 14 failed`), before `scripts/goals.sh` (`want_none`, `af61706`) and `scripts/check-gates.py` (`fc7e4c5`). The 22 statements were rewritten between them, one goal per commit (`f7d373e` to `b9d5147`), so that the lint passed at each commit; `nonempty` of `fc7e4c5`, run on the `scripts/goals.sh` of `ge-start`, finds exactly the 22 (`nonempty: 86 goals, 22 findings`), and on `HEAD` 0. With the checker: `test-check-gates: 82 cases, 0 failed`, `test-goals: 123 cases, 0 failed`, `scripts/goals.sh --lint` exits 0.
- Difference from the plan (P1-2): F5 counts 19 statements; the rule of S1620 finds 22, the three more being "CI jobs missing from CONTRIBUTING.md" of `G-DOCS-STRUCTURE` (a loop with `case` patterns, which the old statement splitter cut short) and the two `grep -c` of a pipe (`G-REPO-WORKFLOWS` "release: other secrets", `G-CORE-DIAG-REGISTRY` "EST codes that are errors"). All 22 were rewritten, as D250 wants no exception list. The two old cases of `git grep | wc -l` in `scripts/test-check-gates.sh` changed with the rule: `bare-grep-count` wants the new message, and the loop that counts names found by `git grep -q` (`grep-in-loop-not-counted`) is now a finding (`grep-in-loop-counted`).
- Rewritten statements (P1-2), each `<goal>: <old form> → <new form>`, and where the goal passed after the change:
  - `G-REPO-LICENSE-TEXT` "MIT placeholders": `want_eq 0 "$(grep -E … LICENSE-MIT | wc -l)"` → `want_grep0 -nE … -- LICENSE-MIT` (the fixture of `scripts/test-goals.sh` now tracks its license files). Here.
  - `G-DOCS-STRUCTURE` "documents without a link from README", "documents without a title", "license file links missing", "CI jobs missing from CONTRIBUTING.md", "run lines missing": `want_eq 0 "$(… | wc -l)"` → `want_none` with the 9 documents, the 9 documents, the 4 license files, the 12 jobs of `ci/jobs.txt` and the 3 run lines (now a variable instead of a here-document). Here.
  - `G-DOCS-LINKS` "dead links": → `want_none` with the 81 links read from the documents. Here; a dead link added to `README.md` by hand gave `FAIL  dead links: 1 of 82`.
  - `G-SAMPLE-UNUSED` "unusedValue in samples": → `want_none` with the 11 results read. Here.
  - `G-CORE-CURRENT-SYNTAX` "files that give SYN018": → `want_none` with the 1325 files checked. Here.
  - `G-REPO-RULESYNC` "changes after generate", "untracked outputs": → `want_none` with the 9 outputs of `scripts/agent-outputs.txt`. Here.
  - `G-DOCS-REFERENCE` "fields missing in the reference": → `want_none` with the 49 fields printed. Here.
  - `G-VOCAB-CHECK` "pdf in repo": → `want_none` with the number of tracked files. In CI (P2-2): the goal needs the three modules.
  - `G-CORE-NOFLOAT` (helper `nofloat`) "token files missing", "float/double tokens": → `want_none` with the 40 header files after the globs are expanded, and the 40 that exist. Here.
  - `G-REPO-VERSION` "literal ozenVersion in golden outputs", "literal SARIF tool version in golden outputs": `grep -rlE … tests/golden | wc -l` → `want_grep0 -lE … -- tests/golden`. Here.
  - `G-CORE-DIAG-REGISTRY` "EST codes that are errors": `grep -E … | grep -cvE …` → `want_grep0 -nE -e … --and --not -e … -- core/src/diag_codes.def` (an `ERROR` written into the two EST lines by hand gave `2 matches`); "retired codes named in the code": → `want_none` with the 9 retired codes. Here.
  - `G-CORE-DIAG-APPEND` "deleted registry lines": → `want_none` with the 46 commits of the registry. Here.
  - `G-CORE-FUZZ` "fuzz artifacts": → `want_none` with the fuzz targets that reported. In the hand run of CI (P2-2): the goal needs `cmake`.
  - `G-REPO-WORKFLOWS` "release: other secrets": `grep -oiE … | grep -vc …` → `want_grep0 -niP 'secrets(?!(?-i:\.GITHUB_TOKEN)\b)(…)' -- release.yml`. In CI (P2-2): the goal needs pyyaml; the pattern alone was tried here on `secrets.GITHUB_TOKEN` (no match), `secrets.github_token`, `secrets.NPM`, `secrets["X"]` and `secrets.GITHUB_TOKENX` (a match each).
- Mutation check: sh/test-check-gates.sh — S1616, read the bodies only: `helper-wc` and `helper-wraps-want-re` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1617, accept any double-quoted word as a literal: `escape-e2`, `pattern-unquoted` and `pattern-expansion-hides-count` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1618, treat any `$` as an expansion (also in single quotes): `literal-with-anchor` and `version-not-a-count` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1619, read only direct calls (no helpers): `helper-wraps-want-re` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1620, look only for a `wc -l` after a `grep`: `wc-find`, `wc-variable`, `zero-quoted`, `zero-swapped` and `helper-wc` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1621, print another text: `want-none-pass` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1622, treat an empty or non-numeric count as examined: `want-none-examined-empty` and `want-none-examined-text` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1623, compare `FOUND` with `EXAMINED`: `want-none-found` failed. Restored: pass
- P1-3 (2026-12-06): the cases of S1625-S1631 committed in `3e3d2c0` and failing there (`test-check-gates: 92 cases, 9 failed`), with one line of `scripts/plan-deps-exceptions.txt` for the ended plan `plans/q.md` of the fixture, before `scripts/check-gates.py` (`af78aa6d`). With it: `92 cases, 0 failed`; `lists: 95 goals, 0 findings` with the nine `G-GE-*` lines of `scripts/plan-goals.txt`; E4 tried on a worktree of `HEAD` (`G-CORE-NOINT128` moved under `plans/ozen-roadmap.md`) gives `G-CORE-NOINT128: plan plans/ozen-roadmap.md is not in progress`. The pre-commit hook refused the first version of the checker: its pattern of a plan item held the path of the plans folder, which `G-REPO-NO-PLAN-DEPS` found; the pattern is now built from `PLAN_PATH`.
- Mutation check: sh/test-check-gates.sh — S1625, require another sentence: `plan-in-progress` (and the baseline) failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1626, accept any tracked plan file: `escape-e4` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1627, skip the prefix test: `plan-wrong-prefix` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1628, take the first of several prefixes: `plan-two-prefixes` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1629, allow any prefix: `escape-e4-standing-prefix` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1630, drop the test of the sentence when a plan is in progress: `ended-and-in-progress` failed; when none is: `none-and-not-ended` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1631, pass when the overview is missing: `no-overview` failed. Restored: pass
- P1-4 (2026-12-06): the cases of S1632-S1640 committed in `991c7a5` and failing there (`test-check-gates: 121 cases, 20 failed`); `b6e4c4a` empties `release.yml` too in `empty-input-workflows`, since `workflows` now reads every workflow; `8ef9c5a` adds `defaults: run: shell: bash` to `ci.yml`, `agents.yml` and `release.yml` (D259); then `scripts/check-gates.py` and an empty `scripts/workflow-exceptions.txt` (`69ee066`). With them: `121 cases, 0 failed`; `workflows: 16 jobs, 0 findings` (`pages.yml` is read as well); `lists: 95 goals, 0 findings`. On a worktree of `HEAD`: E5 (`|| true` after the goals call of `linux`) gives `ci.yml: linux: swallows a failure: run: bash scripts/goals.sh --job linux || true`; E6 (`continue-on-error: true` on the goals step of `checks`) gives `ci.yml: checks: continue-on-error: true`; E7 (the goals call of `wasm` moved into a comment) gives `wasm: no step runs scripts/goals.sh --job wasm`.
- Mutation check: sh/test-check-gates.sh — S1632, read `ci.yml` and `agents.yml` only: `release-read` and `other-workflow-read` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1633, accept any value: `escape-e6`, `continue-on-error-step` and `continue-on-error-job` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1634, match `|| true` only: `or-colon`, `or-exit-0`, `or-echo`, `set-plus-e` and `set-plus-pipefail` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1635, read comments: `comment-true` and `escape-e7` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1636, accept any line that holds the call: `goals-list-flag`, `goals-echo`, `goals-pipe` and `selftests-echo` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1637, ignore `if:`: `goals-if-false` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1638, read the default of the first workflow only: `no-shell-default` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1639, ignore the reason field: `workflow-exception-no-reason` failed; drop the finding of an unused line: `workflow-exception-unused` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1640, apply the clean-tree, `actions: read` and `GH_TOKEN` rules to every workflow: `release-no-clean-tree`, `release-no-gh-token` (and the baseline) failed; list the jobs of every workflow: `release-jobs-not-listed` failed. Restored: pass
- P1-5 (2026-12-06): `scripts/base-tools.txt` with the 41 tools of the first draft, each with a reason (`f0a2a50`); the `proto/` branch of `scripts/check-red-first.sh` removed (`28e826a`); the cases of S1641-S1648 in `scripts/test-check-gates.sh` and `scripts/test-goals.sh`, with `scripts/test-pre-commit.sh` copying the list, committed in `ec5a548` and failing there (`test-check-gates: 146 cases, 20 failed`, `test-goals: 127 cases, 3 failed`); then `scripts/goals.sh` (`12bbb22`: the base-tool check, `need … gcc clang` and `need_py yaml jsonschema` in `G-REPO-RED-FIRST`, `need … ar` in `G-REPO-SELFTESTS`) and `scripts/check-gates.py` with `scripts/need-exceptions.txt` (`ca5a41f`). With them: `146 cases, 0 failed`, `127 cases, 0 failed`; `need: 86 goals, 0 findings`; `scripts/goals.sh --lint` exits 0. Without the `need_py` line, `need` gives `G-REPO-RED-FIRST: imports jsonschema without need_py (tools/vocabcheck/vocabcheck.py)` and the same for `yaml` (F9); E8 (`jq` in `G-CORE-NOINT128`) gives `G-CORE-NOINT128: uses jq, neither a base tool nor a declared tool (scripts/goals.sh)`. Differences from the plan:
  - A command word under `build/` (`build/core-gcc-release/ozen`, `build/core-gcc-debug-san/ozen_oom_test`) is a built program, like `$OZ` in §1, and is not checked.
  - `scripts/goals.sh` reads the list next to itself, so a copy of `goals.sh` takes a copy of the list; a missing list fails as well (`need: DIR/base-tools.txt missing`, case `base-tools-missing`). Running single goals does not check the list (case `base-tool-missing-goal`).
  - `G-REPO-SELFTESTS` no longer reaches `scripts/check-tools.sh`: `scripts/test-check-tools.sh` runs it through `$checker`, a command built at run time (§1). Its `java` exception went stale and is removed, and it needs no `swift` exception; the reasons of its `emcc`, `xcodebuild` and `google-chrome` exceptions now name `scripts/test-setup.sh` and `scripts/test-check-gates.sh`. `swift` is an exception of `G-REPO-TOOLS` (the probe) and of `G-PLAT-IOS` and `G-PLAT-LINUX` (the labels `"swift"` and `"swift macos"`).
  - The fixture `scripts/goals.sh` of `scripts/test-check-gates.sh` defines stubs of `want_re`, `want_eq`, `want_ok`, `need` and `need_py`, the helpers its goals call.
- Mutation check: sh/test-check-gates.sh — S1641, count every mention of a path: `path-read-as-data` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1642 and S1647, stop at one level: `three-levels`, `here-relative` and `module-two-levels` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1643, read words inside quotes: `words-quoted`, `words-heredoc`, `words-dollar`, `goals-helper-ok`, `path-read-as-data` (and the baseline) failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1644, accept any command word: `escape-e8`, the seven `words-*` cases that expect a finding and the five Python and JavaScript cases failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1645, read shell sources only: the three `py-*` cases failed; read no JavaScript call: `mjs-spawn-jq` and `mjs-execsync-jq` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — S1646, skip the unused test: `base-unused` failed; accept a line without a reason: `base-no-reason` failed; accept a fixed tool: `base-fixed-tool` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1648, check the list only in `--lint`: `base-tool-missing-job` failed; pass when the list is missing: `base-tools-missing` failed. Restored: pass
- P1-6 (2026-12-06): `scripts/email-allowed.txt` with the five forms of D256 (`f55a4b7`); the cases of S1659-S1662 in `scripts/test-goals.sh`, with the old cases of F12 changed and the work repositories of `scripts/test-pre-commit.sh` and `scripts/test-pre-push.sh` copying the list, committed in `a9e6eae` and failing there (`test-goals: 136 cases, 12 failed`); then `G-REPO-NOREPLY` (`29ddb65`). With it: `136 cases, 0 failed`; `pre-commit: 10 cases, 0 failed`; `pre-push: 4 cases, 0 failed`; `G-REPO-NOREPLY` passes with 7 checks and no `skip` line on this machine (`addresses in tracked files: 52 found, all allowed`). The address that no line allows is built at run time in `scripts/test-goals.sh`, so the file holds no such address. The case `email-no-list` (no list at all) joins `email-empty-list` for S1662.
- Mutation check: sh/test-goals.sh — S1659, accept partial matches: `email-list-partial` failed; ignore the reason: `email-list-no-reason` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1660, search for the global address as before: `noreply-global-is-noreply` and `email-no-global-config` failed; drop the check of the addresses: `email-not-allowed` and `email-list-partial` failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1661, read commits only: `tagger-not-noreply` (and `lightweight-tag`, which looks for the check's line) failed. Restored: pass
- Mutation check: sh/test-goals.sh — S1662, pass with an empty list: `email-empty-list` and `email-no-list` failed; pass with no tracked files: `email-no-files` failed. Restored: pass
- P1-7 (2026-12-06): `scripts/test-check-push-range.sh` (with `empty-input`) and the cases of S1650-S1658 in `scripts/test-pre-push.sh`, whose work repository now holds `scripts/email-allowed.txt` and `scripts/check-push-range.sh`, committed in `e3eba48` and failing there; then `scripts/check-push-range.sh` with its line in `scripts/selftests.txt` (`a876b52`) and `.githooks/pre-push` (`1ce51f8`). The old hook gives `pre-push: 16 cases, 10 failed`. A dry run of the hook on this repository's range (`origin/main..HEAD`, 45 commits) found 6 addresses: `awk -v` read `\.` of the address pattern as any character, so an allowed address followed by a word was read as a longer one. The case `address-in-text` (`50bd312`, failing) and the fix (`f31f87a`, a bracket expression for the dot) followed. With them: `test-check-push-range: 15 cases, 0 failed`; `pre-push: 16 cases, 0 failed`; `pre-commit: 10 cases, 0 failed`; `selftests: 66 scripts, 0 without test, 0 without empty-input, 0 failed` (`--no-run`); the dry run of the hook on `origin/main..HEAD` (47 commits, 1986 added lines) gives 0 findings in 0.6 s. Differences from the plan:
  - `scripts/check-push-range.sh` fails on an empty range too (`push-range: 0 commits, …`, case `empty-range`), like every check on empty input; the hook does not call it for a range without commits (S1657).
  - `scripts/check-push-range.sh` reads the two lists next to itself, and the hook runs the copy of the pushed tip.
  - The cases `old-line-pushed`, `new-pattern-worktree-fix`, `staged-fix` and `goals-edited` add a pattern to `scripts/rc-third-party.txt` that a line of an earlier push matches: only the tip shows it, so they fail when the hook reads the working tree or the index even though the range is checked too. `escape-e10-worktree` is E10 itself, which the range also finds.
- Mutation check: sh/test-pre-push.sh — S1650, exit 0 with no line: `empty-input` failed. Restored: pass
- Mutation check: sh/test-pre-push.sh — S1651, check the zero sha: `delete-ref` failed. Restored: pass
- Mutation check: sh/test-pre-push.sh — S1652, run the goals of the working tree: `new-pattern-worktree-fix`, `staged-fix` and `goals-edited` (and three more) failed; run them on a checkout of the index: `staged-fix` (and three more) failed. Restored: pass
- Mutation check: sh/test-pre-push.sh — S1653, use `REMOTE-SHA..` when it is unknown: `unknown-remote-sha` failed. Restored: pass
- Mutation check: sh/test-pre-push.sh — S1654, read only the tip's tree: `escape-e10-removed`, `new-branch` and `unknown-remote-sha` failed. sh/test-check-push-range.sh — no diff of merges: `merge-first-parent` failed; match with case: `pattern-upper-case` failed; keep the two lists: `list-files-left-out` failed. Restored: pass
- Mutation check: sh/test-check-push-range.sh — S1655, skip the messages: `message-address` failed. Restored: pass
- Mutation check: sh/test-check-push-range.sh — S1656, exit 0 with no argument: `empty-input` failed. Restored: pass
- Mutation check: sh/test-pre-push.sh — S1657, call the range check on an empty range: `tag-at-pushed-commit` failed. Restored: pass
- Mutation check: sh/test-pre-push.sh — S1658, check out each commit of the range and run the two goals there: no case failed, since the work repository holds six files and 50 such runs stay under 10 s. On this repository the same hook took 26043 ms for `HEAD~50..HEAD`, against 601 ms for the hook as committed; the bound of S1658 is checked on this machine by that run, not by the self-test.
- P1-8 gate (2026-12-06, at `8a7fd8a`): `G-GE-DECISIONS` 3 checks, `G-GE-ESCAPES` 15, `G-GE-UNCHANGED` 1, `G-GE-LINT-TIME` 1, `G-GE-TEST-FIRST` 2 (11 checker changes since `ge-start`, none out of order) and `G-GE-DOCS` 6 (after P2-1) pass; `scripts/goals.sh --lint` exits 0; `G-REPO-SETUP` 5, `G-REPO-GATES-NONEMPTY` 1, `G-REPO-GATES-NEED` 1 and `G-REPO-NOREPLY` 7 pass with `--local`.
  - Lint times: 4648, 4535 and 4522 ms; median 4535 ms, within the budget of 6432 ms (Q32).
  - Count of checks of each standing goal (86, `--local`): every goal counts at least one check (S1615). The same 55 pass and the same 31 fail for the same missing tools, modules, configurations and inputs as at P0-2, with the same counts, but for `G-REPO-NOREPLY`, now 7 (the tags, the tracked files, the list, its lines and the addresses).
- Coverage audit: 20 findings, 20 taken (9 and 18 in part)
  - The S items and the rows of §5.3 agree; each item of §8 was judged again. An independent subagent read the plan, the checkers and the self-tests, made 33 mutations of its own and tried each escape in a scratch repository. Its 20 findings, with the commits that took them:
  - 1 (folded and continued `run:` values pass unread), 2 (other lines of the run text of a call undo it), 3 (`shell:` of a step or a job drops `-e` and pipefail) and 5 (a workflow indented otherwise is not read): cases in `2bc6ac3`, failing there; `run_texts` folds the values as YAML does, a call must be the last line of its run text with no `exit`, `trap`, `return`, compound command or continued line around it, a `shell:` other than `bash` is a finding, and a workflow or a step that cannot be read is a finding (`3c30f6c`).
  - 14 (the job and the text of a workflow exception) and 16 (a `#` in quotes): cases in `2bc6ac3`, passing already.
  - 8 (an expansion before the count), 9 (`wc -l | tr`, `want_re '^0$'`), 10 (`.`, `source`, `bash <`), 11 (the forms of S1643 with no case), 15 (the lint side of E4) and 18 (`python3 -m`, `.yaml`, `set +o errexit`, `grep -e`): cases in `fc5ec94` and `2bc6ac3`, failing there where the checker missed them; `need` follows sourced scripts and `nonempty` skips `tr`, `sed` and `xargs` after a count, finds `want_re` with `^0$`, and finds a variable assigned a `[0-9]` class before the first count (`25ae205`).
  - 4 (a list line that is no regular expression stops the address checks): cases in `b782c61` and `d13ba9b`, failing there; `G-REPO-NOREPLY` (`7eb9e93`) and `scripts/check-push-range.sh` (`43df46e`) check each line and fail when the match fails. 12 (only the first address of a line, unanchored matches): cases in `d13ba9b`, passing already.
  - 6 (a push weakens its own range check or list), 7 (the cost of S1658 had no case), 13 (several refs) and 17 (the pre-push gate did not check the base tools): cases in `b1b0470`, failing there; the hook checks the base tools of the pushed tree and checks a range on top of a known remote commit with the `check-push-range.sh` and lists of that commit (`f63c40e`). The case `range-50-commits-calls` counts the calls of the pushed `scripts/goals.sh`: one per ref.
  - 19 (§8 holds parts a command decides): §8 narrowed (`a9d8871`); the pre-push hook now uses the remote's list, so a push cannot allow its own address.
  - 20 (`G-GE-TEST-FIRST` skips what a Rewrite commit changes, and takes a failed worktree for a failing self-test): the §5 block (`74932ad`) and `Plan goals:` (`62aa9be`); a Rewrite commit may change only `scripts/goals.sh` and `scripts/test-goals.sh`, and a parent that cannot be checked out is a finding.
  - Not taken, part of 9: `want_eq "X" "" "$(grep -rl … DIR)"` passes when DIR is missing. K2 and S1616-S1623 cover counts compared with 0; an empty list is a text, and telling an empty list from a missing input needs each goal's input, so the 10 such statements of `scripts/goals.sh` are left for a later plan.
  - Not taken, part of 18: `G-REPO-NOREPLY` without `-I` reads binary files too, which can only add findings, so it hides no address. A failed `read-tree` in the hook that is not counted still fails the ref, since the empty tree has no `scripts/base-tools.txt`.
- Mutation check: sh/test-check-gates.sh — audit 1, keep plain continuations unread: `goals-plain-continuation` and `or-true-continuation` failed; join no lines: `goals-folded-list` (and the two above) failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — audit 2, accept a call that is not the last line: `goals-in-if` failed; ignore the other lines: `goals-after-exit`, `goals-after-or` and `goals-after-trap` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — audit 3, ignore `shell:`: `step-shell-override` and `job-shell-override` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — audit 5, ignore a `jobs:` with no job read: `other-workflow-indent-4` failed; ignore the lines in no step: `steps-not-indented` failed. Restored: pass
- Mutation check: sh/test-check-gates.sh — audit 8, ignore the expansions before the count: `pattern-expansion-before-count` failed. Audit 9, no filters after a count: `wc-tr` failed; ignore `want_re` with 0: `want-re-zero` failed. Audit 10, drop `.` and `source`: `sourced-dot` and `sourced-source` failed; drop `bash <`: `sourced-stdin` failed. Restored: pass
- Mutation check: sh/test-goals.sh — audit 4, accept a line that is no regular expression: `email-list-bad-regex` failed; ignore a failed match: `email-list-bad-regex-addresses` failed. Restored: pass
- Mutation check: sh/test-check-push-range.sh — audit 4, accept a broken list: `email-list-bad-regex` failed. Audit 12, read the first address of a line: `address-after-allowed` failed; match unanchored: `address-allowed-prefix` failed. Restored: pass
- Mutation check: sh/test-pre-push.sh — audit 6, check the range with the pushed checker: `range-checker-edited`, `range-list-edited` (and three more after the push that went through) failed. Audit 7, run the goals twice: `range-50-commits-calls` failed. Audit 13, check the first ref only: `two-refs-second-bad` failed. Audit 17, skip the base tools: `base-tool-missing` failed; pass without the list: `base-tools-list-missing` failed. Restored: pass
- P2-2 (2026-12-06): the user agreed to the push and the hand start. `G-REPO-NOREPLY` passed (7 checks, 60 addresses, all allowed); the push of `50f70dd..5722689` ran the new pre-push hook: `G-REPO-NOREPLY` pass (7 checks), `G-REPO-NO-THIRD-PARTY` pass (2 checks), `push-range: 65 commits, 2441 added lines, 0 findings`. The `ci` and `agents` runs of the push passed; the hand-started `ci` run (47618445190) failed.
  - Cause: the `defaults: run: shell: bash` of P1-4 (`8ef9c5a`) turns on pipefail, and two setup pipelines end on a broken pipe: `yes | "$sdk" --licenses` (android, exit 1) and `xcodebuild -version | head -n 1` (ios, exit 134). The jobs of a push do not run them. `tools` then failed in `G-REPO-TOOLS-CI` (`jobs that ran without tools-*: got 'android ios '`).
  - The user's answer: fix the two lines, push and start `ci` by hand again. The licenses read `yes` through a process substitution and the version is read with `sed -n 1p`; no other pipeline of the workflows ends in `head`, `grep -q` or `yes`.
  - Second hand start (47635538623, at `f2eac4b`): `ios` and `tools` passed; `android` failed in `Start the emulator` for the same cause: while the device was not up, `adb shell getprop sys.boot_completed | tr -d '\r'` failed under pipefail and `-e` ended the step. The user's answer: fix it, push and start `ci` by hand again. The loop tests the status of adb in an `if` and strips the carriage return itself, and `avdmanager` reads its answer from a here-string.
  - Third hand start (47640552460, at `0dd4d8e`): every job passed, with the `ci` (47640553257) and `agents` (47640553218) runs of the push; `G-GE-CI` passes (3 checks) and `origin/main` is `0dd4d8e`. The pre-push hook of the two later pushes checked the ranges with the `check-push-range.sh` of the remote: `2 commits, 5 added lines, 0 findings` and `2 commits, 7 added lines, 0 findings`.
  - Count of checks of each goal in the job logs of these runs (S1615): 85 goals, each passing with at least one check and with the same count in the push and the hand start; `G-REPO-RELEASE-PUBLISHED` runs only in a release. By job: agents: `G-CORE-ARENA-ACCESS` 2, `G-CORE-DIAG-APPEND` 2, `G-CORE-DIAG-REGISTRY` 4, `G-CORE-ESTIMATES-SEPARATE` 2, `G-CORE-LANG-ITEMS` 2, `G-CORE-NOINT128` 1, `G-DOCS-EMPTY-PARENS` 1, `G-DOCS-ENGLISH` 1, `G-DOCS-LINKS` 1, `G-DOCS-STRUCTURE` 28, `G-REND-VENDOR` 2, `G-REPO-AGENT-SETTINGS` 4, `G-REPO-CLAUDEMD` 2, `G-REPO-GATES-NEED` 1, `G-REPO-GATES-NONEMPTY` 1, `G-REPO-LICENSE-TEXT` 5, `G-REPO-LINT-BUDGET` 2, `G-REPO-NO-OLD-FORMS` 1, `G-REPO-NO-PLAN-DEPS` 1, `G-REPO-NO-THIRD-PARTY` 2, `G-REPO-NOREPLY` 6, `G-REPO-NOTICE` 6, `G-REPO-README-LICENSE` 3, `G-REPO-RULESYNC` 8, `G-REPO-SELFTEST-COVERAGE` 1, `G-REPO-SEPARATION` 1, `G-REPO-SETUP` 5, `G-REPO-SPDX` 2, `G-REPO-TEST-NAMES` 2, `G-SAMPLE-STD-ONLY` 1, `G-TYPE-SEVERITY-TABLE` 1, `G-VOCAB-FROZEN` 2; checks: `G-API-ESTIMATES-LAYER` 4, `G-API-FORMATS` 2, `G-API-HEADER` 4, `G-API-IR-INVARIANT` 2, `G-API-SARIF` 1, `G-API-SCHEMA` 4, `G-BUNDLE-STABLE` 2, `G-CORE-C23-SUBSET` 1, `G-CORE-CURRENT-SYNTAX` 4, `G-CORE-GRAMMAR` 1, `G-CORE-LIMIT-PAIRS` 1, `G-CORE-NOFLOAT` 3, `G-CORE-PROPS` 8, `G-CORE-STD-EMBED` 2, `G-DOCS-EXAMPLES` 5, `G-DOCS-REFERENCE` 7, `G-DOCS-SITE` 1, `G-EST-ORACLE` 2, `G-REND-OUTPUTS` 3, `G-REND-TESTS` 6, `G-REPO-RED-FIRST` 1, `G-REPO-SELFTESTS` 1, `G-REPO-VERSION` 5, `G-REPO-WORKFLOWS` 13, `G-SAMPLE-CHECK` 1, `G-SAMPLE-UNUSED` 3, `G-SCHED-CHECK` 1, `G-STD-CHECK` 1, `G-STD-LISTS` 1, `G-STD-PHRASES` 1, `G-STD-PREHEAT` 2, `G-STD-PROVENANCE` 2, `G-STD-SOURCES` 2, `G-STD-STATIC` 1, `G-VOCAB-CHECK` 9; linux: `G-API-EXPORTS` 1, `G-CLI-TESTS` 1, `G-CORE-BUILD` 2, `G-CORE-FLAGS` 4, `G-CORE-GOLDEN` 5, `G-CORE-NOGLOBAL` 1, `G-CORE-OOM` 3, `G-CORE-PURE` 1, `G-CORE-UNIT` 5, `G-PLAT-LINUX` 3, `G-REPO-TOOLS` 2; wasm: `G-PLAT-WASM` 4, `G-REND-BROWSER-SAFE` 2; fuzz: `G-CORE-FUZZ` 4; determinism: `G-CORE-DETERMINISM` 1; platforms: `G-PLAT-ANDROID` 3, `G-PLAT-IOS` 4; tools: `G-REPO-TOOLS-CI` 3. `G-REPO-NOREPLY` counts 6 in Actions, which skips the local `user.email`.
- P2-4 final gate (2026-12-06, at `b3dbe30`): every goal of §5 passes with `--local`: `G-GE-DECISIONS` 3 checks, `G-GE-COVERAGE` 4, `G-GE-ESCAPES` 15, `G-GE-TEST-FIRST` 2 (16 checker changes since `ge-start`, none out of order), `G-GE-UNCHANGED` 1, `G-GE-LINT-TIME` 1 (median 4703 ms, within 6432 ms), `G-GE-DOCS` 6, `G-GE-CI` 3 and `G-GE-ALL` 2 (`scripts/goals.sh --lint`, and `G-REPO-SETUP`, `G-REPO-GATES-NONEMPTY`, `G-REPO-GATES-NEED` and `G-REPO-NOREPLY` with `--local`). The user is asked before the push of this record.
- Retired goals: 2026-12-06, `190e2f3` (every `goal_G_GE_*` and `LINT_BASE_MS` removed; `scripts/plan-goals.txt` keeps its header only; the agent rules say again that every plan has ended). No goal of this plan keeps a lasting rule of its own: the rules it checked stay in the standing goals and in `scripts/check-gates.py`, `scripts/check-push-range.sh` and `.githooks/pre-push`, each with its self-test.
