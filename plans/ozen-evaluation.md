# The evaluation and the summary of the campaign: the counts of each plan's end, the gates the campaign left short, and the record of what it leaves (plan 6)

- Written: 2026-12-15
- Source: the review `ozen-structure-redesign.md` (outside the repository): revision 7 (R7.1, the row of plan 6;
  R7.2's 9, plan 6's goals read tools outside the repository and leave with this file; R7.3's P56-Q8 and P56-Q9;
  W1 and W5). Its trials for plans 5 and 6 are cited as "review plan56" (`trials/campaign-r7/plan56.md`, §4's rows 6-1
  to 6-8, with the outputs of the evaluation tools in `plan56-evidence/`); the counts each plan's end wrote are cited
  as "the evaluation's record" (`trials/campaign-r7/evaluation.md`, written by `trials/campaign-r7/eval.sh`); the
  defects the campaign found outside each plan's scope as "findings" (`trials/campaign-r7/findings.md`), and the
  inventory of the core's limits as "the limits inventory" (`trials/campaign-r7/limits-inventory.md`). The probes
  written for this plan are cited as "probe `p6now/NAME`", kept in a scratch folder, not in the repository. What earlier
  plans sent here: plan 4's §1, D5, M7 and L9 (the members of a `type` in the definitions, a field written twice, a word
  for a trait; `fcd5d98d:plans/ozen-dish-type.md`), plan 5's D5, D12, D14, D15 and R5 (the lid, evaporation, the
  package's names that the language sees, the time of `G-CORE-OOM`; `df4497c2:plans/ozen-estimates-models.md`), and
  the findings of C2's P6 (the wording of `TYP036`) and of plan 4's P5 (the code of `docs/concept.md`'s check).
- Repository: `atsuki-seo/Ozen`, on `main`, after plan 5 (`plans/README.md`, `ozen-estimates-models.md`, range end
  `df4497c2`; the file moved to the index at `c6ec49a7`) and the release `0.6.0` (the tag `v0.6.0` at `054c8e89`, the
  range start of this plan). Plan 6 is the last link of the campaign's chain; no release follows it in the campaign.
- Rules: `.rulesync/rules/overview.md` (language, layers, "every new check runs at a gate", plans, publishing),
  `docs/gates.md` (goals, tiers, the comparison of outputs), `scripts/japanese-allowed.txt` (`G-DOCS-ENGLISH`). The
  standing goals of the earlier plans are prerequisites and are not redefined here.

## 0. How to read this plan

- This plan changes the program's outputs only by its two fixes of safety holes (D19, D20) and the audit's fixes of
  D19's check (D21): every output that differs between the range start and `HEAD` is a `- Changed output:` line of §9
  with its reason, and nothing else differs (`G-EV-SAME`); no file of `core/` but `core/src/defcheck.c`,
  `core/src/sema.c`, `core/README.md` and the three files of D21 (`core/src/ctx.h`, `core/src/ctx.c`,
  `core/src/levels.c`), and no file of `cli/`, `stdlib/`, `estimates/`, `schemas/`, `bindings/`, `renderers/`,
  `phrases/`, `samples/` or `VERSION` changes (`G-EV-SURFACE`). The rest of the plan changes the gates, their lists
  and the documents they read, and records.
- It has four parts. **The subtractions** (Phase 1) remove what the campaign left behind and no reader needs: the two
  files of exceptions keyed to the campaign's plans and the table of plan labels that nothing reads (D6). **The fixes**
  (Phase 2) close the two safety holes that C2 sent to plans 2 and 3 and that still reproduce: an allergen kind that
  `AllergenKind` does not have is `TYP013` (D19), and a food of a bound list used elsewhere, or a bound list used twice,
  is `LIN001` (D20). **The gates** (Phase 3) close four gaps the campaign found in the gates and rules (D7 to D10).
  **The evaluation** (Phase 4) runs the evaluation tools on each plan's end with the language and the estimates counted
  apart, and writes the counts in §9 (D11 to D14). Phase 5 records what the campaign leaves for the next review (D15 to
  D17), audits and ends.
- The rule for what is fixed and what is recorded is D5: a gap in a gate or a broken rule of the repository is fixed
  here, with the gate that holds it; a hole of safety or of the ledger that an earlier plan was sent and did not close is
  fixed here, with its goldens; another change of the language or of the estimates' models, a choice of where the layers
  stop, and a design without a gate are recorded in §4.6 for the next review.
- The evaluation tools stay outside the repository (P56-Q8). The commands that run them name their folder `$EVAL`, the
  campaign's evaluation folder outside the repository, set by whoever runs the plan (D14). Their counts are lines of
  §9 (R7.1: "the counts' trend stays in §9").
- Each task ends in a command whose result decides it. The goals `G-EV-*` (§5) check only what the plan reaches; none
  of them counts decisions or lines of this file but `G-EV-EVAL`, which reruns the tools and compares their lines with
  §9's. They run by hand and leave with this file (R7.2's 9). A rule that outlives the plan is a row of `ci/goals.tsv`
  (§5.1).
- §2's decisions were settled by the review (revision 7: R7.1, R7.2, W1, W5, P56-Q8, P56-Q9 and P56-Q10, all taken as
  recommended by the owner on 2026-12-12), or, where the review left them to the start of the plan (W8), decided here
  by recommendation in the campaign at the range start, with no individual confirmation: every decision was decided by
  recommendation in the campaign at once. None is left open.
- Facts of the range start changed three items of the review: the campaign's evaluation ran `ozen-mutate2.py` only, at
  each plan's end, without the split of the language and the estimates that R7.1 asked for and without
  `ozen-mutate3.py`, so this plan runs both on the six revisions again (D11); two defects that C2 sent to plans 2 and 3
  as safety holes still reproduce at the range start (`Allergen<wheet>`, an ingredient of a bound list used twice;
  §3), so this plan fixes them (D5, D19, D20, decided by the coordinator of the campaign on 2026-12-15); and the two files of exceptions are empty
  and keyed to plans that ended or end here, so D6 removes them with their readers.
- Two independent audits (31 findings on the draft, 29 taken; 16 on the fixes of D19 and D20, all taken; §5.3, end) shaped
  D6, D7, D10, D12, D14, D19, D20, the end's conditions and S36 to S40 and S41 on. The audit of P5-3 (11 findings, 9
  taken, 2 answered; §5.3, end) found three more holes in the checks of a parent trait's argument, which D21 fixes
  (S61 to S69), and the change the gate P2-3 made to `G-CORE-LIMIT-PAIRS` without an S item (S70).
- A mutation check is kept as a self-test case, or as one line of the commit message when it breaks the
  implementation. §9 holds only the range start, the phase gates, the changed outputs, the evaluation's lines and the
  end.
- Words: a **revision** is one of the commits of §4.3's list; a **mutant** is one rewrite of one line of a sample that
  the evaluation tools make; a mutant's **class** is the first of the classes of §4.3 whose codes its added
  diagnostics hold; the **plain**, **off**, **declared** and **amounts** tables are the four tables of §4.3. A
  **std check** is a `check CODE NAME:` line of `stdlib/`. A **trait argument** is a value in the angle brackets of a
  parent trait (`wheat` in `Allergen<wheat>`); a **bound list** is a list bound by `let` (`let both = [diced, pork]`)
  and used later by its name.

---

## 1. Goal and scope

**Goal.** The campaign's numbers are measured the same way on every plan's end, with the language and the estimates
counted apart, and the conclusion is written where the next review reads it. The gates the campaign found short are
made whole, the two safety holes that earlier plans were sent and left open are closed, what the campaign left behind
is removed, and what it did not do is recorded with its reason. The program's outputs change only by those two fixes
and the audit's fixes of the first (D21).

### In scope

The row of plan 6 in R7.1 (the evaluation at each plan's end, the language and the estimates counted apart, the
summary), the items 6-1 to 6-5 of review plan56, and what the campaign sent here, by name:

- **An allergen kind that `AllergenKind` does not have** (C2's P3-5, sent to plan 2): `Allergen<wheet>` and every trait
  argument outside its parameter's enum are `TYP013`, as a diner's allergy already is (D19).
- **A bound list's foods used twice** (C2's P3-3, sent to plan 3): a food of a bound list used elsewhere before the
  list, and a bound list used twice, are `LIN001` (D20).
- **The exceptions keyed to plans**: `scripts/layer-exceptions.txt` (`P6`) and `scripts/estimates-separate-exceptions.txt`
  (`C2`) leave with their parsing and cases; `scripts/plan-labels.tsv`, read by nothing, leaves (D6).
- **`G-STD-LISTS` the other way** (findings, plan 4's P3-4): every definition of the std of a listed kind is listed
  (D7).
- **The language of `spec/sources/search-log.yaml`** (findings, plan 5's P4-1): its `reason` lines in English, held by
  `G-STD-SOURCES`; the overview names the search log's queries and titles among the exceptions (D8).
- **The code of a std check in the documents** (plan 4's P5): `docs/concept.md`'s `TYP901 tooManyCooks` is the std's
  `SCH101`, held by a row of `G-DOCS-REFERENCE` (D9).
- **The time of `G-CORE-OOM`** (findings, plan 5's R5): the golden inputs run in parallel processes, in two CI jobs
  of halves outside the linux job (D10).
- **The evaluation** (6-2 to 6-5, W5, P56-Q9): the split with `--estimates off`, the infos, `ozen-mutate3.py`, the
  amounts, the pairs across revisions, on the six revisions and the range end (D11 to D14).
- **The record**: the readability candidates as rows of `plans/ozen-authoring-support.md` (D15); the rest in §4.6, the
  index line and the review (D16, D17).

### Out of scope (why)

- **Another change of the language or of the estimates' models** (D5): the silent drops and the field written twice
  (D16), the lid and evaporation (plan 5's D14 and D15), hiding the package's names (plan 5's D12),
  the models plan 5 did not plan. They are rows of §4.6.
- **The members of a `type` in the definitions, the wording of `TYP036`, a word for a trait**: changes of the
  outputs; rows of `plans/ozen-authoring-support.md` (D15).
- **The include path of `core/src`** (findings, v0.4.0): the command includes the core's internal headers
  (`ozni.h`, `emit.def`); narrowing the path is a change of the interface between the core and the command, recorded in
  §4.6 (D16). `G-CORE-HEADER-NAMES` already refuses the clash that broke the release.
- **The cost of the ledger** that slowed `G-CORE-OOM` (plan 3's volumes and leaves): D10 runs the inputs in parallel
  and leaves the ledger as it is; a profile of the ledger is a row of §4.6.
- **The human judgements** (6-6 to 6-8, W5, P56-Q10): out of the chain; this plan writes the judging sheet of the range
  end and hands it on (§8, D17).
- **Temperature mutations** (6-4): the samples write three temperatures (`chill` twice, `serve: chilled` once), too
  few for a table (D12).
- **A release, `VERSION`, `stdlib/`, `estimates/`, `schemas`, `bindings`**: unchanged; the chain ends with this plan
  (R7.0, D2), and the two fixes (with D21) ship with the next release, outside the campaign.
- **`spec/vocab`, `spec/coverage/concept-lists.yaml` and the other frozen files**: `G-VOCAB-FROZEN` keeps them.

---

## 2. Decisions

### D1. Where to work, commits and pushing [decided]

- **Decision:** on `main`, as `.rulesync/rules/overview.md` says. Each phase ends with a gate that runs
  `scripts/goals.sh --push-local`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads the CI runs of the push
  before the next phase. Expected outputs and the code that produces them are separate commits (`G-REPO-SEPARATION`);
  a new test fails at the parent of the commit that makes it pass (`G-REPO-RED-FIRST`). Phase 4 changes files outside
  the repository and §9 of this file only, so its gate's push runs `agents.yml` alone. (2026-12-15, settled by the
  repository's rules and R7.2's 5.)

### D2. Version and release [decided]

- **Decision:** `VERSION`, `stdlib/` (with `stdlib/package.ozen`), `estimates/` (with `estimates/package.ozen`),
  `schemas` and `bindings` do not change (`G-EV-SURFACE`), and the plan publishes no release. (2026-12-12, R7.1: the
  row of plan 6 has no version, and R7.0's chain ends with it; decided by recommendation in the campaign, 2026-12-15:
  the two fixes (D19, D20) turn inputs that passed into errors, which the next release, outside the campaign, carries
  with its version; the plan does not raise `VERSION` on `main` before that release.)

### D3. Goal prefix, range start, the comparison and the form of the goals [decided]

- **Decision:** the goals are `G-EV-*` (R7.1); the range start is the `HEAD` just before the commit that starts this
  plan, recorded in §9. `G-EV-SAME` compares the range start's build on the inputs of a worktree of the range start
  with `HEAD`'s build on `HEAD`'s inputs, over `tests/golden`, `samples` and `renderers/test/inputs`
  (`scripts/compare-outputs.py --base-inputs`), with the `- Changed output:` lines of §9 as its `--changed` file, as
  plan 5's `G-EM-SAME` did. `G-EV-SURFACE` wants no change in the folders of the program but the two files of the
  fixes (`core/src/defcheck.c`, `core/src/sema.c`) and `core/README.md`; `tests/golden/` is not in it, since the fixes
  add goldens and change expected outputs, which `G-EV-SAME` reads. `G-EV-TIME` times the range start on its own inputs, as plan 5's
  `G-EM-TIME` did. The plan's goals are the commands of §5, run by hand at the tasks and the phase gates; none is a row
  of `ci/goals.tsv`, and they leave with this file, since they read `plans/` (`G-REPO-NO-PLAN-DEPS`) and tools outside
  the repository (R7.2's 9). The rules this plan leaves are rows of standing goals (§5.1). (Decided by recommendation
  in the campaign, 2026-12-15; reason: the form of plan 5's D3, which ran green through five gates; the two fixes are
  the only outputs the plan means to change, so they are the only allowed lines, and a fix that spills into another
  output shows as a difference.)

### D4. Order of the stages [decided]

- **Decision:** the subtractions (Phase 1: D6) → the fixes of the two safety holes (Phase 2: D19, D20) → the gates
  (Phase 3: D7 to D10) → the evaluation (Phase 4: D11 to D14, outside the repository and §9) → the record, the audit
  and the end (Phase 5: D15 to D17). Each phase ends at a gate (D1). The goldens of a fix are red between the commit of
  its expected outputs and the commit of its implementation, as `G-REPO-SEPARATION` and `G-REPO-RED-FIRST` require. A
  new golden that is green when added (it pins a behaviour the fix keeps) is added in a commit of its own, apart from
  the red ones, and that commit's SHA gets its line in `scripts/red-first-exceptions.txt`, with its reason, in a later
  commit: `scripts/check-red-first.sh` excepts whole commits, so a green golden in the red commit would except the red
  ones too. (Decided by
  recommendation in the campaign, 2026-12-15, the order of the fixes by the coordinator of the campaign; reason:
  subtract before adding; the fixes change the language, so they come before the evaluation, which then measures the
  campaign's end with them, and before the gates, whose checks read no output the fixes change; the record and the
  audit come last because they read every earlier result.)

### D5. What plan 6 fixes and what it records [decided]

- **Decision:** an item sent here is **fixed** when it is a gap in a gate or a broken rule of the repository and can be
  closed without changing an output: it gets the gate that holds it (D6 to D10). It is also **fixed** when it is a hole
  of safety or of the ledger that the campaign sent to an earlier plan and that still reproduces: it gets its goldens,
  and its changed outputs are lines of §9 (D19, D20). It is **recorded** otherwise, when closing it would change the
  language's or the estimates' outputs, needs a choice of where the layers stop, or has no gate that could hold it: the
  readability items become rows of `plans/ozen-authoring-support.md` (D15), the rest rows of §4.6 (D16). (2026-12-12,
  R7.1: plan 6 is the evaluation and the summary, with no version; decided by the coordinator of the campaign,
  2026-12-15, as a recommendation that can be overturned: C2 sent the two holes to plans 2 and 3 on the premise that
  those plans would close them, and both reproduce at the range start (§3); an allergen that a typing error drops is a
  matter of food safety, which the campaign does not leave to a later review; the other language changes keep the
  brief "what is fixed gets a gate, the rest is recorded", since R7.0's chain publishes no release after this plan.)

### D6. Remove the exceptions keyed to plans and the unread label table [decided]

- **Decision:** `scripts/check-layers.py` loses `PLANS`, the option `--exceptions` and the counts `excepted` and
  `stale`; its last line is `layers: N files, M edges, 0 findings, 0 malformed` (`malformed` stays: it counts the
  faults of `scripts/layers.txt` and the `ask:` lines too, `scripts/check-layers.py:101`–`:137`, `:253`); `scripts/layer-exceptions.txt` leaves, and
  the cases of `scripts/test-check-layers.sh` that write it become cases of a finding that fails (their stray file is
  named `old-exceptions.txt`, so no tracked file names the removed one). In the same way
  `scripts/check-estimates-separate.py` loses `PLANS` and its file argument; its last line is `separate: N files, 0 found`,
  and each line it refuses is `found: PATH: TEXT`; `scripts/estimates-separate-exceptions.txt` leaves with its cases. The rows of `G-CORE-LAYERS` and
  `G-CORE-ESTIMATES-SEPARATE` in `ci/goals.tsv` take the new lines; the sentences of `docs/gates.md:93` and
  `core/README.md:36` that name the file go. `scripts/plan-labels.tsv` and its line of `scripts/japanese-allowed.txt`
  leave. (Decided by recommendation in the campaign, 2026-12-15; reason: both files hold only their header (§3); the
  layer file accepts the mark `P6` only, which this plan would have to refuse at its end as plan 5 refused `P5` (plan 5's
  D20), and the separate file accepts `C2` only, a plan that ended at `17a1a06d`; a file of exceptions that no plan may
  use is a parser and nine cases kept for nothing. A later plan that needs a temporary exception adds a mechanism for its
  own range. `scripts/plan-labels.tsv` lost its readers (`check-plan-tests.sh`, `check-rewrite-equivalence.py`,
  `check-lists-copy.py`) before the campaign; no tracked file but the allow list names it.)

### D7. `G-STD-LISTS` the other way [decided]

- **Decision:** `tools/stdcheck/lists.py` gains a mode `--unlisted LISTS... DEFINITIONS` that reads every definition of
  a module whose name starts with `std.` whose kind a list entry can name (`dimension`, `unit`, `axis`, `ingredient`, `alias`,
  `action`, `kind`, `vessel`, `dirt`, `rule`, `trait`, a trait that is a capability counted as `capability`) and
  prints `unlisted: N definitions, 0 unlisted`, or one line `unlisted: KIND NAME` for each definition that no entry of
  the given lists names. A new row of `G-STD-LISTS` runs it on `spec/coverage/concept-lists.yaml` and
  `spec/coverage/std-lists.yaml`. The kinds no entry can name (`enum`, `type`, `property`, `source`) are not read. The
  eight definitions unlisted at the range start (§3) become entries of `spec/coverage/std-lists.yaml`, with their values
  where the kind has one; `concept-lists.yaml` does not change. (Decided by recommendation in the campaign,
  2026-12-15; reason: plan 4 left `trait Dish` in the std for a while and `G-STD-LISTS` passed, because it reads the
  lists against the std and not the std against the lists (findings); the lists are the record of what the std holds,
  so a definition outside them is unrecorded; `concept-lists.yaml` is frozen (`G-VOCAB-FROZEN`), so the new entries go
  to the std's own list, as plans 2 to 4 did.)

### D8. The language of the search log [decided]

- **Decision:** the 41 `reason` lines of `spec/sources/search-log.yaml` are written in English, with the same facts;
  the `queries` (what was typed into a search) and the `consulted` entries (the sources read, by their titles) stay as
  written. `tools/stdcheck/sources.py` refuses a `reason` holding a Hiragana, Katakana or CJK character, with a case of
  `scripts/test-stdcheck.sh`, so `G-STD-SOURCES` holds the rule for the searches to come. The overview's Language
  exceptions gain one item: the queries and the consulted titles of `spec/sources/search-log.yaml` and the quotes of
  sources (`stdlib/sources.ozen`, `spec/vocab/sources.yaml`) are kept as written. The other kinds of
  `scripts/japanese-allowed.txt` (test data, checker literals, plan records, a Japanese example) are not named as
  exceptions of the overview, since they are Japanese text inside English files that the overview already covers by
  its purpose; `spec/README.md`'s paragraph on the search log gains one sentence: a `reason` is written in English.
  (Decided by recommendation in the campaign, 2026-12-15; reason: the overview says committed files are English and
  lists four exceptions, while `scripts/japanese-allowed.txt` allows the search log as `source-quote` (findings); a
  query or a title is a record of what was searched and read, like a quote, and translating it would lose what was
  typed, but a `reason` is the writer's prose; the check is where the next search is written, not in a review.)

### D9. The code of a std check in the documents [decided]

- **Decision:** `docs/concept.md:571` writes the std's `check SCH101 tooManyCooks`. `scripts/rules_docs.py` gains a
  mode `std-check-codes`: for each line `check CODE NAME:` of `docs/concept.md`, `reference/*.md`, the README files and
  `site/index.html` whose `NAME` is the name of a std check, `CODE` is that check's code, and whose `CODE` is a std check's code,
  `NAME` is that check's name; it prints `std-check-codes: N
  checks, 0 failed`. A new row of `G-DOCS-REFERENCE` runs it. A check whose name no std check has (a project's own,
  `OZN901 portion`) is not read. (Decided by recommendation in the campaign, 2026-12-15; reason: the example was older
  than the std's code (plan 4's P5); the std has one check at the range start, but `G-DOCS-EXAMPLES` does not run
  `docs/concept.md`'s blocks, so only a text check holds the code; reading the std's text keeps it beside the other
  rows of `scripts/rules_docs.py`.)

### D10. The time of `G-CORE-OOM` [decided]

- **Decision:** `scripts/rules_core.py oom` runs `build/core-gcc-debug-san/ozen_oom_test` in parallel processes: as
  many as `OZEN_OOM_JOBS` says, or else one per CPU the process may use (`len(os.sched_getaffinity(0))`, which reads
  the container's limit where `os.cpu_count()` does not), at least 1 and at most the number of inputs, each on its share of the golden inputs in a
  fixed order; it sums the files and points of their lines and fails when any process fails or the files run are not
  every input. The goal's last line stays `oom: N checks, 0 failed`, and every input is still run at every allocation.
  The linux job of the CI takes at most 30 minutes at the last gate (`G-EV-CI-TIME`). (Decided by recommendation in
  the campaign, 2026-12-15; reason: the job took 49 minutes at plan 5's end, 41.5 of them in `G-CORE-OOM`, against a
  limit of 90 (§3); running the inputs in parallel keeps every point of the check, where sampling points would weaken
  it, and needs no new job in `ci.yml`; the runner of a public repository has 4 CPUs (to confirm, §3.1), so the goal
  falls to about 11 minutes. If the runner has fewer, the goal moves to a job of its own in `ci/jobs.txt` and
  `ci.yml` (§3.1).)
  Changed after P3-4's push (decided by recommendation, 2026-12-15; reason: in run 49509576194 the parallel goal still
  took about 29 of the linux job's 40 minutes, §3.1): `G-CORE-OOM` leaves the linux job for the push-class jobs
  `oom-1` and `oom-2` of `ci.yml`, which build only `core-gcc-debug-san` and run the goal on `OZEN_OOM_SHARD=1/2` and
  `2/2`: the sorted inputs split round robin into N shards, of which the K-th runs, so the two jobs run every input
  once. `G-REPO-WORKFLOWS` holds the jobs to the shards and to the goal's gates, and `scripts/goals.sh` passes a goal
  read from CI only when each of its jobs passed. `G-EV-CI-TIME` reads the longest of `linux`, `oom-1` and `oom-2`.

### D11. The evaluation: the split, the infos, the declared table, the revisions (6-2, 6-3) [decided]

- **Decision:** the campaign's `eval.sh` (outside the repository) runs, for one revision: `ozen-mutate2.py` as it
  is (the plain table); the same with `--estimates off` passed to every check (the off table); `ozen-mutate3.py` with
  the same build as before and after, `defined` and `full` (the declared table); and the amounts (D12). For each mutant
  it also counts whether its added infos differ between on and off (the column `infos`). It runs on the six revisions
  of the evaluation's record (v0.3.0 `7ec73d2a`, C2 `a51bfe06`, plan 2 `5b2ac2f7`, plan 3 `fb88e8d2`, plan 4
  `70b73ed6`, plan 5 `c6ec49a7`) and on the range end of this plan, and its lines go to §9 (S27). It also states the
  layer rule on the mutants: at every revision, every mutant's added errors are the same with the estimates on and off
  (S22). (2026-12-12, R7.1: "run the tools at each plan's end, count the language and the analysis apart, with a
  small change to the tools"; decided by recommendation in the campaign, 2026-12-15: the record holds the plain table
  only (§3), so the split and the declared table are made now on the same revisions, which `eval.sh` builds from their
  commits; one option passed through is the whole change of the split (probe `p6now/off`); `ozen-mutate3.py` runs at
  v0.3.0 and at the range start in 26 to 28 seconds (§3).)
- `ozen-mutate3.py`'s `defined` mode writes the computed type in place of a recipe's dish, so a dish's own checks do
  not run in the declared table at plan 4's end and later (§3, `dishLunch`'s `TYP041`). The mode is kept so that the
  table compares with review plan56's `317`; §4.6 records a mode that keeps the dish.

### D12. The amounts (6-4) [decided]

- **Decision:** a fourth kind of rewrite multiplies a written amount (a number with a unit of mass, volume or count
  that the samples write: `g`, `kg`, `ml`, `l`, `L`, `pcs`, `tbsp`, `tsp`, `gou`, `pinch`, `dash`; `L`, `gou`, `pinch`
  and `dash` are not in `ozen-mutate2.py`'s pattern of literals, `:29`, so the amounts have a pattern of their own) by `1/10`, `1/2`, `1.5` and `2`, one mutant each, in a table of its
  own (the amounts table) that the plain table does not include, at every revision. Times and lengths are not
  multiplied (the plain table's `number times 10` keeps them). No temperature rewrite is made. (Decided by
  recommendation in the campaign, 2026-12-15; reason: review plan56's 6-4 asks for the amounts after plan 2's `temp`;
  plans 3 and 4 made amounts a ledger and a share, which the plain table's `number times 10` catches in 8 of 91 mutants
  at the range start (§3), so the amounts show what the ledger does with a smaller change; a separate table keeps the
  plain table comparable with 473; the samples write three temperatures, too few for a table.)

### D13. Comparing revisions (P56-Q9) [decided]

- **Decision:** the revisions are compared in two ways: the share of each class among each kind of rewrite, per
  revision (the tables themselves); and the pairs: a mutant of two consecutive revisions with the same kind, the same
  line before and the same line after is a pair, and the evaluation counts the pairs, those whose class changed, those
  **newly caught** (no error before, an error after) and those **lost** (an error before, none after), one §9 line for
  each pair of revisions and table. (2026-12-12, P56-Q9: "the share of each kind; pairs where the line before and after
  are the same"; decided by recommendation in the campaign, 2026-12-15: plans 2 to 4 rewrote the samples, so the sets
  differ (473, 476, 508); a lost pair is the one count that says a plan made a check weaker.)

### D14. Where the evaluation lives and how its lines read [decided]

- **Decision:** the tools stay in the review's folder outside the repository (P56-Q8); the plan's commands name the
  campaign's evaluation folder `$EVAL` (it holds `eval.sh`, `evaluation.md` and `eval-out/`; the tools are
  `$EVAL/../../scripts/ozen-mutate2.py` and `ozen-mutate3.py`). `eval.sh` gains `--lines REV LABEL`, which prints the
  §9 lines of a revision in English, `--check PLAN`, which reruns every `- Evaluation:` line of the plan's §9 and
  compares (`G-EV-EVAL`), and `--sheet REV`, which copies the judging sheet of a revision to `eval-out/`. `--lines` and
  `--check` write nothing to `evaluation.md` or `eval-out/`; the repository is read from `$OZEN` (the working copy the
  command runs in), not from a path fixed in the script (`eval.sh:7`). A line is `- Evaluation: LABEL SHA8 | TABLE | total | names | dimension | state |
  consumption | range | safety | declaration | other | warnings | none | unread | infos` (thirteen counts), with `-`
  for a column a table does not have (`declaration` outside the declared table, `infos` outside the plain table);
  `unread` counts the mutants whose output the tool could not read (`ozen-mutate2.py:205` adds that column when there
  are any); a pair line is `- Evaluation pairs: LABEL1 -> LABEL2 | TABLE | pairs | changed | caught | lost`. The tools'
  Japanese output and `evaluation.md` stay as they are. (2026-12-12, P56-Q8: the tools stay outside; decided by
  recommendation in the campaign, 2026-12-15: a path under a home folder is a personal path, which a public repository
  does not publish; the lines are English because §9 is committed; a check that reruns the lines makes them
  reproducible, which a pasted table is not.)

### D15. The readability candidates [decided]

- **Decision:** `plans/ozen-authoring-support.md` gains, in English, three rows: in its section A (diagnostics that
  read well), C26, the message of `TYP036 checkCode` puts the code first while diagnostics are chosen by name (`--deny
  TYP901` is `NAM017`; C2's findings), and C27, the std has no word in either language for a trait, so a trait's name is shown as
  written (plan 4's L9); in its section C (looking things up before
  writing), C28, the definitions print a `type`'s fields and checks as `members: []` (plan 4's D5). C11
  (`--help`) gets an English note under the table that C2 did it; its row stays as written. (Decided by recommendation in the campaign, 2026-12-15; reason: each is a change of
  an output's wording or form, which D5 records; the list already holds the candidates of diagnostics' wording (C1 to
  C7) and of looking definitions up (C11 to C14), so the rows join them rather than a new list; the overview allows English rows in it.)

### D16. The record of what the campaign leaves [decided]

- **Decision:** §4.6 lists every item sent to plan 6, or found by the campaign outside a plan's scope and still open
  at the range start, with its verdict (fixed here, a row of the authoring list, or left for the next review), its
  reason and where it was found; the safety holes first. The index line of this plan in `plans/README.md` says that
  §4.6 holds them, and Phase 5 sends the same list to the review outside the repository. No new file of candidates is
  made. (Decided by recommendation in the campaign, 2026-12-15; reason: the next review reads the index and the ended
  plans at their range ends, as the campaign read plans 1 to 5; a second list in `plans/` would be one more file to keep
  in step.)
- The two safety holes (`Allergen<wheet>`; a food of a bound list used twice) are fixed here (D19, D20) and are rows
  of §4.6 marked so. A field written twice stays a row (L5), with the note that it may be a field of safety (`liquid`,
  `serve`, or a trait argument written twice). (Decided by the coordinator of the campaign, 2026-12-15, D5.)

### D17. The human judgements (6-6 to 6-8) [decided]

- **Decision:** out of the chain. At the range end, `eval.sh` writes the judging sheet of the plain table
  (`judge-sheet.tsv`, the mutants shuffled, without their classes; `judge-key.tsv` apart) to `$EVAL/eval-out/`, and §8
  hands it on with the two other judgements (a dish's specification written from the dish, recipes from outside).
  (2026-12-12, W5 and P56-Q10: "outside the chain; make the sheet each time"; decided by recommendation in the
  campaign, 2026-12-15: only the range end's sheet, since the earlier ones are of samples that no longer exist.)

### D18. The end [decided]

- **Decision:** the last commit writes §9's end, moves this file to a line of `plans/README.md` (its "What it did"
  names §4.6) and removes the overview item, with `scripts/rulesync.sh generate`; the goals `G-EV-*` leave with the
  file and none becomes a row (R7.2's 9); the standing goals of §5.1 stay. (2026-12-12, R7.2's 9; settled by the
  overview's Plans.)

### D19. A parent trait's argument outside its parameter's enum [decided]

- **Decision:** the arguments of a parent trait that declares parameters (`Allergen<…>` after `ingredient Bar : Food,`,
  and a project's `trait Tinted<c: Color>` after a parent list) are read from the parsed arguments, not from the text
  between the brackets: one argument, bare (`Allergen<wheat>`) or named by the parameter (`Allergen<kind: wheat>`), per
  parameter. An argument whose parameter's type is an enum and that is not a value of that enum is `TYP013 axisValue`
  at the argument, with the enum's name and the value as written (`["AllergenKind", "wheet"]`; `["Color", "blue"]`);
  a value of another enum (`Allergen<red>`) and an argument that is not one name (`Allergen<wheat | milk>`, the text as
  written) are the same `TYP013`. An argument beyond the parameters (`Allergen<wheat, milk>`) or named by no parameter
  (`Allergen<knd: wheat>`) is `NAM013 unknownArgument` with the trait and the argument (`["Allergen", "milk"]`). The
  allergen a food carries is the checked value, read from the parsed argument (`allergen_written` in
  `core/src/sema.c`); a food whose argument is refused carries no allergen from it (`Allergen<wheat, milk>` carries
  `wheat`, whose argument is not refused), and a mixture inherits the trait as `Allergen<KIND>`.
  `ozni_sema_allergen_kind` keeps its signature and reads only the texts the core writes itself (`Allergen<KIND>`,
  `allergicPerson(KIND)`): its declaration in `core/src/sema_int.h` and its caller in `core/src/plan.c` are outside
  `G-EV-SURFACE`. The check runs in `parents` of `core/src/defcheck.c`, once per
  declaration, in the declaring module, with the estimates on and off. An argument whose parameter's type is not an
  enum (a quantity, `trait Warmed<t: Temperature>`; an axis is not a parameter's type, `TYP029`) is not checked here,
  as at the range start; a capability's modes (`HeatSource<stovetop>`)
  are not arguments of a declared parameter and are not read. A trait written in a type's requirement (`dish NoWheat {
  food: Allergen<wheet> }`, where the argument is not read at all) is not a parent and stays as at the range start
  (§4.6, L16). No code is added. (Decided by recommendation in the campaign, 2026-12-15; reason: a diner's
  `allergies: [wheet]` is already `TYP013 ["AllergenKind", "wheet"]` (probe `p6now/dal`), so the same misspelt kind on
  the food's side gets the same code and arguments; `docs/concept.md:620` already says "a value that is not a value of
  the parameter's enum is `TYP013`"; plan 2 decided that the argument of `Allergen` is written in angle brackets
  (`TYP035` for a trait without parameters, `SYN018` for parentheses) but left the value unchecked; reading the text
  between the brackets lets `Allergen<kind: wheat>`, `Allergen< wheat >`, `Allergen<wheat, milk>` and `Allergen<wheat
  | milk>` pass as unknown kinds (the second audit's probes), so the check reads what the parser read; `NAM013` is what
  an action's call gives for an argument it has no parameter for (`lid: covered`); a new code would split one rule in
  two.)
- A dependency's `TYP013` is shown as every non-`SAF` diagnostic of a dependency is (`core/src/levels.c`, about
  `:355`: a project sees a dependency's `SAF` errors only); the package's own check shows it, and `--allow axisValue`
  hides it as it hides a diner's. Both are rows of §4.6 (L17), not changes of this plan. (Decided by recommendation in
  the campaign, 2026-12-15; reason: changing what a project sees of a dependency is a rule of the levels for every
  code, which `G-EV-SURFACE` keeps out of this plan.) The audit of P5-3 found that this let `--allow axisValue` serve
  a diner allergic to wheat a food of `Allergen<wheet>` with no diagnostic, which `docs/concept.md` ("The `Hazard` and
  `Allergen` rules cannot be relaxed by settings") does not allow; D21 keeps the severity of the checks of `Allergen`'s
  argument, and shows a dependency's, without changing the rule of the levels for other codes.
- The goldens `limits/internal-allergens-exact`, `-over` and `-twice` write `Allergen<k1>` to `Allergen<k17>` (67
  arguments) to reach the limit of 16 allergens (`core/src/limits.def:12`); they become `TYP013` and are lines of §9.
  With nine values in `AllergenKind`, no correct input reaches the limit; L3 records it.
  At the gate P2-3, `G-CORE-LIMIT-PAIRS` refused the pair, whose `-over` golden no longer gives `MAC005`. A
  project cannot widen the std's enum (an `enum AllergenKind` of its own does not change the parameter of the std's
  `trait Allergen`, which is reserved), so the check gained `scripts/limit-bounds.txt`: a row that a std enum bounds
  has no pair of goldens, and the check wants the enum (`AllergenKind`, nine values) to have no more values than the
  limit (16). The three goldens stay as goldens of `TYP013`.

### D20. A bound list's foods are used when the list is [decided]

- **Decision:** when a bound list is used by its name as an argument (`combine(both)`, `mix(both)`, `both |>
  combine`, and every action whose parameter takes a list, all through the list parameter of `core/src/sema.c:4407`
  to `:4437`), each of its foods is used then, through `consume` with a position: the list's argument. A food already
  used (before the list, `fry(pork, 5 min)`, or by an earlier use of the same list) is `LIN001 doubleUse` at the list's
  argument, with the food's text where the list was bound (`["pork"]`): the value of a list bound by `let` keeps the
  node of each item of its list literal, and a list bound from another name (`let same = both`) keeps the nodes it
  came with; a food whose item node is not known (a list an action made) is named by the list's argument text. The
  use stops at the first food already used, so one use gives at most one `LIN001`. A food reported when the list was
  bound (`report_ended_items`, `:1668`) is not reported again at the list's use. A portion of a food in a list used
  by its name is counted as `consume` counts portions, so a portion beyond what is left is `LIN002 insufficient` at the
  list's argument, with the item's text, the amount and what is left, as a list written in the argument gives it.
  The result of a list parameter is the mixture the list makes (`:4437`), and it is not itself used at that call:
  `consume` is not called on a parameter whose list was taken (`litems[k]` set, `:4519`), which removes the false
  `LIN001` of a mixture used later (`combine(both)` then `simmer(stew, 10 min)`, `LIN001 ["stew"]` at the range start)
  and lets a raw food that only a bound list combines be judged (`SAF001`), as a list written in the argument is. A
  food used after the list keeps its `LIN001` at the later use, and a list written in the argument keeps its checks,
  as at the range start. (Decided by recommendation in the campaign, 2026-12-15; reason: `combine` takes the list's
  foods with no position when the list comes by a name (`core/src/sema.c:1862`, `item_node` is 0), and `consume`
  returns without a diagnostic when it has no position (`:1656`), so the second use is dropped in silence; giving the
  use the list's argument as its position is the smallest change that reports it, and it reports a list used twice
  (probe `p6now/f1d`); the second audit found that the same path marks the mixture used (`:4519`), so a correct recipe
  gets `LIN001` and a raw food escapes `SAF001`, which the same fix closes; the fix is in `core/src/sema.c`, where
  `consume` and `combine` live, not in `core/src/ledger.c`, whose functions (`scripts/ledger-functions.txt`) do not
  decide a double use.)

### D21. What the audit of P5-3 fixed in the checks of a parent trait's argument [decided]

- **Decision:** three holes the audit of P5-3 found in D19's check, each fixed with its goldens first (§6, P5-3):
  - **A trait written without its arguments** (H1): a parent of an ingredient or a trait, and a part's `traits:`, that
    names a trait declaring parameters and gives no argument for one of them (`ingredient Bar : Grain, Allergen`,
    `trait Gluten : Allergen`, `traits: Allergen`, a project's `Tinted`; also `Allergen<knd: wheat>`, whose `kind` is
    not given) is `NAM012 arity` at the trait's name, with the trait and the parameter (`["Allergen", "kind"]`), and
    the food carries no allergen from it. A parent written with parentheses (`Allergen(wheat)`) keeps its `SYN018`
    alone, and a parent of a `kind`, `vessel` or `dirt` (the std's `dirt allergen : Allergen`) is not checked. A
    trait's parameter takes no default (the parser refuses one), so every parameter needs an argument.
  - **An allergen of a trait's parent** (H2): the allergens of a food are read from its declaration's `Allergen<…>`
    parents and from those of every trait it names, to the depth of the other walks of a trait's parents
    (`typeDepth`; a cycle of traits stops at `MAC005`, as `ozni_sema_decl_has_trait` does), in `decl_allergens` of
    `core/src/sema.c`, which the food's own allergens, a mixture's inherited traits and a food's `contains:` read.
  - **The severity of `Allergen`'s checks** (H3): the `TYP013`, `NAM012` and `NAM013` of the argument of the std's
    `Allergen` carry the mark `fixed` (a field of `ozni_diag` in `core/src/ctx.h`, set to false in `core/src/ctx.c`
    and to true by `core/src/defcheck.c`), and `core/src/levels.c` treats a fixed diagnostic as one of `SAF`: no
    annotation, flag, category or option lowers or hides it, the one that tries is `SAF002 fixedSeverity`, and a
    dependency's is shown to the project, as its `SAF` errors are. A project's own trait's arguments (`Tinted<blue>`)
    keep the levels of every code. A diner's `allergies: [wheet]` (the `TYP013` of the check of a type's field) is not
    marked and stays in L17.

  `G-EV-SURFACE` excepts `core/src/ctx.h`, `core/src/ctx.c` and `core/src/levels.c` beside `core/src/defcheck.c` and
  `core/src/sema.c`. No diagnostic code and no phrase is added. (Decided by recommendation in the campaign at P5-3,
  2026-12-15; reason: each hole let a food of an allergen reach a diner allergic to it with no diagnostic (the audit's
  probes: `ingredient Bar : Grain, Allergen`, `trait Gluten : Allergen<wheat>`, `Allergen<wheet> @allow(axisValue)`);
  `NAM012` is what a call gives for a missing argument (`reference/language.md`: "A missing or extra argument is
  `arity`"); a trait's `Hazard` already reaches the food through a trait's parent (`ozni_sema_decl_has_trait`), so an
  allergen does the same; the levels fix the severity of the category `SAF`, and the checks of `Allergen`'s argument
  are not of `SAF` (D19 kept `TYP013`), so a mark on the diagnostic is the way to fix their severity without changing
  a code; a mark that only the core sets changes no other code's level, which D19 kept out of this plan.)

---

## 3. Facts (2026-12-15, at the range start)

- The range start is `054c8e89` (§9): the bump of 0.6.0 and the tag `v0.6.0`, after plan 5 ended (`df4497c2`, the
  file moved at `c6ec49a7`). `VERSION` and the std are `0.6.0`, the estimates `0.2.0`. At writing, the release
  `v0.6.0` was not yet published (its run was in progress); P0-1 confirms it (§3.1). The facts below were taken with
  `scripts/build-plain.sh HEAD` in a scratch folder.
- **The evaluation's record** (`ozen-mutate2.py`, the deduplicated row; classes: names and syntax, dimension, state,
  consumption, range, safety and kitchen, other errors, warnings only, no change):

  | Revision | Mutants | Classes | Errors | Share |
  | --- | --- | --- | --- | --- |
  | v0.3.0 `7ec73d2a` | 473 | 74, 83, 17, 20, 0, 2, 16, 69, 192 | 212 | 44.8 % |
  | C2 `a51bfe06` | 473 | the same | 212 | 44.8 % |
  | plan 2 `5b2ac2f7` | 473 | 76, 83, 17, 20, 0, 2, 16, 68, 191 | 214 | 45.2 % |
  | plan 3 `fb88e8d2` | 476 | 78, 84, 15, 20, 0, 5, 85, 4, 185 | 287 | 60.3 % |
  | plan 4 `70b73ed6` | 508 | 83, 91, 16, 21, 0, 5, 92, 4, 196 | 308 | 60.6 % |
  | plan 5 `c6ec49a7` | 508 | 83, 91, 16, 21, 0, 5, 92, 14, 186 | 308 | 60.6 % |

  The record holds the plain table only: `eval.sh` runs `ozen-mutate2.py` without `--estimates off` and without
  `ozen-mutate3.py`. Rerun at the range start, `ozen-mutate2.py` gives the plan 5 row (30 recipes, 366 lines, 627
  mutants, 793 checks, 9 seconds); the folder `T4` has errors before any rewrite (its entry `rawKarubi`, written to
  fail), which the tool reads as a difference.
- **The split** (probe `p6now/off`: a copy of `ozen-mutate2.py` that passes `--estimates off` to every check): at the
  range start the off row is `508 | 83, 91, 16, 21, 0, 5, 92, 4, 196`: the errors are the same, and 10 mutants that
  give only a warning with the estimates on give nothing with them off. Of the 627 mutants, 21 add an `EST` code; the
  27 that add only warnings add `EST013` (18), `EST014` (1) and `TYP040` (8). At v0.3.0 the off row equals the plain
  row. The tool counts no info, so `ASM010` does not show.
- **The declared table** (`ozen-mutate3.py ROOT ROOT WORK defined full`): v0.3.0 `473 | 74, 83, 17, 20, 0, 2, 113, 8,
  11, 145` (errors 317, 67.0 %, as review plan56's 317), the range start `508 | 83, 91, 16, 21, 0, 5, 113, 13, 6, 160`
  (342, 67.3 %), in 26 and 28 seconds. At the range start its check before the rewrites says that the sample
  `dishLunch` loses a possible `TYP041` (an info) when the declaration is added: `defined` writes the computed type in
  place of the dish, so the dish's own checks do not run (D11).
- The plain table's `number times 10` gives, at the range start, 91 mutants: 83 no change, 5 warnings, 3 errors.
- **The pairs of the record** (computed by the audit from the record's `mutants.tsv`, plain table; pairs, changed,
  caught, lost): v0.3.0 → C2 473, 0, 0, 0; C2 → plan 2 467, 4, 2, 0; plan 2 → plan 3 470, 75, 70, 0; plan 3 → plan 4
  475, 0, 0, 0; plan 4 → plan 5 508, 10, 0, 0. No pair was lost.
- **The remaining defects** (probes at the range start):
  - `p6now/f3b`: `ingredient Bar : Food, Allergen<wheet>` gives no diagnostic, and the IR lists the allergen `wheet`;
    `enum AllergenKind` has `wheat`. A diner allergic to wheat is not matched (C2's findings, sent to plan 2). The
    std declares `trait Allergen<kind: AllergenKind>` (`stdlib/prelude.ozen:56`); `parents` of `core/src/defcheck.c`
    (`:108`) reports `TYP035` for the arguments of a trait that declares no parameter and reads those of a trait that
    does without checking their values; `ozni_sema_allergen_kind` (`core/src/sema.c:3295`) takes the text between the
    brackets as the kind.
  - `p6now/ut`: a project's `enum Color { red, green }`, `trait Tinted<c: Color>` and `Tinted<blue>` give no diagnostic
    either: the hole is every trait argument, not only `Allergen`'s.
  - `p6now/dal`: a diner's `allergies: [wheet]` (`tests/golden/people/allergy-shared.ozen` with one letter changed) is
    `TYP013 axisValue ["AllergenKind", "wheet"]` at the value; `p6now/heat`: an action's `heat: hottt` is `NAM001`.
  - Outside `tests/golden/limits/`, the inputs write `Allergen<…>` 18 times in 11 files, every value a value of
    `AllergenKind` (`wheat` 6, `milk` 7, `egg` 5); `limits/internal-allergens-exact`, `-over` and `-twice` write
    `Allergen<k1>` to `Allergen<k17>`, 67 arguments, to reach the limit of 16 allergens (`core/src/limits.def:12`).
    The text between the brackets is the kind, so `Allergen<kind: wheat>`, `Allergen<wheat, milk>` and `Allergen<wheat
    | milk>` pass as kinds of their own (the second audit's probes). An `Allergen<…>` in a type's requirement is not
    read (`dish NoWheat { food: Allergen<egg> }` is met by `Naan`). A dependency's diagnostics reach the project only
    when they are `SAF` errors (`core/src/levels.c`, about `:355`). A prototype of D19 in a scratch folder changed the
    three `limits` inputs (123 runs) and nothing else; `HeatSource<stovetop>` (a capability's mode) is written in 10 or more inputs; no input declares a trait
    with a parameter but `tests/golden/decl/trait.ozen`'s copy of `Allergen`.
  - `p6now/f1`: `let both = [diced, pork]`, then `fry(pork, 5 min)`, then `combine(both)` gives `LIN006` for the fried
    pork and no `LIN001`: the pork is counted twice (C2's findings, sent to plan 3). `p6now/f1d`: `combine(both)` twice
    gives no `LIN001` either. `p6now/f1c`: `combine(both)` then `fry(pork, 5 min)` gives `LIN001 ["pork"]` at the
    later `pork`. The cause is in `core/src/sema.c`: `combine` (`:1857`) passes each food to `consume` with the
    position of the item in a list written in the argument, and with no position (`0`) for a list that comes by a
    name; `consume` (`:1642`) returns without a diagnostic when a food already used has no position (`:1656`).
    `report_ended_items` (`:1668`) reports only foods already used when the list is bound. The same path marks the
    mixture a list parameter makes as used (`:4519` calls `consume` on `params[k]`, which `:4437` replaced with the
    mixture): `combine(both)` then `simmer(stew, 10 min)` is `LIN001 ["stew"]`, and a raw pork that only `combine(both)`
    takes gives no `SAF001` (with `combine([diced, pork])` it does) (the second audit's probes). A portion in a list
    used by its name gives no `LIN002` where a written list does. `core/src/ledger.c` and
    `scripts/ledger-functions.txt` hold neither function. 39 inputs bind a list with `let NAME = [`; a prototype of D20
    in a scratch folder changed `linear/bound-list-ended` (35 runs) and, with the fix of `:4519`,
    `composite/part-forms` (a `SAF001` at its `combine(xs)`), and no sample.
  - `p6now/f2`: `mix(diced + pork)` gives `LIN006` for `pork` only; the `+` leaves nothing (C2's findings).
  - `p6now/f8`: `takes ceil(wait, foo: 1)` in an action gives no diagnostic (C2's findings, sent to plan 2).
  - `p6now/f9`: `@group("veg")` on an ingredient line gives nothing; `reference/language.md:1849` says it "changes
    nothing yet".
  - `p6now/dup`: a `dish` with `liquid: true` and then `liquid: false` gives no diagnostic and keeps the first (plan 4's
    M7).
  - `p6now/vis`: `property mine = waitLimit` with `--estimates off` passes (plan 5's S80, `tests/cli/es-names-off.sh`).
  - `p6now/lid`: `simmer(…, lid: covered)` is `NAM013` and `NAM001`.
  - The limits inventory: about 20 fixed name buffers skip their work when a name is too long (a name over 150
    characters drops the wash of an allergy, `core/src/plan.c:132` at C2), fixed arrays of the output, schedule and
    check layers, and no diagnostic for a cycle of trait, kind or type parents, `contains`, `alias` or `make` (they stop
    at `MAC005`).
- **The exceptions keyed to plans**: `scripts/layer-exceptions.txt` holds its three lines of header and no exception;
  `scripts/check-layers.py:20` is `PLANS = ("P6",)`; `scripts/test-check-layers.sh` writes a line of it in twelve cases
  (`exception-used`, `exception-stale`, `exception-malformed`, `exception-plan-c`, `exception-no-reason`, the refused
  plans `B`, `C1`, `P2` to `P5`, `exception-plan-p3`), and its `fresh()` (`:46`) writes its header for every case.
  `scripts/test-check-estimates-separate.sh` builds its tree with an excepted line (`static int heating`, `:16`,
  `:21`), so removing the exceptions changes the base of nearly every case. `scripts/estimates-separate-exceptions.txt` holds three lines of
  header; `scripts/check-estimates-separate.py:6` is `PLANS = ("C2",)`. `docs/gates.md:93` and `core/README.md:36` name
  the layer file. `scripts/plan-labels.tsv` is named by no tracked file but `scripts/japanese-allowed.txt:24`; its
  readers were removed before the campaign (it was added at `afc97df9`).
- **`G-STD-LISTS`**: `tools/stdcheck/lists.py` looks each entry up in the definitions and never the other way. Eight
  definitions of the std are in neither list, read the way `lists.py` looks entries up (the audit's probe): the actions
  `fillet` and `parboil`, the ingredient `Assembly`, the unit `cc` (`std.prelude`, `1 ml`, `@deprecated`,
  `stdlib/prelude.ozen:928`), the traits `Capability`, `Place` and `Tool`, and the capability `Holding` (`trait Holding :
  Capability`, `stdlib/prelude.ozen:131`; `Defs.capabilities()` counts it). The units `cup` of `std.units.jp` and
  `std.units.us` are listed already (`spec/coverage/concept-lists.yaml:16`, `:17`). `spec/coverage/std-lists.yaml`
  has no unit entry; the unit entries of `concept-lists.yaml` have no value (`:9`–`:12`). `Defs.of_kind` reads modules
  whose name starts with `std.` (`tools/stdcheck/common.py:28`); no module is named `std` alone. The std also has 9 enums, 16
  types, 9 properties and 12 sources, kinds no entry names.
- **The search log**: 41 searches; all 41 `reason` lines, 79 of the 92 queries and the 105 `consulted` entries hold
  Japanese. `scripts/japanese-allowed.txt` allows the file as `source-quote`; the overview's Language names four
  exceptions and not this one (nor `test-data`, `checker-literal`, `plan-record` or `ja-example`, which the allow list
  has). `tools/stdcheck/sources.py:48` requires `date`, `queries`, `consulted` and `reason`.
- **A std check in the documents**: the std has one check, `check SCH101 tooManyCooks` (`stdlib/prelude.ozen:921`);
  `docs/concept.md:571` writes it `TYP901` in the std's `type Options`. The other `check CODE NAME:` lines of the
  documents name a project's own checks (`docs/concept.md:808`, `reference/language.md:609`, `:610`, `:1658`).
- **`G-CORE-OOM`**: `scripts/rules_core.py:179` runs `ozen_oom_test` once on every golden input, in one process. The
  CI job `linux` took 37 minutes after plan 3 (run 49128336796), 56 and 61 minutes during plan 5 (49341301998,
  49388696910) and 49 minutes at its end (49434867490), of which `G-CORE-OOM` took 41.5 (01:11:07 to 01:52:42 of the
  log); its limit is 90 (`.github/workflows/ci.yml:45`). `scripts/rules_docs.py`'s `current_syntax` already runs its
  checks in a pool of 8.
- **The candidates' list**: `plans/ozen-authoring-support.md` is Japanese (162 lines), with candidates C1 to C25 in six
  sections; C11 (`--help`) was done by C2 and is not marked.

### 3.1 To confirm at the start of a phase

- P0-1: that the range start is still `HEAD~1` of the commit that starts this plan (`054c8e89`) and that the release
  `v0.6.0` is published (`gh release view v0.6.0`); if a commit came between, §9's range start and the facts of §3
  are retaken there.
- P1-1: that no workflow, goal or script but `scripts/check-layers.py` and its self-test reads
  `scripts/layer-exceptions.txt` (`git grep -n 'layer-exceptions' -- ':!plans'`); expected: the two documents of §3, `scripts/check-layers.py:95` and
  thirteen lines of `scripts/test-check-layers.sh`.
- P2-1: the inputs whose outputs D19 changes (counted by `G-EV-SAME`; expected the three `limits` inputs, §3), and that `HeatSource<stovetop>` and the other modes of a capability are not read as trait
  arguments of a declared parameter (`tools/stdcheck/lists.py`'s `capabilityParam` names them). Confirmed at P2-1: `G-EV-SAME`
  without allowed lines shows the three `limits` inputs and the eight red goldens of §5.2 (which the range start's
  build runs without the check), and no other input, once the goldens of a project's traits are in `defs/` (§5.2); no
  mode of a capability is read (`HeatSource` declares no parameter, so `parents` does not check it).
- P2-2: that the list parameter of `core/src/sema.c:4407`–`:4437` is the only path that takes a bound list's foods by
  its name (the pipe `both |> combine` included; `:5154` and `:7415` take no list by a name), and the inputs whose
  outputs change (counted by `G-EV-SAME`; expected `linear/bound-list-ended` and `composite/part-forms`, §3).
  Confirmed at P2-2: the pipe parses as a call whose first argument is the list's name, so it reaches the same list
  parameter; the builtin's arguments (`:5154`) are each one food, and `assemble` (`:7415`) evaluates its items one by
  one and refuses a list. Found at P2-2: `composite/part-forms` changes (R6's second kind: its `boundC` gains the
  `SAF001` of the raw rice its bound list combines, as `caseH`'s written list has), and `linear/bound-list-ended` does
  not: its `mix(both)` uses only a food reported at the binding, which S58 does not report again (the prototype of §3
  had no such skip). `G-EV-SAME` also shows the seven red goldens of P2-2, which the range start's build runs on
  `HEAD`'s copy; each is a `new golden:` line of §9, as plan 5's were.
- P3-3: whether one goal's rows may run at different gates; if not, the row of `std-check-codes` runs at `checks`, as
  the other rows of `G-DOCS-REFERENCE`.
  Confirmed at P3-3: they may not (`docs/gates.md`: the rows of one goal agree on gates, tier and tools; `scripts/goals.py`
  refuses a row whose gates differ from the goal's first), so the row runs at `checks`. The std still has one check,
  `SCH101 tooManyCooks` (`stdlib/prelude.ozen:921`); P2's sentences moved the line of `docs/concept.md` to `:572`, and
  the run before the fix read 19 files and found only that line. Found at P3-3: `docs/concept.md` §12.3 still wrote the
  removed form of a trait's argument, `Allergen(egg)`, `Allergen(kind)` and `Allergen(k)` (`:1580`, `:1607`, `:1612`);
  they are `Allergen<egg>`, `Allergen<kind>` and `Allergen<k>` now, in a commit of their own. `G-REPO-NO-OLD-FORMS`'s
  pattern does not read this form; no gate is added for it here.
- P3-5 (found there): the runner of `ubuntu-24.04` has 4 CPUs (the step `nproc` of the job `oom-1`, run
  49526132416); with the OOM jobs, linux takes 11 minutes, oom-1 11 and oom-2 10. `G-EV-CI-TIME`'s block reads the
  newest push run whose commit has `HEAD`'s files outside `plans/`, since the last commit outside `plans/` is not
  always the head of a push.
- P3-4: the number of CPUs of the CI's `ubuntu-24.04` runner (`nproc` in the job's log, or a step that prints it);
  expected: 4. With fewer than 3, `G-CORE-OOM` moves to a job `oom` of its own (`ci/jobs.txt`, `ci.yml`, the goal's
  gate column) in the same task, and `G-EV-CI-TIME` reads the longer of the two jobs.
  Found at P3-4: no step of the linux job prints the CPUs (run 49489747209's log has no `nproc` line), and P3-4 does
  not push, so the count cannot be read at P3-4. The goal's `oom` line now names its processes (`ok    oom: N
  processes: oom: …`), which is the CPU count on the runner when `OZEN_OOM_JOBS` is unset; P3-5 reads it in the
  linux job's log of its push, and with fewer than 3 the move to the job `oom` is done there before the gate passes.
  On a machine of 16 CPUs the goal took 1598 s in one process, 424 s at `OZEN_OOM_JOBS=4` and 280 s at 16 (both
  `1732 files, 59400 points, 0 failures`); at the CI's 41.5 minutes, 4 processes would take about 11.
  Found after P3-4's push (ci.yml run 49509576194): the linux job took 40 minutes (09:37 to 10:17), of which
  `G-CORE-GOLDEN` about 8 and `G-CORE-OOM` about 29, against 41.5 before; the log shows only the goal's last line, so
  the processes, and with them the runner's CPUs, are not read there. Without a count of 3 or more the goal moves out
  (D10): `G-CORE-OOM` runs in the jobs `oom-1` and `oom-2` on half of the inputs each (`OZEN_OOM_SHARD`), each job
  prints `nproc` in a step of its own, and the linux job keeps the rest. P3-5 reads the CPUs in those steps and the
  three jobs' minutes (`G-EV-CI-TIME`).
- P4-1: that `ozen-mutate2.py` and `ozen-mutate3.py` run at each of the six revisions with the samples of that
  revision (`samples/*/args`, `expect.yaml`'s `entry:`); a revision where one fails has the line `- Evaluation: LABEL
  SHA8 | TABLE | not measured: REASON` instead.
- P5-2 (found there): the probes of §3 rerun at `HEAD` (§4.6's last column). Three take another form than §3 says:
  `heat: hottt` is a call's argument (`fry(beaten, 2 min, heat: hottt)` is `NAM001 ["hottt"]`; in an action's
  declaration a field `heat:` is `NAM023 unknownField`); `takes ceil(wait, foo: 1)` with a time `wait` is `TYP001
  ["wait", "Time"]` at the range start and at `HEAD`, as `ceil(wait)` is, so L6's probe is `takes 1 min * ceil(2.5,
  foo: 1)`, which gives nothing; `p6now/nom` (an onion `cut(roughChop)` and simmered `until: doneness >= done`) gives
  `425..819 s` for `cut(roughChop)` and `cut(roughChop, 3 mm)` and `960..1620 s` for `cut(roughChop, 30 mm)`, the
  times of plan 5's D6. The campaign's findings have 26 lines; each maps to a row of §4.6 or a decision of this or an
  earlier plan (P5-2's commit message), and two had no row and became L18 and L19.

---

## 4. Behaviour

### 4.1 The subtractions

- **S1** `scripts/check-layers.py` has no option `--exceptions` and no `PLANS`; its last line is `layers: N files, M
  edges, 0 findings, 0 malformed`, and `malformed` still counts the faults of `scripts/layers.txt`.
- **S2** A use that the layers forbid fails `scripts/check-layers.py`, whatever file of exceptions lies beside it.
- **S3** `scripts/check-estimates-separate.py` takes no file of exceptions and has no `PLANS`; its last line is
  `separate: N files, 0 found`, and each refused line prints `found: PATH: TEXT`.
- **S4** A line of `core/src` or `cli/src` outside the analysis layer that names `heating`, `hardness`, `Hardness` or
  `nominalCutSize` fails `scripts/check-estimates-separate.py`.
- **S5** `scripts/layer-exceptions.txt`, `scripts/estimates-separate-exceptions.txt` and `scripts/plan-labels.tsv` do
  not exist, and no tracked file outside `plans/` names them.
- **S6** `docs/gates.md` and `core/README.md` describe the layer check without a file of exceptions.

### 4.2 The gates

- **S7** `tools/stdcheck/lists.py --unlisted` prints `unlisted: N definitions, 0 unlisted` when every definition of the
  std of a listed kind is named by an entry of the given lists.
- **S8** A definition of the std of a listed kind that no entry names is a line `unlisted: KIND NAME`, and the mode
  fails.
- **S9** A definition of a kind no entry can name (`enum`, `type`, `property`, `source`), and a definition of a module
  whose name does not start with `std.`, is not read by `--unlisted`.
- **S10** A trait that is a capability is listed by an entry of kind `capability` or `trait`; a unit of a module
  (`std.units.jp.cup`) by an entry naming the module.
- **S11** `spec/coverage/std-lists.yaml` names `fillet`, `parboil`, `Assembly`, `cc`, `Capability`, `Place`, `Tool`
  and `Holding` (as a capability), and `spec/coverage/concept-lists.yaml` does not
  change.
- **S12** `tools/stdcheck/sources.py` refuses a search whose `reason` holds a Hiragana, Katakana or CJK character, with
  a line `reason not in English: LINE DATE` naming the line of the search log, which the row of `G-STD-SOURCES` picks.
- **S13** Every `reason` of `spec/sources/search-log.yaml` is English, and its `queries`, `consulted` and `covers` are
  as at the range start.
- **S14** The overview's Language exceptions name the search log's queries and consulted titles and the quotes of
  sources, and `spec/README.md` says that a search's `reason` is written in English.
- **S15** `scripts/rules_docs.py std-check-codes` fails when a `check CODE NAME:` line of the documents names a std
  check's `NAME` with another `CODE`, or a std check's `CODE` with another `NAME`.
- **S38** `std-check-codes` reads `docs/concept.md`, `reference/*.md`, the README files and `site/index.html`.
- **S16** `docs/concept.md` writes `check SCH101 tooManyCooks`.
- **S17** A `check CODE NAME:` line whose `NAME` is no std check's is not read by `std-check-codes`.
- **S18** `scripts/rules_core.py oom` runs the golden inputs in `OZEN_OOM_JOBS` parallel processes (by default one per
  usable CPU), at least one and at most one per input, and its count of files run is the number of golden inputs.
  An `OZEN_OOM_JOBS` that is not a number of at least 1 fails the goal (found at P3-4). With `OZEN_OOM_SHARD=K/N`
  it runs only the K-th of N shards of the sorted inputs, taken round robin, and its count is that shard's; the N
  shards together run every input once. A value that is not `K/N` with 1 ≤ K ≤ N, or a shard without inputs, fails
  the goal (after P3-4's push).
- **S36** The goal's last line is `oom: N checks, 0 failed` whatever the number of processes, and the sanitizers'
  options reach every process.
- **S19** A failing allocation in any one process fails `G-CORE-OOM`, and so does a process that runs fewer files than
  its share. In CI the goal runs in the jobs `oom-1` to `oom-N` of `ci.yml` (N is 2), whose `OZEN_OOM_SHARD` are `1/N`
  to `N/N`; `G-REPO-WORKFLOWS` fails when a shard is lost or repeated or the goal's gates are not those jobs, and the
  goal read from CI (`scripts/goals.sh` without `--local`) passes only when each job passed.
- **S20** The CI jobs `linux`, `oom-1` and `oom-2` each take at most 30 minutes on the last commit of this plan outside
  `plans/` (P3-5, read again at P5-4).
- **S70** `scripts/check-limit-pairs.py` (`G-CORE-LIMIT-PAIRS`) wants no pair of goldens for a row of
  `core/src/limits.def` that `scripts/limit-bounds.txt` names with a std enum (`allergens`, `AllergenKind` of
  `stdlib/prelude.ozen`), and passes it when the enum has no more values than the limit; a row whose enum has more
  values, whose enum is not in its file, that is no row of `limits.def`, or whose line has no reason fails (D19, found
  at the gate P2-3).

### 4.3 The evaluation (outside the repository)

The classes, in this order (the first that holds names the mutant): **names** (`NAM`, `SYN`), **dimension**
(`TYP001`), **state** (`TYP006`, `TYP007`), **consumption** (`LIN001`, `LIN002`, `LIN004`), **range** (`TYP012`,
`TYP021`), **safety** (`SAF`, `KIT`), **declaration** (`TYP019`, `TYP026`; the declared table only), **other** (any
other error), **warnings** (only warnings added), **none**. The kinds of rewrite are those of `ozen-mutate2.py`, and the
amounts of D12. The revisions are v0.3.0 `7ec73d2a`, C2 `a51bfe06`, plan 2 `5b2ac2f7`, plan 3 `fb88e8d2`, plan 4
`70b73ed6`, plan 5 `c6ec49a7` and plan 6 (the range end).

- **S21** `eval.sh --lines REV LABEL` prints, for one revision, one `- Evaluation:` line for each of the tables plain,
  off, declared and amounts, from the deduplicated rows.
- **S22** At every revision from C2 on, every mutant's added diagnostics other than the codes of times
  (`core/src/diag_times.def`: `ASM007`, `ASM010`, `SCH006` to `SCH012`) and the codes of `EST` (severity, code and
  arguments) are the same with the estimates on and off (the layer rule of the overview, on the mutants, read as
  `G-API-ESTIMATES-LAYER` reads it); at v0.3.0, 11 mutants differ by the info `SCH003` (the choice of a tool), which
  the layer check of that version excepted and C2's `c5036f1b` no longer does. §9 has one `- Evaluation layer:` line
  per revision with its count (found at P4-1). This needs the tools to keep each
  mutant's added diagnostics with their arguments and infos (`ozen-mutate2.py:150` keeps codes without arguments and
  drops infos), which P4-1 adds to a file of their own beside `mutants.tsv`.
- **S23** The column `infos` counts the mutants whose added infos differ between the estimates on and off.
- **S24** The declared table is `ozen-mutate3.py`'s table "after, declared" with `defined` and `full`, the same build
  before and after.
- **S25** The amounts table holds the rewrites of D12 only, four per written amount of the units of D12 (`gou`,
  `pinch`, `dash` and `L` included), and the plain table holds none of them.
- **S26** `eval.sh` prints one `- Evaluation pairs:` line for each two consecutive revisions and each table, with the
  pairs, those whose class changed, the caught and the lost of D13.
- **S27** §9 holds the lines of S21 and S26 for every revision.
- **S28** `eval.sh --check plans/ozen-evaluation.md` reruns every revision of §9 and prints `eval: N lines, N
  reproduced, 0 differ`.
- **S29** The plain line of v0.3.0 is `473 | 74 | 83 | 17 | 20 | 0 | 2 | - | 16 | 69 | 192 | 0 | I`, and that of plan 5
  `508 | 83 | 91 | 16 | 21 | 0 | 5 | - | 92 | 14 | 186 | 0 | I`, as in the evaluation's record (`I`, the infos, is new:
  46 at v0.3.0, 47 at plan 5).
- **S30** At the range end, `eval.sh --sheet` writes `judge-sheet.tsv` and `judge-key.tsv` of the plain table to
  `$EVAL/eval-out/`, the sheet without classes and in an order the key restores (the tool's sample, stratified by kind
  and class with a fixed seed).
- **S37** `eval.sh --lines` prints, for each revision, the tools' checks before the rewrites as `- Evaluation check:
  LABEL SHA8 | TABLE | TEXT` lines (the folders with errors before any rewrite, `T4` at the range start; the files no
  entry reaches; `ozen-mutate3.py`'s notes, `dishLunch` at the range start), so that review plan56's 6-5 (no new error
  on a correct sample) is read at every revision and reproduced by `G-EV-EVAL`.
- **S39** `eval.sh --lines` and `--check` leave `evaluation.md` and `eval-out/` unchanged.
- **S31** Every pair of plan 5 and plan 6 whose class changed differs by a diagnostic of D19 or D20: a `TYP013` or
  `NAM013` of a parent's argument, a `LIN001` or `LIN002` at a bound list's argument, or the `LIN001` the fix of `:4519`
  removes and the `SAF001` or `LIN006` it lets through; no pair is lost but those that lose the false `LIN001`.

### 4.4 The record

- **S32** `plans/ozen-authoring-support.md` has, in English, the rows of D15 and a note that C2 did C11, and its other
  lines are as at the range start.

### 4.5 Boundaries

- **S33** Every output of the goldens, the samples and the renderer inputs that differs between the range start and
  `HEAD` is a `- Changed output:` line of §9, every such line differs, and nothing else differs
  (`G-EV-SAME`, no allowed line).
- **S34** No file of `core/` but `core/README.md`, `core/src/defcheck.c`, `core/src/sema.c`, `core/src/ctx.h`,
  `core/src/ctx.c` and `core/src/levels.c` (D21), and no file of `cli/`, `stdlib/`, `estimates/`, `schemas/`,
  `bindings/`, `renderers/`, `phrases/`, `samples/` or `VERSION` changes in the range (`G-EV-SURFACE`).
- **S40** No commit message of the range, and no line it adds outside `plans/`, names a path under a home folder or the
  review's folder.
- **S35** `build` of `samples/T1` and `check` of `tests/golden/menus/output-contains.ozen` take at most 1.5 times as long at `HEAD` as at the
  range start (`G-EV-TIME`).

### 4.6 What the campaign leaves (the record of D16)

Fixed here: D6 to D10, the safety holes L1 and L2 (D19, D20), and L17 for the checks of `Allergen`'s argument
(D21). Rows of `plans/ozen-authoring-support.md`: D15.
Left for the next review, the rest, in this order: the safety holes (L5, L16, L17), then L18, the rewrites the
declared table lost, then the others. Retaken at `HEAD` at P5-2 (`101cb011`, a build of `scripts/build-core.sh`, each
probe's input in a scratch folder; the probes of §3 and `p6now/wash`, `p6now/temp`, `p6now/declared`): the last
column says whether the row still reproduces, and a row that does not names the commit that closed it.

| # | Item | Found | Why it is left | At `HEAD` (P5-2) |
| --- | --- | --- | --- | --- |
| L1 | `Allergen<wheet>` passes and becomes an allergen of its own; an allergy to `wheat` does not match it | C2's P3-5 (sent to plan 2); probe `p6now/f3b` | fixed here: `TYP013` for every trait argument outside its enum (D19) | closed by `7ca021c9`: `p6now/f3b` is `TYP013 ["AllergenKind", "wheet"]` at `wheet` and the IR's `allergens` are `[]`; `p6now/ut` is `TYP013 ["Color", "blue"]`, and `Tinted<red>` gives nothing; `p6now/dal` is `TYP013` as at the range start |
| L2 | an ingredient of a bound list used again before the list is combined, or a bound list used twice, gives no `LIN001` | C2's P3-3 (sent to plan 3); probes `p6now/f1`, `p6now/f1d` | fixed here: the list's foods are used when the list is (D20) | closed by `cc907ad7`: `p6now/f1` is `LIN001 ["pork"]` at `both` of `combine(both)` (and `SAF001` for the raw pork), `p6now/f1d` one `LIN001 ["diced"]` at the second `both`, `p6now/f1c` keeps `LIN001 ["pork"]` at the later `pork`, and `combine(both)` then `simmer(stew, 10 min)` gives nothing |
| L5 | a field written twice in a declaration keeps the first; the field may be one of safety (a dish's `liquid` or `serve`, an ingredient's trait argument written twice), so a second value that would make a plate unsafe is dropped in silence | plan 4's M7; probe `p6now/dup` | a new error in every declaration (D5); safety when the field is | reproduces: `p6now/dup` (`liquid: true`, then `liquid: false`) is `result ok` with no diagnostic |
| L16 | an `Allergen<…>` in a type's requirement (`dish NoWheat { food: Allergen<wheet> }`, `food: Allergen<egg>` met by `Naan`) is not read: neither its value nor whether the food carries it | the second audit; probe `p6now/dish` | the meaning of a trait argument in a requirement is a language choice (D5, D19); safety | reproduces: `p6now/dish` is `result ok`: `Allergen<wheet>` in a requirement gives nothing, and a recipe of `Naan` declared `-> EggOnly` (`food: Allergen<egg>`) passes |
| L17 | a dependency's `TYP013` (and every non-`SAF` diagnostic) is not shown to the project that depends on it; `--allow axisValue` and `--allow doubleUse` hide the fixes' errors | the second audit; `core/src/levels.c` about `:355` | fixed at P5-3 for the checks of `Allergen`'s argument (D21); the rest is a rule of the levels for every code (D19) | fixed by `4236ed89` for `Allergen`'s argument: goldens `safety/allergen-kind-kept`, `safety/allergen-kind-kept-flags` and `packages/dep-allergen-kind` (the dependency's `TYP013` shown to the project, also with `--allow axisValue`); still reproduces for the rest: a diner's `allergies: [wheet]` with `--allow axisValue`, and the `LIN001` of D20 with `--allow doubleUse`, give no diagnostic |
| L18 | a mixture that `dissolve` makes has `form: dissolved` on each food in place of its cut (`Tofu<doneness: done, form: pieces(dice, 15 mm)>` becomes `Tofu<doneness: done, form: dissolved>`), so a result type declared from the computed one holds no cut: the 12 rewrites that remove a cut or change its size (T2's `misoSoup` tofu, T3a's cabbage, menuD's curry onion and carrot), which C2's declared table caught with `TYP026`, give nothing from plan 2 on; the plain table loses none | the evaluation (P4; §9, `C2 -> plan2 \| declared \| 467 \| 28 \| 13 \| 12`); the campaign's findings; probe `p6now/declared` | plan 2 put the cut and `dissolved` on one axis, `form` (its D16), and gave `dissolve` the effect `form: dissolved` (its D24), so what a dissolved food's type keeps of its cut is the language's vocabulary; keeping the cut beside `dissolved` changes the computed types and the outputs (D5); after the safety holes, the one count that says the campaign made a check weaker (D13), so §8 hands it to the owner | reproduces: `p6now/declared` (T2's `misoSoup` declared `-> Mixture<… contains Tofu<doneness: done, form: dissolved> …>`, its type computed at `HEAD`) gives no diagnostic with `cut(dice, 5 mm)` or with the cut removed; `simmer` keeps the cut (`p6now/temp`: `Onion<doneness: done, form: pieces(dice, 15 mm), skin: removed>`) |
| L3 | fixed name buffers skip their work for a long name, fixed arrays of the output, schedule and check layers, no cycle diagnostic; after D19 no correct input reaches the limit of 16 allergens (`AllergenKind` has nine values) | the limits inventory | the core's limits; each needs `MAC005` or an arena (D5) | reproduces but for the wash of an allergy, dropped for a kind of over 150 characters (the limits inventory), which `7ca021c9` no longer lets an input reach: a food carries only a value of `AllergenKind`, the longest of which makes `allergicPerson(buckwheat)`, 25 of the 160 bytes of `prefixed_allergy` (`core/src/plan.c:186`); `p6now/wash`'s kind of 151 characters gives `SAF004` at the range start, so the food carried it, and nothing at `HEAD` |
| L4 | `mix(a + b)` of two foods gives `?`; the `+` itself has no diagnostic (only `LIN006` for the dropped food) | C2's P3-1 | the meaning of `+` on foods is a language choice (D5) | reproduces: `p6now/f2` gives only `LIN006 ["pork", "Pork"]` |
| L6 | a built-in function's arguments in a declaration are not counted (`takes ceil(wait, foo: 1)`); `takes max(wait)` is `TYP001`, not `NAM012` | C2's P6 (sent to plan 2); probe `p6now/f8` | a language check (D5) | reproduces: `takes 1 min * ceil(2.5, foo: 1)` gives nothing where `ceil(2.5, foo: 1)` in a recipe is `NAM013 ["ceil", "foo"]`; `takes max(wait)` is `TYP001 ["max(wait)", "Time"]`; `takes ceil(wait, foo: 1)` with a time `wait` is `TYP001 ["wait", "Time"]`, as `ceil(wait)` is, at the range start and at `HEAD` |
| L7 | `@group` on an ingredient line changes nothing | C2's P6; `reference/language.md:1849` | its meaning is not decided | reproduces: `p6now/f9` is `result ok` with nothing |
| L8 | a heating step does not change a liquid's `temp` | plan 2's D12; plan 5's §3 | a model of the ledger's state (D5) | reproduces: `p6now/temp`, 300 ml of water simmered 15 min, is `contains Water` with no `temp` |
| L9 | the package `estimates`' names are visible with the estimates off; `estimates.version` prints with them off | plan 5's D12 and S80; findings | where the layers stop: hiding them changes the inputs that name them | reproduces: `p6now/vis` (`property mine = waitLimit`, `--estimates off`) is `result ok`; its JSON prints `"estimates":{"on":false,"version":"0.2.0"}` |
| L10 | the lid and evaporation | plan 3's D19; plan 5's D14, D15 | an argument of the std's `simmer` changes every `simmer`'s output (plan 5's D14) | reproduces: `p6now/lid` is `NAM013 ["simmer", "lid"]` and `NAM001 ["covered"]` |
| L11 | heating data keyed by medium, the rise in a written time, a model of cooling, the schedule's waits, browning, solubility | plan 5's D5 | not planned by R7.1 | open: no commit of this plan touches `estimates/` (`G-EV-SURFACE`) |
| L12 | `core/src` is a public include path of `ozen_lib`; the command reads `ozni.h` and `emit.def` | findings (v0.4.0) | the interface between the core and the command | reproduces: `core/CMakeLists.txt:48` is `target_include_directories(ozen_lib PUBLIC src)` |
| L13 | the ledger's cost (`G-CORE-OOM` 1.6 times slower after plan 3) | findings | D10 removes the wait; the cost itself is a profile of plan 3's code | the wait closed by `931e5d04` (oom-1 11 min, oom-2 10 min, §9); the cost reproduces: no commit of this plan touches `core/src/ledger.c` |
| L14 | `ozen-mutate3.py`'s `defined` mode replaces a dish, so a dish's checks do not run in the declared table | §3 | a mode that keeps the dish changes the table's base (D11) | reproduces: §9's `declared` check lines of plan 4 and plan 5 (`dishLunch` loses its `TYP041`) |
| L19 | of the amounts table's rewrites (a written amount times `1/10`, `1/2`, `1.5` or `2`), only 11 give an error, each the `TYP041` of `dishLunch`'s declared amounts (plans 4 and 5); the ledger gives none, since an amount that a recipe can hold is not a double use or a shortage | the evaluation (P4; §9's `amounts` lines); the campaign's findings | whether an amount is wrong for the dish is said only by a dish's written amounts, a language choice per dish (plan 4, D5) | reproduces: §9's `amounts` lines of plan 4 and plan 5 (`other` 11, `consumption` 0) |
| L15 | the human judgements: the judging sheet, a dish's specification from the dish, recipes from outside | W5, P56-Q10 | a person's judgement (§8, D17) | open (§8) |

### 4.7 The fixes of the two safety holes (D19, D20)

- **S41** `ingredient Bar : Food, Allergen<wheet>` is `TYP013 axisValue ["AllergenKind", "wheet"]` at `wheet`, the
  run's result is `error`, and the food carries no allergen `wheet`.
- **S42** `Allergen<red>`, where `red` is a value of a project's `enum Color`, is `TYP013 ["AllergenKind", "red"]`.
- **S43** A project's `trait Tinted<c: Color>` with `Tinted<blue>` is `TYP013 ["Color", "blue"]`, and `Tinted<red>`
  gives nothing.
- **S44** `Allergen<wheat>`, `Allergen<milk>` and `Allergen<egg>`, two allergens on one food, `Allergen<kind: wheat>`,
  `Allergen< wheat >` and a capability's mode (`HeatSource<stovetop>`) give no new diagnostic; the IR's allergens of
  the first three and of two on one food are as at the range start, and `Allergen<kind: wheat>` and `Allergen< wheat >`
  carry `wheat`, so a diner allergic to wheat gets `SAF004` (at the range start they carried `kind: wheat` and
  ` wheat `, which no allergy matched).
- **S55** `Allergen<wheat, milk>` is `NAM013 ["Allergen", "milk"]`, `Allergen<knd: wheat>` `NAM013 ["Allergen",
  "knd"]`, and `Allergen<wheat | milk>` `TYP013 ["AllergenKind", "wheat | milk"]`.
- **S56** An argument whose parameter's type is not an enum (`trait Warmed<t: Temperature>`) and an `Allergen<…>` in a type's
  requirement (`dish NoWheat { food: Allergen<wheet> }`) give no new diagnostic.
- **S45** The `TYP013` of a parent's argument is reported once, in the module that declares the ingredient, when a
  recipe of another module uses it, and through a bundle, with the estimates on and off; in a dependency's package it is
  shown by the package's own check and not to the project that depends on it.
- **S57** The goldens `limits/internal-allergens-exact`, `-over` and `-twice` give `TYP013` for each kind outside
  `AllergenKind`, lines of §9.
- **S46** `let both = [diced, pork]`, `fry(pork, 5 min)`, `combine(both)` is `LIN001 doubleUse ["pork"]` at `both` of
  `combine(both)`.
- **S47** `combine(both)` twice is one `LIN001` at the second `both`, naming the list's first food.
- **S58** A list bound after one of its foods was used (`fry(pork, 5 min)`, then `let both = [diced, pork]`, then
  `mix(both)`) gives `LIN001 ["pork"]` at the binding, as at the range start, and none at `mix(both)`.
- **S48** `combine(both)` then `fry(pork, 5 min)` keeps its `LIN001 ["pork"]` at the later `pork`.
- **S49** A list written in the argument (`combine([diced, pork])` after `fry(pork, 5 min)`) keeps its `LIN001` at the
  item, as at the range start.
- **S50** A bound list used once, whose foods are used nowhere else, gives no `LIN001`, and the mixture it makes,
  used later (`simmer(stew, 10 min)`), gives none either.
- **S59** A raw `Hazard` food that only a bound list combines, served, gives `SAF001`, as with the list written in the
  argument.
- **S51** A bound list given by its name to an action other than `combine` whose parameter takes a list (`mix(both)`,
  `simmer(both, 10 min)`), and by a pipe (`both |> combine`), gives the `LIN001` of S46.
- **S60** A list bound from another name (`let same = both`) names the food by its text in `both`'s literal.
- **S52** A bound list holding a portion (`pork / 2`) whose food's other portion was used gives no `LIN001`, and one
  whose portion exceeds what is left gives `LIN002 insufficient` at the list's argument, with the item's text, the
  amount and what is left.
- **S53** `reference/language.md` and `docs/concept.md` (its rules of arguments, `:620`, and of linearity) say that a
  parent trait's argument is checked against its parameter's enum (`TYP013`, an argument beyond the parameters
  `NAM013`) and that a bound list's foods are used when the list is (`LIN001`, `LIN002`).
- **S54** The diagnostics of S41 to S60 are the same whatever `--emit` asks and with the estimates off.

### 4.8 The audit's fixes (D21)

- **S61** `ingredient Bar : Grain, Allergen`, `trait Gluten : Allergen` and a part's `traits: Allergen` are each
  `NAM012 arity ["Allergen", "kind"]` at `Allergen`, and the food carries no allergen (no `SAF004` for a diner allergic
  to wheat); a project's `Tinted` without an argument is `NAM012 ["Tinted", "c"]`, as a parent and as a part's trait;
  `Allergen<knd: wheat>` and `Tinted<knd: red>` are `NAM013` for `knd` and `NAM012` for the parameter.
- **S62** A parent written with parentheses (`Allergen(wheat)`) keeps its `SYN018` alone, and the std's `dirt allergen
  : Allergen` gives nothing.
- **S63** A food whose trait (`trait Gluten : Allergen<wheat>`), or a trait of that trait, has the parent
  `Allergen<wheat>` carries `wheat`: `SAF004` for a diner allergic to wheat at the food, at a food whose `contains:`
  holds it and at a mixture of it, and the IR's `allergens` are `["wheat"]`, with the estimates on and off.
- **S64** The `TYP013`, `NAM012` and `NAM013` of `Allergen`'s argument stay errors under `@allow`, `@warn`,
  `--allow axisValue`, `--warn axisValue`, a category (`--allow TYP --allow NAM`) and an options' `allow:`, with
  `SAF002 fixedSeverity` at the annotation, or at the start of the file for a flag or the options.
- **S65** A dependency's `TYP013` of `Allergen<wheet>` is shown in the project's check, with and without a diner
  allergic to wheat and with `--allow axisValue`, and in the dependency's own check.
- **S66** A project's own trait's `TYP013` (`Tinted<blue>`) is still hidden by `@allow(axisValue)` and `--allow
  axisValue`, and lowered to a warning by `--warn axisValue`.
- **S67** A parent trait's argument is read against the enum of the trait's own module: with a project's `enum
  AllergenKind { wheet }` (`NAM006 localOverride`), `Allergen<wheet>` is still `TYP013 ["AllergenKind", "wheet"]`;
  with a module's own `enum Color { blue }` beside an imported `trait Tinted<c: Color>`, `Tinted<blue>` is `TYP013
  ["Color", "blue"]` and `Tinted<red>` gives nothing.
- **S68** `Allergen<kind: wheat>` and `Allergen< wheat >` reach a food whose `contains:` holds them and a mixture of
  them (`SAF004`), and a mixture of a food of `Allergen<wheet>` has the IR's `allergens` `[]`.
- **S69** A bound list given by its name to `discard`, to `store` and to a project's action with `combine: true`,
  after one of its foods was used, is `LIN001 ["pork"]` at the list's argument.

---

## 5. Goals

`START` is the range start of §9 and `EVAL` the campaign's evaluation folder outside the repository (D14). The
commands run from the repository root, by hand, at the tasks and phase gates of §6.

| ID | Command | Passes when |
| --- | --- | --- |
| `G-EV-LINT` | `scripts/goals.sh --lint` | exit 0, no `FAIL` line |
| `G-EV-PUSH` | `scripts/goals.sh --push-local` | `push-local: N goals, N passed, 0 failed, S not run`, and the `not run:` lines are the 11 of §9 |
| `G-EV-CI` | `B=$(git log -1 --format=%H -- ':!plans')`; when `B` is `HEAD`, `scripts/check-ci-green.sh --sha "$B" --ref refs/heads/main --wait 3000`; then `gh run list --workflow agents.yml --commit "$(git rev-parse HEAD)"` | both report success; for a push of `plans/` only (`B` is not `HEAD`; `ci.yml` ignores `plans/**`, `.github/workflows/ci.yml:12`), the `agents.yml` run of `HEAD`, and the `ci.yml` run of `B` read at an earlier gate |
| `G-EV-SAME` | the first block below | one line `compare: N contexts, M runs, 0 differ, K allowed, 0 stale`, with no `removed:` or `stale:` line (S33); `K` is 0 before Phase 2 |
| `G-EV-TIME` | the first block below | `time: ok` (S35) |
| `G-EV-SURFACE` | `git diff --stat START HEAD -- core cli stdlib estimates schemas bindings renderers phrases samples VERSION ':!core/README.md' ':!core/src/defcheck.c' ':!core/src/sema.c' ':!core/src/ctx.h' ':!core/src/ctx.c' ':!core/src/levels.c'` | empty (S34) |
| `G-EV-GONE` | the second block below | `gone: 0 0` (S1, S3, S5) |
| `G-EV-CI-TIME` | the third block below | `ci-time: N min (JOB) ok` (S20), with JOB the longest of `linux`, `oom-1` and `oom-2`, read on the `ci.yml` run of the last commit outside `plans/` |
| `G-EV-PUBLIC` | `git log START..HEAD --format=%B \| grep -cE '/home/\|ipsj89'`; `git diff START HEAD -- ':!plans' \| grep '^+' \| grep -cE '/home/\|ipsj89'` | `0` and `0`: no personal path in a commit message or an added line (S40) |
| `G-EV-EVAL` | `OZEN="$PWD" "$EVAL/eval.sh" --check plans/ozen-evaluation.md` | the last two lines are `eval: N lines, N reproduced, 0 differ` and `layer: R revisions, M mutants, K changed by the estimates`, with `K` the sum of the `- Evaluation layer:` lines of §9 (11, all at v0.3.0), with `R` the revisions of §9 (S22, S28, S37) |

```bash
EV=plans/ozen-evaluation.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$EV")
w=$(mktemp -d)
scripts/build-plain.sh "$START" "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null
git worktree add --detach "$w/start" "$START" >/dev/null

# G-EV-SAME (S33): the range start's build on its own inputs, HEAD's build on HEAD's inputs; the lines of §9 allowed
sed -n 's/^- Changed output: //p' "$EV" > "$w/changed.txt"
python3 -B scripts/compare-outputs.py --base-inputs "$w/start" --changed "$w/changed.txt" \
  "$w/base/ozen" "$w/new/ozen" tests/golden samples renderers/test/inputs | grep -E '^(removed|stale|compare): '

# G-EV-TIME (S35): 5 runs each of build on samples/T1 and of check on menus/output-contains; best time of each
big=tests/golden/menus/output-contains.ozen
t() { python3 -c 'import subprocess,sys,time
b=min((lambda s:(subprocess.run(sys.argv[1:],capture_output=True),time.perf_counter()-s)[1])(time.perf_counter()) for _ in range(5)); print(b)' "$@"; }
tb=$(cd "$w/start/samples/T1" && t "$w/base/ozen" build) tn=$(cd samples/T1 && t "$w/new/ozen" build)
gb=$(cd "$w/start" && t "$w/base/ozen" check "$big") gn=$(t "$w/new/ozen" check "$big")
(cd "$w/start/samples/T1" && "$w/base/ozen" build >/dev/null 2>&1); eb=$?
(cd samples/T1 && "$w/new/ozen" build >/dev/null 2>&1); en=$?
(cd "$w/start" && "$w/base/ozen" check "$big" >/dev/null 2>&1); cb=$?
"$w/new/ozen" check "$big" >/dev/null 2>&1; cn=$?
rm -rf samples/T1/out "$w/start/samples/T1/out"
python3 -c "import sys; a=list(map(float,sys.argv[1:5])); e=sys.argv[5:]; ok=e[0]=='0' and e[1]=='0' and e[2]==e[3]; print('time: ok' if ok and a[1]<=1.5*a[0]+0.01 and a[3]<=1.5*a[2]+0.01 else 'time: slow or failed %s %s' % (a, e))" "$tb" "$tn" "$gb" "$gn" "$eb" "$en" "$cb" "$cn"
git worktree remove --force "$w/start"
rm -rf "$w"
```

```bash
# G-EV-GONE (S1, S3, S5): the three files are gone, and nothing outside plans/ names them or a list of plans
gone=0; for f in scripts/layer-exceptions.txt scripts/estimates-separate-exceptions.txt scripts/plan-labels.tsv; do
  test -e "$f" && gone=$((gone + 1)); done
echo "gone: $gone $(git grep -nE 'layer-exceptions|estimates-separate-exceptions|plan-labels|^PLANS = ' -- ':!plans' | wc -l)"
```

```bash
# G-EV-CI-TIME (S20): the minutes of the longest of the jobs linux, oom-1 and oom-2 of the newest ci.yml push run
# of main whose commit has HEAD's files outside plans/; each must have succeeded
B=""; for c in $(gh run list --workflow ci.yml --branch main --event push -L 20 --json headSha -q '.[].headSha'); do
  git merge-base --is-ancestor "$c" HEAD 2>/dev/null && git diff --quiet "$c" HEAD -- ':!plans' && { B=$c; break; }; done
run=$(gh run list --workflow ci.yml --commit "$B" --json databaseId -q '.[0].databaseId')
test -n "$run" || echo "ci-time: no ci.yml run with HEAD's files outside plans/"
gh run view "$run" --json jobs -q '.jobs[] | select(.name == "linux" or (.name | test("^oom-[0-9]+$"))) | [.name, .startedAt, .completedAt, .conclusion] | @tsv' |
  python3 -c 'import sys, datetime as d
f = lambda s: d.datetime.fromisoformat(s.replace("Z", "+00:00"))
rows = [l.split("\t") for l in sys.stdin.read().splitlines() if l.strip()]
m = {r[0]: (f(r[2]) - f(r[1])).total_seconds() / 60 for r in rows if len(r) == 4}
ok = sorted(m) == ["linux", "oom-1", "oom-2"] and all(r[3] == "success" for r in rows)
top = max(m, key=m.get) if m else "none"
print("ci-time: %.0f min (%s) %s" % (m.get(top, 0), top, "ok" if ok and m[top] <= 30 else "slow or failed"))'
```

### 5.1 Standing goals this plan adds or changes

| Goal | Gate | What it checks after this plan |
| --- | --- | --- |
| `G-CORE-LAYERS` | `lint` | S1, S2: `scripts/check-layers.py` without exceptions; PASS `^layers: ([1-9][0-9]*) files, [1-9][0-9]* edges, 0 findings, 0 malformed$`, PICK `[\x00-\x1f\x7f]\|^ask: \|: (want \|not \|no line )` (without `^stale exception: `) |
| `G-CORE-ESTIMATES-SEPARATE` | `lint` | S3, S4: COMMAND `python3 -B scripts/check-estimates-separate.py`, PASS `^separate: ([1-9][0-9]*) files, 0 found$`, PICK `^found: ` |
| `G-STD-LISTS` | `checks` | S7–S11: a third row, `python3 -B tools/stdcheck/lists.py --unlisted spec/coverage/concept-lists.yaml spec/coverage/std-lists.yaml build/definitions.json`, pass `^unlisted: ([1-9][0-9]*) definitions, 0 unlisted$` |
| `G-STD-SOURCES` | `checks` | S12, S13: a search's `reason` in English |
| `G-DOCS-REFERENCE` | `checks` | S15–S17, S38: a row `python3 -B scripts/rules_docs.py std-check-codes`, pass `^std-check-codes: ([1-9][0-9]*) checks, 0 failed$` |
| `G-CORE-OOM` | `oom-1,oom-2` | S18, S19: the inputs in parallel, every input once; in CI, each job on its shard (`OZEN_OOM_SHARD`) |
| `G-REPO-WORKFLOWS` | `lint2,checks` | S19: the jobs `oom-1` to `oom-N` run the shards `1/N` to `N/N` and are the gates of `G-CORE-OOM` |
| `G-DOCS-ENGLISH` | `lint` | S5: `scripts/japanese-allowed.txt` without the line of `scripts/plan-labels.tsv` |
| `G-REPO-SELFTESTS`, `G-REPO-SELFTEST-COVERAGE` | `checks`, `lint` | the cases of §5.2 |
| `G-VOCAB-FROZEN` | `lint` | `spec/vocab`, `spec/coverage/concept-lists.yaml` and `tools/vocabcheck` unchanged |
| `G-CORE-GOLDEN` | `linux` | S41–S52, S61–S69: the goldens of D19, D20 and D21, and the changed outputs of §9 |
| `G-CORE-LIMIT-PAIRS` | `checks` | S70: a row of `scripts/limit-bounds.txt` bounded by its std enum has no pair of goldens (found at the gate P2-3) |
| `G-REPO-RED-FIRST`, `G-REPO-SEPARATION` | `checks`, `lint` | the goldens of Phase 2 and of P5-3 red at their parent, the expected outputs apart from the code; the green ones in `scripts/red-first-exceptions.txt` |
| `G-DOCS-EXAMPLES` | `checks` | S53: `reference/language.md`'s examples after its two sentences, and `bars.ozen` with D21's `arity` |
| `G-API-EMIT-SAME`, `G-API-ESTIMATES-LAYER` | `checks` | S54: the new diagnostics are the same whatever `--emit` asks, and with the estimates off |

A failing test is not weakened; its cause is found, and a disagreement with §4 is fixed in §4 with its reason.

### 5.2 Self-tests

The cases are written first, at the parent of the change they pin, and fail there (`G-REPO-RED-FIRST`). The
evaluation's checks are outside the repository; their mutation checks are runs of `eval.sh` on a broken copy of the
tool, recorded in the commit message of the task's §9 lines.

| Test | What it decides | Task |
| --- | --- | --- |
| `scripts/test-check-layers.sh`: the cases that wrote `scripts/layer-exceptions.txt` become `finding-fails` (a use of an output from the check layer fails with a file `old-exceptions.txt` beside it); `fresh()` no longer writes a header of exceptions, `no-exceptions-option` (`--exceptions` is a usage error); the last line of the passing cases is `0 findings` | S1, S2 | P1-1 |
| `scripts/test-check-estimates-separate.sh`: its base tree rebuilt without the excepted line, and every case's expected line updated; `found` (a line naming `nominalCutSize` in `core/src/sema.c` fails with `found: core/src/sema.c: …`), `no-file` (the command takes no file), `empty-input` (no file of `core/src` read fails) rewritten without the file of exceptions; the cases of exceptions leave | S3, S4 | P1-2 |
| `G-EV-GONE`; `G-DOCS-ENGLISH` | S5, S6 | P1-1–P1-3 |
| `scripts/test-stdcheck.sh`: `unlisted-ok` (a std whose every definition is listed), `unlisted-action` (an action of `std.prelude` in no list fails, naming it), `unlisted-enum-ignored` (an enum, a type, a property and a source in no list pass), `unlisted-other-module` (a definition of a project's module passes), `unlisted-capability` (a capability listed as `capability` passes), `unlisted-module-unit` (`std.units.jp.cup` listed by its module passes), `unlisted-empty` (no definitions fails) | S7–S10 | P3-1 |
| `G-STD-LISTS` with the third row | S11 | P3-1 |
| `scripts/test-stdcheck.sh`: `sources-reason-japanese` (a `reason` with Japanese fails, naming its line), `sources-query-japanese` (a Japanese query with an English reason passes, with exit 0 and nothing on stderr). Both are on logs the case writes, so they do not depend on the translation; the first fails at the parent, while the second, a bound, passes there, since the parent reads no `reason`, and fails only under S12's break | S12, S13 | P3-2 |
| `scripts/test-rules-docs.sh`: `std-check-codes-ok`, `std-check-codes-wrong` (`TYP901 tooManyCooks` against the std's `SCH101` fails), `std-check-codes-own` (`OZN901 portion` passes), `std-check-codes-name` (`SCH101 bigCrew` fails), `std-check-codes-reference` (a wrong line in a file of `reference/` fails), `std-check-codes-site` (a wrong line in `site/index.html` fails), `std-check-codes-readme` (a wrong line in `cli/README.md` fails), `std-check-codes-empty` (a std without checks fails: no check read), `std-check-codes-empty-input` | S15–S17, S38 | P3-3 |
| `scripts/test-rules-core.sh`, run with `OZEN_OOM_JOBS=1` and `OZEN_OOM_JOBS=3`: the four existing cases (`oom-every-depth`, whose fake test now records its arguments, and the files of the calls are `a/one.ozen` and `a/deep/two.ozen`, in one call at 1 and two at 3; `oom-stack-return`, `oom-failures`, `oom-empty-input`) with the same last lines at both counts; `oom-parallel` (a fake test that records its arguments: the union of the processes' files is every input, each once, in 3 calls), `oom-one-fails` (the third of three processes reports a failure; the `FAIL` line is the `oom` line), `oom-short` (the second of two processes runs fewer files than given; the `FAIL` line names it), `oom-more-jobs-than-inputs` (one input, `OZEN_OOM_JOBS=8`: one process), `oom-jobs-not-a-number` (`OZEN_OOM_JOBS=none` fails). Found at P3-4: the last line alone does not tell a failing process from a short count (both are `oom: 3 checks, 1 failed`), so `oom-one-fails` and `oom-short` also read their `FAIL` line. After P3-4's push, at `OZEN_OOM_JOBS=1` and `3`: `oom-shard-first` (five inputs, `OZEN_OOM_SHARD=1/2`: the first, third and fifth, and the `oom` line names `shard 1/2`), `oom-shard-second` and `oom-shard-every-input-once` (then `2/2` on the same log: every input once over both shards); `oom-shard-not-k-of-n` (`0/2`, `3/2`, `1/0`, `2`, `x/2`, `1/2/3`, ` 1/2` each fail), `oom-shard-empty` (one input, `2/2` fails) | S18, S19, S36 | P3-4 |
| `scripts/test-rules-repo.sh`: `workflows-oom-shard-lost` (`oom-2` runs `1/2` again), `workflows-oom-shard-count` (`1/3` and `2/3`), `workflows-oom-gates` (the gates of `G-CORE-OOM` name only `oom-1`) each fail with an `oom` line; `scripts/test-goals.sh`: `ci-result-every-job` (a goal of the jobs `oom-1,oom-2` read from CI names both), `ci-result-one-job-failed` (the second job failed: the goal fails) | S19 | P3-4 |
| red goldens `safety/allergen-kind-unknown` (S41, with a diner allergic to `wheat`; `--estimates off`; `--format json`), `safety/allergen-kind-other-enum` (S42), `defs/trait-enum-arg` (S43), `safety/allergen-kind-forms` (S55), `safety/allergen-kind-named` (S44, `Allergen<kind: wheat>` and `Allergen< wheat >` with a diner allergic to `wheat`), `modules/allergen-kind-dep` (S45), `bundle/allergen-kind` (S45), `packages/dep-allergen-kind` (S45, the dependency's check shows `TYP013`, the project's does not; red, since the dependency's check gave nothing at the range start); green goldens `safety/allergen-kind-known` (S44), `defs/trait-arg-not-enum` (S56); the three `limits/internal-allergens-*` outputs (S57). The goldens of a project's traits are in `defs/`, not `decl/`: `tests/golden/decl/package.ozen` makes `decl/` one package, so a new file there changes the `build` and `render` of `decl/recipe`, `decl/menu` and `decl/axis-shape-user` (`G-EV-SAME`) | S41–S45, S54–S57 | P2-1 |
| red goldens `linear/list-item-used` (S46; `--estimates off`; `--emit schedule`), `linear/list-used-twice` (S47), `linear/list-by-name` (S51: `mix`, `simmer`, a pipe), `linear/list-alias` (S60), `linear/list-portions` (S52, with `LIN002`), `linear/list-mixture-used` (S50, the mixture used later), `safety/list-raw` (S59); green goldens `linear/list-bound-after-use` (S58), `linear/list-after-combine` (S48), `linear/list-literal-used` (S49), `linear/list-once` (S50, the list alone); the output of `composite/part-forms`, and that of `linear/bound-list-ended` unchanged (§3.1) | S46–S54, S58–S60 | P2-2 |
| `scripts/test-check-limit-pairs.sh` (written at the gate P2-3, `71347fb6`, before `9ef90c42`): `bounded` (a row bounded by an enum of three values at a limit of 3 passes with no pair), `bounded-over` (at a limit of 2 it fails), `bounded-goldens-ignored` (a bounded row's goldens are not read), `bounded-no-enum` (an enum not in its file fails), `bounded-no-reason` (a line without a reason fails), `bounded-no-row` (a bound of no row of `limits.def` fails) | S70 | P2-3 |
| red goldens `safety/allergen-kind-missing` (S61, a diner allergic to wheat; `--estimates off`), `defs/trait-arg-missing` (S61), `safety/allergen-kind-forms` (the `NAM012` of `Allergen<knd: wheat>`, S61), `safety/allergen-kind-trait-parent` (S63; `--format json --emit ir`), `safety/allergen-kind-kept` (S64, S66, annotations), `safety/allergen-kind-kept-flags` (S64, S66, flags, a category and an options' `allow:`), `packages/dep-allergen-kind` (S65, with a diner allergic to wheat and `--allow axisValue`); green goldens `safety/allergen-kind-local-enum` and `modules/trait-enum-arg` (S67), and the additions to `safety/allergen-kind-named`, `safety/allergen-kind-unknown` (S68) and `linear/list-by-name` (S69); `removed/allergen-paren` unchanged in its diagnostics (S62) | S61–S69 | P5-3 |
| `G-DOCS-EXAMPLES`; `grep -c 'TYP013' reference/language.md`, `grep -c 'bound list' reference/language.md` and `grep -c 'bound list' docs/concept.md` each at least 1 more than at `START` | S53 | P2-1, P2-2 |
| `eval.sh --lines` on v0.3.0 and plan 5 against S29's lines; on a copy of `ozen-mutate2.py` whose off run drops `--estimates off`, `layer:` still says 0 and the off line equals the plain one (the break shows in S21's lines, not in S22's) | S21, S22, S29 | P4-1 |
| `eval.sh --check` on §9 | S27, S28 | P4-3 |

### 5.3 Coverage

| S | Aspect | Test or goal | Break it by | Task |
| --- | --- | --- | --- | --- |
| S1 | normal | `G-CORE-LAYERS`; `G-EV-GONE` | keep `PLANS` and the option | P1-1 |
| S2 | not applied | `test-check-layers.sh` `finding-fails` | read a file of exceptions when it is there | P1-1 |
| S3 | normal | `G-CORE-ESTIMATES-SEPARATE`; `G-EV-GONE` | keep the file argument | P1-2 |
| S4 | not applied | `test-check-estimates-separate.sh` `found` | skip `core/src/sema.c` | P1-2 |
| S5 | data | `G-EV-GONE`; `G-DOCS-ENGLISH` | keep the line of `plan-labels.tsv` in the allow list | P1-1–P1-3 |
| S6 | documents | `git grep -n 'layer-exceptions\|excepted' -- docs/gates.md core/README.md` is empty; `G-DOCS-LINKS` | leave the sentence of `docs/gates.md:93` | P1-1 |
| S7 | normal | `test-stdcheck.sh` `unlisted-ok`; `G-STD-LISTS` | print the count of entries in place of definitions | P3-1 |
| S8 | not applied | `test-stdcheck.sh` `unlisted-action` | read actions as listed whatever the lists say | P3-1 |
| S8 | bounds | `test-stdcheck.sh` `unlisted-empty` | pass with no definition read | P3-1 |
| S9 | not applied | `test-stdcheck.sh` `unlisted-enum-ignored`, `unlisted-other-module` | read every kind of every module | P3-1 |
| S10 | data | `test-stdcheck.sh` `unlisted-capability`, `unlisted-module-unit` | compare a unit's bare name only | P3-1 |
| S11 | data | `G-STD-LISTS`; `G-VOCAB-FROZEN` | drop `parboil` from `std-lists.yaml` | P3-1 |
| S12 | not applied | `test-stdcheck.sh` `sources-reason-japanese` | look for Hiragana only | P3-2 |
| S12 | bounds | `test-stdcheck.sh` `sources-query-japanese` | read the queries too | P3-2 |
| S13 | data | `G-STD-SOURCES`; `python3 -c` that loads the search log at `START` and at `HEAD` and compares every field but `reason` (prints `same: 41`) | change a query while translating | P3-2 |
| S14 | documents | `grep -c 'search-log.yaml' .rulesync/rules/overview.md` is 1; `grep -c 'reason.*English' spec/README.md` is 1; `G-REPO-RULESYNC` (the generated files) | edit `CLAUDE.md` without `.rulesync/` | P3-2 |
| S15 | not applied | `test-rules-docs.sh` `std-check-codes-wrong` | compare the names only | P3-3 |
| S15 | bounds | `test-rules-docs.sh` `std-check-codes-empty` | pass when the std has no check | P3-3 |
| S16 | documents | `G-DOCS-REFERENCE` (`std-check-codes`) | keep `TYP901` in `docs/concept.md` | P3-3 |
| S17 | not applied | `test-rules-docs.sh` `std-check-codes-own` | read every `check` line | P3-3 |
| S15 | not applied | `test-rules-docs.sh` `std-check-codes-name` | look the line up by its name only | P3-3 |
| S38 | path | `test-rules-docs.sh` `std-check-codes-reference`, `std-check-codes-site`, `std-check-codes-readme` | read `docs/concept.md` only | P3-3 |
| S18 | normal | `test-rules-core.sh` `oom-parallel`; `G-CORE-OOM` | give every process all the inputs | P3-4 |
| S19 | not applied | `test-rules-core.sh` `oom-one-fails`, `oom-short` | read the first process's line only | P3-4 |
| S18 | bounds | `test-rules-core.sh` `oom-more-jobs-than-inputs` | start `OZEN_OOM_JOBS` processes whatever the inputs | P3-4 |
| S18 | not applied | `test-rules-core.sh` `oom-jobs-not-a-number` | read a count that is not a number as one per CPU | P3-4 |
| S18 | normal | `test-rules-core.sh` `oom-shard-first`, `oom-shard-every-input-once` | ignore `OZEN_OOM_SHARD`, or take contiguous slices | P3-4 |
| S18 | not applied | `test-rules-core.sh` `oom-shard-not-k-of-n`, `oom-shard-empty` | run every input when the shard is not `K/N`, or pass an empty shard | P3-4 |
| S19 | path | `test-rules-repo.sh` `workflows-oom-shard-lost`, `workflows-oom-shard-count`, `workflows-oom-gates`; `G-REPO-WORKFLOWS` | drop a shard's job, or leave the goal in `linux` | P3-4 |
| S19 | path | `test-goals.sh` `ci-result-every-job`, `ci-result-one-job-failed` | read the first CI job of the goal only | P3-4 |
| S36 | path | `test-rules-core.sh`'s existing four cases at `OZEN_OOM_JOBS=1` and `3`; `oom-stack-return` | drop `ASAN_OPTIONS` from the processes' environment | P3-4 |
| S20 | time | `G-EV-CI-TIME` | run the processes one after another | P3-5, P5-4 |
| S21 | normal | `eval.sh --lines` (§5.2); `G-EV-EVAL` | print the all-mutants row in place of the deduplicated one | P4-1 |
| S22 | path | `G-EV-EVAL` (`layer:`) | compare the classes in place of the codes and arguments | P4-1 |
| S22 | not applied | `eval.sh --lines` at plan 5 (`EST013` and `ASM010` differ on and off, and `layer:` still says 0) | count `EST` codes as changes | P4-1 |
| S23 | normal | `eval.sh --lines` at plan 5 against a count made apart (a script that reruns `ozen check --format json` on each mutant of the plain run's `mutants.tsv`, with the estimates on and off, and compares the added infos); `G-EV-EVAL` | count warnings in `infos` | P4-1 |
| S24 | path | `eval.sh --lines` at v0.3.0 (the declared line's errors are 317, review plan56) | read the table "after, not declared" | P4-2 |
| S25 | data | `eval.sh --lines` (the amounts line's total is four times the count of written amounts that `grep -oE` with D12's units finds in the measured samples, before deduplication; the plain totals of S29 stay) | add the amounts to the plain table | P4-1 |
| S26 | normal | `G-EV-EVAL` (the pair lines) | pair by the line before only | P4-2 |
| S27 | data | `G-EV-EVAL` | leave out the off line of one revision | P4-3 |
| S28 | path | `G-EV-EVAL` | compare the count of lines only | P4-3 |
| S29 | data | `eval.sh --lines` (§5.2) | change the order of the classes | P4-1 |
| S37 | path | `G-EV-EVAL` (the check lines); at plan 5 the plain check line names `T4` | drop the check lines from `--lines` | P4-1 |
| S39 | data | `sha1sum "$EVAL/evaluation.md" "$EVAL"/eval-out/*` before and after `G-EV-EVAL` are the same | append to `evaluation.md` in `--lines` | P4-3 |
| S30 | data | `test -s "$EVAL/eval-out/judge-sheet.tsv"` and the sheet has no column of classes (`head -1` names no class), and its rows equal the key's | write the classes into the sheet | P5-4 |
| S31 | path | `G-EV-EVAL`; the pair lines of plan 5 → plan 6 (`lost` 0), and the changed pairs' codes in the file of added diagnostics (each differs by a diagnostic S31 names) | measure plan 6 with the range start's build | P5-4 |
| S32 | documents | `git diff START HEAD -- plans/ozen-authoring-support.md \| grep '^+[^+]' \| grep -cP '[\x{3040}-\x{30ff}\x{4e00}-\x{9fff}]'` is 0, and `git diff --numstat START HEAD -- plans/ozen-authoring-support.md` shows no deleted line | write the new rows in Japanese | P5-1 |
| S33 | path | `G-EV-SAME` at each gate (its allowed lines are those of P2-1 and P2-2) | change a phrase | P1-4, P2-3, P3-5, P5-4 |
| S41 | normal | golden `safety/allergen-kind-unknown` | skip the check for the std's traits | P2-1 |
| S41 | path | golden `safety/allergen-kind-unknown` (`--format json`, a diner allergic to `wheat`) | report at the ingredient's name in place of the argument | P2-1 |
| S42 | not applied | golden `safety/allergen-kind-other-enum` | accept a value of any enum | P2-1 |
| S43 | normal | golden `defs/trait-enum-arg` | check `Allergen` by name only | P2-1 |
| S43 | bounds | golden `defs/trait-enum-arg` (`Tinted<red>` gives nothing) | report every argument | P2-1 |
| S44 | not applied | golden `safety/allergen-kind-known`; `G-EV-SAME` (the 11 inputs with `Allergen<…>`, the inputs with `HeatSource<stovetop>`) | read a capability's mode as an argument | P2-1 |
| S44 | path | golden `safety/allergen-kind-named` (`Allergen<kind: wheat>` and `Allergen< wheat >` carry `wheat`: `SAF004` for a diner allergic to `wheat`) | keep reading the text between the brackets | P2-1 |
| S55 | not applied | golden `safety/allergen-kind-forms` | check only the first argument | P2-1 |
| S56 | not applied | golden `defs/trait-arg-not-enum` | check a requirement's trait too | P2-1 |
| S57 | data | `G-EV-SAME` (the three lines of §9) | leave the `limits` outputs as they were | P2-1 |
| S45 | path | goldens `modules/allergen-kind-dep`, `bundle/allergen-kind` | check in the module that uses the ingredient | P2-1 |
| S45 | path | golden `packages/dep-allergen-kind` | show a dependency's `TYP013` to the project | P2-1 |
| S46 | normal | golden `linear/list-item-used` | keep the position 0 for a list by name | P2-2 |
| S47 | bounds | golden `linear/list-used-twice` | report every food of the list at one position | P2-2 |
| S58 | bounds | golden `linear/list-bound-after-use`; the output of `linear/bound-list-ended`, unchanged | report a food at the binding and again at the use | P2-2 |
| S59 | path | golden `safety/list-raw` | keep `consume` of the mixture at `:4519` | P2-2 |
| S60 | path | golden `linear/list-alias` | name the food by the list's argument text | P2-2 |
| S48 | path | golden `linear/list-after-combine` | mark the foods used when the list is bound | P2-2 |
| S49 | path | golden `linear/list-literal-used` | give a written list the list's position | P2-2 |
| S50 | not applied | goldens `linear/list-once`, `linear/list-mixture-used` | report each food of a list at its first use | P2-2 |
| S51 | path | golden `linear/list-by-name` (`mix`, `simmer`, `both \|> combine`) | fix `combine` only | P2-2 |
| S52 | bounds | golden `linear/list-portions` (a portion within what is left; one beyond, `LIN002`) | consume a portion as a whole | P2-2 |
| S53 | documents | §5.2's grep; `G-DOCS-EXAMPLES` | leave `reference/language.md` as it is | P2-1, P2-2 |
| S54 | path | `G-API-EMIT-SAME`; `G-API-ESTIMATES-LAYER`; the goldens' runs with `--estimates off` and `--emit schedule` | report the list's `LIN001` only when the IR is emitted | P2-1, P2-2 |
| S70 | bounds | `test-check-limit-pairs.sh` `bounded`, `bounded-over`; `G-CORE-LIMIT-PAIRS` | pass a bounded row whatever its enum's values (the case `bounded-over` passes) | P2-3 |
| S70 | not applied | `test-check-limit-pairs.sh` `bounded-no-enum`, `bounded-no-reason`, `bounded-no-row` | accept a line of `limit-bounds.txt` whose enum, reason or row is not found | P2-3 |
| S61 | normal | goldens `safety/allergen-kind-missing`, `defs/trait-arg-missing` | report the missing argument for an ingredient's parent only (the trait's and the part's `arity` are lost) | P5-3 |
| S61 | bounds | golden `safety/allergen-kind-forms` (`Allergen<knd: wheat>`: `NAM013` and `NAM012`) | count a named argument of no parameter as the parameter's | P5-3 |
| S62 | not applied | golden `removed/allergen-paren`'s diagnostics; `G-EV-SAME`; the std's `dirt allergen : Allergen` (no golden gives a `NAM012` for it) | check a parent written with parentheses (`removed/allergen-paren` gains two `NAM012`) | P5-3 |
| S63 | path | golden `safety/allergen-kind-trait-parent` | read only a declaration's own parents (`decl_allergens` without its walk of traits) | P5-3 |
| S64 | normal | goldens `safety/allergen-kind-kept`, `safety/allergen-kind-kept-flags` | `core/src/levels.c` fixing the severity of `SAF` only | P5-3 |
| S65 | path | golden `packages/dep-allergen-kind` | `core/src/levels.c` fixing the severity of `SAF` only (the dependency's `TYP013` is hidden from the project) | P5-3 |
| S66 | not applied | goldens `safety/allergen-kind-kept`, `safety/allergen-kind-kept-flags` (`Tinted<blue>` hidden, then a warning) | mark the argument of every trait | P5-3 |
| S67 | path | goldens `safety/allergen-kind-local-enum`, `modules/trait-enum-arg` | look the enum up in the declaring module (`k->mod`) in place of the trait's (`trait.mod`, `core/src/defcheck.c`) | P5-3 |
| S68 | path | goldens `safety/allergen-kind-named` (`contains:` and a mixture), `safety/allergen-kind-unknown` (the mixture's `allergens: []`) | drop the allergens of `contains:` (`add_decl_allergens` in `add_contains_traits`) | P5-3 |
| S69 | path | golden `linear/list-by-name` (`discard`, `store`, a project's `combine: true`) | give a list by its name the position 0, as at the range start (the range start's build gives none of the three `LIN001`) | P5-3 |
| S34 | data | `G-EV-SURFACE` at each gate | touch `core/src/plan.c` | P1-4, P2-3, P3-5, P5-4 |
| S40 | data | `G-EV-PUBLIC` at each gate | name `$EVAL`'s real path in P4-3's commit message | P1-4, P3-5, P4-4, P5-4, P5-5 |
| S35 | time | `G-EV-TIME` | build the range end with `-O0` | P1-4, P3-5, P5-4 |

The coverage check (after P0-1 and at P5-3; nothing and 0):

```bash
diff <(sed -n '/^## 4\./,/^## 5\./p' plans/ozen-evaluation.md | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' plans/ozen-evaluation.md | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)
sed -n '/^## 8\./,/^## 9\./p' plans/ozen-evaluation.md | grep '^- ' | grep -vc 'Reason a command cannot decide:'
```

The machine checks cover the subtractions, the gates, the evaluation's lines and their reproduction, and the
boundaries; §8 holds what a person judges: the mutants, a dish's specification, outside recipes, and which item of
§4.6 the next review takes first.

The independent audit of the draft (2026-12-15, a subagent that read §1, §4, §8, the lists of §3, the tools and the
repository at the range start, with the checklist of aspects and probes in a scratch folder) gave 31 findings (6 high,
14 medium, 11 low). 29 were taken, 2 answered:

- Taken: `core/README.md` inside `G-EV-SURFACE` (1): §0, S34. `malformed` counts `scripts/layers.txt` too (2): D6, S1,
  §5.1. A push of `plans/` only has no `ci.yml` run (3): `G-EV-CI`, `G-EV-CI-TIME`, S20. Eight unlisted definitions,
  not ten (`cup` is listed) (4): §3, D7, S11, P3-1. C11's row stays and gets a note (5): D15, S32. The count of OOM
  processes set from outside, the existing cases at two counts (6, 25): D10, S18, S36, §5.2, R3. The stray file's name
  (7): D6, §5.2. Twelve cases, and the separate check's base tree (8): §3, §5.2. The separate check's lines and PICK
  (9): D6, S3, §5.1. 6-5 has an S item (11): S37. The units `gou`, `pinch`, `dash`, `L` (12): D12, S25. The layer rule
  over every diagnostic but `ASM010` and `EST`, and the tool keeping arguments and infos (13): S22, P4-1. One form of
  line, with `unread` (14): D14, S29. `eval.sh`'s writes, `$OZEN`, `--sheet`, the stratified sheet (15): D14, S30, S39,
  §8. The end's conditions (16): P5-5. The overview's wording (17): D8, S14. The line of a refused `reason` and the
  pick (18): S12, §7. `Holding`, `cc` and the unit entries settled (19): §3, §3.1. Both directions of a std check and
  the files read (20): D9, S15, S38. Sections A and C of the authoring list (21): D15. L4's wording (22). §3.1's
  expectation for P1-1 (23). Modules starting with `std.`, and the other kinds in S9's case (24): D7, S9, §5.2. P4-2's
  condition from the record's pairs (26): §3, P4-2. P1-2's `G-REPO-SELFTEST-COVERAGE` (27). The name of the timed input
  (28): S35. No personal path in the range (30): `G-EV-PUBLIC`, S40. `docs/gates.md` has no paragraph of
  `G-STD-LISTS`, so P3-1 adds none; `spec/README.md` says a `reason` is English (31): P3-1, D8, S14.
- Answered: `cut(roughChop)` is still estimated at `nominalCutSize`'s 30 mm (10) — not so at the range start: probe
  `p6now/nom` gives `617..1179 s` for both `cut(roughChop)` and `cut(roughChop, 3 mm)` and `1152..1980 s` for
  `cut(roughChop, 30 mm)` (plan 5's D6, S7); the property is still declared, read by no estimate. P5-2 still maps every
  line of the findings to a row of §4.6 or a decision. A goal that the numbers of §9's end appear in its evaluation
  lines (29) — it would check this file's own text, which a goal of the plan does not do; §8 keeps the reading.

The second audit (2026-12-15, a subagent that read the parts of D19 and D20 and built prototypes of both fixes in a
scratch folder) gave 16 findings (4 high, 7 medium, 5 low); all were taken:

- High: the list parameter marks the mixture used (`:4519`), a false `LIN001` and a missed `SAF001` (1): D20, S50,
  S59, §3. The kind read from the text lets `Allergen<kind: wheat>`, `Allergen<wheat, milk>` and `Allergen<wheat |
  milk>` pass (2): D19, S44, S55. A dependency's `TYP013` is not shown, and `--allow` hides both fixes (3): D19, S45,
  L17. The three `limits` inputs write 67 made-up kinds (4): §3, D19, S57, L3, R6.
- Medium: the food's name at the list's argument comes from the item nodes the value keeps (5): D20, S60. One
  diagnostic per position is the fix's own stop, not a rule of the core (6): D20, S47. A food reported at the binding is
  not reported again (7): D20, S58. A portion in a list used by its name gives `LIN002` (8): D20, S52. S34 without
  `tests/golden/` (9). Green goldens in a commit of their own (10): D4, §6. D19 holds for parents only; a requirement's
  `Allergen<…>` is L16 (11): D19, S56.
- Low: a parameter that is not an enum is not checked (12): S56. The only path of a list by its name, with the pipe
  (13): §3.1, S51. `docs/concept.md` too (14): S53, §7. `G-API-ESTIMATES-LAYER` in P2-2 (15). S31's set of changes
  (16).

The audit of P5-3 (2026-12-15, a subagent that read §1, §4, §8, the lists of §3, the self-tests written and `eval.sh`,
and tried its probes on builds of the range start and of `HEAD` and on three broken copies of the core) gave 11
findings (4 high, 4 medium, 3 low); 9 were taken, each fault fixed with its goldens first (D21), and 2 answered:

- High: a trait written without its arguments (`ingredient Bar : Grain, Allergen`, a part's `traits: Allergen`, a
  project's `Tinted`) passed and carried no allergen (H1): D21, S61, S62, `2a2ff150`. An `Allergen<wheat>` written as
  a trait's parent (`trait Gluten : Allergen<wheat>`, and a trait of that trait) did not reach the food, where a
  trait's `Hazard` does (H2): D21, S63, `6dbf96fc`. `@allow(axisValue)`, `@warn(axisValue)`, `--allow axisValue` and
  `--warn axisValue` silenced `Allergen<wheet>`'s `TYP013`, against `docs/concept.md`'s "The `Hazard` and `Allergen`
  rules cannot be relaxed by settings" (H3): D21, S64 to S66, L17, `4236ed89`. No golden held that an argument's enum
  is looked up in the trait's module: replacing `trait.mod` by `k->mod` in `core/src/defcheck.c` passed every golden
  (H4): S67, the goldens `safety/allergen-kind-local-enum` and `modules/trait-enum-arg`.
- Medium: `Allergen<kind: wheat>` and `Allergen< wheat >` through `contains:` and a mixture, and the IR's `allergens:
  []` of a mixture of `Allergen<wheet>`'s food, were not pinned (M1): S68. `scripts/limit-bounds.txt` and the change of
  `G-CORE-LIMIT-PAIRS` at the gate P2-3 (`71347fb6`, `9ef90c42`) had no S item, row or file of this plan (M2): S70,
  §5.1, §5.2, §7. §8's first item asked for a reading of `TYP013`'s and `NAM013`'s text without showing it (M3): §8
  now shows the sentences the renderer draws in English and Japanese. `discard`, `store` and a project's action with
  `combine: true` given a bound list by its name were not pinned (M4): S69.
- Low: `packages/dep-allergen-kind` had no diner allergic to wheat (L2): it gained one, and D21 changed its output
  (§9). Answered: L1 is held by H4's goldens (`modules/trait-enum-arg`, `safety/allergen-kind-local-enum`), which
  read an argument's enum in the trait's module. L3 is small: `scripts/goals.py` already fails a goal of a CI job
  that left no artifact, so it gets no case of its own.

---

## 6. Phases and tasks

Each phase gate runs `G-EV-PUSH`, `G-EV-SAME`, `G-EV-SURFACE`, `G-EV-PUBLIC`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads
`G-EV-CI` before the next phase. Reports name each platform: "Linux: goals pass. macOS, iOS, Android, WebAssembly: in
CI". A test's mutation check (§5.3, "Break it by") is part of each task's done condition: the break makes the test
fail and the undo makes it pass, recorded as a self-test case or one line of the commit message. A task outside the
repository (Phase 4) commits its tool changes nowhere in the repository; it writes §9's lines and names the tools'
changes in that commit's message. A task that changes outputs (Phase 2) writes their `- Changed output:` lines in §9 before
its phase gate; its red expected outputs, its green goldens and its code are three commits, in that order, and the
green commit's SHA is a line of `scripts/red-first-exceptions.txt` (D4).

### Phase 0 — start

| ID | Task | Done when |
| --- | --- | --- |
| P0-1 | Commit this file and the overview item (``- `plans/ozen-evaluation.md`: the evaluation and the summary of the campaign (plan 6); goals `G-EV-*`. In progress.``, generated files included); record the range start and the 11 not-run goals in §9; the confirmation of §3.1 for P0-1 | the range start equals `git rev-parse HEAD~1` at that commit; `grep -c 'ozen-evaluation.md' .rulesync/rules/overview.md` is 1; `G-EV-LINT`; the two commands of §5.3 give nothing and 0 |
| P0-2 | Phase gate (push of the start) | `G-EV-CI` |

### Phase 1 — the subtractions

| ID | Task | Done when |
| --- | --- | --- |
| P1-1 | The exceptions leave `scripts/check-layers.py`, with `scripts/layer-exceptions.txt`, its cases and the sentences of `docs/gates.md` and `core/README.md`; the row of `G-CORE-LAYERS`; the confirmation of §3.1 (D6, S1, S2, S5, S6) | its cases fail at the parent and pass; `G-CORE-LAYERS`; `G-REPO-SELFTESTS`; `G-REPO-SELFTEST-COVERAGE`; `G-DOCS-LINKS`; S6's command |
| P1-2 | The exceptions leave `scripts/check-estimates-separate.py`, with `scripts/estimates-separate-exceptions.txt` and its cases; the row of `G-CORE-ESTIMATES-SEPARATE` (D6, S3, S4) | its cases fail at the parent and pass; `G-CORE-ESTIMATES-SEPARATE`; `G-REPO-SELFTESTS`; `G-REPO-SELFTEST-COVERAGE` |
| P1-3 | `scripts/plan-labels.tsv` and its line of `scripts/japanese-allowed.txt` leave (D6, S5) | `G-DOCS-ENGLISH`; `G-EV-GONE` is `gone: 0 0` after P1-1 to P1-3 |
| P1-4 | Phase gate | `G-EV-PUSH`, `G-EV-SAME`, `G-EV-SURFACE`, `G-EV-TIME`, `G-EV-GONE`, `G-EV-CI` |

### Phase 2 — the fixes of the two safety holes

| ID | Task | Done when |
| --- | --- | --- |
| P2-1 | D19: the red goldens of §5.2, then the green ones, each in a commit; the check in `parents` of `core/src/defcheck.c` and the kind read from the parsed argument (`allergen_written` in `core/src/sema.c`); the line of the green commit in `scripts/red-first-exceptions.txt`; the sentences of `reference/language.md` and `docs/concept.md`; the changed outputs (the three `limits` inputs and the red goldens) as `- Changed output:` lines of §9; the confirmation of §3.1 (D19, S41–S45, S53–S57) | its goldens fail at the parent and pass; `G-CORE-GOLDEN`; `G-REPO-RED-FIRST`; `G-REPO-SEPARATION`; `G-DOCS-EXAMPLES`; `G-API-EMIT-SAME`; `G-API-ESTIMATES-LAYER`; `G-EV-SAME` with the lines of §9 |
| P2-2 | D20: the red goldens of §5.2, then the green ones, each in a commit; in `core/src/sema.c`, the item nodes kept in a bound list's value, the list's argument as the position of each food in `combine`, the stop at the first food used, the skip of a food reported at the binding, and no `consume` of a list parameter's mixture (`:4519`); the line of the green commit; the sentences of `reference/language.md` and `docs/concept.md`; the changed outputs in §9; the confirmation of §3.1 (D20, S46–S54, S58–S60) | its goldens fail at the parent and pass; `G-CORE-GOLDEN`; `G-CORE-LEDGER`; `G-CORE-STATE`; `G-REPO-RED-FIRST`; `G-REPO-SEPARATION`; `G-DOCS-EXAMPLES`; `G-API-EMIT-SAME`; `G-API-ESTIMATES-LAYER`; `G-EV-SAME` with the lines of §9 |
| P2-3 | Phase gate | `G-EV-PUSH`, `G-EV-SAME`, `G-EV-SURFACE`, `G-EV-TIME`, `G-EV-PUBLIC`, `G-EV-CI` |

### Phase 3 — the gates

| ID | Task | Done when |
| --- | --- | --- |
| P3-1 | `tools/stdcheck/lists.py --unlisted` with its cases first; the eight entries of `spec/coverage/std-lists.yaml`; the third row of `G-STD-LISTS` (D7, S7–S11) | its cases fail at the parent and pass; `G-STD-LISTS`; `G-VOCAB-FROZEN`; `G-REPO-SELFTESTS`; `G-REPO-SELFTEST-COVERAGE` |
| P3-2 | The check of a `reason` in `tools/stdcheck/sources.py` with its cases first; the 41 `reason` lines in English; the pick of `scripts/rules_build.py`; the sentence of `spec/README.md`; the overview's exception item, generated (D8, S12–S14) | its cases fail at the parent and pass; `G-STD-SOURCES`; S13's and S14's commands; `G-DOCS-ENGLISH`; `G-REPO-RULESYNC` |
| P3-3 | `scripts/rules_docs.py std-check-codes` with its cases first; `docs/concept.md:571`; the row of `G-DOCS-REFERENCE`; the confirmation of §3.1 (D9, S15–S17, S38) | its cases fail at the parent and pass; `G-DOCS-REFERENCE`; `G-REPO-SELFTESTS` |
| P3-4 | `G-CORE-OOM` in parallel processes, with its cases first; the confirmation of §3.1; after its push, the shards and the jobs `oom-1` and `oom-2`, with their cases first (D10, S18, S19) | its cases fail at the parent and pass; `G-CORE-OOM` on this machine (its time before and after in the commit message), with and without `OZEN_OOM_SHARD`; `G-REPO-SELFTESTS`; `G-REPO-WORKFLOWS`; `G-REPO-SELFTEST-COVERAGE` |
| P3-5 | Phase gate | `G-EV-PUSH`, `G-EV-SAME`, `G-EV-SURFACE`, `G-EV-TIME`, `G-EV-CI`, `G-EV-CI-TIME` |

### Phase 4 — the evaluation (outside the repository, and §9)

| ID | Task | Done when |
| --- | --- | --- |
| P4-1 | `eval.sh --lines`: the plain, off and amounts tables, the column `infos`, the `layer:` and check lines, the English lines, `$OZEN`, no write to `evaluation.md`; `ozen-mutate2.py` keeps each mutant's added diagnostics with arguments and infos in a file of its own, and the amounts rewrite behind an option that the plain run does not pass; the confirmation of §3.1 (D11, D12, D14, S21–S23, S25, S29, S37) | §5.2's runs of P4-1; S29's two lines; the broken copy's run |
| P4-2 | The declared table (`ozen-mutate3.py`, `defined`, `full`) and the pairs (D13, S24, S26) | `eval.sh --lines` at v0.3.0 gives the declared errors 317; the plain pair lines equal those computed apart from the record's `mutants.tsv` (§3) |
| P4-3 | `eval.sh --check` and `--sheet`; the lines of the six revisions and their pairs in §9 (S27, S28, S39) | `G-EV-EVAL`; S39's command |
| P4-4 | Phase gate (a push of `plans/` only) | `G-EV-EVAL`, `G-EV-CI` (`agents.yml`) |

### Phase 5 — the record, the audit and the end

| ID | Task | Done when |
| --- | --- | --- |
| P5-1 | The rows of D15 in `plans/ozen-authoring-support.md`, and the note on C11 (S32) | S32's command; `G-DOCS-ENGLISH` |
| P5-2 | §4.6 retaken at `HEAD` (each probe of §3 rerun; a row that no longer reproduces names the commit that closed it), with every line of the campaign's findings mapped to a row of §4.6 or a decision of this or an earlier plan; the summary sent to the review outside the repository (its revision 7 gains a line of plan 6's result and §4.6's list) (D16) | each probe of §3 rerun with its output in the commit message; the mapping in the commit message names every line of the findings; the two commands of §5.3 |
| P5-3 | Audit: a subagent reads §1, §4, §8, the lists of §3, the self-tests written and `eval.sh`, and lists claims and aspects missing from §5.3 and items of §8 a command could decide; each is added or answered at the end of §5.3, and a fault it finds is fixed with its test first | the two commands of §5.3 give nothing and 0; the goals of each fix |
| P5-4 | Last gate: the lines of plan 6 (the range end) in §9, the judging sheet (S30, S31); then, in this order, `G-EV-PUSH`, `G-EV-SAME`, `G-EV-SURFACE`, `G-EV-TIME`, `G-EV-GONE`, `G-EV-EVAL`; push | the six goals; `G-EV-CI`; `G-EV-CI-TIME`; S30's and S31's commands |
| P5-5 | The commit that records the end in §9, moves this file to a line of `plans/README.md` and removes the overview item; push (D18) | `G-EV-PUSH` before the move; after it, `test ! -e plans/ozen-evaluation.md`, `grep -c 'ozen-evaluation' .rulesync/rules/overview.md` is 0, `grep -c 'ozen-evaluation.md.*§4.6' plans/README.md` is 1, `grep -c 'G-EV-' ci/goals.tsv` is 0, `G-EV-PUBLIC`, and `G-EV-CI` |

---

## 7. Dependencies and files

| ID | Depends on | Files |
| --- | --- | --- |
| P0-1 | — | this file, `.rulesync/rules/overview.md`, the generated agent files |
| P0-2 | P0-1 | — (push) |
| P1-1 | P0-2 | `scripts/check-layers.py`, `scripts/test-check-layers.sh`, `scripts/layer-exceptions.txt`, `ci/goals.tsv` (the row of `G-CORE-LAYERS`), `docs/gates.md` (one sentence), `core/README.md` (one sentence) |
| P1-2 | P0-2 | `scripts/check-estimates-separate.py`, `scripts/test-check-estimates-separate.sh`, `scripts/estimates-separate-exceptions.txt`, `ci/goals.tsv` (the row of `G-CORE-ESTIMATES-SEPARATE`) |
| P1-3 | P0-2 | `scripts/plan-labels.tsv`, `scripts/japanese-allowed.txt` |
| P1-4 | P1-1–P1-3 | — (push) |
| P2-1 | P1-4 | `core/src/defcheck.c`, `core/src/sema.c` (`allergen_written`, the callers of `ozni_sema_allergen_kind`), `tests/golden/safety`, `tests/golden/defs`, `tests/golden/modules`, `tests/golden/bundle`, `tests/golden/packages`, `tests/golden/limits/internal-allergens-*.out`, `scripts/red-first-exceptions.txt`, `reference/language.md`, `docs/concept.md` (one sentence each), this file (§9) |
| P2-2 | P2-1 | `core/src/sema.c`, `tests/golden/linear`, `tests/golden/safety`, `tests/golden/composite/part-forms.out`, `scripts/red-first-exceptions.txt`, `reference/language.md`, `docs/concept.md` (one sentence each), this file (§9) |
| P2-3 | P2-1, P2-2 | the push; the gate's fix of `G-CORE-LIMIT-PAIRS` (S70): `scripts/check-limit-pairs.py`, `scripts/limit-bounds.txt`, `scripts/test-check-limit-pairs.sh` |
| P3-1 | P2-3 | `tools/stdcheck/lists.py`, `scripts/test-stdcheck.sh`, `spec/coverage/std-lists.yaml`, `ci/goals.tsv` (a row of `G-STD-LISTS`) |
| P3-2 | P3-1 | `tools/stdcheck/sources.py`, `scripts/rules_build.py` (the pick of `std-sources`, `:166`), `scripts/test-stdcheck.sh`, `spec/sources/search-log.yaml`, `spec/README.md` (one sentence), `.rulesync/rules/overview.md`, the generated agent files |
| P3-3 | P2-3 | `scripts/rules_docs.py`, `scripts/test-rules-docs.sh`, `docs/concept.md`, `ci/goals.tsv` (a row of `G-DOCS-REFERENCE`) |
| P3-4 | P2-3 | `scripts/rules_core.py`, `scripts/test-rules-core.sh`; after its push, `ci/jobs.txt`, `.github/workflows/ci.yml`, the row of `G-CORE-OOM`, `scripts/rules_repo.py`, `scripts/test-rules-repo.sh`, `scripts/goals.py`, `scripts/test-goals.sh`, `docs/gates.md`, `CONTRIBUTING.md` |
| P3-5 | P3-1–P3-4 | — (push) |
| P4-1 | P3-5 | outside the repository: `$EVAL/eval.sh`, `$EVAL/../../scripts/ozen-mutate2.py` (the file of added diagnostics, the amounts) |
| P4-2 | P4-1 | outside the repository: `$EVAL/eval.sh`, `$EVAL/../../scripts/ozen-mutate3.py` (read only, called as it is) |
| P4-3 | P4-2 | `$EVAL/eval.sh`; this file (§9) |
| P4-4 | P4-3 | — (push) |
| P5-1 | P4-4 | `plans/ozen-authoring-support.md` |
| P5-2 | P4-4 | this file (§4.6); outside the repository, the review |
| P5-3 | P5-1, P5-2 | this file; for its findings (D21): `core/src/defcheck.c`, `core/src/sema.c`, `core/src/ctx.h`, `core/src/ctx.c`, `core/src/levels.c`, `tests/golden/safety`, `tests/golden/defs`, `tests/golden/modules`, `tests/golden/packages/dep-allergen-kind`, `tests/golden/linear/list-by-name.*`, `scripts/red-first-exceptions.txt`, `reference/language.md`, `docs/concept.md` |
| P5-4 | P5-3 | this file (§9); `$EVAL/eval-out/` |
| P5-5 | P5-4 | this file, `plans/README.md`, `.rulesync/rules/overview.md`, the generated agent files |

P1-1, P1-2 and P1-3 touch files of their own but `ci/goals.tsv`, where P1-1 and P1-2 change different rows, and can run
beside each other. P3-1 and P3-2 share `scripts/test-stdcheck.sh` and run in order; P3-3 and P3-4 run beside them (P3-1
and P3-3 change different rows of `ci/goals.tsv`, P3-1 and P1-1 different paragraphs of `docs/gates.md`). P5-1 and
P5-2 run beside each other.

---

## 8. Handed to the user

- The two safety holes of §4.6 are fixed here (L1 by D19, L2 by D20, and the audit's three of D21); whether their messages read well to a cook, and whether to open a plan at once for L5's field of safety written twice and for L16's `Allergen<…>` that a type's requirement does not read (L3's wash of an allergy that a long name dropped is no longer reached since `7ca021c9`, §4.6). The sentences the renderer draws (`node` on `renderers/lib/names.mjs`'s `diagText` with the std's phrases, 2026-12-15; no fallback, error or unresolved phrase), each at the food's trait: `TYP013 ["AllergenKind", "wheet"]` "AllergenKind has no value wheet" / "AllergenKind に wheet という値はありません"; `NAM013 ["Allergen", "milk"]` "Allergen has no argument named milk" / "Allergen に milk という引数はありません"; `NAM012 ["Allergen", "kind"]` "Allergen is missing the argument kind" / "Allergen に引数 kind が足りません"; and `LIN001` at the list's argument naming the food — Reason a command cannot decide: the wording's clarity and the order of the next plans are a person's reading and choice, which the goldens pin but do not judge.
- The declared table's 12 lost rewrites (§4.6, L18): whether a mixture that `dissolve` makes keeps each food's cut (`form: pieces(…)`) beside `dissolved`, or a dish's specification states the cut in another way, and whether that change comes right after the safety holes, before the other rows of §4.6 — Reason a command cannot decide: what a dissolved food's type keeps of its earlier states is a choice of the language's vocabulary (plan 2's D16 and D24), and its place among the next plans is a choice of scope; `G-EV-EVAL` pins the 12, not what they should be.
- The judging sheet of the plain table at the range end (`$EVAL/eval-out/judge-sheet.tsv`, the key apart; a sample of the mutants stratified by kind and class): for each sampled mutant, whether it is a mistake a cook could make and whether the diagnostic would help — Reason a command cannot decide: whether a rewrite is a plausible mistake is a person's judgement, which review plan56's 6-7 leaves to the owner.
- A dish's specification written from the dish rather than from the program's types, and recipes from outside the project (6-6, 6-8) — Reason a command cannot decide: both need a person to write or to clear the rights of a recipe.
- Which of the rows of §4.6 and of D15 the next review takes, and in what order — Reason a command cannot decide: it is a choice of scope and of where the layers stop.
- Whether the conclusion of the evaluation (§9's end) states the campaign's effect fairly: the share of the mutants caught without a declaration, the off table, the lost pairs — Reason a command cannot decide: the numbers are checked by `G-EV-EVAL`, but what they mean for the paper is the owner's reading.

---

## 9. Record

Only five kinds of line: the range start, the phase gates, the changed outputs (`- Changed output: PATH | CONTEXT |
REASON`, as plan 5's, written by the task of Phase 2 that changes them), the evaluation's lines and the end. Facts found while
working change §3, §4 and §5 directly.

- Range start: 054c8e891f17136ca47a2da4cd5e6aafdd961644
- Not run on this machine (`G-EV-PUSH`), the 11 goals of CI-only tools:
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
- Phase gate P0: push `aa74fe3f` (the start); ci.yml run 49452598531 and agents.yml run 49452598516 succeeded.
- Phase gate P1: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-EV-SAME` `compare: 2356 contexts, 73911 runs, 0 differ, 0 allowed, 0 stale`; `G-EV-SURFACE` empty; `G-EV-TIME` `time: ok`; `G-EV-GONE` `gone: 0 0`; push `8e143edc`; ci.yml run 49464925914 and agents.yml run 49464926010 succeeded.
- Phase gate P2: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-EV-SAME` `compare: 2388 contexts, 74952 runs, 0 differ, 759 allowed, 0 stale`; `G-EV-SURFACE` empty; `G-EV-TIME` `time: ok`; `G-EV-PUBLIC` `0` and `0`; push `bb1fec43`; ci.yml run 49489747209 and agents.yml run 49489747109 succeeded.
- Phase gate P3: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-EV-SAME` `compare: 2388 contexts, 74952 runs, 0 differ, 759 allowed, 0 stale`; `G-EV-SURFACE` empty; `G-EV-TIME` `time: ok`; push `a0a786cf`; ci.yml run 49509576194 and agents.yml run 49509576126 succeeded; `G-EV-CI-TIME` `linux: 40 min slow or failed` (`G-CORE-OOM` 29 min of it), so `G-CORE-OOM` moves to jobs of its own before the last gate.
- Phase gate P3, after the OOM jobs, and P4 (one push): `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-EV-EVAL` `eval: 74 lines, 74 reproduced, 0 differ` and `layer: 6 revisions, 3573 mutants, 11 changed by the estimates`; push `6eda7bcb`; ci.yml run 49526132416 and agents.yml run 49526132196 succeeded; `G-EV-CI-TIME` `ci-time: 11 min (linux) ok` (oom-1 11 min, oom-2 10 min; the runner has 4 CPUs).
- Evaluation: v0.3.0 7ec73d2a | plain | 473 | 74 | 83 | 17 | 20 | 0 | 2 | - | 16 | 69 | 192 | 0 | 46
- Evaluation: v0.3.0 7ec73d2a | off | 473 | 74 | 83 | 17 | 20 | 0 | 2 | - | 16 | 69 | 192 | 0 | -
- Evaluation: v0.3.0 7ec73d2a | declared | 473 | 74 | 83 | 17 | 20 | 0 | 2 | 113 | 8 | 11 | 145 | 0 | -
- Evaluation: v0.3.0 7ec73d2a | amounts | 220 | 0 | 0 | 0 | 0 | 0 | 0 | - | 0 | 0 | 220 | 0 | -
- Evaluation check: v0.3.0 7ec73d2a | plain | folders with errors before any rewrite: T4 (2 errors)
- Evaluation check: v0.3.0 7ec73d2a | plain | files no entry reaches: none
- Evaluation check: v0.3.0 7ec73d2a | declared | recipes declared: 30; not declared: none
- Evaluation check: v0.3.0 7ec73d2a | declared | before the rewrites: the declarations change no folder's diagnostics
- Evaluation layer: v0.3.0 7ec73d2a | 579 mutants, 11 changed by the estimates (info SCH003)
- Evaluation: C2 a51bfe06 | plain | 473 | 74 | 83 | 17 | 20 | 0 | 2 | - | 16 | 69 | 192 | 0 | 46
- Evaluation: C2 a51bfe06 | off | 473 | 74 | 83 | 17 | 20 | 0 | 2 | - | 16 | 69 | 192 | 0 | -
- Evaluation: C2 a51bfe06 | declared | 473 | 74 | 83 | 17 | 20 | 0 | 2 | 113 | 8 | 11 | 145 | 0 | -
- Evaluation: C2 a51bfe06 | amounts | 220 | 0 | 0 | 0 | 0 | 0 | 0 | - | 0 | 0 | 220 | 0 | -
- Evaluation check: C2 a51bfe06 | plain | folders with errors before any rewrite: T4 (2 errors)
- Evaluation check: C2 a51bfe06 | plain | files no entry reaches: none
- Evaluation check: C2 a51bfe06 | declared | recipes declared: 30; not declared: none
- Evaluation check: C2 a51bfe06 | declared | before the rewrites: the declarations change no folder's diagnostics
- Evaluation layer: C2 a51bfe06 | 579 mutants, 0 changed by the estimates
- Evaluation: plan2 5b2ac2f7 | plain | 473 | 76 | 83 | 17 | 20 | 0 | 2 | - | 16 | 68 | 191 | 0 | 46
- Evaluation: plan2 5b2ac2f7 | off | 473 | 76 | 83 | 17 | 20 | 0 | 2 | - | 16 | 68 | 191 | 0 | -
- Evaluation: plan2 5b2ac2f7 | declared | 473 | 76 | 83 | 17 | 20 | 0 | 2 | 111 | 9 | 3 | 152 | 0 | -
- Evaluation: plan2 5b2ac2f7 | amounts | 220 | 0 | 0 | 0 | 0 | 0 | 0 | - | 0 | 0 | 220 | 0 | -
- Evaluation check: plan2 5b2ac2f7 | plain | folders with errors before any rewrite: T4 (2 errors)
- Evaluation check: plan2 5b2ac2f7 | plain | files no entry reaches: none
- Evaluation check: plan2 5b2ac2f7 | declared | recipes declared: 30; not declared: none
- Evaluation check: plan2 5b2ac2f7 | declared | before the rewrites: the declarations change no folder's diagnostics
- Evaluation layer: plan2 5b2ac2f7 | 579 mutants, 0 changed by the estimates
- Evaluation: plan3 fb88e8d2 | plain | 476 | 78 | 84 | 15 | 20 | 0 | 5 | - | 85 | 4 | 185 | 0 | 48
- Evaluation: plan3 fb88e8d2 | off | 476 | 78 | 84 | 15 | 20 | 0 | 5 | - | 85 | 4 | 185 | 0 | -
- Evaluation: plan3 fb88e8d2 | declared | 476 | 78 | 84 | 15 | 20 | 0 | 5 | 108 | 13 | 2 | 151 | 0 | -
- Evaluation: plan3 fb88e8d2 | amounts | 232 | 0 | 0 | 0 | 0 | 0 | 0 | - | 0 | 0 | 232 | 0 | -
- Evaluation check: plan3 fb88e8d2 | plain | folders with errors before any rewrite: T4 (2 errors)
- Evaluation check: plan3 fb88e8d2 | plain | files no entry reaches: none
- Evaluation check: plan3 fb88e8d2 | declared | recipes declared: 30; not declared: none
- Evaluation check: plan3 fb88e8d2 | declared | before the rewrites: the declarations change no folder's diagnostics
- Evaluation layer: plan3 fb88e8d2 | 582 mutants, 0 changed by the estimates
- Evaluation: plan4 70b73ed6 | plain | 508 | 83 | 91 | 16 | 21 | 0 | 5 | - | 92 | 4 | 196 | 0 | 47
- Evaluation: plan4 70b73ed6 | off | 508 | 83 | 91 | 16 | 21 | 0 | 5 | - | 92 | 4 | 196 | 0 | -
- Evaluation: plan4 70b73ed6 | declared | 508 | 83 | 91 | 16 | 21 | 0 | 5 | 113 | 13 | 2 | 164 | 0 | -
- Evaluation: plan4 70b73ed6 | amounts | 248 | 0 | 0 | 0 | 0 | 0 | 0 | - | 11 | 0 | 237 | 0 | -
- Evaluation check: plan4 70b73ed6 | plain | folders with errors before any rewrite: T4 (2 errors)
- Evaluation check: plan4 70b73ed6 | plain | files no entry reaches: none
- Evaluation check: plan4 70b73ed6 | declared | recipes declared: 32; not declared: none
- Evaluation check: plan4 70b73ed6 | declared | before the rewrites: dishLunch: the declarations change the diagnostics: added nothing; removed info TYP041 ["misoSoup", "Miso", "5..6 %", "5.146..6.25 %", "possible"]
- Evaluation layer: plan4 70b73ed6 | 627 mutants, 0 changed by the estimates
- Evaluation: plan5 c6ec49a7 | plain | 508 | 83 | 91 | 16 | 21 | 0 | 5 | - | 92 | 14 | 186 | 0 | 47
- Evaluation: plan5 c6ec49a7 | off | 508 | 83 | 91 | 16 | 21 | 0 | 5 | - | 92 | 4 | 196 | 0 | -
- Evaluation: plan5 c6ec49a7 | declared | 508 | 83 | 91 | 16 | 21 | 0 | 5 | 113 | 13 | 6 | 160 | 0 | -
- Evaluation: plan5 c6ec49a7 | amounts | 248 | 0 | 0 | 0 | 0 | 0 | 0 | - | 11 | 0 | 237 | 0 | -
- Evaluation check: plan5 c6ec49a7 | plain | folders with errors before any rewrite: T4 (2 errors)
- Evaluation check: plan5 c6ec49a7 | plain | files no entry reaches: none
- Evaluation check: plan5 c6ec49a7 | declared | recipes declared: 32; not declared: none
- Evaluation check: plan5 c6ec49a7 | declared | before the rewrites: dishLunch: the declarations change the diagnostics: added nothing; removed info TYP041 ["misoSoup", "Miso", "5..6 %", "5.146..6.25 %", "possible"]
- Evaluation layer: plan5 c6ec49a7 | 627 mutants, 0 changed by the estimates
- Evaluation pairs: v0.3.0 -> C2 | plain | 473 | 0 | 0 | 0
- Evaluation pairs: v0.3.0 -> C2 | off | 473 | 0 | 0 | 0
- Evaluation pairs: v0.3.0 -> C2 | declared | 473 | 0 | 0 | 0
- Evaluation pairs: v0.3.0 -> C2 | amounts | 220 | 0 | 0 | 0
- Evaluation pairs: C2 -> plan2 | plain | 467 | 4 | 2 | 0
- Evaluation pairs: C2 -> plan2 | off | 467 | 4 | 2 | 0
- Evaluation pairs: C2 -> plan2 | declared | 467 | 28 | 13 | 12
- Evaluation pairs: C2 -> plan2 | amounts | 220 | 0 | 0 | 0
- Evaluation pairs: plan2 -> plan3 | plain | 470 | 75 | 70 | 0
- Evaluation pairs: plan2 -> plan3 | off | 470 | 75 | 70 | 0
- Evaluation pairs: plan2 -> plan3 | declared | 470 | 8 | 4 | 0
- Evaluation pairs: plan2 -> plan3 | amounts | 220 | 0 | 0 | 0
- Evaluation pairs: plan3 -> plan4 | plain | 475 | 0 | 0 | 0
- Evaluation pairs: plan3 -> plan4 | off | 475 | 0 | 0 | 0
- Evaluation pairs: plan3 -> plan4 | declared | 475 | 0 | 0 | 0
- Evaluation pairs: plan3 -> plan4 | amounts | 232 | 0 | 0 | 0
- Evaluation pairs: plan4 -> plan5 | plain | 508 | 10 | 0 | 0
- Evaluation pairs: plan4 -> plan5 | off | 508 | 0 | 0 | 0
- Evaluation pairs: plan4 -> plan5 | declared | 508 | 4 | 0 | 0
- Evaluation pairs: plan4 -> plan5 | amounts | 248 | 0 | 0 | 0
- Evaluation: plan6 f74e1b73 | plain | 508 | 83 | 91 | 16 | 21 | 0 | 5 | - | 92 | 14 | 186 | 0 | 47
- Evaluation: plan6 f74e1b73 | off | 508 | 83 | 91 | 16 | 21 | 0 | 5 | - | 92 | 4 | 196 | 0 | -
- Evaluation: plan6 f74e1b73 | declared | 508 | 83 | 91 | 16 | 21 | 0 | 5 | 113 | 13 | 6 | 160 | 0 | -
- Evaluation: plan6 f74e1b73 | amounts | 248 | 0 | 0 | 0 | 0 | 0 | 0 | - | 11 | 0 | 237 | 0 | -
- Evaluation check: plan6 f74e1b73 | plain | folders with errors before any rewrite: T4 (2 errors)
- Evaluation check: plan6 f74e1b73 | plain | files no entry reaches: none
- Evaluation check: plan6 f74e1b73 | declared | recipes declared: 32; not declared: none
- Evaluation check: plan6 f74e1b73 | declared | before the rewrites: dishLunch: the declarations change the diagnostics: added nothing; removed info TYP041 ["misoSoup", "Miso", "5..6 %", "5.146..6.25 %", "possible"]
- Evaluation layer: plan6 f74e1b73 | 627 mutants, 0 changed by the estimates
- Evaluation pairs: plan5 -> plan6 | plain | 508 | 0 | 0 | 0
- Evaluation pairs: plan5 -> plan6 | off | 508 | 0 | 0 | 0
- Evaluation pairs: plan5 -> plan6 | declared | 508 | 0 | 0 | 0
- Evaluation pairs: plan5 -> plan6 | amounts | 248 | 0 | 0 | 0
- Phase gate P5 (the last): `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-EV-SAME` `compare: 2408 contexts, 75482 runs, 0 differ, 1286 allowed, 0 stale`; `G-EV-SURFACE` empty; `G-EV-TIME` `time: ok`; `G-EV-GONE` `gone: 0 0`; `G-EV-EVAL` `eval: 87 lines, 87 reproduced, 0 differ` and `layer: 7 revisions, 4200 mutants, 11 changed by the estimates`; `G-EV-PUBLIC` `0` and `0`; push `3379f4f0`; ci.yml run 49543022411 and agents.yml run 49543022343 succeeded; `G-EV-CI-TIME` `ci-time: 11 min (oom-1) ok`; the judging sheet of plan 6 has 66 rows.
- End (2026-12-15): the exceptions of the layer and separation checks and the unread list of plans are gone; a parent trait's argument is checked against its enum (`Allergen<wheet>` is `TYP013`, a written name or spaces no longer make another kind, a missing argument is `NAM012`), a trait's allergen reaches its foods, and the checks of `Allergen`'s argument keep their severity; a bound list's foods are used where the list is used (`LIN001`, `LIN002`); `G-STD-LISTS` reads both ways, the search log's reasons are English, the documents' `check` codes match the std's, a limit that a std enum bounds is named in `scripts/limit-bounds.txt`, and `G-CORE-OOM` runs in parallel in the jobs `oom-1` and `oom-2` (the linux job from 40 to 61 minutes down to 11). The evaluation of seven revisions is in §9: the plain table catches 212 of 473 rewrites at v0.3.0 and 308 of 508 from plan 4 on; the estimates change no rewrite from C2 on. Left for the owner (§4.6, §8): L18, the 12 rewrites the declared table loses from plan 2 on because `dissolve` erases the cut; the rest of L17 (a diner's `allergies` and `LIN001` can still be allowed); the lid, evaporation and the visibility of the estimates' names.
- Changed output: tests/golden/composite/part-forms.ozen | * | `boundC`'s mixture of its bound list `xs` is no longer used by `combine(xs)`, so the raw rice it holds is `SAF001 ["Rice", "raw"]` at `combine(xs)`, as `caseH`'s written list is (D20, S59, R6's second kind)
- Changed output: tests/golden/linear/list-item-used.ozen | * | new golden: `combine(both)` after `fry(pork, 5 min)` is `LIN001 ["pork"]` at `both`, and the raw pork of the mixture `SAF001`, with the estimates off and with `--emit schedule` (D20, S46, S54)
- Changed output: tests/golden/linear/list-used-twice.ozen | * | new golden: a second `combine(both)` is one `LIN001 ["diced"]` at `both` (D20, S47)
- Changed output: tests/golden/linear/list-by-name.ozen | * | new golden: `mix(both)`, `simmer(both, 10 min)`, `both |> combine`, `discard(both)`, `store(both)` and a project's action with `combine: true` after `fry(pork, 5 min)` are `LIN001 ["pork"]` at `both` (D20, S51, S69)
- Changed output: tests/golden/linear/list-alias.ozen | * | new golden: `combine(same)` after `let same = both` names the food `pork`, its text in `both`'s literal (D20, S60)
- Changed output: tests/golden/linear/list-portions.ozen | * | new golden: a bound list holding `pork / 2` beside the other half gives nothing; one holding the whole `pork` after `pork / 2` was used is `LIN002 ["pork", "100 g", "50 g"]` at `both` (D20, S52)
- Changed output: tests/golden/linear/list-mixture-used.ozen | * | new golden: the mixture `combine(both)` makes, simmered later, gives no `LIN001` (D20, S50)
- Changed output: tests/golden/safety/list-raw.ozen | * | new golden: a raw `Sprout` that only a bound list combines is `SAF001`, with the estimates on and off (D20, S59)
- Changed output: tests/golden/limits/internal-allergens-exact.ozen | * | its 16 made-up kinds `Allergen<k1>` to `Allergen<k16>` are each `TYP013 axisValue ["AllergenKind", "kN"]` and carry no allergen, so the limit of 16 allergens is not reached (D19, S57, R6: an input written to break the rule the fix adds)
- Changed output: tests/golden/limits/internal-allergens-over.ozen | * | its 17 made-up kinds are each `TYP013` and carry no allergen; the `MAC005` of the limit is gone (D19, S57, R6)
- Changed output: tests/golden/limits/internal-allergens-twice.ozen | * | the 34 made-up kinds of its two ingredients are each `TYP013` and carry no allergen; the `MAC005` of the limit is gone (D19, S57, R6)
- Changed output: tests/golden/safety/allergen-kind-unknown.ozen --options wheatFree | * | new golden: `Allergen<wheet>` is `TYP013 ["AllergenKind", "wheet"]` and the food carries no allergen, nor does a mixture of it (D19, S41, S68)
- Changed output: tests/golden/safety/allergen-kind-other-enum.ozen | * | new golden: `Allergen<red>` of a project's `enum Color` is `TYP013 ["AllergenKind", "red"]` (D19, S42)
- Changed output: tests/golden/defs/trait-enum-arg.ozen | * | new golden: a project's `Tinted<blue>` is `TYP013 ["Color", "blue"]` as a parent of an ingredient and of a trait (D19, S43)
- Changed output: tests/golden/safety/allergen-kind-forms.ozen | * | new golden: `Allergen<wheat, milk>` and `Allergen<knd: wheat>` are `NAM013`, `Allergen<knd: wheat>` also `NAM012 ["Allergen", "kind"]`, and two alternatives in one argument (`wheat`, `milk`) are `TYP013` (D19, S55, D21, S61)
- Changed output: tests/golden/safety/allergen-kind-named.ozen --options wheatFree | * | new golden: `Allergen<kind: wheat>` and `Allergen< wheat >` carry `wheat`, also through `contains:` and a mixture, so a diner allergic to wheat gets `SAF004` (D19, S44, S68)
- Changed output: tests/golden/modules/allergen-kind-dep | * | new golden: the `TYP013` of an ingredient used by two recipes of another module is reported once, in its module (D19, S45)
- Changed output: tests/golden/bundle/allergen-kind.ozen | * | new golden: the `TYP013` is reported once through a bundle (D19, S45)
- Changed output: tests/golden/packages/dep-allergen-kind | * | new golden: a dependency's own check shows its `TYP013`, and so does the project's, since D21 shows a dependency's check of `Allergen`'s argument (D19, S45, D21, S65)
- Changed output: tests/golden/packages/dep-allergen-kind deps/bakery/bread.ozen | * | new golden: the dependency's file checked on its own is `TYP013` (D19, S45)
- Changed output: tests/golden/packages/dep-allergen-kind --options wheatFree | * | new golden context: with a diner allergic to wheat, the project's check shows the dependency's `TYP013`, where it gave nothing (D21, S65, L17)
- Changed output: tests/golden/packages/dep-allergen-kind --options wheatFree --allow axisValue | * | new golden context: `--allow axisValue` is `SAF002` and the dependency's `TYP013` stays an error (D21, S64, S65)
- Changed output: tests/golden/removed/allergen-paren.ozen | * | `Fu`'s trait `WheatFood : Allergen(wheat)` now carries `wheat` to `Fu` (the IR's `allergens`), as `UdonC`'s own `Allergen(wheat)` does; the two `SYN018` are unchanged (D21, S62, S63)
- Changed output: tests/golden/safety/allergen-kind-missing.ozen --options wheatFree | * | new golden: a parent `Allergen`, a trait's parent `Allergen` and a part's `traits: Allergen` are `NAM012 ["Allergen", "kind"]`, and the foods carry no allergen (D21, S61)
- Changed output: tests/golden/defs/trait-arg-missing.ozen | * | new golden: a project's `Tinted` without its argument is `NAM012 ["Tinted", "c"]` as a parent and a part's trait, and `Tinted<knd: red>` `NAM013` and `NAM012` (D21, S61)
- Changed output: tests/golden/safety/allergen-kind-trait-parent.ozen --options wheatFree | * | new golden: a food of `trait Gluten : Allergen<wheat>`, or of a trait of it, carries `wheat`: `SAF004` at it, at a food that contains it and at a mixture, and the IR's `allergens` `["wheat"]` (D21, S63)
- Changed output: tests/golden/safety/allergen-kind-kept.ozen --options wheatFree | * | new golden: `@allow` and `@warn` on `Allergen`'s `TYP013`, `NAM012` and `NAM013` are `SAF002` and the errors stay; a project's `Tinted<blue>` is still hidden (D21, S64, S66)
- Changed output: tests/golden/safety/allergen-kind-kept-flags.ozen --options wheatFree --allow axisValue | * | new golden: `--allow axisValue` is `SAF002` and `Allergen<wheet>`'s `TYP013` stays an error; `Tinted<blue>` is hidden (D21, S64, S66)
- Changed output: tests/golden/safety/allergen-kind-kept-flags.ozen --options wheatFree --warn axisValue | * | new golden: `--warn axisValue` is `SAF002` and `Allergen<wheet>`'s `TYP013` stays an error; `Tinted<blue>` is a warning (D21, S64, S66)
- Changed output: tests/golden/safety/allergen-kind-kept-flags.ozen --options wheatFree --allow TYP --allow NAM | * | new golden: the categories are `SAF002` and `Allergen`'s `TYP013` and `NAM012` stay errors (D21, S64)
- Changed output: tests/golden/safety/allergen-kind-kept-flags.ozen --options lax | * | new golden: an options' `allow: [axisValue, arity]` is `SAF002` and `Allergen`'s `TYP013` and `NAM012` stay errors (D21, S64)
- Changed output: tests/golden/safety/allergen-kind-local-enum.ozen --options wheatFree | * | new golden: a project's `enum AllergenKind { wheet }` is `NAM006`, and `Allergen<wheet>` is still `TYP013 ["AllergenKind", "wheet"]` (D19, S67)
- Changed output: tests/golden/modules/trait-enum-arg | * | new golden: a module's own `enum Color { blue }` beside an imported `Tinted<c: Color>` leaves `Tinted<blue>` `TYP013 ["Color", "blue"]` and `Tinted<red>` nothing (D19, S67)

---

## 10. Risks

- **R1. A gate made stricter fails on the range start's tree**: the reverse lists (D7) and the check of a `reason`
  (D8) fail until their data are written. Each task writes its cases first, then the data, then the row, so no commit
  with the row is red.
- **R2. The runner's CPUs**: if the CI's runner has fewer CPUs than expected, the parallel `G-CORE-OOM` gains little;
  §3.1 confirms at P3-4, and the fallback is a job of its own, which keeps the linux job short and adds one job to the
  wall time of a push. Taken after P3-4's push: two jobs of halves (D10); if one still takes more than 30 minutes,
  a third shard is a job `oom-3` and `3` in the jobs' `OZEN_OOM_SHARD`, which `G-REPO-WORKFLOWS` holds.
- **R3. Memory of parallel sanitized runs**: four processes of `ozen_oom_test` under sanitizers at once may exceed the
  runner's memory. P3-4 reads the job's log at the gate; if a process is killed, the step of the linux job sets
  `OZEN_OOM_JOBS` to half the CPUs, and `G-EV-CI-TIME` decides whether that is fast enough.
- **R4. A revision the tools cannot read**: the samples' form changed in plans 2 to 4 (actions, notation, `dish`); a
  tool that fails at one revision gives a `not measured` line (§3.1) rather than a changed tool that would also change
  the counts of the other revisions.
- **R5. The tools outside the repository change after the plan**: the lines of §9 are reproducible only with the tools
  as P4-3 left them. The commit message of P4-3 names the tools' state (their files' hashes, not their paths), and the
  review keeps them.
- **R6. A fix that reaches more than it means to**: D19 reads every trait argument and D20 every list used by a name,
  so a tracked input may change beyond the probes (a capability's modes read as an argument, a list a recipe meant to
  reuse). `G-EV-SAME` shows every such output; one that is not a fault the fix was made for is a fault of the fix, not a
  line of §9. Two kinds of change are the fixes' own and are lines: an input written to break the rule the fix adds (the
  three `limits` inputs that reach the allergen limit with made-up kinds), and a false report the fix removes (the
  mixture's `LIN001` of `:4519`) with what it lets through. L3 and L5 stay open (D16); §8 puts their choice first, and the
  index line of this plan names §4.6.
- **R7. The search log loses meaning in translation**: a `reason` restates what was searched and why no source was
  accepted. S13's command holds every other field, and the translation keeps each fact (dates, counts, the names of
  sources) as written.
