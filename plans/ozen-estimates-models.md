# The models of the estimates: written times, the size a cut has, whole thickness, the order by heating time, the rise of a liquid, windows of waiting and sources (plan 5)

- Written: 2026-12-14
- Source: the review `ozen-structure-redesign.md` (outside the repository): revision 7 (R7.1, the row of plan 5;
  R7.3, P56-Q2 to P56-Q7, P56-Q12 and P34-10; W4, plan 5 after plan 4), revision 2 (F6, and F8's S15). Its
  trials for plans 5 and 6 are cited as "review plan56" (`trials/campaign-r7/plan56.md`, §2's rows 5-1 to 5-10, with
  probes in `plan56-evidence/probes`); the probes rerun at the range start are cited as "probe NAME", those written
  for this plan as "probe `p5now/NAME`", those of the audit as "probe `audit7/NAME`", all kept in a scratch folder,
  not in the repository. What earlier plans sent here: plan 2's D11 (N-5, the nominal cut sizes;
  `991eba6f:plans/ozen-states-effects.md`), plan 3's D5, D19 and §1 (the windows of waiting, the lid, the initial
  `temp` of meats, boiled water that cools; `b0ccedbc:plans/ozen-ledger-safety.md`), plan 4's D5 and D10 (whether a
  dish is still hot, evaporation, the volume after cooking; `plans/README.md`), and the campaign's
  `trials/campaign-r7/findings.md` (the time of `G-CORE-OOM`) and `plan34.md` (§4, the window of waiting).
- Repository: `atsuki-seo/Ozen`, on `main`, after plan 4 (`plans/README.md`, `ozen-dish-type.md`, range end
  `fcd5d98d`; the file moved to the index at `70b73ed6`) and the release `0.5.0` (the tag `v0.5.0` at `ef8b4ed0`, the
  range start of this plan).
- Rules: `.rulesync/rules/overview.md` (layers: "an estimate never decides a type or whether there is an error; it
  changes only `ASM010`, the codes of `EST` and the times", `G-API-ESTIMATES-LAYER`; gates; plans; publishing),
  `docs/gates.md` (goals, tiers, the comparison of outputs, the variants of the estimates), `reference/estimates.md`,
  `estimates/README.md` (the version of the package is raised by hand). The standing goals of C2 and plans 2 to 4
  (`G-API-ESTIMATES-LAYER`, `G-EST-ORACLE`, `G-CORE-ESTIMATES-SEPARATE`, `G-API-EMIT-SAME`, `G-CORE-LEDGER`, the time
  codes of `core/src/diag_times.def`) are prerequisites and are not redefined here.

## 0. How to read this plan

- This plan changes the estimates' outputs only: `ASM010`, the codes of `EST`, the times, the line `estimates
  version=… sources=…` and the definitions of the package `estimates`. It ends when every output that differs between
  the range start and `HEAD` (before the bump of the estimates' version) is a line of §9 with its reason, and nothing
  else differs (`G-EM-SAME`). The comparison runs the range start's build on the range start's inputs and `HEAD`'s
  build on `HEAD`'s inputs, paired by path (`scripts/compare-outputs.py --base-inputs`), over the goldens, the samples
  and the renderer inputs.
- The language's outputs do not change (R7.1). `stdlib/` does not change (`G-EM-SURFACE`), and for every input the
  range does not change, every output with the estimates off (`check`, its JSON, `debug ir`, `debug schedule`, `check
  --record` and `build`) is the same as at the range start until the bump of the estimates' version, with no
  exception (`G-EM-LANG`); the bump then changes the field `estimates.version` of the JSON, which the program prints
  with the estimates off too (§3). The package's names are visible to the language with the estimates off (§3), so no
  name of the range start leaves the package or the registry: `enum Hardness` and `property nominalCutSize` stay,
  read by no estimate, and no code is retired. The changes a project could see with the estimates off are the other
  way, and `G-EM-LANG` does not cover them, since no input of the range start writes them: the names `shortHeating`
  and `hazardWait` become known to `@allow`, `--allow` and the options' levels, as every new code does (D17); and the
  names the package gains (`riseTime`, `waitLimit` and the source `cdcPreventingFoodPoisoning`) stay visible with the
  estimates off, so a reference to one, `NAM001` at the range start, now passes (S80, D16, D18).
- The work is in stages: **R** (refresh: no output changes, Phase 1), the inputs of the model (Phase 2: times and
  `ASM010` change), the new judgements of the estimates (Phase 3), then sources, prose, the bump of the estimates'
  version and the end (Phase 4) (D4).
- Each task ends in a command whose result decides it. The goals `G-EM-*` (§5) check only what the plan reaches; none
  of them counts decisions or lines of this file. A rule that outlives the plan is a row of `ci/goals.tsv` (§5.1).
- §2's decisions were settled by the review (revision 7: W4, R7.1, and R7.3's P56-Q2 to P56-Q5, P56-Q12 and P34-10,
  all taken as recommended by the owner on 2026-12-12) or by plan 2's D11, or, where the review left them to the
  start of the plan (W8: P56-Q7, and the details below), decided here by recommendation in the campaign at the range
  start, with no individual confirmation: every decision was decided by recommendation in the campaign at once. None
  is left open. Where R7.1's "the language's outputs do not change" meets plan 3's D19 or P56-Q2 (the lid, evaporation,
  the removal of a name the language sees), R7.1 wins, as the coordinator of the campaign decided on 2026-12-14 (D14,
  D15, D12).
- Facts of the range start changed six items of the review: plan 3's whole size is the longest dimension of a food,
  not its thickness (D8); `direct` is the time to `done`, which a field of the target already writes (D7); the nominal
  cut sizes cannot move into the std (plan 2's D11), so the one size of a cut is the IR's (D6); the lid that
  evaporation reads would be an argument of the std (plan 3's D19), which R7.1 excludes (D14, D15); the package's
  names are visible to the language with the estimates off, so `Hardness` and `nominalCutSize` stay and no code is
  retired (D6, D12, D17); and R7.1 does not plan a model of cooling, which plan 3 named for the windows of waiting
  (D13). §3 lists them; D5 lists what this plan
  does not do and why.
- Two independent audits (41 findings on the first draft, 16 on the second; §5.3, end) shaped D9, D10, D12, D16, D17
  and D19, the code `EST014 hazardWait`, `G-EM-LANG` and S items of every section.
- A mutation check is kept as a self-test case, or as one line of the commit message when it breaks the
  implementation. §9 holds only the range start, the phase gates, the changed outputs and the end.
- Words: a **context** and a **path** are those of `scripts/compare-outputs.py` (`docs/gates.md`); the **paths with
  the estimates off** are `check.estimates-off`, `check.json.estimates-off`, `debug.ir.estimates-off`,
  `debug.schedule.estimates-off`, the two P1-5 adds, `check.record.estimates-off` and `build.estimates-off`, and
  `bundle.estimates-off`, which P4-3 adds (`bundle --estimates off` in each package). A
  **leaf** is a food that is not a mixture, or one food of a mixture. A **heating step** is a step whose action's
  effect raises `doneness` (`simmer`, `fry`, `boil`, `parboil`, `boilFromCold`, `deepFry`, `cookRice`, and a project's
  action of that kind); its **target** is the value of `doneness` its effect gives. A **leaf's time** is the time the
  estimates give a leaf to reach a value of `doneness` by an action (D9). A **liquid** is a leaf with the trait
  `Liquid` whose `form` is not `foam` and whose `temp` is not `frozen` (plan 4's D8). A **waiting step** is a step of
  an action with `waits: true` (`rest` in the std). The **estimates' properties** are `riseTime` and `waitLimit` of the
  package `estimates` (D16).

---

## 1. Goal and scope

**Goal.** The estimates say more of what a recipe leaves out, and read only what the language decided. A heating
step written with a time too short for its food is reported (F6, S15); a cut written without a size is estimated at
the size the IR gives it, not at a second size of the estimates (N-5); a whole food is estimated at its own
thickness; the order of adding compares the times the foods need, not a rank of hardness; an `until:` step includes
bringing its cold liquid to the boil; a hazardous food left waiting for hours is reported. The data of the package
carry their sources, and its version becomes `0.2.0`. The language's outputs do not change.

### In scope

The row of plan 5 in R7.1 (F6, the whole thickness, `heating.direct`, the order by each leaf's heating time, the rise
of a medium, sources, the windows of waiting), P56-Q2 to P56-Q5, P56-Q7 and P56-Q12, and what plans 2 to 4 sent
here, by name:

- **Written times against the estimate** (5-1, F6, F8's S15): `EST013` (D11).
- **The size of a cut** (N-5, plan 2's D11): the IR's size; `nominalCutSize` stays, checked and read by no estimate
  (D6).
- **`heating.direct`** (5-3, P56-Q3): the time to `done` (D7).
- **The thickness of a whole food** (5-2): a field `thickness` of the estimates (D8).
- **One time of a leaf** in the core, with `scripts/es-oracle.py` as its one independent copy; the unused modes
  `--ir-base` and `--until-base` of `scripts/check-estimates-layer.py` leave (D9).
- **The rise of a step's liquids** (5-6) in the time of an `until:` step: the property `riseTime` (D10).
- **The order of adding** (5-4, P56-Q4) by each leaf's time: the field `hardness` leaves, `enum Hardness` stays
  unread (D12).
- **The windows of waiting** (P34-10, plan 3's D5): `EST014` and the property `waitLimit` (D13).
- **The estimates' properties and their checks** (D16), **the new codes** (D17).
- **Sources** (5-8, P56-Q7): every value of the package has `@source`, the search is logged, and accepted sources are
  declared in the package (D18).
- **The version of the package `estimates`** (5-10, P56-Q12): `0.2.0`, raised by hand at the end; the goldens write
  it as a placeholder (D19).
- **`G-EM-LANG`'s paths**: `scripts/compare-outputs.py` gains `check.record.estimates-off` and `build.estimates-off`
  (D3).
- **The layer mark `P5`** of `scripts/check-layers.py` (D20).
- **The documents and lists**: `reference/estimates.md`, `reference/diagnostics.md`, `reference/ai-guide.md`,
  `reference/language.md` (an example and a row of the removed forms), `estimates/README.md`, `docs/concept.md`,
  `docs/gates.md`, `spec/sources/search-log.yaml`, the phrases.

### Out of scope (why)

- **The lid** (P56-Q6, plan 3's D19): an argument of the std's `simmer` would change the std's signature, the IR, the
  steps, the record, the renderers' input and `REC002` of every `simmer`, which R7.1 excludes; it goes to plan 6's list
  of candidates (D14).
- **Evaporation** (5-7): with no written lid, a rule would either never fire or assume an uncovered pot the recipe did
  not state; it goes to plan 6's list of candidates with the lid (D15).
- **Heating data keyed by medium** (5-5, R11): the std's heating actions each have one medium already (`simmer`,
  `boil`, `parboil` and `boilFromCold` water, `deepFry` oil, `fry` a pan), so keys by medium would change every
  section and golden without changing an estimate, and the std's `Egg` shows that the action carries more than the
  medium (a cracked egg simmered, `3..5 min`, against a whole egg boiled, `10..12 min`) (D5).
- **The rise of a liquid in a written time**: whether a written `simmer(…, 15 min)` counts the time to bring its
  liquid to the boil is not written; adding the rise there would report recipes that write the time after the boil,
  or change a written time (D10).
- **A model of cooling** (R7.1: "not planned"), and so: whether a dish is still hot (plan 4's D10), boiled water that
  cools before `boil` (plan 3's §1), and a hot food cooling through the danger zone. The windows of waiting count the
  written waits without it (D13).
- **The waits the schedule makes** (between a `make` and its plate, or a dish made early): they are the scheduler's
  choices, and reading them would put an estimate after the schedule, which the layers place to its right (D13).
- **The initial `temp` of the std's meats** (`room`, plan 3's §1): the windows do not read `temp`, and `stdlib/` does
  not change (D13).
- **The package's names seen by the language** (§3): that `estimates` is visible in every module with the estimates
  off is a hole in the layers; it goes to plan 6's list of candidates, and this plan removes no name of the package and
  retires no code (D6, D12, D17).
- **Browning, the speed of cooling, solubility** (R7.1): not planned.
- **The phase of a mixture** (`EST002`): plan 4 declared it in `dish`; `EST002` is unchanged.
- **The cost of `G-CORE-OOM`** (`findings.md`, 1.6 times slower after plan 3): the cost is the ledger's (plan 3's
  volumes and the tracking of leaves), which this plan does not touch; it goes to plan 6 with the other measures, and
  this plan reads the CI job `linux`'s time at each gate (R5).
- **A model's diagnostic below a warning for a possible violation** (an overlap of ranges): the new judgements report
  only definite ones (P56-Q5, D11).
- **`VERSION`, `stdlib/`, `schemas`, `bindings`**: unchanged; v0.6.0 is published after this plan, in its own step of
  the campaign (R7.1, D2).
- **`spec/vocab` and the other frozen folders**: `G-VOCAB-FROZEN` keeps them.

---

## 2. Decisions

### D1. Where to work, commits and pushing [decided]

- **Decision:** on `main`, as `.rulesync/rules/overview.md` says. Each phase ends with a gate that runs
  `scripts/goals.sh --push-local`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads the CI runs of the push
  before the next phase. Expected outputs and the code that produces them are separate commits
  (`G-REPO-SEPARATION`); a new test fails at the parent of the commit that makes it pass (`G-REPO-RED-FIRST`).
  (2026-12-14, settled by the repository's rules.)

### D2. Version [decided]

- **Decision:** `VERSION`, `stdlib/` (with `stdlib/package.ozen`), `schemas` and `bindings` do not change in the range
  (`G-EM-SURFACE`); the version of the package `estimates` goes from `0.1.0` to `0.2.0` by hand, in one commit after
  the last comparison of outputs (P4-5, D19), as `estimates/README.md` asks when a model or a value changes. The new
  codes are rows of the registry, whose JSON the schema already holds, so no schema changes. (2026-12-12, R7.1 and
  P56-Q12: 0.6.0 is the release after this plan, estimates 0.2.0 at its end; the commit decided by recommendation in
  the campaign, 2026-12-14: after the last `G-EM-SAME`, so that the comparison does not list every output that prints
  the version; `stdlib/` whole, since no decision of this plan touches the std.)

### D3. Goal prefix, range start, the comparison and the form of the goals [decided]

- **Decision:** the goals are `G-EM-*` (R7.1); the range start is the `HEAD` just before the commit that starts this
  plan, recorded in §9; the changed outputs are the `- Changed output:` lines of §9. `G-EM-SAME` compares the range
  start's build on the inputs of a worktree of the range start with `HEAD`'s build on `HEAD`'s inputs, over
  `tests/golden`, `samples` and `renderers/test/inputs`. `G-EM-LANG` runs the same comparison with no allowed line and
  wants no difference in the paths with the estimates off for any input the range does not change (`git diff --quiet
  START HEAD` on the input); P1-5 adds the paths `check.record.estimates-off` (`check --record --estimates off`) and
  `build.estimates-off` (`build --estimates off`) to `scripts/compare-outputs.py`, with a case of its self-test.
  `G-EM-TIME` times the range start on its own inputs. The plan's own goals are the commands of §5, run by hand at the
  tasks and the phase gates; none is a row of `ci/goals.tsv`. The rules this plan leaves are rows of standing goals
  (§5.1). (Decided by recommendation in the campaign, 2026-12-14; reason: the form of plan 4's D3, which ran green
  through four gates; `G-EM-SAME`, `G-EM-LANG`, `G-EM-SURFACE` and `G-EM-TIME` read §9 of this file, and
  `G-REPO-NO-PLAN-DEPS` forbids a row that reads `plans/`; `G-EM-LANG` holds R7.1 with no exception, as the coordinator
  decided on 2026-12-14; a rewritten input moves the positions of its diagnostics, so it is compared by `G-EM-SAME`'s
  lines instead; `check --record` and `build` carry verdicts that no path with the estimates off printed.)

### D4. Order of the stages [decided]

- **Decision:** R (Phase 1: the mark `P5`, one time of a leaf, the unused modes, the placeholder of the estimates'
  version, the two paths of `G-EM-LANG`; no output changes) → the inputs of the model (Phase 2: the size of a cut,
  `direct`, the whole thickness, the rise; times and `ASM010` change) → the new judgements (Phase 3: written times,
  the order, the windows) → Phase 4 (sources, prose, the last gate, the bump, the end). Each phase ends at a gate
  (D1). The goldens are red between the commit of a task's new expected outputs and the commit of its implementation,
  as `G-REPO-SEPARATION` and `G-REPO-RED-FIRST` require; every other commit is green. A new golden that is green when
  it is added (it pins a behaviour the plan keeps) gets its line in `scripts/red-first-exceptions.txt`, with its
  reason, in a commit after the one that adds the golden. An existing golden whose output a task changes is not made
  again under a new name: it is a changed output of §4.10 and §9. (Decided by recommendation in the campaign,
  2026-12-14; reason: the judgements read a leaf's time, so its inputs (size, thickness, `done`) come first; the order
  needs the same time as the written times; the sources change the line `sources=` of every output, so they come
  last before the bump; plan 4's D4 for the red commits.)

### D5. Scope against plans 4 and 6, and what is not planned [decided]

- **Decision:** the rows of §1. Not planned in the campaign, recorded here: the heating data keyed by medium (5-5),
  the rise in a written time, a model of cooling (with whether a dish is still hot and boiled water that cools),
  browning and solubility. Sent to plan 6's list of candidates: the lid (D14), evaporation (D15), the package's names
  that the language sees (D12), and the cost of `G-CORE-OOM` with the measures. Plan 4 keeps the phase of a dish
  (`liquid`). (2026-12-12, R7.1 and P56-Q2: "§9's four lines (heating, order, media, evaporation) and the sources;
  browning, cooling and solubility not planned"; narrowed by recommendation in the campaign, 2026-12-14: the media
  keys change no estimate (each std heating action has one medium, and the egg's two sections differ by the egg's
  form, §3); the rise is kept where no time is written (D10); the windows are kept without cooling (D13); the lid and
  evaporation leave by R7.1, as the coordinator decided on 2026-12-14; the cost of `G-CORE-OOM` is the ledger's, plan
  3's code, which no task here touches.)

### D6. The size of a cut (N-5) [decided]

- **Decision:** the estimates take the thickness of a leaf in pieces from its state in the IR, `pieces(style, size)`,
  whether the size was written or is the default of `cut` (`3 mm`); a leaf in pieces without a size (`tear`) counts
  as `at` thick, as at the range start. No estimate reads `property nominalCutSize` (`nominal`,
  `core/src/estimate.c:159`, leaves); the property stays in `estimates/prelude.ozen` with its lang items
  (`nominalCutSize`, `CutStyle`) and its checks (`EST010`, `EST012`), as at the range start, and `estimates/README.md`
  and `reference/estimates.md` say that no estimate reads it; a project's own `property nominalCutSize` changes no
  estimate. The variants `no-nominal` and `typo-key` of `G-API-ESTIMATES-LAYER` are replaced (D16).
  `cut(roughChop)` of an onion simmered `until: doneness >= done` is estimated at `316..627 s` (`425..819 s` with
  P4-1's data, D8), as `cut(roughChop, 3 mm)` is. (Decided by recommendation in the campaign, 2026-12-14; reason: plan 2's D11 sent N-5 here because the
  std may not hold model data (`G-CORE-ESTIMATES-SEPARATE`) and an estimate may not set the IR's size, which `TYP007`
  and `TYP040` read; so of the two sizes of one cut (the IR's `3 mm` and the estimates' `30 mm`, probe nom) the one
  the language decided is kept, the estimates read only the checked IR (the layer rule 1 of the review), and a cook who
  wants a better estimate writes the size, which `--record` already asks for (`REC002 defaultArgument`, §3); per-style
  defaults of `cut` in the std would change `TYP007` and are a language change this plan does not make; the property
  kept on the second audit: a project's `property mine = nominalCutSize` with the estimates off passes at the range
  start and is `NAM001` without it (probe `audit8/n`), and retiring `EST010` and `EST012` would make
  `@allow(cutSizeKey)` a `NAM017` error (`core/src/levels.c`'s `known()` skips retired codes); both go with the
  visibility to plan 6's list of candidates.)

### D7. `direct` is the time to `done` (P56-Q3) [decided]

- **Decision:** a heating section's `direct` (a time that does not depend on the size) is what a field named by the
  target already writes (`done: 3..5 min` of `Egg`). The std's `direct` values become `done:` with the same ranges
  and sources (`Cabbage`'s `fry` and `simmer`, `BeanSprouts`' `fry`), the row `direct` leaves
  `core/src/estimate_fields.def`, its line leaves `scripts/unread-fields.txt`, and a project's `direct` is `EST003
  unknownEstimatesField`, with the estimates on only. Cabbage simmered `until: doneness >= done` is `ASM010`
  `180..360 s` (probe cab, `SCH012` at the range start). The keys of `spec/sources/search-log.yaml` that name `direct`
  name `done`. (2026-12-12, P56-Q3: `direct` is not removed in C2 and is read in plan 5; the form decided by
  recommendation in the campaign, 2026-12-14: two names for one fact would be read by two paths (U3), and `done:` is
  the path the model already reads; a field is not a name the language sees, and the language does not check an
  `estimates` section's fields (`reference/estimates.md`), so the paths with the estimates off do not change (probe
  `p5now/v2`).)

### D8. The thickness of a whole food (5-2) [decided]

- **Decision:** an `estimates` section may write `thickness: RANGE` (a `Length`), the thickness of the whole food (its
  smallest dimension). A leaf whose `form` is `whole` is estimated at its ingredient's `thickness`, and at `at` when the
  ingredient has none, as at the range start; a leaf of another form that is not `pieces` (blended, dissolved, foam,
  clumped) counts as `at` thick, as at the range start. A `thickness` of another kind is `EST004`, one whose lower end
  is not above 0 `EST008`. The std's estimates give `thickness` to `Onion`, `Carrot` and `Potato` (the three with the
  model), with `@source(provisional)` or a source found by P4-1, and a line of `spec/sources/search-log.yaml`.
  (2026-12-12, R7.1 and review plan56's 5-2: stop counting a whole food as `at` thick; the field decided by
  recommendation in the campaign, 2026-12-14: plan 3's `size` (D15 of plan 3) is the longest dimension, chosen so that
  a 40 mm roll cut of a 30 mm wide carrot is not reported, and the square law read with a carrot's length would give
  hours; the thickness is a fact only the model reads, so it is the estimates' data, not the std's.)
- **The onion's data (P4-1, R1, R2):** no primary source gives the time to cook a whole onion, carrot or potato
  (`spec/sources/search-log.yaml`, 2026-12-15), so the values stay provisional, and the model keeps its form. The
  onion's provisional data put most of its time in `heatUp`, which the square law scales: with a thickness of
  `60..80 mm`, a whole onion took `6780..19800 s` simmered and `48180..171147 s` fried, against about 40 to 60 minutes
  a cook would simmer one. A vegetable's thermal diffusivity (about 1.4 to 1.5 × 10⁻⁷ m²/s, the value a study of whole
  potatoes measured) heats a 10 mm slice through in about a minute and a 3 mm slice turned in a pan in seconds, so the
  onion's `heatUp` becomes `1..1.5 min` (`simmer`, `at: 10 mm`) and `5..10 s` (`fry`, `at: 3 mm`), and `soften` takes
  the rest (`7..13.5 min`, `295..710 s`), so the time at `at` stays `8..15 min` and `300..720 s`. A whole onion then
  takes `2580..6570 s` simmered and `2295..7822 s` fried; a 3 mm slice simmered takes `425..819 s` (was `316..627 s`)
  and a 5 mm slice fried `308..738 s` (was `513..1147 s`). The carrot (`1020..2160 s` whole) and the potato
  (`1695..3960 s`) stay: their `heatUp` at `20 mm` is close to what the diffusivity gives, and their whole times are
  near a cook's 20 to 40 minutes. A whole onion simmered for `10 min` is still `EST013`, as it should be. (Decided by
  recommendation at P4-1, 2026-12-15; reason: the rule stays and only the data's ranges are reviewed, as R1 says; the
  time at the reference thickness, which the earlier provisional ranges described, is kept, so the goldens at `at`
  do not move; another thickness would misstate the food, and a field holding whole times would change the model.)

### D9. One time of a leaf, in the core and in the scripts [decided]

- **Decision:** one function of `core/src/estimate.c`, `ozni_estimate_leaf_time`, gives a leaf's time to a value of
  `doneness` by an action: the field of its ingredient's heating section named by the value, or, for `done` without
  one, `heatUp × (thickness ÷ at)² + soften` with the thickness of D6 and D8; no time when the section is missing or
  incomplete. `ozni_estimate_until` (`ASM010`), the written times (D11) and the order (D12) call it. In the scripts,
  `scripts/es-oracle.py` (`G-EST-ORACLE`) is the one independent copy of the model, and each task that changes the
  model changes it. The modes `--ir-base` and `--until-base` of `scripts/check-estimates-layer.py`, which read
  `nominalCutSize` and recorded times and which no goal runs (`scripts/rules_build.py:236`–`:270` does not pass them;
  only `scripts/test-check-estimates-layer.sh:264`–`:284` does), leave with their cases. Phase 1 makes both changes
  with no output change. (Decided by recommendation in the campaign, 2026-12-14; reason: each later task changes the
  model once on each side; at the range start the model is read by `heating_model` and `thickness`
  (`core/src/estimate.c:175`, `:213`) for `ASM010` only; the removal of the two modes decided on the first audit: a
  check that no gate runs is not a gate (overview, Design rules), and keeping it would mean updating its reading of
  `nominalCutSize` for nothing.)

### D10. The rise of a step's liquids (5-6) [decided]

- **Decision:** the time of a heating step written with `until:` and no time adds, to each leaf's time, the time to
  bring the step's liquids to the boil: the sum of the volumes of the liquids whose `temp` is below `boiling` (the
  order of the level `temp`, read on the axis `temp` only), times the property `riseTime` of the step's `heat`
  argument (`riseTime = { low: …, medium: …, high: … }`, a `Time / Volume` for each value of `Heat`); the heat is the
  argument whose parameter's type is the enum `Heat` of the std, so a value named `low` of another enum (a
  project's, or the package's `Hardness`) is no heat (S85). The rise is added only when no leaf of the step
  has a `doneness` above `raw`: a heating step does not change a liquid's `temp` (plan 2's D12), so a pot already
  heated is known only by its heated foods (`samples/T2`'s second simmer of `oyakodon.ozen`, with done chicken, keeps
  its `60..120 s`, which `tests/cli/es-sample-t2.sh` pins). A step without a `heat` argument (every heating action of
  the std but `simmer` and `fry`), without such a liquid, with a liquid whose volume is unknown, with no `riseTime`
  for its heat, or whose sum overflows the rational arithmetic adds nothing; a liquid held by another food after
  `absorbs:` (a seasoning taken in by `season`, the water of `cookRice`) is not a free liquid of the step and adds
  nothing. The rise is not added to a written time
  (D11) nor to the time of a written step in the schedule. `riseTime` is the package's, provisional, with a line of
  the search log (D18). (2026-12-12, R7.1 and review plan56's 5-6: the time to boil a medium from its amount and heat;
  narrowed by recommendation in the campaign, 2026-12-14: the estimates guess what a recipe leaves out, and the time of
  an `until:` step is left out, but whether a written time counts the rise is not written (§1); the heat is a written
  value (`simmer(heat: Heat = low)`), and the power of a burner, which no layer holds, is folded into the provisional
  rate; boiled water (`boilWater`, plan 2's D12) is at `boiling` and adds nothing; the rule of a heated pot decided on
  the first audit.)

### D11. Written times against the estimate (F6, S15, P56-Q5) [decided]

- **Decision:** a heating step with a written time is compared with the time of each of its leaves whose `doneness`
  before the step is below the step's target and whose ingredient has a time for it (D9; the rise is not added, D10).
  When the written time's upper end rounded up to a whole second is below the lower end of a leaf's time rounded down
  to a whole second (each the value its argument prints, rounded outward), the step is `EST013 shortHeating` (warning) at the step, with the action, the leaf's
  ingredient, the written time and the leaf's time (in whole seconds, rounded outward, as `ASM010`); among such
  leaves the one with the largest lower end is named, and a step gets one `EST013`. A written time that overlaps a
  leaf's time, or covers it, gives nothing, and so does a written time that only prints as overlapping it
  (`424.5 s`, printed `424..425 s`, against `425..819 s`); there is no diagnostic for a time much longer than the
  estimate, and a time the parameter's default supplies is not written, so it is not compared (S81). A step
  written with a time and `until:` is compared with its written time. The request is a new kind of estimates request,
  made where the heating effect is applied and only when the estimates are on, as the requests of the order and the
  flow are (`core/src/sema.c:3896`, `core/src/ledger.c:750`); it does not call `ozni_sema_apply_until`, which sets the
  state of an `until:` step and reports codes of the language. With the estimates off, nothing; with
  `--record`, the comparison is made (it judges a written time and supplies none). The IR's `doneness` stays the
  effect's. (2026-12-12, P56-Q5: "at first only 'does not reach' is a warning"; the details decided by recommendation
  in the campaign, 2026-12-14: the data are provisional ranges, so an overlap says nothing and only a definite
  shortfall is reported; a leaf already done before the step (a heated onion simmered again) would be reported for
  nothing; one diagnostic per position and code, as the core keeps (`diag_once_at`).)

### D12. The order of adding by heating time (P56-Q4) [decided]

- **Decision:** a step that sets `doneness` and combines values gives `EST001 unevenAddition` (warning, its arguments
  unchanged: the heated ingredient and the raw one) when a leaf already heated (its `doneness` above `raw`) has a time
  to `done` by the step's action whose upper end is below the lower end of a raw leaf's time: the heated leaf will be
  overcooked before the raw one is done. Leaves without a time for the action are not compared; overlapping times,
  and equal ends, give nothing; a step gets at most one, for the first such pair; every leaf of the step is compared
  (the cap of 64 leaves of `core/src/sema.c:3899` leaves, the leaves held in the arena as the written times' are).
  The field `hardness` leaves `core/src/estimate_fields.def`, the std's estimates and the 21 inputs that write it
  (D22), with `Hardness` of `core/src/estimate_items.def` and its line of `scripts/lang-items-allow.txt`; a project's
  `hardness:` is `EST003`, with the estimates on only. `enum Hardness` stays in `estimates/prelude.ozen`, read by no
  code, because the package's names are visible in every module with the estimates off: without it,
  `argcheck/enum-other-enum` (`heat: hard`: `TYP013 axisValue` becomes `NAM001`) and `estimates/package-visible` (a
  field `firmness: Hardness = hard` becomes `NAM001`) change (probe `audit7/lang`, §3); `estimates/README.md` says why
  it stays. The row `PROPS_HARDNESS` of `core/src/removed.def` keeps its word and replacement (`props.hardness`,
  `estimates`); its row of the removed forms in `reference/language.md` names the heating times in place of
  `estimates { hardness: soft }`. Probe ord (a heated onion `10 mm`, `480..900 s`, and a raw carrot `10 mm`,
  `540..810 s`) gives no `EST001`; a heated onion `3 mm` (`316..627 s`) and a raw carrot `20 mm` (`720..1080 s`) give
  it (probe `p5now/order`); with P4-1's data (D8) the onion is `425..819 s`, so a raw carrot `25 mm` (`855..1283 s`)
  gives it and one of `20 mm` does not. (2026-12-12, P56-Q4: each leaf's heating time, `Hardness` out, a food without a time not
  compared; decided by recommendation in the campaign, 2026-12-14: the time includes the size, so a small carrot no
  longer counts as hard; definite only, as D11; `enum Hardness` kept on the second review, as the coordinator decided
  on 2026-12-14: a name is removed only when `G-EM-LANG` passes without it; the visibility goes to plan 6's list of
  candidates.)

### D13. The windows of waiting (P34-10) [decided]

- **Decision:** a run of waiting steps in a row on one value (a step that is not a waiting step ends the run) whose
  summed times have a lower end above the upper end of the property `waitLimit` (a `Time`) gives `EST014 hazardWait`
  (warning) at the last waiting step of the run, when the value holds a leaf with the trait `Hazard`; its arguments
  are the leaf's ingredient, the summed time and the limit. A sum equal to the limit gives nothing. A waiting step
  holds no temperature, so the leaf's `temp` is not read: a chilled food rested is counted. The waits of the schedule
  are not counted (§1). Its request is made only when the estimates are on, as D11's. With the estimates off,
  nothing; with `--record`, the waits are written times, so they are judged. `waitLimit` is the package's, with a source or `@source(provisional)` (D18). Probe 08a (fried chicken rested
  `5 h`) gives `EST014`. (2026-12-12, R7.3 P34-10: the windows move to plan 5, with the model of cooling; decided by
  recommendation in the campaign, 2026-12-14: R7.1 plans no model of cooling, and the ledger's foods keep the `temp` of
  their last effect (plan 2's D12 gives no heating action a `temp`), so a window that reads `temp` would judge a fried
  chicken as `room` and a rested chilled food as chilled; the written waits are the part a recipe states, and a
  guideline's limit on time at room temperature is the datum (the window is an estimate because it predicts growth
  from time, the layer rule).)

### D14. The lid (P56-Q6, plan 3's D19) [decided]

- **Decision:** not in this plan: the std gains no `enum Lid` and `simmer` no argument `lid`; plan 3's D19 (the
  notation `lid: Lid = uncovered` of `simmer` and `boilFromCold`, `enum Lid { uncovered, ajar, covered }`) goes, with
  evaporation (D15), to plan 6's list of candidates. `simmer(…, lid: covered)` stays `NAM013` and `NAM001`, as at the
  range start. (Decided by the coordinator of the campaign, 2026-12-14: R7.1's "plan 5 does not change the language's
  outputs (`G-API-ESTIMATES-LAYER`)" wins over plan 3's D19, and agrees with the repository's rule that an estimate
  changes only `ASM010`, the codes of `EST` and the times; reason: an argument of the std would change the std's
  signature, the IR, the steps, the record and the renderers' input of every `simmer` (about 380 inputs, §3), and the
  record checks would ask for it (`REC002`, an error with `--record`).)

### D15. Evaporation (5-7) [decided]

- **Decision:** not planned in this plan; it goes to plan 6's list of candidates with the lid (D14). No code `EST015`,
  no property `evaporationRate`. (Decided by recommendation in the campaign, 2026-12-14, after the coordinator's
  decision on the lid; reason: without a written lid, a rule could only judge every `simmer` as uncovered, which
  states for the recipe what it did not write and leaves a cook who covers the pot no way to say so but `@allow`, or
  judge no `simmer`, which reports nothing; the rate also needs the pot's area, which no layer holds.)

### D16. The estimates' properties and their checks [decided]

- **Decision:** `riseTime` and `waitLimit` are `property` declarations of `estimates/prelude.ozen`, read by name
  through lang items of `core/src/estimate_items.def`; a project's property of the same name replaces the package's
  (`EST007 estimatesOverride`, an info shown with the estimates on, as for `nominalCutSize` at the range start), and a
  project's module wins over a dependency's (to confirm, §3.1). The estimates check them, and only when they are on: a
  key of `riseTime` that is not a value of `Heat`, or written twice (at its second), is `EST003`, a value of the wrong
  kind or dimension, or a `riseTime` that is not a record, `EST004`, a value whose lower end is not above 0 `EST008`, a
  range written from high to low `EST011`; such a value is not used, and a step that would read it gets no rise or no
  `EST014`; a step whose heat has no key gets no rise. `ozen debug std-check` runs the same checks on the package, and
  `G-API-ESTIMATES-LAYER` pins them on the variant `typo-key` (one `EST003`), as it pins `EST008` on `broken`. The
  properties get the phrases `property-rise-time` and `property-wait-limit` in both languages (`G-STD-PHRASES`). The
  variants of `G-API-ESTIMATES-LAYER` become `empty`, `scaled`, `broken`, `no-properties` (the two properties removed)
  and `typo-key` (a key of `riseTime` misspelled; `no-nominal` leaves, since no estimate reads `nominalCutSize`), and `docs/gates.md` says so. `G-CORE-ESTIMATES-SEPARATE` refuses the
  two names under `stdlib/` (the rule `estimates-separate` of `scripts/rules_core.py`, with a case of
  `scripts/test-rules-core.sh`). The names the core uses for the estimates (`whole` of `form`, `boiling` of `temp`,
  `Heat`'s values, the properties) are lang items: values of the std in `core/src/lang_items.def`, each of kind
  `value` (a lang item of another kind makes its name reserved, `ozni_lang_reserved` of `core/src/lang.c`), names of
  the package in `core/src/estimate_items.def`, which `G-CORE-LANG-ITEMS` reads as a second table from P2-4. (Decided by
  recommendation in the campaign, 2026-12-14; reason: the checks of `nominalCutSize`'s record
  (`core/src/estimate_check.c:301`–`:385`) become the checks of these properties, with the codes that already mean a
  wrong field, kind or value, so no code is added for them; a datum the estimates ignore in silence would be the U5
  fault; adding names to the package changes no path with the estimates off for an input that does not name them
  (probe `p5now/v2`), but the names are visible with the estimates off, so a reference to one, `NAM001` at the range
  start, now passes (P4-3, S80, `tests/cli/es-names-off.sh`); hiding them is the hole in the layers that
  goes to plan 6's list of candidates, since hiding would change the inputs that already name the package's names
  (`estimates/package-visible`).)

### D17. New codes [decided]

- **Decision:** the registry gains, after `TYP042`, in this order:
  - `OZNI_DIAG(EST013, EST, shortHeating, WARNING)`: a written time below a leaf's time (D11); args: action,
    ingredient, written time, leaf's time.
  - `OZNI_DIAG(EST014, EST, hazardWait, WARNING)`: a hazardous food left waiting longer than the limit (D13); args:
    ingredient, wait, limit.
  No code is retired (D6). Every other fault reuses a code: `EST001`, `EST003`, `EST004`, `EST007`,
  `EST008`, `EST011`, `ASM010`. `scripts/check-diag-registry.sh` gains the check that no two codes share a name, which
  it does within a category only. (Decided by recommendation in the campaign, 2026-12-14; reason: one code per new
  fault, as C2 and plans 2 to 4 did; `G-CORE-DIAG-APPEND` wants rows appended in the order of the tasks (P3-1, P3-3);
  the category `EST` is the analysis layer (`core/src/diag_layers.def`), so `G-API-ESTIMATES-LAYER` lets them change;
  no code of `EST` is an error by default; a new code's name becomes known to `@allow`, `--allow` and the options'
  levels, where it was `NAM017` at the range start, as every new code of plans 2 to 4 made known (§0); `hazardWait`
  decided on the first audit: `longWait` is already `SCH008`'s
  name (`core/src/diag_codes.def:102`), and a name keys its phrase (`diag-long-wait`), its argument kinds
  (`renderers/lib/names.mjs`), `--allow` and the options' fields.)

### D18. Sources (P56-Q7) [decided]

- **Decision:** every quantity of the package `estimates` (heating times, `at`, `thickness`, the two properties)
  carries `@source`, so no estimate names `unsourced`; `tools/stdcheck/provenance.py --module estimates` counts each
  quantity, not only the times: `at`, which it skips at the range start, and the values of the properties, which
  `walk_values` of `tools/stdcheck/common.py` does not reach; `tools/stdcheck/sources.py` matches the quote of a
  record's source with each of its values. P4-1 searches a primary source for each, and records each search in
  `spec/sources/search-log.yaml` (date, queries, consulted, reason, covers). A source is accepted when it is primary
  (a government's or a standards body's guidance, a manufacturer's specification, a peer-reviewed measurement) and
  quotes the value's numbers, as `tools/stdcheck/sources.py` checks (`url`, `title`, `retrieved`, `location`, `quote`);
  a cookbook, a recipe site, an encyclopedia or a value computed from a regression is not, and the value stays
  `@source(provisional)` with its search. The sources the package cites are declared in a new file of the package,
  `estimates/sources.ozen` (probe `p5now/estsource`: a source declared there is accepted by `debug std-check` and
  named in the line `sources=`), so `stdlib/sources.ozen` and the std's definitions do not change. (2026-12-12, R7.3:
  P56-Q7, the criterion of a primary source, is decided at the start of the plan; decided by recommendation in the
  campaign, 2026-12-14: the std's sources already meet that criterion (`panasonicSrPw109Spec`, `nistWaterIsobaric`,
  `nisshinOillioOilQa`), and the 2026-10-26 and 2026-11-01 searches found no primary source for the heating times,
  while a regression (Kosai and Shimada 1985) gives a computed value, not a quoted one; the absence of a source stops
  no task; a new source's name is visible in every module, so a project's `@source(cdcPreventingFoodPoisoning)`, `NAM001`
  at the range start, now passes with the estimates on and off (P4-3, S80), and `G-EM-LANG` shows only that no input of
  the range start changes.)
- **Found at P4-1 (2026-12-15):** one source is accepted: `waitLimit = 2 h` cites `cdcPreventingFoodPoisoning` (the
  CDC's "Preventing Food Poisoning", which says to refrigerate perishable food within 2 hours), declared in
  `estimates/sources.ozen`. P3-3's candidate, the 2-hour rule of USDA FSIS, states the same value, but FSIS's pages
  refused automated retrieval (HTTP 403), so its text could not be read and quoted; the CDC's guidance, a
  government's, is quoted in its place. The other 29 values stay `@source(provisional)` with their searches: the
  MEXT food composition tables list how each cooked food was cut, not for how long; the U.S. Department of Veterans
  Affairs' "Simple Guide to Vegetable Preparation" gives sautéing times (cabbage `5 - 10 minutes (thinly sliced)`,
  onions `5 - 7 minutes`), but it is a teaching kitchen's cooking guide, a cookbook's kind of source, its onion time
  has no size and does not split `heatUp` from `soften`, and it has no column for boiling, so it is not accepted;
  no primary source gives the rise of a liquid per heat, the nominal cut sizes or a whole food's thickness. A record
  property's entries are separate values (`property.riseTime.low`), each searched and, for a primary source, each
  matched with the quote.

### D19. The estimates' version in the goldens, and the bump (P56-Q12) [decided]

- **Decision:** golden expectations write the estimates' version as `{{ESTIMATES_VERSION}}`, which
  `scripts/run-golden.sh` replaces with the `version` of `estimates/package.ozen`, as it replaces `{{STD_VERSION}}`;
  `G-REPO-VERSION` refuses a literal estimates version in a golden output or a bundle header. Phase 1 writes the
  placeholder in the 89 outputs that print `estimates version=0.1.0`, those whose JSON prints the estimates' version,
  and the 15 bundle goldens whose header prints `estimates: "0.1.0"`, with no output change;
  `tests/cli/es-line-build.sh` reads the version from `estimates/package.ozen`. The bump (P4-5) is one commit, after
  the last `G-EM-SAME`: `estimates/package.ozen` to `0.2.0`, the two lines of `reference/estimates.md` that print the
  line `estimates version=…`, and the bundle header of `cli/README.md` (`estimates: "…"`), the examples that
  `G-DOCS-EXAMPLES` runs. (2026-12-12, P56-Q12: raise it at the end, after the comparison, or make the tools align the
  version; decided by recommendation in the campaign, 2026-12-14: both, since a placeholder keeps every later bump of
  the estimates to one file, as `{{STD_VERSION}}` does for the std, and the comparison of builds cannot use a
  placeholder; the bundle headers and the CLI test found on the first audit.)

### D20. The layer mark `P5` [decided]

- **Decision:** `scripts/check-layers.py` sets `PLANS = ("P6",)`, the comment of `scripts/layer-exceptions.txt` names
  "(P6)", the cases of `scripts/test-check-layers.sh` that write `P5` (`:80`, `:161`, `:165`, `:173`, `:219`) write
  `P6`, and a case `plan-p5-refused` is added; no exception carries `P5` at the range start. (Decided by
  recommendation in the campaign, 2026-12-14; reason: plan 4's D19; a mark of an ended plan would keep accepting new
  exceptions.)

### D21. Documents and tests outside the goldens [decided]

- **Decision:** a task that changes the code or the behaviour also changes, in the same task, what repeats it: the
  documents `tools/refgen/refgen.py` writes (`reference/diagnostics.md`, `reference/ai-guide.md`, regenerated, never
  edited by hand), the tables and the examples that run of `reference/estimates.md` and `reference/language.md`,
  `docs/gates.md`, the CLI tests, the samples' `expect.yaml`, the oracle, the self-tests of the scripts it changes and
  the search log (§7 lists them). Phase 4 writes prose only. (Decided by recommendation in the campaign, 2026-12-14;
  reason: plan 4's D21, which ran green; `G-DOCS-REFERENCE` and `G-DOCS-EXAMPLES` fail at the first commit whose
  documents are stale.)

### D22. No codemod [decided]

- **Decision:** no tracked input is rewritten, but the samples' `expect.yaml`. The inputs that write a removed field
  (`hardness`: 21 inputs, `direct:`: 3, §3) keep it, and gain `EST003` with the estimates on, a changed output of §9;
  the goldens of the order whose `EST001` changes keep their inputs, and the order by time gets new goldens.
  (Decided by recommendation in the campaign, 2026-12-14; reason: an input that is not rewritten stays in `G-EM-LANG`,
  which skips a changed input, and some of these inputs are the language's subject (`estimates/package-visible`,
  `removed/props-hardness`, `silent/props-enum`, `estimates/off-bad-data`); a codemod would cost its self-test and
  removal for nothing; decided on the second audit.)

---

## 3. Facts (2026-12-14, at the range start)

- The range start is `ef8b4ed0` (§9): the bump of 0.5.0 and the tag `v0.5.0`, after plan 4 ended (`fcd5d98d`, the
  file moved at `70b73ed6`). `VERSION` and the std's version are `0.5.0`, the estimates' `0.1.0`. The facts below were
  first taken at `c1f23390` and retaken at `ef8b4ed0` with `scripts/build-plain.sh ef8b4ed0` in a scratch folder; the
  32 commits between them (plan 4's P5-1 to P5-4 and the bump) touch `core/src/defcheck.c`, `core/src/ledger.c`, the
  phrases, the documents, `samples/dishLunch`, `tests/props/split_merge.py` and goldens, and none of the estimates'
  code or data. The probes of review plan56 (`soup`, `nom`, `whole`, `written`, `written2`, `s15`, `ord`, `cab`) give
  at `ef8b4ed0` the same results as at `eb381bd0`:
  - `soup` (onion `cut(roughChop, 10 mm)`, `simmer(until: doneness >= done)`): `ASM010 ["simmer", "480..900 s",
    "heating"]`; with the estimates off, `SCH012`.
  - `nom` (the same with `cut(roughChop)`): `ASM010 ["simmer", "1920..3300 s", "heating"]`, while the IR prints
    `pieces(roughChop, 3 mm)` and `size=3 mm` (N-5: the estimates read `nominalCutSize`'s `30 mm`); `check --record`
    gives `REC002 ["cut", "size", "3 mm"]`, and `debug record` says `argument %3 size definition`.
  - `whole` (an uncut onion): `480..900 s`, the same as `10 mm` (an uncut food counts as `at` thick). An uncut potato
    gives `720..1080 s` (probe `p5now/whole`).
  - `written` (`simmer(100 min)`), `written2` (`simmer(1 min, until: done)`), `s15` (`simmer(1 s)`): no diagnostic;
    the IR says `doneness: done` (F6, S15).
  - `ord` (a heated onion `10 mm` and a raw carrot `10 mm`): `EST001 ["Onion", "Carrot"]`, `sources=unsourced` (the
    `hardness` values have no `@source`); it also gives `SAF007` for the unwashed carrot (plan 3).
  - `cab` (cabbage `cut(roughChop)`, `until:`): `SCH012`; no model reads `direct` (`scripts/unread-fields.txt:9`
    names plan 5).
- `simmer(…, lid: covered)` is `NAM013` and `NAM001` (probe `p5now/lid`): the std has no `Lid`. `simmer` is
  `simmer(x: Food, time: Time in 0 s<.., heat: Heat = low)` (`stdlib/prelude.ozen:742`), and `enum Heat : ordered {
  low, medium, high }` (`:38`); `fry` has `heat: Heat = medium`; `boil`, `parboil`, `boilFromCold`, `deepFry` and
  `cookRice` have no `heat`. The IR, the steps' JSON, the record, `build`'s `out/*/ir.txt` and the renderers' input
  (`{"name":"heat","value":"low"}`) print default arguments, and `check --record` gives `REC002` for each (`s15`: one,
  for `heat`); 361 golden inputs and 21 samples or renderer inputs name `simmer` or `boilFromCold`.
- `rest(x: Food, time: Time in 0 s<..) -> x @unattended` with `waits: true` (`stdlib/prelude.ozen:819`) is the std's
  only waiting action; 192 inputs outside the std declare an action with `waits: true` (plan 2's codemod gave the
  identity actions the mark), most of them taking 0 s to 5 min. Fried chicken rested `5 h` (probe 08a of review
  plan34, rewritten as `p5now/rest`) gives nothing. The std's `Hazard` ingredients are `Pork`, `Chicken`, `Beef`,
  `Egg` and `Buri` (`stdlib/prelude.ozen:305`–`:393`); the meats start `temp: room`, `Egg` is `Refrigerated`. Plan
  2's D12 gives a `temp` effect to `chill`, `warm`, `boilWater` and (plan 4) `freeze` only.
- The model (`reference/estimates.md`, "The models"): `ozni_estimate_until` (`core/src/estimate.c:228`) reads, for
  each leaf of the step, the field named by the target or `heating_model` (`:213`: `heatUp × (thickness ÷ at)² +
  soften`) with `thickness` (`:175`: a written size, else `nominal` (`:159`), else the IR's size, else `at`); the range
  of the step runs from the smallest lower end to the largest upper end. A request is made only for a step with
  `until:` and a duration parameter (`core/src/state.c:1237`–`:1273`); a step with a written time and `until:` makes a
  request marked `timed`, whose estimate is not used. `ozni_estimate_order` (`:290`) ranks `hardness` (`:267`) for
  the request of `uneven_addition` (`core/src/sema.c:3894`, at most 64 leaves, `:3899`), made at a step that sets
  `doneness` and combines values. The estimates stage runs after a dish is checked and before its schedule
  (`core/src/estimate_stage.c`); the layers are, from left to right, base, check, analysis, schedule, output, driver,
  entry (`scripts/layers.txt:2`), so an estimate cannot read the schedule.
- The package `estimates` (`estimates/`, version `0.1.0`): `enum Hardness` and `property nominalCutSize = {
  roughChop: 30 mm, rollCut: 25 mm, biteSize: 25 mm } @source(provisional)` (`estimates/prelude.ozen:2`–`:3`);
  heating data for `Egg` (`simmer` `par`, `done`; `fry` `par`, `done`; `boil` `done`), `Onion` (`simmer`, `fry`:
  `heatUp`, `at`, `soften`), `Carrot` and `Potato` (`simmer`), `Cabbage` (`fry`, `simmer`: `direct`), `BeanSprouts`
  (`fry`: `direct`), and `hardness` for all but `Egg` (`estimates/ingredients.ozen`). Every time has
  `@source(provisional)`; `at` and `hardness` have none, so an estimate that reads them names `unsourced`. The fields
  are the rows of `core/src/estimate_fields.def` (`heating`, `hardness`, `heatUp`, `at`, `soften`, `direct`), and the
  lang items of `core/src/estimate_items.def` are `Hardness`, `nominalCutSize` and `CutStyle`. A project's definition
  named like one of the package's gives `EST007 estimatesOverride` (an info, with the estimates on only): the 5
  goldens `estimates/cut-size-*` for `nominalCutSize`, and `decl/enum` for its own `enum Hardness`.
- The package's definitions are visible in every module, with the estimates off too (`estimates/README.md`):
  - A package without `enum Hardness` changes two inputs with the estimates off (probe `audit7/lang`):
    `argcheck/enum-other-enum` (`fry(pork, 3 min, heat: hard)`: `TYP013 axisValue ["Heat", "hard"]` becomes `NAM001
    ["hard"]`) and `estimates/package-visible` (`firmness: Hardness = hard` becomes `NAM001 ["Hardness"]`, and the
    result an error).
  - A package without `nominalCutSize` makes a project's `property mine = nominalCutSize` `NAM001` with the
    estimates off (probe `audit8/n`); retiring `EST010` or `EST012` makes `@allow(cutSizeKey)` `NAM017`, as
    `@allow(softBeforeHard)` is for the retired `SCH004` (`core/src/levels.c`, `known()`).
  - A package with `enum Hardness` kept but without `nominalCutSize` and the `hardness:` values, with `direct:`
    written `done:`, with `riseTime` and `waitLimit` added, `thickness` on three ingredients and a source in
    `estimates/sources.ozen` (probes `p5now/v2` and `audit8/full`, built with `scripts/build-plain.sh --estimates` and
    compared with `HEAD`'s build by `scripts/compare-outputs.py` with the two paths of D3 added in a scratch copy)
    changes none of the 9,684 runs of the six paths with the estimates off (1,614 contexts), nor the 40 runs written
    as-written with `--estimates off`; it changes 11,579 of the 71,619 runs of all paths (the definitions, `render`,
    and the inputs whose estimates read the changed data). The tracked inputs do not show the two changes above.
- The program prints the JSON field `estimates` (`{"on":false,"version":"0.1.0","sources":[]}`) with the estimates
  off too (`ozni_estimates_json`, `core/src/estimate.c:72`–`:84`), in `check --format json` and `build`'s
  `diagnostics.json` and `schedule.json`. The estimates' checks run only when they are on (`core/src/run.c:228`).
- `spec/sources/search-log.yaml` holds two searches for the heating times (2026-10-26, `:144`–`:169`, and
  2026-11-01, `:397`–`:430`), neither of which found a primary source; the second cites Kosai and Shimada 1985 (a
  regression from size to time) and Shimada 1966 (onion fried until translucent at 2 min, minced). A source declared
  in the package `estimates` is accepted (probe `p5now/estsource`: `debug std-check` gives nothing, and the line
  reads `sources=mhlwTest,provisional`). The std's sources are kinds `primary`, `fct` and `provisional`
  (`stdlib/sources.ozen`, 12 sources); `tools/stdcheck/sources.py` wants `url`, `title`, `retrieved`, `location` and
  `quote` of a primary source, and the quote's numbers.
- `core/src/diag_codes.def` has 168 lines ending at `TYP042` (plan 4; P0-1 retakes the last row); the codes of `EST` are `EST001` to `EST012`
  (`EST011 reversedData`, `EST012 cutSizeKey` from C2), all warnings but `EST007` (info); `ASM010` is the one code of
  another category in the analysis layer (`core/src/diag_layers.def:13`–`:14`). 12 codes are retired
  (`core/src/diag_retired.def`, `core/tests/diag-retired.txt`); retired codes stay in the registry's JSON of the
  definitions (`LIN003` in `tests/golden/api/local-not-listed.out`), and `G-CORE-DIAG-REGISTRY` refuses a retired code
  reported. `longWait` is the name of `SCH008` (`:102`), whose phrase key is `diag-long-wait`
  (`phrases/en.ftl:301`); `scripts/check-diag-registry.sh` looks for duplicate names within a category only, and no
  two codes of the range start share a name.
- `G-API-ESTIMATES-LAYER` (`scripts/rules_build.py:236`–`:270`) builds the variants `empty`, `scaled`, `broken`,
  `no-nominal` and `typo-key` (`scripts/check-estimates-layer.py:499`–`:537`), runs every golden and sample on and off,
  with each variant and with blanked inputs, and pins `EST008` of the variant `broken` (`:247`–`:248`). The modes
  `--ir-base` and `--until-base` of `scripts/check-estimates-layer.py` (`:710`–`:761`), which read `nominalCutSize` and
  recorded times, are run by its self-test only (the cases `base-*` and `until-*`,
  `scripts/test-check-estimates-layer.sh:249`–`:381`). Outside these modes, the script's variants `no-nominal` and
  `typo-key` rewrite the text of `property nominalCutSize` (`:35`, `:509`–`:511`) and read none of its values; among
  the other scripts, `scripts/rules_core.py:95` names `nominalCutSize` only in the pattern that
  `G-CORE-ESTIMATES-SEPARATE` refuses, and the self-tests write it in their fixtures.
  `G-EST-ORACLE` (`scripts/rules_build.py:171`, at least 36 cases) generates a recipe for each section of the package
  and each of eleven cuts and compares `ASM010` (`scripts/es-oracle.py`). `G-CORE-ESTIMATES-SEPARATE` refuses
  `heating {`, `hardness:`, `enum Hardness` and `nominalCutSize` under `stdlib/` (`scripts/rules_core.py:94`).
- `scripts/compare-outputs.py` has the paths `check.estimates-off`, `check.json.estimates-off`,
  `debug.ir.estimates-off` and `debug.schedule.estimates-off`, and none for `check --record` or `build` with the
  estimates off (`:23`–`:56`); it stops with no `compare:` line when its table of paths does not hold.
- Golden expectations write the std's version as `{{STD_VERSION}}` (`scripts/run-golden.sh:144`), and the estimates'
  literally: 89 outputs print `estimates version=0.1.0`, and the JSON of 81 outputs prints `"version":"0.1.0"` (the
  estimates' among others); the header of 15 bundle goldens prints `estimates: "0.1.0"`
  (14 `tests/golden/bundle/*/expected.out` and `tests/golden/estimates/bundle-extend/expected.out`), 180 output files
  in all. The input `tests/golden/bundle/dish-bundled.ozen:4` writes a bundle header `estimates: "0.1.0"` too, which an
  input keeps, so the commands of P1-4 read the outputs (`'tests/golden/*.out'`) only. Outside the goldens, `reference/estimates.md:56` and `:171` print the line
  (with `sources=provisional,unsourced`), `cli/README.md:167` prints a bundle header, and
  `tests/cli/es-line-build.sh:17` pins `estimates version=0.1.0 sources=provisional,unsourced` (`G-CLI-TESTS`); the
  bindings' and renderers' expectations do not.
- `G-CORE-LANG-ITEMS` reads `core/src/lang_items.def` only (`ci/goals.tsv:124`), which names `pieces`, `foam`,
  `frozen` and `chilled` but not `whole` of `form`, `boiling` of `temp` or the values of `Heat`;
  `scripts/lang-items-allow.txt:6` names `Hardness` as the type of the field `hardness`. `G-STD-PHRASES` wants a phrase
  `property-*` for each property of the definitions (`property-nominal-cut-size`, `phrases/en.ftl:198`).
  `G-CORE-TABLES` compares the second and third columns of the table of removed forms
  (`scripts/check-tables.py:171`–`:183`), not the fourth.
- `tests/cli/es-sample-t2.sh:10` pins `ASM010 ["simmer", "60..120 s", "heating"]` of `samples/T2`'s
  `oyakodon.ozen:15` (beaten egg simmered `until: doneness >= par` with done chicken and the water of the first
  simmer, whose `temp` no heating step changes); `ci/goals.tsv:19` pins `reference/estimates.md`'s `(2) examples`.
- Counts (`git grep -l`, `stdlib/` left out): `until:` in 124 golden inputs; `ASM010` in 58 outputs, `EST001` in 18,
  any code of `EST` in 54; `hardness` in 21 golden inputs, `direct:` in 3 (`defs/fields-forms`, `defs/fields-known`,
  `estimates/value-zero-done`; two more name a recipe or a menu `direct`), `nominalCutSize` in 5 golden inputs (36
  tracked files); a heating call in 587 inputs; `rest(` in 46 inputs; `tests/golden/estimates/` holds 99 inputs at its
  top. Goldens and samples: 1,643 golden inputs, 12 sample folders (`dishLunch` added by plan 4).
- What plan 4's last commits changed that this plan reads: `TYP041` gained an argument that says whether the share is
  a possible violation, and `TYP042` one that says whether the food or a plate's annotation disagrees (`3cee0b74`,
  `a3a09f82`), with their phrases and argument kinds (`renderers/lib/names.mjs`), the form `EST013` and `EST014` follow
  (D17); no estimate reads either. `season` absorbs its seasoning (`absorbs: with`, plan 4's P3-2), so a seasoned food
  holds its seasoning as a leaf, a liquid one (`SoySauce`, `Dressing`) included (D10). `tests/props/split_merge.py`'s
  `IMPORTABLE` gained `dish` (`777595a3`); this plan adds no kind of declaration (its properties are `property`, its
  sources are in the package), so the list needs nothing.
- The samples' timed heating steps on foods with data (`debug ir`): `T4/karubiTopping.ozen` fries an onion sliced
  `5 mm` for `300 s`, where the model gives `513..1147 s` (`fry`: `2..4 min × (5 ÷ 3)² + 3..8 min`), and
  `dishLunch/misoSoup.ozen:11` (the sample plan 4 added on its audit, `fdf8aef5`) simmers an onion sliced `3 mm` with
  dashi for `5 min`, where it gives `316..627 s`, so D11 reports both; `dishLunch/expect.yaml` counts `warnings: 0` in
  its run `kitchen` and `warnings: 1` (the possible `TYP041`) in its run `strict`, which become 1 and 2; the others (`T2`, `T3a`, `T3b`, `curryRice`, `menuA`, `menuB`, `menuC`, `menuD`) write a time at or above the
  lower end of each leaf's time. A sample's context of the comparison is its folder (`samples/T4`).
- `docs/concept.md:127`, `:146`, `:161`, `:182` and `:1589` describe `hardness` ("Hardness is an attribute, not a type",
  `EST001`), `:141` a time kept directly as an attribute (`direct`) and `:143` the typical size of a cut (the nominal
  sizes); `estimates/README.md` names `Hardness` and `nominalCutSize` (`:33`, the sizes); `reference/language.md`
  writes `estimates { hardness: hard }` in an example that runs (`:1509` at `bd98c845`), and gives the replacement of
  `props.hardness` as `estimates { hardness: soft }` (`:1925`); `docs/gates.md:131`–`:139` names the variants `no-nominal` and `typo-key`.
- `scripts/check-layers.py:20` is `PLANS = ("P5",)`; `scripts/layer-exceptions.txt` has no exception;
  `scripts/test-check-layers.sh` writes `P5` at `:80`, `:161`, `:165`, `:173` and `:219`.
- The not-run goals of `scripts/goals.sh --push-local` on this machine are the 11 lines of §9
  (`trials/campaign-r7/not-run-baseline.txt`).
- Found by the campaign after plan 3 (`findings.md`, 2026-12-14): `G-CORE-OOM` runs about 1.6 times slower than at
  plan 3's range start; the CI job `linux` passed in 37 minutes.

### 3.1 To confirm at the start of a phase

- P0-1: that the range start is still `HEAD~1` of the commit that starts this plan (`ef8b4ed0`); if a commit came
  between, §9's range start and the counts of §3 are retaken there (`git grep -l` of the same patterns), and the
  probes of §3 rerun with its build, `p5now/v2` included.
- P1-3: that no workflow, goal or script but `scripts/test-check-estimates-layer.sh` passes `--ir-base` or
  `--until-base` (`git grep -n -- '--ir-base\|--until-base'`); expected: none.
- P1-4: whether a tool other than `scripts/run-golden.sh` reads a golden's expected output literally (`G-PLAT-WASM`'s
  digest compares two programs' outputs, not the files); expected: none. Confirmed at P1-4: none.
  `scripts/check-red-first.sh` runs `scripts/run-golden.sh`; `renderers/test/settings-servings-min.test.mjs` parses the
  JSON of `tests/golden/api/types-json.out` and reads its `types`, not the version (the placeholder stays a JSON
  string); `scripts/check-site-examples.py` matches lines of a golden output that print no estimates version;
  `scripts/check-diag-registry.sh` reads the codes; the bindings compare with the native program's output.
- P1-5: whether `scripts/compare-outputs.py`'s table of paths is checked against another list (the header's emits,
  `scripts/test-compare-outputs.sh`); the new paths are added wherever it is.
- P2-1: the goldens and samples whose `ASM010`, `SCH009` or schedule changes when the size of a cut is the IR's
  (counted by `G-EM-SAME`, listed in §9). Confirmed at P2-1: six goldens, all under `tests/golden/estimates/` (`cut-nominal`,
  `cut-recut`, `cut-type-same`, and the three `cut-size-*` whose project's `nominalCutSize` moved `ASM010`); no
  sample and no renderer input cuts a food with the model without a size and heats it with `until:`. The check of a
  cut size (`ozni_estimate_cut_size`, a line of `scripts/deciders.txt` with two calls) keeps one user, the check of
  the data, so it becomes a static function of `core/src/estimate_check.c` and its line leaves the list
  (`G-CORE-LAYERS`).
- P2-2 (found there): the keys of `spec/sources/search-log.yaml` under `ingredients.*.props.heating`, the location
  of the heating data before C2, are read by the frozen vocabulary's check (`G-VOCAB-CHECK-FAST`, whose `spec/vocab`
  still writes `direct`), so they keep `direct`; the keys under `ingredients.*.estimates.heating` name `done` (D7).
  The changed outputs are the definitions' paths of every context, `debug.embedded-estimates`, five goldens that
  print the definitions as written, and seven goldens (`sched/heat-direct-attribute`,
  `estimates/schedule-lowered-wash`, the three inputs that write `direct:`, and the two new ones); no sample's or
  renderer input's other paths.
- P2-3 (found there): a field with a fault makes its whole `estimates` section unusable (`mark_unusable` of
  `core/src/estimate_check.c`, `estimates/value-zero-done`, the phrase of `EST008`: "this ingredient has no
  estimates"), so a bad `thickness` leaves the ingredient without data rather than at `at` (S14 follows that rule). The
  std's thickness (onion `60..80 mm`, carrot `30..40 mm`, potato `45..60 mm`, the smallest dimension that fits
  `unitWeight` and `size`) puts a whole onion simmered until done at `6780..19800 s` (R2); the changed outputs are the
  definitions' paths and four goldens that simmer a whole onion, no sample and no renderer input.
- P2-4: whether `scripts/check-lang-items.py` takes a second `--table` (for `core/src/estimate_items.def`); if not, the
  row of `ci/goals.tsv` for it is a second row of `G-CORE-LANG-ITEMS`; and which of a project's module and a dependency
  wins when both write `waitLimit` (expected: the project's, as for `nominalCutSize`, `EST007`). Confirmed at P2-4: it
  took one; a second row would read the literals of `core/src/estimate_fields.def` (`Time`, `Length`) as names outside
  its table, so `--table` may be given again (its self-test's cases of a second table) and the row of
  `G-CORE-LANG-ITEMS` names both tables. The property is found by the language's lookup from the step's module (probe
  `p5now/dep`, `riseTime`): the module's own definition (`EST007`), else one it imports from a dependency (no
  `EST007`: a dependency's modules are not the project's), else the package's.
- P2-4 (found there): a step's heat is the argument whose value is a value of `Heat` (`low`, `medium`, `high`, lang
  items; `Heat` itself is no item, D16), default arguments included; P4-3 narrowed it to the argument whose
  parameter's type is the enum `Heat` of a std module (S85). A step with a written time takes no request
  unless it also writes `until:`, so S22's golden holds a step with both. A liquid whose `temp` is unknown counts as a
  liquid of unknown volume (no rise). The package's `riseTime` (`low: 8..15`, `medium: 4..8`, `high: 3..5 min/L`,
  provisional; a search found water boiled at medium in about 4 min/L, quoted second-hand) changes the definitions'
  paths and two goldens that simmer with water (`until/water-first`, `until/nested-list`); no sample, since
  `samples/T2`'s pot is heated (S23). `ozni_estimate_value` decides whether a value of a property is used, for the
  check and for the rise (`scripts/deciders.txt`). The rise added to each leaf's time and the rise added once to the
  step's range give the same range, so S16's break counts the first liquid only.
- P3-1: where the heating effect is applied, so that the request of a written time (D11) is made there, with the
  leaves' `doneness` before the step and the target, and only when the estimates are on; not through
  `ozni_sema_apply_until` (`core/src/state.c:1175`), which changes the language's state.
  Confirmed at P3-1: the effect and `until:` are both applied in `call_action` of `core/src/sema.c`; the request
  (`ozni_sema_written_time` of `core/src/state.c`) is made after both, so each leaf's target is the `doneness` it has
  after the step: the effect's value, or the value of a written `until: doneness >= par`. A leaf is compared when that
  value is above its `doneness` before the step. The parts of a request are built by one function of `state.c` for
  `until:` and written times. A written time whose argument fails its own check (`0 s`, a time of another
  dimension) is not compared, and the written time is printed in whole seconds rounded outward, as the leaf's time
  (argument kinds: action, ingredient, duration, duration). A request inside a quiet `make` (`composite/trait-as-type`)
  finds a short leaf but reports nothing, so its sources are noted only when `EST013` is reported. More inputs report
  it than §3 counted (R1): 55 goldens, the two samples' five contexts and the renderer input `same-pot.ozen`, most of
  them a whole onion simmered at its `thickness` (P2-3), a carrot or potato cut 20 mm or more, or an onion fried at
  the `fry` section's `at: 3 mm`; P4-1 reviews the data's ranges, as R1 says. The break of S77 (a request only when
  the IR is emitted) cannot be written: the emit mask of a run (`recipe_config.emit`) is read by `core/src/api.c` and
  does not reach the checker, so `G-API-EMIT-SAME` holds by construction and is run as the check. `samples/T4`'s
  `expect.yaml` counts no warnings, so its run `kitchen` includes the `EST013` (`fry`, `Onion`, `300 s`, `513..1147 s`);
  `samples/dishLunch`'s runs `kitchen` and `strict` count 1 and 2 warnings and include it.
- P3-2 (found there): the order's request holds the parts of its leaves, built by the function of `state.c` that
  builds a part for `until:` and the written times, with the step's action and the target `done`; a leaf is compared
  when it has `doneness`, and the sources are noted only when `EST001` is reported, as for `EST013`. A field
  `hardness` is `EST003`, a fault of its section, so the ingredient has no data in that run (P2-3's rule): of the 21
  inputs that write it, `estimates/section-inline` loses its `ASM010` and `EST001`. With the row gone no field of
  `core/src/estimate_fields.def` has a value sort, so the estimates check quantities only and the check of a value of
  an enum is local to `core/src/defcheck.c`; S41's break is a row `hardness` of another sort (`EST004` in place of
  `EST003`). The goldens whose `EST001` changes: `estimates/order-medium` and `estimates/rise-heated-pot` lose it (the
  heated onion's time overlaps the raw carrot's), `composite/effect-raise` and `until/food-first-below` gain it (a
  boiled whole carrot, `1020..2160 s`, ends before a raw whole onion starts, `6780..19800 s`); no sample and no
  renderer input. The oracle compares each pair of a heated and a raw leaf of its cases, and for each model the cuts
  a tenth of a millimetre below and above the size where the raw leaf's start meets the heated leaf's end; the std's
  data hold equal ends (bean sprouts fried, `60..120 s`, against an egg or cabbage, `120..240 s`). The golden that is
  green at its addition (`order-no-data`) is a commit of its own, so that the exception does not cover the red ones.
- P3-3: how a waiting step is known to the estimates (the action's mark `waits` in the IR node, or the request made
  where the mark is applied), and whether a waiting step in a menu (`let z = rest(y, 3 h)`) makes the same request.
  Confirmed at P3-3: the mark `waits` is read where the step's effect is applied (`call_action` of `core/src/sema.c`,
  whose output is a copy of its input), and a menu's steps go through the same call, so `wait-menu` holds. The run is
  kept on the value: a waiting step adds its written time to the run of its input, and any other step, a `make`, a
  list or a split gives a copy whose run is empty (`ozni_sema_food_copy`); a waiting step whose time is not written or
  fails its own check ends the run. With the estimates on, each waiting step of a value with a `Hazard` leaf makes a
  request with the run's sum, and marks the request of the step before it in the run as continued, so only the last
  step of a run is judged (`ozni_sema_wait` of `core/src/state.c`). The limit is read by `ozni_estimate_value`, which
  now has three callers (`scripts/deciders.txt`). A record as `waitLimit` is `EST004` with the kind `Value`, the
  word the checks of the data give a record. No golden, sample or renderer input rests a `Hazard` food beyond 2 h, so
  the changed outputs are the definitions' paths and the new goldens. Found there: `bundle` kept no module's
  `riseTime` or `waitLimit`, since no name of a recipe leads to them, so a bundle's check fell back to the package's
  values (S55); a bundle now keeps the estimates' properties each kept module would read (`take_estimates` of
  `core/src/bundle.c`). The package's `waitLimit` is `2 h @source(provisional)`: the search found the 2-hour rule of
  USDA FSIS, a primary source, whose declaration in `estimates/sources.ozen` with its quote is P4-1's work. The
  break of S45 ("compare with the limit's lower end") changes nothing for a limit written as a point, so the golden
  `estimates/wait-limit` holds a module whose `waitLimit` is `1..2 h` with a rest of `1.5 h`, and the oracle adds the
  lower end plus 1 s when the limit is a range. `scripts/check-diag-registry.sh` prints each shared name as `shared
  name:`, which the row of `G-CORE-DIAG-REGISTRY` refuses.
- P4-1 (found there): the package has 30 quantities: 19 times and thicknesses, 4 `at`, the three entries of
  `nominalCutSize`, the three of `riseTime` and `waitLimit`; `walk_values` of `tools/stdcheck/common.py` reached no
  property, so a property's value is now walked as one path per record entry (`property.riseTime.low`), and the old
  search keys `property.riseTime`, `property.waitLimit` and `property.nominalCutSize` stay in the log as history.
  `provenance.py` skipped `at` for every module; the std has no `at`, so its count stays 110. With every `at` sourced,
  no output of the package's data names `unsourced` (99 golden outputs changed); 25 goldens still print `unsourced`,
  each from a project's own data, which `reference/estimates.md` describes. The onion's data change (D8) moves 53
  golden outputs, the two samples' `EST013` (`T4`: `308..738 s`; `dishLunch`: `425..819 s`; their counts of warnings
  stay) and `estimates/written-rounding`, whose written times move to `425 s` and `424 s` so that it still tests the
  rounding (S28); `estimates/line-unsourced` loses its `EST001` (its heated onion, `422..814 s`, overlaps the raw
  carrot). The outputs that report `EST013` stay 69 golden outputs: the whole onion simmered for `10 min` is still
  short, now against `2580..6570 s`. FSIS's pages refuse automated retrieval; the CDC's do not.
- P4-2 (found there): the messages of `EST010` and `EST012` said that the estimates use a nominal size, or the later
  value of a key written twice (`the estimates use { $arg2 }`), which stopped being true at P2-1; they now say that
  no estimate reads these sizes, name no identifier, and drop `EST012`'s second argument from the text (its argument
  stays). `reference/diagnostics.md`, `reference/ai-guide.md` and `renderers/test/jc-diag-kinds.test.mjs` follow; no
  golden, sample or renderer output prints a message, so no output changes. The table of codes of
  `reference/estimates.md` lacked `EST011` and `EST012`; `docs/concept.md` also named the order by hardness at `:1215`
  and `:1247` and left the rise out of `until:` at `:649`.
- P4-3 (found there): the audit's probes found four faults of the implementation. The package's names are visible
  with the estimates off (`property mine = waitLimit`, a project's `@source(cdcPreventingFoodPoisoning)`): kept, as
  D16 and D18 now say, and pinned (S80). A bundle kept every property of `core/src/estimate_items.def`, so a module's
  `nominalCutSize` stayed in a bundle with the estimates on and off, where the range start dropped it; `take_estimates`
  of `core/src/bundle.c` keeps `riseTime` and `waitLimit` only, and `scripts/compare-outputs.py` gains the path
  `bundle.estimates-off` (S84). `heat_argument` of `core/src/sema.c` took a value named `low`, `medium` or `high` of
  any enum, and `ozni_sema_est_part` of `core/src/state.c` read a value named `boiling` on any axis that is not a set;
  the heat is now the argument whose parameter's type is the std's `Heat` (the macro `LANG_OWNER` of `core/src/lang.h`
  gives the owner of the item `low`, so `Heat` stays no item), and the boil is read on `temp` only (S85). `EST013`
  compared the exact written time, so `simmer(424.5 s)`, printed `424..425 s`, was reported against `425..819 s`; the
  written upper end is now rounded up (D11, S28). An `EST013` hidden by `@allow` still notes the source it read: the
  text prints no line `estimates`, since no diagnostic of the estimates is reported, and the JSON's
  `estimates.sources` names the source, as for a hidden `ASM010` (`estimates/line-allowed`), so `sources=` is not empty
  but absent (S82). The package's `riseTime` and thicknesses meet the order the oracle now checks (S86).
- P4-5: whether `G-REPO-SEPARATION` counts the lines of `reference/estimates.md` and `cli/README.md` as expected
  outputs; if it does, they are a commit before the bump of `estimates/package.ozen`.

---

## 4. Behaviour

### 4.1 Refresh (R, no output changes) and the tools

- **S1** `scripts/check-layers.py` refuses an exception marked `P5`; `scripts/layer-exceptions.txt` names `P6` only,
  and every case of `scripts/test-check-layers.sh` that expects an exception to be accepted names `P6`.
- **S2** One function, `ozni_estimate_leaf_time`, gives a leaf's time, and `ozni_estimate_until` calls it.
- **S3** `scripts/check-estimates-layer.py` has no mode `--ir-base` or `--until-base`, and no script but
  `scripts/es-oracle.py` reads the values of `nominalCutSize` or of the package's heating fields (the variants of
  `scripts/check-estimates-layer.py` rewrite their text only).
- **S4** Golden expectations write the estimates' version as `{{ESTIMATES_VERSION}}`, `scripts/run-golden.sh` replaces
  it with the version of `estimates/package.ozen`, and `G-REPO-VERSION` refuses a literal estimates version in a golden
  output or a bundle header.
- **S5** `scripts/compare-outputs.py` compares the paths `check.record.estimates-off` (`check --record --estimates
  off`) and `build.estimates-off` (`build --estimates off`).
- **S6** Every output of the goldens, the samples and the renderer inputs is the same at the end of Phase 1 as at the
  range start (`G-EM-SAME` with no `Changed output:` line).

### 4.2 The inputs of the model

- **S7** A leaf cut without a written size is estimated at the size in the IR: an onion `cut(roughChop)` simmered
  `until: doneness >= done` gives `ASM010 ["simmer", "425..819 s", "heating"]` with P4-1's data (D8), as
  `cut(roughChop, 3 mm)` does (probe nom).
- **S8** A written size is used as at the range start: `cut(roughChop, 10 mm)` gives `480..900 s` (probe soup).
- **S9** No estimate reads `nominalCutSize`: a project's `property nominalCutSize` changes no estimate; the package
  keeps the property and its checks (`EST010`, `EST012`), so a project's `property mine = nominalCutSize` and
  `@allow(cutSizeKey)` give with the estimates off what they gave at the range start.
- **S10** A field named by the target is used whatever the size: cabbage `cut(roughChop)` simmered `until: doneness >=
  done` gives `ASM010 ["simmer", "180..360 s", "heating"]` (probe cab; `SCH012` at the range start).
- **S11** `direct` is no field of a heating section: written, it is `EST003` with the estimates on; the std's data
  write `done:` in its place, and no line of `scripts/unread-fields.txt` names `direct`.
- **S12** A whole leaf of an ingredient with `thickness` is estimated at it: a project's taro with `thickness: 40 mm`,
  `at: 10 mm`, `heatUp: 3..5 min`, `soften: 8..12 min`, simmered whole `until: doneness >= done`, gives `3360..5520 s`.
- **S13** A whole leaf of an ingredient without `thickness`, a leaf in pieces without a size, and a leaf of another
  form count as `at` thick: the same taro without `thickness` gives `660..1020 s`.
- **S14** A `thickness` of another kind is `EST004`, and one whose lower end is not above 0 is `EST008`; that
  ingredient's section is then not used, as for any field with a fault (`estimates/value-zero-done`): its steps with
  `until:` are `SCH012`.
- **S15** The std's estimates give `thickness` to `Onion`, `Carrot` and `Potato`, each with `@source` and a line of
  `spec/sources/search-log.yaml`.
- **S16** The time of an `until:` step with a `heat` argument adds the volume of its liquids below `boiling` times the
  `riseTime` of its heat: an onion `cut(roughChop, 10 mm)` with `500 ml` of water simmered (heat `low`) `until:
  doneness >= done`, with a project's `riseTime = { low: 10 min/L, medium: 6 min/L, high: 4 min/L }`, gives
  `780..1200 s`.
- **S17** A liquid at `temp: boiling` (after `boilWater`) adds no rise, and neither does a liquid held by another food
  after `absorbs:` (cabbage seasoned with soy sauce and simmered `until:` without other liquid).
- **S18** A step without a `heat` argument, and a step without a liquid, add no rise.
- **S19** A step with one liquid of unknown volume, among known ones or alone, adds no rise.
- **S20** A step whose heat has no key in `riseTime` adds no rise.
- **S21** A rise that overflows the rational arithmetic adds nothing, and gives no other value.
- **S22** The rise is not added to a written time: `simmer([onion, water], 10 min)` keeps `600 s` in the schedule.
- **S23** The rise is added only when no leaf of the step has a `doneness` above `raw`: `samples/T2`'s
  `oyakodon.ozen:15` keeps `ASM010 ["simmer", "60..120 s", "heating"]` (`tests/cli/es-sample-t2.sh`).
- **S24** A `fry` written with `until:` whose step holds a raw liquid adds the rise of its `heat`.
- **S85** A step's heat is the argument whose parameter's type is the enum `Heat` of the std: a project's `enum Level
  { low, high }` and the package's `Hardness` at `medium` add no rise. A liquid is at the boil by its axis `temp`
  only: a liquid whose own axis is at a value named `boiling` and whose `temp` is `room` adds its rise.

### 4.3 Written times

- **S25** A heating step whose written time's upper end is below the lower end of a leaf's time gives `EST013` at the
  step with the action, the ingredient, the written time and the leaf's time: an onion `cut(roughChop, 10 mm)`
  `simmer(1 s)` gives `EST013 ["simmer", "Onion", "1 s", "480..900 s"]` (probe s15).
- **S26** A written time at or above the lower end of each leaf's time gives nothing: `simmer(100 min)` (probe
  written), and `simmer(8 min)` (`480 s`, the lower end).
- **S27** A written time that is a range is compared by its upper end: `simmer(4..7 min)` of the same onion gives
  `EST013`, and `simmer(5..9 min)` gives nothing.
- **S28** The lower end of a leaf's time is compared rounded down to a whole second, and the written upper end rounded
  up, the values their arguments print: an onion `cut(slice, 3 mm)` (`425.4..818.1 s` with P4-1's data, D8)
  `simmer(425 s)` gives nothing, `simmer(424.5 s)` (printed `424..425 s`) gives nothing, and `simmer(424 s)` gives
  `EST013` with `"425..819 s"`.
- **S29** A step written with a time and `until:` is compared with its written time: `simmer(1 min, until: doneness
  >= done)` gives `EST013` (probe written2).
- **S30** A leaf whose `doneness` before the step is at or above the target, and a leaf without a time for the action,
  are not compared.
- **S31** A step whose target is `par` compares with the leaf's `par:` field, and a leaf without one is not compared.
- **S32** Among the short leaves the one with the largest lower end is named, and a step gets one `EST013`.
- **S33** The rise is not added to the leaf's time compared with a written time.
- **S34** With the estimates off there is no `EST013`; with `--record` it is reported as without it.
- **S35** The samples `T4` (the fried onion of `karubiTopping.ozen`) and `dishLunch` (the simmered onion of
  `misoSoup.ozen`) report `EST013`, and their `expect.yaml` count it.
- **S36** `EST013` of a heating step written in a menu is reported as in a recipe.
- **S81** A time that the parameter's default supplies is not written, so it is not compared: a project's heating
  action whose time defaults to `1 s`, called without a time, gives no `EST013`, and the same call written with `1 s`
  gives it.
- **S82** An input whose only `EST013` is hidden by `@allow` prints no line `estimates` (no diagnostic of the estimates
  is reported), and its JSON's `estimates.sources` names the source the hidden `EST013` read, as for a hidden `ASM010`.

### 4.4 The order of adding

- **S37** A step that combines a heated leaf whose time to `done` has an upper end below the lower end of a raw leaf's
  gives `EST001` with the heated and the raw ingredient: a heated onion `cut(slice, 3 mm)` and a raw carrot
  `cut(roughChop, 25 mm)` simmered together (`cut(roughChop, 20 mm)` before P4-1's data, D8, D12; probe
  `p5now/order`).
- **S38** Overlapping times give nothing: probe ord (onion `10 mm`, `480..900 s`; carrot `10 mm`, `540..810 s`).
- **S39** A heated leaf whose upper end equals a raw leaf's lower end gives no `EST001`.
- **S40** A leaf without a time for the step's action is not compared.
- **S41** The package and `core/src/estimate_fields.def` have no field `hardness`, and a project's `hardness:` is
  `EST003` with the estimates on.
- **S42** The package keeps `enum Hardness`, which no code of the core names (no lang item `Hardness`), so
  `argcheck/enum-other-enum` and `estimates/package-visible`, which the range does not change, print as at the range
  start with the estimates off.
- **S43** A step gets at most one `EST001`.
- **S44** The order compares every leaf of a step: a step of 66 leaves whose only uneven pair holds the 65th and the
  66th gives `EST001`.

### 4.5 The windows of waiting

- **S45** A run of waiting steps on a value with a `Hazard` leaf whose summed time has a lower end above the upper end
  of `waitLimit` gives `EST014` at the last waiting step with the ingredient, the wait and the limit: fried chicken
  rested `5 h` (probe 08a, `p5now/rest`). A value with several `Hazard` leaves names the first (a boiled egg and fried
  chicken rested together name the egg).
- **S46** Two rests of `1 h` and `1.5 h` in a row give `EST014` against a limit of `2 h`. A run whose two rests are
  each over the limit (`3 h`, then `1 h`) gives one `EST014`, at its last rest, with the sum; two runs on one value,
  split by a step that does not wait (`chill`), give one each.
- **S47** A rest of `1 h` gives nothing, and a step that is not a waiting step between two rests of `1.5 h` ends the
  run.
- **S83** A `make` and a `combine` end a run, as any step that gives a copy of its input does: a rest of `1.5 h`, a
  `combine` and a rest of `1.5 h` give nothing, and so does a menu that rests `1.5 h` what a `make` returns after a
  rest of `1.5 h` in its recipe.
- **S48** A run whose sum equals the limit (`2 h` against `waitLimit = 2 h`) gives nothing.
- **S49** A value without a `Hazard` leaf gives nothing (a rested carrot).
- **S50** A chilled `Hazard` leaf rested `3 h` gives `EST014`: the leaf's `temp` is not read.
- **S51** A user's action with `waits: true` counts as `rest` does.
- **S52** A waiting step in a menu (`let z = rest(y, 3 h)`) counts, and a dish made early in a schedule without a
  waiting step gives nothing.
- **S53** With the estimates off there is no `EST014`.
- **S54** With `--record`, `EST014` is reported as without it.
- **S55** A bundle of a package whose module writes `waitLimit` gives the same `EST014` as the package checked itself,
  and a bundle keeps the `waitLimit` a module imports from a dependency.
- **S84** A bundle keeps only the properties the estimates read (`riseTime`, `waitLimit`): a module's
  `nominalCutSize` that no recipe names is not kept, with the estimates on and off, as at the range start.

### 4.6 The estimates' properties

- **S56** The package's `riseTime` and `waitLimit` are read, and a project's property of the same name replaces the
  package's (`EST007`, an info); a module without its own `waitLimit` is judged against the package's `2 h`, and one
  that imports a dependency's `waitLimit` against it, with no `EST007`.
- **S57** A key of `riseTime` that is not a value of `Heat` is `EST003`, a value of the wrong dimension `EST004`, a
  lower end not above 0 `EST008`, and the value is not used.
- **S58** A key of `riseTime` written twice is `EST003` at its second, a range from high to low `EST011`, and a
  `riseTime` that is not a record `EST004`.
- **S59** `ozen debug std-check` reports the same codes for the package's properties, and `G-API-ESTIMATES-LAYER` pins
  one `EST003` on the variant `typo-key`.
- **S60** The variants of `G-API-ESTIMATES-LAYER` are `empty`, `scaled`, `broken`, `no-properties` and `typo-key`, and
  each changes only `ASM010`, the codes of `EST` and the times.
- **S61** `G-CORE-ESTIMATES-SEPARATE` refuses `riseTime` and `waitLimit` under `stdlib/`.
- **S62** `--deny shortHeating` makes `EST013` an error and `@allow(shortHeating)` on the step hides it, as for any
  code; the same holds for `hazardWait`; with the estimates off, both names are known to `@allow` (no `NAM017`).
- **S86** The package's data keep their order: each end of `riseTime` is at least the same end at a higher heat (`low`,
  `medium`, `high`), and the upper end of an ingredient's `thickness` is at most the upper end of the std's `size`
  (`scripts/es-oracle.py`, `G-EST-ORACLE`).

### 4.7 Sources

- **S63** Every quantity of the package `estimates` has `@source`, and `tools/stdcheck/provenance.py --module
  estimates` counts the times, `at`, `thickness` and the properties.
- **S64** Each `@source(provisional)` of the package has a search in `spec/sources/search-log.yaml`
  (`tools/stdcheck/sources.py --module estimates`).
- **S65** A source the package cites is declared in `estimates/sources.ozen`, primary, with `url`, `title`,
  `retrieved`, `location` and a `quote` that holds the value's numbers.
- **S66** No estimate from the package's data names `unsourced` in the line `sources=`.

### 4.8 Codes and documents

- **S67** `core/src/diag_codes.def` holds the two rows of D17, `core/tests/diag-names.txt` their names,
  `phrases/en.ftl` and `ja.ftl` a message for each, and `renderers/lib/names.mjs` their argument kinds, which draw each
  message in both languages; no code is retired.
- **S68** No two codes of the registry share a name (`scripts/check-diag-registry.sh`), and `EST014`'s name is
  `hazardWait`.
- **S69** `reference/estimates.md` describes a leaf's time, the size of a cut, the thickness, the rise, the written
  times, the order and the windows, its table of codes lists `EST013` and `EST014`, it names no field `hardness` or
  `direct`, every line that names `Hardness` or `nominalCutSize` says that no estimate reads it, and its examples run
  (`G-DOCS-EXAMPLES`).
- **S70** `reference/diagnostics.md` describes `EST013` and `EST014`, as `tools/refgen/refgen.py` writes it
  (`G-DOCS-REFERENCE`).
- **S71** `estimates/README.md`, `docs/concept.md` and `reference/language.md` describe no field `hardness` but in the
  removed forms, the README says why `enum Hardness` and `nominalCutSize` stay, and the row of `props.hardness` names
  the heating times.
- **S72** `docs/gates.md` names the variants `no-properties` and `typo-key` and the two paths of S5.

### 4.9 Boundaries

- **S73** `schemas/`, `bindings/`, `VERSION` and `stdlib/` do not change in the range, and `estimates/package.ozen`
  changes in one commit, to `0.2.0`.
- **S74** Every output that differs between the range start (on its inputs) and `HEAD` before the bump (on its
  inputs), over the goldens, the samples and the renderer inputs, is a `- Changed output:` line of §9, and every such
  line differs (`G-EM-SAME`).
- **S75** For every input the range does not change (a sample's `expect.yaml` aside), the paths with the estimates
  off, and the runs written with `--estimates off`, print the same at `HEAD` before the bump as at the range start,
  with no exception (`G-EM-LANG`).
- **S76** The estimates change only `ASM010`, the codes of `EST` and the times (`G-API-ESTIMATES-LAYER`).
- **S80** The package's names are visible with the estimates off: a project's `property limit = waitLimit` and
  `property rise = riseTime`, and the `@source(cdcPreventingFoodPoisoning)` of a project's own data, each `NAM001` at
  the range start, pass with `--estimates off`. No input of the range start names them, so `G-EM-LANG` (S75) does not
  cover them.
- **S77** `EST013` and `EST014` are the same whatever `--emit` asks (`G-API-EMIT-SAME`).
- **S78** `build` of `samples/T1` and `check` of the golden input C2 timed take at most 1.5 times as long at `HEAD` as
  at the range start (`G-EM-TIME`).
- **S79** The commit of the bump changes `estimates/package.ozen`, the lines of `reference/estimates.md` that print
  the version and the bundle header of `cli/README.md`, and nothing else (`G-EM-BUMP`).

### 4.10 The changed outputs (predicted; §9 holds the lines)

| Golden or context | Change | Phase | S items |
| --- | --- | --- | --- |
| the inputs that cut without a size a food with the model and heat it with `until:` (counted at P2-1: `estimates/cut-nominal`, `cut-recut`, `cut-type-same`) | `ASM010`'s range, `SCH009`'s critical path, the schedules and the times of `debug steps` | 2 | S7 |
| `tests/golden/estimates/cut-size-*` (5 goldens) | their `ASM010` and schedules where a bad `nominalCutSize` value was replaced by the default (counted at P2-1); their `EST010` and `EST012` stay | 2 | S9 |
| every context of the definitions' paths (`check.emit-definitions`, `check.emit-all`, the masks, `debug.definitions`, `render`), `<global> \| debug.embedded-estimates` | the package loses `hardness`, gains `thickness`, `done` in place of `direct`, the two properties and `estimates/sources.ozen`; the registry gains `EST013` and `EST014` | 2–4 | S9, S11, S15, S41, S56, S67 |
| the inputs whose `until:` steps heat cabbage or bean sprouts (at P2-2: `sched/heat-direct-attribute`, `estimates/schedule-lowered-wash`) | `SCH012` becomes `ASM010`; schedules | 2 | S10 |
| the inputs whose `until:` steps heat a whole onion, carrot or potato | `ASM010`'s range; schedules | 2 | S12, S15 |
| the inputs whose `until:` steps with `heat` and no heated leaf hold a liquid below `boiling` | `ASM010`'s range; schedules | 2 | S16 |
| the inputs with a written time below a leaf's time (`samples/T4`, `samples/dishLunch` and goldens counted at P3-1) | `EST013`; the line `estimates`; the two samples' `expect.yaml` | 3 | S25, S35 |
| the 18 outputs with `EST001`, the 21 inputs that write `hardness` and the 3 that write `direct:` | `EST001` by time (some lose it); `EST003` for the field with the estimates on, the inputs unchanged (D22) | 2–3 | S11, S37–S41 |
| `decl/enum` (its own `enum Hardness`) | unchanged: the package keeps `enum Hardness`, so its `EST007` stays | 3 | S42 |
| the inputs that rest a `Hazard` food longer than `waitLimit` (counted at P3-3: none but the new goldens) | `EST014` | 3 | S45 |
| every output that prints the line `estimates` or the JSON field `estimates.sources` | `unsourced` leaves; the sources found by P4-1 appear | 4 | S63–S66 |
| new goldens of Phases 2–3 under `tests/golden/estimates/` and `tests/golden/bundle/` | one or more per form | 2–3 | S7–S62 |

---

## 5. Goals

`START` is the range start of §9. The commands run from the repository root, by hand, at the tasks and phase gates
of §6. The last run of `G-EM-SAME`, `G-EM-LANG` and `G-EM-TIME` is before the bump (P4-4); `G-EM-SURFACE` runs before it
(count 0) and after it (count 1), and `G-EM-BUMP` after it (P4-5).

| ID | Command | Passes when |
| --- | --- | --- |
| `G-EM-LINT` | `scripts/goals.sh --lint` | exit 0, no `FAIL` line |
| `G-EM-PUSH` | `scripts/goals.sh --push-local` | `push-local: N goals, N passed, 0 failed, S not run`, and the `not run:` lines are the 11 of §9 |
| `G-EM-CI` | `scripts/check-ci-green.sh --sha "$(git rev-parse HEAD)" --ref refs/heads/main --wait 3000`, then `gh run list --workflow agents.yml --commit "$(git rev-parse HEAD)"` | both report success for the pushed SHA (for a push of `plans/` only, the `agents.yml` run alone) |
| `G-EM-SAME` | the first block below | its lines are one `compare: N contexts, M runs, 0 differ, K allowed, 0 stale`, with no `removed:` or `stale:` line (S6, S74) |
| `G-EM-LANG` | the first block below | one line `lang: 0`, and no line `lang: the comparison did not run` (S42, S75); it covers the inputs the range leaves unchanged, so an input that names a name the package gained, which no input of the range start does, is outside it and is S80's |
| `G-EM-TIME` | the first block below | `time: ok` (S78): both builds of `samples/T1` exit 0, both checks exit with the same status, and neither is slower than 1.5 times |
| `G-EM-NO-P5` | `grep -cP '^[a-z]+\t\S+\t\S+\tP5\t' scripts/layer-exceptions.txt; grep -c '"P5"' scripts/check-layers.py` | `0` and `0` (S1) |
| `G-EM-GONE` | the second block below | `gone: 0 0 0 1 1` (S9, S11, S41, S42) |
| `G-EM-SURFACE` | `git diff --stat START HEAD -- schemas bindings VERSION stdlib; git log --format=%h START..HEAD -- estimates/package.ozen \| wc -l` | the diff is empty, and the count is 0 before P4-5 and 1 after it (S73) |
| `G-EM-BUMP` | the third block below | `bump: ok` (S79) |

```bash
EM=plans/ozen-estimates-models.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$EM")
w=$(mktemp -d)
scripts/build-plain.sh "$START" "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null
git worktree add --detach "$w/start" "$START" >/dev/null

# G-EM-SAME (S6, S74): the range start's build on its own inputs, HEAD's build on HEAD's inputs
sed -n 's/^- Changed output: //p' "$EM" > "$w/changed.txt"
python3 -B scripts/compare-outputs.py --base-inputs "$w/start" --changed "$w/changed.txt" \
  "$w/base/ozen" "$w/new/ozen" tests/golden samples renderers/test/inputs | grep -E '^(removed|stale|compare): '

# G-EM-LANG (S75): with the estimates off, no input the range leaves unchanged prints differently; no allowed line
python3 -B scripts/compare-outputs.py --base-inputs "$w/start" "$w/base/ozen" "$w/new/ozen" \
  tests/golden samples renderers/test/inputs > "$w/all.txt"
tail -n 1 "$w/all.txt" | grep -q '^compare: ' || echo "lang: the comparison did not run"
off='((check|check\.json|debug\.ir|debug\.schedule|check\.record|build|bundle)\.estimates-off|as-written: [^|]*--estimates off[^|]*)'
echo "lang: $(sed -nE "s/^differ: (\S+).* \| $off\$/\1/p" "$w/all.txt" | sort -u | while read -r f; do
  test -e "$w/start/$f" && git diff --quiet "$START" HEAD -- "$f" ':(exclude,glob)**/expect.yaml' && echo "$f"; done | wc -l)"

# G-EM-TIME (S78): 5 runs each of build on samples/T1 and of check on the golden input C2 timed; best time of each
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
# G-EM-GONE (S9, S11, S41, S42): the fields hardness and direct are gone from the data and the estimates' code, no
# model reads nominalCutSize, and enum Hardness and property nominalCutSize stay in the package
echo "gone: $(git grep -nwE 'hardness|direct' -- estimates/ingredients.ozen | wc -l)" \
  "$(git grep -nwE 'Hardness|hardness|direct' -- core/src/estimate.c core/src/estimate_check.c core/src/estimate_stage.c \
     core/src/estimate_fields.def core/src/estimate_items.def | wc -l)" \
  "$(git grep -nwE 'nominalCutSize|nominal|direct' -- core/src/estimate.c scripts/es-oracle.py | wc -l)" \
  "$(grep -c '^enum Hardness ' estimates/prelude.ozen)" "$(grep -c '^property nominalCutSize ' estimates/prelude.ozen)"
```

```bash
# G-EM-BUMP (S79): the one commit of the range that changes estimates/package.ozen changes nothing but the version
EM=plans/ozen-estimates-models.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$EM")
B=$(git log -1 --format=%H "$START..HEAD" -- estimates/package.ozen)
files=$(git diff --name-only "$B~1" "$B" | sort | tr '\n' ' ')
other=$(git diff -U0 "$B~1" "$B" | grep -E '^[-+][^-+]' | grep -vcE 'version: "0\.[12]\.0"|estimates: "0\.[12]\.0"|estimates version=0\.[12]\.0 ')
test -n "$B" && test "$files" = "cli/README.md estimates/package.ozen reference/estimates.md " && test "$other" = 0 \
  && grep -q 'version: "0.2.0"' estimates/package.ozen && echo "bump: ok" || echo "bump: $B [$files] $other"
```

### 5.1 Standing goals this plan adds or changes

| Goal | Gate | What it checks after this plan |
| --- | --- | --- |
| `G-CORE-GOLDEN` | `linux` | the goldens of §4.10 and §5.2: S7–S62 through their inputs, with the placeholder of S4 |
| `G-EST-ORACLE` | `checks` | `scripts/es-oracle.py`: `ASM010` for every section, cut and whole leaf, with and without a rise (S7–S24), and, at the boundaries of each leaf's time and of `waitLimit`, `EST013` (S25–S28), `EST001` (S37–S39) and `EST014` (S45–S48); at least 36 cases; its recipes print no `unsourced` after P4-1 (S66); a written time half a second below a leaf's lower end gives nothing (S28); the order of `riseTime` by heat and a thickness within the std's `size` (S86) |
| `G-API-ESTIMATES-LAYER` | `checks` | S59, S60, S76: the variants `no-properties` and `typo-key`, and `debug std-check` of `typo-key` with one `EST003` |
| `G-CORE-ESTIMATES-SEPARATE` | `lint` | S61: the two properties refused under `stdlib/` |
| `G-CORE-LAYERS` | `lint` | S1: `scripts/check-layers.py` and its self-test refuse `P5` |
| `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, `G-REND-TESTS` | `lint`, `lint`, `checks` | S67, S68: two rows appended, each shown by a golden; no two codes share a name; `renderers/test/em-diag-kinds.test.mjs` draws both messages with their argument kinds |
| `G-CORE-UNREAD-FIELDS` | `lint` | S11: no line names `direct`; `thickness` is read |
| `G-CORE-LANG-ITEMS` | `lint` | `whole`, `boiling` and `Heat`'s values in `core/src/lang_items.def`; the two properties in `core/src/estimate_items.def`, read as a table from P2-4, without `Hardness`, with `nominalCutSize` and `CutStyle` for the checks; no line of `scripts/lang-items-allow.txt` names `Hardness` |
| `G-CORE-TABLES` | `lint` | the row `PROPS_HARDNESS`'s word and replacement against the table of removed forms (its fourth column is S71's command) |
| `G-REPO-VERSION` | `checks` | S4: no literal estimates version in a golden output or a bundle header |
| `G-REPO-SELFTESTS`, `G-REPO-SELFTEST-COVERAGE` | `checks`, `lint` | the cases of S1, S3, S4, S5, S60 and S68; `bundle-estimates-off` of `scripts/test-compare-outputs.sh` (S84); `written-exact`, `rise-order`, `thickness-size` and `thickness-size-equal` of `scripts/test-es-oracle.sh` (S28, S86) |
| `G-CLI-TESTS` | `checks` | `tests/cli/es-line-build.sh` reads the version from the package and the sources after P4-1; `tests/cli/es-sample-t2.sh` (S23); `tests/cli/es-names-off.sh` (S80) |
| `G-API-EMIT-SAME` | `checks` | S77 |
| `G-STD-PHRASES` | `checks` | S56: the phrases `property-rise-time` and `property-wait-limit` |
| `G-STD-PROVENANCE`, `G-STD-SOURCES` | `checks` | S63–S65: every quantity of the package with a source (`at` and the properties' values included); the searches; `estimates/sources.ozen`; a record's quote matched with each value |
| `G-SAMPLE-CHECK` | `checks` | S35: `T4`'s and `dishLunch`'s `expect.yaml` with `EST013`; the other samples keep their status |
| `G-DOCS-EXAMPLES`, `G-DOCS-REFERENCE` | `checks` | S69–S71, at each task that changes what they show (D21) |
| `G-VOCAB-FROZEN` | `lint` | `spec/vocab` and `tools/vocabcheck` unchanged |

A failing test is not weakened; its cause is found, and a disagreement with §4 is fixed in §4 with its reason.

### 5.2 Self-tests and goldens

The goldens of the model give their own data (a project's ingredient and properties) wherever the subject is the
model, so that P4-1's sources do not move their expectations; those of the std's data (S10, S15, S35) name the std's
ingredients. Each golden of a new code runs `check` with and without `--estimates off` (S34, S53, S76) and with
`--record` where the plan says what it does (S34, S54). The oracle (`G-EST-ORACLE`) generates its boundary cases from
the package's data, independently of the goldens.

| Test | What it decides | Task |
| --- | --- | --- |
| `scripts/test-check-layers.sh` cases `plan-p5-refused` (new), `exception-plan-p3`, `exception-used`, `exception-stale` (now naming `P6`) | S1 | P1-1 |
| `G-EM-SAME` with no line; `G-EST-ORACLE`; `git grep -n 'ozni_estimate_leaf_time(' -- core/src` shows its definition and its call in `ozni_estimate_until` | S2, S6 | P1-2 |
| S3's command (`git grep -n -- '--ir-base\|--until-base' -- scripts` lists nothing; `git grep -n 'nominal_sizes\|compare_until' -- scripts` lists nothing; `git grep -ln 'nominalCutSize\|heatUp' -- 'scripts/*.py'` lists `scripts/check-estimates-layer.py` (the variants that rewrite the text, until P2-1 removes `no-nominal` and `typo-key`), `scripts/es-oracle.py` (the one reader of the values) and `scripts/rules_core.py` (the pattern of `G-CORE-ESTIMATES-SEPARATE`), and no other); `scripts/test-check-estimates-layer.sh` without the cases `base-*` and `until-*` | S3 | P1-3 |
| `scripts/test-run-golden.sh` cases `estimates-version` (a placeholder passes), `estimates-version-wrong`, `estimates-version-not-std`, `estimates-version-package` (the version of `estimates/package.ozen` without `--estimates-version`), `estimates-version-literal` (a wrong literal fails); `scripts/test-rules-repo.sh` cases `estimates-literal-in-golden`, `estimates-literal-in-json`, `estimates-literal-in-bundle-header`, `estimates-placeholder-in-json` (an input's bundle header is not read) | S4 | P1-4 |
| `scripts/test-compare-outputs.sh` case `estimates-off-paths` (a program whose `check --record --estimates off` differs is reported on the path `check.record.estimates-off`) | S5 | P1-5 |
| goldens `estimates/cut-unsized` (S7, S8 in one input), `estimates/cut-size-*` (their estimates without `nominalCutSize`), `estimates/nominal-name` (a project's `property mine = nominalCutSize` and `@allow(cutSizeKey)`, with and without `--estimates off`); `G-EST-ORACLE` | S7–S9 | P2-1 |
| goldens `estimates/done-any-size` (the std's cabbage), `estimates/direct-field` (`EST003`) | S10, S11 | P2-2 |
| goldens `estimates/whole-thickness`, `estimates/whole-at`, `estimates/thickness-field` (`EST004`, `EST008`), `estimates/std-whole` (the std's onion, carrot and potato) | S12–S15 | P2-3 |
| goldens `estimates/rise`, `estimates/rise-boiling`, `estimates/rise-none` (no heat, no liquid, one liquid of unknown volume, a heat without a key), `estimates/rise-overflow`, `estimates/rise-written`, `estimates/rise-heated-pot`, `estimates/rise-fry`; `tests/cli/es-sample-t2.sh` | S16–S24 | P2-4 |
| goldens `estimates/properties` (`EST007`, `EST003`, `EST004`, `EST008`, `EST011`), `estimates/properties-twice` (a key twice), `estimates/properties-record` (not a record); `debug std-check` of the variants `broken` and `typo-key`; `scripts/test-check-lang-items.sh` cases of a second table; `scripts/test-check-estimates-layer.sh` cases of the variants `no-properties` and `typo-key`; `G-API-ESTIMATES-LAYER`; `scripts/test-rules-core.sh` case naming `waitLimit` in a std file | S56–S61 | P2-4 |
| goldens `estimates/written-short` (S25, `--estimates off`, `--record`), `estimates/written-enough`, `estimates/written-range`, `estimates/written-rounding`, `estimates/written-until`, `estimates/written-leaves` (a done leaf, a leaf without data, two short leaves), `estimates/written-par`, `estimates/written-no-rise`, `estimates/written-menu`; `samples/T4/expect.yaml`, `samples/dishLunch/expect.yaml` | S25–S36 | P3-1 |
| goldens `estimates/order-time`, `estimates/order-overlap` (probe ord; equal ends), `estimates/order-no-data`, `estimates/order-many`, `estimates/hardness-field` (`EST003`), the existing `estimates/order-*` (changed outputs); `G-EM-LANG` (S42's two inputs) | S37–S44 | P3-2 |
| `scripts/test-check-diag-registry.sh` case `shared-name`; goldens `estimates/wait-long` (probe 08a; `--estimates off`, `--record`), `estimates/wait-sum`, `estimates/wait-short` (one rest of 1 h; a break between two; a sum at the limit), `estimates/wait-no-hazard`, `estimates/wait-chilled`, `estimates/wait-user-action`, `estimates/wait-menu`, `estimates/wait-limit` (a project's `waitLimit`, one module per fault, a range), `bundle/estimates-properties` with `bundle/estimates-properties-bundled`, `estimates/levels` (`--deny`, `@allow` of both new codes); `scripts/test-es-oracle.sh` cases `wait`, `wait-at-limit`, `wait-each` | S45–S58, S62, S68 | P3-3 |
| `G-STD-PROVENANCE`; `G-STD-SOURCES`; the cases of `tools/stdcheck` for a property's values and a record's quote (`scripts/test-stdcheck.sh`: `provenance-estimates-at`, `provenance-estimates-record`, `sources-estimates-property-quote`, `sources-estimates-no-quote`, `sources-estimates-unsearched`); the line `sources=` of the goldens and of `G-EST-ORACLE` (no `unsourced` from the package; `scripts/test-es-oracle.sh` cases `sourced` and `unsourced`) | S63–S66 | P4-1 |
| `tests/cli/es-names-off.sh` (S80); goldens `bundle/estimates-nominal` (S84, the bundle with the estimates on and off), `bundle/estimates-properties-dep` (S55), `estimates/rise-not-heat` (S85), `estimates/written-default` (S81), `estimates/written-allowed` (S82); cases added to `estimates/written-rounding` (`424.5 s`, S28), `estimates/wait-limit` (the package's limit and a dependency's, S56), `estimates/wait-sum` (S45, S46), `estimates/wait-menu` (S83), `estimates/levels` (`--estimates off`, S62) and `estimates/written-short` (`--format sarif`, S34); `renderers/test/em-diag-kinds.test.mjs` (S67); `scripts/test-compare-outputs.sh` case `bundle-estimates-off`; `scripts/test-es-oracle.sh` cases `written-exact`, `rise-order`, `thickness-size`, `thickness-size-equal` | S28, S34, S45, S46, S55, S56, S62, S67, S80–S86 | P4-3 |

The goldens that are green when added, because they pin a behaviour the plan keeps (S13's `whole-at`, S17's
`rise-boiling`, S18's to S20's `rise-none`, S21's `rise-overflow`, S22's `rise-written`, S23's `rise-heated-pot`, S26's
`written-enough`, S40's `order-no-data`, S9's `nominal-name`, and any other that its parent passes), get their lines
in `scripts/red-first-exceptions.txt`, with their reasons, in a commit after the one that adds them (D4). The goldens of
P2-4 write a project's `riseTime`, whose `EST007` is new, so they are red at their addition and need no line; so do
P3-3's goldens but `wait-long` and `levels` with a project's `waitLimit` (`wait-short` and `wait-no-hazard` among
them), and `wait-long` and `levels` gain `EST014`. Of P4-3's, `estimates-properties-dep`, `written-allowed`,
`written-default`, `renderers/test/em-diag-kinds.test.mjs` and `tests/cli/es-names-off.sh` pin behaviour the plan keeps and have
their lines; `estimates-nominal` and `rise-not-heat` are red at their addition, and the cases added to existing goldens
are no new expectation files.

### 5.3 Coverage

| S | Aspect | Test or goal | Break it by | Task |
| --- | --- | --- | --- | --- |
| S1 | data | `G-EM-NO-P5`; `test-check-layers.sh` `plan-p5-refused` | keep `P5` in `PLANS` | P1-1 |
| S2 | path | `G-EM-SAME` with no line; `G-EST-ORACLE`; the grep of §5.2 | let `ozni_estimate_until` keep its own copy of the model and change the function's square to a cube | P1-2 |
| S3 | data | S3's command | keep the mode `--ir-base` | P1-3 |
| S4 | normal | `test-run-golden.sh` `estimates-version` | substitute the std's version for the estimates' | P1-4 |
| S4 | not applied | `test-rules-repo.sh` `estimates-literal-in-golden` | drop the rule's pattern for the estimates | P1-4 |
| S5 | path | `test-compare-outputs.sh` `estimates-off-paths` | leave `--estimates off` out of the new path's arguments | P1-5 |
| S6 | path | `G-EM-SAME` with no line at the P1 gate | print the placeholder's name in place of the version | P1-6 |
| S7 | normal | golden `estimates/cut-unsized`; `G-EST-ORACLE` (the cut `cut(roughChop)`) | keep reading `nominalCutSize` | P2-1 |
| S8 | normal | golden `estimates/cut-unsized` (the written size) | read the default size in place of a written one | P2-1 |
| S9 | not applied | golden `estimates/nominal-name`; goldens `estimates/cut-size-*`; `G-EM-GONE` (the last count) | remove `property nominalCutSize` from the package | P2-1 |
| S10 | normal | golden `estimates/done-any-size`; `G-EST-ORACLE` | scale a `done:` field by the thickness | P2-2 |
| S11 | not applied | golden `estimates/direct-field`; `G-CORE-UNREAD-FIELDS`; `G-EM-GONE` | keep the row `direct` | P2-2 |
| S12 | normal | golden `estimates/whole-thickness`; `G-EST-ORACLE` (a whole leaf) | read `at` for a whole leaf | P2-3 |
| S13 | bounds | golden `estimates/whole-at` | give a whole leaf without `thickness` no time | P2-3 |
| S14 | not applied | golden `estimates/thickness-field` | accept a `thickness` of `0 mm` | P2-3 |
| S15 | data | golden `estimates/std-whole`; `G-STD-PROVENANCE`; `G-STD-SOURCES` | drop `thickness` from `Potato` | P2-3 |
| S16 | normal | golden `estimates/rise`; `G-EST-ORACLE` (a step with water) | count the first liquid only, with two liquids | P2-4 |
| S17 | not applied | golden `estimates/rise-boiling` (boiled water; a seasoning absorbed by `season`) | add the rise for every liquid leaf, held ones included | P2-4 |
| S18 | not applied | golden `estimates/rise-none` (no heat, no liquid) | read `riseTime` of `low` for a step without `heat` | P2-4 |
| S19 | not applied | golden `estimates/rise-none` (one liquid of unknown volume) | add the rise of the known liquids | P2-4 |
| S20 | not applied | golden `estimates/rise-none` (a `riseTime` without `high`) | read `low` for a missing key | P2-4 |
| S21 | bounds | golden `estimates/rise-overflow` (a `riseTime` near the largest rational) | let an overflowed product be the range `0..0` | P2-4 |
| S22 | not applied | golden `estimates/rise-written` (`debug schedule`, a step with a time and `until:`) | take a step written with a time and `until:` as untimed | P2-4 |
| S23 | not applied | `tests/cli/es-sample-t2.sh`; golden `estimates/rise-heated-pot` | add the rise whatever the leaves' `doneness` | P2-4 |
| S24 | path | golden `estimates/rise-fry` | read the rise for `simmer` only | P2-4 |
| S25 | normal | golden `estimates/written-short`; `G-EST-ORACLE` (the lower end minus 1 s) | compare with the upper end of the leaf's time | P3-1 |
| S26 | bounds | golden `estimates/written-enough`; `G-EST-ORACLE` (the lower end) | report when the written time equals the lower end | P3-1 |
| S27 | bounds | golden `estimates/written-range`; `G-EST-ORACLE` (a written range across the lower end) | compare the written lower end | P3-1 |
| S28 | bounds | golden `estimates/written-rounding`; `G-EST-ORACLE` | compare with the exact lower end | P3-1 |
| S28 | bounds | golden `estimates/written-rounding` (`424.5 s`, printed `424..425 s`); `G-EST-ORACLE` (half a second below the lower end); `test-es-oracle.sh` `written-exact` | compare the exact written time | P4-3 |
| S29 | path | golden `estimates/written-until` | skip steps marked `timed` with `until:` | P3-1 |
| S30 | not applied | golden `estimates/written-leaves` (a done leaf, a leaf without data) | compare leaves already at the target | P3-1 |
| S31 | normal | golden `estimates/written-par` | read the model for `par` | P3-1 |
| S32 | bounds | golden `estimates/written-leaves` (two short leaves) | name the first short leaf | P3-1 |
| S33 | not applied | golden `estimates/written-no-rise` | add the rise to the compared time | P3-1 |
| S34 | not applied | golden `estimates/written-short` with `--estimates off` and `--record`; `G-API-ESTIMATES-LAYER` | report with the estimates off | P3-1 |
| S34 | format | golden `estimates/written-short` with `--format sarif` | leave `EST013` out of SARIF's results | P4-3 |
| S35 | path | `G-SAMPLE-CHECK` (`T4`); `G-EM-SAME` | make the request of written times for `simmer` only, so `T4`'s `fry` gives nothing | P3-1 |
| S36 | path | golden `estimates/written-menu` | make the request in recipes only | P3-1 |
| S37 | normal | golden `estimates/order-time`; `G-EST-ORACLE` (pairs at the boundary) | compare the raw leaf's upper end | P3-2 |
| S38 | bounds | golden `estimates/order-overlap` | report an overlap | P3-2 |
| S39 | bounds | golden `estimates/order-overlap` (equal ends) | report when the ends are equal | P3-2 |
| S40 | not applied | golden `estimates/order-no-data` | give a leaf without data the time 0 | P3-2 |
| S41 | not applied | golden `estimates/hardness-field`; `G-EM-GONE` | keep the row `hardness` | P3-2 |
| S42 | not applied | `G-EM-LANG` (`argcheck/enum-other-enum`, `estimates/package-visible`); `git diff --quiet START HEAD -- tests/golden/estimates/package-visible.ozen tests/golden/argcheck/enum-other-enum.ozen`; `G-EM-GONE` (the fourth count) | remove `enum Hardness` from the package | P3-2 |
| S43 | bounds | golden `estimates/order-time` (three leaves, two pairs) | report every pair | P3-2 |
| S44 | bounds | golden `estimates/order-many` | keep the cap of 64 leaves | P3-2 |
| S45 | normal | golden `estimates/wait-long`; golden `estimates/wait-limit` (a rest of 1.5 h against `1..2 h`); `G-EST-ORACLE` (the limit plus 1 s, and the lower end plus 1 s of a range) | compare with the limit's lower end | P3-3 |
| S45 | bounds | golden `estimates/wait-sum` (a boiled egg and fried chicken rested together name the egg) | name the last `Hazard` leaf | P4-3 |
| S46 | normal | golden `estimates/wait-sum` | judge each waiting step alone | P3-3 |
| S46 | bounds | golden `estimates/wait-sum` (`3 h` then `1 h`: one `EST014`, at the last rest) | judge each rest of a run that is over the limit | P4-3 |
| S46 | path | golden `estimates/wait-sum` (two runs split by `chill`: one each) | keep the run across a step that does not wait | P4-3 |
| S47 | bounds | golden `estimates/wait-short` | let a step that does not wait keep the run | P3-3 |
| S48 | bounds | golden `estimates/wait-short` (the sum at the limit); `G-EST-ORACLE` | report at the limit | P3-3 |
| S49 | not applied | golden `estimates/wait-no-hazard` | judge every leaf | P3-3 |
| S50 | normal | golden `estimates/wait-chilled` | skip leaves at `chilled` | P3-3 |
| S51 | path | golden `estimates/wait-user-action` | count `rest` by its name | P3-3 |
| S52 | path | golden `estimates/wait-menu` | make the request only in recipes | P3-3 |
| S53 | not applied | golden `estimates/wait-long` with `--estimates off`; `G-API-ESTIMATES-LAYER` | report with the estimates off | P3-3 |
| S54 | path | golden `estimates/wait-long` with `--record` | skip the windows with `--record` | P3-3 |
| S55 | path | goldens `bundle/estimates-properties` (the bundle keeps the module's `waitLimit`) and `bundle/estimates-properties-bundled` (its check gives the same `EST014`) | drop the package's own properties from a bundle's checks | P3-3 |
| S55 | path | golden `bundle/estimates-properties-dep` (a dependency's `waitLimit` imported by a module; with the estimates on and off) | keep a dependency's module only when a recipe names a definition of it | P4-3 |
| S56 | normal | golden `estimates/properties` (a project's `riseTime`, `EST007`); golden `estimates/wait-limit` (a project's `waitLimit`, `EST007`, P3-3); `G-STD-PHRASES` | read the package's property before the project's | P2-4 |
| S56 | normal | golden `estimates/wait-limit` (`package-limit.ozen`: the package's `2 h`) | read `1 h` when a module has no `waitLimit` | P4-3 |
| S56 | path | golden `estimates/wait-limit` (`imported.ozen`: a dependency's `1 h`, no `EST007`) | report `EST007` for a dependency's property | P4-3 |
| S57 | not applied | golden `estimates/properties`; golden `estimates/wait-limit` (`waitLimit`'s faults, P3-3) | use a value of the wrong dimension | P2-4 |
| S58 | not applied | goldens `estimates/properties` (a reversed range), `estimates/properties-twice` (a key twice), `estimates/properties-record` (a quantity) | accept the last of two keys in silence | P2-4 |
| S59 | path | `debug std-check` of the variants `broken` and `typo-key` (`G-API-ESTIMATES-LAYER`) | check the properties only in projects | P2-4 |
| S60 | data | `G-API-ESTIMATES-LAYER`; `test-check-estimates-layer.sh` | let the variant `typo-key` change a `TYP` code | P2-4 |
| S61 | data | `G-CORE-ESTIMATES-SEPARATE`; its case in `test-rules-core.sh` | drop `waitLimit` from the rule | P2-4 |
| S62 | path | golden `estimates/levels` | give the new codes no name in `core/tests/diag-names.txt` | P3-3 |
| S62 | not applied | golden `estimates/levels` with `--estimates off` (no `NAM017`) | make the new codes' names known only when the estimates are on | P4-3 |
| S63 | data | `G-STD-PROVENANCE` | count times only | P4-1 |
| S64 | data | `G-STD-SOURCES` | drop the search of `thickness` | P4-1 |
| S65 | data | `G-STD-SOURCES` (`--module estimates`) | cite a source without `quote` | P4-1 |
| S66 | data | the goldens' line `sources=`; `G-EST-ORACLE`; `G-EM-SAME` | leave `at` without `@source` | P4-1 |
| S67 | data | `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, `G-STD-PHRASES`, `G-REND-TESTS` | drop `EST014`'s phrase | P3-1, P3-3 |
| S67 | documents | `renderers/test/em-diag-kinds.test.mjs` (both messages in both languages, with their kinds) | give `hazardWait` no argument kinds | P4-3 |
| S68 | data | `scripts/test-check-diag-registry.sh` case `shared-name`; `G-CORE-DIAG-REGISTRY` | name `EST014` `longWait` | P3-3 |
| S69 | documents | `G-DOCS-EXAMPLES` (`reference/estimates.md`); `git grep -nE 'hardness:\|direct:' -- reference/estimates.md` is empty; `git grep -nwE 'Hardness\|nominalCutSize' -- reference/estimates.md \| grep -vc 'no estimate reads'` is 0 | leave the example of `taro.ozen` with `hardness` | P2-1–P3-3, P4-2 |
| S70 | documents | `G-DOCS-REFERENCE` | edit `reference/diagnostics.md` by hand | P3-1, P3-3 |
| S71 | documents | `G-DOCS-EXAMPLES`; `git grep -nE 'hardness:\|Hardness is an attribute\|put harder things in first' -- docs/concept.md estimates/README.md` is empty; `grep -c 'estimates { hardness' reference/language.md` is 0 (the fourth column of `props.hardness`, which `G-CORE-TABLES` does not read) | leave `hardness: hard` in the example of `reference/language.md` | P3-2, P4-2 |
| S72 | documents | `git grep -c 'no-nominal' -- docs/gates.md` is 0, and `no-properties` and `check.record.estimates-off` are named | leave the sentence of `no-nominal` in `docs/gates.md` | P1-5, P2-4 |
| S73 | data | `G-EM-SURFACE` | change a file of `stdlib/` | P4-4 |
| S74 | path | `G-EM-SAME` at each gate | drop a `Changed output:` line | P1-6–P4-4 |
| S75 | path | `G-EM-LANG` at each gate | remove `property nominalCutSize` and add a golden that names it | P1-6–P4-4 |
| S76 | data | `G-API-ESTIMATES-LAYER` | let `EST014` lower a `SAF` code | P3-3 |
| S77 | path | `G-API-EMIT-SAME` | make the request of `EST013` only when the IR is emitted | P3-1 |
| S78 | time | `G-EM-TIME` | compute each leaf's time a million times in a loop | P1-6–P4-4 |
| S79 | data | `G-EM-BUMP` | change an output in the bump's commit | P4-5 |
| S80 | not applied | `tests/cli/es-names-off.sh` (`G-CLI-TESTS`); `reference/estimates.md` (the names stay visible with the estimates off) | hide the package's names with the estimates off | P4-3 |
| S81 | bounds | golden `estimates/written-default` (a default `1 s` gives nothing; a written `1 s` gives `EST013`) | compare the time the default supplies | P4-3 |
| S82 | path | golden `estimates/written-allowed` (text and JSON) | print the line `estimates` for a hidden `EST013` | P4-3 |
| S83 | path | golden `estimates/wait-menu` (`combine` in a recipe; `make` in a menu) | let `combine` keep the run of its input | P4-3 |
| S84 | path | golden `bundle/estimates-nominal` (`bundle` and `bundle --estimates off`); `test-compare-outputs.sh` `bundle-estimates-off`; `G-EM-LANG` (the path `bundle.estimates-off`) | keep every property of `core/src/estimate_items.def` | P4-3 |
| S85 | not applied | golden `estimates/rise-not-heat` (a project's `Level`, the package's `Hardness`) | take a value named `low` of any enum as the heat | P4-3 |
| S85 | not applied | golden `estimates/rise-not-heat` (a soda whose axis `fizz` is at `boiling`) | read a value named `boiling` on any axis | P4-3 |
| S86 | data | `G-EST-ORACLE`; `test-es-oracle.sh` `rise-order`, `thickness-size` and `thickness-size-equal` | drop the check of the upper ends | P4-3 |

Coverage checks (run after P0 and at P4-3; the output is empty and 0):

```bash
diff <(sed -n '/^## 4\./,/^## 5\./p' plans/ozen-estimates-models.md | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' plans/ozen-estimates-models.md | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)
sed -n '/^## 8\./,/^## 9\./p' plans/ozen-estimates-models.md | grep '^- ' | grep -vc 'Reason a command cannot decide:'
```

The audit of the first draft (2026-12-14, a subagent that read §1, §4, §8, the lists and the code, with an estimates
variant built in a scratch folder, probe `audit7/lang`; 41 findings; 40 taken, 1 answered). The S numbers below are
those of this file.

- Taken, changing decisions: removing `Hardness` changes two inputs with the estimates off, since the package's names
  are visible in every module (1): D12, S42 (after the coordinator's decision of 2026-12-14, `enum Hardness` stays
  rather than being listed as an exception). A rewritten input moves its diagnostics (2): `G-EM-LANG` reads the inputs
  the range leaves unchanged. `compare-outputs.py` may stop before comparing (3): `G-EM-LANG` wants its `compare:`
  line. `longWait` is `SCH008`'s name (5): `hazardWait`, S68, the check of shared names in P3-3. The estimates' version
  in bundle headers, `cli/README.md` and `tests/cli/es-line-build.sh` (6): D19, P1-4, P4-1, P4-5, `G-EM-BUMP`. A heated
  pot's water is still `room` (7): D10, S23, `tests/cli/es-sample-t2.sh` in P2-4. `REC002` for `lid` (8) and the
  renderers' JSON of `lid` (9): moot, the lid left the plan (D14). The properties' checks ran at no gate (10): D16,
  `typo-key` pins `EST003` in `debug std-check`. The order of the codes against the tasks (14): `EST013` (P3-1),
  `EST014` (P3-3). `check-estimates-layer.py` holds no copy of the model, and its modes `--ir-base` and
  `--until-base` run at no gate (15): D9, S3, P1-3 remove them, and no module of the model is made.
- Taken, fixing goals, files and facts: `G-EM-GONE` counted the registry's JSON and `estimates/README.md` (4); the
  self-test of `G-CORE-ESTIMATES-SEPARATE` is `scripts/test-rules-core.sh` (11); `G-CORE-LANG-ITEMS` reads
  `lang_items.def` only, `whole`, `boiling` and `Heat`'s values are no items, `scripts/lang-items-allow.txt:6` names
  `Hardness` (12): D16, P2-3, P2-4, P3-2; the phrases `property-*` (13): D16, P2-4; `G-CORE-TABLES` does not read
  the fourth column (16): S71's command; `docs/concept.md:141`, `:143`, `:182`, `:1589`, `estimates/README.md:33`,
  the lines `sources=` and the count of examples (17): §3, P4-1, P4-2; P1-2's two calls, P4-1's count, P2-1's
  variants (18): §6; `direct:` in 3 inputs and `nominalCutSize` in 5 (19): §3, D22; `G-EM-SAME` hid `removed:` (20);
  `G-EM-CI` waited 40 minutes (21): `--wait 3000`; the goldens green at their addition (22): §5.2; a retired code
  stays in the registry's JSON (23): §3, §4.10.
- Taken, aspects missing from §5.3: a written range (S27), a lower end that is not a whole second (S28), a wait at the
  limit (S48), equal ends of the order (S39), more than 64 leaves (S44, the cap leaves), an overflow (S21), `--record`
  for the windows (S54), the levels of the new codes (S62), a heat without a key (S20), a key twice, a reversed range,
  a value that is not a record (S58), one liquid of unknown volume (S19), a menu (S36, S52), a bundle and a
  dependency's property (S55, §3.1 P2-4), `fry` with `until:` (S24); two simmers in a row and the premise of `Lid`
  (moot: evaporation and the lid left the plan); in §8, that names do not collide (S68) and the condition on
  `waitLimit`'s source, which commands decide.
- Answered: the values of `Lid` have no phrase that a gate asks for (13, second part) — moot, the lid left the plan.

The audit of the second draft (2026-12-14, after the coordinator's decision on R7.1; a new subagent that read the
changed parts and built an estimates variant with every change of the package, probes `audit8/full` and `audit8/n`;
16 findings; 16 taken):

- Taken, changing decisions: removing `nominalCutSize` makes a project's `property mine = nominalCutSize` `NAM001`
  with the estimates off (1): D6, §0, S9, the golden `estimates/nominal-name`; the property stays, read by no
  estimate. Retiring `EST010` and `EST012` makes `@allow(cutSizeKey)` `NAM017` (2): no code is retired (D17), and the
  other way (a new code's name becomes known) is stated in §0 and D17. The bump changes the JSON field
  `estimates.version`, printed with the estimates off (3): §0, S75 (before the bump). The request of a written time
  must not go through `ozni_sema_apply_until`, and a lang item of another kind than `value` is reserved (6): D11, D13,
  D16, §3.1. Rewriting the inputs that write `hardness` would take the language's subjects out of `G-EM-LANG` (7):
  D22, no input rewritten, S42's command.
- Taken, fixing goals, files and facts: a sample's `expect.yaml` would take the sample out of `G-EM-LANG` (4): the
  pathspec excludes it. The new sample `dishLunch` reports `EST013`, plan 4's code still changed after `c1f23390`, and
  the lines of `reference/language.md` moved (5): §3, S35, §4.10, P3-1, §8, R1. `tools/stdcheck` does not reach `at`
  and the properties' values, nor match a record's quote (8): D18, P4-1. The rule of §6 ran `G-EM-LANG` on an
  uncommitted tree (9). The count of the six paths' runs (10): §3. The runs written with `--estimates off` (11): the
  pattern of `G-EM-LANG`. §0's count of the second audit (12). `G-EM-SURFACE` before and after the bump (13): §5. The
  commands of S69 and S71 (14). `order-no-data` green at its addition (15): §5.2. `G-EM-GONE`'s counts, the oracle's
  reading of `nominal` and `direct`, and P56-Q6 in the sources (16).

The audit of P4-3 (2026-12-15, a subagent that read §1, §4, §8, the registered lists and the tests written, with
probes in a scratch folder; 4 faults of the implementation, 13 aspects missing from §5.3, numbered 5 to 17 in its
table, and the items of §8 a command decides; all taken, the coordinator of the plan deciding the four faults by
recommendation):

- Taken, faults of the implementation: the package's names are visible with the estimates off, so a reference to
  `waitLimit`, `riseTime` or `cdcPreventingFoodPoisoning`, `NAM001` at the range start, passes (3-1): kept, since
  `estimates/package-visible` pins the package's visibility and hiding it would change the inputs that name its names;
  §0, D16, D18, S80, `reference/estimates.md`, `tests/cli/es-names-off.sh`, and `G-EM-LANG`'s scope in §5. The
  input is a CLI test, not a golden: the variant `no-properties` of `G-API-ESTIMATES-LAYER` removes `riseTime` and
  `waitLimit`, so a golden that names them would show the hole as a `NAM001` the estimates' data change.
  A bundle kept a module's `nominalCutSize` with the estimates on and off (3-2): S84, `take_estimates` keeps the read
  properties only, the path `bundle.estimates-off` with its case, `docs/gates.md`. The heat was any enum value named
  `low`, `medium` or `high`, and the boil a value named `boiling` on any axis (3-3): D10, S85, §3.1, the golden
  `estimates/rise-not-heat`, which also covers the audit's 17. `EST013` compared the exact written time, so a time
  that prints as overlapping was reported (3-4): D11, S28, the oracle.
- Taken, aspects missing from §5.3: the package's `waitLimit` and a dependency's (5, S56); a bundle of a dependency's
  property (6, S55); two rests of one run both over the limit and two runs (7, 8, S46); `make` and `combine` end a run
  (9, S83); the first of several `Hazard` leaves (10, S45); the messages drawn with their kinds (11, S67); the new
  names with `@allow` and the estimates off (12, S62); the line of an allowed `EST013` (13, S82, which found the line
  absent and the JSON naming the source, not an empty `sources=`); a default time (14, S81); SARIF (15, S34); the
  documents of 3-1 (16, S80); 3-3's axis (17, S85).
- Taken, items of §8 a command decides: the first item named `waitLimit` as provisional, and its order and
  thicknesses are a check of `scripts/es-oracle.py` (S86), so the item keeps only their plausibility; the fourth and
  sixth items state the names the package gained.

---

## 6. Phases and tasks

Each phase gate runs `G-EM-PUSH`, `G-EM-SAME`, `G-EM-LANG`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads
`G-EM-CI` before the next phase. Reports name each platform: "Linux: goals pass. macOS, iOS, Android, WebAssembly: in
CI". A test's mutation check (§5.3, "Break it by") is part of each task's done condition: the break makes the test
fail and the undo makes it pass, recorded as a self-test case or one line of the commit message. A task that changes
outputs writes their `- Changed output:` lines in §9 before its phase gate, and regenerates the documents of D21 in
the same task (`python3 -B tools/refgen/refgen.py`, then `G-DOCS-REFERENCE`). A task that adds a code appends its row,
its name, its phrases and its argument kinds in one commit with the code that reports it (`G-CORE-DIAG-REGISTRY` wants
each registered code shown by a golden). A task that changes the model changes `scripts/es-oracle.py` in the same
task (D9), so `G-EST-ORACLE` and `G-API-ESTIMATES-LAYER` pass at its end. A task that changes the package `estimates`
or the estimates' requests runs `G-EM-LANG` after its commits, since the block builds and compares committed trees.

### Phase 0 — start

| ID | Task | Done when |
| --- | --- | --- |
| P0-1 | Commit this file and the overview item (``- `plans/ozen-estimates-models.md`: the models of the estimates (plan 5); goals `G-EM-*`. In progress.``, generated files included); record the range start and the 11 not-run goals in §9; the confirmations of §3.1 for P0-1 | the range start equals `git rev-parse HEAD~1` at that commit; `grep -c 'ozen-estimates-models.md' .rulesync/rules/overview.md` is 1; `G-EM-LINT`; the two commands of §5.3 give nothing and 0 |
| P0-2 | Phase gate (push of the start) | `G-EM-CI` |

### Phase 1 — R: the mark, one time of a leaf, the unused modes, the placeholder, the paths (no output change)

| ID | Task | Done when |
| --- | --- | --- |
| P1-1 | `P5` leaves `PLANS`, the comment of `scripts/layer-exceptions.txt` and the cases of `scripts/test-check-layers.sh`; the case `plan-p5-refused` first (D20, S1) | its case fails at the parent and passes; `G-EM-NO-P5`; `G-CORE-LAYERS`; `G-REPO-SELFTESTS` |
| P1-2 | `ozni_estimate_leaf_time` in `core/src/estimate.c`, called by `ozni_estimate_until` (D9, S2) | the grep of §5.2; `G-EST-ORACLE`; `G-API-ESTIMATES-LAYER`; `G-EM-SAME` with no line |
| P1-3 | The modes `--ir-base` and `--until-base` leave `scripts/check-estimates-layer.py`, with their cases; the confirmation of §3.1 (D9, S3) | S3's command; `scripts/test-check-estimates-layer.sh`; `G-API-ESTIMATES-LAYER`; `G-REPO-SELFTEST-COVERAGE` |
| P1-4 | The placeholder `{{ESTIMATES_VERSION}}`: `scripts/run-golden.sh`, `scripts/rules_repo.py` (`G-REPO-VERSION`), their self-tests, then the golden outputs and bundle headers; `tests/cli/es-line-build.sh` reads the version; the confirmation of §3.1 (D19, S4) | the cases of §5.2 fail at their parent and pass; `git grep -c 'estimates version=0\.1\.0' -- 'tests/golden/*.out'` and `git grep -l 'estimates: "0\.1\.0"' -- 'tests/golden/*.out'` give nothing (the input `tests/golden/bundle/dish-bundled.ozen` keeps its header, §3); `G-CLI-TESTS`; `G-CORE-GOLDEN`; `G-REPO-VERSION`; `G-EM-SAME` with no line |
| P1-5 | The paths `check.record.estimates-off` and `build.estimates-off` of `scripts/compare-outputs.py`, with the case of its self-test and their sentence in `docs/gates.md`; the confirmation of §3.1 (D3, S5, S72) | its case fails at the parent and passes; `G-REPO-SELFTESTS`; `G-EM-LANG` (`lang: 0`) |
| P1-6 | Phase gate | `G-EM-PUSH`, `G-EM-SAME` with no line, `G-EM-LANG`, `G-EM-TIME`, `G-EM-CI` |

### Phase 2 — the inputs of the model

| ID | Task | Done when |
| --- | --- | --- |
| P2-1 | The size of a cut is the IR's; no estimate reads `nominalCutSize` (`nominal` leaves `core/src/estimate.c`); the property, its checks and its items stay; the golden `estimates/nominal-name`; `reference/estimates.md`'s model and a sentence that no estimate reads the property; the oracle (D6, S7–S9) | its goldens; `G-EST-ORACLE`; `G-API-ESTIMATES-LAYER` with the variants `empty`, `scaled` and `broken` (P2-1 removes `no-nominal` and `typo-key` from the list, which P2-4 refills); `G-EM-LANG`; `G-DOCS-EXAMPLES`; `G-DOCS-REFERENCE`; the lines in §9 |
| P2-2 | `direct` becomes `done:` in the data and the search log; the row `direct` and its line of `scripts/unread-fields.txt` leave; the 3 inputs that write it keep it (D22) (D7, D22, S10, S11) | its goldens; `G-CORE-UNREAD-FIELDS`; `G-EST-ORACLE`; `G-STD-SOURCES`; `G-EM-LANG`; the lines in §9 |
| P2-3 | The field `thickness` (a row of `core/src/estimate_fields.def`, `EST004`, `EST008`), whole leaves (the lang item `whole` of `form` in `core/src/lang_items.def`), the std's three values with search lines (D8, S12–S15) | its goldens; `G-EST-ORACLE`; `G-CORE-UNREAD-FIELDS`; `G-CORE-LANG-ITEMS`; `G-STD-PROVENANCE`; `G-STD-SOURCES`; `G-EM-LANG`; the lines in §9 |
| P2-4 | The property `riseTime` and the checks of the estimates' properties (D16); the rise in `until:` steps with the heated-pot rule; the lang items `boiling` and `Heat`'s values, and the row of `G-CORE-LANG-ITEMS` that reads `core/src/estimate_items.def`; the phrase `property-rise-time`; the variants `no-properties` and `typo-key` (with `typo-key`'s `debug std-check`) and `docs/gates.md`; the two names in `G-CORE-ESTIMATES-SEPARATE`; the confirmation of §3.1 (D10, D16, S16–S24, S56–S61, S72) | its goldens; `tests/cli/es-sample-t2.sh`; `G-EST-ORACLE`; `G-API-ESTIMATES-LAYER`; `G-CORE-ESTIMATES-SEPARATE`; `G-CORE-LANG-ITEMS`; `G-STD-PHRASES`; `G-CORE-LEDGER`; `G-REPO-SELFTESTS`; `G-EM-LANG`; S72's command; the lines in §9 |
| P2-5 | Phase gate | `G-EM-PUSH`, `G-EM-SAME`, `G-EM-LANG`, `G-EM-TIME`, `G-EM-CI` |

### Phase 3 — the new judgements

| ID | Task | Done when |
| --- | --- | --- |
| P3-1 | `EST013`: the request of every heating step, the comparison of D11; the registry, names, phrases, argument kinds; `samples/T4/expect.yaml` and `samples/dishLunch/expect.yaml` (`warnings` of its runs `kitchen` and `strict`); the request made where the heating effect applies, when the estimates are on; the generated documents; the confirmation of §3.1 (D11, D17, S25–S36, S67, S70, S77) | its goldens; `G-EST-ORACLE`; `G-SAMPLE-CHECK`; `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, `G-STD-PHRASES`, `G-REND-TESTS`; `G-API-EMIT-SAME`; `G-API-ESTIMATES-LAYER`; `G-DOCS-REFERENCE`; `G-EM-LANG`; the lines in §9 |
| P3-2 | `EST001` by each leaf's time; the order's request without the cap of 64 leaves; the field `hardness` leaves the package's data, `core/src/estimate_fields.def`, `core/src/estimate_items.def` (`Hardness`) and `scripts/lang-items-allow.txt`, and `enum Hardness` stays with a sentence in `estimates/README.md`; the 21 inputs that write `hardness` keep it (D22); `reference/language.md`'s example and row of `props.hardness` (D12, D22, S37–S44, S71) | its goldens; `G-EST-ORACLE`; `git grep -nw 'hardness' -- 'estimates/*.ozen' 'core/src/estimate*'` is empty; `G-CORE-LANG-ITEMS`; `G-CORE-ESTIMATES-SEPARATE`; `G-CORE-TABLES`; `G-DOCS-EXAMPLES`; `G-EM-LANG` (S42); the lines in §9 |
| P3-3 | `EST014`: the check of `scripts/check-diag-registry.sh` that no two codes share a name, with its case, first (S68); the property `waitLimit` and its phrase, the run of waiting steps, the registry, names, phrases, argument kinds; the generated documents; the confirmation of §3.1 (D13, D17, S45–S55, S62, S67, S68, S70, S76) | its goldens; `G-EST-ORACLE`; `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, `G-STD-PHRASES`, `G-REND-TESTS`; `G-API-ESTIMATES-LAYER`; `G-API-EMIT-SAME`; `G-DOCS-REFERENCE`; `G-EM-LANG`; the lines in §9 |
| P3-4 | Phase gate | `G-EM-PUSH`, `G-EM-SAME`, `G-EM-LANG`, `G-EM-TIME`, `G-EM-CI` |

### Phase 4 — sources, prose and end

| ID | Task | Done when |
| --- | --- | --- |
| P4-1 | The search of a source for every value of the package, each logged; `estimates/sources.ozen` for the accepted ones; `@source(provisional)` on `at` and every other value without one; `tools/stdcheck/provenance.py --module estimates` counts every quantity (`at` and the properties' values through `tools/stdcheck/common.py`), and `tools/stdcheck/sources.py` matches a record's quote with each value, with their cases; the lines `sources=` of `reference/estimates.md` and `tests/cli/es-line-build.sh` (D18, S63–S66) | `G-STD-PROVENANCE`; `G-STD-SOURCES`; `G-EST-ORACLE` (its recipes print no `unsourced`); `G-DOCS-EXAMPLES`; `G-CLI-TESTS`; `G-EM-LANG`; the lines in §9 |
| P4-2 | The prose of `reference/estimates.md` (the models, the data, the properties, the codes; its two examples, or a new one with the count of `ci/goals.tsv:19` in the same commit), `estimates/README.md` (`:33`, `enum Hardness` and `nominalCutSize` kept, read by no estimate), `docs/concept.md` (`:127`, `:141`, `:143`, `:146`, `:161`, `:182`, `:649`, `:1215`, `:1247`, `:1589`); the messages of `EST010` and `EST012` in both languages, with the generated documents and the renderers' test of their text (§3.1) (S69, S71) | S69's and S71's commands; `G-DOCS-EXAMPLES`; `G-DOCS-STRUCTURE`; `G-DOCS-REFERENCE`; `G-STD-PHRASES`; `G-REND-TESTS`; `G-REND-OUTPUTS` |
| P4-3 | Audit: a subagent reads §1, §4, §8, the registered lists and the tests written, and lists claims and aspects missing from §5.3 and items of §8 a command could decide; each is added or answered at the end of §5.3, and a fault it finds is fixed with its test first | the two commands of §5.3 give nothing and 0; the goals of each fix (`G-CORE-GOLDEN`, `G-EST-ORACLE`, `G-REPO-SELFTESTS`, `G-REND-TESTS`); `G-EM-SAME` and `G-EM-LANG` |
| P4-4 | Last gate before the bump, in this order: `G-EM-PUSH`, `G-EM-SAME`, `G-EM-LANG`, `G-EM-SURFACE` (count 0), `G-EM-TIME`, `G-EM-NO-P5`, `G-EM-GONE`; push | the seven goals; `G-EM-CI` |
| P4-5 | The bump: `estimates/package.ozen` to `0.2.0`, the two lines of `reference/estimates.md` and the bundle header of `cli/README.md` (the confirmation of §3.1); then the commit that records the end in §9, moves the plan to a line of `plans/README.md` and removes the overview item; push (D2, D19, S73, S79) | `G-EM-BUMP`, `G-EM-SURFACE` (count 1), `G-CORE-GOLDEN`, `G-DOCS-EXAMPLES` and `G-EM-PUSH` before the move; `G-EM-CI` after it |

---

## 7. Dependencies and files

| ID | Depends on | Files |
| --- | --- | --- |
| P0-1 | — | this file, `.rulesync/rules/overview.md`, the generated agent files |
| P0-2 | P0-1 | — (push) |
| P1-1 | P0-2 | `scripts/check-layers.py`, `scripts/layer-exceptions.txt`, `scripts/test-check-layers.sh` |
| P1-2 | P0-2 | `core/src/estimate.c`, `core/src/estimate.h` |
| P1-3 | P0-2 | `scripts/check-estimates-layer.py`, `scripts/test-check-estimates-layer.sh` |
| P1-4 | P0-2 | `scripts/run-golden.sh`, `scripts/test-run-golden.sh`, `scripts/rules_repo.py`, `scripts/test-rules-repo.sh`, `tests/golden/**/*.out`, `tests/golden/bundle/*/expected.out`, `tests/cli/es-line-build.sh`, `docs/gates.md` (one sentence) |
| P1-5 | P0-2 | `scripts/compare-outputs.py`, `scripts/test-compare-outputs.sh`, `docs/gates.md` |
| P1-6 | P1-1–P1-5 | — (push) |
| P2-1 | P1-6 | `core/src/estimate.c`, `core/src/estimate_req.h`, `core/src/state.c`, `scripts/es-oracle.py`, `scripts/check-estimates-layer.py`, `scripts/test-check-estimates-layer.sh`, `scripts/rules_build.py`, `reference/estimates.md`, `tests/golden/estimates`, `tests/golden/**/*.out` |
| P2-2 | P2-1 | `estimates/ingredients.ozen`, `core/src/estimate_fields.def`, `scripts/unread-fields.txt`, `spec/sources/search-log.yaml`, `scripts/es-oracle.py`, `reference/estimates.md`, `tests/golden/estimates`, `tests/golden/**/*.out` |
| P2-3 | P2-2 | `core/src/estimate.c`, `core/src/estimate_check.c`, `core/src/estimate_fields.def`, `core/src/lang_items.def`, `core/src/state.c`, `estimates/ingredients.ozen`, `spec/sources/search-log.yaml`, `scripts/es-oracle.py`, `reference/estimates.md`, `tests/golden/estimates`, `tests/golden/**/*.out` |
| P2-4 | P2-3 | `core/src/estimate.c`, `core/src/estimate.h`, `core/src/estimate_check.c`, `core/src/estimate_req.h`, `core/src/estimate_stage.c`, `core/src/estimate_items.def`, `core/src/lang_items.def`, `core/src/state.c`, `core/src/sema.c`, `core/src/sema_int.h`, `core/src/ledger.c` (the test of a liquid, shared), `scripts/deciders.txt`, `scripts/check-lang-items.py`, `scripts/test-check-lang-items.sh`, `scripts/test-rules-build.sh`, `scripts/test-es-oracle.sh`, `estimates/README.md`, `estimates/prelude.ozen`, `phrases/*.ftl`, `spec/sources/search-log.yaml`, `scripts/es-oracle.py`, `scripts/check-estimates-layer.py`, `scripts/test-check-estimates-layer.sh`, `scripts/rules_build.py`, `scripts/rules_core.py`, `scripts/test-rules-core.sh`, `scripts/check-lang-items.py` or `ci/goals.tsv`, `docs/gates.md`, `reference/estimates.md`, `tests/golden/estimates`, `tests/golden/**/*.out` |
| P2-5 | P2-1–P2-4 | — (push) |
| P3-1 | P2-5 | `core/src/estimate.c`, `core/src/estimate.h`, `core/src/estimate_req.h`, `core/src/estimate_stage.c`, `core/src/state.c`, `core/src/sema.c`, `core/src/diag_codes.def`, `core/tests/diag-names.txt`, `phrases/*.ftl`, `renderers/lib/names.mjs`, `scripts/es-oracle.py`, `samples/T4/expect.yaml`, `samples/dishLunch/expect.yaml`, `reference/diagnostics.md`, `reference/ai-guide.md`, `reference/estimates.md`, `tests/golden/estimates`, `tests/golden/**/*.out` |
| P3-2 | P3-1 | `core/src/estimate.c`, `core/src/estimate.h`, `core/src/estimate_req.h`, `core/src/estimate_stage.c`, `core/src/estimate_check.c`, `core/src/estimate_fields.def`, `core/src/estimate_items.def`, `core/src/sema.c`, `core/src/sema_int.h`, `core/src/state.c`, `core/src/defcheck.c`, `core/src/defcheck.h`, `estimates/ingredients.ozen`, `estimates/README.md` (one sentence), `scripts/es-oracle.py`, `scripts/test-es-oracle.sh`, `scripts/lang-items-allow.txt`, `scripts/red-first-exceptions.txt`, `reference/language.md` (an example, a row of the removed forms), `reference/estimates.md`, `tests/golden/estimates`, `tests/golden/**/*.out` |
| P3-3 | P3-2 | `scripts/check-diag-registry.sh`, `scripts/test-check-diag-registry.sh`, `ci/goals.tsv`, `core/src/bundle.c`, `core/src/sema_int.h`, `core/src/state.c`, `scripts/deciders.txt`, `scripts/test-es-oracle.sh`, `estimates/README.md`, `core/src/estimate.c`, `core/src/estimate_req.h`, `core/src/estimate_stage.c`, `core/src/estimate_check.c`, `core/src/estimate_items.def`, `core/src/sema.c`, `core/src/diag_codes.def`, `core/tests/diag-names.txt`, `phrases/*.ftl`, `renderers/lib/names.mjs`, `estimates/prelude.ozen`, `spec/sources/search-log.yaml`, `scripts/es-oracle.py`, `reference/diagnostics.md`, `reference/ai-guide.md`, `reference/estimates.md`, `tests/golden/estimates`, `tests/golden/bundle`, `tests/golden/**/*.out` |
| P3-4 | P3-1–P3-3 | — (push) |
| P4-1 | P3-4 | `estimates/*.ozen`, `estimates/sources.ozen` (new), `spec/sources/search-log.yaml`, `tools/stdcheck/provenance.py`, `tools/stdcheck/common.py`, `tools/stdcheck/sources.py`, the self-tests of `tools/stdcheck`, `scripts/es-oracle.py`, `reference/estimates.md` (the lines `sources=`), `tests/cli/es-line-build.sh`, `tests/golden/**/*.out` |
| P4-2 | P4-1 | `reference/estimates.md`, `estimates/README.md`, `docs/concept.md`, `phrases/*.ftl`, `reference/diagnostics.md`, `reference/ai-guide.md`, `renderers/test/jc-diag-kinds.test.mjs` |
| P4-3 | P4-2 | this file; for its findings, `core/src/bundle.c`, `core/src/sema.c`, `core/src/state.c`, `core/src/lang.h`, `core/src/estimate.c`, `scripts/compare-outputs.py`, `scripts/test-compare-outputs.sh`, `scripts/es-oracle.py`, `scripts/test-es-oracle.sh`, `scripts/red-first-exceptions.txt`, `docs/gates.md`, `reference/estimates.md`, `renderers/test/em-diag-kinds.test.mjs`, `tests/cli/es-names-off.sh`, `tests/golden/estimates`, `tests/golden/bundle` |
| P4-4 | P4-3 | this file (the record) |
| P4-5 | P4-4 | `estimates/package.ozen`, `reference/estimates.md` (two lines), `cli/README.md` (one line); then this file, `plans/README.md`, `.rulesync/rules/overview.md`, the generated agent files |

P1-1, P1-3, P1-4 and P1-5 touch files of their own and can run beside P1-2 (P1-4 and P1-5 touch different paragraphs
of `docs/gates.md`, and P2-4 touches it in a later phase). From Phase 2 on, most tasks change `core/src/estimate.c`, the package, the
oracle or the goldens, and run in order. Each task that adds a golden green at its addition writes its line in
`scripts/red-first-exceptions.txt` in a later commit (D4).

---

## 8. Handed to the user

- Whether the provisional values the plan adds or keeps are plausible for the owner's kitchen: the thickness of a whole onion, carrot and potato, and `riseTime` for each heat (`waitLimit` is `2 h`, cited to `cdcPreventingFoodPoisoning` since P4-1; that `riseTime` falls from `low` to `high` and that a thickness stays within the std's `size` is S86's check, not this item) — Reason a command cannot decide: they are facts of produce, pots and burners, which a search log records but no check confirms.
  - The values and their searches are `git grep -n 'thickness\|riseTime\|waitLimit' -- estimates` and the entries of
    `spec/sources/search-log.yaml` dated in the range.
- Whether the warnings on the samples `T4` (an onion sliced `5 mm` fried for `5 min`, which the data's `fry` estimate puts at `308..738 s` after P4-1, D8) and `dishLunch` (an onion sliced `3 mm` simmered for `5 min`, `425..819 s`) read as a fault of the recipe or of the data — Reason a command cannot decide: whether five minutes cooks a 5 mm onion "done" is a cook's judgement about the target, which the provisional data only approximate.
- Whether the models this plan does not make should be a later plan: the lid and evaporation (sent to plan 6's list of candidates), the heating data keyed by medium, the rise in a written time, a model of cooling with whether a dish is still hot and boiled water that cools, the waits the schedule makes — Reason a command cannot decide: it is a choice of scope and of where the layers stop, not a fact an output shows.
- Whether the package `estimates` should stay visible to the language with the estimates off, which keeps `enum Hardness` and `nominalCutSize` in the package unread and `EST010` and `EST012` registered, and lets a project name, with the estimates off, the names the package gained in this plan (`riseTime`, `waitLimit`, and the source `cdcPreventingFoodPoisoning` in a project's `@source`), each `NAM001` at the range start (S80; sent to plan 6's list of candidates) — Reason a command cannot decide: it is a choice of the layers (whether a project may name the estimates' definitions), which the outputs show but do not decide.
- Whether a chilled hazardous food rested at room temperature should be counted from the start of the rest, as D13 counts it — Reason a command cannot decide: how fast a chilled food warms on a counter depends on the room, which no value records.
- Whether the names decided by recommendation read well: the codes `shortHeating` and `hazardWait`, the field `thickness`, the properties `riseTime` and `waitLimit`, the file `estimates/sources.ozen`; `riseTime`, `waitLimit` and `cdcPreventingFoodPoisoning` are names a project sees in every module, with the estimates on and off (S80), so a project's definition of the same name replaces the package's (`EST007`) — Reason a command cannot decide: the names are a matter of reading, which no output settles; that no two codes share a name is S68's check, not this item.

---

## 9. Record

Only four kinds of line: the range start, the phase gates, the changed outputs and the end. Facts found while working
change §3, §4 and §5 directly.

- Range start: ef8b4ed0a652c0ee09f8a8ea61a782922a0a5e6b
- Not run on this machine (`G-EM-PUSH`), the 11 goals of CI-only tools:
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
- Phase gate P0: push `5f87b920` (the start); ci.yml run 49288407226 succeeded.
- Phase gate P1: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-EM-SAME` `compare: 2288 contexts, 71619 runs, 0 differ, 0 allowed, 0 stale`; `G-EM-LANG` `lang: 0`; `G-EM-TIME` `time: ok`; push `ee309ba9`; ci.yml run 49304531020 and agents.yml run 49304530718 succeeded.
- Phase gate P2: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-EM-SAME` `compare: 2306 contexts, 72417 runs, 0 differ, 11208 allowed, 0 stale`; `G-EM-LANG` `lang: 0`; `G-EM-TIME` `time: ok`; push `52623400`; ci.yml run 49341301998 and agents.yml run 49341301994 succeeded.
- Phase gate P3: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-EM-SAME` `compare: 2341 contexts, 73593 runs, 0 differ, 14159 allowed, 0 stale`; `G-EM-LANG` `lang: 0`; `G-EM-TIME` `time: ok`; push `3f97c8c8`; ci.yml run 49388696910 and agents.yml run 49388697075 succeeded.
- Phase gate P4 (before the bump): `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-EM-SAME` `compare: 2356 contexts, 73911 runs, 0 differ, 14928 allowed, 0 stale`; `G-EM-LANG` `lang: 0`; `G-EM-SURFACE` empty and `0`; `G-EM-TIME` `time: ok`; `G-EM-NO-P5` `0` and `0`; `G-EM-GONE` `gone: 0 0 0 1 1`; push `3cc5b039`; ci.yml run 49427022890 and agents.yml run 49427022723 succeeded.
- The bump `b97aabfd`: `G-EM-BUMP` `bump: ok`; `G-EM-SURFACE` empty and `1`; `G-CORE-GOLDEN`, `G-DOCS-EXAMPLES` pass; `push-local: 52 goals, 52 passed, 0 failed, 11 not run`.
- End (2026-12-15): the estimates read the cut's size from the IR (`nominalCutSize` stays, read by no estimate), write a time that no size changes as `done:` (`direct` leaves), give a whole food its `thickness`, add the rise of a step's liquids to an `until:` step (`riseTime`), report a written heating time below a leaf's time (`EST013`, a warning), order the adding of foods by each leaf's time (`EST001`; `hardness` leaves, `enum Hardness` stays), and report a hazardous food waiting longer than `waitLimit` (`EST014`, sourced from the CDC's two-hour rule); every value of the package has a source or `@source(provisional)` with its search logged; a bundle keeps the estimates' properties its modules read; a diagnostic name shared by two codes is refused. With the estimates off, no input the range left unchanged prints differently (`G-EM-LANG`); the names the package gained are visible to the language, as the package's names were before. The estimates are 0.2.0. The audits gave 41 + 16 findings on the draft and 4 + 13 + 3 at P4-3, all taken. Left for plan 6: the lid and evaporation, the visibility of the package's names to the language, the time of `G-CORE-OOM` (the linux job takes about 50 to 60 minutes).
- Changed output: tests/golden/estimates/cut-unsized.ozen | * | new golden: a cut without a size is estimated at the IR's 3 mm, as `cut(roughChop, 3 mm)`, and a written size as written (D6, S7, S8)
- Changed output: tests/golden/estimates/cut-nominal.ozen | * | `cut(roughChop)` is estimated at the IR's 3 mm, not at the 30 mm of `nominalCutSize`: `ASM010`, `SCH009` and the times (D6, S7)
- Changed output: tests/golden/estimates/cut-recut.ozen | * | the re-cut `cut(biteSize)` is estimated at the IR's 3 mm, not at the 25 mm of `nominalCutSize` (D6, S7)
- Changed output: tests/golden/estimates/cut-type-same.ozen | * | `cut(rollCut)` is estimated at the IR's 3 mm, not at the 25 mm of `nominalCutSize`: `ASM010`, `SCH009` and the IR's time (D6, S7)
- Changed output: tests/golden/estimates/cut-size-bounds.ozen | * | the project's `slice: 3 mm..5 mm` is not read: `slice` is estimated at the IR's 3 mm; `EST010` stays (D6, S9)
- Changed output: tests/golden/estimates/cut-size-keys.ozen | * | the project's `dice: 5 mm` is not read: `dice` is estimated at the IR's 3 mm; `EST007` and `EST012` stay (D6, S9)
- Changed output: tests/golden/estimates/cut-size-values.ozen | * | the project's `dice: 1 mm` is not read: `dice` is estimated at the IR's 3 mm; `EST010` stays (D6, S9)
- Changed output: <global> | debug.embedded-estimates | the package's `Cabbage` (`fry`, `simmer`) and `BeanSprouts` (`fry`) write `done:` in place of `direct` (D7, S11); `Onion`, `Carrot` and `Potato` gain `thickness` (D8, S15); the package gains `property riseTime` (D10, D16, S56) and `property waitLimit` (D13, D16, S56); the package's ingredients lose `hardness` (D12, S41); every `at` gains `@source(provisional)`, `waitLimit` cites `cdcPreventingFoodPoisoning` of the new file `estimates/sources.ozen`, and the onion's `heatUp` and `soften` are rebalanced (D8, D18, P4-1)
- Changed output: * | check.emit-definitions | the package's `Cabbage` (`fry`, `simmer`) and `BeanSprouts` (`fry`) write `done:` in place of `direct` (D7, S11); `Onion`, `Carrot` and `Potato` gain `thickness` (D8, S15); the package gains `property riseTime` (D10, D16, S56) and `property waitLimit` (D13, D16, S56), and the registry `EST014` (D17, S67); the package's ingredients lose `hardness` (D12, S41); every `at` gains `@source(provisional)`, `waitLimit` cites `cdcPreventingFoodPoisoning` of the new file `estimates/sources.ozen`, and the onion's `heatUp` and `soften` are rebalanced (D8, D18, P4-1)
- Changed output: * | check.emit-all | the package's `Cabbage` (`fry`, `simmer`) and `BeanSprouts` (`fry`) write `done:` in place of `direct` (D7, S11); `Onion`, `Carrot` and `Potato` gain `thickness` (D8, S15); the package gains `property riseTime` (D10, D16, S56) and `property waitLimit` (D13, D16, S56), and the registry `EST014` (D17, S67); the package's ingredients lose `hardness` (D12, S41); every `at` gains `@source(provisional)`, `waitLimit` cites `cdcPreventingFoodPoisoning` of the new file `estimates/sources.ozen`, and the onion's `heatUp` and `soften` are rebalanced (D8, D18, P4-1)
- Changed output: * | check.mask-bindings | the package's `Cabbage` (`fry`, `simmer`) and `BeanSprouts` (`fry`) write `done:` in place of `direct` (D7, S11); `Onion`, `Carrot` and `Potato` gain `thickness` (D8, S15); the package gains `property riseTime` (D10, D16, S56) and `property waitLimit` (D13, D16, S56), and the registry `EST014` (D17, S67); the package's ingredients lose `hardness` (D12, S41); every `at` gains `@source(provisional)`, `waitLimit` cites `cdcPreventingFoodPoisoning` of the new file `estimates/sources.ozen`, and the onion's `heatUp` and `soften` are rebalanced (D8, D18, P4-1)
- Changed output: * | check.mask-bindings-types | the package's `Cabbage` (`fry`, `simmer`) and `BeanSprouts` (`fry`) write `done:` in place of `direct` (D7, S11); `Onion`, `Carrot` and `Potato` gain `thickness` (D8, S15); the package gains `property riseTime` (D10, D16, S56) and `property waitLimit` (D13, D16, S56), and the registry `EST014` (D17, S67); the package's ingredients lose `hardness` (D12, S41); every `at` gains `@source(provisional)`, `waitLimit` cites `cdcPreventingFoodPoisoning` of the new file `estimates/sources.ozen`, and the onion's `heatUp` and `soften` are rebalanced (D8, D18, P4-1)
- Changed output: * | check.mask-golden-json | the package's `Cabbage` (`fry`, `simmer`) and `BeanSprouts` (`fry`) write `done:` in place of `direct` (D7, S11); `Onion`, `Carrot` and `Potato` gain `thickness` (D8, S15); the package gains `property riseTime` (D10, D16, S56) and `property waitLimit` (D13, D16, S56), and the registry `EST014` (D17, S67); the package's ingredients lose `hardness` (D12, S41); every `at` gains `@source(provisional)`, `waitLimit` cites `cdcPreventingFoodPoisoning` of the new file `estimates/sources.ozen`, and the onion's `heatUp` and `soften` are rebalanced (D8, D18, P4-1)
- Changed output: * | debug.definitions | the package's `Cabbage` (`fry`, `simmer`) and `BeanSprouts` (`fry`) write `done:` in place of `direct` (D7, S11); `Onion`, `Carrot` and `Potato` gain `thickness` (D8, S15); the package gains `property riseTime` (D10, D16, S56) and `property waitLimit` (D13, D16, S56), and the registry `EST014` (D17, S67); the package's ingredients lose `hardness` (D12, S41); every `at` gains `@source(provisional)`, `waitLimit` cites `cdcPreventingFoodPoisoning` of the new file `estimates/sources.ozen`, and the onion's `heatUp` and `soften` are rebalanced (D8, D18, P4-1)
- Changed output: * | render | the package's `Cabbage` (`fry`, `simmer`) and `BeanSprouts` (`fry`) write `done:` in place of `direct` (D7, S11); `Onion`, `Carrot` and `Potato` gain `thickness` (D8, S15); the package gains `property riseTime` (D10, D16, S56) and `property waitLimit` (D13, D16, S56), and the registry `EST014` (D17, S67); the package's ingredients lose `hardness` (D12, S41); every `at` gains `@source(provisional)`, `waitLimit` cites `cdcPreventingFoodPoisoning` of the new file `estimates/sources.ozen`, and the onion's `heatUp` and `soften` are rebalanced (D8, D18, P4-1)
- Changed output: tests/golden/actiondef/signature-until.ozen | * | its written `debug definitions` prints the package: the package's `Cabbage` (`fry`, `simmer`) and `BeanSprouts` (`fry`) write `done:` in place of `direct` (D7, S11); `Onion`, `Carrot` and `Potato` gain `thickness` (D8, S15); the package gains `property riseTime` (D10, D16, S56) and `property waitLimit` (D13, D16, S56); the package's ingredients lose `hardness` (D12, S41); and the registry, `EST013` and `EST014` (D17, S67)
- Changed output: tests/golden/api/local-not-listed.ozen | * | its written `check --emit definitions` prints the package: the package's `Cabbage` (`fry`, `simmer`) and `BeanSprouts` (`fry`) write `done:` in place of `direct` (D7, S11); `Onion`, `Carrot` and `Potato` gain `thickness` (D8, S15); the package gains `property riseTime` (D10, D16, S56) and `property waitLimit` (D13, D16, S56); the package's ingredients lose `hardness` (D12, S41); and the registry, `EST013` and `EST014` (D17, S67)
- Changed output: tests/golden/defs/value-slots.ozen | * | its written `check --emit definitions` prints the package: the package's `Cabbage` (`fry`, `simmer`) and `BeanSprouts` (`fry`) write `done:` in place of `direct` (D7, S11); `Onion`, `Carrot` and `Potato` gain `thickness` (D8, S15); the package gains `property riseTime` (D10, D16, S56) and `property waitLimit` (D13, D16, S56); the package's ingredients lose `hardness` (D12, S41); and the registry, `EST013` and `EST014` (D17, S67)
- Changed output: tests/golden/dish/definitions.ozen | * | its written `check --emit definitions` prints the package: the package's `Cabbage` (`fry`, `simmer`) and `BeanSprouts` (`fry`) write `done:` in place of `direct` (D7, S11); `Onion`, `Carrot` and `Potato` gain `thickness` (D8, S15); the package gains `property riseTime` (D10, D16, S56) and `property waitLimit` (D13, D16, S56); the package's ingredients lose `hardness` (D12, S41); and the registry, `EST013` and `EST014` (D17, S67)
- Changed output: tests/golden/estimates/definitions-section.ozen | * | its written `debug definitions` prints the package: the package's `Cabbage` (`fry`, `simmer`) and `BeanSprouts` (`fry`) write `done:` in place of `direct` (D7, S11); `Onion`, `Carrot` and `Potato` gain `thickness` (D8, S15); the package gains `property riseTime` (D10, D16, S56) and `property waitLimit` (D13, D16, S56); the package's ingredients lose `hardness` (D12, S41); and the registry, `EST013` and `EST014` (D17, S67)
- Changed output: tests/golden/estimates/done-any-size.ozen | * | new golden: the std's cabbage cut without a size or at 40 mm, simmered or fried until done, and bean sprouts fried, take their `done:` time whatever the size (D7, S10)
- Changed output: tests/golden/estimates/direct-field.ozen | * | new golden: a project's `direct` is `EST003` with the estimates on and nothing with them off (D7, S11)
- Changed output: tests/golden/sched/heat-direct-attribute.ozen | * | cabbage simmered until done is `ASM010` `180..360 s`, not `SCH012`: `SCH009`, the IR's time, the schedules and the JSON's sources (D7, S10)
- Changed output: tests/golden/estimates/schedule-lowered-wash.ozen --kitchen home --options today --warn washInserted | * | the cabbage's `done: 3..6 min` joins the step's `ASM010` (`180..840 s`, was `600..840 s`) and the schedule's slack (D7, S10)
- Changed output: tests/golden/defs/fields-forms.ozen | * | its `direct: 2 cm` is `EST003`, no longer `EST004`, with the estimates on; the input keeps it (D7, D22, S11)
- Changed output: tests/golden/defs/fields-known.ozen | * | its `direct: 4..6 min` is `EST003` with the estimates on, with the line `estimates`; the input keeps it (D7, D22, S11)
- Changed output: tests/golden/estimates/value-zero-done.ozen | * | its `direct: 0 min` is `EST003`, no longer `EST008`, with the estimates on; the input keeps it (D7, D22, S11)
- Changed output: tests/golden/estimates/whole-thickness.ozen | * | new golden: a project's whole taro and yam are estimated at their `thickness` (`3360..5520 s`, `2100..8220 s`), a cut one at its size (D8, S12)
- Changed output: tests/golden/estimates/whole-at.ozen | * | new golden: a whole food without `thickness`, a torn leaf and a dissolved food count as `at` thick (D8, S13)
- Changed output: tests/golden/estimates/thickness-field.ozen | * | new golden: a `thickness` in grams is `EST004`, `0 mm` and `0..40 mm` are `EST008`, and the ingredient has no data (D8, S14)
- Changed output: tests/golden/estimates/std-whole.ozen | * | new golden: the std's onion, carrot and potato simmered whole take their `thickness` (D8, S15)
- Changed output: tests/golden/estimates/until-uncut.ozen | * | the whole onion simmered until done is `2580..6570 s` at its `thickness` `60..80 mm`, not `480..900 s` at `at`: `ASM010`, `SCH009` and the IR's time (D8, S15)
- Changed output: tests/golden/estimates/schedule-per-dish.ozen | * | the whole onion of `soupA` is `2580..6570 s` at its `thickness`: `ASM010`, `SCH009` and the schedule (D8, S15)
- Changed output: tests/golden/estimates/schedule-lowered.ozen --entry dinner --kitchen home --options today | * | the whole onion is `2580..6570 s` at its `thickness`: `ASM010` and the schedule (D8, S15)
- Changed output: tests/golden/sched/unknown-time-certain.ozen --entry dinner --kitchen home | * | the whole onion is `2580..6570 s` at its `thickness`: `ASM010`, the schedule, and the dish waits long enough for `SCH008` (D8, S15)
- Changed output: tests/golden/estimates/rise.ozen | * | new golden: a project's `riseTime` (`EST007`) adds the rise of the step's heat and liquids: `780..1200 s` at low, `600..1020 s` at high, two liquids, two leaves (D10, S16, S56)
- Changed output: tests/golden/estimates/rise-boiling.ozen | * | new golden: boiled water and a seasoning absorbed by `season` add no rise (D10, S17)
- Changed output: tests/golden/estimates/rise-none.ozen | * | new golden: no heat, no liquid, a liquid of unknown volume and a heat without a key add no rise (D10, S18-S20)
- Changed output: tests/golden/estimates/rise-overflow.ozen | * | new golden: a rise that overflows adds nothing and names no source (D10, S21)
- Changed output: tests/golden/estimates/rise-written.ozen | * | new golden: a written time, with or without `until:`, takes no rise (D10, S22)
- Changed output: tests/golden/estimates/rise-heated-pot.ozen | * | new golden: a step with a heated leaf adds no rise (D10, S23)
- Changed output: tests/golden/estimates/rise-fry.ozen | * | new golden: a `fry` with `until:` and water adds the rise of `medium` (D10, S24)
- Changed output: tests/golden/estimates/properties.ozen | * | new golden: a project's `riseTime` with a value not above 0 (`EST008`), a reversed range (`EST011`), a value of another dimension (`EST004`) and a key that is no value of `Heat` (`EST003`), none used (D16, S56-S58)
- Changed output: tests/golden/estimates/properties-twice.ozen | * | new golden: a key of `riseTime` written twice is `EST003` at its second and not used (D16, S58)
- Changed output: tests/golden/estimates/properties-record.ozen | * | new golden: a `riseTime` that is not a record is `EST004` and not used (D16, S58)
- Changed output: tests/golden/until/water-first.ozen | * | the onion simmered with `300 ml` of water until done adds the package's rise at low: `1104..1890 s`, was `1920..3300 s` (D10, S16)
- Changed output: tests/golden/until/nested-list.ozen | * | the custard simmered with milk and water until par adds the package's rise at low: `273..478 s`, was `60..120 s` (D10, S16)
- Changed output: renderers/test/inputs/until.ozen | * | the egg soup simmered with `200 ml` of water until par adds the package's rise at low: `156..300 s`, was `60..120 s` (D10, S16)
- Changed output: tests/golden/args/composite.ozen | * | its written heating time is below a leaf's time: `EST013` (`fry` of Egg for `60 s` against `120..240 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/args/range-equal.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Onion for `600 s` against `2580..6570 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/args/range-reversed-amount.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Onion for `600 s` against `2580..6570 s`; `simmer` of Carrot for `600 s` against `1020..2160 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/bounds/small-positive.ozen | * | its written heating time is below a leaf's time: `EST013` (`fry` of Egg for `1 s` against `120..240 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/composite/effect-partial.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Onion for `600 s` against `2580..6570 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/composite/empty-and-until.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Onion for `300 s` against `2580..6570 s`; `simmer` of Onion for `180 s` against `2580..6570 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/composite/leaf-without-axis-outputs.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Onion for `300 s` against `2580..6570 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/cue/attended.ozen --options today | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Carrot for `300 s` against `485..729 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/cue/fragrant.ozen | * | its written heating time is below a leaf's time: `EST013` (`fry` of Onion for `60 s` against `297..715 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/cue/json.ozen | * | its written heating time is below a leaf's time: `EST013` (`fry` of Onion for `60 s` against `2295..7822 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/deepfry/after-simmer.ozen --kitchen home --options today | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Carrot for `600 s` against `1020..2160 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/dish/concentration-media.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Carrot for `300 s` against `485..729 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/dish/empty.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Onion for `600 s` against `2580..6570 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/dish/food-contains.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Onion for `600 s` against `2580..6570 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/dish/shared.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Onion for `600 s` against `2580..6570 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/egg/no-shell-value.ozen | * | its written heating time is below a leaf's time: `EST013` (`boil` of Egg for `180 s` against `600..720 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/estimates/line-unsourced.ozen | * | its written heating time is below a leaf's time: `EST013` (`fry` of Onion for `180 s` against `297..715 s`; `simmer` of Carrot for `600 s` against `720..1080 s`), with the line `estimates` (D11, S25); its `EST001` leaves: the heated onion's `422..814 s` by `simmer` overlaps the raw carrot's `720..1080 s` (D12, D18)
- Changed output: tests/golden/estimates/liquid-dry.ozen | * | its written heating time is below a leaf's time: `EST013` (`fry` of Onion for `180 s` against `297..715 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/estimates/order-deny-category.ozen --deny EST | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Carrot for `600 s` against `720..1080 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/estimates/order-deny-flag.ozen --deny unevenAddition | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Carrot for `600 s` against `720..1080 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/estimates/order-deny-options.ozen --options careful | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Carrot for `600 s` against `720..1080 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/estimates/order-deny.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Carrot for `600 s` against `720..1080 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/estimates/order-direct.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Carrot for `600 s` against `720..1080 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/estimates/order-equal.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Carrot for `300 s` against `720..1080 s`; `simmer` of Potato for `600 s` against `1020..1530 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/estimates/order-leaves.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Carrot for `600 s` against `720..1080 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/estimates/order-medium.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Onion for `300 s` against `480..900 s`; `simmer` of Carrot for `600 s` against `720..1080 s`; `simmer` of Carrot for `300 s` against `720..1080 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/estimates/order-no-hardness.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Carrot for `600 s` against `720..1080 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/estimates/order-off.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Carrot for `600 s` against `720..1080 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/estimates/order-once.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Onion for `300 s` against `480..900 s`; `simmer` of Potato for `600 s` against `1020..1530 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/estimates/order-second.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Carrot for `300 s` against `720..1080 s`; `simmer` of Potato for `600 s` against `1020..1530 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/estimates/schedule-kept.ozen --entry dinner --kitchen home --options today | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Onion for `900 s` against `2580..6570 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/estimates/section-inline.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Carrot for `600 s` against `1020..2160 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/estimates/written-leaves.ozen | * | new golden: a done leaf and a leaf without data are not compared, and of two short leaves the one with the larger lower end is named, in either order (D11, S30, S32)
- Changed output: tests/golden/estimates/written-menu.ozen | * | new golden: a heating step written in a menu is `EST013` as in a recipe (D11, S36)
- Changed output: tests/golden/estimates/written-no-rise.ozen | * | new golden: the time compared with a written time adds no rise (D10, D11, S33)
- Changed output: tests/golden/estimates/written-par.ozen | * | new golden: `parboil` and a time written with `until: doneness >= par` compare with the `par:` field, and a leaf without one is not compared (D11, S31)
- Changed output: tests/golden/estimates/written-range.ozen | * | new golden: a written `4..7 min` is `EST013` by its upper end, and `5..9 min` gives nothing (D11, S27)
- Changed output: tests/golden/estimates/written-rounding.ozen | * | new golden: against `425.4..818.1 s`, `425 s` gives nothing and `424 s` is `EST013` with `425..819 s`; P4-1 moved its two written times with the onion's data (D11, S28)
- Changed output: tests/golden/estimates/written-short.ozen | * | new golden: an onion simmered `1 s` is `EST013` against `480..900 s`, with the estimates on and with `--record`, and nothing with them off (D11, S25, S34)
- Changed output: tests/golden/estimates/written-until.ozen | * | new golden: a time written with `until:` or with a cue is compared with its time (D11, S29)
- Changed output: tests/golden/linear/unused-composite.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Cabbage for `60 s` against `180..360 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/menus/output-contains.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Onion for `600 s` against `2580..6570 s`; `simmer` of Carrot for `600 s` against `1020..2160 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/menus/output-properties.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Onion for `600 s` against `2580..6570 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/modules/qualified-call.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Carrot for `600 s` against `720..1080 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/names/arity-duplicate.ozen | * | its written heating time is below a leaf's time: `EST013` (`fry` of Onion for `300 s` against `2295..7822 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/names/arity-unknown.ozen | * | its written heating time is below a leaf's time: `EST013` (`fry` of Onion for `300 s` against `2295..7822 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/names/unit-recipe-name.ozen | * | its written heating time is below a leaf's time: `EST013` (`fry` of Onion for `120 s` against `2295..7822 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/record/origin-duration.ozen | * | its written heating time is below a leaf's time: `EST013` (`fry` of Onion for `120 s` against `300..720 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/record/vague-argument-off.ozen | * | its written heating time is below a leaf's time: `EST013` (`fry` of Onion for `180 s` against `300..720 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/record/vague-argument.ozen | * | its written heating time is below a leaf's time: `EST013` (`fry` of Onion for `180 s` against `300..720 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/result/written-states.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Carrot for `300 s` against `1020..2160 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/safety/soil-served.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Potato for `1200 s` against `1695..3960 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/safety/soil-served.ozen --allow soilServed | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Potato for `1200 s` against `1695..3960 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/samepot/held.ozen --kitchen home --options today | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Carrot for `300 s` against `1020..2160 s`; `simmer` of Onion for `300 s` against `2580..6570 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/sched/hardness-order-warn.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Carrot for `600 s` against `1020..2160 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/serve/chilled-no-dish.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Onion for `600 s` against `2580..6570 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/serve/chilled-no-dish.ozen --entry dinner --kitchen home --options today | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Onion for `600 s` against `2580..6570 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/silent/mixture-effects.ozen | * | its written heating time is below a leaf's time: `EST013` (`fry` of Onion for `180 s` against `2295..7822 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/stages/make-entry-only.ozen --entry dinner | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Onion for `1200 s` against `2580..6570 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/until/axis-not-declared.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Onion for `300 s` against `425..819 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/until/same-value.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Egg for `120 s` against `180..300 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/vessels/mixture-overflow.ozen --kitchen home | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Onion for `600 s` against `2580..6570 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/wash/soil-initial.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Onion for `1200 s` against `2580..6570 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/wash/soil-removed.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Carrot for `600 s` against `1020..2160 s`), with the line `estimates` (D11, S25)
- Changed output: samples/T4 --entry karubiDon | * | its written heating time is below a leaf's time: `EST013` (`fry` of Onion for `300 s` against `308..738 s`), with the line `estimates` (D11, S25)
- Changed output: samples/T4 --kitchen home --entry karubiDon | * | its written heating time is below a leaf's time: `EST013` (`fry` of Onion for `300 s` against `308..738 s`), with the line `estimates` (D11, S25)
- Changed output: samples/T4 --entry rawKarubi | * | its written heating time is below a leaf's time: `EST013` (`fry` of Onion for `300 s` against `308..738 s`), with the line `estimates` (D11, S25)
- Changed output: samples/dishLunch --kitchen home --entry lunch | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Onion for `300 s` against `425..819 s`), with the line `estimates` (D11, S25)
- Changed output: samples/dishLunch --kitchen home --entry lunch --strict | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Onion for `300 s` against `425..819 s`), with the line `estimates` (D11, S25)
- Changed output: renderers/test/inputs/same-pot.ozen | * | its written heating time is below a leaf's time: `EST013` (`simmer` of Onion for `300 s` against `345..675 s`), with the line `estimates` (D11, S25)
- Changed output: tests/golden/composite/effect-raise.ozen | * | `EST001` by heating time: the boiled whole carrot (`1020..2160 s` by `simmer`) ends before the raw whole onion starts (`2580..6570 s`), with the line `estimates` (D12, S37)
- Changed output: tests/golden/until/food-first-below.ozen | * | `EST001` by heating time: the boiled whole carrot (`1020..2160 s` by `simmer`) ends before the raw whole onion starts (`2580..6570 s`), with the JSON's sources (D12, S37)
- Changed output: tests/golden/estimates/order-medium.ozen | * | no `EST001` by heating time: the heated onion of 10 mm (`480..900 s`) overlaps the raw carrot of 20 mm (`720..1080 s`); its `EST013` stays (D12, S38)
- Changed output: tests/golden/estimates/rise-heated-pot.ozen | * | no `EST001` by heating time: the heated onion of 10 mm (`480..900 s`) overlaps the raw carrot of 20 mm (`720..1080 s`) (D12, S38)
- Changed output: tests/golden/estimates/order-soft-medium.ozen | * | `EST001` by heating time, as before (the heated cabbage's `180..360 s` ends before the raw onion's `480..900 s`), and its sources are those of the two times: `provisional,unsourced` (D12, S37)
- Changed output: tests/golden/estimates/section-inline.ozen | * | a field `hardness` is no longer a field of the estimates: `EST003` with the estimates on, and its ingredient has no data in that run (D12, D22, S41): the project's Taro loses its `ASM010`, which becomes `SCH012`, and its `EST001`; the carrot's `EST013` stays
- Changed output: tests/golden/defs/fields-sort.ozen | * | its field `hardness` of a wrong kind or value, `EST004` at the range start, is `EST003` with the estimates on (D12, D22, S41)
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | * | its field `hardness` of a wrong kind or value, `EST004` at the range start, is `EST003` with the estimates on (D12, D22, S41)
- Changed output: tests/golden/estimates/section-forms.ozen | * | its field `hardness` of a wrong kind or value, `EST004` at the range start, is `EST003` with the estimates on (D12, D22, S41)
- Changed output: tests/golden/estimates/section-hardness-value.ozen | * | its field `hardness` of a wrong kind or value, `EST004` at the range start, is `EST003` with the estimates on (D12, D22, S41)
- Changed output: tests/golden/silent/props-enum.ozen | * | its field `hardness` of a wrong kind or value, `EST004` at the range start, is `EST003` with the estimates on (D12, D22, S41)
- Changed output: tests/golden/estimates/off-bad-data.ozen | * | its field `hardness` of a wrong kind or value, `EST004` at the range start, is `EST003` with the estimates on (D12, D22, S41); the runs with the estimates off are unchanged
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | * | the paths with the estimates on: its field `hardness` of a wrong kind, `EST004` at the range start, is `EST003` (D12, D22, S41)
- Changed output: tests/golden/estimates/bundle-extend | * | a field `hardness` is no longer a field of the estimates: `EST003` with the estimates on, and its ingredient has no data in that run (D12, D22, S41), with the line `estimates` where none was printed; the input keeps it
- Changed output: tests/golden/estimates/extend-other-field.ozen | * | a field `hardness` is no longer a field of the estimates: `EST003` with the estimates on, and its ingredient has no data in that run (D12, D22, S41), with the line `estimates` where none was printed; the input keeps it
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | * | a field `hardness` is no longer a field of the estimates: `EST003` with the estimates on, and its ingredient has no data in that run (D12, D22, S41), with the line `estimates` where none was printed; the input keeps it
- Changed output: tests/golden/estimates/extend-twice.ozen | * | a field `hardness` is no longer a field of the estimates: `EST003` with the estimates on, and its ingredient has no data in that run (D12, D22, S41), with the line `estimates` where none was printed; the input keeps it
- Changed output: tests/golden/estimates/extend-undefined.ozen | * | a field `hardness` is no longer a field of the estimates: `EST003` with the estimates on, and its ingredient has no data in that run (D12, D22, S41), with the line `estimates` where none was printed; the input keeps it
- Changed output: tests/golden/estimates/inline-and-extend.ozen | * | a field `hardness` is no longer a field of the estimates: `EST003` with the estimates on, and its ingredient has no data in that run (D12, D22, S41), with the line `estimates` where none was printed; the input keeps it
- Changed output: tests/golden/estimates/order-no-doneness.ozen | * | a field `hardness` is no longer a field of the estimates: `EST003` with the estimates on, and its ingredient has no data in that run (D12, D22, S41), with the line `estimates` where none was printed; the input keeps it
- Changed output: tests/golden/estimates/package-visible.ozen | * | a field `hardness` is no longer a field of the estimates: `EST003` with the estimates on, and its ingredient has no data in that run (D12, D22, S41), with the line `estimates` where none was printed; the input keeps it
- Changed output: tests/golden/estimates/section-annotations.ozen | * | a field `hardness` is no longer a field of the estimates: `EST003` with the estimates on, and its ingredient has no data in that run (D12, D22, S41), with the line `estimates` where none was printed; the input keeps it
- Changed output: tests/golden/estimates/section-source.ozen | * | a field `hardness` is no longer a field of the estimates: `EST003` with the estimates on, and its ingredient has no data in that run (D12, D22, S41), with the line `estimates` where none was printed; the input keeps it
- Changed output: tests/golden/estimates/section-unknown-field.ozen | * | a field `hardness` is no longer a field of the estimates: `EST003` with the estimates on, and its ingredient has no data in that run (D12, D22, S41), with the line `estimates` where none was printed; the input keeps it
- Changed output: tests/golden/estimates/order-time.ozen | * | new golden: a heated leaf whose time ends below a raw leaf's start is `EST001`, one whose time overlaps it gives nothing, and of two such pairs the first is reported once (D12, S37, S43)
- Changed output: tests/golden/estimates/order-overlap.ozen | * | new golden: the std's heated onion and raw carrot of 10 mm, whose times overlap, and equal ends give no `EST001` (D12, S38, S39)
- Changed output: tests/golden/estimates/order-many.ozen | * | new golden: a step of 66 leaves whose only uneven pair holds the 65th and the 66th is `EST001` (D12, S44)
- Changed output: tests/golden/estimates/hardness-field.ozen | * | new golden: a project's `hardness` is `EST003` with the estimates on, its ingredient has no data (`SCH012`), and nothing with the estimates off (D12, S41)
- Changed output: tests/golden/estimates/wait-long.ozen | * | new golden: fried chicken rested 5 h is `EST014` against the package's 2 h, with the estimates on and with `--record`, and nothing with them off (D13, S45, S53, S54)
- Changed output: tests/golden/estimates/wait-sum.ozen | * | new golden: rests in a row are summed, as points and as ranges, and only the last rest of a run is `EST014` (D13, S46)
- Changed output: tests/golden/estimates/wait-short.ozen | * | new golden: a rest of 1 h, a step that does not wait between two rests of 1.5 h, a sum and a range whose lower end is the limit give no `EST014`; a project's `waitLimit` is `EST007` (D13, S47, S48)
- Changed output: tests/golden/estimates/wait-no-hazard.ozen | * | new golden: a carrot rested 5 h gives no `EST014`; a project's `waitLimit` is `EST007` (D13, S49)
- Changed output: tests/golden/estimates/wait-chilled.ozen | * | new golden: a chilled chicken rested 3 h is `EST014`, the leaf's `temp` not read (D13, S50)
- Changed output: tests/golden/estimates/wait-user-action.ozen | * | new golden: a user's action with `waits: true` and `rest` make one run, `EST014` (D13, S51)
- Changed output: tests/golden/estimates/wait-menu.ozen | * | new golden: a rest in a menu is `EST014`, and a dish the schedule makes early (`SCH008`) is not (D13, S52)
- Changed output: tests/golden/estimates/wait-limit | * | new golden: a project's `waitLimit` replaces the package's (`EST007`, `EST014` against 1 h), a limit of another dimension or kind is `EST004`, one not above 0 `EST008`, a reversed one `EST011`, such a limit is not used, and a rest of 1.5 h against `1..2 h` gives nothing (D13, D16, S45, S56-S58)
- Changed output: tests/golden/estimates/levels.ozen | * | new golden: `shortHeating` and `hazardWait` are warnings, `--deny` makes them errors and `@allow` on the step hides them (D17, S62)
- Changed output: tests/golden/estimates/levels.ozen --deny shortHeating --deny hazardWait | * | new golden: `--deny shortHeating --deny hazardWait` makes `EST013` and `EST014` errors (D17, S62)
- Changed output: tests/golden/bundle/estimates-properties | * | new golden: a module's `waitLimit` is `EST014` against 1 h, and the bundle keeps the property (D13, S55)
- Changed output: tests/golden/bundle/estimates-properties-bundled.ozen | * | new golden: the bundle of `bundle/estimates-properties` gives the same `EST014` (D13, S55)
- Changed output: tests/golden/estimates/cut-default.ozen | * | the onion's rebalanced `heatUp` and `soften` (D8, D18) give a 3 mm onion `425..819 s` by `simmer`, not `316..627 s`: `ASM010` and the schedules; and `unsourced` leaves the line `estimates` (D18, S66)
- Changed output: tests/golden/estimates/cut-explicit-default.ozen | * | the onion's rebalanced `heatUp` and `soften` (D8, D18) give a 3 mm onion `425..819 s` by `simmer`, not `316..627 s`: `ASM010` and the schedules; and `unsourced` leaves the line `estimates` (D18, S66)
- Changed output: tests/golden/estimates/cut-size-not-property.ozen | * | the onion's rebalanced `heatUp` and `soften` (D8, D18) give a 3 mm onion `425..819 s` by `simmer`, not `316..627 s`: `ASM010` and the schedules; and `unsourced` leaves the line `estimates` (D18, S66)
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | * | the onion's rebalanced `heatUp` and `soften` (D8, D18) give a 3 mm onion `425..819 s` by `simmer`, not `316..627 s`: `ASM010` and the schedules; and `unsourced` leaves the line `estimates` (D18, S66)
- Changed output: tests/golden/estimates/until-fraction.ozen | * | the onion's rebalanced `heatUp` and `soften` (D8, D18) give its onion `449..855 s` by `simmer`, not `388..747 s`: `ASM010` and the schedules; and `unsourced` leaves the line `estimates` (D18, S66)
- Changed output: tests/golden/limits/steps-unknown-time.ozen --entry dinner --kitchen home --options today --max-steps 100 | * | the onion's rebalanced `heatUp` and `soften` (D8, D18) give a 3 mm onion `425..819 s` by `simmer`, not `316..627 s`: `ASM010` and the schedules; and `unsourced` leaves the line `estimates` (D18, S66)
- Changed output: tests/golden/sched/unknown-time-possible.ozen --entry dinner --kitchen home --options today | * | the onion's rebalanced `heatUp` and `soften` (D8, D18) give a 3 mm onion `425..819 s` by `simmer`, not `316..627 s`: `ASM010` and the schedules; and `unsourced` leaves the line `estimates` (D18, S66)
- Changed output: tests/golden/sched/unknown-time-possible.ozen --entry dinner --kitchen home --options today --deny washInserted | * | the onion's rebalanced `heatUp` and `soften` (D8, D18) give a 3 mm onion `425..819 s` by `simmer`, not `316..627 s`: `ASM010` and the schedules; and `unsourced` leaves the line `estimates` (D18, S66)
- Changed output: tests/golden/until/model-done.ozen | * | the onion's rebalanced `heatUp` and `soften` (D8, D18) give its onion `660..1170 s` by `simmer`, not `1020..1800 s`: `ASM010` and the schedules; and `unsourced` leaves the line `estimates` (D18, S66)
- Changed output: tests/golden/estimates/expect-off.ozen | * | the package's `at` has a source, so the line `estimates`, the JSON field `estimates.sources` and SARIF no longer name `unsourced` (D18, S66)
- Changed output: tests/golden/estimates/line-allowed.ozen | * | the package's `at` has a source, so the line `estimates`, the JSON field `estimates.sources` and SARIF no longer name `unsourced` (D18, S66)
- Changed output: tests/golden/estimates/cut-named-size.ozen | * | the package's `at` has a source, so the line `estimates`, the JSON field `estimates.sources` and SARIF no longer name `unsourced` (D18, S66)
- Changed output: tests/golden/estimates/cut-written.ozen | * | the package's `at` has a source, so the line `estimates`, the JSON field `estimates.sources` and SARIF no longer name `unsourced` (D18, S66)
- Changed output: tests/golden/estimates/nominal-name.ozen | * | the package's `at` has a source, so the line `estimates`, the JSON field `estimates.sources` and SARIF no longer name `unsourced` (D18, S66)
- Changed output: tests/golden/estimates/until-estimated.ozen | * | the package's `at` has a source, so the line `estimates`, the JSON field `estimates.sources` and SARIF no longer name `unsourced` (D18, S66)
- Changed output: tests/golden/estimates/until-mixture-hull.ozen | * | the package's `at` has a source, so the line `estimates`, the JSON field `estimates.sources` and SARIF no longer name `unsourced` (D18, S66)
- Changed output: tests/golden/estimates/until-nested.ozen | * | the package's `at` has a source, so the line `estimates`, the JSON field `estimates.sources` and SARIF no longer name `unsourced` (D18, S66)
- Changed output: tests/golden/estimates/until-off.ozen | * | the package's `at` has a source, so the line `estimates`, the JSON field `estimates.sources` and SARIF no longer name `unsourced` (D18, S66)
- Changed output: tests/golden/estimates/until-record-origin.ozen | * | the package's `at` has a source, so the line `estimates`, the JSON field `estimates.sources` and SARIF no longer name `unsourced` (D18, S66)
- Changed output: tests/golden/estimates/until-record.ozen | * | the package's `at` has a source, so the line `estimates`, the JSON field `estimates.sources` and SARIF no longer name `unsourced` (D18, S66)
- Changed output: tests/golden/record/schedule-estimate.ozen | * | the package's `at` has a source, so the line `estimates`, the JSON field `estimates.sources` and SARIF no longer name `unsourced` (D18, S66)
- Changed output: tests/golden/sched/heat-model.ozen | * | the package's `at` has a source, so the line `estimates`, the JSON field `estimates.sources` and SARIF no longer name `unsourced` (D18, S66)
- Changed output: tests/golden/sched/heat-thickness-by-cut.ozen | * | the package's `at` has a source, so the line `estimates`, the JSON field `estimates.sources` and SARIF no longer name `unsourced` (D18, S66)
- Changed output: tests/golden/sched/unknown-time-expect.ozen --entry dinner --kitchen home --options today | * | the package's `at` has a source, so the line `estimates`, the JSON field `estimates.sources` and SARIF no longer name `unsourced` (D18, S66)
- Changed output: tests/golden/sched/unknown-time-far.ozen --entry dinner --kitchen home --options today | * | the package's `at` has a source, so the line `estimates`, the JSON field `estimates.sources` and SARIF no longer name `unsourced` (D18, S66)
- Changed output: tests/golden/sched/unknown-time-far.ozen --entry dinner --kitchen home --options today --deny washInserted | * | the package's `at` has a source, so the line `estimates`, the JSON field `estimates.sources` and SARIF no longer name `unsourced` (D18, S66)
- Changed output: tests/golden/sched/unknown-time-long.ozen --entry dinner --kitchen home --options today | * | the package's `at` has a source, so the line `estimates`, the JSON field `estimates.sources` and SARIF no longer name `unsourced` (D18, S66)
- Changed output: tests/golden/bundle/estimates-properties-dep | * | new golden: a module's `waitLimit` imported from a dependency is `EST014` against 1 h with no `EST007`, and the bundle keeps the dependency's module with it (D13, S55)
- Changed output: tests/golden/estimates/rise-not-heat.ozen | * | new golden: a project's enum value `low` and the package's `Hardness` at `medium` are no heat, so their steps add no rise, and a soda whose own axis is at `boiling` and whose `temp` is `room` adds its rise (D10, S85)
- Changed output: tests/golden/estimates/written-default.ozen | * | new golden: a default time is not compared, and a written `1 s` of the same action is `EST013` (D11, S81)
- Changed output: tests/golden/estimates/written-allowed.ozen | * | new golden: an `EST013` hidden by `@allow` prints no line `estimates`, and the JSON's `estimates.sources` names its source (D11, S82)

---

## 10. Risks

- **R1. New warnings on the samples and on users' recipes**: the provisional data give long times, so `EST013` may
  report recipes that cooks find right (`T4`, `dishLunch`, §3). Only a definite shortfall is reported (D11); the sample's
  `expect.yaml` counts it, and §8 hands the reading to the owner. If P3-1 finds more than the samples of §3 reporting
  it, the data's ranges are reviewed in P4-1 rather than the rule loosened. P4-1 reviewed them (D8, "The onion's
  data"): the hours-long ranges of a whole onion left, and the warnings that remain are definite at the data.
- **R2. The square law with a whole thickness**: `heatUp × (thickness ÷ at)²` grows fast, so a whole potato may be
  estimated at an hour. The std's `thickness` values are the smallest dimension (D8), and the golden of S15 pins what
  they give, so a change of a value shows in `G-EM-SAME`. The onion's `heatUp` held most of its time and gave a whole
  onion hours; P4-1 moved that time to `soften` (D8).
- **R3. A request for every heating step**: D11 makes a request at every heating step, not only those with `until:`
  (587 inputs heat), and D12 drops the cap of 64 leaves. `G-EM-TIME` measures `samples/T1` and C2 at each gate; above
  1.5 times, the leaves' times are computed once per step.
- **R4. Two full comparisons per gate**: `G-EM-SAME` and `G-EM-LANG` each run every context (about 1.5 minutes each on
  this machine for 70,872 runs, §3). If they grow above 20 minutes, `G-EM-LANG` reads the run of `G-EM-SAME` made
  without `--changed` and filters, as its block does, in one run.
- **R5. Time of CI**: `G-CORE-OOM` is already 1.6 times slower than before plan 3 (§3), and this plan adds requests and
  goldens. The CI job `linux`'s time is read at each phase gate; above 45 minutes, plan 6's measure is brought forward
  as a finding of `trials/campaign-r7/findings.md`.
- **R6. No source found**: P4-1 may find no primary source for the heating times, as the searches of 2026-10-26 and
  2026-11-01 found none; the values stay provisional with their searches (D18), and no gate fails.
- **R7. A name the language sees**: every name the package gains (`riseTime`, `waitLimit`, a source of
  `estimates/sources.ozen`) is visible in every module (§3), and the new codes' names become known to `@allow`; a
  project that already uses one would change with the estimates off. `G-EM-LANG` at each task that touches the package shows it on the tracked inputs; a user's project is
  not tracked, and the reference says that the package's names are reserved in practice (P4-2).
