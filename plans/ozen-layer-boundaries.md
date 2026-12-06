# Plan for the layer boundaries and the tables

- Created: 2026-12-06
- Source: none (no upstream code). The starting point is the fourth revision of a review of the repository, made on 2026-12-06 outside this repository while the gate escapes plan ran, and checked again at `699f76f9`, the commit that ended it. Its records (an output comparison of every input and path, a prototype of the layer check, a trial of the X macros and the table checks) are cited here as "review r4"; the third revision, at `d32bc9d6`, as "review r3".
- Target: this repository (`atsuki-seo/Ozen`), `main`. The facts in §3 were read at `699f76f9`; the product files (`core/`, `cli/`, `stdlib/`, `estimates/`, `reference/`, `docs/`, `tests/`, `bindings/`, `renderers/`, `schemas/`) are the same as at `d32bc9d6`, where review r4 ran its trials.
- Rules: `CLAUDE.md` (work on `main`, committed files in English, `G-REPO-NOREPLY` before every push, the pre-commit hook runs the lint goals, the goals of a plan are retired when it ends). Every earlier plan has ended; the lint goals of `scripts/lint.txt` and the standing goals of `ci/goals.txt` are prerequisite goals of this plan (§5.1).

## 0. How to read this plan

- This plan follows the gate escapes plan and continues its numbers. Design decisions start at **D260** and spec items at **S1671** (the gate escapes plan ends at D259 and S1670).
- Every completion condition is a command whose result decides pass or fail. Checks by people are not tasks; they go to the hand-over list in §8.
- Completion conditions refer to the prerequisite goals of §5.1, to the standing goals this plan adds or changes (§5.1), and to the `G-LB-*` goals defined in §5.2. The code block in §5.2 holds the authoritative commands of the `G-LB-*` goals.
- The order of the plans and the questions Q20, Q21, Q24–Q26 and Q32–Q38 of the review were decided by the user before this plan was written ("all as recommended", 2026-12-05 and 2026-12-06). They are facts of §1, not decisions of §2.
- D260–D276 were decided as recommended, all at once, without asking each one (the user, 2026-12-06).
- An independent audit of the first draft (30 findings, all taken, three of them in part; §5.3, end) rewrote §4 and §5.2.
- "Today" in §3 and in the examples means the state at `699f76f9`.
- Each checkable claim in §4 has a spec item ID. The coverage table in §5.3 assigns each S item a test, a goal, or a hand-over in §8 with its reason.
- Words used in this plan:
  - **layer**: one of seven ranks of the source files of `core/src`, `cli/src` and `core/include`, from left to right: **base**, **check**, **analysis**, **schedule**, **output**, **driver**, **entry** (§4.4). A file may use what its own layer and the layers to its left define.
  - **edge**: an `#include` of a file, or a use of a name with external linkage that another file defines (a call, a reference to its address or a read of its data), in a function body or a macro body.
  - **layer exception**: a line of `scripts/layer-exceptions.txt` that allows one finding of the layer check, with the plan that removes it and a reason.
  - **context**: one input with its arguments, the output options removed (§4.1). It is written as the path of the input from the top of the repository, followed by its arguments.
  - **path**: one way of asking the program for output: a command with its output options (§4.1).
  - **baseline program**: the `ozen` program built from the tag `lb-start`.
  - **the comparison**: `scripts/compare-outputs.py` run on the baseline program and the program built from `HEAD` (§4.1).

---

## 1. Purpose and scope

**Purpose**: Make each layer of the compiler a set of files, so that the direction of the layers (check → analysis → schedule → output, criterion U4 of the review) can be checked with a command at commit time, and keep each fact in one table (criterion U3), without changing any output. The plan first builds the net that proves "no output changed" (the comparison and the goldens of the thin paths), closes three holes of the gates found on the way, adds the layer check and the table checks, and then moves the code: the diagnostics of the output, the shared types, the driver, the schedule, the writers, the policy of the schedule, the calls of the estimates and the fields of the estimates.

### In scope

- **L1** The comparison: `scripts/build-plain.sh` and `scripts/compare-outputs.py` with their self-test, run by the plan goal `G-LB-SAME` after each task (Q33, Q34).
- **L2** Goldens for the paths that today's goldens cover thinly (§3, F5).
- **L3** The gate holes: `G-TYPE-SEVERITY-TABLE` checks the codes of the std checks (F13); `G-CORE-LANG-ITEMS` reads the `.def` files (F14); `G-CORE-ESTIMATES-SEPARATE` takes the plans `B`, `C1`, `C2`, finds words next to `_` and skips the files of the analysis (F15).
- **L4** The layer check: `scripts/layers.txt`, `scripts/layer-exceptions.txt`, `scripts/check-layers.py` and the standing goal `G-CORE-LAYERS` (lint).
- **L5** The two moves that remove edges by themselves: `ozni_decl_word` to `parse.c`, `ozni_default_limits` to `ctx.c` (F6).
- **L6** The tables: `builtins.def`, `removed.def` and `emit.def` included as X macros; the table checks `scripts/check-tables.py` and the standing goal `G-CORE-TABLES` (lint); the Options flags of `cli/src/main.c` in one table (Q38); the two documents that disagree with the code (Q36).
- **L7** The table of the layer of each diagnostic (I11, Q24): `core/src/diag_layers.def`, append-only.
- **L8** The diagnostics of `schedule_text` move to the schedule stage; `check_coverage` is split into the check and the text (I7).
- **L9** `sema.c` is split (I6, I9, I15; Q21): `sema_int.h`, `dish.c`, `plan.c`, `ir_out.c`, `record_out.c`, `plan_out.c`.
- **L10** The policy and the scoring of the schedule move to `sched.c` (I8).
- **L11** The calls of the estimates move to an analysis stage (I1, I2; Q25).
- **L12** The fields and the language items of the estimates move to tables of the analysis side (I3).
- The decisions of the review, taken as given (the user, "all as recommended"):
  - **Q20, Q24**: the layer of each diagnostic is a separate append-only table (twelve rows by category and one row for `ASM010`); `G-CORE-DIAG-APPEND` keeps its rule.
  - **Q21**: `sema.c` is split only as far as U4 needs; the shared types go to the internal header `sema_int.h`, and a helper used outside its file gets the prefix `ozni_` or becomes `static inline`.
  - **Q25**: the estimate of `until:` becomes a table per IR node read by the schedule and the output in today's form; how `until.food` is chosen (F3 of the review) stays in one place of the output, marked C1.
  - **Q26**: the text written inside checks and the checks that branch on an output request stay as layer exceptions marked C2.
  - **Q32**: the commit-time checks may grow by at most 2 s over the time measured at P0-2.
  - **Q33**: the comparison is a plan goal, run by hand at each task.
  - **Q34**: the contexts with `--max-*` and `--fail-alloc-at` stay in the comparison; an output that changes there is recorded in §9 with its reason, and its golden is updated in a commit of its own.
  - **Q35**: goals `G-LB-*`, tags `lb-start` and `lb-end`.
  - **Q36**: the removed-syntax table of `docs/concept.md` §4.8 is replaced by a link to `reference/language.md`; the Options table of the reference gets the row `estimates`.
  - **Q37**: this plan fixes the gate only; the compiler's silent skip of a std check with an unregistered code is fixed in plan C2.
  - **Q38**: the Options flags of `cli/src/main.c` are written as one table, which the table check reads.
- `CONTRIBUTING.md` and `core/README.md`, where they describe the gates and the source files.

### Out of scope (reasons)

- **Any change of an output**: the purpose. Plans C1 and C2 change outputs; this plan changes none, and the only exception is Q34.
- **How `until.food` is chosen, the bare name `heating`, the removed `heating()`** (I4, I5): plan C1. They stay as lines of `scripts/estimates-separate-exceptions.txt` marked C1 and, where the layer check sees them, as layer exceptions marked C1.
- **The diagnostics the core gives for the data of the estimates, the checks of that data, and where the fields of the estimates are read** (N1–N3): plan C1. The includes of D272 and D273 stay as layer exceptions marked C1.
- **The text written inside checks and the checks that branch on an output request** (Q26), `check -k` and the schedule (I17), the silent skip of an unregistered std check (Q37), the limits, the retired codes and the undocumented names (I12–I14): plan C2.
- **The list `SCHEDULE` of `scripts/check-estimates-layer.py`**: it names the codes whose result the estimates may change, which is the boundary of plan C1.
- **The ten statements `want_eq "X" "" "$(grep -rl … DIR)"`** that pass when DIR is missing (left by the audit of the gate escapes plan): a gate question of its own, not a layer boundary.
- **`renderers/`, `bindings/`, `schemas/`, the std and the estimates data**: they do not change (S1753). The emit masks of the bindings are checked, not changed (S1726).
- **The compilers of the schedule-class jobs** (emcc, the NDK, Apple clang): they run only in a hand start of `ci.yml` (P4-2); the plan avoids the forms they might treat differently (D268).
- **Measuring the coverage of the code** (gcov): the comparison covers what the inputs reach; a coverage tool is a change of the build.
- **Checks by people**: handed over in §8.

---

## 2. Design decisions

### D260. Where to work, when to start, commits and pushing [decided]

- **Decision:** as recommended. (2026-12-06, the user: "all as recommended")
- **Recommendation**: work on `main`. P0-2 starts when the user says so, on a clean working tree that contains `699f76f9` and the commit of this file; it sets the tag `lb-start`. Commits are per task or smaller. The commits that add or remove the goals of this plan have a subject starting with `Plan goals:` (D264). A commit that moves code changes no golden and no expectation. Ask the user before every push and every hand start of a workflow, and run `G-REPO-NOREPLY` before a push.
  - Reason: as in the gates repair and the gate escapes plan (D217, D247).
- Alternative: one permission for all pushes and hand starts of this plan, asked once at P4-2.

### D261. Version number [decided]

- **Decision:** as recommended. (2026-12-06, the user: "all as recommended")
- **Recommendation**: unchanged (0.3.0). No output changes; the comparison also needs the same version string on both sides (F3).
- Alternative: none.

### D262. The two programs of the comparison, and what stays [decided]

- **Decision:** as recommended. (2026-12-06, the user: "all as recommended")
- **Recommendation**: a tracked `scripts/build-plain.sh REV DIR` builds the program of the commit `REV` with the compiler alone (`gcc` by default, `CC=clang` allowed), the flags of the release configuration of `core/CMakeLists.txt` and the embedded std, estimates and agents template, reading the files with `git archive REV` (never the working tree), and keeps the object files of the core in `DIR/obj/core`. `G-LB-SAME` builds both programs with it. `scripts/build-plain.sh` and `scripts/compare-outputs.py` stay after the plan, with their self-test, as the tools of the comparison of plans C1 and C2 (whose completion conditions are a list of changed outputs); only `G-LB-SAME` is removed.
  - Reason: both programs are built the same way, so a difference is a difference of the code, not of the build; this machine has no `cmake` (F4); a hand build takes 8.8 s and is byte-identical when repeated. C1 and C2 need the same comparison, with the changes listed. Its self-test checks the flags and the embedded files against `core/CMakeLists.txt` and `scripts/concat-std.sh` (S1672, S1673).
- Alternative: write the build and the comparison inside the `G-LB-SAME` block of §5.2 and remove them at the end. Nothing stays to maintain, but C1 and C2 write them again.

### D263. The paths of the comparison [decided]

- **Decision:** as recommended. (2026-12-06, the user: "all as recommended")
- **Recommendation**: every path of F2 and F25: each output option alone, `build --format sarif`, each golden line as written, the three masks of several kinds in one JSON (the bindings, `render`, `scripts/run-golden.sh --json`), `render` with a stand-in `node` (`OZEN_NODE`) that writes the JSON it receives, `init` in a fresh folder, and the option paths (no argument, `--version`, an unknown option, a missing value, an unknown `--emit` or `--format` value, the short forms).
  - Reason: every output of the core and of the CLI's handling of options is compared, which P2-3 rewrites; the stand-in `node` makes `render` independent of `node` and of `renderers/`, which this plan does not change.
- Alternative: the 39 paths of F2 only. About half the runs, but the combined JSON, the golden lines with several output options and the option handling are not compared.

### D264. Self-tests before checkers [decided]

- **Decision:** as recommended. (2026-12-06, the user: "all as recommended")
- **Recommendation**: the plan goal `G-LB-TEST-FIRST` checks, for the ten pairs (self-test, checker) of S1755, that a commit changing the checker follows a commit that changed its self-test since the checker's previous change, and that the self-test, run at the commit's parent, ends with `<n> cases, <k> failed` for `k ≥ 1`. For `scripts/goals.sh`, a change of a `goal_G_*` function other than `goal_G_CORE_DIAG_APPEND`, or of the line `LINT_BASE_MS=`, is not a change of the checker: those functions only call the checkers and want their summaries, and they change in the commit of their checker. The line of a new script in `scripts/selftests.txt` is added in the commit that adds the script (a listed script that does not exist fails `G-REPO-SELFTEST-COVERAGE`, F21). The commits `Plan goals:` change in `scripts/goals.sh` only the `goal_G_LB_*` functions and `LINT_BASE_MS`, and besides it only `scripts/plan-goals.txt`, `.rulesync/`, the generated agent files and `plans/`.
  - Reason: the failing case is the proof that the hole was open and is closed (F13–F15); `G-GE-TEST-FIRST` ended with its plan (F1). The summary line, not the exit status, tells a failing case from a missing tool. A goal and its checker that change in separate commits would leave the lint failing in between (`G-TYPE-SEVERITY-TABLE` wants the whole summary line, `scripts/goals.sh:811`).
- Alternative: write the order only in the task text; nothing checks it.

### D265. Where the layer table and its exceptions live [decided]

- **Decision:** as recommended. (2026-12-06, the user: "all as recommended")
- **Recommendation**: `scripts/layers.txt` (`PATH<TAB>LAYER`, one line per tracked file of `core/src`, `cli/src` and `core/include`, and `gen:NAME` for the three generated files) and `scripts/layer-exceptions.txt` (`RULE<TAB>FILE<TAB>NAME<TAB>PLAN<TAB>REASON`), read by `scripts/check-layers.py` with the Python standard library; `core/README.md` names the table and the order of the layers. The generated files of the std and the estimates are input of the check layer; the agents template belongs to the entry layer.
  - Reason: like the other lists of the gates (`scripts/estimates-separate-exceptions.txt`, `scripts/base-tools.txt`); the lint reads tracked files only. The exceptions have no line numbers, so a move does not break them (F8).
- Alternative: a comment in each source file naming its layer. The layer is then next to the code, but a missing comment is found only by a second rule, and the exceptions still need a file.

### D266. The rules of the layer check [decided]

- **Decision:** as recommended. (2026-12-06, the user: "all as recommended")
- **Recommendation**: four rules. **dir**: every edge goes to the same layer or to the left; an edge counts in a function body, in a macro body and in an `#include` (of a `.h` or a `.def`), in headers too; a declaration is not an edge. **diag**: an output-layer file names no diagnostic (`OZNI_D_` followed by a category and `_`; `OZNI_D_COUNT` is not a diagnostic). **ask**: a function of a check-layer file reads no output request; the requests are the names `printing`, `ir_on`, `steps_json`, `record_json` and the field `out` of `struct sema`, and each must be found somewhere in the sources, or the check fails. **est**: an analysis-layer file emits only the diagnostics that `core/src/diag_layers.def` gives to the analysis layer.
  - Reason: dir is U4; diag and est are the promises of the output and the analysis layers in review r3 (R3.4.1); ask turns the C2 part of Q26 into lines that C2 must remove; a renamed request name would otherwise silence ask.
- Alternative: dir only. Smaller, but an output that emits a diagnostic (F10) or a check that reads the output request passes.

### D267. The names of the new files [decided]

- **Decision:** as recommended. (2026-12-06, the user: "all as recommended")
- **Recommendation**: `core/src/sema_int.h` (the types and the helpers shared by the parts of `sema`), `dish.c` (driver: `eval_dish`, `ozni_sema_run`, `ozni_sema_std`), `plan.c` (schedule: the schedule part of `sema.c`), `ir_out.c`, `record_out.c`, `plan_out.c` (output: the IR writer, the record writer, the schedule and steps writers), `estimate_stage.c` (analysis: the calls of the estimates of `sema.c`, beside `estimate.c`), `estimate_fields.def` and `estimate_items.def` (analysis: the fields and the language items of the estimates).
  - Reason: one file per layer part; the names say the layer, and every file of the analysis starts with `estimate` (S1702); the review's measurements (F18) give sizes of 200–1300 lines.
- Alternative: put the calls of the estimates into `estimate.c` itself, and the writers into one `out.c`. Fewer files, but `estimate.c` then mixes the model with the reading of `struct sema`, and `out.c` is about 1300 lines.

### D268. How the moved functions reach each other [decided]

- **Decision:** as recommended. (2026-12-06, the user: "all as recommended")
- **Recommendation**: a function used outside its new file gets the prefix `ozni_sema_` and a declaration in `sema_int.h`; a helper of at most five lines becomes `static inline` in `sema_int.h`; a table used by two files is defined once (`const`, with the prefix `ozni_sema_`) in the file of the leftmost layer that uses it and declared `extern const` in `sema_int.h`. `eval_dish` keeps its calls as they are (about 35 functions of the check part get the prefix).
  - Reason: `G-API-EXPORTS` allows `ozni_` symbols only (F9); an ordinary `static` function in a header fails `-Werror` (F9); an `extern const` table needs no compiler to accept an unused `static const` in a header, which the schedule-class compilers would first test at P4-2; keeping the calls as they are keeps the order of the diagnostics.
- Alternative: group the calls of `eval_dish` into a few entry points of the check part, and put shared tables as `static const` in the header. A smaller interface, but the grouping changes the order of the calls inside a commit that should only move code.

### D269. The order of the split [decided]

- **Decision:** as recommended. (2026-12-06, the user: "all as recommended")
- **Recommendation**: I7 (the diagnostics of `schedule_text`) first; then `sema_int.h`; then `dish.c` (the driver), `plan.c`, `ir_out.c` with I15, `record_out.c`, `plan_out.c`; then I8, I1/I2 and I3. Each step moves one part, updates `scripts/layers.txt` and `scripts/layer-exceptions.txt` in the same commit, and passes `G-LB-SAME`.
  - Reason: with the output diagnostics gone first, no output file ever needs a diag exception; with the driver out first, splitting off each writer removes edges instead of adding them (review r4, F7).
- Alternative: split by size, `plan.c` first. The biggest part early, but each later split adds and then removes exceptions.

### D270. The table of the layer of each diagnostic [decided]

- **Decision:** as recommended. (2026-12-06, the user: "all as recommended")
- **Recommendation**: `core/src/diag_layers.def`, an X macro with one row `OZNI_DIAG_LAYER(CATEGORY, LAYER)` per category of `diag_codes.def` (12) and one row `OZNI_DIAG_CODE_LAYER(ASM010, ANALYSIS)`. The predicate of `estimate.c` (today two comparisons) reads it; `scripts/check-estimates-layer.py` and `scripts/check-diag-registry.sh` read it instead of their own lists; `G-CORE-DIAG-APPEND` counts the commits and the deleted lines of both registry files together.
  - Reason: Q24; compiled in, the predicate and the checks cannot drift apart. Counted together, the goal has something to examine from the first commit of the new file (F26).
- Alternative: a text table under `scripts/` read only by the checks, with the predicate unchanged. The compiler keeps its own list.

### D271. `G-CORE-ESTIMATES-SEPARATE` [decided]

- **Decision:** as recommended. (2026-12-06, the user: "all as recommended")
- **Recommendation**: move its Python text from `scripts/goals.sh` into `scripts/check-estimates-separate.py` with a self-test, in a commit that changes no result (the summary line at the commit equals the one at its parent); then accept the plans `B`, `C1`, `C2` (the three lines marked `C` today become `C1`), find the four words in any case with letters and digits as the only word characters (so `FIELD_HEATING` is found and `preheating` is not), and skip the files of `core/src` whose name starts with `estimate`. At the end of Phase 3, both this check and the layer check accept only `C1` and `C2`.
  - Reason: F15; a checker in a script can have a self-test that fails first (D264); the new files of the analysis (D267) hold the words by design; a check that still accepts `B` after the plan protects nothing.
- Alternative: change the text inside `scripts/goals.sh` and test it through `scripts/test-goals.sh`.

### D272. The language items that name the estimates [decided]

- **Decision:** as recommended. (2026-12-06, the user: "all as recommended")
- **Recommendation**: `Hardness` and `nominalCutSize`, which only the estimates read, move to `core/src/estimate_items.def`, included by `lang_items.def` at the end of its rows; `scripts/check-lang-items.py` follows the include. The include is a layer exception of rule dir marked C1 (the check layer still reads the table of names until C1 moves what reads them). The four descriptions that name the heating model (`Time`, `shape`, `done`, `cut`) are reworded without it; the compiler does not print them (F20).
  - Reason: U3 and U4 without a change of output: the table of names is the same, its rows say which layer owns them.
- Alternative: keep the six rows and remove them from the exceptions with the reason "description only". Nothing moves, but the core keeps naming the model.

### D273. The fields of the estimates [decided]

- **Decision:** as recommended. (2026-12-06, the user: "all as recommended")
- **Recommendation**: the six rows of `fields.def` (`ingredient.estimates`, `ingredient.heating`) move to `core/src/estimate_fields.def`, included by `fields.def` at their present place, so that `debug fields` prints the same lines in the same order; the include is a layer exception of rule dir marked C1 (C1 moves the checks of these fields to the analysis, N2). The check of the heating section (`defcheck.c`, the function `heating` and its two hints) moves to `estimate_stage.c` as `ozni_estimate_check_heating`, called from the same place, which is a layer exception of rule dir marked C1 for the same reason.
  - Reason: F20; the order is part of an output (`tests/cli/lr-debug-fields.sh`, `G-DOCS-REFERENCE`).
- Alternative: a separate table read by the analysis only, and `debug fields` printing the two tables. The order of `debug fields` changes, which is an output change.

### D274. What stays after the plan [decided]

- **Decision:** as recommended. (2026-12-06, the user: "all as recommended")
- **Recommendation**: the standing goals `G-CORE-LAYERS` and `G-CORE-TABLES` (lint), the changed `G-TYPE-SEVERITY-TABLE`, `G-CORE-LANG-ITEMS`, `G-CORE-ESTIMATES-SEPARATE`, `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, the new goldens, the tables, and the scripts of D262 with their self-test. At the end every `G-LB-*` goal is removed, `scripts/plan-goals.txt` keeps its header only, and the layer exceptions and the estimates-separate exceptions hold only lines marked C1 or C2, which their checks then require (D271).
  - Reason: the layer check and the table checks are the lasting rules of U3 and U4; the comparison to the tag is only for this plan.
- Alternative: keep `G-LB-SAME` as a standing goal comparing with the last release. It would fail at every intended change of output.

### D275. How the goldens of the thin paths are added [decided]

- **Decision:** as recommended. (2026-12-06, the user: "all as recommended")
- **Recommendation**: add an argument line (`// args: …`) to the existing inputs named in §4.2 (from review r4, `k8-07`), one golden commit per path, with no change of the implementation; an input with no argument line today first gets `// args: check`, so that its run of today stays; each commit gets a line in `scripts/red-first-exceptions.txt` with the reason "golden of today's behaviour for the comparison of the layer boundaries".
  - Reason: an argument line is the smallest change; the inputs already exist and pass; `G-REPO-RED-FIRST` wants a reason for an expectation that is green at its parent.
- Alternative: new input files per path. More readable names, but more files to keep.

### D276. The order of a golden changed under Q34 and of its move [decided]

- **Decision:** as recommended. (2026-12-06, the user: "all as recommended")
- **Recommendation**: when a move changes an output of a context with `--max-*` or `--fail-alloc-at`, the golden with the new output is committed first (red at its parent, as `G-REPO-RED-FIRST` wants), and the move follows in the next commit, which adds the line `- Changed output: …` to §9. `G-LB-SAME` reads §9 from the committed plan file.
  - Reason: the golden is red before the move and green after it, so no red-first exception is needed; the allowed line appears with the change that needs it, so it is never stale.
- Alternative: the move first, then the golden with a red-first exception. One exception per change, and the golden is red in between in CI.

---

## 3. Facts checked (2026-12-06)

Review r4 is kept outside the repository: `trials/redesign-r4/b-draft/k8/` (the comparison), `k9/` (the layers), `k10/` (the tables). The file names below are those of review r4.

- **F1** At `699f76f9` the gate escapes plan has ended (`190e2f3`): every `G-GE-*` goal was removed, `scripts/plan-goals.txt` holds its header only, the agent rules say every plan has ended, `origin/main` equals `HEAD`. The lint median was 4703 ms at its final gate. Its rules hold for every new goal: a goal with no checks fails; a count compared with 0 is written with `want_grep0` or `want_none LABEL EXAMINED FOUND` (`scripts/goals.sh:71`); a `want_re` pattern keeps its first count literal; every command word of a standing goal's sources, to any depth, is a builtin, a function, a tracked file, a tool declared with `need` (`gcc`, `clang`, `nm` among them) or a line of `scripts/base-tools.txt` (41 tools, `cmp`, `sha256sum`, `tar`, `nproc`, `timeout` among them); a line of `scripts/plan-goals.txt` needs a plan item of `.rulesync/rules/overview.md` that ends with `In progress: its goals are in scripts/plan-goals.txt.` and names one prefix; `check-gates.py` keeps plan goals out of `nonempty`, `need` and `plans` (`standing()`, `scripts/check-gates.py:122`). `scripts/goals.sh --list` lists the functions `goal_G_*` (`:1144`). The commit that retired the last plan's goals changed `scripts/goals.sh`, `scripts/plan-goals.txt`, `.rulesync/rules/overview.md` and the generated `CLAUDE.md`, `AGENTS.md`, `.cursor/rules/overview.mdc` and `.github/copilot-instructions.md`.
- **F2** The program has 39 single paths of output (`cli/src/main.c:302-319`, `:1135-1216`, `:1258-1452`, `:1687-1721`; `k8-01`): `check` as text, JSON and SARIF; the seven `--emit` kinds (`ir`, `schedule`, `steps`, `signatures`, `definitions`, `types`, `record`); `--estimates on` and `off`; `--record`, `--strict`, `--fixes`; the modes of `debug` (`steps`, `requires`, `ir`, `schedule`, `record`, `definitions`, `entry`, `modules`, `ast` with `--no-spans` and `--rules`, and `fields`, `annotations`, `std-check`, `embedded-std`, `embedded-estimates`, `options` without input); `build` (files `index.json`, `diagnostics.json`, `schedule.json`, `ir.txt`); `bundle` and `unbundle`; `render`; `init`. The 1274 contexts of the goldens (1247) and the samples (27) give 55,430 runs on these paths; they take 18.7–20.0 s on 16 cores (about 300 s of CPU) per program (`k8-02`, `k8-05`). Three runs in other folders, with `LC_ALL=C TZ=UTC` and other job counts, gave the same digests (`k8-04`).
- **F3** The version `0.3.0` is in every JSON and SARIF output, in 1011 outputs of `build` and 29 of `bundle` (`core/src/render.c:249`). `unbundle` called with an absolute path puts the path into its error text. 234 runs (0.4%) end with status 2, all of `build` (no entry, or several). 19 contexts use `--max-*` or `--fail-alloc-at`, whose output depends on the number of allocations.
- **F4** `core/CMakeLists.txt:26` collects `src/*.c` with `file(GLOB …)`; `core/CMakeLists.txt:29`, `:36` and `cli/CMakeLists.txt:3` generate `std_embedded.c`, `estimates_embedded.c` and `agents_template.h`; `scripts/build-core.sh`, `scripts/build-wasm.sh`, the workflows and `release.yml` go through `cmake -S core`, so a new source file needs no list. This machine has no `cmake`; it has `gcc`, `clang` and `nm`. A hand build with `gcc` takes 8.8 s and gives a byte-identical program when repeated (`k8-08`).
- **F5** The goldens run few contexts on some paths (review r3, `golden-coverage.tsv`): JSON steps 1, JSON schedule 8, `until.food` in the IR 2, `timeUnknown` 3, the record as JSON 4, SARIF 4, `debug requires` 4, `--estimates off` 16 (6 of the 68 contexts whose text changes with `off`). Inputs that pass on these paths and are not run there today exist for each (`k8-07`; the table of §4.2). A golden is `tests/golden/DIR/NAME.ozen` with its `NAME.out`. An input with no `// args:` line runs `check` (`scripts/run-golden.sh`); a first line replaces that default; `menus/output-contains`, `cue/no-time` and `until/no-data` have none today.
- **F6** Edges against the order of the layers between today's files (`k9-01`): `ozni_decl_word` (`defs.c`, output) used by `defcheck.c:927`, `:946`, `:1236`, `resolve.c:1164`, `sema.c:6537`, `:8375`; `ozni_default_limits` (`check.c`, driver) used by `parse.c:190`, `resolve.c:1258`; `levels.c:4` includes `estimate.h` and `:131` calls `ozni_estimates_code`; `sema.c:4` includes `estimate.h` and calls the estimates at `:5043`, `:5045`, `:5168`, `:5852`, `:7566`; `sema.c:6` includes `sched.h` and calls `ozni_schedule` at `:11117`, `:11242`; `resolve.c:1722`, `:1745` read the embedded estimates data (input of the check layer, D265). 22 uses, 17 pairs.
- **F7** Inside `sema.c` (`k9-02`, `k9-03`): check → analysis 3 calls (`:5654`, `:5824`, `:7715`); schedule → output 3 names (`steps_json`, `schedule_text`, `schedule_json`, called at `:11426-11444`; `calibration_for` and `put_count` are helpers of the schedule); 17 functions of the check part read an output request (8 write text: `:1605`, `:6672`, `:7155`, `:7629`, `:7757`, `:7986`, `:8733`, `:8976`; 16 lines read `ir_on`). Counted on the files after the split of §4.7, the layer exceptions would be 43 lines (`k9-05-exceptions.tsv`: 15 of rule dir, all B; 28 of rule ask, 17 C2 and 11 B); on today's files, `sema.c` is one check-layer file, so its inner edges are not findings yet and the count differs (P1-6 records it). No edge of plan C1 exists before P3-10; `until.food` is a read of data, which the layer check does not see.
- **F8** A prototype of the layer check (`k9-04-check-layers.py`) runs in 97–99 ms with the Python standard library; its exceptions have no line numbers. It does not count uses inside the bodies of `static inline` functions of headers or of `#define`s (today only `LANG*` of `lang.h` crosses files), and does not follow data.
- **F9** Rules a new source file meets: SPDX header (`scripts/check-spdx.sh:36-39`), the C23 subset (`scripts/check-c23-subset.sh:57-66`), the warning flags (`core/CMakeLists.txt:17`, `scripts/check-flags.py:12`), `G-CORE-PURE` (`scripts/check-pure.sh:25-48`), `G-CORE-NOGLOBAL`, `G-CORE-NOFLOAT`, `G-API-EXPORTS` (`scripts/goals.sh:867-870`: only `recipe_*` outside `ozni_`), `core/tests/check-symbols.sh` (one object file: any defined global outside `ozni_` and `recipe_` fails), the arena structure rule, English, `core/tests/unit/test_ir.c:5`, `:30` (`sema.h` and `ozni_sema_run`). In a header, an unused `static const` table and an unused `static inline` function compile without warning with gcc 16 and clang 23; an ordinary `static` function fails `-Werror` with both (`k9-06`). Other compilers were not tried.
- **F10** `core/src/render.c:70-106` sorts the diagnostics with a stable merge sort on (file, start, code, arguments); moving a function to another file keeps the order of emission. Moving the place of emission (I1, I2, I7) meets `s->quiet`, `s->trail` (`sema.c:321-330`), `diag_once_at` (`:332`) and the index window of `schedule_dish`, which lowers the SCH diagnostics of an estimated schedule (`:11447-11458`). In the JSON of the goldens, one pair of diagnostics has the same key and different other fields (`LIN005`, `k9-07`). `apply_until` also emits the language diagnostic `TYP023` (`OZNI_D_TYP_untilTarget`, `sema.c:5124`). `schedule_text` emits four diagnostics (`:10215` SCH006, `:10251` SCH003, `:10274` SCH007, `:10285` ASM007); the JSON paths write that text and drop it (`:11428-11431`).
- **F11** The duplicated tables agree in the code (`k10-01`):
  - the built-in functions: `resolve.c:943` lists `ceil`, `floor`, `min`, `max`, `len`, `split`, `volume`, `kitchen`, `heating` (and `hands` at `:948`); `sema.c:6223-6231` lists the seven functions with their arguments, `volume` before `split`; `eval_builtin` and `takes_type_of` (`sema.c:6245-6330`, `:12728-12740`) branch on the names;
  - the removed syntax: messages at the call sites of `parse.c` (`:536`, `:627`, `:976`, `:1501`, `:1508`, `:1579`, `:1611` and others) and the table `removed_fields` of `defcheck.c:745-763` (two rows of owner, name, old form, replacement), against the 17 rows of `reference/language.md:841-857`;
  - the emit kinds of `core/include/ozen.h:17-25`, `cli/src/main.c`, `core/src/check.c:132-161`, `core/src/defs.c:827-841` and the schema;
  - the reserved words of `core/src/lex.c:7-12` and `core/grammar.ebnf:19-21` (34 each);
  - the conditions of `sema.c:3946` and `main.c:362-369` (`servings`, `cooks`, `serveAt`, `cleanup`, `prefer`).
  - The emit masks are written by hand in four bindings, `1 | 2 | 4 | 16` (`bindings/wasm/node-run.mjs:10`, `bindings/wasm/worker.js:9`, `bindings/linux/main.swift:10`, `bindings/android/test/JvmTest.java:16`), beside CLI runs with `--emit ir,schedule,steps,definitions` (`bindings/wasm/worker-test.sh:37`, `bindings/linux/swift-test.sh:27`, `bindings/android/jvm-test.sh:29`, `bindings/android/emulator-test.sh:34`), and once in `render` (`cli/src/main.c:1154`, `1u << 0 | 1u << 1 | 1u << 2 | 1u << 4 | 1u << 5`).
  - Two lists of the gates are handwritten: the twelve categories of `scripts/check-diag-registry.sh:11` and `SCHEDULE` of `scripts/check-estimates-layer.py:24`.
  - The documents disagree twice: the Options table of `reference/language.md:389-398` (8 rows naming 10 fields; `allow`, `warn`, `deny` share a row) has no `estimates`, while the prelude has 11 fields; the removed-syntax table of `docs/concept.md:1050-1066` lacks `props.heating`, `props.hardness` and `heating()` while saying "The reference lists the same table". `@needs(kitchen)` marks one field, `cleanup` (`stdlib/prelude.ozen:809`), which the reference marks "(needs a kitchen)".
  - `cli_options_text` of `main.c` is built from separate arrays and format strings; the usage text names the options but not the emit kinds (`main.c:60-64`: `--emit LIST`).
- **F12** A trial of the three X macros on a copy (`k10-03`, `k10-04`, `k10-05`): 1257 contexts, 11,328 runs, 0 differences; the program changed from 869,584 to 869,704 bytes; a program with one word changed gave 14 differences. The program is not the measure; the outputs are. In the same trial `G-CORE-ESTIMATES-SEPARATE` reported 6 lines not excepted and 4 stale ones: its exceptions are whole lines (`k10-06`). The checks of the eight tables take 18 ms in one process (`k10-07`).
- **F13** `scripts/check-severity-table.py` reads the registry as "category:name" and overwrites it with the values of the std checks (`known.update`, `:41`), so it passes a std check with an unregistered code, another registered code, another name or another category; it finds a different severity only (`k10-08`). `G-TYPE-SEVERITY-TABLE` wants its whole summary line (`scripts/goals.sh:811`). `diag_codes.def:71` (`SCH101`) is the only code numbered 100 or more, and `stdlib/prelude.ozen:818` its only std check. The compiler skips a std check whose code is not registered, without a diagnostic (`sema.c:3753`); a program with the code changed to `SCH109` lost the warnings of two goldens (`k10-09`).
- **F14** `scripts/check-lang-items.py:192` reads the `*.c` and `*.h` files of `core/src` with `glob` (untracked files too), not the `.def` files; 15 strings of language items in `fields.def` and `annotations.def` are never read by it (`k10-06`). Its `rows_of` (`:33-45`) fails on a line of `lang_items.def` that is not a row, so an `#include` there fails the goal today.
- **F15** `G-CORE-ESTIMATES-SEPARATE` (`scripts/goals.sh:368-395`) accepts only `B` or `C` in the plan column of `scripts/estimates-separate-exceptions.txt` (19 lines: 16 B, 3 C), skips only `core/src/estimate.c` and `estimate.h`, and matches `\b(heating|hardness|Hardness|nominalCutSize)\b`; since `_` is a word character, the three lines with `FIELD_HEATING` (`defcheck.c:487`, `:780`, `:797`) are not seen, with or without case (audit: 19 lines either way; 22 with letters and digits as the only word characters). Each exception is keyed by the whole text of the line.
- **F16** Where the diagnostics are emitted today (`k10-02`): the check part emits KIT001–005, ASM001–006, ASM008–010, SCH001, SCH002, SCH012, SCH101 and EST002 (`sema.c:7717`); `schedule_text` emits SCH003, SCH006, SCH007, ASM007; the schedule part MAC001 (`:10673`); the driver and `bundle` SYN001, SYN010, MAC004; `levels.c` NAM017, NAM018, SAF002. A table by meaning (Q24) needs one exception, `ASM010`. `defs.c:491` (output) loops to `OZNI_D_COUNT`, which names no diagnostic.
- **F17** `estimate.c:9-10` selects `ASM010`, `EST001` and `EST002` with two comparisons; `levels.c:128-131` and `estimate.c:13-19` follow that predicate; `scripts/check-estimates-layer.py:31-32` repeats it.
- **F18** `sema.c` has 13,488 lines and 464 functions (review r3, `sema-funcs.tsv`). Split as in §4.7 (`k9-03`, by regular expressions): `dish.c` 3 functions, 213 lines; `plan.c` 29, 1292; `plan_out.c` 9, 694; `ir_out.c` 7, 373; `record_out.c` 6, 223; `sema_int.h` about 530 lines of types; 52 helpers used across the new files (about 11 of at most five lines); `eval_dish` calls about 35 functions of the check part; two tables (`part_names`, `supplied_kinds`) are used by the check part and the record writer.
- **F19** The estimate of `until:` (`apply_until`, `sema.c:5160-5181`) is stored in the field `until_est` (type `ozni_est_until`, `sema.c:259`) and read through `until_timed`, `until_lo`, `until_hi`, `step_time_unknown` and `estimated_steps`, in seven places: `until.food` (`:5169-5171` → `:9128`), the time of the IR node and its text (`:1966-1980`, written at check time), `SCH012` and `timeUnknown` (`:5294`, `:4434`), `ASM010` (`:5853`), the lowering of SCH (`:4506`, `:11447-11458`), the record's `RO_ESTIMATE` (`:5270`), and the line `estimates` (`render.c:196`, `:263`).
- **F20** `debug fields` prints the rows of `fields.def` in order (`core/src/check.c:49` → `ozni_field_lines`, `defcheck.c:508`); `tests/cli/lr-debug-fields.sh` and `G-DOCS-REFERENCE` read it. `lang.c` uses only the names of `lang_items.def`, not the descriptions. `core/README.md:5-7` names `src/estimate.c` as the estimates stage.
- **F21** `scripts/check-selftests.sh:124-130` counts a script listed in `scripts/selftests.txt` that does not exist as "listed but missing", also with `--no-run`, so `G-REPO-SELFTEST-COVERAGE` (lint) fails; an executable script without a line needs one in `scripts/selftest-exceptions.txt`.
- **F22** 43 argument lines of the goldens hold two or more output options (14 combinations, such as `--record --format json --emit ir`, `--format sarif --estimates off`, `--record --strict`); more than 20 run `debug record --record`, 6 run `debug schedule --estimates on|off` (audit).
- **F23** `render` runs `node` from `OZEN_NODE` when it is set (`cli/src/main.c:1160`).
- **F24** `ci.yml` ignores pushes that change only `plans/**` (`paths-ignore`, checked by `G-REPO-SETUP`, `scripts/goals.sh:227`), so a commit that changes only the plan has no push run.
- **F25** The options of the CLI fail in their own ways: no argument prints the usage and exits 2; an unknown option prints `cli: unknown option` (`main.c:327`); a missing value prints the usage; `--version` prints the version (audit).
- **F26** `G-CORE-DIAG-APPEND` (`scripts/goals.sh:775-779`) counts the commits of `HEAD` that touch `diag_codes.def` and the deleted lines in their patches; at the commit that adds a new registry file, `HEAD` has no commit of it.

---

## 4. Behaviour spec

Each checkable claim has one item ID. A checker "finds" something when it prints a finding line and its summary reports at least one finding; a goal "fails" when `scripts/goals.sh GOAL` prints `goal GOAL: FAIL …`.

### 4.1 The comparison (L1; D262, D263, D276, Q33, Q34)

- **S1671** `scripts/build-plain.sh REV DIR` writes `DIR/ozen`, built from the files of the commit `REV` read with `git archive`; files of the working tree that differ from `REV` do not change the program.
- **S1672** Its compiler flags include every flag of the release configuration of `core/CMakeLists.txt` of `REV` (the warnings with `-Werror`, the optimization, `-DNDEBUG`, the C standard).
- **S1673** Its program prints, for `debug embedded-std` and `debug embedded-estimates`, the output of `scripts/concat-std.sh stdlib` and `scripts/concat-std.sh estimates` of `REV`.
- **S1674** Two builds of the same commit give byte-identical programs.
- **S1675** `CC=clang` builds with `clang`; the object files of the core stay in `DIR/obj/core`.
- **S1676** `scripts/compare-outputs.py BASE NEW INPUTS…` runs both programs on every pair (context, path) and compares the standard output, the standard error, the exit status, and the names and contents of the files a run writes; its last line is `compare: C contexts, R runs, D differ, A allowed, S stale`.
- **S1677** The contexts are the argument lines of each golden entry (the rules of `scripts/golden-entries.sh`; `check` when an entry has none) with the output options (`--format`, `--emit`, `--estimates`, `--record`, `--strict`, `--fixes`, `-o`, `--output`) removed, the runs of each `expect.yaml` of `samples/`, and, for `debug ast` and its options, every `.ozen` file of the inputs; the number of argument lines read equals the number that `scripts/golden-entries.sh` gives, or the script fails.
- **S1678** Each argument line of a golden also runs as written (the path `as-written`).
- **S1679** The path table holds the single paths of F2, `build --format sarif`, the three masks of several kinds (`ir,schedule,steps,definitions`; `ir,schedule,steps,definitions,types`; the six kinds of `scripts/run-golden.sh --json`), `render` with a stand-in `node` that copies its input JSON to the output (F23), and `init` in a fresh folder.
- **S1680** The path table holds the option paths of F25: no argument, `--version`, an unknown option, a missing value, an unknown `--emit` value, an unknown `--format` value, and the short forms `-k`, `-c`, `-s`, `-t`, `-o`.
- **S1681** The script fails with `path table: NAME missing` when an emit kind of `core/include/ozen.h` or a `debug` mode named in the usage text of the NEW program is not in its table.
- **S1682** Each run starts in a work folder that is a copy of the input's folder, with relative paths only; no argument holds an absolute path; the environment has `LC_ALL=C` and `TZ=UTC`.
- **S1683** A run that takes more than 60 s is stopped and counts as a difference `timeout`.
- **S1684** Each difference prints the context, the path, and the first 20 lines of a unified diff of the part that differs; the script then exits 1.
- **S1685** 0 contexts or 0 runs is a failure.
- **S1686** With `--changed FILE`, each line `CONTEXT | PATH | REASON` allows that pair to differ and counts it as allowed; a listed pair that does not differ counts as stale and is a failure; a line without a reason, or whose context has neither `--max-` nor `--fail-alloc-at`, is a failure.
- **S1687** `G-LB-SAME` reads the lines `- Changed output: CONTEXT | PATH | REASON` of §9 of this plan as committed at `HEAD`.

### 4.2 Goldens of the thin paths (L2; D275)

- **S1688** Each input of this table gains the argument line of each path named for it, and the new line names the option of that path (`G-LB-GOLDEN`):

| Path | Inputs (under `tests/golden/`, `.ozen`) | Argument line added |
| --- | --- | --- |
| JSON steps | `mix/contents-shown`, `composite/part-forms` | `check --format json --emit steps` |
| JSON schedule | `wash/compat-rules`, `menus/output-contains` | `check --format json --emit schedule` with the kitchen and options of the input |
| `until.food` in the IR | `until/time-from-data`, `until/boil-egg-done`, `estimates/until-uncut` | `check --format json --emit ir` |
| `timeUnknown` | `cue/no-time`, `until/no-data`, `sched/heat-direct-attribute` | `check --format json --emit ir` |
| record as JSON | `record/whole`, `record/origins-scale`, `record/supplied-kinds` | `check --format json --emit record --record` |
| SARIF | `control/untaken-checks`, `control/skip-in-made`, `api/diag-json-fields` | `check --format sarif` |
| `debug requires` | `record/origin-servings`, `result/label-kept`, `menus/output-contains` | `debug requires` |
| `--estimates off` | `until/time-from-data`, `until/schedule-range`, `estimates/cut-default` | `check --estimates off` |
| Schedule diagnostic lowered by an estimate (added at P3-1 for S1738) | `estimates/schedule-lowered-wash` (a new input) | `debug schedule` and `check --format json --emit schedule`, both with `--warn washInserted` |

  P0-2 records the exact argument line of each input (the kitchen, options and entry that its present line uses). The three inputs of F5 with no line first get `// args: check`.
- **S1689** Each commit that adds these lines changes files under `tests/golden/` only, and has a line in `scripts/red-first-exceptions.txt` with its reason (`G-REPO-SEPARATION`, `G-REPO-RED-FIRST`).
- **S1690** The files changed under `tests/golden/` in `lb-start..HEAD` are the inputs of the table above, their `.out` files, and the `.out` files of the contexts of the `- Changed output:` lines of §9; no input under `tests/` or `samples/` is removed, and an input of the table that was there at `lb-start` changes only by gaining argument lines (`G-LB-GOLDEN-ONLY`).

### 4.3 The gate holes (L3; D271, D272, Q37)

- **S1691** `scripts/check-severity-table.py` finds a std check whose code is not in `core/src/diag_codes.def`.
- **S1692** It finds a std check whose category (the first three letters of the code), name or severity differs from the registry row of its code; each of the three, and a code of another registered row, is a case of its self-test.
- **S1693** It finds a registry row numbered 100 or more that no std check names.
- **S1694** It finds nothing when every std check agrees with its row.
- **S1695** Its summary ends with `; std checks: N checks, 0 mismatched` with `N ≥ 1`, and `G-TYPE-SEVERITY-TABLE` wants that part.
- **S1696** `scripts/check-lang-items.py` reads the tracked (`git ls-files`) `.c`, `.h` and `.def` files of `core/src`, `lang_items.def` itself excepted.
- **S1697** It reads a line `#include "NAME.def"` of the table as the rows of `NAME.def`, in place.
- **S1698** It finds a string of a language item in a `.def` file that is neither in the table nor in `scripts/lang-items-allow.txt`, and nothing for one that is.
- **S1699** `G-CORE-ESTIMATES-SEPARATE` runs `scripts/check-estimates-separate.py`; at the commit that moves it there, its summary line equals the one of the goal at the parent.
- **S1700** The plan column of `scripts/estimates-separate-exceptions.txt` accepts `B`, `C1` and `C2`; `C` or anything else is malformed.
- **S1701** The four words are found in any case, with letters and digits as the only word characters: `FIELD_HEATING` is found, `preheating` is not.
- **S1702** Files of `core/src` whose name starts with `estimate` are not read.
- **S1703** After P3-11, `scripts/check-estimates-separate.py` and `scripts/check-layers.py` accept only `C1` and `C2`; `B` is malformed.

### 4.4 The layer check (L4; D265, D266)

- **S1704** `scripts/layers.txt` has one line `PATH<TAB>LAYER` for each tracked file of `core/src`, `cli/src` and `core/include`, and the three lines `gen:std_embedded<TAB>check`, `gen:estimates_embedded<TAB>check`, `gen:agents_template<TAB>entry`; the layers are, from left to right, `base`, `check`, `analysis`, `schedule`, `output`, `driver`, `entry`.
- **S1705** Rule dir: `scripts/check-layers.py` finds an edge from a file to a file of a layer to its right, and nothing for an edge to the same layer or to the left.
- **S1706** It counts an edge in a function body or a macro body of a header as an edge of the header; a declaration is not an edge.
- **S1707** It counts an `#include` of a `.h` or a `.def` file as an edge.
- **S1708** Rule diag: it finds a name `OZNI_D_<CATEGORY>_…` in a file of the output layer; `OZNI_D_COUNT` is not a finding.
- **S1709** Rule ask: it finds a function of a check-layer file that reads one of the output requests of D266; it fails when one of those names is found nowhere in the sources; it finds nothing for a file of another layer.
- **S1710** Rule est: it finds a diagnostic emitted in an analysis-layer file whose layer in `core/src/diag_layers.def` is not `ANALYSIS`, and nothing for one that is.
- **S1711** It fails on a tracked file missing from `scripts/layers.txt`, a path line for a file that does not exist, a `gen:` line other than the three of S1704, a layer exception that allows nothing (stale), a malformed line, a plan other than `B`, `C1`, `C2`, a line without a reason, and 0 files read.
- **S1712** Its last line is `layers: F files, E edges, 0 findings, X excepted, 0 stale, 0 malformed`, where `F` is the number of path lines of `scripts/layers.txt`; `G-CORE-LAYERS` (lint) wants it with `F ≥ 1` and `E ≥ 1`.
- **S1713** At P1-6, the layer exceptions are exactly the findings of the check on the files of `lb-start`, each marked `B` or `C2` with its reason; §9 records their number by rule and plan.
- **S1714** At the end of Phase 3, no layer exception is marked `B` (`G-LB-LAYERS-END`).

### 4.5 The tables (L6; Q36, Q38)

- **S1715** `core/src/builtins.def` lists the seven built-in functions once (name, count and kinds of the arguments); the table of `sema.c:6223-6231` and the function names of `resolve.c:943` are built from it; `kitchen`, `heating` and `hands` stay in `resolve.c`; the code that branches on a name stays as it is.
- **S1716** `core/src/removed.def` lists the removed syntax once (kind, owner, old form, replacement), one row for each of the 17 rows of the reference; the messages of `parse.c` and `removed_fields` of `defcheck.c` take their text from it.
- **S1717** `core/src/emit.def` lists the emit kinds once (name, bit, JSON key); `cli/src/main.c`, `core/src/check.c` and `core/src/defs.c` read it, and the mask of `render` is written with its names.
- **S1718** `scripts/check-tables.py` finds a difference between the `RECIPE_EMIT_*` values of `core/include/ozen.h` and `emit.def` (name, value, order).
- **S1719** It finds a difference between the reserved words of `lex.c` and of `core/grammar.ebnf`.
- **S1720** It finds a "stay reserved" word of `reference/language.md` that `lex.c` does not reserve.
- **S1721** It finds a difference between the fields of `type Options` in `stdlib/prelude.ozen`, the fields named in the rows of the Options table of `reference/language.md` (a row may name several), and the fields of the options table of `cli/src/main.c`.
- **S1722** It finds a difference between the flags of the Options table of the reference and of the options table of `main.c`.
- **S1723** It finds a difference between the conditions of `sema.c` and the condition flags of `main.c`.
- **S1724** It finds a difference between the fields with `@needs(kitchen)` in the prelude and the rows marked "(needs a kitchen)" in the reference.
- **S1725** It finds a difference between the removed-syntax table of `reference/language.md` and `removed.def`.
- **S1726** It finds an emit mask of the four bindings of F11 that is not the sum of the bits of `emit.def` for the kinds that the `--emit` of the CLI runs of `bindings/` names.
- **S1727** It finds a category of `diag_codes.def` with no row or with two rows in `diag_layers.def`.
- **S1728** It finds nothing when the tables agree; it fails when it reads 0 rows from any table; its last line is `tables: 10 tables, N rows, 0 differences` (the tables of S1718–S1727), and `G-CORE-TABLES` (lint) wants it with `N ≥ 1`.
- **S1729** `scripts/check-diag-registry.sh` reads the categories from `core/src/diag_layers.def` instead of its own list.
- **S1730** The Options flags of `cli/src/main.c` are one array of rows (flag, short form, field), which the usage text and the parsing of the options read.
- **S1731** The Options table of `reference/language.md` has a row naming `estimates`.
- **S1732** `docs/concept.md` §4.8 links to the removed-syntax table of `reference/language.md` and has no table of its own.

### 4.6 The layer of each diagnostic (L7; D270, Q24)

- **S1733** `core/src/diag_layers.def` has one row for each category of `diag_codes.def` (12) and one row for `ASM010`.
- **S1734** The predicate of `estimate.c` selects the codes whose layer in that table is `ANALYSIS`: today `ASM010`, `EST001`, `EST002`.
- **S1735** `scripts/check-estimates-layer.py` reads the codes of the analysis layer from that table.
- **S1736** `G-CORE-DIAG-APPEND` counts the commits of `HEAD` that touch `diag_codes.def` or `diag_layers.def`, and finds a deleted or changed line in the patches of either.

### 4.7 Where the code is (L5, L8–L12; D267–D269, D272, D273)

- **S1737** `ozni_decl_word` is defined in `parse.c` and `ozni_default_limits` in `ctx.c`.
- **S1738** No output-layer file emits a diagnostic: the four diagnostics of `schedule_text` are emitted by the schedule stage, before the text is written, inside the index window of `schedule_dish` (rule diag with no exception).
- **S1739** The check of coverage and its text are two functions; the check writes no text.
- **S1740** `sema_int.h` holds the types shared by the parts of `sema`; no header of `core/src` defines an ordinary `static` function or a `static` table (`G-LB-OWNERS`).
- **S1741** `dish.c` defines `eval_dish`, `ozni_sema_run` and `ozni_sema_std`.
- **S1742** `plan.c` holds the schedule part; no check-layer file includes `sched.h`.
- **S1743** `ir_out.c`, `record_out.c` and `plan_out.c` hold the IR writer, the record writer, and the schedule and steps writers; `plan.c` calls none of them (the driver does).
- **S1744** The names of the estimate of `until:` (`until_est`, `ozni_est_until`, `until_timed`, `until_lo`, `until_hi`, `step_time_unknown`, `estimated_steps`) appear only in files of the analysis, schedule and output layers, and in their declarations in `sema_int.h` (I15, F19).
- **S1745** The policy of the schedule (its attempts and its iterations) and its scoring are in `sched.c`; `plan.c` passes the scoring inputs as data; `plan.c` names no `ozni_schedule*` but `ozni_schedule_best` and `ozni_schedule_end`, and `sched.h` declares no other (`G-LB-OWNERS`).
- **S1746** No check-layer file calls an `ozni_estimate_*` function, except the C1 exceptions of D273; `EST001`, `EST002` and `ASM010` are emitted in `estimate_stage.c` (rule est), and in no other file of `core/src` or `cli/src` (`G-LB-OWNERS`).
- **S1747** `TYP023` is emitted only by check-layer files.
- **S1748** The six rows of the estimates fields are in `estimate_fields.def`, included by `fields.def` at their place, with a layer exception marked C1; the check of the heating section is in `estimate_stage.c`.
- **S1749** `Hardness` and `nominalCutSize` are in `estimate_items.def`, included by `lang_items.def`, with a layer exception marked C1; no description of `lang_items.def` names `heating`.
- **S1750** The defined globals of the objects of the core are only `ozni_*` and `recipe_*` (`core/tests/check-symbols.sh` on each object of `DIR/obj/core`, `G-API-EXPORTS`), and `core/tests/unit/test_ir.c` builds and passes (`G-CORE-UNIT`).

### 4.8 Boundaries of the plan

- **S1751** After each task of Phases 1–3, the comparison of `lb-start` and `HEAD` gives 0 differences besides the allowed ones (`G-LB-SAME`).
- **S1752** At each phase gate, `CC=clang scripts/build-plain.sh HEAD` builds, and `core/tests/check-symbols.sh` passes on each object of the core of the gcc and the clang build (`G-LB-LOCAL`).
- **S1753** Nothing under `stdlib/`, `estimates/`, `schemas/`, `renderers/`, `bindings/`, `phrases/`, `samples/` or `core/include/`, and not `VERSION`, changes in `lb-start..HEAD`, nor the expectations under `tests/cli/`, `core/tests/`, `tests/props/` and `tests/samples/` (D260); each of these paths names tracked files at `lb-start` (`G-LB-SURFACE`).
- **S1754** The lint takes at most `LINT_BASE_MS` plus 2000 ms (Q32), where `LINT_BASE_MS` in `scripts/goals.sh` equals the median recorded in §9 at P0-2 (`G-LB-LINT-TIME`).
- **S1755** Each commit that changes a checker of the ten pairs follows a commit that changed its self-test since the checker's previous change, and the self-test fails at the commit's parent with `<n> cases, <k> failed`, `k ≥ 1`. The pairs: `scripts/test-compare-outputs.sh` for `scripts/compare-outputs.py` and `scripts/build-plain.sh`; `scripts/test-check-layers.sh`, `scripts/test-check-tables.sh`, `scripts/test-check-severity-table.sh`, `scripts/test-check-lang-items.sh`, `scripts/test-check-estimates-separate.sh`, `scripts/test-check-estimates-layer.sh`, `scripts/test-check-diag-registry.sh` for the checker of the same name; `scripts/test-goals.sh` for `scripts/goals.sh` without its `goal_G_*` functions other than `goal_G_CORE_DIAG_APPEND` and without the line `LINT_BASE_MS=` (D264) (`G-LB-TEST-FIRST`).
- **S1756** The commits `Plan goals:` change only what D264 allows them to; each checker of the pairs changes at least once in `lb-start..HEAD` (`G-LB-TEST-FIRST`).
- **S1757** `core/README.md` names `scripts/layers.txt`, the seven layers in their order and `estimate_stage.c`; `CONTRIBUTING.md` names `scripts/check-layers.py`, `scripts/layer-exceptions.txt`, `scripts/check-tables.py`, `scripts/compare-outputs.py` and `scripts/build-plain.sh` (`G-LB-DOCS`).
- **S1758** The push-class jobs and, in a hand run, the schedule-class jobs of `ci.yml` succeed on a commit that differs from `HEAD` only under `plans/` (`G-LB-CI`).
- **S1759** At the end of Phase 3, `scripts/estimates-separate-exceptions.txt` has no line marked `B` (`G-LB-LAYERS-END`).

---

## 5. Machine-checked goals

### 5.1 Prerequisite and standing goals

Every goal of `scripts/lint.txt` and `ci/goals.txt` is a prerequisite: it passes at `lb-start` (on this machine with `--local` where its tools are present, otherwise in the CI run of P4-2) and after each task. This plan adds or changes these standing goals:

| Goal | Gate | Checks after this plan |
| --- | --- | --- |
| `G-CORE-LAYERS` (new) | lint | S1704–S1712, S1703 |
| `G-CORE-TABLES` (new) | lint | S1718–S1728 |
| `G-TYPE-SEVERITY-TABLE` | lint | S1691–S1695 |
| `G-CORE-LANG-ITEMS` | lint | S1696–S1698 |
| `G-CORE-ESTIMATES-SEPARATE` | lint | S1699–S1703 |
| `G-CORE-DIAG-APPEND` | lint | S1736 |
| `G-CORE-DIAG-REGISTRY` | lint | S1729 |
| `G-CORE-GOLDEN` | CI `linux` | S1688 (the new lines run there) |
| `G-REPO-SELFTESTS`, `G-REPO-SELFTEST-COVERAGE` | CI `checks`, lint | the self-tests of the new scripts, each with an `empty-input` case |
| `G-API-EXPORTS`, `G-CORE-UNIT`, `G-CORE-PURE`, `G-CORE-NOGLOBAL`, `G-CORE-FLAGS` | CI `linux` | S1750 and the rules of F9 for the new files |

### 5.2 Goals of this plan

Placed in `scripts/plan-goals.txt` while the plan is in progress (`GOAL plans/ozen-layer-boundaries.md`), run by hand at each task and phase gate, removed in P4-5.

```bash
LB=plans/ozen-layer-boundaries.md
layer_of() { awk -F'\t' -v f="$1" '$1 == f { print $2; n++ } END { if (!n) print "none" }' scripts/layers.txt; }

# G-LB-DECISIONS: every decision of §2 is decided and recorded (P0-1)
grep -c '^### D[0-9]*\. .*\[decided\]' $LB      # 17
grep -c '^### D[0-9]*\. .*\[open\]' $LB         # 0
grep -c '^- \*\*Decision:\*\*' $LB              # 17

# G-LB-COVERAGE: every S item has a row in §5.3; every §8 item has a reason; every case named in §5.3 exists;
# every row with a way to break has a mutation record (P4-3)
diff <(sed -n '/^## 4\./,/^## 5\./p' $LB | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' $LB | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)   # empty
sed -n '/^## 8\./,/^## 9\./p' $LB | grep '^- ' | grep -vc 'Reason a command cannot decide:'  # 0
sed -n '/^### 5\.3/,/^## 6\./p' $LB | grep '^| S' | while IFS='|' read -r _ s _ test _; do
  t=$(grep -oE 'test-[a-z-]+\.sh' <<< "$test" | head -n 1); [ -n "$t" ] || continue
  for c in $(grep -oE '`[a-z0-9-]+`' <<< "${test#*$t}" | tr -d '`'); do grep -qF -- "$c" "scripts/$t" || echo "$s: $t has no case $c"; done
done                                            # empty
for s in $(sed -n '/^### 5\.3/,/^## 6\./p' $LB | grep '^| S' | grep -v '| — |' | grep -oE '^\| S[0-9]+' | tr -d '| '); do
  grep -q "^- Mutation check: .*— $s[,;]" $LB || echo "$s: no mutation record"
done                                            # empty

# G-LB-SAME: the outputs of lb-start and HEAD are the same, but for the changes of §9 (S1751, S1687)
w=$(mktemp -d)
scripts/build-plain.sh lb-start "$w/base" && scripts/build-plain.sh HEAD "$w/new"
git show "HEAD:$LB" | sed -n 's/^- Changed output: //p' > "$w/changed.txt"
python3 -B scripts/compare-outputs.py --changed "$w/changed.txt" "$w/base/ozen" "$w/new/ozen" tests/golden samples | tail -n 1
# ^compare: [1-9][0-9]* contexts, [1-9][0-9]* runs, 0 differ, [0-9]+ allowed, 0 stale$
rm -rf "$w"

# G-LB-LOCAL: the clang build and the symbols of the objects (S1752; phase gates)
w=$(mktemp -d)
scripts/build-plain.sh HEAD "$w/g" && CC=clang scripts/build-plain.sh HEAD "$w/c"; echo $?   # 0
n=0; for o in "$w"/g/obj/core/*.o "$w"/c/obj/core/*.o; do sh core/tests/check-symbols.sh "$o" || echo "bad: $o"; n=$((n + 1)); done
echo "objects: $n"                              # no "bad:" line, and objects >= 2
rm -rf "$w"

# G-LB-GOLDEN: each input of §4.2 gained the argument lines of its paths, naming their options (S1688)
while read -r f opt; do
  git show "lb-start:tests/golden/$f.ozen" 2>/dev/null | grep -E '^// args: ' | grep -qF -- "$opt" && { echo "$f: already had $opt"; continue; }
  grep -E '^// args: ' "tests/golden/$f.ozen" | grep -qF -- "$opt" || echo "$f: no line with $opt"
done <<'EOF'
mix/contents-shown --emit steps
composite/part-forms --emit steps
wash/compat-rules --emit schedule
menus/output-contains --emit schedule
until/time-from-data --emit ir
until/boil-egg-done --emit ir
estimates/until-uncut --emit ir
cue/no-time --emit ir
until/no-data --emit ir
sched/heat-direct-attribute --emit ir
record/whole --emit record
record/origins-scale --emit record
record/supplied-kinds --emit record
control/untaken-checks --format sarif
control/skip-in-made --format sarif
api/diag-json-fields --format sarif
record/origin-servings debug requires
result/label-kept debug requires
menus/output-contains debug requires
until/time-from-data --estimates off
until/schedule-range --estimates off
estimates/cut-default --estimates off
estimates/schedule-lowered-wash --warn washInserted
EOF
                                                # empty
for f in menus/output-contains cue/no-time until/no-data; do grep -cxF '// args: check' "tests/golden/$f.ozen"; done  # each 1
git cat-file -e lb-start:tests/golden/estimates/schedule-lowered-wash.ozen; echo $?    # not 0 (a new input)
grep -E '^// args: ' tests/golden/estimates/schedule-lowered-wash.ozen | grep -cE 'debug schedule|--emit schedule'  # 2

# G-LB-GOLDEN-ONLY: the goldens changed are those of §4.2 and of the changed outputs of §9 (S1690)
allowed=$(sed -n '/^### 4\.2/,/^### 4\.3/p' $LB | grep '^| ' | grep -oE '`[a-z-]+/[a-z0-9-]+`' | tr -d '`' | sort -u)
changed=$(git show "HEAD:$LB" | sed -n 's#^- Changed output: tests/golden/\([^ ]*\)\.ozen .*#\1#p' | sort -u)
git diff --name-only lb-start HEAD -- tests/golden | sed -E 's#^tests/golden/##; s#\.(ozen|out)$##' \
  | sort -u | grep -vxF -f <(printf '%s\n' $allowed $changed)    # empty
git diff --diff-filter=D --name-only lb-start HEAD -- tests samples                  # empty
for f in $allowed; do                           # an input of §4.2 gains argument lines only
  git cat-file -e "lb-start:tests/golden/$f.ozen" 2>/dev/null || continue
  cmp -s <(git show "lb-start:tests/golden/$f.ozen" | grep -v '^// args: ') <(grep -v '^// args: ' "tests/golden/$f.ozen") \
    || echo "$f: body changed"
  comm -23 <(git show "lb-start:tests/golden/$f.ozen" | grep '^// args: ' | sort) \
           <(grep '^// args: ' "tests/golden/$f.ozen" | sort) | sed "s#^#$f: lost #"
done                                            # empty

# G-LB-ONE-LIST: the built-in functions are listed once (S1715)
git grep -nE '\{"(ceil|floor|min|max|len|split|volume)", *[0-9]|"(ceil|floor|min|max|len|split|volume)", *"(ceil|floor|min|max|len|split|volume)"' \
      -- core/src ':!core/src/builtins.def' | wc -l   # 0
grep -c '^OZNI_BUILTIN(' core/src/builtins.def                                                                # 7

# G-LB-UNTIL-EST: the estimate of until: is named in the analysis, schedule and output layers only (S1744; P3-9)
for f in $(git grep -lE '\b(until_est|ozni_est_until|until_timed|until_lo|until_hi|step_time_unknown|estimated_steps)\b' \
           -- core/src ':!core/src/sema_int.h'); do
  echo "$f $(layer_of "$f")"
done | awk '{ n++ } $2 !~ /^(analysis|schedule|output)$/ { print "bad: " $0 } END { print "files: " n + 0 }'
                                                # no "bad:" line, and files >= 1

# G-LB-TYP023: TYP023 is emitted only by check-layer files (S1747; P3-9)
for f in $(git grep -l OZNI_D_TYP_untilTarget -- core/src); do echo "$f $(layer_of "$f")"; done \
  | awk '{ n++ } $2 != "check" { print "bad: " $0 } END { print "files: " n + 0 }'
                                                # no "bad:" line, and files >= 1

# G-LB-LAYERS-END: no exception of this plan is left (S1714, S1759; P3-11, P4-4)
grep -cvE '^(#|$)' scripts/layer-exceptions.txt # >= 1 (the C1 and C2 lines)
grep -cP '\tB\t' scripts/layer-exceptions.txt               # 0
grep -cP '\tB\t' scripts/estimates-separate-exceptions.txt  # 0

# G-LB-OWNERS: the moved pieces stay with their owners (S1740, S1745, S1746; P4-3, P4-4)
git grep -ohE '\bozni_schedule\w*' core/src/plan.c | sort -u          # ozni_schedule_best, ozni_schedule_end
git grep -ohE '\bozni_schedule\w*\s*\(' core/src/sched.h | sort -u   # the same two, each with "("
git grep -nE '^static [^(]*[(=]' -- 'core/src/*.h' | grep -v 'static inline'   # empty
git grep -lE 'OZNI_D_EST_|OZNI_D_ASM_estimatedDuration' -- core/src cli/src     # core/src/estimate_stage.c only

# G-LB-SURFACE: no file outside the scope changed (S1753)
for p in stdlib estimates schemas renderers bindings phrases samples core/include VERSION \
         tests/cli core/tests tests/props tests/samples; do
  [ -n "$(git ls-tree -r --name-only lb-start -- "$p" | head -n 1)" ] || echo "no tracked file: $p"
  git diff --quiet lb-start HEAD -- "$p" || echo "changed: $p"
done                                            # empty

# G-LB-TEST-FIRST: self-test before checker, failing at the parent; the plan goal commits (S1755, S1756)
pairs="scripts/test-compare-outputs.sh:scripts/compare-outputs.py scripts/test-compare-outputs.sh:scripts/build-plain.sh
       scripts/test-check-layers.sh:scripts/check-layers.py scripts/test-check-tables.sh:scripts/check-tables.py
       scripts/test-check-severity-table.sh:scripts/check-severity-table.py
       scripts/test-check-lang-items.sh:scripts/check-lang-items.py
       scripts/test-check-estimates-separate.sh:scripts/check-estimates-separate.py
       scripts/test-check-estimates-layer.sh:scripts/check-estimates-layer.py
       scripts/test-check-diag-registry.sh:scripts/check-diag-registry.sh scripts/test-goals.sh:scripts/goals.sh"
# body REV DROP SPARE: scripts/goals.sh at REV without LINT_BASE_MS and without the functions matching DROP but not SPARE; same compares them with blank lines ignored, since a goal function added or removed leaves its blank line
body() { git show "${1}:scripts/goals.sh" | awk -v drop="$2" -v spare="$3" \
  '/^LINT_BASE_MS=/ {next} $0 ~ drop && (spare == "" || $0 !~ spare) {s=1} !s {print} s && /^}/ {s=0}'; }
same() { diff -qB <(body "$1^" "$2" "$3") <(body "$1" "$2" "$3") >/dev/null; }
bad=0 commits=0; declare -A changed last
for pair in $pairs; do last[${pair##*:}]=lb-start; done
for c in $(git rev-list --reverse lb-start..HEAD); do
  commits=$((commits + 1))
  if [[ $(git log -1 --format=%s "$c") == "Plan goals:"* ]]; then
    same "$c" '^goal_G_LB_' '' || { echo "plan goals commit $c changes more of goals.sh"; bad=1; }
    [ -z "$(git diff --name-only "$c^" "$c" -- . ':!scripts/goals.sh' ':!scripts/plan-goals.txt' ':!.rulesync' ':!plans' \
            ':!CLAUDE.md' ':!AGENTS.md' ':!.cursor' ':!.github/copilot-instructions.md')" ] \
      || { echo "plan goals commit $c changes other files"; bad=1; }
    continue
  fi
  for pair in $pairs; do
    t=${pair%%:*} k=${pair##*:}
    if [ "$k" = scripts/goals.sh ]; then same "$c" '^goal_G_' '^goal_G_CORE_DIAG_APPEND[(]' && continue
    else git diff --quiet "$c^" "$c" -- "$k" && continue; fi
    prev=${last[$k]}; last[$k]=$c; changed[$k]=1
    [ -n "$(git log --format=%H "$prev..$c^" -- "$t")" ] || { echo "$c changes $k with no self-test change before"; bad=1; continue; }
    w=$(mktemp -d); git worktree add -q --detach "$w" "$c^" || { echo "cannot check out the parent of $c"; bad=1; continue; }
    out=$(cd "$w" && bash "$t" 2>/dev/null | tail -n 1)
    [[ $out =~ ^([A-Za-z0-9-]+:\ )?[0-9]+\ cases,\ [1-9][0-9]*\ failed$ ]] || { echo "$t at the parent of $c: '$out'"; bad=1; }
    git worktree remove --force "$w"
  done
done
for pair in $pairs; do k=${pair##*:}; [ -n "${changed[$k]:-}" ] || { echo "never changed: $k"; bad=1; }; done
echo "test-first: $commits commits, ${#changed[@]} checkers, $bad"   # test-first: N commits, 10 checkers, 0 — and no other line

# G-LB-LINT-TIME: the lint stays within the budget of Q32 (S1754)
git show "HEAD:$LB" | grep -oE '^- P0-2 record:.*LINT_BASE_MS=[0-9]+' | grep -oE '[0-9]+$'   # equals LINT_BASE_MS of goals.sh
for i in 1 2 3; do s=$(date +%s%N); scripts/goals.sh --lint >/dev/null; echo $(( ($(date +%s%N) - s) / 1000000 )); done \
  | sort -n | sed -n 2p                         # <= LINT_BASE_MS + 2000

# G-LB-DOCS: the documents name the layers and the new scripts (S1757)
grep -cE 'base.*check.*analysis.*schedule.*output.*driver.*entry' core/README.md   # >= 1
for w in scripts/layers.txt estimate_stage.c; do grep -cF "$w" core/README.md; done          # each >= 1
for w in scripts/check-layers.py scripts/layer-exceptions.txt scripts/check-tables.py scripts/compare-outputs.py \
         scripts/build-plain.sh; do
  grep -cF "$w" CONTRIBUTING.md
done                                            # each >= 1

# G-LB-CI: the newest push runs of ci.yml and agents.yml, and the newest hand run of ci.yml,
# on a commit that differs from HEAD only under plans/, succeeded (S1758; P4-2, P4-4)
for spec in "ci.yml push" "agents.yml push" "ci.yml workflow_dispatch"; do
  set -- $spec
  r=
  for sha in $(git log --format=%H -n 30 HEAD); do
    git diff --quiet "$sha" HEAD -- . ':!plans/' || continue
    r=$(gh run list --workflow "$1" --event "$2" --commit "$sha" --limit 1 --json conclusion --jq '.[0].conclusion // empty')
    [ -n "$r" ] && break
  done
  echo "$1 $2 ${r:-none}"
done                                            # exactly: "ci.yml push success", "agents.yml push success", "ci.yml workflow_dispatch success"

# G-LB-ALL: the lint, the standing goals of §5.1 that run here, and every G-LB-* above pass
scripts/goals.sh --lint; echo $?                # 0
scripts/goals.sh --local G-CORE-LAYERS G-CORE-TABLES G-TYPE-SEVERITY-TABLE G-CORE-LANG-ITEMS \
  G-CORE-ESTIMATES-SEPARATE G-CORE-DIAG-APPEND G-CORE-DIAG-REGISTRY G-REPO-SELFTEST-COVERAGE; echo $?  # 0
```

- When a test fails, the test is not loosened: the cause is found, and a mismatch with the spec is reported to the user. A difference in `G-LB-SAME` is a bug of the move, except in the contexts of Q34, where it is recorded with its reason (D276).
- `G-LB-SAME`, `G-LB-LOCAL`, the goldens and the self-tests are the machine check of "no output changed"; `G-CORE-LAYERS` and `G-CORE-TABLES` are the machine check of the boundaries. Only the pushes and hand starts and the readability of the new files go to §8.
- P0-3 runs `body` of `G-LB-TEST-FIRST` on today's `scripts/goals.sh` and records in §9 that the form for the checker keeps `goal_G_CORE_DIAG_APPEND` and no other `goal_G_*` function, and that the form for `Plan goals:` drops nothing.

### 5.3 Coverage table

| S item | Aspect | Test or goal | Way to break | Main task |
| --- | --- | --- | --- | --- |
| S1671 | normal, real path (the commit, not the working tree) | `test-compare-outputs.sh` `build-from-rev` | read the working tree instead of `git archive` | P1-1 |
| S1672 | prerequisite fixed | `test-compare-outputs.sh` `flags-from-cmake` (reads the release flags of core/CMakeLists.txt and finds each in the script's call) | drop `-Werror` | P1-1 |
| S1673 | prerequisite fixed | `test-compare-outputs.sh` `embedded-std` (compares with the output of scripts/concat-std.sh) | embed the files in another order | P1-1 |
| S1674 | repeatability | `test-compare-outputs.sh` `build-twice` | define the build time in the program | P1-1 |
| S1675 | other compiler | `test-compare-outputs.sh` `cc-clang`; `G-LB-LOCAL` | ignore `CC` | P1-1 |
| S1676 | normal | `test-compare-outputs.sh` `same-programs`, `stdout-differs`, `stderr-differs`, `status-differs`, `file-differs`, `file-missing` | drop one of the five parts from the digest | P1-1 |
| S1677 | data completeness | `test-compare-outputs.sh` `contexts-from-args`, `contexts-from-expect`, `ast-per-file`, `entries-count` | skip the `expect.yaml` runs | P1-1 |
| S1678 | real path | `test-compare-outputs.sh` `as-written` | run the stripped context only | P1-1 |
| S1679 | data completeness | `test-compare-outputs.sh` `paths-count`, `combined-masks`, `render-stand-in`, `init-folder` | remove `build --format sarif` from the table | P1-1 |
| S1680 | real path (options) | `test-compare-outputs.sh` `option-paths` | remove the unknown option path | P1-1 |
| S1681 | prerequisite fixed | `test-compare-outputs.sh` `header-new-emit`, `usage-new-debug` | skip the header and the usage | P1-1 |
| S1682 | real path | `test-compare-outputs.sh` `absolute-path` (a fake program that prints its arguments and environment) | call the programs with absolute paths | P1-1 |
| S1683 | time | `test-compare-outputs.sh` `hang` (a fake program that sleeps) | run without a time limit | P1-1 |
| S1684 | normal (report) | `test-compare-outputs.sh` `diff-shown` | print only the count | P1-1 |
| S1685 | boundary (0) | `test-compare-outputs.sh` `empty-input`, `no-runs` | exit 0 with no context | P1-1 |
| S1686 | not counted, stale, malformed | `test-compare-outputs.sh` `changed-allowed`, `changed-stale`, `changed-no-reason`, `changed-not-alloc` | accept any context | P1-1 |
| S1687 | real path | `G-LB-SAME`; P1-1 records a run with a fake changed-output line committed to a scratch branch | read the working tree's plan | P1-1 |
| S1688 | data completeness | `G-LB-GOLDEN`; `G-CORE-GOLDEN` | remove an added line | P1-2 |
| S1689 | separation | `G-REPO-SEPARATION`, `G-REPO-RED-FIRST` | put an implementation change into a golden commit | P1-2 |
| S1690 | negative | `G-LB-GOLDEN-ONLY` | change a golden outside §4.2 | every task |
| S1691 | normal | `test-check-severity-table.sh` `code-unregistered` | restore `known.update` | P1-3 |
| S1692 | normal | `test-check-severity-table.sh` `category-differs`, `name-differs`, `severity-differs`, `code-other-registered` | compare the severity only | P1-3 |
| S1693 | reverse | `test-check-severity-table.sh` `registry-without-check` | skip the reverse loop | P1-3 |
| S1694 | not applying | `test-check-severity-table.sh` `all-agree` | report every std check | P1-3 |
| S1695 | real path | `G-TYPE-SEVERITY-TABLE` | drop the new part of the summary | P1-3 |
| S1696 | data completeness | `test-check-lang-items.sh` `def-read`, `untracked-ignored` | read `*.c` and `*.h` only | P1-4 |
| S1697 | real path | `test-check-lang-items.sh` `def-include` | fail on the include line | P3-10 |
| S1698 | normal, not applying | `test-check-lang-items.sh` `def-literal-undeclared`, `def-literal-declared` | skip `.def` literals | P1-4 |
| S1699 | unchanged result | `test-check-estimates-separate.sh` `today-summary`; P1-5 runs the goal at the parent and at the commit and records the diff (empty) | change the summary format in the move | P1-5 |
| S1700 | boundary | `test-check-estimates-separate.sh` `plan-c-malformed`, `plan-c1-ok`, `plan-c2-ok` | accept `C` | P1-5 |
| S1701 | normal, not applying | `test-check-estimates-separate.sh` `upper-case-word`, `underscore-word`, `inside-word` | keep `\b` | P1-5 |
| S1702 | not applying | `test-check-estimates-separate.sh` `estimate-files-skipped` | skip only `estimate.c` | P1-5 |
| S1703 | persistence (after the plan) | `test-check-estimates-separate.sh` `plan-b-malformed`, `test-check-layers.sh` `plan-b-malformed` | accept `B` | P3-11 |
| S1704 | data completeness | `test-check-layers.sh` `file-not-listed`, `listed-missing`, `layer-unknown`, `gen-unknown` | skip files not in the table | P1-6 |
| S1705 | normal, not applying | `test-check-layers.sh` `edge-right`, `edge-left`, `edge-same` | compare the layers the other way | P1-6 |
| S1706 | real path (headers) | `test-check-layers.sh` `inline-in-header-right`, `macro-body-right`, `declaration-only` | skip header bodies | P1-6 |
| S1707 | real path | `test-check-layers.sh` `include-right`, `include-def-right` | count `.h` includes only | P1-6 |
| S1708 | normal, not applying | `test-check-layers.sh` `diag-in-output`, `diag-count-ok` | skip rule diag | P1-6 |
| S1709 | normal, prerequisite fixed, not applying | `test-check-layers.sh` `ask-in-check`, `ask-name-missing`, `ask-in-output-ok` | pass when one name is missing | P1-6 |
| S1710 | normal, not applying | `test-check-layers.sh` `est-other-code`, `est-own-code` | skip rule est | P1-6 |
| S1711 | boundary, malformed | `test-check-layers.sh` `exception-stale`, `exception-malformed`, `exception-plan-c`, `exception-no-reason`, `empty-input` | ignore stale exceptions | P1-6 |
| S1712 | real path, boundary | `G-CORE-LAYERS`; `test-check-layers.sh` `no-edges` | print 0 edges as a pass | P1-6 |
| S1713 | data completeness | P1-6 condition: the check with an empty exception file finds exactly the lines of scripts/layer-exceptions.txt (an empty diff); §9 record | — | P1-6 |
| S1714 | end state | `G-LB-LAYERS-END` | leave one B line | P3-11 |
| S1715 | normal, unchanged output | `G-LB-ONE-LIST`; `G-LB-SAME` | keep the old list of `sema.c` beside the include | P2-2 |
| S1716 | normal, unchanged output | `G-LB-SAME` (the goldens of `tests/golden/removed`); `G-CORE-TABLES` (S1725) | drop a row of `removed.def` | P2-2 |
| S1717 | normal, unchanged output | `G-LB-SAME` (the combined masks, `render`); `G-API-FORMATS`, `G-API-SCHEMA` | swap two bits in `emit.def` | P2-2 |
| S1718 | normal | `test-check-tables.sh` `emit-header-differs` | skip the header | P2-5 |
| S1719 | normal | `test-check-tables.sh` `reserved-differs` | compare the counts only | P2-5 |
| S1720 | normal | `test-check-tables.sh` `stay-reserved-missing` | skip the reference | P2-5 |
| S1721 | normal | `test-check-tables.sh` `options-field-missing`, `options-row-several-fields` | read one field per row | P2-5 |
| S1722 | normal | `test-check-tables.sh` `options-flag-differs` | skip the flags | P2-5 |
| S1723 | normal | `test-check-tables.sh` `conditions-differ` | skip `main.c` | P2-5 |
| S1724 | normal | `test-check-tables.sh` `needs-differs` | skip the reference | P2-5 |
| S1725 | normal | `test-check-tables.sh` `removed-reference-differs` | compare the first column only | P2-5 |
| S1726 | real path (bindings) | `test-check-tables.sh` `binding-mask-differs` | skip the bindings | P2-5 |
| S1727 | normal | `test-check-tables.sh` `layer-row-missing`, `layer-row-twice` | skip the registry | P2-5 |
| S1728 | boundary (0), not applying | `test-check-tables.sh` `tables-agree`, `empty-input`, `table-empty` | pass a table of 0 rows | P2-5 |
| S1729 | data completeness | `test-check-diag-registry.sh` `category-from-layers` | keep the handwritten list | P2-4 |
| S1730 | normal, unchanged output | `G-LB-SAME` (usage, option paths, debug options); `test-check-tables.sh` `options-flag-outside-table` | write one flag outside the table | P2-3 |
| S1731 | document | `G-CORE-TABLES` (S1721) | delete the row | P2-5 |
| S1732 | document | `test-check-tables.sh` `concept-table-present` | put the table back | P2-5 |
| S1733 | data completeness | `test-check-tables.sh` `layer-row-missing`; `G-CORE-TABLES` | delete one category row | P2-4 |
| S1734 | normal, unchanged output | `G-LB-SAME` (the `estimates` line and the levels of `NAM018`); `G-API-ESTIMATES-LAYER` | give `ASM010` the layer `SCHEDULE` | P2-4 |
| S1735 | data completeness | `test-check-estimates-layer.sh` `codes-from-table` | keep the handwritten codes | P2-4 |
| S1736 | normal, first commit | `test-goals.sh` `diag-layers-deleted-line`, `diag-layers-first-commit` | read `diag_codes.def` only | P2-4 |
| S1737 | placement | `G-CORE-LAYERS` (the dir exceptions of the two names removed); `G-LB-SAME` | move the function back | P2-1 |
| S1738 | placement, order | `G-CORE-LAYERS` (rule diag, no exception for output files); `G-LB-SAME` (the SCH levels of the estimated schedules) | emit after the window of `schedule_dish` | P3-1 |
| S1739 | placement | `G-CORE-LAYERS` (rule ask on the check function); `G-LB-SAME` | write the text from the check function | P3-1 |
| S1740 | compiler rule | `G-LB-LOCAL` (gcc and clang with `-Werror`); `G-CORE-FLAGS` in CI; `G-LB-OWNERS`; P3-2 condition `git grep -nE '^static [^(]*[(=]' -- 'core/src/*.h'` gives only `static inline` lines | define a `static` table in `sema_int.h` | P3-2 |
| S1741 | placement | `G-CORE-LAYERS` (`dish.c` in the driver layer); `G-CORE-UNIT` | leave `ozni_sema_run` in `sema.c` | P3-3 |
| S1742 | placement | `G-CORE-LAYERS` (rule dir: no check file includes `sched.h`) | include `sched.h` in `sema.c` | P3-4 |
| S1743 | placement | `G-CORE-LAYERS` (rule dir: `plan.c` → output is an edge to the right) | call `steps_json` from `plan.c` | P3-5 to P3-7 |
| S1744 | placement (data) | `G-LB-UNTIL-EST`; `G-LB-SAME` (the IR text of the estimated nodes, `SCH012`, the record) | write the time at check time again | P3-5, P3-9 |
| S1745 | placement | `G-CORE-LAYERS` (`plan.c` uses `ozni_schedule*` only); `G-LB-OWNERS`; `G-LB-SAME` (all schedules) | keep the scoring in `plan.c` | P3-8 |
| S1746 | placement | `G-CORE-LAYERS` (rules dir and est); `G-LB-OWNERS` | call `ozni_estimate_until` from the check part | P3-9 |
| S1747 | placement | `G-LB-TYP023`; `G-LB-SAME` (the goldens of `TYP023`) | move `TYP023` with the estimate | P3-9 |
| S1748 | placement, order | `G-LB-SAME` (`debug fields`); `tests/cli/lr-debug-fields.sh` (`G-CLI-TESTS`); `G-CORE-LAYERS` (the C1 exception) | include the file at the end of `fields.def` | P3-10 |
| S1749 | placement | `G-CORE-ESTIMATES-SEPARATE` (the B lines removed); `G-CORE-LANG-ITEMS` (S1697) | leave a description naming heating | P3-10 |
| S1750 | symbols, unit test | `G-LB-LOCAL`; `G-API-EXPORTS`, `G-CORE-UNIT` in CI | drop the prefix of a moved helper | P3-2 to P3-10, P4-2 |
| S1751 | unchanged output | `G-LB-SAME` at each task | change one message text | every task |
| S1752 | other compiler, symbols | `G-LB-LOCAL` | add a global without prefix | phase gates |
| S1753 | negative | `G-LB-SURFACE` | touch `stdlib/prelude.ozen` | every task |
| S1754 | cost | `G-LB-LINT-TIME` | add `sleep 3` to `scripts/check-layers.py` | P1-7, P2-6, P3-11 |
| S1755 | order | `G-LB-TEST-FIRST` | commit a checker before its self-test | every task with a checker |
| S1756 | order, completeness | `G-LB-TEST-FIRST` | add a goal in a `Plan goals:` commit that also edits a checker | P0-3, P4-5 |
| S1757 | document | `G-LB-DOCS` | remove the line from `core/README.md` | P4-1 |
| S1758 | real path (CI) | `G-LB-CI` (a failing job fails it) | — | P4-2, P4-4 |
| S1759 | end state | `G-LB-LAYERS-END` | leave one B line | P3-10 |

Audit of the first draft (2026-12-06, an independent subagent, 30 findings, all taken; 12, 14 and 26 in part): the order of the self-test lines (D264, F21); the includes of the estimates tables against three gates (D271–D273, S1697, S1702, S1748, S1749); the word boundary of `FIELD_HEATING` (S1701, F15); the initial exceptions counted on today's files and `OZNI_D_COUNT` (S1708, S1713, F7, F16); the conditions and `@needs` as two comparisons (S1723, S1724); the built-ins of `resolve.c` (S1715, F11); the option paths (S1680, F25); the combined masks and `render` (S1679, F23); the golden lines as written (S1678, F22); the emit kinds read from the header (S1681); the limits of Q34 and the order of its commits (S1686, D276); the count of entries and the time limit of a run (S1677, S1683); the clang build and the symbols of the objects (S1752; the sanitizer builds are not taken: they belong to the CI configurations); the flags and the embedded files of the plain build (S1672, S1673); `init` (S1679); the commits `Plan goals:`, the goal functions that change with their checker, the pairs, their counts and the summary at the parent (D264, S1755, S1756); the names of the estimate of `until:` (S1744, F19); the options of the goldens (S1688); `null` from `gh` and the push runs of the plan's commits (G-LB-CI, F24); the pathspecs and the goldens changed (S1690, S1753); `E ≥ 1` and the ten tables (S1712, S1728); the first commit of `diag_layers.def` (S1736, F26); the cases where nothing must be found (S1694, S1698, S1705, S1709, S1710, S1728); the request names (S1709); header and macro bodies (S1706); the marks accepted after the plan (S1703); the compilers of the schedule-class jobs (D268; the toolchains of `toolchain.txt` are not installed here, so the CI run of P4-2 stays the first try); the cost of the build cases (R8); `core/README.md` and the rows of the Options table (S1757, S1721); tracked files only (S1696); the columns of `removed.def` (S1716); the §8 items a command decides (G-LB-COVERAGE, S1699, S1754, S1686).

---

## 6. Phases and tasks

Status is reported per phase and per kind of check. Example: "Phase 3: `G-LB-SAME` 0 differ at P3-4; the lint goals pass in the hook. CI: not pushed."

Each task that changes a checker commits the self-test cases first (D264) and records in §9 the mutation checks of its rows. A goal function that wants a checker's summary changes in the commit of its checker. Each task that moves code ends with `G-LB-SAME`, `G-LB-GOLDEN-ONLY`, `G-LB-SURFACE` and the lint, and records the result in §9.

### Phase 0 — Decisions and preparation (no change)

- **P0-1** Decide D260–D276 with the user and write the decisions into this file. Done when: `G-LB-DECISIONS` gives 17, 0, 17.
- **P0-2** Start. Precondition: the user asked to start; `git status --short` is empty; `git merge-base --is-ancestor 699f76f9 HEAD` exits 0. Set the tag `lb-start`. Record in §9, in a line starting `- P0-2 record:` that ends with `LINT_BASE_MS=<median>`: three runs of `scripts/goals.sh --lint`; then two hand builds of `lb-start` and `cmp` of them (S1674); the counts of contexts and runs of review r4's matrix on `lb-start` against itself (0 differ); the exact argument lines of §4.2; the findings of the prototype of `scripts/check-lang-items.py` on the `.def` files (S1698). Done when: `git tag -l lb-start` prints `lb-start`; `grep -c '^- P0-2 record:' plans/ozen-layer-boundaries.md` gives 1.
- **P0-3** Goals, in a commit whose subject starts with `Plan goals:`. Turn §5.2 into `goal_G_LB_*` with `LINT_BASE_MS` from P0-2; write `scripts/plan-goals.txt`; add this plan to the list of plans in `.rulesync/rules/overview.md` with the sentence `In progress: its goals are in scripts/plan-goals.txt.` and the prefix `G-LB-*`, remove "Every plan below has ended", and generate the agent files (`scripts/rulesync.sh generate`, or by hand as in the earlier plans when `npx` fails); run `body` on today's `scripts/goals.sh` and record it (§5.2). Done when: `scripts/goals.sh --list` lists every `G-LB-*` of §5.2; `G-LB-DECISIONS` passes; `scripts/goals.sh --lint` exits 0.

### Phase 1 — The nets and the gate holes

- **P1-1** L1: `scripts/test-compare-outputs.sh` (the cases of S1671–S1686, with fake programs and a real build of `HEAD`); then, in the next commit, `scripts/build-plain.sh`, `scripts/compare-outputs.py` and the line `scripts/compare-outputs.py scripts/test-compare-outputs.sh` of `scripts/selftests.txt` (with `scripts/build-plain.sh` covered by the same self-test). Done when: `bash scripts/test-compare-outputs.sh | tail -n 1` matches `^[1-9][0-9]* cases, 0 failed$`; `G-LB-SAME` passes with 0 allowed; `G-LB-LOCAL` passes; `G-REPO-SELFTEST-COVERAGE` and `G-REPO-GATES-NEED` pass; mutations recorded.
- **P1-2** L2: the argument lines of §4.2, one commit per path, each followed by its line in `scripts/red-first-exceptions.txt`. Done when: `G-LB-GOLDEN` and `G-LB-GOLDEN-ONLY` pass; `scripts/run-golden.sh` passes with the program of `scripts/build-plain.sh HEAD`; `G-REPO-SEPARATION` passes; `G-LB-SAME` passes.
- **P1-3** L3, severity: the cases of S1691–S1694; then `scripts/check-severity-table.py` with `goal_G_TYPE_SEVERITY_TABLE` wanting the new part (S1695). Done when: the self-test ends with `0 failed`; `G-TYPE-SEVERITY-TABLE` passes; mutations recorded.
- **P1-4** L3, language items: the cases of S1696, S1698; then `scripts/check-lang-items.py`, and for each finding of P0-2 a fix in the table or a reasoned line of `scripts/lang-items-allow.txt`. Done when: the self-test ends with `0 failed`; `G-CORE-LANG-ITEMS` passes; mutations recorded.
- **P1-5** L3, estimates separate (D271): first `scripts/test-check-estimates-separate.sh` with the cases of today's rules (`today-summary`); then, in the next commit, `scripts/check-estimates-separate.py`, its line in `scripts/selftests.txt` and the goal calling it (S1699: the summary at the parent and at the commit are equal, recorded); then the cases of S1700–S1702; then the checker, the three `C` lines as `C1`, and the three `FIELD_HEATING` lines as B. Done when: the self-test ends with `0 failed`; `G-CORE-ESTIMATES-SEPARATE` passes; mutations recorded.
- **P1-6** L4: `scripts/test-check-layers.sh` (S1704–S1712); then `scripts/check-layers.py` with its line in `scripts/selftests.txt`, `scripts/layers.txt`, `scripts/layer-exceptions.txt` (S1713), `goal_G_CORE_LAYERS` and its line in `scripts/lint.txt`. Done when: the self-test ends with `0 failed`; `G-CORE-LAYERS` passes; `python3 -B scripts/check-layers.py --exceptions /dev/null` lists exactly the lines of `scripts/layer-exceptions.txt` (compared by rule, file and name: `diff` empty); `G-REPO-SETUP`, `G-REPO-GATES-NONEMPTY`, `G-REPO-GATES-NEED` pass; mutations recorded.
- **P1-7** Gate: every `G-LB-*` that does not need CI or the end state, the lint, the standing goals of §5.1 that run here. Done when: `G-LB-SAME`, `G-LB-LOCAL`, `G-LB-GOLDEN`, `G-LB-GOLDEN-ONLY`, `G-LB-SURFACE`, `G-LB-TEST-FIRST` (its line "never changed" allowed for the checkers of later phases), `G-LB-LINT-TIME` pass; `scripts/goals.sh --lint` exits 0.

### Phase 2 — The tables

- **P2-1** L5: move `ozni_decl_word` and `ozni_default_limits` (S1737), removing their layer exceptions in the same commit. Done when: `G-CORE-LAYERS` passes with fewer exceptions (recorded); `G-LB-SAME` passes.
- **P2-2** L6, X macros: `builtins.def`, `removed.def`, `emit.def` (S1715–S1717), one commit each, with the exceptions of `scripts/estimates-separate-exceptions.txt` (the line of `resolve.c:943` marked C1) updated in the same commit. Done when: `G-LB-SAME` passes after each; `G-LB-ONE-LIST` and `G-CORE-ESTIMATES-SEPARATE` pass.
- **P2-3** L6, the Options table of `cli/src/main.c` (S1730). Done when: `G-LB-SAME` passes (with the option paths of S1680).
- **P2-4** L7: the cases of S1729, S1735, S1736 in their self-tests; then `core/src/diag_layers.def`, the predicate of `estimate.c` (S1734), `scripts/check-estimates-layer.py`, `scripts/check-diag-registry.sh`, and `G-CORE-DIAG-APPEND` (in a commit of its own, after the case of `scripts/test-goals.sh`); the layer exceptions of `levels.c` removed. Done when: the self-tests end with `0 failed`; `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, `G-CORE-LAYERS` pass; `G-LB-SAME` passes; mutations recorded.
- **P2-5** L6, table checks: `scripts/test-check-tables.sh` (S1718–S1728, S1732); then `scripts/check-tables.py` with its line in `scripts/selftests.txt`, the row `estimates` of the reference (S1731), the link of `docs/concept.md` (S1732), `goal_G_CORE_TABLES` and its line in `scripts/lint.txt`. Done when: the self-test ends with `0 failed`; `G-CORE-TABLES` passes; `G-DOCS-STRUCTURE`, `G-DOCS-LINKS` pass; mutations recorded.
- **P2-6** Gate: as P1-7. Done when: the goals of P1-7 and `G-CORE-TABLES` pass.

### Phase 3 — The split

Each task moves code only; its commit updates `scripts/layers.txt` and `scripts/layer-exceptions.txt`. Done when, for each task: `G-LB-SAME` passes; `G-CORE-LAYERS` passes with fewer or the same exceptions (§9 records the count); `scripts/build-plain.sh HEAD` builds with `-Werror`.

- **P3-1** L8: the four diagnostics of `schedule_text` emitted by the schedule stage inside the window of `schedule_dish` (S1738); `check_coverage` split (S1739).
- **P3-2** L9: `sema_int.h` with the shared types (S1740); the two shared tables as `extern const` (D268).
- **P3-3** L9: `dish.c` (S1741), with the prefix `ozni_sema_` for the functions it calls (D268).
- **P3-4** L9: `plan.c` (S1742); the three writer calls move to the driver.
- **P3-5** L9: `ir_out.c`, with the time of the estimated nodes written by the output stage (I15, S1744).
- **P3-6** L9: `record_out.c` (S1743).
- **P3-7** L9: `plan_out.c` (S1743).
- **P3-8** L10: the policy and the scoring in `sched.c` (S1745).
- **P3-9** L11: `estimate_stage.c`; the checks queue requests, the analysis stage decides and emits `EST001`, `EST002`, `ASM010` (S1746), copying `trail` and `quiet` of each request; `SCH012`, the lowering of SCH and `RO_ESTIMATE` read the table from the schedule and output stages; `TYP023` stays in the check part (S1747); the read of `until.food` stays in one place of the output. Also done when: `G-LB-UNTIL-EST` and `G-LB-TYP023` pass.
- **P3-10** L12: the case of S1697; then `scripts/check-lang-items.py`; then `estimate_fields.def`, `estimate_items.def`, the check of the heating section in `estimate_stage.c`, the four descriptions reworded, the C1 layer exceptions of D272 and D273 (S1748, S1749); the B lines of `scripts/estimates-separate-exceptions.txt` removed. Also done when: `grep -cP '\tB\t' scripts/estimates-separate-exceptions.txt` gives 0; `G-CORE-LANG-ITEMS` passes.
- **P3-11** End of the moves: the cases of S1703; then the two checkers accept only `C1` and `C2`. Gate: as P2-6, and `G-LB-LAYERS-END`, `G-LB-LOCAL` pass.

### Phase 4 — Documents, CI and the end

- **P4-1** `core/README.md` (the layers in their order, `scripts/layers.txt`, the new files, `estimate_stage.c` in place of the line on `src/estimate.c`) and `CONTRIBUTING.md` (the new scripts and lists). Done when: `G-LB-DOCS` passes; `scripts/goals.sh --lint` exits 0.
- **P4-2** First CI runs. Ask the user before the push and before the hand start (D260); run `G-REPO-NOREPLY`; push; start `gh workflow run ci.yml --ref main`; read the runs. If a goal fails in CI (`G-CORE-GOLDEN`, `G-API-EXPORTS`, `G-CORE-UNIT`, `G-CORE-FLAGS`, `G-CORE-PURE`, the schedule-class jobs and the others that need `cmake` or other compilers run only there), the task stops, and §9 records the cause and the user's answer before the next push. Done when: `G-LB-CI` passes; `git rev-parse origin/main` equals `git rev-parse HEAD`.
- **P4-3** Coverage audit: compare §9 with the S items and §5.3; judge each §8 item again; ask an independent subagent the audit question of the verifiable-plan method, with the sources of the self-tests; add tests or write the reason in §9. Done when: `G-LB-COVERAGE` gives empty, 0, empty and empty; §9 has a line `- Coverage audit: <k> findings, <m> taken`.
- **P4-4** Final gate: ask the user before the push; push; run every goal of §5; record in §9. Done when: `G-LB-ALL`, `G-LB-SAME`, `G-LB-LAYERS-END`, `G-LB-TEST-FIRST` and `G-LB-CI` pass and §9 has the record.
- **P4-5** End, in a commit whose subject starts with `Plan goals:`: remove every `goal_G_LB_*` and `LINT_BASE_MS`; leave `scripts/plan-goals.txt` with its header only; in `.rulesync/rules/overview.md`, drop the in-progress sentence and put back "Every plan below has ended"; generate the agent files; set the tag `lb-end`; record `- Retired goals: <date>, <commit>` in §9; ask the user before the push. Done when: `grep -c '^goal_G_LB_' scripts/goals.sh` gives 0; `grep -c '^G-' scripts/plan-goals.txt` gives 0; `G-REPO-SETUP` passes; `grep -c 'Every plan below has ended' CLAUDE.md` gives 1; `git tag -l lb-end` prints `lb-end`.

---

## 7. Dependencies between tasks

- P0-1 → P0-2 → P0-3 → Phase 1.
- P1-1 first: every later task uses `G-LB-SAME`. P1-2 after P1-1 (the comparison then runs the new lines too).
- P1-3, P1-4 and P1-5 are independent of each other; P1-4 before P2-2 (the X macros move literals into `.def` files); P1-5 before P2-2 (the moved lines are then seen with `_`).
- P1-6 after P1-5; P2-1 after P1-6 (it removes exceptions).
- P2-3 before P2-5 (S1721 and S1722 read the table of `main.c`).
- P2-4 before P2-5 (S1727 reads `diag_layers.def`) and before P3-9 (rule est).
- Phase 3 in the order of D269; P3-9 and P3-10 after P2-4; P3-11 after P3-10.
- P4-1 after P3-11; P4-2 after P4-1 and the user's answer; P4-3, P4-4 and P4-5 last, in this order.

---

## 8. Checks handed to the user

- Each push and each hand start of a workflow — Reason a command cannot decide: a push publishes and a hand start spends CI time, which the user decides (D260).
- Whether the new files read well as layers (the names, the size of the `sema.c` left, the interface of `sema_int.h`) — Reason a command cannot decide: the layer check and the comparison decide the direction and the outputs, and §9 records the sizes, but whether a boundary helps a reader is a judgment.

---

## 9. Facts to record during the work

- P0-2: one line `- P0-2 record: <commit of lb-start>; … LINT_BASE_MS=<median>`, then the lint times; the two builds and their `cmp`; the counts of contexts and runs of the comparison of `lb-start` with itself; the argument lines of §4.2; the findings of `check-lang-items.py` on the `.def` files.
- P0-3: the check of `body` on today's `scripts/goals.sh`.
- Each task: the mutation checks, one line each: `- Mutation check: <test> — <S item>, <way to break>: <how it failed>. Restored: pass`.
- Each task of Phases 2 and 3: `- <task>: compare: <C> contexts, <R> runs, 0 differ, <A> allowed; layer exceptions <n>`; at P3-2 to P3-10, the lines of `sema.c` and of each new file.
- Q34: each allowed difference, one line, in the commit of the move (D276): `- Changed output: <context> | <path> | <reason>`, the context starting with `tests/golden/…/NAME.ozen`.
- P1-6: the number of layer exceptions by rule and plan (S1713).
- P1-7, P2-6, P3-11, P4-2, P4-4: the gate results.
- P4-3: `- Coverage audit: <k> findings, <m> taken`, and each finding not taken with its reason.
- P4-5: `- Retired goals: <date>, <commit>`, then the goals removed.

---

## 10. Risks

- **R1** A move changes the order of the diagnostics with equal keys (F10). Detection: `G-LB-SAME` compares every diagnostic of every context; the one tie of today's goldens (`LIN005`) is among them.
- **R2** A move changes the number of allocations, so the outputs of `--fail-alloc-at` change (F3, Q34). Mitigation: D276 and S1686 allow only those contexts, each with its reason; a difference elsewhere is a bug.
- **R3** The comparison misses a branch no input reaches (rare errors, out of memory). Mitigation: the goldens of §4.2, the option paths, the review of each move against the layer check.
- **R4** `scripts/check-layers.py` reads C with regular expressions (F8); a new form of definition gives a false finding or misses a use. Detection: its self-test with each form found at P1-6; a miss in a split shows as a remaining layer exception that is not stale.
- **R5** The CI-only goals (`G-CORE-GOLDEN` in four configurations, `G-API-EXPORTS`, `G-CORE-UNIT`, `G-CORE-FLAGS`, the schedule-class compilers) run only at P4-2, after many commits. Mitigation: `G-LB-LOCAL` builds with gcc and clang and checks the symbols at each phase gate; D268 avoids header statics; a failure at P4-2 stops the task.
- **R6** `scripts/rulesync.sh generate` needs `npx`; when it fails, the agent files are copied by hand. Detection: `G-REPO-RULESYNC` in the `agents` job after each push.
- **R7** The lint grows by the layer check and the table checks (about 0.4 s, F8, F12). Detection: `G-LB-LINT-TIME` at each phase gate.
- **R8** The self-test of `scripts/compare-outputs.py` builds the real program (about 9 s a build), in `G-REPO-SELFTESTS` and at each parent that `G-LB-TEST-FIRST` checks. Mitigation: the build cases share one build per run; `G-LB-TEST-FIRST` runs only for commits that change a checker.

### Records

- P0-2 record: 5ecbd226 (the tag `lb-start` set on 2026-12-06 on `5ecbd226`, the commit of this file, which contains `699f76f9`; the working tree was clean); lint times 4601, 4582 and 4569 ms, median 4582 ms, budget of Q32 6582 ms; LINT_BASE_MS=4582
  - This machine has `node`, `npx`, `gh`, `gcc` 16.2.1, `clang` 23.1.5, `nm` and `jq`; it lacks `cmake`, `ctest`, `swiftc`, `java`, `emcc`, `google-chrome`, pyyaml, jsonschema and openpyxl, as at the gate escapes plan.
  - Lint (`scripts/goals.sh --lint`): exit 0 in each of the three runs.
  - Two hand builds of `lb-start` (a draft of `scripts/build-plain.sh`, one object per source, 4.9 s each on 16 cores): `cmp` identical, 869,584 bytes, the size review r4 measured (S1674). The program's `debug embedded-std` and `debug embedded-estimates` equal `scripts/concat-std.sh stdlib` and `scripts/concat-std.sh estimates` (S1673).
  - Review r4's matrix (`k8-02-matrix.py`) on the two programs of `lb-start`: 1274 contexts, 55,430 runs, 0 differ (16.6 s and 16.9 s, about 265 s of CPU each).
  - The argument lines of §4.2, each tried on the program of `lb-start` (exit status, and the part of the output that shows the path):
    - JSON steps: `mix/contents-shown` `check --format json --emit steps` (0); `composite/part-forms` `check --format json --emit steps` (1).
    - JSON schedule: `wash/compat-rules` `check --format json --emit schedule --kitchen home --options today` (0); `menus/output-contains` `check --format json --emit schedule` (1).
    - `until.food` in the IR: `until/time-from-data`, `until/boil-egg-done`, `estimates/until-uncut` `check --format json --emit ir` (0 each, with `"food"`).
    - `timeUnknown`: `cue/no-time`, `until/no-data`, `sched/heat-direct-attribute` `check --format json --emit ir` (0 each, with `timeUnknown`).
    - Record as JSON: `record/whole` `check --format json --emit record --record`; `record/origins-scale` `check --format json --emit record --record -s 4`; `record/supplied-kinds` `check --format json --emit record --record` (0 each).
    - SARIF: `control/untaken-checks` `check --format sarif` (1); `control/skip-in-made` `check --format sarif --entry top` (0); `api/diag-json-fields` `check --format sarif` (1); each with results.
    - `debug requires`: `record/origin-servings` `debug requires` (0); `result/label-kept` `debug requires --entry dinner` (0); `menus/output-contains` `debug requires` (1).
    - `--estimates off`: `until/time-from-data`, `until/schedule-range`, `estimates/cut-default` `check --estimates off` (0 each).
    - The three inputs with no line first get `// args: check`: `menus/output-contains` (1), `cue/no-time` (0), `until/no-data` (0).
  - `scripts/check-lang-items.py` changed to read the tracked `.c`, `.h` and `.def` files of `core/src` (a draft outside the repository): 78 rows, 0 not declared, 15 literals outside the table and the allow list, all type strings of fields and annotation arguments: `Time` 11 (`annotations.def:30`, `:33`, `:35`; `fields.def:17`, `:19`, `:20`, `:35`–`:38`, `:41`, `:49`), `doneness` (`fields.def:13`), `Hardness` (`fields.def:16`), `Length` (`fields.def:18`).
- P0-3: `body` of `G-LB-TEST-FIRST` on `scripts/goals.sh` of `lb-start` (1216 lines, 86 goal functions): the form for the checker (`'^goal_G_' '^goal_G_CORE_DIAG_APPEND[(]'`) keeps 396 lines and one goal function, `goal_G_CORE_DIAG_APPEND`; the form for `Plan goals:` (`'^goal_G_LB_' ''`) drops nothing (`cmp` with the file: identical), and on the file of the P0-3 commit it differs from `lb-start` in nothing (the goals added are `goal_G_LB_*` only, and `LINT_BASE_MS` is skipped). `scripts/goals.sh --list` lists the 16 `G-LB-*` goals; `G-LB-DECISIONS` passes (3 checks); `scripts/goals.sh --lint` exits 0.
- P1-1: `scripts/test-compare-outputs.sh` (54 cases, 0 failed; 53 failed without the two scripts) committed before `scripts/build-plain.sh` and `scripts/compare-outputs.py`. `G-LB-SAME`: compare: 1867 contexts, 54071 runs, 0 differ, 0 allowed, 0 stale (about 80 s with the two builds). `G-LB-LOCAL`: the gcc and clang builds pass, 50 objects, none with a symbol outside `ozni_` and `recipe_`. `G-REPO-SELFTEST-COVERAGE`, `G-REPO-GATES-NEED` and `G-REPO-GATES-NONEMPTY` pass (the program name is written through a variable, so that `need` does not take it for a command word).
- P1-1, S1687: on a scratch branch whose last commit added a line `- Changed output: tests/golden/limits/nodes-exact.ozen --max-nodes 5 | check | …` to this file, with a second line of the same form left uncommitted, `G-LB-SAME` failed with `0 differ, 0 allowed, 1 stale`: the committed line was read and the uncommitted one was not. The branch was removed.
- Mutation check: `test-compare-outputs.sh` — S1671, read the working tree instead of git archive: failed build-from-rev, embedded-std. Restored: pass
- Mutation check: `test-compare-outputs.sh` — S1672, drop -Werror: failed flags-from-cmake. Restored: pass
- Mutation check: `test-compare-outputs.sh` — S1673, embed the files in another order: failed embedded-std. Restored: pass
- Mutation check: `test-compare-outputs.sh` — S1674, define the build time in the program: failed build-twice. Restored: pass
- Mutation check: `test-compare-outputs.sh` — S1675, ignore CC: failed flags-from-cmake, cc-clang. Restored: pass
- Mutation check: `test-compare-outputs.sh` — S1676, drop the standard error from the parts: failed stderr-differs-part. Restored: pass
- Mutation check: `test-compare-outputs.sh` — S1677, skip the expect.yaml runs: failed contexts-from-expect. Restored: pass
- Mutation check: `test-compare-outputs.sh` — S1678, run the stripped context only: failed as-written. Restored: pass
- Mutation check: `test-compare-outputs.sh` — S1679, remove build --format sarif from the table: failed paths-count. Restored: pass
- Mutation check: `test-compare-outputs.sh` — S1680, remove the unknown option path: failed option-paths. Restored: pass
- Mutation check: `test-compare-outputs.sh` — S1681, skip the header and the usage: failed header-new-emit, header-new-emit-status, usage-new-debug. Restored: pass
- Mutation check: `test-compare-outputs.sh` — S1682, call the programs with absolute paths: failed contexts-from-args, contexts-from-args-debug, as-written, combined-masks-bindings, combined-masks-types, combined-masks-golden, absolute-path, changed-allowed, changed-allowed-status. Restored: pass
- Mutation check: `test-compare-outputs.sh` — S1683, run without a time limit: failed hang, hang-shown. Restored: pass
- Mutation check: `test-compare-outputs.sh` — S1684, print only the count: failed stderr-differs-part, status-differs-part, file-differs-part, file-missing-part, hang-shown, diff-shown. Restored: pass
- Mutation check: `test-compare-outputs.sh` — S1685, exit 0 with no context: failed empty-input-status, no-runs-status. Restored: pass
- Mutation check: `test-compare-outputs.sh` — S1686, accept any context: failed changed-not-alloc. Restored: pass
- P1-3: `scripts/test-check-severity-table.sh` (12 cases; 12 failed with the old checker) committed before the checker. `G-TYPE-SEVERITY-TABLE`: severity: 23 examples, 0 mismatched; categories: 16 examples, 0 mismatched; std checks: 1 checks, 0 mismatched.
- Mutation check: `test-check-severity-table.sh` — S1691, skip a std check whose code is not registered, as `known.update` did: failed code-unregistered (1 mismatched, want 2). Restored: pass
- Mutation check: `test-check-severity-table.sh` — S1692, compare the severity only: failed name-differs, code-other-registered, category-differs. Restored: pass
- Mutation check: `test-check-severity-table.sh` — S1693, skip the reverse loop: failed code-unregistered, code-other-registered, registry-without-check. Restored: pass
- Mutation check: `test-check-severity-table.sh` — S1694, report every std check: failed all-agree and the six cases where every check agrees. Restored: pass
- Mutation check: `G-TYPE-SEVERITY-TABLE` — S1695, drop the new part of the summary: the goal failed (1 of 1 checks). Restored: pass
- Mutation check: `G-LB-SAME` — S1687, read the working tree's plan (`sed` on the file instead of `git show "HEAD:$LB"`), on the scratch branch above: 2 stale instead of 1, the uncommitted line counted. Restored: the committed form counts 1. The branch was removed.
- P1-4: `scripts/test-check-lang-items.sh` (44 cases; 3 failed with the old checker) committed before the checker. The check reads the files of `git ls-files -- '*.c' '*.h' '*.def'` in `core/src`, the table excepted; a `.def` file may name a row of the table as text (the types of fields and annotation arguments). Of the 15 findings of P0-2, the 14 of `Time`, `doneness` and `Hardness` name rows of the table; `Length` got a line of `scripts/lang-items-allow.txt` with its reason. `G-CORE-LANG-ITEMS`: lang-items: 78 rows, 0 not declared, 0 literals outside the table and the allow list.
- Mutation check: `test-check-lang-items.sh` — S1696, read `*.c` and `*.h` only: failed def-read, def-literal-undeclared. Restored: pass
- Mutation check: `test-check-lang-items.sh` — S1696, read the folder with glob, untracked files too: failed untracked-ignored. Restored: pass
- Mutation check: `test-check-lang-items.sh` — S1698, skip `.def` literals: failed def-read, def-literal-undeclared. Restored: pass
- Mutation check: `test-check-lang-items.sh` — S1698, find every `.def` literal of a library name, the table's too: failed def-literal-declared. Restored: pass
- P1-5: the self-test of today's rules (7 cases; 7 failed before the script existed), then the move of the Python text of `G-CORE-ESTIMATES-SEPARATE` into `scripts/check-estimates-separate.py`: the goal's line was `separate: 46 files, 19 lines, 0 not excepted, 0 stale, 0 ambiguous, 0 malformed` at the parent and at the commit (diff empty, S1699). Then the cases of S1700–S1702 (14 cases; 6 failed with the moved checker) and the checker: 46 files, 22 lines; the three `C` lines became `C1`, and the three lines with `FIELD_HEATING` (`defcheck.c`) were excepted as B (22 exceptions: 19 B and 3 C1).
- Mutation check: `test-check-estimates-separate.sh` — S1699, change the summary format in the move: failed today-summary and the six other cases of today's rules. Restored: pass
- Mutation check: `test-check-estimates-separate.sh` — S1700, accept `C`: failed plan-c-malformed. Restored: pass
- Mutation check: `test-check-estimates-separate.sh` — S1701, keep `\b`: failed upper-case-word, underscore-word. Restored: pass
- Mutation check: `test-check-estimates-separate.sh` — S1702, skip only `estimate.c`: failed estimate-files-skipped. Restored: pass
- Correction of §5 (`G-LB-TEST-FIRST`), 2026-12-06, found at P1-6: every self-test prints its name before `<n> cases, <k> failed` (`test-check-layers: 26 cases, 26 failed`), so the pattern anchored at `^[0-9]+` never matched; it now allows `<name>: ` before the count, as D264 says "ends with". `same` compares the two forms with `diff -qB`: adding `goal_G_CORE_LAYERS` left its blank line after `body` dropped the function, and the commit counted as a change of `scripts/goals.sh`. With both, the goal's only failures are the four checkers not changed yet (`check-tables.py`, `check-estimates-layer.py`, `check-diag-registry.sh`, `goals.sh`).
- P1-6: `scripts/test-check-layers.sh` (26 cases; 26 failed before the checker existed) committed before `scripts/check-layers.py`. Today: `layers: 49 files, 2859 edges, 0 findings, 40 excepted, 0 stale, 0 malformed`; with an empty exception file the check finds exactly the 40 lines of `scripts/layer-exceptions.txt` (rule, file and name: `diff` empty). The exceptions by rule and plan (S1713): dir B 15, ask B 9, ask C2 16, diag 0, est 0. `G-CORE-LAYERS` joined the lint; `G-REPO-SETUP`, `G-REPO-GATES-NONEMPTY`, `G-REPO-GATES-NEED` and `G-REPO-SELFTEST-COVERAGE` pass.
- Mutation check: `test-check-layers.sh` — S1704, skip files not in the table: failed file-not-listed. Restored: pass
- Mutation check: `test-check-layers.sh` — S1705, compare the layers the other way: failed edge-left, edge-same, edge-right and 13 other cases. Restored: pass
- Mutation check: `test-check-layers.sh` — S1706, skip the function bodies of headers: failed inline-in-header-right. Restored: pass
- Mutation check: `test-check-layers.sh` — S1707, count `.h` includes only: failed include-def-right. Restored: pass
- Mutation check: `test-check-layers.sh` — S1708, skip rule diag: failed diag-in-output. Restored: pass
- Mutation check: `test-check-layers.sh` — S1709, pass when one name is missing: failed ask-name-missing. Restored: pass
- Mutation check: `test-check-layers.sh` — S1710, skip rule est: failed est-other-code. Restored: pass
- Mutation check: `test-check-layers.sh` — S1711, ignore stale exceptions: failed exception-stale. Restored: pass
- Mutation check: `test-check-layers.sh` — S1712, print 0 edges as a pass: at first no case failed, because the case no-edges also removed the output requests and failed on their names; after `96ea1232` it failed no-edges. Restored: pass
- P1-2: the argument lines of §4.2 as recorded at P0-2, one golden commit per path, each followed by its line in `scripts/red-first-exceptions.txt`: JSON steps `bb514728`, JSON schedule `561301f7`, `until.food` in the IR `02fcd518`, `timeUnknown` `7e12e2e7`, record as JSON `609cb3f8`, SARIF `b0ea789f`, `debug requires` `0e945ef1`, `--estimates off` `2fb9b5fb`. Each `.out` is today's output of the program of `scripts/build-plain.sh HEAD` with the version in `"ozenVersion"` and the SARIF `"version"` written `{{STD_VERSION}}`; the runs that were there keep their output except the lines of the positions, which move by the lines added at the top. `scripts/run-golden.sh` on that program: 1246 passed, 0 failed; `G-LB-GOLDEN` (4 checks), `G-LB-GOLDEN-ONLY`, `G-REPO-SEPARATION` pass; `G-LB-SAME`: `compare: 1867 contexts, 54093 runs, 0 differ, 0 allowed, 0 stale`. `G-REPO-RED-FIRST` needs `cmake` and does not run here.
- Mutation check: `G-LB-GOLDEN` — S1688, remove the added line of `mix/contents-shown`: the goal failed (`no line with --emit steps`), and `scripts/run-golden.sh --only mix/contents-shown` failed. Restored: pass
- Mutation check: `G-REPO-SEPARATION` — S1689, stage a change of `core/src/ctx.c` with a golden (a temporary worktree): `staged: 2 files, 1 with expectations, 1 mixed`. Restored: pass
- Mutation check: `G-LB-GOLDEN-ONLY` — S1690, commit a change of `mix/amount-sum.out` (a temporary worktree): the goal failed with `mix/amount-sum`. Restored: pass
- P1-7 gate (2026-12-06, at `d29e36df`): `G-LB-SAME` (`compare: 1867 contexts, 54093 runs, 0 differ, 0 allowed, 0 stale`), `G-LB-LOCAL` (3 checks), `G-LB-GOLDEN` (4), `G-LB-GOLDEN-ONLY` (2), `G-LB-SURFACE`, `G-LB-LINT-TIME` (lint 4854, 4857 and 4864 ms; median 4857 ms against the budget 6582 ms) and `G-LB-DECISIONS` pass; `G-LB-TEST-FIRST` reports `test-first: 37 commits, 6 checkers, 1` with only the lines "never changed" of `check-tables.py`, `check-estimates-layer.py`, `check-diag-registry.sh` and `goals.sh`, which change in Phase 2; `scripts/goals.sh --lint` exits 0. Standing goals of §5.1 run here: `G-CORE-LAYERS`, `G-TYPE-SEVERITY-TABLE`, `G-CORE-LANG-ITEMS`, `G-CORE-ESTIMATES-SEPARATE`, `G-CORE-DIAG-APPEND`, `G-REPO-SELFTEST-COVERAGE` pass; `G-CORE-TABLES` and `G-CORE-DIAG-REGISTRY` come in P2-4 and P2-5 (so `G-LB-ALL` exits 2 for now); `G-REPO-SELFTESTS`, `G-CORE-PURE`, `G-CORE-NOGLOBAL`, `G-API-EXPORTS`, `G-CORE-FLAGS`, `G-CORE-UNIT` and `G-CORE-GOLDEN` need `cmake` or its builds and wait for the CI run of P4-2. The self-tests of the plan's scripts were run by hand: layers 26, severity table 12, lang items 44, estimates separate 14, compare outputs 54, goals 139 cases, 0 failed each. The goals self-test had failed 2 cases since P1-5: its fixture of `G-CORE-ESTIMATES-SEPARATE` had no copy of the new script (fixed in `d29e36df`; each case of that goal now fails on its own line).
- P2-1: compare: 1867 contexts, 54093 runs, 0 differ, 0 allowed; layer exceptions 35 (the five dir B lines of `ozni_decl_word` and `ozni_default_limits` removed: dir B 10, ask B 9, ask C2 16). `ozni_decl_word` is defined in `parse.c` beside `ozni_node_kind_name`, its declaration moved from `resolve.h` to `ast.h`; `ozni_default_limits` is defined in `ctx.c`. `G-LB-LOCAL` passes.
- Mutation check: `G-CORE-LAYERS` — S1737, move the two functions back: 5 findings (`defcheck.c`, `resolve.c` and `sema.c` use `ozni_decl_word` of `defs.c`; `parse.c` and `resolve.c` use `ozni_default_limits` of `check.c`), the goal failed. Restored: pass
- Correction of §5 (`G-LB-ONE-LIST`), 2026-12-06, found at P2-2: the pattern `"NAME", *("|[0-9])` also found two places that are not lists of the built-ins and that S1715 keeps (`intern(s, "split", 5)` naming the step of `split`, and `"split", "servings"` in the list of supplied kinds of `sema.c`). It now finds a row `{"NAME", <count>` or two built-in names in a row: on `lb-start` it finds the eight lines of the two lists (`resolve.c:943`, `sema.c:6224`–`6230`) and nothing else.
- P2-2: compare: 1867 contexts, 54093 runs, 0 differ, 0 allowed; layer exceptions 35. After each of the three commits (`f0367cca` builtins, `30513a1f` removed syntax, `09718054` emit kinds) `G-LB-SAME` passed. `core/src/builtins.def` (base) gives the seven built-ins to `sema.c` and `resolve.c`; `core/src/removed.def` (check) gives the 17 rows of the reference, read through `ozni_removed_get` in `parse.c` and by `defcheck.c`; `core/src/emit.def` (base) gives the enum `ozni_emit` of `ozni.h`, read by `cli/src/main.c`, `core/src/check.c` and `core/src/defs.c`, and `render` writes its mask with those names. `scripts/estimates-separate-exceptions.txt`: the C1 line of `resolve.c` follows its new line `"kitchen", "heating"};`; the two B lines of `defcheck.c` and the C1 line of `parse.c` moved to the rows of `removed.def` and to the line that reads the row `HEATING_CALL` (23 lines: 19 B and 4 C1). `G-LB-ONE-LIST` and `G-CORE-ESTIMATES-SEPARATE` pass.
- Mutation check: `G-LB-ONE-LIST` — S1715, keep two rows of the old list of `sema.c` beside the include: `built-in names outside builtins.def: got '2'`. Restored: pass
- Mutation check: `G-LB-SAME` — S1716, drop the row `PROPS_HARDNESS` of `removed.def` (a temporary worktree): `37 differ`. Restored: pass
- Mutation check: `G-LB-SAME` — S1717, swap the bits of `ir` and `schedule` in `emit.def` (a temporary worktree): not detected (`0 differ`): the CLI and the core read the same table, so no run of the CLI shows the swap; only a caller of the public values `RECIPE_EMIT_*` does (`G-API-FORMATS`, `G-API-SCHEMA`, CI) and the table check of S1718 (P2-5), where this way of breaking is tried again. Restored: pass
- P2-3: compare: 1867 contexts, 54093 runs, 0 differ, 0 allowed; layer exceptions 35. The flags of the usage lines of `cli/src/main.c` are one array `flag_rows` (line, flag, short form, value, field of `type Options`, kind, slot); the usage text is written from it and `take_options` finds the row of each argument; `--no-spans` and `--rules` of `debug ast` are not usage options and stay outside it. A hand run of the old and the new program on the usage, an unknown option, missing values, a wrong `--emit` value, a wrong number, every Options flag and `render` printed the same. `G-LB-LOCAL` passes.
- P2-4: compare: 1867 contexts, 54093 runs, 0 differ, 0 allowed; layer exceptions 33 (the two dir B lines of `levels.c` removed: dir B 8, ask B 9, ask C2 16). The self-test cases first: `test-check-diag-registry.sh` (18 cases; 18 failed with the old checker, which has no `--layers`), `test-check-estimates-layer.sh` (51 cases; 51 failed), `test-goals.sh` (143 cases; the 4 new ones failed with the old goal). Then `core/src/diag_layers.def` (base; 12 category rows: SCH `SCHEDULE`, EST `ANALYSIS`, the ten others `CHECK`; and `OZNI_DIAG_CODE_LAYER(ASM010, ANALYSIS)`), read by `ozni_diag_layer` of `diag.c`; `ozni_estimates_code` of `estimate.c` and `names_estimate` of `levels.c` ask it for `OZNI_LAYER_ANALYSIS`, and `levels.c` no longer includes `estimate.h`. `scripts/check-estimates-layer.py` takes its own codes from `--layers`, `scripts/check-diag-registry.sh` its categories from `--layers`, and `G-CORE-DIAG-APPEND` counts both registry files in its own commit (`20bdac01`): `deleted registry lines: 0 of 47`. `G-CORE-DIAG-REGISTRY`, `G-CORE-LAYERS` and `G-LB-LOCAL` pass; `G-LB-TEST-FIRST` reports only `check-tables.py` as never changed.
- Mutation check: `test-check-diag-registry.sh` — S1729, keep the handwritten list: failed category-from-layers, category-not-in-layers, layers-empty. Restored: pass
- Mutation check: `test-check-estimates-layer.sh` — S1735, keep the handwritten codes: failed code-row-missing, codes-from-table. Restored: pass
- Mutation check: `test-goals.sh` — S1736, read `diag_codes.def` only: failed diag-layers-first-commit, diag-layers-deleted-line, diag-codes-changed-line, diag-layers-appended. Restored: pass
- Mutation check: `G-CORE-DIAG-REGISTRY` — S1733, delete the row of `KIT`: the goal failed (`bad codes`); the case of `test-check-tables.sh` follows at P2-5. Restored: pass
- Mutation check: `G-LB-SAME` — S1734, give `ASM010` the layer `SCHEDULE` (a temporary worktree): `682 differ`. Restored: pass
- P2-5: compare: 1867 contexts, 54093 runs, 0 differ, 0 allowed; layer exceptions 33. The self-test first: `scripts/test-check-tables.sh` (17 cases; 17 failed without the checker), then the row `estimates` of the Options table of the reference and the link of `docs/concept.md` §4.8 to the removed syntax of the reference (its own table removed), then `scripts/check-tables.py` with `goal_G_CORE_TABLES`, its line in `scripts/lint.txt` and in `scripts/selftests.txt`: `tables: 10 tables, 108 rows, 0 differences`. `G-CORE-TABLES`, `G-DOCS-STRUCTURE`, `G-DOCS-LINKS`, `G-CORE-LAYERS`, `G-LB-LOCAL` and `G-LB-TEST-FIRST` (`58 commits, 10 checkers, 0`) pass.
- Mutation check: `test-check-tables.sh` — S1718, skip the header: failed emit-header-differs. Restored: pass
- Mutation check: `test-check-tables.sh` — S1719, compare the counts only: failed reserved-differs. Restored: pass
- Mutation check: `test-check-tables.sh` — S1720, skip the reference: failed stay-reserved-missing. Restored: pass
- Mutation check: `test-check-tables.sh` — S1721, read one field per row: failed tables-agree and the other cases that read the Options table. Restored: pass
- Mutation check: `test-check-tables.sh` — S1722, skip the flags: failed options-flag-differs. Restored: pass
- Mutation check: `test-check-tables.sh` — S1723, skip `main.c`: failed conditions-differ. Restored: pass
- Mutation check: `test-check-tables.sh` — S1724, skip the reference: failed needs-differs. Restored: pass
- Mutation check: `test-check-tables.sh` — S1725, compare the first column only: failed removed-reference-differs. Restored: pass
- Mutation check: `test-check-tables.sh` — S1726, skip the bindings: failed binding-mask-differs. Restored: pass
- Mutation check: `test-check-tables.sh` — S1727, skip the registry: failed layer-row-missing, layer-row-twice. Restored: pass
- Mutation check: `test-check-tables.sh` — S1728, pass a table of 0 rows: failed table-empty, empty-input. Restored: pass
- Mutation check: `test-check-tables.sh` — S1732, put the table back (the check of it skipped): failed concept-table-present. Restored: pass
- Mutation check: `G-CORE-TABLES` — S1730, write `--strict` in a function of `main.c` outside `flag_rows`: the goal failed. Restored: pass
- Mutation check: `G-CORE-TABLES` — S1731, delete the row `estimates` of the reference: the goal failed. Restored: pass
- Mutation check: `G-CORE-TABLES` — S1717 tried again, swap the bits of `ir` and `schedule` in `emit.def`: the goal failed (the header `ozen.h` keeps `IR=1, SCHEDULE=2`). Restored: pass
- Mutation check: `test-check-tables.sh` and `G-CORE-TABLES` — S1733, delete the row of `KIT`: the case layer-row-missing fails on its fixture, and the goal failed on the repository. Restored: pass
- P2-6 gate (2026-12-06, at `3e910cb9`): `G-LB-SAME` (`compare: 1867 contexts, 54093 runs, 0 differ, 0 allowed, 0 stale`), `G-LB-LOCAL` (3 checks), `G-LB-GOLDEN` (4), `G-LB-GOLDEN-ONLY` (2), `G-LB-SURFACE`, `G-LB-TEST-FIRST` (`58 commits, 10 checkers, 0`: no checker is "never changed" any more), `G-LB-LINT-TIME` (median 4852 ms against the budget 6582 ms), `G-LB-DECISIONS` and `G-CORE-TABLES` pass; `scripts/goals.sh --lint` exits 0. With `G-CORE-TABLES` and `G-CORE-DIAG-REGISTRY` in place, `G-LB-ALL` passes (lint, and the standing goals of §5.1 that run here). The self-tests of the plan's scripts, by hand: layers 26, severity table 12, lang items 44, estimates separate 14, compare outputs 54, tables 17, diag registry 18, estimates layer 51, goals 143 cases, 0 failed each. The goals that need `cmake` still wait for the CI run of P4-2.
- P3-1: compare: 1867 contexts, 54094 runs, 0 differ, 0 allowed; layer exceptions 33. The order of the schedule is computed once by `schedule_order` and kept in `sched_out`; `schedule_checks` emits `SCH006`, `SCH003`, `SCH007` and `ASM007` from that order inside `schedule_steps`, before any writer runs, so inside the window of `schedule_dish`; `schedule_text` writes text only, and the JSON paths no longer write the text and drop it. The check of coverage is `check_coverage`, which writes no text, and its text is `coverage_text`; both read the lines through `coverage_of`. One golden was added for the comparison (`estimates/schedule-lowered`, with its red-first exception): no run of `lb-start` had a schedule diagnostic raised by `--warn` in a schedule with an estimated step, so the lowering of S1738 showed in no output.
- Mutation check: `G-LB-SAME` — S1738, keep `SCH006`, `SCH003` and `SCH007` out of the lowering of `schedule_dish`, which is what emitting them after its window does (a temporary worktree): first `0 differ`, the gap above; after the golden `estimates/schedule-lowered`, `16 differ`, all of them runs of that golden. Restored: pass
- Mutation check: `G-CORE-LAYERS` — S1739, write the text from `check_coverage` through `s->out`: the rule ask finds `check_coverage` and the goal failed. Writing the text through a parameter of `check_coverage`, as before the split, is no finding while the check part and the writers are one file; it is tried again at P3-6, where the text moves to `record_out.c`. Restored: pass
- P3-2: compare: 1867 contexts, 54094 runs, 0 differ, 0 allowed; layer exceptions 34. `core/src/sema_int.h` (check) holds the 38 types that the parts of the split share and the types they need (380 lines, among them `struct sema`), and declares the two tables `ozni_sema_part_names` and `ozni_sema_supplied_kinds` as `extern const`, defined in `sema.c`. `struct sema` holds the estimate of `until:` in `ozni_est_until` of `estimate.h`, so the header includes `estimate.h`: one new exception `dir core/src/sema_int.h estimate.h B`, which the estimate stage removes (P3-9). The condition of P3-2 gives no line: `sema_int.h` defines no `static` function or table. `G-LB-LOCAL` and `G-CORE-TABLES` pass.
- Mutation check: P3-2 condition — S1740, define a `static` table in `sema_int.h`: the grep finds the line. Restored: pass
- Mutation check: P3-2 condition and `G-LB-LOCAL` — S1740, define an ordinary `static` function in `sema_int.h`: the grep finds the line, and the gcc and clang builds fail with `-Werror` (a temporary worktree). Restored: pass
- P3-3: compare: 1867 contexts, 54094 runs, 0 differ, 0 allowed; layer exceptions 32 (the ask lines of `eval_dish` and `ozni_sema_run` removed; the six ask lines of the functions that took the prefix renamed). `core/src/dish.c` (driver) defines `eval_dish`, `ozni_sema_run` and `ozni_sema_std`. The 34 functions of `sema.c` that it calls took the prefix `ozni_sema_` and a declaration in `sema_int.h`; seven helpers of at most five lines (`nd`, `S`, `str_is`, `unknown`, `ir_on`, `dish_result`, `mod_at`) became `static inline` there, and the enum `rslot_kind` moved there too. The moves were made by a script that splits the file into top-level items and follows the names that cross files; a name after `->` or `.` is a field, not a function (`s->c->ir_json` and the function `ir_json`). `G-LB-LOCAL` passes.
- Mutation check: `G-CORE-LAYERS` — S1741, leave `ozni_sema_run` in `sema.c`: the rule ask finds `ozni_sema_run` (`reads the output request steps_json`) and the goal failed; `G-CORE-UNIT` runs in CI. Restored: pass
- P3-4: compare: 1867 contexts, 54094 runs, 0 differ, 0 allowed; layer exceptions 27 (the dir lines of `sched.h` and `ozni_schedule` and the ask lines of `schedule_json`, `steps_json` and `schedule_steps` of `sema.c` removed). `core/src/plan.c` (schedule) holds the schedule part (`ozni_sema_schedule_dish`, `schedule_steps`, the order and the checks of P3-1, the scoring and their helpers, 42 functions). Two choices the plan did not name: the types of the schedule (`sched_out`, `sched_hold` and the rest) hold `ozni_sched` of `sched.h`, which a header of the check layer cannot include, so they are in a header of the schedule layer, `core/src/plan.h`, with the declarations of the functions of `plan.c` that other files call; and the schedule and steps writers moved with the schedule to `plan.c` for now, since they read `sched_out`, until `plan_out.c` takes them (P3-7). `schedule_steps` returns the schedule it made, and the driver calls the three writers (`write_schedule` in `dish.c`). The functions of `sema.c` that `plan.c` calls took the prefix (31 more declarations in `sema_int.h`, 7 more `static inline` helpers); the lines the prefix lengthened were formatted with clang-format (LLVM style, 120 columns), the other lines kept as they were. No check-layer file includes `sched.h`. `G-LB-LOCAL` passes.
- Mutation check: `G-CORE-LAYERS` — S1742, include `sched.h` in `sema.c`: `dir core/src/sema.c sched.h`, the goal failed; and include `plan.h` in `sema_int.h`: `dir core/src/sema_int.h plan.h`, the goal failed. Restored: pass
- P3-5: compare: 1867 contexts, 54094 runs, 0 differ, 0 allowed; layer exceptions 25 (the ask lines of `ozni_sema_put_requirements` and `ozni_sema_ir_dump` removed). First I15 (`f0dc0ea2`): the check writes the time of a step into the IR text only when the step states it; where the time comes from the estimate of `until:` or is unknown, `time_slot` keeps its place (node, variant, offset, unknown) in the table `time_slots` of `struct sema`, and the IR writer writes `?` or the time of the node or the variant there (`put_ir_text`). The IR structs stay as they are: `core/tests/unit/test_ir.c` fixes their sizes, and a mark inside the text could also come from a string of the source. Then `core/src/ir_out.c` (output) holds `ozni_sema_ir_dump`, `ozni_sema_ir_json`, `ozni_sema_put_requirements`, `put_ir_text` and the JSON helpers of the IR. The check still sets the time of the IR node from the estimate (`until_lo`, `until_hi`); that read leaves the check at P3-9 (S1744, `G-LB-UNTIL-EST`).
- Mutation check: `G-LB-SAME` — the IR writer writes `0 s` in every place kept for an estimated time (a temporary worktree): `155 differ`, so the comparison covers I15. Restored: pass
- Mutation check: `G-CORE-LAYERS` — S1743, call `ozni_sema_ir_dump` from `plan.c` and from `sema.c`: `dir core/src/plan.c ozni_sema_ir_dump` and `dir core/src/sema.c ozni_sema_ir_dump`, the goal failed. S1744 (write the time at check time again) is tried at P3-9, where `G-LB-UNTIL-EST` applies. Restored: pass
- P3-6: compare: 1867 contexts, 54094 runs, 0 differ, 0 allowed; layer exceptions 23 (the ask lines of `ozni_sema_record_dump` and `ozni_sema_record_json` removed). `core/src/record_out.c` (output) holds `ozni_sema_record_dump`, `ozni_sema_record_json`, `coverage_text` and their helpers (11 functions) and the tables `origin_names` and `slot_names`; the enums of the origins, the supplied kinds and the source lines moved to `sema_int.h`; 11 functions of `sema.c` that the writers call took the prefix. `G-LB-LOCAL` and `G-CORE-TABLES` pass.
- Mutation check: `G-CORE-LAYERS` — S1739 tried again: `check_coverage` calls the text of `record_out.c` (`ozni_sema_coverage_text`): `dir core/src/sema.c ozni_sema_coverage_text`, the goal failed. Writing the text inside `check_coverage` through a parameter, as before P3-1, is still no finding of any goal: the writer would pass its buffer to the check, an edge to the left. Restored: pass
- Mutation check: `G-CORE-LAYERS` — S1743, call `ozni_sema_record_json` from `plan.c`: `dir core/src/plan.c ozni_sema_record_json`, the goal failed. Restored: pass
- P3-7: compare: 1867 contexts, 54094 runs, 0 differ, 0 allowed; layer exceptions 23. `core/src/plan_out.c` (output) holds `ozni_sema_schedule_json`, `ozni_sema_schedule_text`, `ozni_sema_steps_json` and their helpers (7 functions), which P3-4 had left in `plan.c`; `ozni_sema_put_json_rat`, shared by the IR and the schedule writers, moved to `ir_out.c`, so that `ir_out.c` needs no header of the schedule. The helpers of `plan.c` the writers read took the prefix or became `static inline` in `plan.h` (`clean_word`, `unit_at`, `task_node`, `dirt_text`). `plan.c` calls no writer. Sizes after the split: `sema.c` 9989 lines, `plan.c` 1468, `plan_out.c` 630, `ir_out.c` 424, `record_out.c` 357, `dish.c` 248, `sema_int.h` 591, `plan.h` 78. `G-LB-LOCAL` passes.
- Mutation check: `G-CORE-LAYERS` — S1743, call `ozni_sema_steps_json` from `plan.c`: `dir core/src/plan.c ozni_sema_steps_json`, the goal failed. Restored: pass
- P3-8: compare: 1867 contexts, 54094 runs, 0 differ, 0 allowed; layer exceptions 23. `ozni_schedule_best` of `core/src/sched.c` runs the attempts, the rounds that pull the plan forward and the iterations that settle the serving times, scores each attempt and keeps the best. `plan.c` passes it the inputs as data (`ozni_sched_policy`: the template of the tasks, the wave of each plate, the waits of the plate inputs and of the use limits, the gaps, the preference order and whether a plate is timed) and calls only `ozni_schedule_best` and `ozni_schedule_end`. A single run of the scheduler became `static` in `sched.c` (`schedule_once`), so `plan.c` cannot run attempts of its own. The diagnostics stay in `plan.c`: `sched_fuel_diag` when the policy answers `OZNI_SCHED_OUT_OF_FUEL`, and the missed limits after the policy. Sizes: `plan.c` 1163 lines, `sched.c` 1410. Before P3-8, `1955125f` fixed a fault of P3-4: `sched_out` outlives `schedule_steps` since the driver calls the writers, but its serves, gaps and wave names pointed at arrays on the stack of `schedule_steps`. AddressSanitizer with `detect_stack_use_after_return=1` found the reads in the writers (185 goldens with `check --format json --emit schedule`, 0 after the fix); `sched_out` now holds the three arrays. The sanitizer builds of the gates run without that option, so no gate found it. `G-LB-LOCAL` passes.
- Mutation check: `G-LB-LOCAL` — S1745, keep the scoring in `plan.c` (the `plan.c` of `1955125f` over the `sched.c` of P3-8, a temporary worktree): `implicit declaration of function 'ozni_schedule'`, the gcc build failed. Declaring the single run in `sched.h` again as well is no finding of any goal (`G-CORE-LAYERS` 0 findings, the same outputs). Restored: pass
- P3-9: compare: 1867 contexts, 54094 runs, 0 differ, 0 allowed; layer exceptions 16 (the seven B lines of the estimates removed: `estimate.h` from `sema.c` and `sema_int.h`, and the five `ozni_estimate*` uses of `sema.c`). The check calls no estimate. It queues a request (`ozni_est_request`, in `core/src/estimate_req.h`, a check-layer header that also holds the three input types of the estimates, so that `estimate.h` includes it and `sema_int.h` does not include `estimate.h`) for each estimate of `until:`, each order of adding and each liquid composite on a vessel, with the place of the diagnostic and the `quiet`, `trail`, module and file of the moment. `core/src/estimate_stage.c` (analysis) runs them in the order of the requests and emits `EST001`, `EST002` and `ASM010`; for `until:` it settles the time of the IR node, its time slots (I15 slots carry whether the time waits for the estimate and whether the variant states its own), `estimated_steps` and the origin `RO_ESTIMATE` of the duration in the record. A choice the plan did not name: the stage writes these results into the IR and the record, and the writers read them as before, instead of each writer reading the table. `SCH012` of a step whose time waits for the estimate comes from `ozni_sema_unknown_times` in `plan.c` (schedule), after the stage; the check emits it only for a step that waits for no estimate. The food of `until:` is picked in one place of the output (`until_food` of `ir_out.c`, from the request); no rule finds that read, so no exception marks it. `TYP023` stays in `apply_until`. The driver runs the stage and `ozni_sema_unknown_times` before the writers and again at the end of the dish, for the requests of the plating of the entry. The goldens hold `ASM010` in 41 files, `EST001` in 15, `EST002` in 11, `SCH012` in 53 and an `until` of the IR JSON in 15. `G-LB-UNTIL-EST` (4 files), `G-LB-TYP023` (1 file) and `G-LB-LOCAL` pass.
- Mutation check: `G-LB-UNTIL-EST` — S1744, push `estimated_steps` at check time again in `ir_record_call`: `core/src/sema.c` is a file of another layer, the goal failed. Restored: pass
- Mutation check: `G-CORE-LAYERS` — S1746, call `ozni_estimate_until` from `apply_until`: `dir core/src/sema.c ozni_estimate_until`, the goal failed. Restored: pass
- Mutation check: `G-LB-TYP023` and `G-CORE-LAYERS` — S1747, emit `TYP023` from the estimate stage: `core/src/estimate_stage.c` is a file of another layer, and `est core/src/estimate_stage.c OZNI_D_TYP_untilTarget`; both goals failed. Restored: pass
- P3-10: compare: 1867 contexts, 54094 runs, 0 differ, 0 allowed; layer exceptions 20 (four C1 lines added). First the case `def-include` of `scripts/test-check-lang-items.sh` (`8b2d2d0a`, 45 cases, 1 failed with the old checker), then `scripts/check-lang-items.py` reads a line `#include "NAME.def"` of the table as the rows of `NAME.def`, from the folder of the table, in place. `core/src/estimate_fields.def` (analysis) holds the six rows of `ingredient.estimates` and `ingredient.heating`, included by `fields.def` at their place (`debug fields` prints the same lines in the same order); `core/src/estimate_items.def` (analysis) holds `Hardness` and `nominalCutSize`, included at the end of the rows of `lang_items.def`; the descriptions of `Time`, `shape`, `done` and `cut` no longer name the heating model. `ozni_estimate_check_heating` of `estimate_stage.c` is the check of the heating section, called from the same place of `defcheck.c`; the types of the check of definitions (`checker`, `decl_ref`) and the four helpers it needs (`ozni_defcheck_intern`, `ozni_defcheck_find_decl`, `ozni_defcheck_unknown_field`, `ozni_defcheck_members`) are in `core/src/defcheck.h` (check). The C1 layer exceptions: the two includes of the tables, and the include of `estimate.h` and the call of `ozni_estimate_check_heating` in `defcheck.c`. A choice the plan did not name: the lines of `defcheck.c` that name the kind `FIELD_HEATING` and the two hints of `removed.def` (`PROPS_HEATING`, `PROPS_HARDNESS`) stay where they are, since the kind and the hints belong to the checks of the fields that C1 moves; their lines of `scripts/estimates-separate-exceptions.txt` are marked C1 now. `grep -cP '\tB\t' scripts/estimates-separate-exceptions.txt` gives 0 (separate: 58 files, 10 lines, 0 not excepted); `G-CORE-LANG-ITEMS` (78 rows) and `G-LB-LOCAL` pass.
- Mutation check: `test-check-lang-items.sh` — S1697, fail on the include line: failed def-include. Restored: pass
- Mutation check: `G-LB-SAME` — S1748, include `estimate_fields.def` at the end of `fields.def` (a temporary worktree): the comparison of `tests/golden/defs` gave `1 differ`, the lines of `debug fields`. `tests/cli/lr-debug-fields.sh` passes with it: it checks the lines and their number, not their order. Restored: pass
- Mutation check: `G-CORE-ESTIMATES-SEPARATE` — S1749, leave the description of `done` naming the heating model: `not excepted: core/src/lang_items.def`, the goal failed. Restored: pass
- P3-11: first the cases `plan-b-malformed` of `scripts/test-check-layers.sh` and `scripts/test-check-estimates-separate.sh` (`b5c799f4`, red with the old checkers), then the two checkers accept only `C1` and `C2` (`874dfd39`); the cases of `scripts/test-goals.sh` that named the plan B are marked C1 (`bf3466b5`). layer exceptions 20, all C1 or C2; separate: 58 files, 10 lines, 0 not excepted. The documents of P4-1 came before this gate (`b4ef5c75`).
- Found at this gate: `G-LB-GOLDEN-ONLY` failed with `estimates/schedule-lowered`. P3-1 (`2d6942e2`) had replaced that golden, which was there at `lb-start`, instead of adding one, and so dropped its runs of a menu with an estimated step (`SCH005`, `SCH010`); no gate from P3-1 to P3-10 ran `G-LB-GOLDEN-ONLY`. The golden is back as it was at `lb-start` (`97df90c8`), the case of P3-1 is the new golden `estimates/schedule-lowered-wash` (`fa03b0c4`), each with its line in `scripts/red-first-exceptions.txt`, and the new golden is a row of §4.2 (`a8ceef31`). The record of S1738 above names the old file; the content of the case is the same.
- Mutation check: `test-check-layers.sh` and `test-check-estimates-separate.sh` — S1703, accept `B` again in each checker: failed plan-b-malformed in each. Restored: pass
- Mutation check: `G-LB-LAYERS-END` — S1714, leave one `B` line in `scripts/layer-exceptions.txt`: the goal failed (1 of 3 checks). Restored: pass
- Mutation check: `G-LB-LAYERS-END` — S1759, leave one `B` line in `scripts/estimates-separate-exceptions.txt`: the goal failed (1 of 3 checks). Restored: pass
- Mutation check: `G-LB-LINT-TIME` — S1754, add `sleep 3` to `scripts/check-layers.py`: the goal failed. Restored: pass
- P3-11 gate (2026-12-07, at `bf3466b5`): `G-LB-SAME` (`compare: 1869 contexts, 54136 runs, 0 differ, 0 allowed, 0 stale`; the restored golden adds its runs), `G-LB-LOCAL` (3 checks), `G-LB-GOLDEN` (4), `G-LB-GOLDEN-ONLY` (2), `G-LB-SURFACE`, `G-LB-TEST-FIRST` (`99 commits, 10 checkers, 0`), `G-LB-LINT-TIME` (median 4976 ms against the budget 6582 ms), `G-LB-LAYERS-END` (3), `G-LB-ONE-LIST`, `G-LB-UNTIL-EST`, `G-LB-TYP023`, `G-LB-DECISIONS`, `G-LB-DOCS` and `G-LB-ALL` pass. The self-tests, by hand: layers 27, severity table 12, lang items 45, estimates separate 15, compare outputs 54, tables 17, diag registry 18, estimates layer 51, goals 143 cases, 0 failed each. `G-REPO-RED-FIRST` needs `cmake` and waits for the CI run of P4-2.
- P4-1 (`b4ef5c75`): `core/README.md` has a section on the layers (their order on one line, `scripts/layers.txt`, a table of the files of each layer, the rules of `scripts/check-layers.py` and `scripts/layer-exceptions.txt`), and its line on the estimates names `src/estimate_stage.c`; `CONTRIBUTING.md` has a section "Layers and tables" on `scripts/check-layers.py`, `scripts/layer-exceptions.txt`, `scripts/check-tables.py`, `scripts/compare-outputs.py` and `scripts/build-plain.sh`. `G-LB-DOCS` (8 checks) and `G-DOCS-LINKS` pass; `scripts/goals.sh --lint` exits 0.
- P4-2, first push (2026-12-07, the user's answer: push and start ci.yml by hand): `G-REPO-NOREPLY` passed; `origin/main` went from `09718054` to `e407c128` (55 commits). `agents.yml` on push succeeded (run 47667713386). `ci.yml` on push (run 47667713466) and by hand (run 47667723626) failed in the job `checks` with `G-REPO-SELFTESTS` only (`selftests: 71 scripts, 0 without test, 0 without empty-input, 4 failed`); every other goal of the job passed, `G-REPO-RED-FIRST` among them, and the jobs `linux`, `gate`, `wasm`, `determinism`, `tools`, `android`, `ios` and `platforms` succeeded. The push run of `09718054` had failed in the same way. The cause: `scripts/test-check-layers.sh`, `scripts/test-check-estimates-separate.sh` and `scripts/test-compare-outputs.sh` were committed without the executable bit, and `scripts/check-selftests.sh` runs them as programs (4 lines: `scripts/test-compare-outputs.sh` is the self-test of two scripts). No local gate runs `G-REPO-SELFTESTS`: it needs `cmake` and `ctest`. The fix is `31c8678f`. The user's answer (2026-12-07): push the fix and this record, and start ci.yml by hand again.
- P4-2, second push: `origin/main` went to `684b039d` (the fix, the record and the answer), and ci.yml was started by hand again; the hand run of `e407c128` was cancelled in `fuzz` and `tools` by it. The user's answer (2026-12-07), for the rest of the plan: commit, push and set tags when the plan needs them, without asking first; it stands for the asks of P4-4 and P4-5.
- Mutation check: `G-LB-LOCAL` — S1750, drop the prefix of `ozni_estimate_check_heating` in its header, its definition and its call (a scratch commit in a temporary worktree, since the goal builds `HEAD`): `objects with symbols outside ozni_ and recipe_: estimate_stage.o` of the gcc and the clang build, the goal failed. Restored: pass. The same change left in the working tree only is not seen: the goal builds the commit.
- P4-2, the CI runs of `684b039d`: `agents.yml` on push succeeded (run 47671280252); `ci.yml` on push (run 47671280186) failed in `checks` with `G-REPO-SELFTESTS` again, now `2 failed`: the two lines of `scripts/selftests.txt` that run `scripts/test-compare-outputs.sh`, which the missing executable bit had hidden. The cause: the checks job builds with gcc 13.3 of `toolchain.txt`, which rejects `-std=c23` (CMake 3.28 passes it `-std=c2x`), and `scripts/build-plain.sh` always passed `-std=c23`; the gcc here is 16. The goal keeps only the summary of `scripts/check-selftests.sh` and the artifact `goals-checks` only the status, so the cause was found from the job's tools, not from its log. First the case `std-c2x` of `scripts/test-compare-outputs.sh` (`5e4af956`, red with the old script; `flags-from-cmake` accepts either spelling), then `scripts/build-plain.sh` passes `-std=c2x` to a compiler that rejects `-std=c23` (`83a590e7`). By the user's answer, pushed and started by hand without asking.
- Mutation check: `G-LB-SAME` — S1751, change the text `  total ` of the schedule to `  totals ` in `plan_out.c` (a scratch commit in a temporary worktree): `compare: 1869 contexts, 54136 runs, 3316 differ`, the goal failed. Restored: pass
- Mutation check: `G-LB-LOCAL` — S1752, add the global `int lb_mutation_global = 1;` to `estimate_stage.c` (a scratch commit): `objects with symbols outside ozni_ and recipe_: estimate_stage.o` of both builds, the goal failed. Restored: pass
- Mutation check: `G-LB-SURFACE` — S1753, add a line to `stdlib/prelude.ozen` (a scratch commit): `changed: stdlib`, the goal failed. Restored: pass
- Mutation check: `G-LB-TEST-FIRST` — S1755, commit a change of `scripts/check-layers.py` with no self-test commit before it (a scratch commit): `scripts/test-check-layers.sh at the parent of <commit>: 'test-check-layers: 27 cases, 0 failed'`, `10 checkers, 1`, the goal failed. Restored: pass
- Mutation check: `G-LB-TEST-FIRST` — S1756, a commit `Plan goals: ...` that adds a goal function and also edits `scripts/check-layers.py` (a scratch commit): `plan goals commit <commit> changes other files`, the goal failed. Restored: pass
- Mutation check: `G-LB-DOCS` — S1757, remove the line of the seven layers from `core/README.md`: `the layers in order in core/README.md: got '0'`, the goal failed. Restored: pass
- P4-3: §9 against the S items and §5.3: `G-LB-COVERAGE` lacked the mutation records of S1750–S1753 and S1755–S1757, now above. The §8 items judged again: the pushes and hand starts stay with the user (their answers are in this section); the readability of the new files stays a reading, while their sizes and layers are recorded at P3-6 and P3-9 and checked by `scripts/layers.txt`. The independent audit (a subagent, with the plan, the lists of §4 and the sources of the self-tests and the goals) gave 27 findings; taken: 1 (in part), 2 (in part), 7, 9, 11, 12, 14, 15 and 22:
  - 1: `G-LB-GOLDEN-ONLY` also wants no input under `tests/` or `samples/` removed, and each input of §4.2 that was there at `lb-start` to keep its body and its argument lines (S1690). Comparing the sets of contexts of `scripts/compare-outputs.py --list` is not taken: the contexts come from the argument lines and the inputs, which these checks and `G-LB-SURFACE` (for `samples/`) now hold.
  - 2: `scripts/check-selftests.sh` fails a listed self-test that is tracked without the executable bit, also with `--no-run`, so the lint finds it (`6392d2dd` the cases `test-not-executable` and `test-run-by-bash`, red with the old checker; `d4440192` the check). A plan goal that runs the self-tests of the plan as CI does is not taken: the plan ends at P4-5, and the gates of this plan ran them by hand.
  - 7, 9, 11: the new goal `G-LB-OWNERS` (S1745: `plan.c` names only `ozni_schedule_best` and `ozni_schedule_end`, and `sched.h` declares no other; S1740: no header defines an ordinary `static` function or table; S1746: only `estimate_stage.c` names `EST` codes and `ASM010`).
  - 12: `G-LB-SURFACE` covers `tests/cli`, `core/tests`, `tests/props` and `tests/samples` (S1753, D260).
  - 14: `G-LB-GOLDEN` checks the new input of §4.2: two schedule paths with `--warn washInserted`, and not there at `lb-start` (S1688).
  - 15: the records above.
  - 22: `G-LB-LAYERS-END` counts the lines of `scripts/layer-exceptions.txt` without its header.
  The goal changes are the commit `6229dc64` (`Plan goals:`).
  Not taken, with the reason:
  - 3, a sanitizer run with `detect_stack_use_after_return`: the sanitizer builds belong to the CI configurations (the audit of the first draft), and the error of P3-4 found by hand shows the option is missing there; it is a change of `ci.yml` outside this plan, proposed to the user as a task of its own.
  - 4, 5, 8, 20: limits of the rules of `scripts/check-layers.py` (data edges of `const char *const` tables, requests read under other names, text written through an argument, diagnostics emitted with a variable id). None of them has a finding today; the plans C1 and C2, which change these rules, take them.
  - 6: the check of the model words skips `core/src/estimate*`, and `estimate_req.h` (check layer) now matches it. It has no model word today; the plan C1, which moves the remaining checks of the fields, revisits the exclusion.
  - 10: no rule finds the read of `until.food` (P3-9); the plan C1 decides its mark.
  - 13: a goal that pins the layer of each file to D267 is not taken: `scripts/layers.txt` is the list D265 made the source of the layers, and each change of it is a reviewed line. A path listed twice is a limit of the checker, left to C2.
  - 16, 17, 18, 19, 21, 23, 24: low findings on cases and goals that pass today and end with the plan (16: the other uses of the removed words are the lexer's; 17: D264; 18, 19: further cases of the table and layer checks; 21: one field in `sema_int.h`; 23: the matching of `G-LB-COVERAGE`; 24: the table of `core/README.md` is a summary that names `scripts/layers.txt` as the source).
  - 25: the unit tests and the flags of the release build run in CI by design (§5.1).
  - 26: the plan C1 counts its exceptions again at its P0-2.
  - 27: see the §8 items above.
- Mutation check: `G-LB-GOLDEN-ONLY` — S1690, add a comment line to the body of `mix/contents-shown.ozen`: `inputs of 4.2 changed besides their argument lines`, the goal failed. Restored: pass
- Mutation check: `G-LB-GOLDEN-ONLY` — S1690, drop the argument line `debug steps` that `mix/contents-shown.ozen` had at `lb-start`: the goal failed. Restored: pass
- Mutation check: `G-LB-GOLDEN-ONLY` — S1690, remove `mix/amount-sum.ozen` and `.out` (a scratch commit): `inputs removed`, and the changed goldens, the goal failed. Restored: pass
- Mutation check: `G-LB-GOLDEN` — S1688, drop the `debug schedule` line of `estimates/schedule-lowered-wash.ozen`: the goal failed (dropping `--warn washInserted` from one line only is not seen: the other line still names it, which is all the path check wants). Restored: pass
- Mutation check: `G-LB-LAYERS-END` — S1714, leave only the header of `scripts/layer-exceptions.txt`: `layer exceptions: got '0'`, the goal failed. Restored: pass
- Mutation check: `G-LB-OWNERS` — S1740, define `static const int lb_table[]` in `sema_int.h`: the goal failed. Restored: pass
- Mutation check: `G-LB-OWNERS` — S1745, name `ozni_schedule_once` in `plan.c`: the goal failed; the gap that P3-8 recorded is closed. Restored: pass
- Mutation check: `G-LB-OWNERS` — S1746, name `OZNI_D_EST_unevenAddition` in `sema.c`: the goal failed. Restored: pass
- Mutation check: `G-LB-SURFACE` — S1753, add a line to `tests/cli/bundle-phrases-quote.sh` (a scratch commit): `changed: tests/cli`, the goal failed. Restored: pass
- Coverage audit: 27 findings, 9 taken
- P4-2, the CI runs of `27d48f09`: `ci.yml` on push (run 47672658796, the job `checks` among them) and `agents.yml` on push succeeded; the hand run (47672657457) succeeded in every job but `fuzz` and `tools`, which the hand run of `cc488d09` cancelled. The case of `scripts/check-selftests.sh` (P4-3) and the plan goals came after it, so the final gate ran CI again.
- P4-4 final gate (2026-12-07, at `cc488d09`, pushed without asking by the user's answer of P4-2): `ci.yml` on push (run 47676430958), `agents.yml` on push (run 47676430926) and `ci.yml` by hand (run 47676430580: `linux`, `checks`, `gate`, `wasm`, `determinism`, `fuzz`, `ios`, `android`, `platforms`, `tools`) succeeded; `G-LB-CI` passes (3 checks), and with it the goals that run in CI only: `G-REPO-SELFTESTS`, `G-REPO-RED-FIRST`, `G-CORE-GOLDEN`, `G-API-EXPORTS`, `G-CORE-UNIT`. Every other goal of §5, here: `G-LB-DECISIONS`, `G-LB-COVERAGE`, `G-LB-SAME` (`compare: 1869 contexts, 54136 runs, 0 differ, 0 allowed, 0 stale`), `G-LB-LOCAL`, `G-LB-GOLDEN` (5), `G-LB-GOLDEN-ONLY` (4), `G-LB-ONE-LIST`, `G-LB-UNTIL-EST`, `G-LB-TYP023`, `G-LB-LAYERS-END`, `G-LB-OWNERS` (4), `G-LB-SURFACE`, `G-LB-TEST-FIRST` (`110 commits, 10 checkers, 0`), `G-LB-LINT-TIME` (median 4931 ms against 6582 ms), `G-LB-DOCS` (8) and `G-LB-ALL` pass. `git rev-parse origin/main` equals `git rev-parse HEAD`.
- P4-5: the commit `d56ebe09` (`Plan goals:`) removes every `goal_G_LB_*` and `LINT_BASE_MS` from `scripts/goals.sh`, leaves `scripts/plan-goals.txt` with its header only, drops the in-progress sentence of this plan from `.rulesync/rules/overview.md` and puts back "Every plan below has ended"; the agent files are generated. `grep -c '^goal_G_LB_' scripts/goals.sh` gives 0, `grep -c '^G-' scripts/plan-goals.txt` gives 0, `G-REPO-SETUP` passes, `grep -c 'Every plan below has ended' CLAUDE.md` gives 1, the lint exits 0 and `scripts/test-goals.sh` gives 143 cases, 0 failed. The tag `lb-end` is set on `d56ebe09`; `lb-start` and `lb-end` are pushed with it. To run the goals of this plan again, check out `d56ebe09^`.
- Retired goals: 2026-12-07, d56ebe09
