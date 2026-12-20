# The estimates' boundary and data: the check records, the estimates choose, and a step not judged says so (plan F)

- Written: 2026-12-17
- Source: plan F of the owner's eighth revision of the structure review, decided on 2026-12-17 (its questions Q1 to
  Q14, all as recommended). This plan carries the review's finding I8-4 (the check builds seven kinds of request to
  the estimates and chooses their models, and the estimates' language items live in the base table), the criterion U4
  ("a part that is unknown is shown": an analysis that did not judge for want of data says so), the finding N8-7
  (chicken, pork, beef and yellowtail heated for one second give nothing, with the estimates on or off), and the
  answers Q6 (an info for a heating step not judged, the four meats' data with sources or `provisional`, and a lint
  that keeps a `Hazard` ingredient of the std with data) and Q7 (the release `0.10.0` with the estimates' next minor
  version at the end of this plan; Q7 named `0.5.0`, and the owner's decision X1 across the plans, 2026-12-17, makes
  it `0.6.0`, since plan G raises the estimates to `0.5.0` and `0.9.0` carries them). Facts of the review outside the
  repository are cited as "findings" by their identifiers (I8-4, N8-7, L9 to L11) and "the registry" (its table of the
  std, which marks the four meats); probes written for this plan are cited as "probe `ebnow/NAME`", kept in a scratch
  folder, not in the repository.
- Repository: `atsuki-seo/Ozen`, on `main`. The plan runs last in the chain A, G, B1, B2, `0.9.0`, C, D, E, F,
  `0.10.0` (Q8, Q14): after plan D (`plans/ozen-core-split.md`), whose files and parts it is written against (D's
  §4.3, §4.4), and after plan E (`plans/ozen-one-judgment.md`), which changed the units, the people, the built-ins
  and the limits and touched `core/src/state.c`, `core/src/call.c` and `core/src/estimate*.c` for its limits; E did
  not carry out the liquids' temperature (L8, E's D20, re-decided at E's P4-2). At writing, none of the earlier plans'
  files was on `main`; their open decisions were decided by the owner as recommended on 2026-12-17, and P0-1
  (2026-12-19) took the facts again at the code of the range start (§3, §3.1).
- Rules: `.rulesync/rules/overview.md` (language, layers, "every new check runs at a gate", plans, publishing),
  `docs/gates.md` (goals, tiers, the comparison of outputs, red-first, separation, releases, the layers of the core),
  `reference/estimates.md` (the estimates' layer). The standing goals of the earlier plans are prerequisites and are
  not redefined here: plan A's `G-REPO-PUBLIC`, `G-REPO-EST-VERSION`, `G-CORE-SPEED`, `G-REPO-EXCEPTIONS` and the
  line forms of `scripts/compare-outputs.py` and `scripts/red-first-exceptions.txt`; plan D's parts of `struct sema`
  and the rules `parts`, `reach` and `write` of `scripts/check-layers.py`.

## 0. How to read this plan

- This plan has two halves. **The boundary** (Phase 1) changes no output: the check keeps one neutral record of each
  step, the estimates choose their models from it, keep their results in their own part, and the language items
  only the estimates read move to `core/src/estimate_items.def`; the phase ends when the comparison of the range
  start with the phase's push finds no difference and allows none (`G-EB-SAME-P1`). **The data** (Phase 2) changes
  the estimates' outputs only: a heating step the estimates could not judge for want of data is an info (U4, Q6), the
  four meats gain heating data with a search for sources (N8-7, Q6), and a lint keeps every `Hazard` ingredient of the
  std with data (R8.4.3). Phase 3 audits, raises the estimates to their next minor version, releases `0.10.0` and
  ends.
- Every output that differs between the range start and `HEAD` is a `- Changed output:` line of §9 with its reason,
  and nothing else differs (`G-EB-SAME`); the folders the plan does not touch are listed in `G-EB-SURFACE`; with the
  estimates off, Phase 2 changes nothing (`G-EB-LANG`), since every change of Phase 2 is the estimates'
  (`G-API-ESTIMATES-LAYER`, the overview's layer rule).
- Each task ends in a command whose result decides it. The goals `G-EB-*` (§5) check only what the plan reaches; they
  run by hand and leave with this file. A rule that outlives the plan is a row of `ci/goals.tsv` (§5.1): this plan
  adds `G-STD-HAZARD-HEATING` (lint), a rule of `G-CORE-LANG-ITEMS` (lint), the analysis and the schedule to the rule
  `write` of `G-CORE-LAYERS` (lint), and cases of `G-EST-ORACLE`.
- §2 has 16 decisions, all **[decided]**: 9 are settled by the owner's answers, the review's split of the plans, the
  brief of the plan, plan D's hand-over or the repository's rules; the other 7 (D6 to D8, D11 to D13, D16) were
  decided by the owner on 2026-12-17 as recommended, all at once with no question asked one by one; their
  alternatives stay beside them. P0-1 checked them again against the facts at the range start: a decision whose
  premise moved carries a line `Re-decided at P0-1 (2026-12-19)` with its reason, and one whose facts only moved
  carries `Re-checked at P0-1 (2026-12-19)`.
- A mutation check is kept as a self-test case, or as one line of the commit message when it breaks the
  implementation. §9 holds only the range start, the not-run list, the phase gates, the changed outputs and the end.
- Words: a **step record** is what the check keeps of a call of an action for the estimates (D6); a **model** is one
  of the estimates' judgements (the time of `until:`, `ASM010`; the order of adding, `EST001`; a liquid mixture on a
  dry vessel, `EST002`; a written time, `EST013`; a wait, `EST014`; evaporation, `EST015`); a step is **not judged**
  when the written-time model has no datum for a leaf whose doneness the step raises (D11); the **check**, the
  **analysis**, the **schedule**, the **output** and the **driver** are the layers of `scripts/layers.txt`; the
  **parts** are plan D's members of `struct sema` (D's §4.4: `asks`, `settled`, `sched`, …).

---

## 1. Goal and scope

**Goal.** The check says what a recipe does; the estimates decide what to estimate about it. A person who reads
the core finds every model of the estimates, and every reason a model applies to a step (a lid left uncovered, a
hazardous food that waits, the heat of a step), in the files of the analysis, and finds the check writing one record
per step that names no model. A cook who heats chicken, pork, beef or yellowtail for too short a time is warned, and
a cook whose step the estimates cannot judge for want of data is told so, instead of hearing nothing. The release
`0.10.0` carries this plan with plans C, D and E, and the estimates `0.6.0` carry the meats' data (plan G's removal
of the data no estimate read was the estimates `0.5.0`, which `0.9.0` carries).

### In scope

- **The step record** (I8-4, D6, D8): the check keeps, with the estimates on, one neutral record of each call of an
  action that takes a food (the action, the call's place, the arguments, the leaves before and after, the written
  time, the `until:` target, the IR number), and of each plating of a mixture whose liquid the check does not decide;
  the seven kinds of request (`core/src/estimate_req.h:35`) and the choices the check makes for them (the uncovered
  lid, the `Hazard` of a waiting food, the heat argument, the parts' `whole`, `hot`, `cold`, `oil` and `solid`) move to
  the analysis. No output changes (D14's pins, `G-EB-SAME-P1`).
- **The estimates' language items** (I8-4, D9): the items only the analysis reads move from `core/src/lang_items.def`
  to `core/src/estimate_items.def`, and `G-CORE-LANG-ITEMS` refuses an item of the base table that only the analysis
  reads.
- **The estimates' results** (plan D's §4.9, D7, D10): the analysis keeps its results (the estimated time of a step,
  the steps it estimated, the origin of a record slot) in its own part, and the schedule writes no member of the
  check's parts; the rule `write` of `scripts/check-layers.py` covers the analysis and the schedule.
- **The name of the analysis' check of the package** (plan D's P1-2, D5): `ozni_estimate_check_sizes` has checked
  no size since `d6747273`; P1-3 renames it for what it checks. No output changes.
- **The sources of an estimate** (plan E's P5-1, D5): an estimate whose data cite more than eight sources keeps them
  all, where `add_source` drops the ninth and later in silence (`core/src/estimate.c:127`).
- **The info of a step not judged** (U4, Q6, D11): a new code of `EST`, an info.
- **The meats' data** (N8-7, Q6, D12): heating data for `Chicken`, `Pork`, `Beef` and `Buri` in
  `estimates/ingredients.ozen`, each value cited to a source or `@source(provisional)` with its search in
  `spec/sources/search-log.yaml`.
- **The lint of the `Hazard` ingredients' data** (R8.4.3, Q6, D13): `G-STD-HAZARD-HEATING`, a lint that needs no
  build.
- **The estimates' version and the release** (Q7, X1, D2): estimates `0.6.0`, the next minor after the `0.5.0` that
  plan G gives them when it removes `Hardness`, `nominalCutSize`, `EST010` and `EST012` (G's D20, X1) and that
  `0.9.0` carries; and `0.10.0`.

### Out of scope (why)

- **The JSON's estimates `version` with the estimates off** (I8-12's remainder, `core/src/estimate.c:76`): plan 7's §1
  decided to keep it; it stays.
- **Plan E's range** (D5): the units of the estimates' data (I8-2), the people, the built-ins and the limits were E's;
  this plan touches only the requests to the estimates and the choice of models, and takes E's results as they are
  at the range start (§3). The liquids' `temp` after heating (L8) was E's D20, which E did not carry out and left to
  the owner (E's §8); the parts' `hot` and `cold` read `temp` as the range start leaves it.
- **`build_one`'s truncated paths** (`cli/src/main.c`, handed on by plan E's P5-1): this plan changes no file of
  `cli/src` (S54); it is left to a plan of the command line.
- **An info for the other models' gaps** (D11): a step with `until:` and no estimate already has `SCH012`; the
  order of adding, a liquid mixture, a wait and evaporation are judged or not by their own data; Q6 names the heating
  steps, and a wider U4 for the other models is left to a later plan.
- **New models** (L11) and **the lid of other actions** (L10's remainder, plan 8's §8): not this plan's.
- **Data for actions of a project** (`sear`, `poach`, `steep` of the goldens): the estimates' data names the std's
  actions; a project's action on a meat stays not judged and gets the info (D11, S30).
- **Data for foods that are not `Hazard`** (the 398 lines of the probe `ebnow/unjudged` at the range start include
  `Dashi`, `Tofu`, `Milk`, `Carrot` in `boil`, …): the info shows them (D11); filling them is a later choice of data.
- **The human judgements**: whether the provisional values are plausible and whether a page is a guide (§8).

---

## 2. Decisions

### D1. Where to work, commits and pushing [decided]

- **Decision:** on `main`, as `.rulesync/rules/overview.md` says. Each phase ends with a gate that runs
  `scripts/goals.sh --push-local`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads the CI runs of the push
  before the next phase. Expected outputs and the code that produces them are separate commits (`G-REPO-SEPARATION`);
  a new test fails at the parent of the commit that makes it pass (`G-REPO-RED-FIRST`); a golden green when added (the
  pins of D14, and goldens that pin what Phase 2 must not change) is a commit of its own, named in
  `scripts/red-first-exceptions.txt` in a later commit in the form plan A gave the file (`SHA cannot fail first
  because REASON`, Q11). (2026-12-17, settled by the repository's rules and plans 7, 8, B2 and D.)

### D2. Version and release [decided]

- **Decision:** after the last `G-EB-SAME`, one commit raises `estimates/package.ozen` to the next minor version of
  the estimates at the tag `v0.9.0`: `0.6.0`, since plan G raises the estimates from `0.4.0` to `0.5.0` when it
  removes the data no estimate read (G's D20) and `v0.9.0` carries `0.5.0` (plan B2's D2; the owner's X1,
  2026-12-17), with the lines `estimates version=` of `reference/estimates.md` and the bundle header of
  `cli/README.md`; then `scripts/bump-version.sh 0.10.0` makes the commit `Release 0.10.0`, whose tag `v0.10.0` runs
  `.github/workflows/release.yml`; `G-REPO-RELEASE-PUBLISHED` (its `publish` job), `G-EB-RELEASE` and `gh release view
  v0.10.0` confirm it, as plan 8's P4-3 and P4-4 did. `VERSION` and `stdlib/package.ozen` move together; the std
  itself gains no definition in this plan, and the release carries plans C, D and E, which raised no version (Q7).
  Plan A's `G-REPO-EST-VERSION` (A's D14) holds the estimates' version at the release commit. (2026-12-17, the
  owner's Q7, with the number of the owner's X1 across the plans G, B2 and F; the form of plan 8's D2; the
  estimates' number follows `v0.9.0` so that a version is never given twice, R6.)
- Re-decided at P0-1 (2026-12-19): `v0.9.0` is published (`gh release view v0.9.0`: not a draft, 4 assets,
  2026-12-18) and carries the estimates `0.5.0` (`git show v0.9.0:estimates/package.ozen`), so the number `0.6.0`
  holds. Plan B2's release found that the tag may have to be made again at a mended commit after `Release 0.9.0`
  (its first tag's CI failed, B2's §3 "Found by P5-5"), and B2 re-decided its goal to want the tag at the commit
  `Release 0.9.0` or a commit after it; `G-EB-RELEASE` takes that form (§5). `scripts/check-red-first.sh` leaves out a
  tag that points at `HEAD`, so the lines of `scripts/red-first-exceptions.txt` that the tag makes dead leave in the
  end commit (D15), as in B2. P3-3 changes the two lines `estimates: "0.5.0"` of `cli/README.md` (`:361`, `:416`)
  and the three lines `estimates version=0.5.0` of `reference/estimates.md` (`:61`, `:209`, `:314`) by hand, since
  `scripts/bump-version.sh` writes only `VERSION`, `stdlib/package.ozen` and the `std:` lines of `cli/README.md`.
  Reason: the release is made the way the last one was made to pass.

### D3. Goal prefix, range start, the comparison and the form of the goals [decided]

- **Decision:** the goals are `G-EB-*`; the range start is the `HEAD` of `origin/main` just before the commit that
  starts this plan, recorded in §9. `G-EB-SAME` compares the range start's build on the inputs of a worktree of the
  range start with `HEAD`'s build on `HEAD`'s inputs over `tests/golden`, `samples` and `renderers/test/inputs`
  (`scripts/compare-outputs.py --base-inputs`), with the `- Changed output:` lines of §9 as its `--changed` file, in
  the line form plan A leaves the script (a line of every context needs `except`, `info-only`, `same-diff` or `mask`;
  P0-1 reads it). `G-EB-SAME-P1` makes the same comparison between the range start and the push of the phase gate
  P1 with no `--changed` file, and wants nothing allowed. `G-EB-LANG` compares the push of the phase gate P1 with
  `HEAD` on the paths with the estimates off. When plan A made standing goals of the time, the personal paths and the
  estimates' version (`G-CORE-SPEED`, `G-REPO-PUBLIC`, `G-REPO-EST-VERSION`), `G-EB-PUSH` runs them and this plan has
  no block of its own for them; otherwise P0-1 copies plan 8's `G-LE-TIME`, `G-LE-PUBLIC` and `G-LE-EST-VERSION`
  blocks into §5 as `G-EB-TIME`, `G-EB-PUBLIC` and `G-EB-EST-VERSION`. The plan's goals run by hand at the tasks and
  the phase gates and leave with this file; the standing goals it adds are rows of `ci/goals.tsv` (§5.1).
  (2026-12-17, the form of plans 7, 8, B2 and D.)
- Re-decided at P0-1 (2026-12-19): plan A made the standing goals (`G-CORE-SPEED`, gate `gate`; `G-REPO-PUBLIC`,
  gates `lint` and `prepush`; `G-REPO-EST-VERSION`, gate `lint`; `G-REPO-EXCEPTIONS`, gate `lint`), so no
  `G-EB-TIME`, `G-EB-PUBLIC` or `G-EB-EST-VERSION` is copied. `G-EB-PUSH` runs them over the push's range
  (`--push-local` runs the lint with the push range and `G-CORE-SPEED` last); the whole range is read by
  `OZEN_PUSH_RANGE="$START..HEAD" scripts/goals.sh G-REPO-PUBLIC` and the time by `scripts/goals.sh --local
  G-CORE-SPEED`, rows of §5 as plans C, D and E ran them (over an empty range `G-REPO-PUBLIC` fails with "examined
  nothing", so it runs from P0-2 on). The comparison keeps plan A's line form: its summary is `compare: N contexts, M
  runs, D differ, K allowed, S stale, P% allowed`, and a `--changed` line of every context with no rule is refused
  (`scripts/compare-outputs.py:535`). This plan adds no row with a `plan:` gate: a goal of a plan gate must carry the
  plan's prefix (`scripts/check-gates.py lists`, `:381`), and the rules it adds to standing lints
  (`G-CORE-LANG-ITEMS`, `G-CORE-LAYERS`) and its new lint (`G-STD-HAZARD-HEATING`) hold when their tasks end, so each
  runs at its `lint` row from the task that writes it, as plans D and E decided. Plan D left no standing goal of
  `run.c`'s order (`G-CS-ORDER` left with D's file), so P1-4 runs none in its place. Reason: one rule for the time
  and the public paths, the standing goals'; no row renamed at the end for a gate it does not need.

### D4. Order of the stages [decided]

- **Decision:** the boundary (Phase 1: D6 to D10, D14) → the info and the data (Phase 2: D11 to D13, and D5's
  sources at P2-4, re-decided at P0-1) → the audit, the
  versions, the release and the end (Phase 3: D2, D15). Each phase ends at a gate (D1). (2026-12-17, the brief of the
  plan: the refactoring is a task of its own whose done condition is a difference of 0; the overview's rule "order
  the work by what it depends on": the info is written in the analysis that Phase 1 makes the only place of the
  models, so it is one function there and not a new request kind; the data comes after the info, so that the
  outputs show the gap first and the data closes part of it, and so that the lint of D13 holds from the commit that
  gives the last meat its data.)

### D5. What plan F does and leaves [decided]

- **Decision:** the items of §1 "In scope" are done with their tests; their changed outputs are lines of §9 (none in
  Phase 1). The items of §1 "Out of scope" are left as they are and named in §8 where a person decides them. Plan E's
  range is not touched: a file both plans change (`core/src/state.c` after D, possibly `core/src/estimate.c` for
  I8-2) is read again at the range start (§3.1), and this plan's tasks change only the code that makes and reads the
  requests. (2026-12-17, the review's split of R8.6 and R8.5: F is I8-4, U4's info and N8-7; the brief of the plan.)
- Re-decided at P0-1 (2026-12-19), from what the earlier plans handed on:
  - Plan E changed this plan's files only for its limits and buffers (`git diff E-START HEAD`, `E-START` the range
    start of E's §9, `e4bdf2fd`): `call.c`'s arrays of 32 parameters became `OZNI_LV_actionParams`, `estimate.c`'s
    `sorted_sources` reports a failed allocation, `estimate_check.c` calls `ozni_defcheck_quantity` without a buffer,
    `ledger.c`, `plan.c`, `sema_int.h` and `state.c` lost fixed arrays; no request, part or model changed. E did not
    carry out L8 (E's D20, re-decided at E's P4-2: a declared `temp: hot` on the seven heating actions changes
    judgments §4 of E did not predict), so the parts' `hot` and `cold` read `temp` as at writing, and §1's "Out of
    scope" says so.
  - Plan D's P1-2 found that `ozni_estimate_check_sizes` (`estimate_check.c:396`) has checked no size since
    `d6747273` (it checks `riseTime`, `evaporationRate`, `waitLimit` and the order of a range's ends) and left its
    name to this plan: P1-3, which changes `estimate_check.c` for D9, renames it `ozni_estimate_check_values` (S71).
    Reason: a name that says what the function does; one function, its two calls in `run.c` (`:134`, `:159`) and its
    declaration (`estimate.h:95`), no output.
  - Plan E's P5-1 found that `add_source` (`estimate.c:121`–`:130`) keeps at most `OZNI_EST_SOURCES`, 8
    (`estimate.h:28`), names, so a ninth source of one estimate leaves the line `estimates version=… sources=…` and the
    JSON's `estimates.sources` in silence (U5; E's input of ten eggs with the sources `s1` to `s10` simmered once
    prints `s1` to `s8`). It is in scope as P2-4: the sources of an estimate are a list that grows (S72). Reason: the
    sources are read when a model reads the data, which is this plan's part (E's §1 "Out of scope"), and a limit row
    (`MAC005`) would refuse a package that is right. It changes an output only where an estimate has more than eight
    sources (no input of the comparison at the range start), so it is a task of Phase 2.
  - Plan E's P5-1 also handed on `cli/src/main.c`'s `build_one`, which does not check `snprintf`'s result: out of
    scope (§1), since this plan changes no file of `cli/src` (S54).

### D6. The step record: what the check keeps for the estimates [decided]

- **Decision:** a **step record**, made once per call of an action that takes a food, with the estimates on or
  off, after the call's IR node and its record slots are made (after `ozni_sema_rslot_call`, `ir_record.c:571`, which
  `ozni_sema_call_action` calls at its end, `core/src/call.c:919`–`:921`), holding the facts of the
  call and nothing of a model: the call's place (file, node, `quiet`, `trail`, module, scope); the action and its
  definition (file and node); the arguments, each with its parameter's node and its value (`value`, so that an enum
  argument carries its name and the analysis can find the parameter's type); the leaves before the step and after it,
  each a copy of the check's `food` as the models read it at the range start (the output before the join of plan 7's
  D6, `ozni_sema_join_inputs`, `core/src/call.c:782`), and, for each leaf before, the number of the step
  record whose output it is (D8); the written time when a time parameter is set and known (the `dur` mask of the
  call); the `until:` target the check computed for the output's state (the axis and the value of
  `ozni_sema_apply_until`), with whether a time parameter exists and whether it is set, and whether the time is
  unstated (`time_unstated`); the IR number and the record slot of the step's time; whether the record checks are on.
  Where the check leaves the liquid of a plated mixture to the estimates (`ozni_sema_check_vessels`,
  `core/src/ledger.c:749`–`:769`), it makes a **flow record** of the mixture's leaves (their volumes and whether each
  is runny) and, for each placement it would have reported on a vessel without `HoldsLiquid` (`liquid_diag`,
  `:383`–`:402`, called once per vessel), a **placement record** naming the flow record, the item and the vessel.
  Since the records are made with the estimates off too, no file of the check reads whether the estimates are on but
  to set it from the options (`core/src/resolve.c:1810`, `core/src/config.c:714`): the reads of `call.c:98`,
  `state.c:1345`, `:1386`, `:1418`, `:1421` and `ledger.c:752` leave, and with the estimates off the analysis runs no
  model, so that an `until:` step stays unknown (`SCH012`, `tests/golden/estimates/rise.out:13`–`:16`) as at the
  range start. The records live in the check's part `asks` (D's
  §4.4), are written once, and their type is in a header of the check layer (`core/src/step_record.h`, which
  replaces `core/src/estimate_req.h`, a check file, `scripts/layers.txt:70`). The analysis computes from
  them what the check computed: the parts (`ozni_sema_est_part`, `est_parts`), the heat argument (`std_heat`,
  `heat_argument`), the uncovered lid (`uncovered_lid`), the hazardous leaf of a wait, which records a model reads,
  the stage a leaf reaches, the combine's order and the flow of a plate; it reads the check through read-only
  functions, declared in `core/src/step_record.h`: those `core/src/estimate_req.h:68`–`:72` declares
  (`ozni_sema_quantity`, `ozni_sema_find`, `ozni_sema_dims`, `ozni_sema_reversed`, `ozni_sema_enum_has`; plan D
  removed `ozni_sema_length`) and those the moved code calls from `core/src/sema_int.h` (`ozni_sema_food_has`,
  `ozni_sema_runny`, `ozni_sema_to_volume`, `ozni_sema_to_mass`, `ozni_sema_axis_value_index`, …).
  Reason: it is what I8-4 asks (the check records, the estimates choose); a record per call made once has no
  writer after it, so the later writes into a request (`call.c:753`–`:757`, `:808`, `:917`, `ir_record.c:608`)
  disappear; a copy of the `food` is the state the check had, not a value a model chose, and read functions are already the analysis'
  way into the check (`core/src/estimate_req.h:68`–`:72`); a record made with the estimates off too removes the last
  place where the check's path depends on the estimates (U2: one judgement whatever the setting), at a cost
  `G-CORE-SPEED` and `G-CORE-OOM` measure (R2). (Decided by the owner, as recommended, 2026-12-17.)
- Re-checked at P0-1 (2026-12-19): plan D cut `call_action` into stages (`call_steps`, `apply_until_arg`,
  `apply_written_times`, `note_unstated`, `mark_held`, `ozni_sema_call_action`, `core/src/call.c:627`–`:927`), and the
  request of `until:` travels between them in an `until_note` (`sema_int.h:325`–`:335`; its `request` and `pending`
  were `until_request` and `until_pending`). The record is still made once, after `ozni_sema_rslot_call`, and the
  decision holds; §3 has the range start's places.
- Question: what does the check leave for the estimates, in place of the seven kinds of request it builds now
  (`OZNI_EST_UNTIL`, `ORDER`, `FLOW`, `LIQUID`, `WRITTEN`, `WAIT`, `EVAPORATION`, `core/src/estimate_req.h:35`),
  each made where the check has already chosen the model (`core/src/state.c:1311`–`:1437`,
  `core/src/call.c:70`–`:127`, `:740`–`:818`, `:916`–`:921`, `core/src/ledger.c:383`–`:438`)?
- Alternative A: keep one request per model, but with neutral contents (the check still chooses which kinds to make,
  the analysis computes the parts and the heat). A smaller change, but the check still decides that a waiting food
  with `Hazard` or an uncovered lid is worth a request, which is the choice I8-4 moves.
- Alternative B: the step record, but made only for the calls the range start made requests for (a time set, a
  doneness raised, `waits`, `until:`, a combine with an ordered doneness, a plate), and only with the estimates on but
  for `until:`. Cheaper in memory, but the filter is the models' list written in the check again.

### D7. Where the estimates' results live, and who reads them [decided]

- **Decision:** the analysis keeps its results in its own part `settled` (D's §4.4): for each step record it
  estimated, the range of its time and whether the time stays unknown, and the record slots whose origin is
  `estimate`; one function of the analysis (`ozni_estimate_step_time`, `core/src/estimate.h`) gives the time of an
  IR node, the written one or the estimated one, and the schedule, the IR's outputs (`ir_out.c`, the steps' JSON)
  and the record's output (`record_out.c`) read the time and the origin through it; the IR node keeps only what the
  check wrote. The list of unstated times is emptied by the check when an entry ends (`ozni_sema_end_entry`,
  `core/src/entry.c:266`), and the schedule only reads it. Reason: one fact in one place (U3): the estimated time is
  the analysis' result, and the readers are all to its right (the schedule and the outputs), so the layers' order
  allows them to read it; the IR keeps what the recipe says. (Decided by the owner, as recommended, 2026-12-17.)
- Re-checked at P0-1 (2026-12-19): the analysis also writes its results into the requests themselves (`found`,
  `first`, `estimated`, `lowered`, `estimate_stage.c:48`–`:50`, `:67`, `:80`, `:93`, `:106`, `:140`–`:141`), and the
  schedule reads `estimated`, `timed` and `unstated` from them (`plan.c:1390`–`:1399`); with the records written once
  (D6), these results are the part `settled`'s too, and the decision holds.
- Question: the analysis now writes its results into the check's parts: the time of a step estimated for
  `until:` into the IR node, its variants and the time slots (`place_time`, `core/src/estimate_stage.c:13`–`:43`),
  the origin `estimate` of a record slot (`:59`–`:61`), and the estimated steps; the schedule empties the check's
  list of unstated times (`ozni_table_truncate`, `core/src/plan.c:1387`–`:1389`). Plan D handed these writes to this
  plan (D's §4.9) and widens the rule `write` to the analysis and the schedule once they are gone (D's D21). Where do
  the results go?
- Alternative: the check gives the analysis a function that writes the estimated time into the IR node
  (`ozni_sema_settle_time`), as plan D's `ozni_sema_site_enter` gives the place of a diagnostic. Fewer readers
  change, and the rule `write` passes, but the analysis still changes the check's product through a door made for it.

### D8. The chain of waiting steps [decided]

- **Decision:** each leaf of a step record names the step record whose output it is (a field `made_by` of
  `food`, set by the check where it makes an output, 0 for a food no step made); the analysis follows `made_by`
  backwards from each waiting step and sums as the check did, and reports at the last step of a chain, as
  `continued` did. The three members leave `food`. Reason: which step made a food is a fact of the recipe, not of a
  model, so it is the neutral replacement of the model's sum; it is one integer, written where the output is made.
  (Decided by the owner, as recommended, 2026-12-17.)
- Question: the wait model (`EST014`) adds the times of waiting steps in a row on a food; the check now keeps the
  sum on the food (`waiting`, `waited`, `wait_request`, `core/src/sema_int.h:96`–`:98`) and links the requests
  (`continued`, `core/src/state.c:1413`–`:1415`). How does the analysis find the chain once the check keeps no model's
  sum?
- Alternative: follow the IR's inputs (`%2 = op rest %1`) from the step's IR node. No new field, but the IR's edges
  and the food's flow are not shown to be the same at writing (bindings, `carry`, a list), so the pins would have to
  prove it.

### D9. The estimates' language items [decided]

- **Decision:** a row of `core/src/lang_items.def` that, after P1-2, only files of the analysis layer read moves to
  `core/src/estimate_items.def`; at writing these are `Oil`, `whole` (owner `form`), `boiling` (owner `temp`), `low`,
  `medium`, `high` (owner `Heat`) and `uncovered` (owner `Lid`) (§3); P1-3 takes the list again by the rule below.
  `estimate_items.def` takes a row with an owner (`OZNI_LANG(low, value, Heat, …)`), read as `ITEM_OF(Heat, low)` by
  the analysis, as `LANG_OF` reads the base table; the base table keeps `Hazard`, `Liquid`, `doneness`, `form`,
  `pieces`, `done`, `frozen`, `foam` and every row a check file reads. `scripts/check-lang-items.py` (`G-CORE-LANG-ITEMS`)
  gains a rule: a row of the base table that no file of the base or check layer reads and a file of the analysis
  reads is a finding (`analysis only: NAME`), read from `scripts/layers.txt`; a row of `estimate_items.def` with an
  owner must be declared in the std or the estimates with that owner, as a base row is. (2026-12-17, the brief of the
  plan: "move the estimates' lang items to `estimate_items.def`"; the rule is the gate the overview asks of a new
  check, and it is read from the layers' file so that it needs no list of its own.)
- Re-checked at P0-1 (2026-12-19): the seven rows are still the base table's (`lang_items.def:48`, `:78`, `:80`,
  `:84`–`:86`, `:88`), and `estimate_items.def` holds three, `riseTime`, `evaporationRate` and `waitLimit`, all with
  the owner `_` (plan G removed `nominalCutSize` and `CutStyle`). Plan D made the check read `Heat`, `Lid` and `temp`
  through `LANG_OWNER` (`call.c:71`, `:78`, `state.c:1229`), which S60 counts as a read of the check, so those reads
  move to the analysis with P1-2 before P1-3 can move the rows. The decision holds.
- Re-decided at P1-3 (2026-12-19): `Oil` stays in the base table and the rule judges the values of the base table only,
  since a definition's row there is the base's reservation of its name (`ozni_lang_reserved`, `NAM024`) and an item of
  `estimate_items.def` is not reserved; moving `Oil` changes the diagnostics of a project that declares `Oil` (§3).
  Reason: P1 changes no output, and a name the compiler reads stays one a project cannot take.

### D10. The rule `write` over the analysis and the schedule [decided]

- **Decision:** after D7's change, the scope of the rule `write` of `scripts/check-layers.py` (a list of layers in
  the script, D's D21) gains the analysis and the schedule: a file of either that writes a member through a part of
  the check is a finding. The self-tests of `scripts/test-check-layers.sh` gain `write-analysis` (an assignment of
  `s->irb.…` in `estimate_stage.c`), `write-schedule` (`ozni_table_truncate(s->asks.unstated_times, 0)` in `plan.c`)
  and `write-analysis-own-ok` (the analysis writing its part `settled`). The rule has no file of exceptions, as the
  layer check has none. (2026-12-17, plan D's D21 and §4.9: "the rule covers the analysis and the schedule when F has
  moved them".)
- Re-checked at P0-1 (2026-12-19): the rule `write` exists with its scope list, `WRITE_LAYERS = ("output",
  "driver")` (`scripts/check-layers.py:38`, under a comment that the analysis and the schedule still write), and
  `scripts/test-check-layers.sh` has thirteen `write-*` cases (`:312`–`:365`) whose fixture the three new cases can
  follow. The decision holds.

### D11. The info of a heating step not judged [decided]

- **Decision:** a new code `EST016 heatingNotJudged`, an info, appended after the last code of `EST`
  (`G-CORE-DIAG-APPEND`), reported at a step with a written time (the steps `EST013` compares: a time parameter set
  and known, not a default) for each type of leaf whose doneness the step raises and for which the estimates find no
  time for the action and the value it reaches (`ozni_estimate_leaf_time` gives none), with the arguments the action,
  the type and the value (`["simmer", "Dashi", "done"]`; a meat with only `done` data that a `parboil` takes to `par`
  is `["parboil", "Pork", "par"]`), once per step, type and value. Every leaf counts, whatever its traits (U4 as the
  owner wrote it in R8.4.1, "a heating step not judged for want of data is shown with an info"). When it is reported,
  the line `estimates version=… sources=…` is printed as for any code of the estimates (its sources may be empty), so
  that the reader sees which version's data lacked the value; `scripts/compare-outputs.py`'s `info-only` reason
  accepts, when every code it names is of the analysis layer by the second tree's `core/src/diag_layers.def` (an
  option `--layers PATH` with that default), an added line `estimates version=… sources=…` beside the added infos.
  `--deny EST` and `--deny heatingNotJudged` raise it to an error, as they raise `EST007` (an info): the goldens
  that deny the category (`estimates/evaporation-levels`, `estimates/order-deny-category`) change their result
  where a step of theirs is not judged. Phrase: "{ $arg1 } is not checked against the estimates for { $arg2 } at
  { $arg3 }, for which they have no heating data; check that it is cooked through". Reason: one code says one thing (the step was not judged, and for which food); an info does
  not change a result, and the category `EST` hides it with the estimates off; one per type keeps a pot of two dashi
  leaves to one line. Probe `ebnow/unjudged` (§3): at writing, 392 pairs of a leaf type and an action in 330 of the
  1,636 inputs run, 140 of them `simmer` of `Dashi`; the samples `T1` to `T4`, `dishLunch`, `menuA`, `menuC` and
  `menuD` gain it. (Decided by the owner, as recommended, 2026-12-17.)
- Re-checked at P0-1 (2026-12-19): probe `ebnow/unjudged` taken again at the range start (§3) gives 398 lines in 336
  of 1,798 inputs, 144 of them `simmer` of `Dashi`; alternative A's count is 125 lines in 111 inputs and B's 202
  inputs; the samples that gain it are the same nine, `T4`'s by its `Karubi` only. The words of the reference the
  question cites are `reference/estimates.md:242`–`:243`. The decision holds.
- Question: Q6 asks an info where the estimates did not judge a heating step for want of data (U4). The written
  time model (`EST013`) skips a leaf "without data for the action and the value" (`reference/estimates.md:253`–`:254`).
  Which leaves does the info name, and how?
- Alternative A: only leaves of a food with `Hazard` (126 pairs in 112 inputs at writing, fewer once the meats have
  data). Quieter, and the gap that matters for safety; but U4 names no trait, and a vegetable left raw by too short a
  step is not judged either.
- Alternative B: every leaf but the runny ones (a `Liquid` that is not frozen or foamed: `Dashi`, `Milk`, water),
  whose doneness no cook reads (200 inputs at writing). Removes the commonest line, but writes an exception into a
  rule of the estimates.
- Alternative C (beside any of the three): the info does not print the line `estimates version=`, so the comparison
  needs no change. But the line would then say "no estimate reported" beside an estimate's info.

### D12. The meats' data: which actions, and in what form [decided]

- **Decision:** for each of the four, the std's actions with a time and a `doneness` output (`fry`, `simmer`,
  `boil`, `parboil`, `boilFromCold`, `deepFry`) that the repository's inputs apply to it, counted by P2-2 from the
  probe's command (at writing: `fry` and `simmer` for all four, `boil` for `Pork`, `deepFry` for `Chicken`; §3); each
  as a stage value (`done: A..B min`, the form `Egg` and `Cabbage` use), since a guide gives a total time for a piece
  and no source found so far splits heating up from softening (plan 7's D13); the model `heatUp`/`at`/`soften` only
  where a guide states the thickness in millimetres or centimetres. Each value cites a guide or a primary source by
  plan 7's D12 (a cooking guide of a government, a public body or a university, whose quote holds the value's
  numbers), or stays `@source(provisional)` with its search (plan 7's D14). The samples' expectations
  (`samples/*/expect.yaml`) are kept: where an accepted value would give a sample a new `EST013` (a correct recipe
  warned: `T2` simmers chicken `10 min`, `oyakodon.ozen:13`, `toriDon.ozen:13`; `T4` fries `Karubi` `5 min`,
  `karubiTopping.ozen:9`), P2-2 does not change the sample: it writes the count and the steps into §8's item for
  the owner, and the value goes in only if it is a guide's or a primary source's (a provisional value is chosen not
  to warn a sample). Reason: the data closes the gap the inputs show; a value no input reads would be checked by no
  golden; the stage form is the one a guide's number fits; a sample is a recipe the project calls correct, so a
  guess must not contradict it, while a source may, and then a person decides.
  (Decided by the owner, as recommended, 2026-12-17.)
- Re-checked at P0-1 (2026-12-19): at the range start the probe's lines also apply `deepFry` to `Pork` and
  `parboil` to `Chicken` (one line each, §3), which P2-2's count takes in; the samples' steps are where D12 says
  (`T2`'s `oyakodon.ozen:13`, `toriDon.ozen:13`, `T4`'s `karubiTopping.ozen:9`). The decision holds.
- Question: `estimates/ingredients.ozen` gives heating data to six ingredients (`Egg`, `Onion`, `Carrot`, `Potato`,
  `Cabbage`, `BeanSprouts`), none to `Chicken`, `Pork`, `Beef` and `Buri`, which are `Hazard` (the registry; N8-7).
  For which actions do they get data, and in which fields?
- Alternative A: every one of the six actions for each of the four (24 sections). The lint and the info then never
  name a std meat with a std action, at the cost of provisional values that no recipe of the repository reads.
- Alternative B: only `simmer` and `fry`, the actions of the samples. Fewer values, but `boil` of pork and
  `deepFry` of chicken (10 inputs at writing) stay not judged.

### D13. The lint of the `Hazard` ingredients' data [decided]

- **Decision:** `G-STD-HAZARD-HEATING`, a subcommand `hazard-heating` of `scripts/rules_docs.py` beside
  `min-doneness-table` (which already reads the std's text without a build): each `ingredient` of `stdlib/*.ozen`
  whose traits include `Hazard`, written or through a `trait` whose ancestors include it, has an `extend ingredient`
  of the same name in `estimates/*.ozen` with an `estimates` section whose `heating` section names at least one
  action with at least one field; no file of exceptions (a value can always be `@source(provisional)` with its
  search). Its self-tests in `scripts/test-rules-docs.sh`: an ingredient with `Hazard` and no section, one with
  `Hazard` through a trait, one with an empty `heating`, and an ingredient with data that passes. Reason: the rule of
  R8.4.3 as written; at least one action, since the info of D11 shows the actions without data, and a list of
  actions per food would be a second list of the recipes. (Decided by the owner, as recommended, 2026-12-17.)
- Question: R8.4.3 asks a lint, with no build, that holds every `Hazard` ingredient of the std with heating data
  of the estimates. What does it require, and where does it live?
- Alternative: require every one of the six timed doneness actions for each `Hazard` ingredient (D12's
  alternative A). Stronger, but then the lint decides the data's scope that D12 leaves to the inputs.
- Alternative: put it in `scripts/rules_core.py` beside `estimates-separate`, which reads `stdlib/` and `estimates/`
  for the core's rule. Same check, another file; `rules_docs.py` already parses the std's ingredients.

### D14. The pins of the refactoring [decided]

- **Decision:** before Phase 1 changes code, P1-1 measures which lines of the functions that make and read the
  requests at the range start (§3's list, under plan D's names) no input of the comparison reaches, with a build
  made with `gcc --coverage` (`G-EB-PINS`), and adds a golden for each such line that an input can reach, green when
  added (a commit of its own, D1); a line no input can reach is an allocation's failure (`oom`) and the `return`
  after it, which the goal leaves out. Phase 1 then ends when `G-EB-SAME-P1` finds no difference and allows none.
  (2026-12-17, the method of plan D, pstack's Refactoring playbook: pin the behaviour first, then prove the outputs
  equal; the goldens are the pin, as plan D's D6, and the coverage makes "every branch is pinned" a command.)
- Re-decided at P0-1 (2026-12-19): `G-EB-PINS` at the range start gives `pins: 356 lines, 4 unreached` (§3). Three
  lines are `place_time`'s write of a variant's estimated time (`estimate_stage.c:26`–`:28`), which an `until:` step
  of an action with variants and data can reach: P1-1 pins them. The fourth, `ledger.c:400` (`liquid_diag` marks its
  own diagnostic `lowered`), no input can reach: `ozni_sema_check_vessels` sets `lower` to `false` and never changes
  it (`ledger.c:751`), as at writing (`7afe2769`, `:749`), since the flow's lowering is the analysis' (`EST002`). The
  block names such a line in `DEAD` and counts it apart, and P1-2 removes the dead parameter `lower` when it moves the
  requests out of `liquid_diag`. Reason: a line of the range start that no input reaches cannot be pinned, so
  without the list the goal could not pass; the list is of the fixed commit `START`, so it cannot grow later
  unseen, and each line has its reason here. The block also runs `gcov` in the build's `src` folder, since
  `scripts/build-plain.sh` compiles with relative paths, and its `FUNCS` and `PATTERN` name plan D's stages
  (`apply_until_arg`, `apply_written_times`, `note_unstated`, the `until_note`'s `request` and `pending`).

### D15. The end [decided]

- **Decision:** after the release, the last commit writes §9's end, removes the lines of
  `scripts/red-first-exceptions.txt` the tag made dead (plan A's D10), moves this file to a line of `plans/README.md`
  and removes the overview item, with `scripts/rulesync.sh generate`; the goals `G-EB-*` leave with the file; the
  standing goals of §5.1 stay. (Settled by the overview's Plans and plan A's D10.)

### D16. A `Hazard` food that may be eaten raw: `Buri` [decided]

- **Decision:** a heated `Buri` is judged: it gets data like the meats and the lint holds it, since a recipe that
  heats it says it means to cook it, and a step too short for that is worth a warning; a recipe that serves it raw
  writes no heating step and is not judged. (Decided by the owner, as recommended, 2026-12-17.)
- Question: `Buri` is `Hazard` with `minDoneness: raw` (sashimi; the registry). D12 gives it data and D13's lint
  requires it. Should a food that may be eaten raw be judged for a short heating at all?
- Alternative: the lint and D12 leave out a `Hazard` ingredient whose `minDoneness` is `raw`; `Buri` stays without
  data and its heated steps get D11's info. Fewer provisional values, but N8-7 names `Buri` among the foods that
  give nothing.

---

## 3. Facts (2026-12-17, at writing, `HEAD` `7afe2769`; taken again by P0-1 at the range start, 2026-12-19)

- **At the range start** (P0-1, 2026-12-19, taken at `4e45c7fb`, plan E's last commit of code; E's end commit, which
  records it and moves its file, changes no code, and the range start of §9 has the same code): plans A, G, B1, B2, C
  and D have ended (lines of `plans/README.md`), plan E's code is final, and `v0.9.0` is the newest tag and a
  published release (`gh release view v0.9.0`: not a draft, 4 assets, 2026-12-18; `ozen 0.9.0`, the std `0.9.0`, the
  estimates `0.5.0`). The facts below are the range start's, taken with `scripts/build-core.sh` (the four
  configurations build: `core-build: 4 configs of 4 listed, 0 failed`); where a number moved, the writing's
  (`7afe2769`, `ozen 0.8.0`, the estimates `0.4.0`) follows it. The line numbers of §2, §3, §4 and §6 are the range
  start's but where a sentence says "at writing", and each task finds a place by its name. Every probe of the writing
  that §2 and §4 rely on gives the same at the range start (`p28-short-heat` as N8-7 below, `ebnow/parts`,
  `ebnow/unjudged` with the counts below). What moved since the writing: plan D split `sema.c` into the files of its
  §4.3, so the request makers of `sema.c` are in `call.c` (`std_heat`, `uncovered_lid`, `heat_argument`,
  `uneven_addition`, and `call_action` cut into the stages `call_steps`, `apply_until_arg`, `apply_written_times`,
  `note_unstated`, `mark_held` and `ozni_sema_call_action`) and `ir_record.c` (`ozni_sema_rslot_call`), `sema.c` keeps
  `ozni_sema_est_request`, and the setting of `est.on` from a project's options is `config.c:714`; D made `struct
  sema` the parts of its §4.4 (`asks`, `settled`, `sched`, …), the request of `until:` an `until_note` passed between
  the stages, and left the layer check's rules `parts`, `reach` and `write` (the last with a scope list, D10);
  plan G removed `nominalCutSize` and `CutStyle` from `estimate_items.def` and `ozni_sema_length`; plan E changed
  this plan's files only for its limits (D5) and did not carry out L8 (E's D20). Plan A's goals this plan uses (D3):
  `G-CORE-SPEED`, `G-REPO-PUBLIC`, `G-REPO-EST-VERSION`, `G-REPO-EXCEPTIONS`, the comparison's summary line `compare: N
  contexts, M runs, D differ, K allowed, S stale, P% allowed` with its refusal of a `--changed` line of every context
  that has no rule, and a line of `scripts/red-first-exceptions.txt` as `SHA cannot fail first because REASON`; a goal
  of a plan gate carries the plan's prefix (`scripts/check-gates.py lists`).
- **`SCH012` with the estimates off**: `ozni_sema_apply_until` makes its request whatever the setting (it reads no
  `est.on`; `state.c:1345`, `:1386`, `:1418`, `:1421` do, for the other kinds), and `plan.c:1390`–`:1399` reports
  `SCH012` from it: `tests/golden/estimates/rise.out:13`–`:16` has four `SCH012` with `--estimates off`.
- **The requests** (`core/src/estimate_req.h`, a check file, `scripts/layers.txt:70`): `ozni_est_part` (`:10`–`:26`)
  carries `cut`, `whole`, `doneness`, `heated`, `liquid`, `cold`, `hot`, `oil`, `solid`, `stage`, `size`, `volume`,
  `mass`; seven kinds (`:34`–`:36`); `ozni_est_request` (`:38`–`:66`) carries the call's place and the model's inputs;
  the read functions the analysis uses are declared at `:68`–`:72` (five; `ozni_sema_length` is gone).
  `ozni_sema_est_request` (`core/src/sema.c:82`–`:98`) appends a request to `s->asks.est_requests`
  (`core/src/sema_int.h:296`, the part `asks`, `:295`–`:299`).
- **Where the check makes them** (and chooses the model):
  - `ozni_sema_est_part` (`core/src/state.c:1215`–`:1241`) reads `whole` (`LANG_OF(form, whole)`, `:1223`), the
    `temp` against `boiling` (`hot`, `cold`, `LANG_OWNER(temp, boiling)` and `LANG_OF(temp, boiling)`,
    `:1229`–`:1230`), `Oil` (`oil`, `:1236`), `Liquid` (`solid`, `:1237`), and the volume and mass from the ledger;
    `est_parts` (`:1243`–`:1253`).
  - `UNTIL`: `ozni_sema_apply_until` (`state.c:1255`–`:1341`) makes it when the action has a time parameter
    (`has_time`, `:1314`) and keeps its number in the `until_note` (`request`, `pending`, `:1338`–`:1339`);
    `apply_until_arg` (`call.c:740`–`:758`) then writes its file, place and heat (`:752`–`:757`), `note_unstated`
    its `unstated` (`:808`), `ozni_sema_call_action` its IR number (`:916`–`:918`) and `ozni_sema_rslot_call` its
    record slot (`ir_record.c:608`).
  - `WRITTEN`: `ozni_sema_written_time` (`state.c:1343`–`:1382`) when a leaf's doneness rises; called for each set,
    known time parameter (`apply_written_times`, `call.c:765`–`:767`).
  - `EVAPORATION`: `ozni_sema_evaporation` (`state.c:1384`–`:1403`), called when `uncovered_lid` holds
    (`call.c:74`–`:84`, `:764`, `:768`–`:771`); the heat is `heat_argument` (`:86`–`:94`), the parameter whose type
    is the std's `Heat` (`std_heat`, `:70`–`:72`).
  - `WAIT`: `ozni_sema_wait` (`state.c:1405`–`:1437`), called for an action with `waits` (`call.c:774`–`:780`); it
    sums the time on the food (`waiting`, `waited`, `wait_request`, `sema_int.h:96`–`:98`), marks the previous
    request `continued` (`state.c:1413`–`:1415`) and makes a request only for a food with `Hazard`
    (`:1416`–`:1436`).
  - `ORDER`: `uneven_addition` (`call.c:96`–`:127`, called at `:551` by `combine_lists`) for a combine whose action
    has an ordered `doneness` output, with the estimates on (`:98`).
  - `FLOW` and `LIQUID`: `queue_flow` (`core/src/ledger.c:418`–`:438`) for a plated mixture not declared liquid with
    the estimates on (`:752`), and `liquid_diag` (`:383`–`:402`), which makes a `LIQUID` request instead of the
    check's own diagnostic while a flow request is pending.
- **Where the analysis handles them** (`core/src/estimate_stage.c`, analysis): `ozni_sema_estimate_stage`
  (`:128`–`:153`) walks the requests by kind and writes their results into them (`found`, `first`, `estimated`,
  `lowered`); `place_time` (`:13`–`:43`) writes the IR node's `time_lo`, `time_hi`, `time_unknown`, the variants and
  the time slots (`:15`–`:31`), and pushes `estimated_steps` (the part `settled`, `estimate.h:23`–`:26`);
  `estimate_until` writes the record slot's origin `RO_ESTIMATE` (`:59`–`:61`); `emit` (`:5`–`:11`) enters the
  request's place with `ozni_sema_site_enter`. `ozni_sema_unknown_times` (`core/src/plan.c:1379`–`:1400`, schedule)
  reports `SCH012`, truncates `s->asks.unstated_times` (`:1387`–`:1389`) and reads the requests' `estimated`
  (`:1390`–`:1399`); `run.c:43`–`:44` calls the two.
- **The language items**: `core/src/lang_items.def` (base, `scripts/layers.txt:21`) holds `Oil` (`:48`, its use text
  names `liquidBoilsAway`), `boiling` (owner `temp`, `:78`), `whole` (owner `form`, `:80`), `low`, `medium`, `high`
  (owner `Heat`, `:84`–`:86`) and `uncovered` (owner `Lid`, `:88`), read only by `ozni_sema_est_part`
  (`state.c:1223`, `:1229`–`:1230`, `:1236`), `std_heat` and `uncovered_lid` (`call.c:71`, `:78`–`:79`, through
  `LANG_OWNER` and `LANG_OF`) and `estimate_check.c:324` (`grep -n 'LANG(Oil)\|LANG_O[FW]*(Heat\|LANG_O[FWNER]*(Lid\|LANG_OF(form, whole)\|LANG_O[FWNER]*(temp, boiling)' core/src/*.c`).
  `core/src/estimate_items.def` (analysis) holds `riseTime`, `evaporationRate` and `waitLimit` with the owner `_`
  only (at writing also `nominalCutSize` and `CutStyle`, which plan G removed); `estimate.c:7`–`:9`,
  `estimate_check.c:9`–`:11` and `bundle.c:137`–`:139` read it as `ITEM_NAME` strings. `G-CORE-LANG-ITEMS`
  (`ci/goals.tsv:126`, whose summary P1-3 changes, and `:127`) reads both tables, `stdlib` and `estimates`.
- **The analysis' check of the package**: `ozni_estimate_check_sizes` (`estimate_check.c:396`–`:420`, declared at
  `estimate.h:95`, called at `run.c:134` and `:159`) checks the properties `riseTime`, `evaporationRate` and
  `waitLimit` and the order of each range in an `estimates` section; it has checked no size since `d6747273` (plan
  D's P1-2, D5).
- **The sources of an estimate**: `ozni_est_sources` (`estimate.h:30`–`:33`) holds at most `OZNI_EST_SOURCES`, 8
  (`:28`), names, copied by value into each model's result (`:39`–`:64`); `add_source` (`estimate.c:121`–`:130`)
  drops a ninth in silence (`:127`); no expected output of the comparison names more than three sources (the
  goldens' lines `sources=` and `"sources":[…]`). Plan E's P5-1 input of ten eggs with the sources `s1` to `s10`
  simmered once prints `sources=s1,s2,s3,s4,s5,s6,s7,s8` (D5).
- **The estimates' data** (`estimates/ingredients.ozen`): `extend ingredient` for `Egg` (`simmer`, `fry`, `boil`
  by stage), `Onion` (`simmer`, `fry` by the model), `Carrot`, `Potato` (`simmer` by the model), `Cabbage` (`fry`,
  `simmer` by stage), `BeanSprouts` (`fry` by stage); every value but the onion's `fry.soften`
  (`ndsuPreparingFruitsVegetables`) is `@source(provisional)` (22 lines). The std's `Hazard` ingredients are `Pork`
  (`stdlib/prelude.ozen:304`), `Chicken` (`:326`), `Beef` (`:356`, `minDoneness: surface`), `Egg` (`:382`) and
  `Buri` (`:392`, `minDoneness: raw`); `Hazard` is written on each, and no `trait` of the std has `Hazard` as an
  ancestor (the dirts `rawMeat`, `rawFish`, `rawEgg` do, `:258`–`:260`); the aliases `Komagire` and `Karubi` are
  `:663`–`:664`. The std's actions with a time and a `doneness` output are `fry`, `simmer`, `deepFry`, `boil`,
  `boilFromCold`, `parboil` (`:727`–`:757`); `cookRice` (`:709`) has no time.
- **N8-7 at the range start** (findings, probe `p28-short-heat`, run again): `simmer([chicken |> cut(biteSize, 30
  mm), water], 1 s)`, and `fry(time: 1 s)` of `Pork` cut `slice, 3 mm`, give no `EST013` with the estimates on or
  off; `fry(time: 1 s)` of a cracked egg gives `EST013 ["fry", "Egg", "1 s", "120..240 s"]`.
- **The data of a meat reaches its parts and aliases** (probe `ebnow/parts`, run again): with a project's `extend
  ingredient Pork { estimates { heating { fry { done: 5..6 min } } } }`, `fry(time: 1 s)` of `Pork`, of `Pork<loin>`
  and of the std's alias `Komagire` each give `EST013` with `300..360 s` (the alias's type printed `Komagire`).
- **Probe `ebnow/unjudged`** (a scratch build of the range start that printed, in `estimate_written`, each leaf whose
  stage was set and for which `ozni_estimate_leaf_time` found nothing, run with `ozen check` on the 1,786 single-file
  inputs of `tests/golden` and `renderers/test/inputs` (an `.ozen` file outside a folder with a `package.ozen`) and
  the 12 samples, each run of their `expect.yaml`): 398 distinct lines of an input, an action, a type and a stage, in
  336 inputs (at writing 392 in 330 of 1,624 and 12); by stage 378 `done`, 18 `par`, 2 `surface`; the commonest:
  `simmer` `Dashi` 144, `fry` `Pork` 51, `simmer` `Pork` 26, `simmer` `Tofu` 12, `boil` `Carrot` 12, `deepFry`
  `Chicken` 10; the five `Hazard` ingredients 125 lines in 111 inputs (126 in 112); without `Dashi`, `Milk` and water,
  202 inputs (200); in the samples, `T1` (`fry` and `simmer` `Buri`), `T2` (`simmer` `Chicken`, `Dashi`, `Tofu`),
  `T3a` and `T3b` (`fry` `Pork`, `simmer` `Dashi`), `T4` (`fry` `Karubi`; at writing also `Beef`), `dishLunch`
  (`simmer` `Dashi`), `menuA` (`fry` `Komagire`), `menuC` (`fry` `Pork`, `simmer` `Dashi`), `menuD` (`fry` `Carrot`,
  `Komagire`). The lines of the four meats by action: `fry` (`Pork` 51, `Beef` 5, `Chicken` 3, `Buri` 1), `simmer`
  (`Pork` 26, `Chicken` 6, `Beef` 2, `Buri` 2), `deepFry` (`Chicken` 10, `Pork` 1), `boil` (`Pork` 4), `parboil`
  (`Chicken` 1); the projects' actions `steep`, `poach` and `sear` (`Pork` 3, 3 and 1, `Beef` 2) beside them.
- **`--deny EST`**: two goldens deny the category, `estimates/evaporation-levels` and `estimates/order-deny-category`
  (`grep -rlE`). `scripts/state-functions.txt` lists none of the functions that move (it lists
  `ozni_sema_apply_until`, `:60`, which stays), and `scripts/ledger-functions.txt` lists `liquid_diag` and `queue_flow`
  (`:15`–`:16`). The documents whose examples a gate runs with the estimates on and a heating step:
  `reference/language.md` (`G-DOCS-EXAMPLES`), `README.md`, `renderers/README.md` (the soup), `cli/README.md`
  (`simmer(dashi, 15 min)` under `debug schedule`), `docs/concept.md` (a row of `G-DOCS-EXAMPLES` since plan G:
  `fry(pork, 5 min)`, `:125`, and `simmer([dashi, tofu |> cut(dice, 15 mm)], 10 min)`, `:210`) and `site/index.html`
  (`G-DOCS-SITE`, read in order, not whole).
- **Goldens by code** (files of `tests/golden` whose expected outputs name the code): `ASM010` 75, `EST001` 21,
  `EST002` 17, `EST013` 74, `EST014` 18, `EST015` 26, `SCH012` 87 (at writing 77, 19, 15, 71, 16, 24, 83);
  `tests/golden/estimates` holds 371 tracked files (377).
- **The estimates' line** (`ozni_estimates_line`, `core/src/estimate.c:57`–`:71`) is printed when a code of the
  analysis layer is reported and not hidden (`reported`, `:17`–`:25`); the JSON's `estimates` member is printed
  always (`ozni_estimates_json`, `:73`–`:84`). `scripts/compare-outputs.py`'s `info-only CODES:` (`:292`,
  `infos_only` `:376`–`:390`) accepts a run whose only differences are added infos of those codes and the counts of
  the result line; it does not accept an added `estimates version=` line. `core/src/diag_layers.def` gives `EST` the
  layer `ANALYSIS` (`:13`); the last code of `EST` is `EST015` (`diag_codes.def:171`), and `EST016` is named nowhere.
- **The checks of the estimates**: `G-API-ESTIMATES-LAYER` (`ci/goals.tsv:81`, `rules_build.py
  api-estimates-layer`) runs `scripts/check-estimates-layer.py`, which compares every input with the estimates on and
  off and with six variants of the package (`empty`, `scaled`, `broken`, `no-properties`, `typo-key`, `no-names`,
  `make_variants`, `:400`–`:449`); `G-EST-ORACLE` (`:89`) runs `scripts/es-oracle.py`, which computes `EST013` from
  the package's text (`:20`, `cases` and `written`, `:256`–`:276`) and wants at least 60 cases
  (`scripts/rules_build.py:171`; it counts 839); `G-DOCS-ESTIMATES` (`:71`, `rules_docs.py estimates-docs`,
  `:337`–`:358`) wants one row of `reference/estimates.md` per live code of `EST`; `G-STD-MIN-DONENESS-TABLE` (`:69`,
  `rules_docs.py min-doneness-table`, `:296`–`:313`) reads the std's ingredients from the text of
  `stdlib/prelude.ozen` (`std_min_doneness`, `:282`), with no build.
- **The sources**: `spec/sources/search-log.yaml` has 46 searches; the heating keys are written
  `ingredients.NAME.estimates.heating.ACTION.FIELD` (the first at `:154`); `tools/stdcheck/sources.py` refuses a
  provisional value with no search (`provisional without search: KEY`, `:97`). A search of 2026-12-17 (`USDA FSIS
  chicken from farm to table approximate chicken cooking times simmering`) found the heading of FSIS's table
  "Approximate Chicken Cooking Times" with a simmering column on copies of "Chicken from Farm to Table", not its rows;
  P2-2 reads the page itself.
- **Plan D's hand-over** (D's §4.9, D21): the results the analysis and the schedule write into the check's parts
  (at D's end `estimate_stage.c:17`–`:31`, `:63`, `plan.c:1208`; at the range start `estimate_stage.c:15`–`:31`,
  `:48`–`:50`, `:60`, `plan.c:1388`), after which the rule `write` covers those layers; it is `WRITE_LAYERS =
  ("output", "driver")` (`scripts/check-layers.py:38`). `G-CS-ORDER` left with D's file, and D left no standing goal
  of `run.c`'s order (§3.1); E moved `ozni_limit_steps`, the one late call D left, to the end of the schedule. Plan
  D's parts: `asks` (`est_requests`, `unstated_times`, `flow_request`), `settled` (`est_done`, `estimated_steps`),
  `sched` (`time_done`, `unknown_time`, `plan.h:8`–`:11`), and the note `until_note` (`attend`, `unknown`, `pending`,
  `time_unstated`, `request`, `axis`, `value`, `text`, `food`, `sema_int.h:325`–`:335`) passed as an argument.
- **Versions**: `VERSION` and `stdlib/package.ozen` `0.9.0`, `estimates/package.ozen` `0.5.0`, as at `v0.9.0`;
  `reference/estimates.md` prints `estimates version=0.5.0` in its examples (`:61`, `:209`, `:314`; G-DOCS-EXAMPLES
  runs three, `ci/goals.tsv:20`) and `cli/README.md` the bundle header `estimates: "0.5.0"` (`:361`, `:416`). This
  plan raises the estimates to `0.6.0` (D2, X1).
- **The goals at the range start** (§5's blocks with `START` and `HEAD` at `4e45c7fb`): `G-EB-SAME` gives `compare:
  3032 contexts, 90289 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; `G-EB-SURFACE` `surface: 0 0`;
  `G-EB-BOUNDARY` `boundary: 17 9 3 0 2 6` (the requests, the nine definitions, the three wait members, no record
  table yet, `estimate_req.h` present and `step_record.h` not in the layers, six reads of `est.on`); `G-EB-PINS`
  `pins: 356 lines, 4 unreached` before `DEAD` (`estimate_stage.c:26`–`:28`, a variant's estimated time;
  `ledger.c:400`, dead, D14) and `pins: 356 lines, 3 unreached, 1 dead of 1` with it; `G-EB-SEARCHED` `searched: 0 keys, 0 unsearched`; `G-EB-RELEASE` `release: tag, version, run or assets
  wrong` (no `v0.10.0`); `G-EB-CI` waited on the `ci.yml` run of `4e45c7fb`, in progress; `G-REPO-EST-VERSION`
  `est-version: 2 items, 0 failed` ("no release prepared"); `G-REPO-PUBLIC` over an empty range fails with "examined
  nothing" (D3).
- **Found by P1-1 and P1-2.**
  - **P1-1 (2026-12-19)**: `G-EB-PINS` at the range start with `HEAD`'s inputs (the range start's and the three pins)
    gives `pins: 356 lines, 0 unreached, 1 dead of 1` (without the pins: `356 lines, 3 unreached, 1 dead of 1`).
    The coverage build links and writes its counts with `scripts/build-plain.sh` and a wrapper `CC` (§3.1's
    confirmation): the block as P0-1 left it runs unchanged in about five minutes.
  - The pins (one green commit, `fda79a83`, excused in `scripts/red-first-exceptions.txt` by `9f0f1b47`):
    - `tests/golden/estimates/pin-variant-until` reaches `estimate_stage.c:26`–`:28`: `extend action simmer` gives the
      std's `simmer` two variants, `covered` (`takes time`) and `halved` (`takes time / 2`); `simmer(until: doneness >=
      done)` of an onion and water with `riseTime` estimates `780..1200 s`, and `place_time` writes that range into
      **both** variants' slots (`debug ir`: `covered [...; 780..1200 s] | halved [...; 780..1200 s]`), not half of it
      into `halved`; a timed call (`20 min`) gives `1200 s` and `600 s`; a call with no data (`Tofu`) gives `?` in both
      and `SCH012`; with `--estimates off` the estimated call is `SCH012` and `?` too. The range start's estimate does
      not go through a variant's `takes` expression; the pin keeps that, and it is a question for a later plan of the
      schedule (not this plan's: P1 changes no output).
    - `tests/golden/estimates/pin-wait-chains` pins the chains of S13 within a recipe, with `waitLimit = 2 h` and a
      deep-fried chicken: `rest 1.5 h`, `chill 10 min`, `rest 1.5 h` gives no `EST014` (a step that does not wait
      breaks the chain); `rest 1.5 h`, `rest [unstated]`, `rest 1.5 h` gives `SCH012` and no `EST014`, and `rest 2.5 h`,
      `rest [unstated]` gives `EST014 ["Chicken", "9000 s", "7200 s"]` at the first rest (a wait of unknown time breaks
      the chain and leaves the one before it to report).
    - `tests/golden/estimates/pin-wait-make` (`check --entry throughMake`, `check --entry longMake`): a menu that rests
      the chicken `1.5 h` and then `make`s a recipe that rests its parameter `1.5 h` gives no `EST014`, and one that
      rests it `3 h` gives `EST014 [..., "10800 s", ...]` at the menu's rest: the chain does not continue into the made
      recipe (`make` binds a copy).
  - **A recipe with a food parameter, checked as an entry, has an IR step with no input** (found by P1-1, a fact of the
    range start and not of the estimates): `recipe restMore(base: Food, servings: Count) { let rested = rest(base, 1.5
    h) }` run by `check` alone gives `restMore node 1 (rest): 0 inputs for 1 food parameters` in
    `scripts/check-ir-invariant.py` (`G-API-IR-INVARIANT`); no golden ran such a recipe as an entry before
    (`stages/make-fix` runs `--entry dinner`). The pin runs its menus with `--entry`; the IR of a recipe's food parameter
    is left to a later plan (or an issue).
  - **`G-API-ESTIMATES-LAYER` read no variant's time** (found by P1-1): `scripts/check-estimates-layer.py` masked the
    time of a `debug ir` line only in the brackets at the line's end, so `pin-variant-until`, whose `choose` line
    carries the estimate in each variant's bracket (`{ covered [...; 780..1200 s] | halved [...] }`), was `debug ir
    differs` (`api-estimates-layer: 13127 items, 2 failed`). The commit before the pins (`3319a764`) masks and reads
    each variant's bracket as the step's (`time_groups`), with the self-test cases `ir-variants` (fails with the old
    reading) and `ir-variant-other` (a variant whose resources differ stays a difference); §4.10's D14 row and §7's
    P1-1 row could name `scripts/check-estimates-layer.py` and `scripts/test-check-estimates-layer.sh`.
  - **P1-2 (2026-12-19)**: the step record is `ozni_step_record` in `core/src/step_record.h` (a check file,
    `scripts/layers.txt:70`, in place of `estimate_req.h`), one table `s->asks.step_records` with three kinds of record,
    `OZNI_RECORD_STEP`, `OZNI_RECORD_FLOW` and `OZNI_RECORD_PLACEMENT`, made by `ozni_sema_push_record`
    (`core/src/sema.c`, which sets the place: `quiet`, `trail`, `mod`, `scope`) and never changed after it is pushed.
    A step record holds `action`, `afile`, `anode`, `file`, `at`, the arguments (`ozni_step_arg`: the parameter's node,
    the value's kind, an enum's name, a copy of a food argument, copies of the items of a list the call combined),
    `heated` (the argument the output is made from), `out` (a copy of the output before `ozni_sema_join_inputs`, S59),
    `times` (each time parameter set, not failed and known, in order), `until` (the value of the `until:` target),
    `has_time`, `timed`, `unstated`, `record`, `irn` and `rslot` (the slot of the step's time, which
    `ozni_sema_rslot_call` now returns). A flow record holds `plated`, a copy of the plated mixture; a placement record
    `flow`, `file`, `at` (the item) and `vessel`.
  - Where the records are made: `keep_step` (`core/src/call.c`) on each path of `ozni_sema_call_action` that ends a
    call after `combine_lists`: the steps of a composite action (after `call_steps`'s `ozni_sema_rslot_call`), an
    action with `combine`, an action with a tuple output (`ozni_sema_butcher`) and the plain call (after
    `ozni_sema_rslot_call`, before `mark_held`); only the plain call fills the output, the times and `until:`, and only
    a call with a food argument or a combined list makes one. The range start made `ORDER` in `combine_lists` on every
    one of these paths, which is why each path makes a record; the record of a composite call is made after its steps'
    records, where the range start's `ORDER` request came before them (no output shows the order: the diagnostics are
    sorted). `flow_record` and `liquid_diag` (`core/src/ledger.c`) make the flow and placement records; the flow record
    is made whatever the setting, so a plated mixture not declared liquid now runs the loop of vessels with the
    estimates off too, where it makes placement records only (`liquid_diag` reports its own diagnostic only when no flow
    record is pending, as at the range start).
  - The copies: `ozni_sema_food_snapshot` (`core/src/food.c`) copies the `food`, its axes (`ozni_sema_copy_axes`), its
    `derived` traits and, recursively, its leaves, so that a model reads the food as it was at the call, whatever a later step changes in place (§3.1, R1). With the copies, every model
    reads the same as the range start's requests did: `G-EB-SAME` (the block of §5 at `HEAD`) gives `compare: 3037 contexts, 90457 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; no member needed a fact in place of the copy.
  - The chain of waits (D8): `food` has `made_by` (the 1-based number of the step record whose output it is), set by
    `keep_step` on the output before the join and on the step's result (the join's mixture, if any);
    `ozni_sema_food_copy` resets it, as it reset `waiting` and `wait_request`, so a copy (`make`, a portion) breaks the
    chain as at the range start. The analysis (`chain_wait`, `core/src/estimate_stage.c`) runs over the new records
    before the models: for a step whose action `waits`, with a food it is made from and an output, it adds its first
    written time to the wait of the record that made that food if that record waited, marks that record `continued` if
    it had a hazardous leaf, and with the estimates on finds the output's first leaf with `Hazard`; `estimate_wait`
    reports at a record with a hazardous leaf that no later wait continues.
  - The analysis' results live in `s->settled->results`, one `ozni_est_result` per record (`estimated`, `waiting`,
    `waited`, `hazard`, `continued`, `type`, `flow`; `core/src/estimate.h`); `ozni_sema_unknown_times`
    (`core/src/plan.c`) reports `SCH012` for a step record with `until`, a time parameter, no set time, `unstated` and
    not `estimated`. `place_time`'s writes into the IR node, the variants and the time slots, and `estimate_until`'s
    origin `RO_ESTIMATE`, stay for P1-4 (D7).
  - With the estimates off the analysis runs no model: `estimate_until` does not call `ozni_estimate_until` (the range
    start called it and dropped its result, since `estimated` needs `est.on`), and still marks the IR node's time
    unknown, so `rise`'s four `SCH012` stay (S3).
  - The parts and the read functions: `ozni_est_part` and `ozni_est_volume` moved to `core/src/estimate.h`; `part_of`,
    `parts_of`, `std_enum`, `heat_argument`, `uncovered_lid`, `size_arg` (a copy of `state.c`'s `args_size`, which left
    with `ozni_sema_est_part`, and its line of `scripts/state-functions.txt`) are static functions of
    `core/src/estimate_stage.c`. `core/src/step_record.h` declares the five read functions `estimate_req.h` declared;
    the others the moved code calls (`ozni_sema_food_has`, `ozni_sema_runny`, `ozni_sema_to_volume`,
    `ozni_sema_to_mass`, `ozni_sema_axis_value_index`, `ozni_sema_ordered_output_arg`, `ozni_sema_find_from`,
    `ozni_sema_mod_of_file`, `ozni_sema_base_type`, and the inline `field_type_node`, `field_on`, `leaf`, `leaves`) stay
    declared in `core/src/sema_int.h`, which the analysis includes. The reads of `LANG_OWNER(Heat, low)`,
    `LANG_OWNER(Lid, uncovered)`, `LANG_OF(Lid, uncovered)`, `LANG_OWNER(temp, boiling)`, `LANG_OF(temp, boiling)`,
    `LANG(Oil)` and `LANG_OF(form, whole)` are now in `estimate_stage.c` only, ready for P1-3.
  - `scripts/ledger-functions.txt` names `flow_record` in place of `queue_flow`; `liquid_diag` stays (it reports the
    check's own `TYP` diagnostic or makes a placement record) and lost its parameter `lower` (D14), as `liquid_order`
    did.
  - **`core/src/food.c` changes in P1-2** (the removal of `waiting`, `waited`, `wait_request` from `food_copy` and from
    the join's mixture, `made_by`'s reset, the copies): §4.10's row D6, D8, §7's P1-2 row and `G-EB-SURFACE`'s list do
    not name it, so the block as written gives `surface: 0 1`; with `':!core/src/food.c'` added to its list `b` it gives
    `surface: 0 0`. The plan's §4.10, §7 and `G-EB-SURFACE` need `core/src/food.c` (a fact the plan missed: the members
    D8 removes are reset in `ozni_sema_food_copy` and copied by `ozni_sema_join_inputs`, both in `food.c`).
  - **Out of memory, a record is never judged at a later entry** (found by `G-CORE-OOM` at P1-2): the analysis keeps
    one result per record in `s->settled->results`; when the table cannot grow, the records it cannot hold are left
    unjudged and `est_done` still moves to the end, since a record judged at a later entry would write the origin of a
    record slot of that entry's truncated table (`until-stage-value`'s `simmer`, slot 9 of 1). `ozni_sema_unknown_times`
    reads only the records that have a result. The range start had no table to fail (its requests held their results).
  - `G-EB-BOUNDARY` after P1-2: `boundary: 0 0 0 0 0 0` (`RECORDS=step_records` as the block has it).
  - P1-1 and P1-2 change no output, so §9 gains no `- Changed output:` line.
- **Found by P1-3 and P1-4.**
  - **P1-3 (2026-12-19)**: the rule of S60 run on the core after P1-2 finds six rows, not seven: `boiling` (`temp`),
    `whole` (`form`), `low`, `medium`, `high` (`Heat`) and `uncovered` (`Lid`). They move to
    `core/src/estimate_items.def`, which now holds nine rows (`riseTime`, `evaporationRate`, `waitLimit` with the owner
    `_`, and the six values). The new rule run on `740bc9c6`'s tables and code gives the same six findings.
  - **`Oil` stays in the base table** (found by P1-3, a fact the plan missed). A definition's row of
    `core/src/lang_items.def` is also the base's reservation of its name: `ozni_lang_reserved` (`core/src/lang.c`)
    reads every row whose kind is not `value`, and `collect_item` (`core/src/resolve.c`) refuses a project's
    declaration of such a name before it is added (`NAM024`). The std's ingredients are reserved a second way
    (`check_overrides`, `resolve.c`), which reports `NAM024` but keeps the declaration. With the row moved, a project
    that declares `Oil` beside a recipe that deep-fries in oil gets `NAM024` and more (probe `f13-probe`, `740bc9c6`'s
    build against a build with the row moved; each adds, among others): `ingredient Oil` adds `SAF008`; `trait`, `kind`, `vessel`, `dirt`,
    `property`, `enum`, `type`, `dish` and `unit Oil` add `TYP029` and `SAF008`; `axis Oil` adds `TYP008`; `action Oil`
    adds `TYP038`; `dimension Oil` adds `TYP029` and `TYP015`. The items of `estimate_items.def` are not reserved (a
    project may declare its own `riseTime`, which the estimates read from the step's module, `bundle.c`'s
    `take_estimates`). So the rule `analysis only` judges the values of the base table only, and a definition's row is
    the base's whoever reads it by name (self-test `analysis-only-definition-ok`).
  - How the analysis reads the items: `core/src/estimate.h` gives one enum of `estimate_items.def` (`ozni_item`) and
    `ITEM(NAME)`, `ITEM_OF(OWNER, NAME)` and `ITEM_OWNER(OWNER, NAME)`, as `lang.h` gives `LANG`, `LANG_OF` and
    `LANG_OWNER`; `ozni_item_name` is defined in `core/src/estimate_check.c` beside `ozni_est_field_name`. The constants
    `ITEM_NAME` that `estimate.c`, `estimate_check.c` and `bundle.c` each defined from the table are gone (`bundle.c`
    includes `estimate.h`). `scripts/rules_core.py lang-items` (`G-CORE-LANG-ITEMS`'s second row) wants each row of
    `estimate_items.def` read with `ITEM` (owner `_`) or `ITEM_OF`/`ITEM_OWNER` (a value); `scripts/test-rules-core.sh`
    spells its fixture so and gains `lang-items-owned-row` and `lang-items-owned-row-by-name`. §4.10's D9 row and §7's
    P1-3 row could name `scripts/rules_core.py` and `scripts/test-rules-core.sh`.
  - `scripts/check-lang-items.py` takes `--layers` (the layer of each file of the core, by its path under the git prefix
    of `--core`). A read of a row is `LANG`, `LANG_ID`, `LANG_STR`, `LANG_OF`, `LANG_OWNER`, `OZNI_LANG_ID`,
    `LANG_INDEX` (its first value and the one named), `LANG_NTH` and `OZNI_LANG_N_OWNER` (every value of the owner; the
    latter is how `plan.c` counts `cleaning`, `Cleanup` and `Preference`), or a `.def` file's string literal; comments,
    literals and preprocessor lines of a C file hold no read (`lang.h`'s own `#define`s). The finding is `analysis only:
    NAME (a value of OWNER): ...`, and the summary ends `, N analysis only`. `G-CORE-LANG-ITEMS` at P1-3's end:
    `lang-items: 96 rows, 0 not declared, 0 literals outside the table and the allow list, 29 excused, 0 stale, 0
    analysis only` and `lang-items: 23 items, 0 failed`.
  - **The self-test commits need no line of `scripts/red-first-exceptions.txt`**: `scripts/check-red-first.sh` reads
    only the goldens, the samples, the renderers' tests, the CLI tests, the property tests and the flag table, and a
    line for a commit that adds none of them is `stale: ... adds no expectation` (`--lint` fails). Tried with lines for
    `fc4e8989` (P1-3's green cases) and `f5518ef0` (P1-4's cases): `red-first-exceptions: 1 files, 19 lines, 0 refused,
    2 stale`. §6's P1-3 ("in their own commit with its line of `scripts/red-first-exceptions.txt`") and §5.3's S20 row
    ("a line of `scripts/red-first-exceptions.txt`") do not apply to a self-test case; the green cases are a commit of
    their own.
  - At the parent of the cases' commit (`64024180`), every case of `scripts/test-check-lang-items.sh` fails, since the
    parent's script refuses `--layers` (63 of 63); six lang-items cases of `scripts/test-rules-core.sh` fail (the
    parent reads `ITEM_NAME`).
  - S71: `ozni_estimate_check_sizes` is `ozni_estimate_check_values` (`estimate.h`, `estimate_check.c`, `run.c`'s two
    calls); `git grep -n ozni_estimate_check_sizes -- core` gives nothing.
  - `G-EB-SAME` at P1-3's end (`b16f2bce`): `compare: 3037 contexts, 90457 runs, 0 differ, 0 allowed, 0 stale, 0.0%
    allowed`.
  - **P1-4 (2026-12-19)**: the analysis keeps, for each step with `until:` it estimated, an `ozni_est_step` (the IR
    node, the record slot of its time, the estimate) in `s->settled->estimated_steps` (in place of a table of IR
    numbers), and `s->settled->entry_steps`, the first of them that the entry being run estimated (set at the start of
    `ozni_sema_estimate_stage`, once per entry). `place_time` and its writes into the IR node, its variants and the time
    slots, and `estimate_until`'s write of `RO_ESTIMATE`, are gone; `keep_estimate` pushes the step.
  - Two readers in `core/src/estimate.h`, where D7 names one: `ozni_estimate_step_time(s, irn, variant, &lo, &hi)` (the
    estimate where the step was estimated and a slot of the node or of the variant waits for it, `pending` and not
    `timed`, else the check's time; false when the time stays unknown, the check's `time_unknown` unless the step was
    estimated) and `ozni_estimate_slot(s, slot)` (whether a record slot of the entry holds an estimated time). The
    origin is a second function because a record slot is found by its index in `s->recs.rslots`, which
    `ozni_sema_begin_entry` empties at each entry (`entry.c`), and carries no IR node; `ozni_estimate_slot` reads only
    the entry's estimates (`entry_steps`).
  - The readers (§3.1's confirmation for P1-4): `ir_out.c` (a node's `time` and `timeUnknown` in the IR's JSON, a
    variant's `time`, the slots of `debug ir`), `plan.c` (`unknown_times`, `add_alts`' times of each alternative) and
    `record_out.c` (`slot_origin`) read through the two functions; `ozni_sema_schedule_entry` reads whether the entry
    estimated a step from `entry_steps` (it read the IR numbers after `ir_base`); `ozni_sema_unknown_times` reads the
    results as P1-2 left it. `plan.c`'s `same_cut` still reads a node's `time_lo` and `time_hi`, only for a node with no
    slot of its own time, where no estimate goes. No reader is left of `ir_slot`'s `unknown`, which only `place_time`
    changed: the member is gone. The steps' JSON (`plan_out.c`) reads the schedule's tasks, not the IR. Nothing else
    reads `time_lo`, `time_hi`, `time_unknown` or a slot's origin after the analysis.
  - When the step was not estimated, `place_time` changed nothing at the range start: it set `time_unknown` to the
    record's `unstated`, which is the `note->time_unstated` that `ozni_sema_ir_record_call` had written (the note is set
    by `note_unstated` before the IR node and not changed after), and each slot's `unknown` to the same.
  - The IR that `ozni_sema_run` hands to its caller (`outputs.ir_keep = s.irb.graph`, `run.c`) no longer carries the
    estimated times; its one caller is `core/tests/unit/test_ir.c`, which reads no time.
  - The list of unstated times is emptied by `ozni_sema_end_entry` (`entry.c`); `ozni_sema_unknown_times` only reads it.
    Between the two, only the schedule and the outputs run, and neither reads the list (`eval.c`'s `reported_in` reads
    it while the entry is checked).
  - The rule `write`: `WRITE_LAYERS = ("analysis", "schedule", "output", "driver")` (`scripts/check-layers.py`), with
    `docs/gates.md` and `core/README.md`; `G-CORE-LAYERS` `layers: 94 files, 4807 edges, 0 findings, 0 malformed`.
    At the parent of the cases' commit (`f5518ef0`), `write-analysis` and `write-schedule` fail (0 findings) and
    `write-analysis-own-ok` passes. `core/README.md`'s paragraph of the parts changes; §7's P1-4 row could name it
    (`G-EB-SURFACE` allows it).
  - P1-3 and P1-4 change no output, so §9 gains no `- Changed output:` line.
  Corrections of §4 found there:
  - S18 could read: `whole`, `boiling`, `low`, `medium`, `high` and `uncovered` (the values that only the analysis
    reads) are rows of `core/src/estimate_items.def` and not of `core/src/lang_items.def`; `Oil`, a definition, stays in
    the base table, which reserves its name (`NAM024`, §3).
  - S19 could add: a definition's row that only the analysis reads passes, since the base reserves its name (self-test
    `analysis-only-definition-ok`).
  - S60 could add `OZNI_LANG_N_` to the indirect reads.
  - S21 could name `ozni_estimate_step_time` and `ozni_estimate_slot`.
  For §5.3:
  - S18's break could read "leave `uncovered` in `lang_items.def`, read with `LANG_OF`" (the six rows left as at
    `740bc9c6`: `G-CORE-LANG-ITEMS` gives `6 analysis only`).
  - S20's test is a green case in its own commit, with no line of `scripts/red-first-exceptions.txt` (§3).
- **Found by P2-1.**
  - **P2-1 (2026-12-20)**: `EST016 heatingNotJudged` (info, category `EST`) is the last row of
    `core/src/diag_codes.def`. The analysis (`core/src/estimate_stage.c`) computes once per step the leaves whose
    doneness the step raises (`raised_parts`, the loop `estimate_written` had) and passes them to `EST013`
    (`estimate_written`, once per written time) and to `EST016` (`estimate_not_judged`, once per step);
    `ozni_estimate_heating_known` (`core/src/estimate.c`, declared in `core/src/estimate.h`) asks
    `ozni_estimate_leaf_time` for the action and the leaf's stage. Its arguments are the action, the leaf's type and
    the value (`["simmer", "Tofu", "done"]`).
  - **One info per type and value is the core's, not the model's**: two leaves of one type and value give two equal
    diagnostics at one place, and `ozni_sema_report_once` (`core/src/entry.c`) drops the second. The analysis keeps
    no list of its own; the break "report per leaf" of S25 cannot fail (with the analysis' own check removed,
    `estimates/not-judged` still passes), so S25's row of §5.3 is held by `ozni_sema_report_once`.
  - **Two dashi leaves stay two only when they differ**: `[dashi, more]` of two `Dashi` combines into one leaf; the
    golden's S25 recipe chills one first (`more |> chill(10 min)`), so the mixture holds `Dashi` and
    `Dashi<temp: chilled>`.
  - **A project's action named like a std action reads the std's data** (§3.1's confirmation): a project's `action
    fry(...)` (`NAM006 localOverride`) is judged with the package's `fry` sections: a sliced onion fried `1 s` is
    `EST013 ["fry", "Onion", "1 s", "300..430 s"]`, a tofu `EST016 ["fry", "Tofu", "done"]`. The data is looked up by
    the action's name.
  - **S64's premise does not hold** (a fact the plan missed): the std's actions with `separates:` (`boil`,
    `boilFromCold`, `deepFry`, `parboil`) name a parameter other than `x`, so the step's food keeps its leaves, and
    the written-time model judges them (`EST013` for an egg boiled `1 s` at the range start; `EST016` for a tofu, the
    oracle's `boil`, `deepFry` and `parboil` cases); a project's `joins` action keeps them too (the record's `out` is
    the output before the join). No input found makes `leaves(in) != leaves(out)` for a plain call, so the green
    golden `estimates/not-judged-separates` is not written; S64 could read "a step whose leaves change in number is
    not judged (no input reaches it: an action with `separates:` keeps the leaves of `x`)", and its rows of §5.2 and
    §5.3 leave, or name the guard in `raised_parts` as unreachable.
  - **A dependency's `extend ingredient` reaches the user's foods without an import**: in
    `packages/not-judged-extended-dependency`, `deps/pantry/data.ozen`'s `extend ingredient Tofu` removes the tofu's
    `EST016` of the user's recipe; `import pantry.data.{Tofu}` is `NAM001` (the file declares no `Tofu`).
  - **`EST007` only where the package has data**: a project's `extend ingredient Onion` is `EST007`, its `extend
    ingredient Tofu` and `extend ingredient Pork` are not (the package has no section for them); S65's "(`EST007`
    for the project's)" holds for a type with package data.
  - **The definitions' paths print the diagnostics too**: `check.emit-definitions`, `check.emit-all`,
    `check.mask-bindings`, `check.mask-bindings-types`, `check.mask-golden-json` and `render` print one JSON whose
    first line holds the diagnostics, so a plain `same-diff` of the registry's line refuses each context that gains
    `EST016` (2061 runs differ on each of these paths, about 378 contexts with an `EST016`). Their `* | PATH` lines of
    §9 are `mask REGEX: same-diff:`, the mask taking out an `EST016` object of `"diagnostics"` (with the comma on
    either side, or alone) and `"infos":N`; `debug.definitions` prints the definitions alone and takes a plain
    `same-diff`. `render` of a project with errors prints its diagnostics as text (58 contexts), which the JSON mask
    does not cover: each has a line `CONTEXT | render | info-only EST016: …`.
  - **`* | * | info-only EST016` in place of a line per path**: `scripts/compare-outputs.py` takes `CONTEXT | *`
    before `* | *` and `* | PATH` before `CONTEXT | *`, so one `* | *` line covers every path that prints
    diagnostics and lets a new golden's `CONTEXT | *` line take its runs; a new golden needs a `CONTEXT | PATH` line
    only on a definitions' path whose `* | PATH` line refuses it.
  - **`bundle.unbundle` of a project with errors**: `tests/golden/record/none-default-package`'s bundle fails and
    prints its diagnostics, which gain two `EST016`; `unbundle` reads that text and reports one `SYN003` more for
    each added line, so the run has a line of its own.
  - **The counts** (`/tmp/claude-1000/s/508008018468/scratchpad/f21-count.py`, the probe `ebnow/unjudged`'s
    command reading `EST016` from `check`'s output, at `HEAD` of the branch): 413 distinct lines of an input, an
    action, a type and a value in 349 of 1,814 inputs (the range start's 398 in 336, and the new goldens); by value
    392 `done`, 19 `par`, 2 `surface`; `simmer` of `Dashi` 148; the five `Hazard` ingredients 129 lines in 115
    inputs. The comparison of the range start with `HEAD` (no `--changed` file): 22,053 runs differ in 3,037
    contexts, of which 2,061 on each JSON path of the definitions. 341 expected outputs of `tests/golden` change
    (every changed line an `EST016`, the estimates' line, the result's counts, a JSON line that differs only by
    them, or the registry's line); the documents: 2 examples of `cli/README.md`, 23 of `reference/language.md`, 3 of
    `docs/concept.md` and one new of `reference/estimates.md`; `README.md`, `renderers/README.md` and
    `site/index.html` do not change.
  - **The oracle**: `scripts/es-oracle.py` builds 90 cases of `EST016` from the std's text (the 15 ingredients with
    a `doneness` axis that does not start at `done`, times the six timed actions whose output sets `doneness`), so it
    counts 929 cases; at `HEAD` 0 differ, with the core of the parent 80 (the cases that want an `EST016`; the
    package has data for 10 of the 90). `scripts/rules_build.py` wants at least 900 (it wanted 60).
  - **The variant `empty`'s probe** (S31): `api-estimates-layer` reads `tests/golden/estimates/written-short.ozen`:
    no `EST016` with the package, at least one with the variant `empty`; `api-estimates-layer: 40 items`.
  - **The kinds of the arguments**: three, `['action', 'ingredient', 'value']`; the value is shown by its phrase
    (`value-done`, "cooked through"; "火が通った").
  Corrections of §4, §5.2 and §5.3 found there:
  - S25 could add: "(the core's `ozni_sema_report_once` keeps one of two equal diagnostics)".
  - S30 could read `EST016 ["sear", "Pork", "done"]` (the arguments carry the value, D11).
  - S38 could read `['action', 'ingredient', 'value']`.
  - S64: see §3 above (no input reaches it).
  - S65 could read "(`EST007` for the project's section of a type the package has data for)".
  - §5.2's P2-1 row: `estimates/not-judged-separates` is not written (S64, §3); `scripts/test-compare-outputs.sh` has
    also `info-only-estimates-line-alone` and `info-only-estimates-line-layers`; `scripts/test-rules-build.sh` has
    `api-estimates-layer-empty-judged` and `api-estimates-layer-new-not-judged`; S65's dependency is
    `packages/not-judged-extended-dependency`, S66's checked bundle `bundle/not-judged-bundled-check`.
  - §5.3 S25: the break "report per leaf" cannot fail (`ozni_sema_report_once`); S32: "make it a code of no category"
    does not build (`OZNI_D_EST_heatingNotJudged` carries the category); S30: the std has no `sear`, so "look the data
    up by the std's action of the same name" has no form; the break run is "report only for the std's actions"
    (fails `not-judged-project-action`); S65: "read only the package's sections" run as `ozni_project_estimates`
    taking only `packaged` sections (fails `not-judged-extended` and `packages/not-judged-extended-dependency`); S35
    ("skip the dishes of a menu") and S66 ("drop the project's estimates sections from a bundle") were not run: the
    analysis has no menu flag to skip by, and the bundle's writer is outside P2-1's files.
  Also found:
  - **The CLI tests change** (a fact the plan missed; §4.10's D11 row and §7's P2-1 row name no file of `tests/cli`):
    `lib.sh`'s `recipe` simmers rice `20 min`, which the estimates cannot judge, so `G-CLI-TESTS` failed 6 of 80
    cases. `4feb3814` updates `lr-emits-same`, `lr-formats-same` (the estimates' version read from
    `estimates/package.ozen`), `out-layout` and `record-emit`, and adds `judged` to `lib.sh` (a rice simmer time) for
    `flag-matrix` and `es-flag-commands`, whose cases read the first line of an option's error and compare `debug ir`
    with the estimates on and off. `G-EB-SURFACE` does not read `tests/`.
  - **A stray line in §5's first block**: `568c1896` put the line `- After the line of the phase gate P1: ...` inside
- Phase gate P2-5 (after P2-1 to P2-4): `push-local: 53 goals, 53 passed, 0 failed, 11 not run`; `G-EB-SAME` `compare: 3071 contexts, 91493 runs, 0 differ, 20378 allowed, 0 stale, 22.3% allowed`; `G-EB-SAME-P1` `compare: 3037 contexts, 90457 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; `G-EB-LANG` `lang: 0 differ, 1 compare`; `G-EB-SURFACE` `surface: 0 0`; `G-EB-BOUNDARY` `boundary: 0 0 0 0 0 0`; `G-CORE-SPEED` and `G-REPO-PUBLIC` pass; push `ec02f2f5`; ci.yml run 50526900638 and agents.yml run 50526900695 succeeded.
- Last gate P3-2 (after the audit P3-1): `push-local: 53 goals, 53 passed, 0 failed, 11 not run`; `G-EB-SAME` `compare: 3075 contexts, 91619 runs, 0 differ, 20446 allowed, 0 stale, 22.3% allowed`; `G-EB-SAME-P1` `compare: 3037 contexts, 90457 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; `G-EB-LANG` `lang: 0 differ, 1 compare`; `G-EB-SURFACE` `surface: 0 0`; `G-EB-BOUNDARY` `boundary: 0 0 0 0 0 0`; `G-CORE-SPEED` and `G-REPO-PUBLIC` pass; push `5259d3a5`; ci.yml run 50537248146 and agents.yml run 50537248116 succeeded.
- P3-3: the estimates' version 0.6.0 (`c1e25ded`), with `reference/estimates.md`'s and `cli/README.md`'s lines and also the examples of `reference/language.md` (19 lines) and `docs/concept.md` (2), which print `estimates version=`; `G-REPO-EST-VERSION`, `G-REPO-VERSION` and `G-DOCS-EXAMPLES` pass.
- Release (P3-4): `Release 0.10.0` `1dc27a6a` (`push-local: 53 goals, 53 passed, 0 failed, 11 not run`; ci.yml run 50542540164 and agents.yml run 50542540187 succeeded; the `pages` run 50542540191 failed twice on GitHub's artifact service, outside `G-EB-CI`); the tag `v0.10.0` at it; the tag's ci.yml run 50546218558 failed its `fuzz` job on the runner's speed (no crash; every target, `parse` too, ran a half to a fifth of the previous executions, and the local ASan build checks the goldens as fast as before) and succeeded when the job ran again; the release.yml run 50546218578 waited for it and succeeded when run again: release `v0.10.0` published 2026-12-20T00:04:48Z with 4 assets; `G-EB-RELEASE` `release: ok`; `G-REPO-EST-VERSION` passes.
- End (2026-12-20): the check makes step and plate records in place of the estimates' seven requests, and the estimates choose their own models from them, their rows in `estimate_items.def`, their results in the part `settled`, with the layer check's rule `write` over the analysis and the schedule and its new rules `setting` and `record`; a heating step the estimates cannot judge is the info `EST016 heatingNotJudged`; the meats (Pork, Chicken, Beef, Buri) have heating data, with the lint `G-STD-HAZARD-HEATING`; an estimate keeps every source it cites; the estimates are 0.6.0 and Ozen 0.10.0 is released. Handed on: §8's items, the out-of-scope findings of P3-1 (the IR invariant of a recipe with a food parameter run as an entry, a variant's `takes time / 2`, `build_one`'s fixed buffers, the name of a `vesselOrder` cycle).
    the bash block of `G-EB-SAME` (after `P1=...`); run as written, bash tries the command `-`. It reads as a §9 line
    and belongs there (or is dropped).
  For §8:
  - The samples' `EST016`, counted over the runs of each `expect.yaml` with `check`: `T1` 2 (`fry` and `simmer`
    `Buri`), `T2` 12 (`simmer` `Chicken`, `Dashi`, `Tofu`), `T3a` 2 and `T3b` 2 (`fry` `Pork`, `simmer` `Dashi`), `T4` 2
    (`fry` `Karubi`), `dishLunch` 2 (`simmer` `Dashi`), `menuA` 2 (`fry` `Komagire`), `menuC` 4 (`fry` `Pork`, `simmer`
    `Dashi`), `menuD` 4 (`fry` `Carrot`, `Komagire`); `G-SAMPLE-CHECK` passes with `samples/` unchanged.
- **Found by P2-2 and P2-3.**
  - **D12's count (P2-2, 2026-12-20)**, the probe's command reading `EST016` from `check` at `d5d281c5`
    (`/tmp/claude-1000/s/508008018468/scratchpad/f22-count.py`, 1,802 inputs and the 12 samples): the lines of the
    four meats and their aliases by std action: `fry` (`Pork` 51, `Beef` 5, `Chicken` 3, `Komagire` 2, `Karubi` 1,
    `Buri` 1), `simmer` (`Pork` 26, `Chicken` 5 to `done` and 1 to `par`, `Beef` 2, `Buri` 2), `deepFry` (`Chicken`
    12, `Pork` 1), `boil` (`Pork` 4), `parboil` (`Chicken` 2, to `par`); `boilFromCold` none. The projects' actions
    beside them: `poach` and `steep` (`Pork` 3 each), `sear` (`Pork` 2, `Beef` 2 to `surface`). So the data is `fry`
    and `simmer` for the four, `boil` and `deepFry` for `Pork`, `deepFry` and `parboil` (`par`) for `Chicken`: twelve
    values. The one `simmer` of `Chicken` to `par` (`until/food-data-later`, `simmer(..., 2 min, until: doneness >=
    par)`) gets no `par` value (D12 names the actions' stage values, and `simmer`'s output is `done`), and keeps its
    `EST016`.
  - **The values** (`estimates/ingredients.ozen`): seven cite guides of `estimates/sources.ozen`, five are
    provisional with the searches of 2026-12-20 in `spec/sources/search-log.yaml`:
    - `Pork`: `fry` `done: 1..3 min` (`purduePorkNoodleBowl`, Purdue Extension, pork loin chops in thin strips),
      `simmer` `done: 10..15 min` (provisional), `boil` `done: 3..5 min` (provisional), `deepFry` `done: 3 min`
      (`sakaiTonkatsu`, Sakai City's health centre, a 1 cm cutlet at 180 ℃).
    - `Chicken`: `fry` `done: 3..5 min` (`osuStirFryNoodles`, Oregon State University Extension, thin strips),
      `simmer` `done: 10 min` (`osuSweetSourChicken`, the same, 1-inch pieces covered on low heat), `deepFry` `done: 3
      min` (`sakaiKaraage`, Sakai City, bite-size pieces 1.5 cm thick at 180 ℃), `parboil` `par: 1..2 min`
      (provisional).
    - `Beef`: `fry` `done: 3..5 min` (`msuBeefStirFry`, Mississippi State University Extension, strips "until
      browned"), `simmer` `done: 10..15 min` (provisional).
    - `Buri`: `fry` `done: 10 min` (`tamaFuchuBuriTeriyaki`, a health centre of Tokyo, fillets pan-fried after
      searing; a PDF, its sha256 in the source's `location`), `simmer` `done: 10..15 min` (provisional).
    - A single time (`3 min`, `10 min`) is a stage value the estimates take as a range of one point (`600 s` in
      `EST013`'s arguments); `G-STD-STATIC`'s `provisional-point` refuses only a provisional point, and the points
      cite guides.
    - Every value is a stage value, as D12 decided. Two guides state a thickness (Sakai's 1 cm and 1.5 cm), which
      the model `heatUp`/`at`/`soften` could take as `at` (plan 7's D13); it is not used, since `heatUp` and the
      whole meat's `thickness` would be provisional values no input reads.
  - **Refused** (the searches' `consulted` and `reason`): USDA FSIS's "Chicken from Farm to Table" (HTTP 403 to the
    fetch; the copies give the simmering times of whole pieces of 4 to 8 oz, 25 to 50 minutes, which would warn
    every recipe that simmers bite-size chicken, `T2`'s two steps of `10 min` among them); Oregon State's "Mix and
    Match Stir-Fry" (any protein, tofu and cooked beans included, 5 to 7 minutes: not a time of pork, and it would
    warn the samples' pork fried `3 min`: `T3a` and `T3b` `stirFry.ozen:11`, `menuA` `yakisoba.ozen:12`, `menuC`
    `stirFry.ozen:11`); NDSU's Prairie Fare (times in words, which the checker does not read, and cooked chicken);
    Kawasaki City's buri teriyaki (`city.kawasaki.jp` is no host of the checker's list); Sakura City's nikudōfu
    (search result: the pork is fried before it simmers); the food safety pages of MHLW, Tokyo, Saitama, Shiga,
    Tochigi and Sakai (the centre's temperature only). No guide gives a time to simmer or boil raw pork, to simmer
    raw beef or buri, or to parboil chicken to `par`.
  - **The provisional values are chosen not to warn a sample** (D12, S68): their lower ends are at or below the
    samples' steps (`T1`'s buri simmered `20 min`; no sample simmers or boils a raw pork or beef, or parboils a
    chicken), and the sourced values happen to hold too (`T2`'s chicken simmered `10 min` against `10 min`, `T1`'s
    buri fried `10 min` against `10 min`, the pork fried `3 min` against `1..3 min`, `T4`'s `Karubi` fried `5 min`
    against `3..5 min`). `G-SAMPLE-CHECK` passes with `samples/` unchanged; the samples' `EST016` of the meats leave
    (`T1` 2, `T2` 4 of 12, `T3a`, `T3b`, `T4`, `menuA`, `menuC` and `menuD` 1 or 2 each; their `EST013` lines are the
    range start's).
  - **The steps an accepted value makes `EST013`** (S68, §8's third item): no step of a sample or of
    `site/index.html`; two goldens' steps: `state/effect-time.ozen:4` (pork fried `10 s`, against Purdue's `60..180 s`)
    and `renderers/test/inputs/record.ozen:22` (beef fried `120 s`, against Mississippi State's `180..300 s`); one
    golden's step is `EST013` by a provisional value: `actiondef/out-tuple.ozen:10` (buri simmered `300 s`, against
    `600..900 s`).
  - **The changed outputs** (`G-EB-SAME` with no line of P2-2, the range start against `HEAD`): most runs that P2-1
    gave an `EST016` of a meat are the range start's again (the meat is judged and long enough), so only 22 contexts
    differ beyond §9's lines of P2-1: the four new goldens, `EST013` in the three steps above, `ASM010` in place of
    `SCH012` for an `until:` step on pork in eight goldens of `record/` and in `until/no-data`, `EST001` in
    `samepot/held` (pork, now with a time, added beside a raw onion), `EST007` where a project's `extend ingredient`
    of a meat now replaces the package's (`estimates/not-judged-project-action`, `estimates/not-judged-stage`,
    `bundle/not-judged-bundled`, `bundle/not-judged-bundled-check`), and `<global> | debug.embedded-estimates`. 17
    of P2-1's `CONTEXT | render | info-only EST016` lines become stale (their only `EST016` was of a meat) and leave.
  - **The definitions' paths shift with the project's files**: the meats' sections and the guides are lines of the
    definitions whose `"file":N` is the package file's number, which depends on how many files the project has, so
    the diff is not one diff for every run (144 groups on `check.emit-definitions`). §9's mask lines of the
    definitions' paths take out `"file":\d+` as well, and the plain `same-diff` lines of `debug.definitions` and
    `as-written: debug definitions` become `mask "file":\d+: same-diff:`.
  - **Goldens whose names speak of no data**: `until/no-data` (pork simmered `until:` done) and the `record/` goldens
    of an unknown time used pork as a food without data; they now estimate it (`ASM010 600..900 s`). The `SCH012` of
    a food without data keeps its other goldens (`estimates/rise`, `not-judged-until`, …); renaming or moving these to
    a food without data is left to a later change (a changed input passes at its parent, so red-first would need a
    line).
  - **`estimates/sources.ozen` holds Japanese** (a fact the plan missed): the guides of Sakai and Tokyo are cited by
    their Japanese titles, publishers, locations and quotes, as `stdlib/sources.ozen`'s Japanese sources are, and
    `G-DOCS-ENGLISH` refused the file; `scripts/japanese-allowed.txt` gains `estimates/sources.ozen	source-quote`
    beside `stdlib/sources.ozen`. The overview's Language rule names `stdlib/sources.ozen` alone for the quotes of
    sources; its sentence could name `estimates/sources.ozen` too (`.rulesync/rules/overview.md`, then
    `scripts/rulesync.sh generate`). §4.10's D12 row and §7's P2-2 row could name `scripts/japanese-allowed.txt`.
  - **The oracle** (S47, S67): `scripts/es-oracle.py` builds its cases from every section of the package, so the
    meats' twelve sections add 420 cases with no change of the oracle (`oracle: 1349 cases, 0 differ`, from 929). Its
    check of the data gains two faults: a stage value whose lower end is not above 0 (`NAME: the lower end of
    ACTION.STAGE is not above 0`) and a `par` range whose lower or upper end is not below that of `done` in the same
    section (`NAME: the lower end of ACTION.par is not below that of ACTION.done`); the egg's `fry` (`par: 1..2 min`,
    `done: 2..4 min`) passes, since its ends are below end by end. Cases `meat-par-above-done` and
    `meat-lower-end-zero` of `scripts/test-es-oracle.sh` (35 cases).
  - **The documents**: four examples of `reference/language.md` (`sweetPork`'s fry, the two dinners' simmers of pork
    and chicken, `pork.ozen`'s fry) and one of `docs/concept.md` (`stew.ozen`'s fry) lose the `EST016` of a meat and
    the estimates' line; `README.md`, `renderers/README.md`, `cli/README.md`, `reference/estimates.md` and
    `site/index.html` do not change. `G-REND-TESTS` passes unchanged (`renderers/test/expected/` does not change).
  - **The count after the data** (the same command at `HEAD`): 296 lines in 256 of 1,806 inputs (413 in 349 before);
    the five `Hazard` ingredients 16 lines in 16 inputs (129 in 115), all of the projects' actions (`poach`, `steep`,
    `sear`) but `simmer` of `Chicken` to `par` (`until/food-data-later`) and `parboil` of `Chicken` to `par`
    (`estimates/not-judged-stage`, whose project's section replaces the package's).
  - **A CLI test changes** (a fact the plan missed; §7's P2-2 row names no file of `tests/cli`):
    `tests/cli/lr-formats-same.sh` fries a `Karubi` `5 min` and wanted its `EST016` and the estimates' line; with the
    beef's `3..5 min` the run prints the plate's `ASM007` and its result only (`G-CLI-TESTS` failed 1 of 80 before).
    Its commit comes before the data's, so it fails at its parent.
  - **P2-3 (2026-12-20)**: `scripts/rules_docs.py hazard-heating` reads the top-level `trait` and `ingredient` lines
    of `stdlib/*.ozen` (a name with a capital first letter, the traits with their arguments `<...>` taken out) and
    the `extend ingredient` blocks of `estimates/*.ozen` (strings and comments taken out, the braces followed): an
    ingredient passes when a block of its name has `estimates`, `heating`, an action and a field at that depth. A
    `dirt` (`rawMeat : Hazard`) is not an ingredient and its name starts with a small letter; an `alias` is no
    declaration the lint reads. At `HEAD`: `hazard-heating: 10 items, 0 failed` (the five ingredients, each twice:
    found and with data).
  - **The case names**: the plan's `empty-input` is taken in `scripts/test-rules-docs.sh` (the first case of
    `claudemd`); the lint's is `hazard-heating-empty-input`. Two more cases than §5.2 names: `hazard-empty-action`
    (a `heating` whose action has no field) and `hazard-no-heating` (an `estimates` section with `thickness` only).
  - The cases need no line of `scripts/red-first-exceptions.txt` (P1-3's fact: the script reads no self-test).
  Corrections of §4, §5.2 and §5.3 found there:
  - S41 could read: "... for the actions D12 names (`fry` and `simmer` for the four, `boil` and `deepFry` for `Pork`,
    `deepFry` and `parboil` for `Chicken`), each value citing a source of `estimates/sources.ozen` or
    `@source(provisional)`".
  - S42: the ranges are `600 s` (chicken simmered), `60..180 s` (pork fried), `180..300 s` (beef fried), `600 s` (buri
    fried), `600..900 s` (buri simmered).
  - S67 could add: "(end by end: the egg's `fry`, `par: 1..2 min` beside `done: 2..4 min`, passes)".
  - S68 could add: "(and no step of `site/index.html`)".
  - S50 could name `hazard-heating-empty-input` in place of `empty-input`, and add `hazard-empty-action` and
    `hazard-no-heating`.
  - S69 could add: "(a `dirt`'s name starts with a small letter and is not read as an ingredient)".
  - §5.2's P2-2 row: `estimates/meat-parts` also fries `Chicken<thigh>`; the oracle's cases are `meat-par-above-done`
    and `meat-lower-end-zero`.
  - §5.2's P2-3 row: `hazard-heating-empty-input` in place of `empty-input`; `hazard-empty-action`, `hazard-no-heating`.
  - §5.3 S43's break "round the written time up" was run as "the written time's upper end rounded up and one second
    added" (`meat-bounds` fails); S44's as "the `until:` model reads no stage field"; S47's as a build with the chicken's
    `fry` `4..5 min` and the text left at `3..5 min`; S48's ("look the data up by the alias's own node") was not run:
    the alias is resolved in the check (`food_alias`, `core/src/food.c`), outside P2-2's files.
  - §5.3 S69's break "read every declaration with Hazard as an ingredient" was run as the lint reading `dirt` and
    `alias` lines with names of either case (`hazard-dirt-ok` fails; `hazard-alias-ok` passes under it, since an
    alias names an ingredient, not a trait).
  For §8:
  The second item could gain, after its first sentence (a draft; the item keeps its reason):
  
  - Whether the meats' values (D12) are plausible for a home kitchen, and each source P2-2 accepts or refuses as a
    guide; their numbers in the quote are `G-STD-SOURCES`'s. P2-2 accepted seven values from five guides: Purdue
    Extension (pork strips fried 1 to 3 minutes or to 145 °F), Oregon State University Extension (chicken strips fried
    3 to 5 minutes; 1-inch pieces simmered 10 minutes), Mississippi State University Extension (beef strips fried 3 to
    5 minutes "until strips are browned", a colour and not a doneness), Sakai City's health centre (a 1 cm pork cutlet
    and 1.5 cm chicken pieces deep-fried 3 minutes at 180 ℃, the page's correct recipes beside its failures) and a
    health centre of Tokyo (buri pan-fried about 10 minutes after searing, a recipe sheet of a frailty programme, PDF);
    five values are provisional (pork simmered `10..15 min` and boiled `3..5 min`, beef and buri simmered `10..15 min`,
    chicken parboiled to `par` `1..2 min`). It refused FSIS's table of whole chicken pieces (25 to 50 minutes) and
    Oregon State's stir-fry of any protein (5 to 7 minutes), each of which would warn steps of the samples a person
    calls correct (`T2`'s chicken simmered `10 min`; the pork fried `3 min` of `T3a`, `T3b`, `menuA`, `menuC`). Each
    meat's time is a stage value whatever the size, so a whole breast or a thick cutlet is judged by the time of
    thin or bite-size pieces — Reason a command cannot decide: the checker reads numbers in a quote, not whether a
    city's recipe sheet or a university's recipe is a guide in plan 7's sense, whether "browned" means cooked
    through, or whether a size-free time suits a home cook's piece of meat.
  
  The third item's count (S68, written by P2-2): no step of a sample or of `site/index.html` is made `EST013` by an
  accepted value; two goldens' steps are (`state/effect-time.ozen:4`, pork fried `10 s`, Purdue;
  `renderers/test/inputs/record.ozen:22`, beef fried `120 s`, Mississippi State), both written as short steps; the
  guides that would have warned samples were refused (above).
- **Found by P2-4.**
  - **P2-4 (2026-12-20)**: `ozni_est_sources` (`core/src/estimate.h`) holds one member, `names`, an `ozni_table` of
    `ozni_index` that `add_source` (`core/src/estimate.c`) makes on the first name it adds; `OZNI_EST_SOURCES` is gone.
    `add_source` takes the `ozni_ctx` (its arena, and `oom` when the table cannot be made or grow). The models'
    roll-backs (`heating_model`, `rise_of`, `ozni_estimate_leaf_time`), which set `n` back, truncate the table
    (`keep_sources`); the two loops that copied names (`ozni_estimate_until`'s rise, `ozni_estimate_order`'s raw leaf)
    are `add_sources`; `ozni_estimates_note` adds a result's names to `c->est.sources` with `add_sources`, so its own
    loop of the same check is gone, and the context's table is made on the first name noted.
  - **A copy of the struct shares the table**: `ozni_estimate_written` copies a leaf's `used` into its result and
    `ozni_estimate_order` copies `used[a]` and then adds `used[b]` into it; neither reads the copied one after, so no
    copy is taken. `core/src/estimate_stage.c` reads the results only through `ozni_estimates_note` and
    `ozni_estimate_used` and does not change (§4.10's "if a model's result copies the sources" does not apply).
  - **The golden's ingredients have no trait**: the probe of plan E's P5-1 declared `Egg1` to `Egg10` as `Hazard`, and
    `until: doneness >= par` then reports ten `SAF001 undercooked` (exit 1). `tests/golden/estimates/sources-many`
    declares them with no trait, so the step of S72 stays as written and the output holds only `SCH009`, `ASM010` and
    the line of the estimates. At the parent the golden differs only in the line `sources=` and the JSON's
    `estimates.sources` (`s1` to `s8`).
  - **No expected output but the new golden names more than three sources** (the lines `sources=` and
    `"sources":[…]` of `tests/golden`, `samples` and `renderers/test`), as §3 had it at the range start.
  - **The definitions' paths need lines of the context**: the golden's runs on `check.emit-definitions`,
    `check.emit-all`, `check.mask-bindings`, `check.mask-bindings-types`, `check.mask-golden-json` and `render` print
    the sources beside the registry's `EST016`, so each has a `CONTEXT | PATH` line of §9 beside the `CONTEXT | *` one,
    as P2-1's new goldens have.
  - The break of S72's row ("keep a fixed array of eight names", run as `add_source` returning at eight names):
    `estimates/sources-many` fails (`sources=s1,s2,s3,s4,s5,s6,s7,s8`); undone, it passes.

### 3.1 To confirm at the start of a phase

- P0-1: that plans A, G, B1, B2, C, D and E have ended (their files are lines of `plans/README.md`) and `v0.9.0` is
  published (`gh release view v0.9.0`); the estimates' version at `v0.9.0`, `0.5.0` by X1, written in §3 (D2, R6);
  which of plan A's standing goals exist (`G-CORE-SPEED`, `G-REPO-PUBLIC`, `G-REPO-EST-VERSION`, `G-REPO-EXCEPTIONS`)
  and the line form of `scripts/compare-outputs.py` (D3); plan D's files, parts and names of the functions §3 lists,
  and whether D's rule `write` exists with a scope list; plan E's changes to `core/src/state.c`,
  `core/src/estimate*.c` and the liquids' `temp` (L8, which would change the parts' `hot` and `cold`; E did not
  carry it out, D5); the facts of §3
  retaken at the range start, with §3, §4 and §5 (the function list of `G-EB-PINS`, the files of `G-EB-SURFACE`)
  corrected where they moved; the decisions of §2 (decided on 2026-12-17) read again against those facts.
- P1-1: that `G-EB-PINS`'s coverage build links and writes its counts with `scripts/build-plain.sh` at the range start
  (a wrapper `CC`; if the script cannot take one, the block compiles the same sources itself); the coverage of its
  functions, and for each line not reached, an input that reaches it or the reason it is an allocation's failure.
- P0-1: the standing goal plan D left for the order of `run.c`, if any, which P1-4 runs in place of `G-CS-ORDER`
  (none: §3, D3).
- P1-2: that the check's paths that read whether the estimates are on (`ledger.c:752`–`:753`, which also sets
  `liquid`) give the range start's outputs with the record made in both settings; that a copy of a `food` taken when the record is made reads the same through the check's read functions at
  the analysis' stage as the live food did when the request was made (the members a later step changes:
  `waited`, `held_*`, `derived`); where one does not, the record keeps the fact instead of the copy, and §4 says so.
- P1-3: the rows of `core/src/lang_items.def` that only the analysis reads after P1-2 (§3's seven, or more).
- P1-4: every reader of `time_lo`, `time_hi`, `time_unknown`, `estimated_steps` and the origin `RO_ESTIMATE` at the
  range start (`ir_out.c`, `plan.c`, `record_out.c`, the steps' JSON); none is left reading the IR node for an
  estimated time.
- P2-1: the count of runs that gain `EST016` (the probe's command on the range start's inputs and on the examples of
  the documents of §3), and whether a project action named like a std action (`fry` of a project) reads the std's
  data; the probe's command run on each sample, its count of `EST016` written into §8's first item.
- P2-2: the steps of the samples, the goldens and `site/index.html`'s example that each value would make `EST013`,
  before the value goes in (D12).
- P2-2: the inputs that apply each std timed action to each meat (D12's count).

---

## 4. Behaviour

### 4.1 The step record (D6, D8)

- **S1** With the estimates on, the check makes one step record for each call of an action that takes a food, after
  the call's IR node is made, holding the call's place, the action and its definition, the arguments with their
  parameters, the leaves before and after, the written time when set and known, the `until:` target, whether a time
  parameter exists, is set and is unstated, the IR number, the record slot and whether the record checks are on.
- **S2** Where the check leaves a plated mixture's liquid to the estimates (a mixture not declared liquid), it makes
  one flow record of the leaves, and one placement record, naming the flow record, the item and the vessel, for each
  vessel without `HoldsLiquid` it would have reported.
- **S3** With the estimates off, the check makes the same records, the analysis runs no model, and an `until:` step
  is `SCH012` with its IR time unknown, as at the range start (`tests/golden/estimates/rise`).
- **S4** No file of the check layer names a kind of request or a model: `OZNI_EST_UNTIL`, `OZNI_EST_ORDER`,
  `OZNI_EST_FLOW`, `OZNI_EST_LIQUID`, `OZNI_EST_WRITTEN`, `OZNI_EST_WAIT`, `OZNI_EST_EVAPORATION` and
  `ozni_sema_est_request` appear in no file of `core/src` (`G-EB-BOUNDARY` `a`).
- **S5** No file of the check changes a record after making it: the table of records is only pushed to, never read
  for writing with `ozni_table_at`, in the check's files (`G-EB-BOUNDARY` `d`).
- **S6** The functions that chose a model for the check (`ozni_sema_est_part`, `est_parts`, `std_heat`,
  `heat_argument`, `uncovered_lid`, `ozni_sema_written_time`, `ozni_sema_evaporation`, `ozni_sema_wait`,
  `uneven_addition`'s request, `queue_flow`) are defined in no file of the check layer (`G-EB-BOUNDARY` `b`).
- **S7** `food` has no member `waiting`, `waited` or `wait_request`; a leaf names the record of the step that made it
  (D8) (`G-EB-BOUNDARY` `c`).
- **S58** No file of the check reads whether the estimates are on, but to set it from the options
  (`G-EB-BOUNDARY` `f`).
- **S59** A record is made after the call's record slots, and its leaves after the step are those before the join of
  plan 7's D6: a `joins` action's models read the leaves the range start's read (`G-EB-SAME-P1`, the goldens of
  `joins`).
- **S8** The record's type is in `core/src/step_record.h`, a file of the check layer in `scripts/layers.txt`, and
  `core/src/estimate_req.h` is gone (`G-EB-BOUNDARY` `e`, `G-CORE-LAYERS`).

### 4.2 The models chosen by the estimates (D6, D14)

- **S9** The time of a step with `until:` (`ASM010`, the IR's and the schedule's times, the record's origin
  `estimate`) and `SCH012` for one not estimated are the range start's on every input.
- **S10** `EST001 unevenAddition` is the range start's on every input.
- **S11** `EST002 liquidOnDryVessel` and the check's own diagnostic of a liquid on a dry vessel are the range start's
  on every input.
- **S12** `EST013 shortHeating` is the range start's on every input.
- **S13** `EST014 hazardWait`, its chains of waiting steps included (a chain broken by a step that does not wait, a
  wait of unknown time, a chain that continues into a step of another recipe called with `make`), is the range
  start's on every input.
- **S14** `EST015 liquidBoilsAway` is the range start's on every input.
- **S15** Phase 1 changes no output: the comparison of the range start with the push of the phase gate P1 gives
  `0 differ, 0 allowed, 0 stale` (`G-EB-SAME-P1`).
- **S16** Every line of the functions that make and read the requests at the range start is reached by an input of
  the comparison, but an allocation's failure and the `return` after it (`G-EB-PINS`).
- **S17** The check's cost stays within plan A's bound: `G-CORE-SPEED` passes at the phase gate P1, and
  `G-CORE-OOM` (every allocation of the goldens failed in turn) passes with the records' new allocations.

### 4.3 The estimates' language items (D9)

- **S18** `Oil`, `whole`, `boiling`, `low`, `medium`, `high` and `uncovered` (and any row P1-3 finds) are rows of
  `core/src/estimate_items.def` and not of `core/src/lang_items.def`.
- **S19** `G-CORE-LANG-ITEMS` refuses a row of the base table that only files of the analysis read (self-test
  `analysis-only-item`) and passes a row read by a check file and an analysis file (self-test `shared-item-ok`).
- **S20** A row of `estimate_items.def` with an owner is read by the analysis by its owner and name, and
  `G-CORE-LANG-ITEMS` refuses one whose owner does not declare it in the std or the estimates (self-test
  `estimates-owner-undeclared`, green when added: the script already checks every table's owners).
- **S60** A row read by a check file only through `LANG_OWNER`, `LANG_INDEX`, `LANG_NTH` or a `.def` file's text
  counts as read by the check (self-test `shared-item-owner-ok`), and `G-CORE-LANG-ITEMS`'s summary counts the rows
  `analysis only` (`ci/goals.tsv:126`, `, 0 analysis only`).
- **S71** The analysis' check of the package's values (`riseTime`, `evaporationRate`, `waitLimit`, the order of a
  range's ends) is `ozni_estimate_check_values`; `ozni_estimate_check_sizes` is named in no file of `core/src`, and
  no output changes (`G-EB-SAME`).

### 4.4 The estimates' results (D5, D7, D10)

- **S21** No file of the analysis writes a member through a part of the check: the estimated time of a step, the
  steps estimated and the origin `estimate` of a record slot are held in the part `settled`, and the IR's outputs,
  the record's output and the schedule read them through the analysis (`G-CORE-LAYERS`, rule `write`).
- **S22** No file of the schedule writes a member through a part of the check; the list of unstated times is emptied
  by the check (`G-CORE-LAYERS`, rule `write`).
- **S23** The rule `write` fails on an assignment through `s->irb.` in `estimate_stage.c` and on
  `ozni_table_truncate(s->asks.unstated_times, 0)` in `plan.c`, and passes on the analysis writing `s->settled->…`
  (self-tests `write-analysis`, `write-schedule`, `write-analysis-own-ok`).
- **S72** An estimate keeps every source its data cite: a step `simmer([e1, …, e10], until: doneness >= par)` of ten
  eggs, each with a source of its own (`s1` to `s10`), prints `estimates version=… sources=` with the ten names
  (`s1,s10,s2,…,s9`) and the ten in the JSON's `estimates.sources`, where the range start prints `s1` to `s8` (P2-4).

### 4.5 The info of a step not judged (D11)

- **S24** A step with a written time that raises the doneness of a leaf with no time in the estimates for the action
  and the value reached is `EST016 heatingNotJudged ["ACTION", "TYPE", "VALUE"]`, an info, at the step: `simmer([t,
  d], 5 min)` of a `Tofu` and `Dashi` gives `["simmer", "Tofu", "done"]` and `["simmer", "Dashi", "done"]`.
- **S25** A step gives at most one `EST016` for each type and value: two `Dashi` leaves give one.
- **S61** A meat with data for `done` only, taken to `par` by `parboil`, is `EST016 ["parboil", "TYPE", "par"]`.
- **S62** A step with a written time and `until:` is judged by its written time, and gives `EST016` for a leaf
  without data.
- **S63** A time that fails its own check (`TYP012`, the range violated) gives no `EST016`.
- **S64** A step whose leaves change in number (an action with `separates:`) is not judged by the written-time model
  and gives no `EST016`, as it gives no `EST013` at the range start.
- **S65** A project's or a dependency's `extend ingredient` with data for the action and the value removes the
  `EST016` of that type (`EST007` for the project's).
- **S66** A bundle of a project, checked, gives the project's `EST016` and the meats' `EST013`.
- **S26** A leaf with a time in the estimates gives no `EST016`, whether the step is `EST013` or not.
- **S27** A step with `until:` and no time gives no `EST016`.
- **S28** A time that the parameter's default supplies is not written and gives no `EST016`.
- **S29** A leaf already at the value the step gives gives no `EST016`.
- **S30** A project's action on a meat with data for `fry` only (`sear(time: 1 min)` of `Pork`) is `EST016 ["sear",
  "Pork"]`.
- **S31** With `--estimates off`, no `EST016`; `G-API-ESTIMATES-LAYER` passes, and its variant `empty` gives
  `EST016` where the package gave a time (a probe of `api-estimates-layer` in `scripts/rules_build.py`, the form of
  its probe of `EST015`, with a case of `scripts/test-rules-build.sh`).
- **S32** `EST016` follows the levels as `EST007 estimatesOverride` (an info) does: `--allow heatingNotJudged` and
  `@allow(heatingNotJudged)` hide it, `--deny heatingNotJudged` and `--deny EST` make it an error.
- **S33** A dependency's `EST016` is not shown in its user's output, as its other infos are not (Q3).
- **S34** With `--record`, a step gives the `EST016` it gives without.
- **S35** A dish of a menu whose step is that of S24 gets its `EST016` in the menu's run.
- **S36** When `EST016` is reported, the line `estimates version=… sources=…` is printed, and the JSON's `estimates`
  member is as without it.
- **S37** `scripts/compare-outputs.py`'s `info-only CODES:` accepts, when every code is of the analysis layer, an added
  line `estimates version=… sources=…` beside the added infos (self-test `info-only-estimates-line`), and refuses a
  changed one or one beside a code of another layer (self-tests `info-only-estimates-line-changed`,
  `info-only-estimates-line-other-layer`).
- **S38** The registry has `EST016 heatingNotJudged` (info) after the last code of `EST`, with its phrase in both
  languages, the kinds of its arguments in `renderers/lib/names.mjs` (`['action', 'ingredient']`), its name in
  `core/tests/diag-names.txt`, and its row in `reference/diagnostics.md` and `reference/estimates.md`
  (`G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, `G-STD-PHRASES`, `G-DOCS-ESTIMATES`, `G-DOCS-REFERENCE`).
- **S39** `scripts/es-oracle.py` computes `EST016` from the package's text: for each std ingredient with a `doneness`
  axis and each std timed doneness action for which the package has no time, a step with a written time gives it,
  and it agrees with the core (`G-EST-ORACLE`, its least count raised).
- **S40** `reference/estimates.md` describes the info in "Written times" in place of "without data … is not
  compared", with an example that runs (`G-DOCS-EXAMPLES`).

### 4.6 The meats' data (D12, D16)

- **S41** `estimates/ingredients.ozen` has an `extend ingredient` for `Chicken`, `Pork`, `Beef` and `Buri`, each with
  a `heating` section for the actions D12 names, each value citing a source of `estimates/sources.ozen` or
  `@source(provisional)`.
- **S42** The recipes of N8-7 are judged: `Chicken` cut `biteSize, 30 mm` and simmered `1 s` with water is `EST013
  ["simmer", "Chicken", "1 s", RANGE]`, and `Pork` cut `slice, 3 mm` and fried `1 s` is `EST013 ["fry", "Pork", "1 s",
  RANGE]`, `RANGE` the value of the data in whole seconds; `Beef` fried and `Buri` fried and simmered likewise.
- **S67** Each meat's values are consistent: a lower end above 0, and a `par` range, if any, below the `done` range of
  the same action (`G-EST-ORACLE`'s check of the data, as it checks `riseTime`).
- **S68** The data adds no `EST013` to a sample: `samples/*/expect.yaml` and the samples' `EST013` lines are the range
  start's, but those §8's item names (D12).
- **S43** For each meat and action with data, a written time equal to the data's lower end gives no `EST013` and one
  a second below it gives `EST013`.
- **S44** A step with `until:` and no time on a meat with data gets `ASM010` with the data's time, where it got
  `SCH012` at the range start.
- **S45** `G-STD-SOURCES` passes: each provisional value of the meats is covered by a search the range adds, dated
  no earlier than the range start (`G-EB-SEARCHED`), with an English `reason`; each value citing a guide or a
  primary source has its numbers in the quote.
- **S46** `G-STD-PROVENANCE` and `ozen debug std-check` give no fault for the meats' data.
- **S47** `G-EST-ORACLE`'s cases of `EST013` include the meats' data and agree with the core.
- **S48** A part (`Pork<loin>`) and an alias (`Komagire`, `Karubi`) of a meat read the meat's data: a short step is
  `EST013`, not `EST016`.

### 4.7 The lint (D13, D16)

- **S49** `G-STD-HAZARD-HEATING` passes at the end: each of the five `Hazard` ingredients of the std has heating data.
- **S50** It fails on an ingredient with `Hazard` and no data (self-test `hazard-no-data`), with `Hazard` through a
  trait and no data (`hazard-through-trait`), and with an empty `heating` (`hazard-empty-heating`); it passes an
  ingredient with data (`hazard-data-ok`) and fails on an empty std (`empty-input`).
- **S69** It asks nothing of a `dirt` with `Hazard` (`rawMeat`) or of an `alias` of a `Hazard` ingredient
  (`Komagire`) (self-tests `hazard-dirt-ok`, `hazard-alias-ok`).
- **S51** It is a row of `ci/goals.tsv` with the gate `lint`, and plan A's commit-time budget holds
  (`G-REPO-LINT-BUDGET`).

### 4.8 Boundaries and the release

- **S52** Every output of the goldens, the samples and the renderer inputs that differs between the range start and
  `HEAD` is accepted by a `- Changed output:` line of §9, each line counts for at least one output, and nothing else
  differs (`G-EB-SAME`).
- **S53** With the estimates off, Phase 2 changes no output on the seven paths with the estimates off and the
  commands written in goldens with `--estimates off` (`G-EB-LANG`); the other paths with the estimates off are the
  goldens' own runs (`G-CORE-GOLDEN`).
- **S70** Every example of the documents that a gate runs shows `HEAD`'s output (`G-DOCS-EXAMPLES`, every row;
  `G-DOCS-SITE`; `G-DOCS-REFERENCE`).
- **S54** No file of `cli/src`, `schemas/`, `bindings/`, `stdlib/` (but `stdlib/package.ozen`'s version), `spec/vocab/`,
  `samples/` or `tools/` changes,
  no file of `renderers/` but `renderers/lib/names.mjs`, `renderers/test/eb-diag-kinds.test.mjs` and
  `renderers/test/expected/`, and no file of `core/` outside §4.10's list (`G-EB-SURFACE`).
- **S55** No commit message of the range and no line it adds outside `plans/` names a personal path
  (`G-REPO-PUBLIC`).
- **S56** The estimates' version is the next minor of `v0.9.0`'s, `0.6.0`, at the commit `Release 0.10.0`
  (`G-REPO-EST-VERSION`).
- **S57** `VERSION` and `stdlib/package.ozen` are `0.10.0` at the commit of the tag `v0.10.0`, and the release is
  published with its assets (`G-EB-RELEASE`, `G-REPO-RELEASE-PUBLISHED`).

### 4.9 The changed outputs (predicted; §9 holds the lines)

- Phase 1: none (S15).
- Phase 2, P2-1: `* | PATH | info-only EST016: …` for each path that prints diagnostics (`check`, `check.json`,
  `check.record`, `build`, `build.sarif`, `bundle`, the commands written in goldens that print them); the goldens
  run with `--deny EST` (`estimates/evaporation-levels`, `estimates/order-deny-category`) by context, if a step of
  theirs is not judged (their result changes); the paths that
  print the registry (the definitions' paths, as plan 8's `EST015` did) with plan A's `same-diff`; the new goldens by
  context.
- Phase 2, P2-2: the contexts whose steps heat a meat with a std action, by context (`CONTEXT | * | …`): `EST013`
  where a step is short, `ASM010` and the IR's, the schedule's, the steps' and the rendered times where an `until:`
  step gains an estimate, `EST016` gone for the meat; `<global> | debug.embedded-estimates`; the paths that print the
  estimates' definitions with `same-diff`; `renderers/test/expected` where a renderer input's `until:` step on a meat
  gains a time.
- Phase 2, P2-4: the new golden by context only; no input of the range start has more than eight sources (§3).
- Phase 3: the estimates' version is raised after the last `G-EB-SAME` (D2), so no line names it.

### 4.10 Where the code goes

| Part | Files |
| --- | --- |
| D14 | `tests/golden/estimates/pin-*` (new, if P1-1 finds lines to reach), `scripts/red-first-exceptions.txt` |
| D6, D8 | `core/src/step_record.h` (new, check; replaces `core/src/estimate_req.h`), `scripts/layers.txt`, the check's files that made requests (`core/src/sema.c`'s `ozni_sema_est_request`; `core/src/call.c`; `core/src/ir_record.c`'s `ozni_sema_rslot_call`; `core/src/state.c`; `core/src/ledger.c`), `core/src/sema_int.h` (`food`, the part `asks`), `core/src/estimate.c`, `core/src/estimate.h`, `core/src/estimate_stage.c`, `core/src/plan.c` (its read of the `UNTIL` requests), `scripts/ledger-functions.txt` (`queue_flow`, and `liquid_diag` if it leaves), `core/README.md` |
| D9, D5 (S71) | `core/src/lang_items.def`, `core/src/estimate_items.def`, `core/src/lang.h` (if the owner's macro lives there), `core/src/estimate.c`, `core/src/estimate_check.c`, `core/src/estimate.h` and `core/src/run.c` (S71's name), `core/src/bundle.c`, `scripts/check-lang-items.py`, `scripts/test-check-lang-items.sh`, `scripts/lang-items-allow.txt`, `ci/goals.tsv` (`G-CORE-LANG-ITEMS`'s summary) |
| D7, D10 | `core/src/estimate_stage.c`, `core/src/estimate.h`, `core/src/estimate.c`, `core/src/plan.c`, `core/src/ir_out.c`, `core/src/record_out.c`, `core/src/sema.h` (the IR node's times), `core/src/run.c`, `core/src/plan_out.c`, `core/src/sched.c` (if they read an estimated time), D's `core/src/entry.c` or the file of `ozni_sema_end_entry`, `scripts/check-layers.py`, `scripts/test-check-layers.sh`, `docs/gates.md` (the rule's scope) |
| D11 | `core/src/diag_codes.def`, `core/src/estimate.c`, `core/src/estimate.h`, `core/src/estimate_stage.c`, `core/tests/diag-names.txt`, `phrases/en.ftl`, `phrases/ja.ftl`, `renderers/lib/names.mjs`, `renderers/test/eb-diag-kinds.test.mjs` (new), `scripts/compare-outputs.py`, `scripts/test-compare-outputs.sh`, `scripts/es-oracle.py`, `scripts/test-es-oracle.sh`, `scripts/rules_build.py` (the oracle's least count), `reference/estimates.md`, `reference/diagnostics.md`, `reference/ai-guide.md` (generated), `ci/goals.tsv` (`G-DOCS-EXAMPLES`'s count), `docs/gates.md` (the comparison's `info-only`), `scripts/rules_build.py` and `scripts/test-rules-build.sh` (the variant `empty`'s probe), `tests/golden/bundle/not-judged-bundled`, the examples of `reference/language.md`, `README.md`, `renderers/README.md`, `cli/README.md`, `docs/concept.md` and `site/index.html` that change |
| D5 (S72) | `core/src/estimate.h`, `core/src/estimate.c`, `core/src/estimate_stage.c` (if a model's result copies the sources), `tests/golden/estimates/sources-many` (new) |
| D12, D16 | `estimates/ingredients.ozen`, `estimates/sources.ozen` (if a source is accepted), `spec/sources/search-log.yaml`, `estimates/README.md`, `scripts/es-oracle.py` and `scripts/test-es-oracle.sh` (the data's check, S67), the examples of the documents that change |
| D13, D16 | `scripts/rules_docs.py`, `scripts/test-rules-docs.sh`, `ci/goals.tsv`, `docs/gates.md` |
| D2 | `estimates/package.ozen`, `reference/estimates.md` (each line `estimates version=`), `cli/README.md`; `VERSION`, `stdlib/package.ozen`, `cli/README.md` (`scripts/bump-version.sh`) |

---

## 5. Goals

`START` is the range start of §9 and `P1` the push of the phase gate P1 recorded there. The commands run from the
repository root, by hand, at the tasks and phase gates of §6.

| ID | Command | Passes when |
| --- | --- | --- |
| `G-EB-LINT` | `scripts/goals.sh --lint` | exit 0, no `FAIL` line |
| `G-EB-PUSH` | `scripts/goals.sh --push-local` | `push-local: N goals, N passed, 0 failed, S not run`, and the `not run:` lines are those of §9; it runs plan A's `G-REPO-PUBLIC` and `G-REPO-EST-VERSION` over the push's range in its lint and `G-CORE-SPEED` last (S17, S55, S56; D3) |
| `G-EB-CI` | the fifth block below | `ci: ok`; for a push of `plans/` only (`ci.yml` ignores `plans/**`), the `agents.yml` run of `HEAD` and the `ci.yml` run of the last commit outside `plans/` |
| `G-EB-SAME` | the first block below | one line `compare: N contexts, M runs, 0 differ, K allowed, 0 stale, P% allowed`, with no `removed:` or `stale:` line (S52); `K` is 0 before Phase 2 |
| `G-EB-SAME-P1` | the first block below, from the phase gate P1 on | `compare: N contexts, M runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed` (S9–S15) |
| `G-EB-SURFACE` | the second block below | `surface: 0 0` (S54) |
| `G-EB-BOUNDARY` | the third block below | `boundary: 0 0 0 0 0 0` (S4–S8, S58); from P1-2 on |
| `G-EB-PINS` | the fourth block below | `pins: N lines, 0 unreached, K dead of K` with `N` at least 1 (S16; `K` the lines of `DEAD`, D14) |
| `G-EB-LANG` | the first block below, from the phase gate P2 on | `lang: 0 differ, 1 compare` (S53) |
| `G-EB-SEARCHED` | the fifth block below | `searched: K keys, 0 unsearched` with `K` the number of provisional values of the meats (S45) |
| `G-EB-RELEASE` | the fifth block below | `release: ok` (S57) |
| `G-REPO-PUBLIC` | plan A's standing lint over the range, `OZEN_PUSH_RANGE="$START..HEAD" scripts/goals.sh G-REPO-PUBLIC`, from P0-2 | `goal G-REPO-PUBLIC: pass` (S55; no personal path in a line the range adds) |
| `G-CORE-SPEED` | plan A's standing CI goal, `scripts/goals.sh --local G-CORE-SPEED` at the gates | `goal G-CORE-SPEED: pass` (S17) |

```bash
EB=plans/ozen-estimates-boundary.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$EB")
P1=$(sed -n 's/^- Phase gate P1: .*push `\([0-9a-f]\{8,40\}\)`.*$/\1/p' "$EB")
here=$PWD; w=$(mktemp -d)
scripts/build-plain.sh "$START" "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null
git worktree add --detach "$w/start" "$START" >/dev/null

# G-EB-SAME (S52): the range start's build on its own inputs, HEAD's build on HEAD's inputs; the lines of §9 allowed
sed -n 's/^- Changed output: //p' "$EB" > "$w/changed.txt"
python3 -B scripts/compare-outputs.py --base-inputs "$w/start" --changed "$w/changed.txt" \
  "$w/base/ozen" "$w/new/ozen" tests/golden samples renderers/test/inputs | grep -E '^(removed|stale|compare): '

if [ -n "$P1" ]; then
  scripts/build-plain.sh "$P1" "$w/p1" >/dev/null
  git worktree add --detach "$w/p1in" "$P1" >/dev/null
  # G-EB-SAME-P1 (S15): the range start against the phase gate P1, each on its own inputs, nothing allowed
  (cd "$w/p1in" && python3 -B "$here/scripts/compare-outputs.py" --base-inputs "$w/start" \
    "$w/base/ozen" "$w/p1/ozen" tests/golden samples renderers/test/inputs) | grep -E '^(removed|stale|compare): '
  # G-EB-LANG (S53): on the inputs of P1's push, its build and HEAD's print the same with the estimates off
  (cd "$w/p1in" && python3 -B "$here/scripts/compare-outputs.py" "$w/p1/ozen" "$w/new/ozen" \
    tests/golden samples renderers/test/inputs) > "$w/lang.txt"
  n=$(grep -cE '^differ: .* \| ((check|check\.json|check\.record|debug\.ir|debug\.schedule|build|bundle)\.estimates-off|as-written: .*--estimates off.*)$' "$w/lang.txt")
  echo "lang: $n differ, $(grep -c '^compare: ' "$w/lang.txt") compare"
  git worktree remove --force "$w/p1in"
fi
git worktree remove --force "$w/start"
rm -rf "$w"
```

```bash
# G-EB-SURFACE (S54): the folders the plan does not touch, and core/ outside §4.10's files
EB=plans/ozen-estimates-boundary.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$EB")
a=$(git diff --name-only "$START" HEAD -- cli/src schemas bindings stdlib spec/vocab samples tools renderers \
  ':!stdlib/package.ozen' ':!renderers/lib/names.mjs' ':!renderers/test/eb-diag-kinds.test.mjs' \
  ':!renderers/test/expected' | wc -l)
b=$(git diff --name-only "$START" HEAD -- core ':!core/README.md' ':!core/src/step_record.h' \
  ':!core/src/estimate_req.h' ':!core/src/sema.c' ':!core/src/call.c' ':!core/src/ir_record.c' \
  ':!core/src/state.c' ':!core/src/ledger.c' ':!core/src/sema_int.h' ':!core/src/entry.c' ':!core/src/food.c' \
  ':!core/src/estimate.c' ':!core/src/estimate.h' ':!core/src/estimate_stage.c' ':!core/src/estimate_check.c' \
  ':!core/src/estimate_items.def' ':!core/src/lang_items.def' ':!core/src/lang.h' ':!core/src/bundle.c' \
  ':!core/src/plan.c' ':!core/src/ir_out.c' ':!core/src/record_out.c' ':!core/src/diag_codes.def' \
  ':!core/src/sema.h' ':!core/src/run.c' ':!core/src/plan_out.c' ':!core/src/sched.c' \
  ':!core/tests/diag-names.txt' | wc -l)
echo "surface: $a $b"
```

```bash
# G-EB-BOUNDARY (S4-S8): a, the kinds of request and their maker anywhere in core/src; b, a function that chose a model
# defined in a check file; c, the wait members in struct food; d, a record changed after it is made, in a check
# file; e, estimate_req.h still present or step_record.h not a check file; f, a read of est.on in a check file
# (an assignment from the options is not a read). Run with bash (the lists are split on spaces).
check=$(awk -F'\t' '$2 == "check" && $1 ~ /^core\/src\/.*\.c$/ {print $1}' scripts/layers.txt)
a=$(git grep -nE 'OZNI_EST_(UNTIL|ORDER|FLOW|LIQUID|WRITTEN|WAIT|EVAPORATION)\b|ozni_sema_est_request' -- core/src | wc -l)
b=$(grep -nE '^[A-Za-z_][A-Za-z0-9_ *]*\b(ozni_sema_est_part|est_parts|std_heat|heat_argument|uncovered_lid|ozni_sema_written_time|ozni_sema_evaporation|ozni_sema_wait|queue_flow)\([^;]*$' $check | wc -l)
c=$(sed -n '/^typedef struct food {/,/^} food;/p' core/src/sema_int.h | grep -cE '\b(waiting|waited|wait_request);')
RECORDS=step_records   # the member of the part asks that holds the records (P1-2 sets the name)
d=$(grep -nE "ozni_table_at\([^,]*\b$RECORDS\b" $check | wc -l)
e1=$(test -e core/src/estimate_req.h && echo 1 || echo 0)
e2=$(grep -qP '^core/src/step_record\.h\tcheck$' scripts/layers.txt && echo 0 || echo 1)
e=$((e1 + e2))
f=$(grep -nE 'est\.on\b' $check | grep -vcE 'est\.on = ')
echo "boundary: $a $b $c $d $e $f"
```

```bash
# G-EB-PINS (S16): the lines of the functions that make and read the requests at START, reached by the comparison's
# inputs with a coverage build of START; FUNCS is §3's list under plan D's names (set at P0-1)
EB=plans/ozen-estimates-boundary.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$EB")
FUNCS="ozni_sema_est_request ozni_sema_est_part est_parts ozni_sema_apply_until ozni_sema_written_time ozni_sema_evaporation ozni_sema_wait std_heat uncovered_lid heat_argument uneven_addition apply_until_arg apply_written_times note_unstated liquid_diag queue_flow ozni_sema_estimate_stage place_time estimate_until estimate_order estimate_written estimate_wait estimate_evaporation estimate_liquid ozni_sema_unknown_times"
# PATTERN: the lines of other functions that fill or read a request (ozni_sema_call_action, ozni_sema_rslot_call)
PATTERN='est_requests|note(->|\.)(request|pending)|flow_request|heat_argument|uncovered_lid|ozni_sema_written_time|ozni_sema_evaporation|ozni_sema_wait'
# DEAD: START's lines that no input can reach, each with its reason in D14 (set at P0-1)
export DEAD="ledger.c:400"
w=$(mktemp -d)
# -O0 after build-plain.sh's -O3, so that the counts are per line
printf '#!/bin/sh\nexec gcc --coverage "$@" -O0\n' > "$w/cc"; chmod +x "$w/cc"
CC="$w/cc" scripts/build-plain.sh "$START" "$w/cov" >/dev/null
# HEAD's inputs (START's and the pins P1-1 adds), START's build on both sides: only the runs matter
python3 -B scripts/compare-outputs.py "$w/cov/ozen" "$w/cov/ozen" tests/golden samples renderers/test/inputs >/dev/null
# build-plain.sh compiles with relative paths, so gcov runs where they resolve and writes its files there
(cd "$w/cov/src" && gcov -o ../obj/core core/src/*.c >/dev/null 2>&1)
python3 -B - "$w/cov/src" "$PATTERN" $FUNCS <<'PY'
import glob, os, re, sys
folder, pattern, names = sys.argv[1], re.compile(sys.argv[2]), set(sys.argv[3:])
dead = set(os.environ.get("DEAD", "").split())
GUARD = re.compile(r"==\s*nullptr|!\s*ozni_table_push|\boom\b")
lines = unreached = dead_seen = 0
for path in glob.glob(folder + "/*.c.gcov"):
    inside, guarded = None, 0
    for row in open(path, encoding="utf-8", errors="replace"):
        count, _, rest = row.partition(":")
        _, _, text = rest.partition(":")
        m = re.match(r"^[A-Za-z_][\w \t*]*\b(\w+)\(", text)
        if inside is None and m and m.group(1) in names and not text.rstrip().endswith(";"):
            inside = m.group(1)
        if inside is None and not pattern.search(text):
            continue
        # an allocation's failure: a line inside the block of an if whose condition tests a null result or a push
        if re.match(r"^\s*(if|\} else if)\b", text) and text.rstrip().endswith("{"):
            guarded = 1 if GUARD.search(text) else (guarded + 1 if guarded else 0)
        elif guarded and re.match(r"^\s*\}", text):
            guarded -= 1
        elif count.strip() not in ("-", ""):
            lines += 1
            at = "%s:%s" % (path.rsplit("/", 1)[1][:-5], rest.split(":")[0].strip())
            if count.strip() == "#####" and not guarded and not GUARD.search(text) and at in dead:
                dead_seen += 1
            elif count.strip() == "#####" and not guarded and not GUARD.search(text):
                unreached += 1
                print("unreached: %s %s" % (at, text.strip()))
        if inside and text.startswith("}"):
            inside, guarded = None, 0
print("pins: %d lines, %d unreached, %d dead of %d" % (lines, unreached, dead_seen, len(dead)))
PY
rm -rf "$w"
```

```bash
# G-EB-CI, G-EB-SEARCHED, G-EB-RELEASE
EB=plans/ozen-estimates-boundary.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$EB")
# G-EB-CI: the ci.yml run of the newest pushed commit with HEAD's files outside plans/, and the agents.yml run of HEAD
B=""; for c in $(gh run list --workflow ci.yml --branch main --event push -L 20 --json headSha -q '.[].headSha'); do
  git merge-base --is-ancestor "$c" HEAD 2>/dev/null && git diff --quiet "$c" HEAD -- ':!plans' && { B=$c; break; }; done
scripts/check-ci-green.sh --sha "$B" --ref refs/heads/main --wait 3000 >/dev/null && c1=ok || c1=failed
c2=$(gh run list --workflow agents.yml --commit "$(git rev-parse HEAD)" --json conclusion -q '.[0].conclusion')
[ "$c1" = ok ] && [ "$c2" = success ] && echo "ci: ok" || echo "ci: ci.yml $c1, agents.yml $c2"
# G-EB-SEARCHED (S45): each provisional value of the four meats is covered by a search the range adds
old=$(mktemp)
git show "$START:spec/sources/search-log.yaml" > "$old"
python3 -B - "$old" "$(git show -s --format=%cs "$START")" <<'PY'
import re, sys, yaml
text = open("estimates/ingredients.ozen", encoding="utf-8").read()
keys = []
for name, body in re.findall(r"^extend ingredient (Chicken|Pork|Beef|Buri) \{\n(.*?)^\}", text, re.M | re.S):
    path = []
    for line in body.splitlines():
        if m := re.match(r"^\s*(\w+) \{\s*$", line):
            path.append(m.group(1))
        elif re.match(r"^\s*\}\s*$", line):
            path = path[:-1]
        elif (m := re.match(r"^\s*(\w+):.*@source\(provisional\)", line)):
            keys.append(".".join(["ingredients", name] + path + [m.group(1)]))
old = yaml.safe_load(open(sys.argv[1]))["searches"]
new = [e for e in yaml.safe_load(open("spec/sources/search-log.yaml"))["searches"] if e not in old]
done = {k for e in new if str(e.get("date", "")) >= sys.argv[2] for k in (e.get("covers") or [])}
print("searched: %d keys, %d unsearched" % (len(keys), len([k for k in keys if k not in done])))
PY
rm -f "$old"
# G-EB-RELEASE (S57): the tag is at the commit "Release 0.10.0" or a commit after it (plan B2's form, D2), its
# VERSION is 0.10.0, and the release has assets
r=$(git log --grep '^Release 0.10.0$' -1 --format=%H)
n=$(gh release view v0.10.0 --json assets -q '.assets | length')
u=$(gh run list --workflow release.yml --branch v0.10.0 --json conclusion -q '.[0].conclusion')
[ -n "$r" ] && git merge-base --is-ancestor "$r" 'v0.10.0^{commit}' && [ "$(git show v0.10.0:VERSION)" = 0.10.0 ] &&
  git show v0.10.0:stdlib/package.ozen | grep -q '^ *version: "0.10.0"' && [ "$u" = success ] &&
  [ "${n:-0}" -ge 1 ] && echo "release: ok" || echo "release: tag, version, run or assets wrong"
```

`G-EB-SAME-P1` and `G-EB-LANG` need the line of the phase gate P1 in §9; before it, the block runs `G-EB-SAME` alone.
`G-EB-LANG` reads the seven paths with the estimates off of `docs/gates.md` and each command written in a golden with
`--estimates off`; an input added in Phase 2 that names `EST016` (`--allow heatingNotJudged`) is refused by P1's
build (`NAM017`), so both builds run on P1's inputs only, and Phase 2's goldens hold their own runs with the
estimates off. `G-EB-PINS` runs both sides of the comparison with one coverage build only to execute every run; its
`compare:` line is not read. `G-EB-BOUNDARY`'s `b` reads a definition: a line that starts at the first column and does not end the statement (a
call is indented; at writing and at the range start it finds the nine definitions of §3 and no call).

### 5.1 Standing goals this plan adds or changes

| Goal | Gate | What it checks after this plan |
| --- | --- | --- |
| `G-STD-HAZARD-HEATING` (new) | `lint` | S49–S51: each `Hazard` ingredient of the std has heating data |
| `G-CORE-LANG-ITEMS` | `lint` | S18–S20: the rule `analysis only`, the owners of `estimate_items.def` |
| `G-CORE-LAYERS` | `lint` | S8, S21–S23: `step_record.h` a check file; the rule `write` over the analysis and the schedule |
| `G-EST-ORACLE` | `checks` | S39, S47: the cases of `EST016` and of the meats' `EST013`; its least count raised |
| `G-CORE-GOLDEN` | `linux` | S9–S14, S24–S35, S42–S44, S48: the pins and the goldens of §5.2 and the changed outputs of §9 |
| `G-API-ESTIMATES-LAYER`, `G-API-EMIT-SAME` | `checks` | S31: `EST016` only with the estimates on, the same whatever `--emit` asks |
| `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, `G-CORE-TABLES` | `lint` | S38: `EST016` appended, its tables in step |
| `G-STD-PHRASES`, `G-REND-TESTS` | `checks` | S38: the phrase of `EST016`; `eb-diag-kinds.test.mjs` |
| `G-DOCS-ESTIMATES`, `G-DOCS-EXAMPLES`, `G-DOCS-REFERENCE` | `lint`, `checks` | S38, S40: the row and the example of `EST016` |
| `G-STD-SOURCES`, `G-STD-PROVENANCE`, `G-STD-CHECK` | `checks` | S45, S46: the meats' sources and searches |
| `G-SAMPLE-CHECK` | `checks` | S68: the samples' expectations (`include`, `exclude`, the counts) hold |
| `G-CORE-OOM` | `oom-1`, `oom-2` | S17: the records' allocations failed in turn |
| `G-DOCS-SITE` | its gate | S70: the site's example in order |
| `G-REPO-SELFTESTS`, `G-REPO-SELFTEST-COVERAGE` | `checks`, `lint` | the cases of `test-check-lang-items.sh`, `test-check-layers.sh`, `test-compare-outputs.sh`, `test-es-oracle.sh`, `test-rules-docs.sh` (§5.2) |
| `G-REPO-RED-FIRST`, `G-REPO-SEPARATION`, `G-REPO-EXCEPTIONS` | `checks`, `lint` | the goldens and cases red at their parent; the green ones (the pins) in `scripts/red-first-exceptions.txt` |
| `G-CORE-SPEED`, `G-REPO-PUBLIC`, `G-REPO-EST-VERSION`, `G-REPO-LINT-BUDGET` | plan A's gates | S17, S51, S55, S56 |
| `G-REPO-RELEASE-PUBLISHED` | `publish` | S57: the release `v0.10.0` |

R8.4.3's row "U4: the std's `Hazard` ingredients × the estimates' `extend ingredient`, lint" is `G-STD-HAZARD-HEATING`.
The goals `G-EB-*` leave with this file (D15): `G-EB-SAME`, `G-EB-SAME-P1`, `G-EB-LANG` and `G-EB-PINS` compare
fixed commits of this range; `G-EB-BOUNDARY`'s five counts are held after the plan by `G-CORE-LAYERS` (the rule
`write`, the check layer of `step_record.h`, and its rule of includes: a check file includes no header of the
analysis, so the analysis' models and items cannot come back into the check without a finding);
`G-EB-SEARCHED` by `G-STD-SOURCES`; `G-EB-RELEASE` by `G-REPO-RELEASE-PUBLISHED`.

A failing test is not weakened; its cause is found, and a disagreement with §4 is fixed in §4 with its reason.

### 5.2 Self-tests and goldens

The cases are written first, at the parent of the change they pin, and fail there (`G-REPO-RED-FIRST`); a golden
green when added is a commit of its own (D1). Each golden's expected values are written by hand from §4 and the
package's text, not copied from the build that passes.

| Test | What it decides | Task |
| --- | --- | --- |
| green pins `tests/golden/estimates/pin-*` (one per line `G-EB-PINS` finds unreached at the range start that an input can reach; at least the chains of S13: a wait broken by a step that does not wait, a wait of unknown time, a chain through `make`); `G-EB-PINS` | S13, S16 | P1-1 |
| `G-EB-SAME-P1`, `G-EB-BOUNDARY`, `G-CORE-GOLDEN`, `G-EST-ORACLE`, `G-API-ESTIMATES-LAYER` unchanged | S1–S15 | P1-2 |
| `scripts/test-check-lang-items.sh` `analysis-only-item`, `shared-item-ok`, green `estimates-owner-undeclared` and `shared-item-owner-ok`; `G-CORE-LANG-ITEMS` with `, 0 analysis only` | S18–S20, S60 | P1-3 |
| `scripts/test-check-layers.sh` `write-analysis`, `write-schedule`, `write-analysis-own-ok`; `G-CORE-LAYERS`; `G-EB-SAME-P1` | S21–S23 | P1-4 |
| red goldens `estimates/not-judged` (S24: `Tofu` and `Dashi` simmered `5 min`; S25: two `Dashi` leaves; S26: an onion with data beside a tofu; S28: a project's action whose time is a default; S29: a leaf already `done`), `estimates/not-judged-project-action` (S30), `estimates/not-judged-levels` (S32: `@allow`, and runs with `--allow heatingNotJudged`, `--deny heatingNotJudged`, `--deny EST`), `estimates/not-judged-record` (S34, `--record`), `estimates/not-judged-menu` (S35), `estimates/not-judged-json` (S36, `--format json`), `packages/not-judged-dependency` (S33); green goldens `estimates/not-judged-until` (S27), `estimates/not-judged-off` (S31, `--estimates off`); `scripts/test-compare-outputs.sh` `info-only-estimates-line`, `info-only-estimates-line-changed`, `info-only-estimates-line-other-layer` (S37); `renderers/test/eb-diag-kinds.test.mjs` (S38); `scripts/es-oracle.py`'s cases of `EST016` and `scripts/test-es-oracle.sh` `not-judged-broken` (a want of the wrong type fails) (S39); `G-API-ESTIMATES-LAYER` with the variant `empty`'s probe and its case of `scripts/test-rules-build.sh` (S31); `G-DOCS-EXAMPLES` at one more example of `reference/estimates.md` (S40); red goldens `estimates/not-judged-stage` (S61), `estimates/not-judged-timed-until` (S62), `estimates/not-judged-extended` (S65: a project's section, and a dependency's in a package golden); green goldens `estimates/not-judged-bad-time` (S63), `estimates/not-judged-separates` (S64); red `bundle/not-judged-bundled` (S66); `G-DOCS-EXAMPLES` (every row), `G-DOCS-SITE`, `G-DOCS-REFERENCE` with the documents' changed examples (S70) | S24–S40, S61–S66, S70 | P2-1 |
| red goldens `estimates/meat-short` (S42: the recipes of N8-7 with `Chicken`, `Pork`, `Beef`, `Buri`), `estimates/meat-bounds` (S43: each meat and action at its lower end and a second below), `estimates/meat-until` (S44), `estimates/meat-parts` (S48: `Pork<loin>`, `Komagire`, `Karubi`); the expected outputs of the contexts that change (§4.9); `G-STD-SOURCES`, `G-STD-PROVENANCE`, `G-STD-CHECK`, `G-EB-SEARCHED` (S45, S46); `G-EST-ORACLE` (S47) and its check of the data with `scripts/test-es-oracle.sh` `meat-par-above-done` (S67); `G-SAMPLE-CHECK` and `git diff --exit-code START -- samples` (S68) | S41–S48, S67, S68 | P2-2 |
| `git grep -n ozni_estimate_check_sizes -- core` empty; `G-EB-SAME` | S71 | P1-3 |
| red golden `estimates/sources-many` (`check` and `check --format json`); `G-CORE-BOUNDS`; `G-CORE-OOM` | S72 | P2-4 |
| `scripts/test-rules-docs.sh` `hazard-no-data`, `hazard-through-trait`, `hazard-empty-heating`, `hazard-data-ok`, `empty-input`, `hazard-dirt-ok`, `hazard-alias-ok`; `G-STD-HAZARD-HEATING`; `G-REPO-LINT-BUDGET` | S49–S51, S69 | P2-3 |
| `G-EB-SAME`, `G-EB-SURFACE`, `G-REPO-PUBLIC` at each gate; `G-EB-LANG` from the phase gate P2 | S52–S55 | every gate |
| `G-EB-BOUNDARY` `f`; `G-EB-SAME-P1` (the goldens of `--estimates off` and of `joins`); `G-CORE-OOM` | S3, S17, S58, S59 | P1-2 |
| `G-REPO-EST-VERSION`; `G-EB-RELEASE`; `G-REPO-RELEASE-PUBLISHED` | S56, S57 | P3-3, P3-4 |

The machine checks cover the boundary (by the outputs' equality, the coverage of the pins and the layers' rules),
the info, the data, the lint and the release; §8 holds what a person reads: the words of `EST016`, whether the
meats' values are plausible and whether a page is a guide.

### 5.3 Coverage

| S | Aspect | Test or goal | Break it by | Task |
| --- | --- | --- | --- | --- |
| S1 | normal | `G-EB-SAME-P1` (every model reads the records) | leave out the written time of the record | P1-2 |
| S1 | path | `G-EB-SAME-P1` over every path the comparison runs, the bindings' outputs in CI (`G-PLAT-*`) | make the record only for `check` | P1-2 |
| S2 | normal | `G-EB-SAME-P1` (`EST002`'s goldens) | make no plate record | P1-2 |
| S3 | does not apply | `G-EB-SAME-P1` (`estimates/rise`'s four `SCH012` with `--estimates off`, every run with the estimates off) | skip the records with the estimates off (`rise`'s `SCH012` disappear) | P1-2 |
| S3 | cost | `G-CORE-SPEED`; `G-CORE-OOM` | no break short of S17's fails the bound: P1-2's "copy every leaf twice" cost 1.01 times and passes `G-CORE-SPEED`'s 1.5 times `v0.9.0`'s time, which R2 allows (§5.3's end) | P1-2, P3-1 |
| S4 | structure | `G-EB-BOUNDARY` `a` | keep `OZNI_EST_WAIT` in `state.c` | P1-2 |
| S5 | structure | `G-EB-BOUNDARY` `d` | write a record's `irn` after it is made in `call.c` | P1-2 |
| S5 | structure, after the plan | `G-CORE-LAYERS` rule `record`; `test-check-layers.sh` `record-changed-in-check`, `record-pushed-ok`, `record-name-missing` | take a record with `ozni_table_at` in `ozni_sema_push_record` (1 finding) | P3-1 |
| S6 | structure | `G-EB-BOUNDARY` `b` | leave `uncovered_lid` in `call.c` | P1-2 |
| S7 | structure | `G-EB-BOUNDARY` `c` | keep `waited` in `food` | P1-2 |
| S8 | structure | `G-EB-BOUNDARY` `e`; `G-CORE-LAYERS` | give `step_record.h` the layer `analysis` | P1-2 |
| S9 | normal, boundary | `G-EB-SAME-P1` (`ASM010` 75 goldens, `SCH012` 87) | drop the rise from the until model | P1-2 |
| S9 | time and order | `G-EB-SAME-P1` (the schedules' times) | place the estimated time on the next node | P1-4 |
| S10 | normal | `G-EB-SAME-P1` (`EST001` 21 goldens) | compare the heated leaf's lower end | P1-2 |
| S11 | normal | `G-EB-SAME-P1` (`EST002` 17 goldens) | take `MAY` for `SURE` | P1-2 |
| S12 | normal | `G-EB-SAME-P1` (`EST013` 74 goldens) | compare without rounding | P1-2 |
| S13 | time and order | pins of the chains; `G-EB-SAME-P1` | reset the sum at every step | P1-1, P1-2 |
| S14 | normal | `G-EB-SAME-P1` (`EST015` 26 goldens) | judge a lid not written as uncovered | P1-2 |
| S15 | boundary | `G-EB-SAME-P1` | any of the breaks of S9–S14 | P1-2, P1-3, P1-4 |
| S16 | data completeness | `G-EB-PINS` | remove a pin golden | P1-1 |
| S17 | cost | `G-CORE-SPEED` | make a record for every expression | P1-2 |
| S18 | data completeness | `G-CORE-LANG-ITEMS` (rule `analysis only`) | leave `uncovered` in `lang_items.def`, read with `LANG_OF` (the six rows left: `6 analysis only`) | P1-3 |
| S18 | does not apply | `test-check-lang-items.sh` `analysis-only-definition-ok`; green golden `names/oil-reserved` (a project's `ingredient Oil` is `NAM024` alone) | move `Oil` to `estimate_items.def`, read with `ITEM(Oil)` (the golden gains `SAF008`) | P1-3, P3-1 |
| S19 | normal | `test-check-lang-items.sh` `analysis-only-item`, `shared-item-ok` | read the layers' file as empty | P1-3 |
| S20 | does not apply | green `test-check-lang-items.sh` `estimates-owner-undeclared` (its own commit; no line of `scripts/red-first-exceptions.txt`, which reads no self-test, §3) | read the owner of the second table's rows as `_` | P1-3 |
| S21 | structure | `G-CORE-LAYERS` (rule `write`) | keep `place_time`'s write of `time_lo` | P1-4 |
| S21 | path | `G-EB-SAME-P1` (the IR, the steps' JSON, the record's origin, the schedule) | let `record_out.c` read the slot's own origin only | P1-4 |
| S22 | structure | `G-CORE-LAYERS` | keep the truncation in `plan.c` | P1-4 |
| S23 | normal, does not apply | `test-check-layers.sh` `write-analysis`, `write-schedule`, `write-analysis-own-ok` | leave the analysis out of the rule's scope | P1-4 |
| S24 | normal | golden `estimates/not-judged` | report nothing for a leaf without data | P2-1 |
| S25 | boundary | golden `estimates/not-judged` (two `Dashi`), held by `ozni_sema_report_once` | keep a second equal `EST016` in `ozni_sema_report_once` ("report per leaf" cannot fail: the analysis keeps no list, §3) | P2-1, P3-1 |
| S26 | does not apply | golden `estimates/not-judged` (onion beside tofu) | report every raised leaf | P2-1 |
| S27 | does not apply | green golden `estimates/not-judged-until` | report for `until:` steps | P2-1 |
| S28 | does not apply | golden `estimates/not-judged` (a default time) | treat a default time as written | P2-1 |
| S29 | does not apply | golden `estimates/not-judged` (a leaf already `done`) | report a leaf whose stage is unset | P2-1 |
| S30 | path | golden `estimates/not-judged-project-action` | report only for the std's actions ("look the data up by the std's action of the same name" has no form: the std has no `sear`) | P2-1 |
| S30 | path | green golden `estimates/not-judged-local-action` (a project's `fry` is judged by the package's `fry` sections, by its name, §3) | judge a project's action by no data (the onion `EST016` in place of `EST013`) | P3-1 |
| S31 | does not apply | green golden `estimates/not-judged-off`; `G-API-ESTIMATES-LAYER` (variant `empty`) | report it with the estimates off | P2-1 |
| S32 | levels | golden `estimates/not-judged-levels`; the goldens with `--deny EST` (§4.9) | make it a warning ("a code of no category" does not build: `OZNI_D_EST_heatingNotJudged` carries the category) | P2-1, P3-1 |
| S33 | path | golden `packages/not-judged-dependency` | show a dependency's infos | P2-1 |
| S34 | path | golden `estimates/not-judged-record` | skip it with the record checks on | P2-1 |
| S35 | path | golden `estimates/not-judged-menu` (the menu's own step); green golden `estimates/not-judged-made` (a recipe the menu makes, `--entry dinner`) | none fails them: the analysis has no flag of a menu, and a step reached through a trail, a step outside the entry's node and a made recipe's records made quiet leave both passing (§5.3's end) | P2-1, P3-1 |
| S36 | output format | golden `estimates/not-judged-json` | leave `EST016` out of `reported` | P2-1 |
| S37 | normal, does not apply | `test-compare-outputs.sh` `info-only-estimates-line`, `-changed`, `-other-layer` | accept any added line beside an info | P2-1 |
| S38 | data completeness | `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, `G-STD-PHRASES`, `eb-diag-kinds.test.mjs`, `G-DOCS-ESTIMATES`, `G-DOCS-REFERENCE` | drop the phrase in Japanese | P2-1 |
| S39 | oracle | `G-EST-ORACLE`; `test-es-oracle.sh` `not-judged-broken` | name the leaf's stage in place of its type | P2-1 |
| S40 | documents | `G-DOCS-EXAMPLES` (the count raised in `ci/goals.tsv`) | change the example's expected line | P2-1 |
| S41 | data completeness | `G-STD-HAZARD-HEATING`; golden `estimates/meat-short` | leave `Buri` without data | P2-2 |
| S42 | normal | golden `estimates/meat-short` | drop the chicken's `simmer` section | P2-2 |
| S43 | boundary | golden `estimates/meat-bounds` | round the written time's upper end up and add one second | P2-2 |
| S44 | path | golden `estimates/meat-until` | let the `until:` model read no stage field | P2-2 |
| S45 | data completeness | `G-STD-SOURCES`; `G-EB-SEARCHED` | a provisional value with no search | P2-2 |
| S46 | data completeness | `G-STD-PROVENANCE`; `G-STD-CHECK` | a value with neither source nor `provisional` | P2-2 |
| S47 | oracle | `G-EST-ORACLE` | a build with the chicken's `fry` at `4..5 min`, the text left at `3..5 min` | P2-2 |
| S48 | path | golden `estimates/meat-parts` | look the data up by the alias's own declaration (`part_of` taking `ozni_sema_find` of the leaf's type; `meat-short` still passes) | P3-1 |
| S49 | normal | `G-STD-HAZARD-HEATING` | remove the chicken's section | P2-3 |
| S50 | does not apply, boundary | `test-rules-docs.sh` `hazard-no-data`, `hazard-through-trait`, `hazard-empty-heating`, `hazard-empty-action`, `hazard-no-heating`, `hazard-data-ok`, `hazard-heating-empty-input` | read only the traits written on the ingredient | P2-3 |
| S51 | cost | `G-REPO-LINT-BUDGET`; `grep -cP '^G-STD-HAZARD-HEATING\tlint\t' ci/goals.tsv` is 1 | give the row the gate `checks` | P2-3 |
| S52 | boundary | `G-EB-SAME` | an output changed with no line | every gate |
| S53 | does not apply | `G-EB-LANG` | print `EST016` with the estimates off | P2-5, P3-2 |
| S54 | structure | `G-EB-SURFACE` | change a file of `stdlib/` | every gate |
| S55 | publishing | `G-REPO-PUBLIC` | a home path in a commit message | every gate |
| S56 | versions | `G-REPO-EST-VERSION`; `estimates/package.ozen`'s `version: "0.6.0"` | leave the estimates at `v0.9.0`'s `0.5.0` | P3-3 |
| S57 | release | `G-EB-RELEASE`; `G-REPO-RELEASE-PUBLISHED` | tag the commit before `Release 0.10.0` | P3-4 |
| S58 | structure | `G-EB-BOUNDARY` `f` | keep `uneven_addition`'s read of `est.on` | P1-2 |
| S58 | structure, after the plan | `G-CORE-LAYERS` rule `setting`; `test-check-layers.sh` `setting-read-in-check`, `setting-compared-in-check`, `setting-set-in-check-ok`, `setting-name-missing` | read `s->c->est.on` in `ozni_sema_call_action` (1 finding) | P3-1 |
| S59 | time and order | `G-EB-SAME-P1` (the goldens of a `joins` action with `until:`, `EST013` and `EST015`) | take the leaves after `join_inputs` | P1-2 |
| S60 | normal, path | `test-check-lang-items.sh` `shared-item-owner-ok`; `G-CORE-LANG-ITEMS`'s summary | count only `LANG(` and `LANG_OF(` as a read | P1-3 |
| S61 | boundary | golden `estimates/not-judged-stage` | look the data up for `done` whatever the value | P2-1 |
| S62 | path | golden `estimates/not-judged-timed-until` | skip a step with `until:` | P2-1 |
| S63 | does not apply | green golden `estimates/not-judged-bad-time` | judge a time that failed its check | P2-1 |
| S64 | does not apply | none reaches it: an action with `separates:` keeps the leaves of `x`, and its steps are judged (`G-EST-ORACLE`'s `EST013` and `EST016` cases of `boil`, `deepFry` and `parboil`); `estimates/not-judged-separates` is not written (§3) | skip the steps of an action with `separates:` (`oracle: 1349 cases, 75 differ`) | P2-1, P3-1 |
| S65 | path | golden `estimates/not-judged-extended` (a project's section); `packages/not-judged-extended-dependency` (a dependency's) | let `ozni_project_estimates` take only the packaged sections | P2-1 |
| S66 | persistence | golden `bundle/not-judged-bundled`; `bundle/not-judged-bundled-check` | drop the extensions from a bundle (`take_global` keeping only rules and checks) | P3-1 |
| S67 | data completeness | `G-EST-ORACLE`'s check of the data; `test-es-oracle.sh` `meat-par-above-done` | a `par` range above `done` | P2-2 |
| S68 | does not apply | `G-SAMPLE-CHECK`; `git diff --exit-code START -- samples` | a provisional value that warns `T2`'s chicken | P2-2 |
| S69 | does not apply | `test-rules-docs.sh` `hazard-dirt-ok`, `hazard-alias-ok` | read `dirt` and `alias` lines of either case as ingredients (`hazard-dirt-ok` fails; `hazard-alias-ok` passes under it, since an alias names an ingredient) | P2-3 |
| S70 | documents | `G-DOCS-EXAMPLES` (every row), `G-DOCS-SITE`, `G-DOCS-REFERENCE` | leave `docs/concept.md`'s examples as at the range start (`readme: 6 examples, 2 mismatches`; `README.md`'s soup does not change, §3) | P2-1, P2-2, P3-1 |
| S71 | structure | `git grep -n ozni_estimate_check_sizes -- core` gives nothing; `G-EB-SAME` | keep the old name in `run.c` | P1-3 |
| S72 | data completeness | red golden `estimates/sources-many` (text and JSON) | keep a fixed array of eight names | P2-4 |
| S72 | boundary | `G-CORE-GOLDEN` (a source that several leaves of a step cite is named once) | add a name without looking for it in the list (`golden: 1735 passed, 135 failed`) | P3-1 |
| S72 | cost | `G-CORE-OOM` (passed at P2-4: a failed push of the list sets `oom`) | not run by P3-1: a failed push that leaves `oom` unset | P2-4, P3-1 |

The independent audit of the draft (27 findings, 2026-12-17) was taken in: the records are made with the estimates
off too, since `until:` steps report `SCH012` from their request at the range start (S3, S58, D6); `G-EB-PINS` runs
`HEAD`'s inputs, builds with `-O0`, reads the guards of allocations and the lines of `call_action` that fill a request;
`G-EB-BOUNDARY`'s `b` reads definitions with `*` and digits and no call (nine found at writing); the samples'
expectations are kept and a sourced value that warns one goes to §8 (D12, S68); the documents' examples (S70); the
record's time after the record slots and its leaves before the join (S59); the flow and placement records (S2);
`plan.c` in P1-2; S20 green and the summary of `G-CORE-LANG-ITEMS` (S60); the readings of an item (S60); the variant
`empty`'s probe (S31); `--deny EST` (S32, §4.9); `G-CS-ORDER` leaves with plan D (§3.1); the value in `EST016`'s
arguments, a time with `until:`, a failed time, a step that separates, a project's data (S61–S65); a bundle (S66);
`Buri` as a decision (D16); the files of `G-EB-SURFACE` (`sema.h`, `run.c`, `plan_out.c`, `sched.c`, one renderer
test); `G-CORE-OOM` (S17); `est.on` in the check (S58); the lint's time claim dropped (S51); the comparison's source of
the layers (D11); S53's paths; the counts of §8 made a task's commands (P2-1, P2-2) and the data's order (S67); R6's
version in §3, not §9; P1-5's order; `step_records`; and the facts of §3 (377 files, the estimates' line, the function
lists, the read functions, the dirts and aliases of the lint). None was left unanswered. §6's P3-1 adds the audit of
the implementation.

P3-1's audit of the implementation (2026-12-20, a subagent at `ec02f2f5`, reading §1, §3, §4, §8, §2's re-decisions,
the pins, the goldens and cases the range wrote and `core/src/step_record.h`) found these, each answered by a row
above or here:

- **§5.1's claim that `G-CORE-LAYERS` holds `G-EB-BOUNDARY`'s counts after the plan did not hold.** A check file that
  reads `s->c->est.on` (S58) or takes a record with `ozni_table_at` (S5) gave `0 findings`. The cases of
  `34549b04` and the rules `setting` and `record` of `32f655cf` (`scripts/check-layers.py`, described in
  `docs/gates.md`) hold both now: rows S5 and S58 "after the plan". The other counts are not held after the plan:
  the kinds of request (`a`), the nine functions (`b`) and the three wait members (`c`) are names that left, and
  each would come back as new code; the rule of includes keeps the analysis' headers out of the check, so a model
  cannot be called from it. §5.1's sentence could read "`G-EB-BOUNDARY`'s counts `d` and `f` are held after the
  plan by `G-CORE-LAYERS`'s rules `record` and `setting`, and `e` by its layer of `step_record.h`".
- **S3's cost is a bound, not a pin.** P1-2's break (every leaf copied twice) cost 1.01 times and passed
  `G-CORE-SPEED`, whose bound is 1.5 times `v0.9.0`'s time (R2); a break within the bound is no fault by the plan's
  own measure, so the row's break is one past it.
- **S64's premise did not hold** (P2-1): its row now says that an action with `separates:` is judged, with a break
  run.
- **S25, S32, S48 and S66 had breaks that could not be run in their tasks' files**; P3-1 ran one for each (the rows
  name them): a second equal `EST016` kept in `ozni_sema_report_once` (`entry.c`) fails `estimates/not-judged`; the
  code made a warning fails `not-judged-levels`; `part_of` looking the data up by the alias's own declaration fails
  `meat-parts`; `take_global` (`bundle.c`) dropping the extensions fails `bundle/not-judged-bundled`.
- **S35 had no golden of a dish of a menu**: `not-judged-menu` heats in the menu's own body. The green golden
  `estimates/not-judged-made` (`c8c4cff9`) runs a menu with `--entry dinner` that makes a recipe of S24's step. No
  break of the analysis fails it (three were tried, the row names them): the analysis judges a made recipe's
  records as any other, with no flag of a menu to skip by, so the claim holds as the absence of such a filter.
- **Two facts found by the tasks had no golden**: a project's action named like a std action is judged by the
  package's data of that name (P2-1, §3), pinned by `estimates/not-judged-local-action`; `Oil` stays reserved by the
  base table (P1-3, D9), pinned by `names/oil-reserved`. Both are green goldens of `c8c4cff9`, with S30's and S18's
  rows.
- **S70's break changed nothing**: `README.md`'s soup example is the range start's (§3), so the row's break is
  `docs/concept.md`'s examples as at the range start.
- **S72 had no row of its other aspects**: a source that several leaves cite is named once (the list still looks
  before it adds), and an allocation of the list failed in turn reports `oom` (rows S72 "boundary" and "cost").
- **D6's `until:` target is the value alone**: D6 names "the axis and the value", and `ozni_step_record` keeps
  `until` (the value); the until model reads only the value, as the range start's request did (its `stage`), so no
  output depends on the axis and no row is added.
- **The rows' breaks as the tasks ran them** (§3's "For §5.3"): S18 (`uncovered` left in the base table), S20 (no
  line of `scripts/red-first-exceptions.txt`), S30, S43, S44, S47, S50's names, S65 and S69 are written as run.
- **The corrections of §4 and §5.2 that §3 records** ("could read", P1-3 to P2-3: S18, S19, S21, S25, S30, S38, S41,
  S42, S50, S60, S64, S65, S67, S68, S69, the rows of §5.2) are left in §3; §4 and §5.2 are the plan as written.
- **Answered and left, outside the plan's range**:
  a recipe with a food parameter checked as an entry has an IR step with no input (`G-API-IR-INVARIANT`, P1-1); a
  variant's `takes time / 2` gets the whole estimate (P1-1, `pin-variant-until`); `cli/src/main.c`'s `build_one`
  truncates in silence (S54); a cycle of `vesselOrder` properties is `MAC005 internalLimit ["typeDepth", "32"]` at
  the file's first column (`vessels/order-cycle`), not a cycle at the property.
- **Answered and left, in the plan's range**: `until/no-data` and the `record/` goldens of an unknown time use pork,
  which has data since P2-2 (`ASM010 600..900 s`); renaming one is a removed context for `G-EB-SAME` and changing its
  food a changed input green at its parent, so they stay until the comparison has left with the plan.
- **§8, what a command decides**: the first item's count of each sample's `EST016` (P2-1 wrote it in §3, before the
  meats' data) is retaken at P3-1 and written in §8; the second item takes P2-2's sources (§3's draft); the third
  item's count is P2-2's (§3).

---

## 6. Phases and tasks

Each phase gate runs `G-EB-PUSH`, `G-EB-SAME`, `G-EB-SURFACE`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads
`G-EB-CI` before the next phase; the gate P1 also runs `G-EB-SAME-P1` and `G-EB-BOUNDARY`, and from the gate P2 on,
`G-EB-LANG`. Reports name each platform: "Linux: goals pass. macOS, iOS, Android, WebAssembly: in CI". A test's
mutation check (§5.3, "Break it by") is part of each task's done condition: the break makes the test fail and the
undo makes it pass, recorded as a self-test case or one line of the commit message. A task that changes outputs
writes their `- Changed output:` lines in §9 before its phase gate; its red expected outputs, its green goldens and
its code are separate commits, in that order, and the green commit's SHA is a line of
`scripts/red-first-exceptions.txt` in plan A's form (D1). A task that adds a code appends it to
`core/src/diag_codes.def`, adds its name to `core/tests/diag-names.txt`, its phrases, its argument kinds in
`renderers/lib/names.mjs` with a case of `renderers/test/eb-diag-kinds.test.mjs`, and regenerates
`reference/diagnostics.md` and `reference/ai-guide.md`.

### Phase 0 — start

| ID | Task | Done when |
| --- | --- | --- |
| P0-1 | The decisions of §2 were decided on 2026-12-17 (§0); check them again against the facts at the range start (§3.1), correcting a decision a fact contradicts with its reason; commit this file and the overview item (``- `plans/ozen-estimates-boundary.md`: the check records and the estimates choose, an info for a heating step not judged, the meats' heating data, and the release 0.10.0 (plan F); goals `G-EB-*`. In progress.``, generated files by `scripts/rulesync.sh generate`); record the range start and the not-run goals in §9; the confirmations of §3.1 for P0-1 (D3's blocks added if plan A made no standing goals of the time, the personal paths or the estimates' version; `G-EB-PINS`'s `FUNCS` and `G-EB-SURFACE`'s files set to plan D's names) | `grep -c '^### D[0-9]*\. .*\[decided\]' plans/ozen-estimates-boundary.md` is 16, `grep -c '^### D[0-9]*\. .*\[open\]' plans/ozen-estimates-boundary.md` is 0, `grep -c '^- \*\*Decision:\*\*' plans/ozen-estimates-boundary.md` is 16; the range start equals `git rev-parse HEAD~1` at that commit; the two commands of the end of §6 give nothing and 0; `G-EB-LINT` |
| P0-2 | Phase gate (push of the start) | `G-EB-CI` |

### Phase 1 — the boundary (no output changes)

| ID | Task | Done when |
| --- | --- | --- |
| P1-1 | D14: `G-EB-PINS` at the range start; a green pin golden for each line it names that an input can reach (in its own commit), the commit's line of `scripts/red-first-exceptions.txt`; the confirmation of §3.1 (S13, S16) | `G-EB-PINS` `0 unreached`; `G-CORE-GOLDEN`; `G-REPO-RED-FIRST` |
| P1-2 | D6, D8: `core/src/step_record.h` and its line of `scripts/layers.txt`; the check makes step and plate records (S1–S3) in place of the seven requests; the analysis computes the parts, the heat, the lid, the hazardous leaf, the stage and the chain from the records (`made_by`) and keeps the models' code it has; the functions of S6 leave the check's files, and `scripts/state-functions.txt` and `scripts/ledger-functions.txt` lose them; `liquid_diag` loses its dead parameter `lower` (D14); `core/README.md`'s table of layers; the confirmation of §3.1 (S1–S14) | `G-EB-BOUNDARY` `0 0 0 0 0 0`; `G-CORE-GOLDEN`; `G-CORE-OOM`; `G-EST-ORACLE`; `G-API-ESTIMATES-LAYER`; `G-CORE-LAYERS`; `G-CORE-STATE`; `G-CORE-LEDGER`; `G-EB-SAME` (§9 has no changed output yet) gives `0 differ, 0 allowed` |
| P1-3 | D9: the cases of `scripts/test-check-lang-items.sh` first (`estimates-owner-undeclared` and `shared-item-owner-ok` green, in their own commit with its line of `scripts/red-first-exceptions.txt`); then the rows only the analysis reads move to `core/src/estimate_items.def` with their owners, the analysis reads them by `ITEM_OF`, `scripts/check-lang-items.py` gains the rule and its count, and `ci/goals.tsv:126` its summary (S18–S20, S60); `ozni_estimate_check_sizes` renamed `ozni_estimate_check_values` (D5, S71) | the cases fail at the parent and pass; `G-CORE-LANG-ITEMS`; `G-REPO-SELFTESTS`; `git grep -n ozni_estimate_check_sizes -- core` gives nothing; `G-EB-SAME` gives `0 differ, 0 allowed` |
| P1-4 | D7, D10: the cases of `scripts/test-check-layers.sh` first; then the results in the part `settled`, `ozni_estimate_step_time`, the readers in `plan.c`, `ir_out.c` and `record_out.c`, the list of unstated times emptied by the check; the rule `write`'s scope and `docs/gates.md` (S21–S23) | the cases fail at the parent and pass; `G-CORE-LAYERS`; the standing goal of `run.c`'s order plan D left, if any (§3.1); `G-EB-SAME` gives `0 differ, 0 allowed` |
| P1-5 | Phase gate: `G-EB-PUSH`, `G-EB-BOUNDARY`, `G-EB-SAME`, `G-EB-SURFACE`; push; then the line of §9 that names the push is committed, and `G-EB-SAME-P1` and `G-EB-LANG` (which read it) are run | before the line: `G-EB-PUSH`, `G-EB-BOUNDARY`, `G-EB-SAME`, `G-EB-SURFACE`, `G-EB-CI`; after it: `G-EB-SAME-P1` |

### Phase 2 — the info, the data and the lint

| ID | Task | Done when |
| --- | --- | --- |
| P2-1 | D11: the cases of `scripts/test-compare-outputs.sh` and the comparison's `info-only` change in their own commits first; the red goldens, the case of `scripts/test-es-oracle.sh` and the oracle's cases next, the green goldens in their own commit; then `EST016` (code, phrases, kinds, references), its report in the analysis' written-time model, `reference/estimates.md` ("Written times", the table, an example) and the count of its examples in `ci/goals.tsv`, the variant `empty`'s probe in `scripts/rules_build.py`, and the documents' examples that change; the oracle's least count; §8's first item filled with the count of §3.1; the lines of §9; the confirmation of §3.1 (S24–S40, S61–S66, S70) | its goldens and cases fail at the parent and pass (but the green ones); `G-CORE-GOLDEN`; `G-EST-ORACLE`; `G-API-ESTIMATES-LAYER`; `G-API-EMIT-SAME`; `G-CORE-DIAG-APPEND`; `G-CORE-DIAG-REGISTRY`; `G-STD-PHRASES`; `G-REND-TESTS`; `G-DOCS-ESTIMATES`; `G-DOCS-EXAMPLES` (every row); `G-DOCS-SITE`; `G-DOCS-REFERENCE`; `G-EB-SAME` with the lines of §9 |
| P2-2 | D12: the count of D12 from the probe's command; the search for each meat's values by plan 7's D12 and D14, each an entry of `spec/sources/search-log.yaml` with an English `reason` (and a `source` of `estimates/sources.ozen` if one is accepted); the red goldens and the changed expected outputs first; then the data in `estimates/ingredients.ozen` and `estimates/README.md`'s list, the oracle's check of the data, and the documents' examples that change; §8's second item filled with the steps of §3.1; the lines of §9 (S41–S48, S67, S68) | its goldens fail at the parent and pass; `G-STD-SOURCES`; `G-STD-PROVENANCE`; `G-STD-CHECK`; `G-EB-SEARCHED`; `G-EST-ORACLE`; `G-SAMPLE-CHECK`; `git diff --exit-code START -- samples` (S68); `G-REND-TESTS`; `G-DOCS-EXAMPLES`; `G-DOCS-SITE`; `G-EB-SAME` with the lines of §9 |
| P2-3 | D13, D16: the cases of `scripts/test-rules-docs.sh` first; then `hazard-heating` in `scripts/rules_docs.py`, its row `G-STD-HAZARD-HEATING` with the gate `lint` in `ci/goals.tsv`, and its line in `docs/gates.md` (S49–S51, S69) | the cases fail at the parent and pass; `G-STD-HAZARD-HEATING`; `G-REPO-SELFTESTS`; `G-REPO-LINT-BUDGET`; `G-EB-LINT` |
| P2-4 | D5 (handed on by plan E's P5-1): the red golden `estimates/sources-many` first (S72: the ten eggs of §3 with `until:`, `check` and `check --format json`); then the sources of an estimate a list that grows in place of `OZNI_EST_SOURCES` (`estimate.h`, `add_source` and the models' copies in `estimate.c`); its line of §9 (by context) | the golden fails at the parent and passes; `G-CORE-GOLDEN`; `G-CORE-BOUNDS`; `G-CORE-OOM`; `G-EB-SAME` with the lines of §9 |
| P2-5 | Phase gate, with `G-EB-LANG` | `G-EB-PUSH`, `G-EB-SAME`, `G-EB-SURFACE`, `G-EB-LANG`, `G-EB-CI` |

### Phase 3 — the audit, the versions, the release and the end

| ID | Task | Done when |
| --- | --- | --- |
| P3-1 | Audit: a subagent reads §1, §3, §4, §8, the pins, the goldens and cases written and the step record's type, and lists claims and aspects missing from §5.3 and items of §8 a command could decide; each finding gets a row of §5.3 or a sentence at its end, and a fault it finds is fixed with its test first | the two commands of the end of §6 give nothing and 0; each finding is named at the end of §5.3; the goals of each fix |
| P3-2 | Last gate: `G-EB-PUSH`, `G-EB-SAME`, `G-EB-SAME-P1`, `G-EB-SURFACE`, `G-EB-LANG`, `G-EB-BOUNDARY`; push | the six goals; `G-EB-CI` |
| P3-3 | The estimates' version from `v0.9.0`'s `0.5.0` to the next minor, `0.6.0` (D2, X1), in one commit with `reference/estimates.md`'s lines `estimates version=` and `cli/README.md`'s bundle header (S56) | `grep -c '^ *version: "0.6.0"' estimates/package.ozen` is 1; `G-REPO-EST-VERSION` (with `VERSION` still `v0.9.0`'s, it passes as "no release prepared"; it is read again at P3-4); `G-REPO-VERSION`; `G-DOCS-EXAMPLES` |
| P3-4 | The release: `scripts/bump-version.sh 0.10.0`, the commit `Release 0.10.0`, push, `G-EB-CI` on it; the tag `v0.10.0` at it, pushed; the `release.yml` run read; if the tag's CI fails, its runs are cancelled, the mends pushed and the tag made again at the mended commit with `--force-with-lease`, as plan B2 did (D2) (S56, S57) | `G-EB-PUSH` before the tag; `G-REPO-EST-VERSION`; `G-EB-CI`; `G-EB-RELEASE` |
| P3-5 | The commit that records the end in §9, removes the lines of `scripts/red-first-exceptions.txt` the tag made dead, moves this file to a line of `plans/README.md` and removes the overview item; push (D15) | after it, `test ! -e plans/ozen-estimates-boundary.md`, `grep -c 'ozen-estimates-boundary' .rulesync/rules/overview.md` is 0, `grep -c 'ozen-estimates-boundary.md' plans/README.md` is 1, `grep -c 'G-EB-\|plan:plans/ozen-estimates-boundary' ci/goals.tsv` is 0, `grep -cP '^G-STD-HAZARD-HEATING\tlint\t' ci/goals.tsv` is at least 1, `scripts/check-red-first.sh --lint` passes, `G-REPO-PUBLIC`, and `G-EB-CI` |

The coverage of this file is checked by two commands (P0-1, P3-1), which give nothing and 0:

```bash
# every S of §4 has a row in §5.3 (no output)
diff <(sed -n '/^## 4\./,/^## 5\./p' plans/ozen-estimates-boundary.md | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' plans/ozen-estimates-boundary.md | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)
# every item of §8 has its reason (0)
sed -n '/^## 8\./,/^## 9\./p' plans/ozen-estimates-boundary.md | grep '^- ' | grep -vc 'Reason a command cannot decide:'
```

---

## 7. Dependencies and files

| ID | Depends on | Files |
| --- | --- | --- |
| P0-1 | — | this file, `.rulesync/rules/overview.md`, the generated agent files |
| P0-2 | P0-1 | — (push) |
| P1-1 | P0-2 | `tests/golden/estimates/pin-*`, `scripts/red-first-exceptions.txt`, this file (§3 for the facts found) |
| P1-2 | P1-1 | `core/src/step_record.h`, `core/src/estimate_req.h` (removed), `scripts/layers.txt`, D's `core/src/sema.c`, `core/src/call.c`, `core/src/ir_record.c`, `core/src/state.c`, `core/src/ledger.c`, `core/src/sema_int.h`, `core/src/estimate.c`, `core/src/estimate.h`, `core/src/estimate_stage.c`, `core/src/plan.c` (its read of the requests), `scripts/ledger-functions.txt`, `core/README.md`, this file (§3, §4) |
| P1-3 | P1-2 | `core/src/lang_items.def`, `core/src/estimate_items.def`, `core/src/lang.h`, `core/src/estimate.c`, `core/src/estimate_check.c`, `core/src/estimate.h`, `core/src/run.c`, `core/src/bundle.c`, `scripts/check-lang-items.py`, `scripts/test-check-lang-items.sh`, `scripts/lang-items-allow.txt`, `ci/goals.tsv` (`:127`), `scripts/red-first-exceptions.txt` |
| P1-4 | P1-3 | `core/src/estimate_stage.c`, `core/src/estimate.h`, `core/src/estimate.c`, `core/src/plan.c`, `core/src/ir_out.c`, `core/src/record_out.c`, `core/src/sema.h`, `core/src/run.c`, `core/src/plan_out.c`, `core/src/sched.c`, D's `core/src/entry.c`, `core/src/sema_int.h`, `scripts/check-layers.py`, `scripts/test-check-layers.sh`, `docs/gates.md` |
| P1-5 | P1-4 | this file (§9) |
| P2-1 | P1-5 | `scripts/compare-outputs.py`, `scripts/test-compare-outputs.sh`, `docs/gates.md` (the comparison), `core/src/diag_codes.def`, `core/src/estimate.c`, `core/src/estimate.h`, `core/src/estimate_stage.c`, `core/tests/diag-names.txt`, `phrases/en.ftl`, `phrases/ja.ftl`, `renderers/lib/names.mjs`, `renderers/test/eb-diag-kinds.test.mjs`, `scripts/es-oracle.py`, `scripts/test-es-oracle.sh`, `scripts/rules_build.py`, `tests/golden/estimates/not-judged*`, `tests/golden/packages/not-judged-dependency`, the expected outputs §4.9 names, `scripts/red-first-exceptions.txt`, `reference/estimates.md`, `reference/diagnostics.md`, `reference/ai-guide.md`, `ci/goals.tsv` (`G-DOCS-EXAMPLES`'s count), `scripts/test-rules-build.sh`, `tests/golden/bundle/not-judged-bundled`, `reference/language.md`, `README.md`, `renderers/README.md`, `cli/README.md`, `docs/concept.md`, `site/index.html` (the examples that change), this file (§8, §9) |
| P2-2 | P2-1 | `spec/sources/search-log.yaml`, `estimates/sources.ozen`, `estimates/ingredients.ozen`, `estimates/README.md`, `scripts/es-oracle.py`, `scripts/test-es-oracle.sh`, `tests/golden/estimates/meat-*`, the expected outputs of the contexts that change, `renderers/test/expected/`, the documents' examples that change, `scripts/red-first-exceptions.txt`, this file (§8, §9) |
| P2-3 | P2-2 | `scripts/rules_docs.py`, `scripts/test-rules-docs.sh`, `ci/goals.tsv` (the new row), `docs/gates.md` (the lint's line) |
| P2-4 | P2-3 | `core/src/estimate.h`, `core/src/estimate.c`, `core/src/estimate_stage.c`, `tests/golden/estimates/sources-many`, this file (§9) |
| P2-5 | P2-4 | this file (§9) |
| P3-1 | P2-5 | this file; for its findings, the files of the part they concern |
| P3-2 | P3-1 | this file (§9) |
| P3-3 | P3-2 | `estimates/package.ozen`, `reference/estimates.md`, `cli/README.md` |
| P3-4 | P3-3 | `VERSION`, `stdlib/package.ozen`, `cli/README.md` (by `scripts/bump-version.sh`); the tag |
| P3-5 | P3-4 | this file, `plans/README.md`, `.rulesync/rules/overview.md`, the generated agent files, `scripts/red-first-exceptions.txt` |

Phase 1's tasks run in order: each reads the code the one before it moved, and P1-2, P1-3 and P1-4 all change
`core/src/estimate*.c`. P2-1 runs before P2-2 (P2-2's expected outputs lose the infos P2-1 adds for the meats), and
P2-3 after P2-2 (its row would fail before the last meat has data); P2-1 and P2-2 share
`scripts/red-first-exceptions.txt`, `scripts/es-oracle.py`, the documents' examples and this file's §8 and §9, and
P2-1 and P2-3 share `ci/goals.tsv` (P2-1's count and P2-3's row). P2-3's self-test cases do not depend on P2-2 and may be written beside it in another worktree; its row waits for
P2-2.

---

## 8. Handed to the user

- The words of `EST016` in English and Japanese (D11), and whether an info for every leaf not judged (a pot of dashi) reads as help or as noise in the samples' outputs; the count of each sample's `EST016` is a command's: over the runs of each `expect.yaml` with `check`, P2-1 counted `T1` 2, `T2` 12, `T3a` 2, `T3b` 2, `T4` 2, `dishLunch` 2, `menuA` 2, `menuC` 4 and `menuD` 4 (§3); with the meats' data, at P3-1 (`c8c4cff9`), they are `T2` 8 (`simmer` `Dashi`, `Tofu`), `T3a` 1 and `T3b` 1 (`simmer` `Dashi`), `dishLunch` 2 and `menuC` 2 (`simmer` `Dashi`) and `menuD` 2 (`fry` `Carrot`), and none in `T1`, `T4`, `menuA` and the other samples — Reason a command cannot decide: whether a line helps a cook is a person's reading, and narrowing D11's scope (its alternatives A and B) after reading the counts is the owner's choice.
- Whether the meats' values (D12) are plausible for a home kitchen, and each source P2-2 accepts or refuses as a guide; their numbers in the quote are `G-STD-SOURCES`'s. P2-2 accepted seven values from five guides: Purdue Extension (pork strips fried 1 to 3 minutes or to 145 °F), Oregon State University Extension (chicken strips fried 3 to 5 minutes; 1-inch pieces simmered 10 minutes), Mississippi State University Extension (beef strips fried 3 to 5 minutes "until strips are browned", a colour and not a doneness), Sakai City's health centre (a 1 cm pork cutlet and 1.5 cm chicken pieces deep-fried 3 minutes at 180 ℃, the page's correct recipes beside its failures) and a health centre of Tokyo (buri pan-fried about 10 minutes after searing, a recipe sheet of a frailty programme, PDF); five values are provisional (pork simmered `10..15 min` and boiled `3..5 min`, beef and buri simmered `10..15 min`, chicken parboiled to `par` `1..2 min`). It refused FSIS's table of whole chicken pieces (25 to 50 minutes) and Oregon State's stir-fry of any protein (5 to 7 minutes), each of which would warn steps of the samples a person calls correct (`T2`'s chicken simmered `10 min`; the pork fried `3 min` of `T3a`, `T3b`, `menuA`, `menuC`). Each meat's time is a stage value whatever the size, so a whole breast or a thick cutlet is judged by the time of thin or bite-size pieces — Reason a command cannot decide: the checker reads numbers in a quote, not whether a city's recipe sheet or a university's recipe is a guide in plan 7's sense, whether "browned" means cooked through, or whether a size-free time suits a home cook's piece of meat.
- Each step of a sample, a golden or `site/index.html` that an accepted (sourced) value of D12 makes `EST013`, written here by P2-2 with the count (S68): no step of a sample or of `site/index.html` is made `EST013` by an accepted value; two goldens' steps are (`state/effect-time.ozen:4`, pork fried `10 s`, Purdue; `renderers/test/inputs/record.ozen:22`, beef fried `120 s`, Mississippi State), both written as short steps, and the guides that would have warned samples were refused (§3); whether the recipe or the value is wrong — Reason a command cannot decide: the count is a command's, but whether a recipe the project calls correct undercooks its meat is a cook's reading of the source against the recipe.

---

## 9. Record

Only five kinds of line: the range start, the goals not run on this machine, the phase gates, the changed outputs
(`- Changed output: CONTEXT | PATH | REASON`, the order `scripts/compare-outputs.py` reads, written by the task that
changes them) and the end. Facts found while working change §3, §4 and §5 directly.

- Range start: d5a4e6cd87c81b4637fffcfa78c4905344509679
- Not run on this machine (`G-EB-PUSH`), the 11 goals of CI-only tools:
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
- Phase gate P0-2: push `108d0fb1` (the start); ci.yml run 50479536719 and agents.yml run 50479536660 succeeded; `G-EB-SAME` against itself at P0-1 `compare: 3032 contexts, 90289 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`.
- Phase gate P1: `push-local: 53 goals, 53 passed, 0 failed, 11 not run` (a first run timed out on `limits/internal-tableware-exact` under the sanitizer builds; `3db4d3be` reads a kitchen entry's unit facts once for all its units, 3.37 s to 0.06 s, no output changed); `G-EB-SAME` `compare: 3037 contexts, 90457 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; `G-EB-SURFACE` `surface: 0 0`; `G-EB-BOUNDARY` `boundary: 0 0 0 0 0 0`; `G-CORE-SPEED` and `G-REPO-PUBLIC` pass; push `3db4d3be904c7d751797faf67fb4ef4270925145`; ci.yml run 50501601867 and agents.yml run 50501601838 succeeded.
- After the line of the phase gate P1: `G-EB-SAME-P1` `compare: 3037 contexts, 90457 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; `G-EB-LANG` `lang: 0 differ, 1 compare`.
- Changed output: * | * | info-only EST016: a step written with a time that raises a leaf's doneness to a value the estimates give no time for is EST016 heatingNotJudged, an info, once for each type and value, and the line of the estimates is printed beside it (D11, S24, S36)
- Changed output: * | check.emit-definitions | mask ,\{"code":"EST016","name":"heatingNotJudged","category":"EST","severity":"\w+","defaultSeverity":"info","span":\{"file":\d+,"start":\{[^{}\n]*\},"end":\{[^{}\n]*\}\},"args":\[[^\]\n]*\],"related":\[[^\]\n]*\],"fixes":\[\]\}|\{"code":"EST016","name":"heatingNotJudged","category":"EST","severity":"\w+","defaultSeverity":"info","span":\{"file":\d+,"start":\{[^{}\n]*\},"end":\{[^{}\n]*\}\},"args":\[[^\]\n]*\],"related":\[[^\]\n]*\],"fixes":\[\]\},|\{"code":"EST016","name":"heatingNotJudged","category":"EST","severity":"\w+","defaultSeverity":"info","span":\{"file":\d+,"start":\{[^{}\n]*\},"end":\{[^{}\n]*\}\},"args":\[[^\]\n]*\],"related":\[[^\]\n]*\],"fixes":\[\]\}|"infos":\d+|"file":\d+: same-diff: the definitions list the diagnostic names, which gain EST016 heatingNotJudged, and the estimates' sections of Pork, Chicken, Beef and Buri and the guides they cite; the mask takes out the EST016 infos the run reports, the counts of infos and the numbers of the files, which the project's files shift (D11, S38, D12, S41)
- Changed output: * | check.emit-all | mask ,\{"code":"EST016","name":"heatingNotJudged","category":"EST","severity":"\w+","defaultSeverity":"info","span":\{"file":\d+,"start":\{[^{}\n]*\},"end":\{[^{}\n]*\}\},"args":\[[^\]\n]*\],"related":\[[^\]\n]*\],"fixes":\[\]\}|\{"code":"EST016","name":"heatingNotJudged","category":"EST","severity":"\w+","defaultSeverity":"info","span":\{"file":\d+,"start":\{[^{}\n]*\},"end":\{[^{}\n]*\}\},"args":\[[^\]\n]*\],"related":\[[^\]\n]*\],"fixes":\[\]\},|\{"code":"EST016","name":"heatingNotJudged","category":"EST","severity":"\w+","defaultSeverity":"info","span":\{"file":\d+,"start":\{[^{}\n]*\},"end":\{[^{}\n]*\}\},"args":\[[^\]\n]*\],"related":\[[^\]\n]*\],"fixes":\[\]\}|"infos":\d+|"file":\d+: same-diff: the definitions list the diagnostic names, which gain EST016 heatingNotJudged, and the estimates' sections of Pork, Chicken, Beef and Buri and the guides they cite; the mask takes out the EST016 infos the run reports, the counts of infos and the numbers of the files, which the project's files shift (D11, S38, D12, S41)
- Changed output: * | check.mask-bindings | mask ,\{"code":"EST016","name":"heatingNotJudged","category":"EST","severity":"\w+","defaultSeverity":"info","span":\{"file":\d+,"start":\{[^{}\n]*\},"end":\{[^{}\n]*\}\},"args":\[[^\]\n]*\],"related":\[[^\]\n]*\],"fixes":\[\]\}|\{"code":"EST016","name":"heatingNotJudged","category":"EST","severity":"\w+","defaultSeverity":"info","span":\{"file":\d+,"start":\{[^{}\n]*\},"end":\{[^{}\n]*\}\},"args":\[[^\]\n]*\],"related":\[[^\]\n]*\],"fixes":\[\]\},|\{"code":"EST016","name":"heatingNotJudged","category":"EST","severity":"\w+","defaultSeverity":"info","span":\{"file":\d+,"start":\{[^{}\n]*\},"end":\{[^{}\n]*\}\},"args":\[[^\]\n]*\],"related":\[[^\]\n]*\],"fixes":\[\]\}|"infos":\d+|"file":\d+: same-diff: the definitions list the diagnostic names, which gain EST016 heatingNotJudged, and the estimates' sections of Pork, Chicken, Beef and Buri and the guides they cite; the mask takes out the EST016 infos the run reports, the counts of infos and the numbers of the files, which the project's files shift (D11, S38, D12, S41)
- Changed output: * | check.mask-bindings-types | mask ,\{"code":"EST016","name":"heatingNotJudged","category":"EST","severity":"\w+","defaultSeverity":"info","span":\{"file":\d+,"start":\{[^{}\n]*\},"end":\{[^{}\n]*\}\},"args":\[[^\]\n]*\],"related":\[[^\]\n]*\],"fixes":\[\]\}|\{"code":"EST016","name":"heatingNotJudged","category":"EST","severity":"\w+","defaultSeverity":"info","span":\{"file":\d+,"start":\{[^{}\n]*\},"end":\{[^{}\n]*\}\},"args":\[[^\]\n]*\],"related":\[[^\]\n]*\],"fixes":\[\]\},|\{"code":"EST016","name":"heatingNotJudged","category":"EST","severity":"\w+","defaultSeverity":"info","span":\{"file":\d+,"start":\{[^{}\n]*\},"end":\{[^{}\n]*\}\},"args":\[[^\]\n]*\],"related":\[[^\]\n]*\],"fixes":\[\]\}|"infos":\d+|"file":\d+: same-diff: the definitions list the diagnostic names, which gain EST016 heatingNotJudged, and the estimates' sections of Pork, Chicken, Beef and Buri and the guides they cite; the mask takes out the EST016 infos the run reports, the counts of infos and the numbers of the files, which the project's files shift (D11, S38, D12, S41)
- Changed output: * | check.mask-golden-json | mask ,\{"code":"EST016","name":"heatingNotJudged","category":"EST","severity":"\w+","defaultSeverity":"info","span":\{"file":\d+,"start":\{[^{}\n]*\},"end":\{[^{}\n]*\}\},"args":\[[^\]\n]*\],"related":\[[^\]\n]*\],"fixes":\[\]\}|\{"code":"EST016","name":"heatingNotJudged","category":"EST","severity":"\w+","defaultSeverity":"info","span":\{"file":\d+,"start":\{[^{}\n]*\},"end":\{[^{}\n]*\}\},"args":\[[^\]\n]*\],"related":\[[^\]\n]*\],"fixes":\[\]\},|\{"code":"EST016","name":"heatingNotJudged","category":"EST","severity":"\w+","defaultSeverity":"info","span":\{"file":\d+,"start":\{[^{}\n]*\},"end":\{[^{}\n]*\}\},"args":\[[^\]\n]*\],"related":\[[^\]\n]*\],"fixes":\[\]\}|"infos":\d+|"file":\d+: same-diff: the definitions list the diagnostic names, which gain EST016 heatingNotJudged, and the estimates' sections of Pork, Chicken, Beef and Buri and the guides they cite; the mask takes out the EST016 infos the run reports, the counts of infos and the numbers of the files, which the project's files shift (D11, S38, D12, S41)
- Changed output: * | render | mask ,\{"code":"EST016","name":"heatingNotJudged","category":"EST","severity":"\w+","defaultSeverity":"info","span":\{"file":\d+,"start":\{[^{}\n]*\},"end":\{[^{}\n]*\}\},"args":\[[^\]\n]*\],"related":\[[^\]\n]*\],"fixes":\[\]\}|\{"code":"EST016","name":"heatingNotJudged","category":"EST","severity":"\w+","defaultSeverity":"info","span":\{"file":\d+,"start":\{[^{}\n]*\},"end":\{[^{}\n]*\}\},"args":\[[^\]\n]*\],"related":\[[^\]\n]*\],"fixes":\[\]\},|\{"code":"EST016","name":"heatingNotJudged","category":"EST","severity":"\w+","defaultSeverity":"info","span":\{"file":\d+,"start":\{[^{}\n]*\},"end":\{[^{}\n]*\}\},"args":\[[^\]\n]*\],"related":\[[^\]\n]*\],"fixes":\[\]\}|"infos":\d+|"file":\d+: same-diff: the definitions list the diagnostic names, which gain EST016 heatingNotJudged, and the estimates' sections of Pork, Chicken, Beef and Buri and the guides they cite; the mask takes out the EST016 infos the run reports, the counts of infos and the numbers of the files, which the project's files shift (D11, S38, D12, S41)
- Changed output: * | as-written: check --format json --emit definitions | mask ,\{"code":"EST016","name":"heatingNotJudged","category":"EST","severity":"\w+","defaultSeverity":"info","span":\{"file":\d+,"start":\{[^{}\n]*\},"end":\{[^{}\n]*\}\},"args":\[[^\]\n]*\],"related":\[[^\]\n]*\],"fixes":\[\]\}|\{"code":"EST016","name":"heatingNotJudged","category":"EST","severity":"\w+","defaultSeverity":"info","span":\{"file":\d+,"start":\{[^{}\n]*\},"end":\{[^{}\n]*\}\},"args":\[[^\]\n]*\],"related":\[[^\]\n]*\],"fixes":\[\]\},|\{"code":"EST016","name":"heatingNotJudged","category":"EST","severity":"\w+","defaultSeverity":"info","span":\{"file":\d+,"start":\{[^{}\n]*\},"end":\{[^{}\n]*\}\},"args":\[[^\]\n]*\],"related":\[[^\]\n]*\],"fixes":\[\]\}|"infos":\d+|"file":\d+: same-diff: the definitions list the diagnostic names, which gain EST016 heatingNotJudged, and the estimates' sections of Pork, Chicken, Beef and Buri and the guides they cite; the mask takes out the EST016 infos the run reports, the counts of infos and the numbers of the files, which the project's files shift (D11, S38, D12, S41)
- Changed output: * | debug.definitions | mask "file":\d+: same-diff: the definitions list the diagnostic names, which gain EST016 heatingNotJudged, and the estimates' sections of Pork, Chicken, Beef and Buri and the guides they cite; the mask takes out the numbers of the files, which the project's files shift (D11, S38, D12, S41)
- Changed output: * | as-written: debug definitions | mask "file":\d+: same-diff: the definitions list the diagnostic names, which gain EST016 heatingNotJudged, and the estimates' sections of Pork, Chicken, Beef and Buri and the guides they cite; the mask takes out the numbers of the files, which the project's files shift (D11, S38, D12, S41)
- Changed output: tests/golden/actiondef/separates-not-duplicate.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/argcheck/list-for-food.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/args/make-arg-dimension.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/bounds/make-arg-range.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/bundle/annotation-scope.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/bundle/dish-bundled.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/composite/assembly-type.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/cue/state-unchanged.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/deepfry/after-simmer.ozen --kitchen home --options today | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/deepfry/burner.ozen --kitchen home --options today | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/deepfry/oil-consumed.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/deepfry/preheat-oil.ozen --kitchen home --options today | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/deepfry/same-temp.ozen --kitchen home --options today | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/defs/meta-ignored-schedule.ozen --kitchen home --options today | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/defs/meta-ignored.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/dish/decl.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/dish/definitions.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/dish/liquid-flat.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/dish/shared.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/estimates/order-no-hardness.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/estimates/until-target.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/kitchen/capacity-unknown-unit.ozen --kitchen home | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/limits/internal-containsDepth-over.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/people/make-unfit.ozen --entry dinner | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/quantity/undetermined-amount.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/record/buy-inline.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/record/marks-wrong-place.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/record/none-default-package | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/record/unstated-servings-per.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/safety/allergen-angle.ozen --options wheatFree | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/safety/allergen-paren.ozen --options wheatFree | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/safety/joins-allergen.ozen --options today | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/silent/default-enum.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/silent/make-args.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/stages/make-entry-only.ozen --entry dinner | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/state/ordered-ge.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/state/ordered-no-regress.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/until/food-data-later.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/until/food-first-below.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/until/same-value.ozen | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: samples/T2 --kitchen home --options mixedUp --entry dinner | render | info-only EST016: render stops at the project's errors and prints its diagnostics as text, which gain EST016 heatingNotJudged and the line of the estimates (D11, S24)
- Changed output: tests/golden/record/none-default-package | bundle.unbundle | bundle refuses the project for its error and prints its diagnostics, which gain two EST016 heatingNotJudged and the line of the estimates; unbundle reads that text and reports one SYN003 more for each added line (D11, S24)
- Changed output: tests/golden/estimates/not-judged-levels.ozen | * | new golden: EST016 heatingNotJudged of a tofu simmered 5 min, and none where @allow(heatingNotJudged) hides it, which the range start refuses (NAM017) (D11, S32)
- Changed output: tests/golden/estimates/not-judged-levels.ozen | check.emit-definitions | new golden: EST016 heatingNotJudged of a tofu simmered 5 min, and none where @allow(heatingNotJudged) hides it, which the range start refuses (NAM017) (D11, S32); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-levels.ozen | check.emit-all | new golden: EST016 heatingNotJudged of a tofu simmered 5 min, and none where @allow(heatingNotJudged) hides it, which the range start refuses (NAM017) (D11, S32); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-levels.ozen | check.mask-bindings | new golden: EST016 heatingNotJudged of a tofu simmered 5 min, and none where @allow(heatingNotJudged) hides it, which the range start refuses (NAM017) (D11, S32); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-levels.ozen | check.mask-bindings-types | new golden: EST016 heatingNotJudged of a tofu simmered 5 min, and none where @allow(heatingNotJudged) hides it, which the range start refuses (NAM017) (D11, S32); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-levels.ozen | check.mask-golden-json | new golden: EST016 heatingNotJudged of a tofu simmered 5 min, and none where @allow(heatingNotJudged) hides it, which the range start refuses (NAM017) (D11, S32); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-levels.ozen --allow heatingNotJudged | * | new golden: --allow heatingNotJudged hides EST016, which the range start refuses (NAM017) (D11, S32)
- Changed output: tests/golden/estimates/not-judged-levels.ozen --allow heatingNotJudged | check.emit-definitions | new golden: --allow heatingNotJudged hides EST016, which the range start refuses (NAM017) (D11, S32); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-levels.ozen --allow heatingNotJudged | check.emit-all | new golden: --allow heatingNotJudged hides EST016, which the range start refuses (NAM017) (D11, S32); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-levels.ozen --allow heatingNotJudged | check.mask-bindings | new golden: --allow heatingNotJudged hides EST016, which the range start refuses (NAM017) (D11, S32); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-levels.ozen --allow heatingNotJudged | check.mask-bindings-types | new golden: --allow heatingNotJudged hides EST016, which the range start refuses (NAM017) (D11, S32); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-levels.ozen --allow heatingNotJudged | check.mask-golden-json | new golden: --allow heatingNotJudged hides EST016, which the range start refuses (NAM017) (D11, S32); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-levels.ozen --deny EST | * | new golden: --deny EST makes EST016 an error beside the @allow(heatingNotJudged) the range start refuses (NAM017) (D11, S32)
- Changed output: tests/golden/estimates/not-judged-levels.ozen --deny EST | check.emit-definitions | new golden: --deny EST makes EST016 an error beside the @allow(heatingNotJudged) the range start refuses (NAM017) (D11, S32); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-levels.ozen --deny EST | check.emit-all | new golden: --deny EST makes EST016 an error beside the @allow(heatingNotJudged) the range start refuses (NAM017) (D11, S32); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-levels.ozen --deny EST | check.mask-bindings | new golden: --deny EST makes EST016 an error beside the @allow(heatingNotJudged) the range start refuses (NAM017) (D11, S32); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-levels.ozen --deny EST | check.mask-bindings-types | new golden: --deny EST makes EST016 an error beside the @allow(heatingNotJudged) the range start refuses (NAM017) (D11, S32); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-levels.ozen --deny EST | check.mask-golden-json | new golden: --deny EST makes EST016 an error beside the @allow(heatingNotJudged) the range start refuses (NAM017) (D11, S32); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-levels.ozen --deny heatingNotJudged | * | new golden: --deny heatingNotJudged makes EST016 an error, which the range start refuses (NAM017) (D11, S32)
- Changed output: tests/golden/estimates/not-judged-levels.ozen --deny heatingNotJudged | check.emit-definitions | new golden: --deny heatingNotJudged makes EST016 an error, which the range start refuses (NAM017) (D11, S32); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-levels.ozen --deny heatingNotJudged | check.emit-all | new golden: --deny heatingNotJudged makes EST016 an error, which the range start refuses (NAM017) (D11, S32); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-levels.ozen --deny heatingNotJudged | check.mask-bindings | new golden: --deny heatingNotJudged makes EST016 an error, which the range start refuses (NAM017) (D11, S32); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-levels.ozen --deny heatingNotJudged | check.mask-bindings-types | new golden: --deny heatingNotJudged makes EST016 an error, which the range start refuses (NAM017) (D11, S32); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-levels.ozen --deny heatingNotJudged | check.mask-golden-json | new golden: --deny heatingNotJudged makes EST016 an error, which the range start refuses (NAM017) (D11, S32); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/actiondef/out-tuple.ozen | * | buri simmered 300 s is EST013 shortHeating against the buri's provisional simmer time 600..900 s (D12, S41)
- Changed output: tests/golden/actiondef/out-tuple.ozen | check.emit-definitions | buri simmered 300 s is EST013 shortHeating against the buri's provisional simmer time 600..900 s (D12, S41)
- Changed output: tests/golden/actiondef/out-tuple.ozen | check.emit-all | buri simmered 300 s is EST013 shortHeating against the buri's provisional simmer time 600..900 s (D12, S41)
- Changed output: tests/golden/actiondef/out-tuple.ozen | check.mask-bindings | buri simmered 300 s is EST013 shortHeating against the buri's provisional simmer time 600..900 s (D12, S41)
- Changed output: tests/golden/actiondef/out-tuple.ozen | check.mask-bindings-types | buri simmered 300 s is EST013 shortHeating against the buri's provisional simmer time 600..900 s (D12, S41)
- Changed output: tests/golden/actiondef/out-tuple.ozen | check.mask-golden-json | buri simmered 300 s is EST013 shortHeating against the buri's provisional simmer time 600..900 s (D12, S41)
- Changed output: tests/golden/actiondef/out-tuple.ozen | render | buri simmered 300 s is EST013 shortHeating against the buri's provisional simmer time 600..900 s (D12, S41)
- Changed output: tests/golden/bundle/not-judged-bundled | * | the project's extend ingredient Pork is EST007 estimatesOverride now that the package has data for pork (D12, S41, S66)
- Changed output: tests/golden/bundle/not-judged-bundled | check.emit-definitions | the project's extend ingredient Pork is EST007 estimatesOverride now that the package has data for pork (D12, S41, S66)
- Changed output: tests/golden/bundle/not-judged-bundled | check.emit-all | the project's extend ingredient Pork is EST007 estimatesOverride now that the package has data for pork (D12, S41, S66)
- Changed output: tests/golden/bundle/not-judged-bundled | check.mask-bindings | the project's extend ingredient Pork is EST007 estimatesOverride now that the package has data for pork (D12, S41, S66)
- Changed output: tests/golden/bundle/not-judged-bundled | check.mask-bindings-types | the project's extend ingredient Pork is EST007 estimatesOverride now that the package has data for pork (D12, S41, S66)
- Changed output: tests/golden/bundle/not-judged-bundled | check.mask-golden-json | the project's extend ingredient Pork is EST007 estimatesOverride now that the package has data for pork (D12, S41, S66)
- Changed output: tests/golden/bundle/not-judged-bundled | render | the project's extend ingredient Pork is EST007 estimatesOverride now that the package has data for pork (D12, S41, S66)
- Changed output: tests/golden/bundle/not-judged-bundled-check.ozen | * | the project's extend ingredient Pork is EST007 estimatesOverride now that the package has data for pork (D12, S41, S66)
- Changed output: tests/golden/bundle/not-judged-bundled-check.ozen | check.emit-definitions | the project's extend ingredient Pork is EST007 estimatesOverride now that the package has data for pork (D12, S41, S66)
- Changed output: tests/golden/bundle/not-judged-bundled-check.ozen | check.emit-all | the project's extend ingredient Pork is EST007 estimatesOverride now that the package has data for pork (D12, S41, S66)
- Changed output: tests/golden/bundle/not-judged-bundled-check.ozen | check.mask-bindings | the project's extend ingredient Pork is EST007 estimatesOverride now that the package has data for pork (D12, S41, S66)
- Changed output: tests/golden/bundle/not-judged-bundled-check.ozen | check.mask-bindings-types | the project's extend ingredient Pork is EST007 estimatesOverride now that the package has data for pork (D12, S41, S66)
- Changed output: tests/golden/bundle/not-judged-bundled-check.ozen | check.mask-golden-json | the project's extend ingredient Pork is EST007 estimatesOverride now that the package has data for pork (D12, S41, S66)
- Changed output: tests/golden/bundle/not-judged-bundled-check.ozen | render | the project's extend ingredient Pork is EST007 estimatesOverride now that the package has data for pork (D12, S41, S66)
- Changed output: tests/golden/estimates/meat-bounds.ozen | * | new golden: each meat and action with data heated for its lower end gives nothing and for a second less EST013 shortHeating (D12, S43)
- Changed output: tests/golden/estimates/meat-bounds.ozen | check.emit-definitions | new golden: each meat and action with data heated for its lower end gives nothing and for a second less EST013 shortHeating (D12, S43)
- Changed output: tests/golden/estimates/meat-bounds.ozen | check.emit-all | new golden: each meat and action with data heated for its lower end gives nothing and for a second less EST013 shortHeating (D12, S43)
- Changed output: tests/golden/estimates/meat-bounds.ozen | check.mask-bindings | new golden: each meat and action with data heated for its lower end gives nothing and for a second less EST013 shortHeating (D12, S43)
- Changed output: tests/golden/estimates/meat-bounds.ozen | check.mask-bindings-types | new golden: each meat and action with data heated for its lower end gives nothing and for a second less EST013 shortHeating (D12, S43)
- Changed output: tests/golden/estimates/meat-bounds.ozen | check.mask-golden-json | new golden: each meat and action with data heated for its lower end gives nothing and for a second less EST013 shortHeating (D12, S43)
- Changed output: tests/golden/estimates/meat-parts.ozen | * | new golden: Pork<loin>, Komagire, Karubi and Chicken<thigh> fried 1 s are EST013 shortHeating with the meat's fry time (D12, S48)
- Changed output: tests/golden/estimates/meat-parts.ozen | check.emit-definitions | new golden: Pork<loin>, Komagire, Karubi and Chicken<thigh> fried 1 s are EST013 shortHeating with the meat's fry time (D12, S48)
- Changed output: tests/golden/estimates/meat-parts.ozen | check.emit-all | new golden: Pork<loin>, Komagire, Karubi and Chicken<thigh> fried 1 s are EST013 shortHeating with the meat's fry time (D12, S48)
- Changed output: tests/golden/estimates/meat-parts.ozen | check.mask-bindings | new golden: Pork<loin>, Komagire, Karubi and Chicken<thigh> fried 1 s are EST013 shortHeating with the meat's fry time (D12, S48)
- Changed output: tests/golden/estimates/meat-parts.ozen | check.mask-bindings-types | new golden: Pork<loin>, Komagire, Karubi and Chicken<thigh> fried 1 s are EST013 shortHeating with the meat's fry time (D12, S48)
- Changed output: tests/golden/estimates/meat-parts.ozen | check.mask-golden-json | new golden: Pork<loin>, Komagire, Karubi and Chicken<thigh> fried 1 s are EST013 shortHeating with the meat's fry time (D12, S48)
- Changed output: tests/golden/estimates/meat-short.ozen | * | new golden: chicken, pork, beef and buri heated for 1 s are EST013 shortHeating with each meat's time, and nothing with the estimates off (D12, S42)
- Changed output: tests/golden/estimates/meat-short.ozen | check.emit-definitions | new golden: chicken, pork, beef and buri heated for 1 s are EST013 shortHeating with each meat's time, and nothing with the estimates off (D12, S42)
- Changed output: tests/golden/estimates/meat-short.ozen | check.emit-all | new golden: chicken, pork, beef and buri heated for 1 s are EST013 shortHeating with each meat's time, and nothing with the estimates off (D12, S42)
- Changed output: tests/golden/estimates/meat-short.ozen | check.mask-bindings | new golden: chicken, pork, beef and buri heated for 1 s are EST013 shortHeating with each meat's time, and nothing with the estimates off (D12, S42)
- Changed output: tests/golden/estimates/meat-short.ozen | check.mask-bindings-types | new golden: chicken, pork, beef and buri heated for 1 s are EST013 shortHeating with each meat's time, and nothing with the estimates off (D12, S42)
- Changed output: tests/golden/estimates/meat-short.ozen | check.mask-golden-json | new golden: chicken, pork, beef and buri heated for 1 s are EST013 shortHeating with each meat's time, and nothing with the estimates off (D12, S42)
- Changed output: tests/golden/estimates/meat-until.ozen | * | new golden: an until: step on chicken, pork or buri is ASM010 with the meat's time, and SCH012 with the estimates off (D12, S44)
- Changed output: tests/golden/estimates/meat-until.ozen | check.emit-definitions | new golden: an until: step on chicken, pork or buri is ASM010 with the meat's time, and SCH012 with the estimates off (D12, S44)
- Changed output: tests/golden/estimates/meat-until.ozen | check.emit-all | new golden: an until: step on chicken, pork or buri is ASM010 with the meat's time, and SCH012 with the estimates off (D12, S44)
- Changed output: tests/golden/estimates/meat-until.ozen | check.mask-bindings | new golden: an until: step on chicken, pork or buri is ASM010 with the meat's time, and SCH012 with the estimates off (D12, S44)
- Changed output: tests/golden/estimates/meat-until.ozen | check.mask-bindings-types | new golden: an until: step on chicken, pork or buri is ASM010 with the meat's time, and SCH012 with the estimates off (D12, S44)
- Changed output: tests/golden/estimates/meat-until.ozen | check.mask-golden-json | new golden: an until: step on chicken, pork or buri is ASM010 with the meat's time, and SCH012 with the estimates off (D12, S44)
- Changed output: tests/golden/estimates/not-judged-project-action.ozen | * | the project's extend ingredient Pork is EST007 estimatesOverride now that the package has data for pork (D12, S41, S30)
- Changed output: tests/golden/estimates/not-judged-project-action.ozen | check.emit-definitions | the project's extend ingredient Pork is EST007 estimatesOverride now that the package has data for pork (D12, S41, S30)
- Changed output: tests/golden/estimates/not-judged-project-action.ozen | check.emit-all | the project's extend ingredient Pork is EST007 estimatesOverride now that the package has data for pork (D12, S41, S30)
- Changed output: tests/golden/estimates/not-judged-project-action.ozen | check.mask-bindings | the project's extend ingredient Pork is EST007 estimatesOverride now that the package has data for pork (D12, S41, S30)
- Changed output: tests/golden/estimates/not-judged-project-action.ozen | check.mask-bindings-types | the project's extend ingredient Pork is EST007 estimatesOverride now that the package has data for pork (D12, S41, S30)
- Changed output: tests/golden/estimates/not-judged-project-action.ozen | check.mask-golden-json | the project's extend ingredient Pork is EST007 estimatesOverride now that the package has data for pork (D12, S41, S30)
- Changed output: tests/golden/estimates/not-judged-stage.ozen | * | the project's extend ingredient Chicken is EST007 estimatesOverride now that the package has data for chicken; its parboil to par stays EST016, since the project's section replaces the package's (D12, S41, S61)
- Changed output: tests/golden/estimates/not-judged-stage.ozen | check.emit-definitions | the project's extend ingredient Chicken is EST007 estimatesOverride now that the package has data for chicken; its parboil to par stays EST016, since the project's section replaces the package's (D12, S41, S61)
- Changed output: tests/golden/estimates/not-judged-stage.ozen | check.emit-all | the project's extend ingredient Chicken is EST007 estimatesOverride now that the package has data for chicken; its parboil to par stays EST016, since the project's section replaces the package's (D12, S41, S61)
- Changed output: tests/golden/estimates/not-judged-stage.ozen | check.mask-bindings | the project's extend ingredient Chicken is EST007 estimatesOverride now that the package has data for chicken; its parboil to par stays EST016, since the project's section replaces the package's (D12, S41, S61)
- Changed output: tests/golden/estimates/not-judged-stage.ozen | check.mask-bindings-types | the project's extend ingredient Chicken is EST007 estimatesOverride now that the package has data for chicken; its parboil to par stays EST016, since the project's section replaces the package's (D12, S41, S61)
- Changed output: tests/golden/estimates/not-judged-stage.ozen | check.mask-golden-json | the project's extend ingredient Chicken is EST007 estimatesOverride now that the package has data for chicken; its parboil to par stays EST016, since the project's section replaces the package's (D12, S41, S61)
- Changed output: tests/golden/record/default-time-with-until-record.ozen | * | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/default-time-with-until-record.ozen | check.emit-definitions | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/default-time-with-until-record.ozen | check.emit-all | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/default-time-with-until-record.ozen | check.mask-bindings | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/default-time-with-until-record.ozen | check.mask-bindings-types | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/default-time-with-until-record.ozen | check.mask-golden-json | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/default-time-with-until-record.ozen | render | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/default-time-with-until.ozen | * | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/default-time-with-until.ozen | check.emit-definitions | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/default-time-with-until.ozen | check.emit-all | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/default-time-with-until.ozen | check.mask-bindings | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/default-time-with-until.ozen | check.mask-bindings-types | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/default-time-with-until.ozen | check.mask-golden-json | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/default-time-with-until.ozen | render | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/origin-duration.ozen | * | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/origin-duration.ozen | check.emit-definitions | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/origin-duration.ozen | check.emit-all | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/origin-duration.ozen | check.mask-bindings | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/origin-duration.ozen | check.mask-bindings-types | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/origin-duration.ozen | check.mask-golden-json | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/origin-duration.ozen | render | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/time-unknown-off.ozen | * | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/time-unknown-off.ozen | check.emit-definitions | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/time-unknown-off.ozen | check.emit-all | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/time-unknown-off.ozen | check.mask-bindings | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/time-unknown-off.ozen | check.mask-bindings-types | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/time-unknown-off.ozen | check.mask-golden-json | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/time-unknown-off.ozen | render | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/time-unknown.ozen | * | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/time-unknown.ozen | check.emit-definitions | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/time-unknown.ozen | check.emit-all | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/time-unknown.ozen | check.mask-bindings | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/time-unknown.ozen | check.mask-bindings-types | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/time-unknown.ozen | check.mask-golden-json | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/time-unknown.ozen | render | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/until-no-time-off-record.ozen | * | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/until-no-time-off-record.ozen | check.emit-definitions | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/until-no-time-off-record.ozen | check.emit-all | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/until-no-time-off-record.ozen | check.mask-bindings | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/until-no-time-off-record.ozen | check.mask-bindings-types | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/until-no-time-off-record.ozen | check.mask-golden-json | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/until-no-time-off-record.ozen | render | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/until-no-time-record.ozen | * | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/until-no-time-record.ozen | check.emit-definitions | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/until-no-time-record.ozen | check.emit-all | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/until-no-time-record.ozen | check.mask-bindings | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/until-no-time-record.ozen | check.mask-bindings-types | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/until-no-time-record.ozen | check.mask-golden-json | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/until-no-time-record.ozen | render | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/until-no-time.ozen | * | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/until-no-time.ozen | check.emit-definitions | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/until-no-time.ozen | check.emit-all | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/until-no-time.ozen | check.mask-bindings | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/until-no-time.ozen | check.mask-bindings-types | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/until-no-time.ozen | check.mask-golden-json | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/record/until-no-time.ozen | render | an until: step on pork with no time is ASM010 600..900 s, the pork's provisional simmer time, in place of SCH012, and the record, the IR and the schedule read the estimate (D12, S44)
- Changed output: tests/golden/samepot/held.ozen --kitchen home --options today | * | pork, now with a fry time of 60..180 s, added beside a raw onion is EST001 unevenAddition (D12, S41)
- Changed output: tests/golden/samepot/held.ozen --kitchen home --options today | check.emit-definitions | pork, now with a fry time of 60..180 s, added beside a raw onion is EST001 unevenAddition (D12, S41)
- Changed output: tests/golden/samepot/held.ozen --kitchen home --options today | check.emit-all | pork, now with a fry time of 60..180 s, added beside a raw onion is EST001 unevenAddition (D12, S41)
- Changed output: tests/golden/samepot/held.ozen --kitchen home --options today | check.mask-bindings | pork, now with a fry time of 60..180 s, added beside a raw onion is EST001 unevenAddition (D12, S41)
- Changed output: tests/golden/samepot/held.ozen --kitchen home --options today | check.mask-bindings-types | pork, now with a fry time of 60..180 s, added beside a raw onion is EST001 unevenAddition (D12, S41)
- Changed output: tests/golden/samepot/held.ozen --kitchen home --options today | check.mask-golden-json | pork, now with a fry time of 60..180 s, added beside a raw onion is EST001 unevenAddition (D12, S41)
- Changed output: tests/golden/samepot/held.ozen --kitchen home --options today | render | pork, now with a fry time of 60..180 s, added beside a raw onion is EST001 unevenAddition (D12, S41)
- Changed output: tests/golden/state/effect-time.ozen | * | pork fried 10 s is EST013 shortHeating against the pork's fry time 60..180 s, which cites Purdue Extension's guide (D12, S41)
- Changed output: tests/golden/state/effect-time.ozen | check.emit-definitions | pork fried 10 s is EST013 shortHeating against the pork's fry time 60..180 s, which cites Purdue Extension's guide (D12, S41)
- Changed output: tests/golden/state/effect-time.ozen | check.emit-all | pork fried 10 s is EST013 shortHeating against the pork's fry time 60..180 s, which cites Purdue Extension's guide (D12, S41)
- Changed output: tests/golden/state/effect-time.ozen | check.mask-bindings | pork fried 10 s is EST013 shortHeating against the pork's fry time 60..180 s, which cites Purdue Extension's guide (D12, S41)
- Changed output: tests/golden/state/effect-time.ozen | check.mask-bindings-types | pork fried 10 s is EST013 shortHeating against the pork's fry time 60..180 s, which cites Purdue Extension's guide (D12, S41)
- Changed output: tests/golden/state/effect-time.ozen | check.mask-golden-json | pork fried 10 s is EST013 shortHeating against the pork's fry time 60..180 s, which cites Purdue Extension's guide (D12, S41)
- Changed output: tests/golden/until/no-data.ozen | * | pork simmered until done is ASM010 600..900 s, the pork's provisional simmer time, where the range start had no data and gave SCH012, with the IR's time (D12, S44)
- Changed output: tests/golden/until/no-data.ozen | check.emit-definitions | pork simmered until done is ASM010 600..900 s, the pork's provisional simmer time, where the range start had no data and gave SCH012, with the IR's time (D12, S44)
- Changed output: tests/golden/until/no-data.ozen | check.emit-all | pork simmered until done is ASM010 600..900 s, the pork's provisional simmer time, where the range start had no data and gave SCH012, with the IR's time (D12, S44)
- Changed output: tests/golden/until/no-data.ozen | check.mask-bindings | pork simmered until done is ASM010 600..900 s, the pork's provisional simmer time, where the range start had no data and gave SCH012, with the IR's time (D12, S44)
- Changed output: tests/golden/until/no-data.ozen | check.mask-bindings-types | pork simmered until done is ASM010 600..900 s, the pork's provisional simmer time, where the range start had no data and gave SCH012, with the IR's time (D12, S44)
- Changed output: tests/golden/until/no-data.ozen | check.mask-golden-json | pork simmered until done is ASM010 600..900 s, the pork's provisional simmer time, where the range start had no data and gave SCH012, with the IR's time (D12, S44)
- Changed output: tests/golden/until/no-data.ozen | render | pork simmered until done is ASM010 600..900 s, the pork's provisional simmer time, where the range start had no data and gave SCH012, with the IR's time (D12, S44)
- Changed output: renderers/test/inputs/record.ozen | * | beef fried 120 s is EST013 shortHeating against the beef's fry time 180..300 s, which cites Mississippi State University Extension's guide (D12, S41)
- Changed output: renderers/test/inputs/record.ozen | check.emit-definitions | beef fried 120 s is EST013 shortHeating against the beef's fry time 180..300 s, which cites Mississippi State University Extension's guide (D12, S41)
- Changed output: renderers/test/inputs/record.ozen | check.emit-all | beef fried 120 s is EST013 shortHeating against the beef's fry time 180..300 s, which cites Mississippi State University Extension's guide (D12, S41)
- Changed output: renderers/test/inputs/record.ozen | check.mask-bindings | beef fried 120 s is EST013 shortHeating against the beef's fry time 180..300 s, which cites Mississippi State University Extension's guide (D12, S41)
- Changed output: renderers/test/inputs/record.ozen | check.mask-bindings-types | beef fried 120 s is EST013 shortHeating against the beef's fry time 180..300 s, which cites Mississippi State University Extension's guide (D12, S41)
- Changed output: renderers/test/inputs/record.ozen | check.mask-golden-json | beef fried 120 s is EST013 shortHeating against the beef's fry time 180..300 s, which cites Mississippi State University Extension's guide (D12, S41)
- Changed output: <global> | debug.embedded-estimates | the package prints the meats' sections and the guides they cite (D12, S41)
- Changed output: tests/golden/estimates/sources-many.ozen | * | new golden: ten eggs simmered until par, each egg's data citing a source of its own, print the ten sources in the line of the estimates and in the JSON's estimates.sources, where the range start keeps eight (D5, S72)
- Changed output: tests/golden/estimates/sources-many.ozen | check.emit-definitions | new golden: ten eggs simmered until par, each egg's data citing a source of its own, print the ten sources in the line of the estimates and in the JSON's estimates.sources, where the range start keeps eight (D5, S72); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/sources-many.ozen | check.emit-all | new golden: ten eggs simmered until par, each egg's data citing a source of its own, print the ten sources in the line of the estimates and in the JSON's estimates.sources, where the range start keeps eight (D5, S72); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/sources-many.ozen | check.mask-bindings | new golden: ten eggs simmered until par, each egg's data citing a source of its own, print the ten sources in the line of the estimates and in the JSON's estimates.sources, where the range start keeps eight (D5, S72); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/sources-many.ozen | check.mask-bindings-types | new golden: ten eggs simmered until par, each egg's data citing a source of its own, print the ten sources in the line of the estimates and in the JSON's estimates.sources, where the range start keeps eight (D5, S72); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/sources-many.ozen | check.mask-golden-json | new golden: ten eggs simmered until par, each egg's data citing a source of its own, print the ten sources in the line of the estimates and in the JSON's estimates.sources, where the range start keeps eight (D5, S72); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/sources-many.ozen | render | new golden: ten eggs simmered until par, each egg's data citing a source of its own, print the ten sources in the line of the estimates and in the JSON's estimates.sources, where the range start keeps eight (D5, S72); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-made.ozen --entry dinner | * | new golden: a menu run with --entry dinner makes a recipe whose tofu is simmered 5 min, and the recipe's step is EST016 heatingNotJudged in the menu's run, which the range start does not report (D11, S35)
- Changed output: tests/golden/estimates/not-judged-made.ozen --entry dinner | check.emit-definitions | new golden: a menu run with --entry dinner makes a recipe whose tofu is simmered 5 min, and the recipe's step is EST016 heatingNotJudged in the menu's run, which the range start does not report (D11, S35); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-made.ozen --entry dinner | check.emit-all | new golden: a menu run with --entry dinner makes a recipe whose tofu is simmered 5 min, and the recipe's step is EST016 heatingNotJudged in the menu's run, which the range start does not report (D11, S35); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-made.ozen --entry dinner | check.mask-bindings | new golden: a menu run with --entry dinner makes a recipe whose tofu is simmered 5 min, and the recipe's step is EST016 heatingNotJudged in the menu's run, which the range start does not report (D11, S35); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-made.ozen --entry dinner | check.mask-bindings-types | new golden: a menu run with --entry dinner makes a recipe whose tofu is simmered 5 min, and the recipe's step is EST016 heatingNotJudged in the menu's run, which the range start does not report (D11, S35); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-made.ozen --entry dinner | check.mask-golden-json | new golden: a menu run with --entry dinner makes a recipe whose tofu is simmered 5 min, and the recipe's step is EST016 heatingNotJudged in the menu's run, which the range start does not report (D11, S35); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-made.ozen --entry dinner | render | new golden: a menu run with --entry dinner makes a recipe whose tofu is simmered 5 min, and the recipe's step is EST016 heatingNotJudged in the menu's run, which the range start does not report (D11, S35); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-local-action.ozen | * | new golden: a project's action fry is judged by its name with the package's fry sections: the onion fried 1 s is EST013 shortHeating as at the range start, and the tofu fried 1 min is EST016 heatingNotJudged, which the range start does not report (D11)
- Changed output: tests/golden/estimates/not-judged-local-action.ozen | check.emit-definitions | new golden: a project's action fry is judged by its name with the package's fry sections: the onion fried 1 s is EST013 shortHeating as at the range start, and the tofu fried 1 min is EST016 heatingNotJudged, which the range start does not report (D11); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-local-action.ozen | check.emit-all | new golden: a project's action fry is judged by its name with the package's fry sections: the onion fried 1 s is EST013 shortHeating as at the range start, and the tofu fried 1 min is EST016 heatingNotJudged, which the range start does not report (D11); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-local-action.ozen | check.mask-bindings | new golden: a project's action fry is judged by its name with the package's fry sections: the onion fried 1 s is EST013 shortHeating as at the range start, and the tofu fried 1 min is EST016 heatingNotJudged, which the range start does not report (D11); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-local-action.ozen | check.mask-bindings-types | new golden: a project's action fry is judged by its name with the package's fry sections: the onion fried 1 s is EST013 shortHeating as at the range start, and the tofu fried 1 min is EST016 heatingNotJudged, which the range start does not report (D11); the definitions also list EST016 heatingNotJudged
- Changed output: tests/golden/estimates/not-judged-local-action.ozen | check.mask-golden-json | new golden: a project's action fry is judged by its name with the package's fry sections: the onion fried 1 s is EST013 shortHeating as at the range start, and the tofu fried 1 min is EST016 heatingNotJudged, which the range start does not report (D11); the definitions also list EST016 heatingNotJudged

---

## 10. Risks

- **R1. A copy of a food differs from the live one**: the record holds a copy taken at the call, while a request read
  the live food at the analysis' stage for some members (§3.1, P1-2). `G-EB-SAME-P1` and the pins find a difference;
  where one exists, the record keeps the fact the model read instead of the copy.
- **R2. The records cost**: a record per call of an action with a food, with copies of its leaves and with the
  estimates off too, where the range start made requests only for some calls. `G-CORE-SPEED` (1.5 times `v0.9.0`'s)
  and `G-CORE-OOM` (each new allocation failed in turn, a longer CI job) bound it; if it fails, D6's
  alternative B (records only for the calls with a time, `until:`, `waits`, a combine or a plate) is the fallback,
  written in §2 with its reason.
- **R3. Many outputs gain an info**: D11's scope adds `EST016` to about 336 inputs (§3), most for dashi.
  The lines of §9 are `info-only` by path, which refuses any other change; the samples are read in §8.
- **R4. No source for a meat**: plans 5, 7 and 8 found few guides with times; R8.7 expects `provisional`. A provisional
  value still closes N8-7's silence, and its search is recorded; §8 asks for a reading of the values.
- **R5. Plan E changed the same code**: E's L8 would have changed the `temp` of a heated liquid, which the parts'
  `hot` and `cold` read, and E could change `core/src/state.c` and `core/src/estimate*.c` (I8-2). P0-1 took §3 again
  at the range start: E did not carry out L8 and changed these files only for its limits (D5); the pins of P1-1 are
  measured on E's result.
- **R6. The estimates' version at `v0.9.0`**: plan A's `G-REPO-EST-VERSION` (A's D14) wants a greater version at a
  release commit whose estimates' definitions differ from the previous tag's, and plan G removes data of the package.
  The owner's X1 (2026-12-17) settles it: plan G raises the estimates to `0.5.0` (G's D20), `v0.9.0` carries `0.5.0`
  (B2's D2), and this plan's D2 gives `0.6.0`, not Q7's `0.5.0`, so that no version is given twice. P0-1 reads the
  version at `v0.9.0` and writes it in §3 (not in §9's range start line, which holds the SHA alone); if it is not
  `0.5.0`, D2 takes the next minor of the version found, and §1, §4 (S56), §5.3 and P3-3 are corrected with it.
  P0-1 read `0.5.0` (D2, §3).
- **R7. A pin cannot be written**: a line of a request function that only an allocation's failure or a limit reaches;
  `G-EB-PINS` leaves out the allocation's failure, and a line a limit reaches is pinned by a golden at the limit, as
  `tests/golden/limits` does.
