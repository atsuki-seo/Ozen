# The dish type: `dish`, liquids, concentration, the serving temperature, checks, `alias`, `picks` and typed options (plan 4)

- Written: 2026-12-14
- Source: the review `ozen-structure-redesign.md` (outside the repository): §4.3-5 (concentration), §4.5 (the dish type
  `dish`), §4.7 (notation: `picks`, typed options), §6 (S9, S13, S18), §8 (Q4, Q5), §9 (plan 4), and revision 7
  (R7.1–R7.3, the campaign of C2 and plans 2–6). Its trials for plans 3 and 4 are cited as "review plan34"
  (`trials/campaign-r7/plan34.md`, 8 rows for plan 4 in its §2, with probes in `plan34-probes/09`–`14`; the probes
  rerun at the range start are cited as "probe NN", the probes written for this plan in the vocabulary of plans 2 and
  3 as "probe `p4now/NAME`", and those of the audit of the first draft as "probe `audit6/NAME`", all kept in a scratch
  folder, not in the repository). The defects the campaign recorded for this plan are in
  `trials/campaign-r7/findings.md`.
- Repository: `atsuki-seo/Ozen`, on `main`, after plan 3 (`plans/README.md`, `ozen-ledger-safety.md`, range end
  `b0ccedbc`; the file moved to the index at `fb88e8d2`) and the release `0.4.0` (the tag `v0.4.0` at `31365d04`, after the bump `3dc1717c` and the fix of the
  Android build).
- Rules: `.rulesync/rules/overview.md` (layers, gates, plans, publishing), `docs/gates.md` (goals, tiers, CI, the
  comparison of outputs). The standing goals of C2, plan 2 and plan 3 (`G-API-EMIT-SAME`, `G-CORE-UNKNOWNS`,
  `G-CORE-UNREAD-FIELDS`, `G-CORE-STATE`, `G-CORE-LEDGER`, the time codes of `core/src/diag_times.def`) are
  prerequisites and are not redefined here.

## 0. How to read this plan

- This plan changes outputs. It ends when every output that differs between the range start and `HEAD` is a line of
  §9 with its reason, and nothing else differs (`G-DT-SAME`). Because the plan moves inputs too (the options blocks
  written `kitchen NAME : TYPE`, D14), the comparison runs the range start's build on the range start's inputs and
  `HEAD`'s build on `HEAD`'s inputs, paired by path (`scripts/compare-outputs.py --base-inputs`), over the goldens, the
  samples and the renderer inputs.
- The work is in the stages of plans 2 and 3: **R** (refresh: no output changes, Phase 1), **A** (the new forms added
  beside the old: the inputs of the range start keep their outputs but the few §4.12 lists for Phase 2, Phase 2),
  **M** (the std and the inputs move, Phase 3), the removal of the old forms (Phase 4), then the prose and the end
  (Phase 5) (R7.1, D4).
- Each task ends in a command whose result decides it. The goals `G-DT-*` (§5) check only what the plan reaches; none
  of them counts decisions or lines of this file. A rule that outlives the plan is a row of `ci/goals.tsv` (§5.1).
- §2's decisions were settled by the review (revision 7: W1–W10 and R7.3, all taken as recommended by the owner on
  2026-12-12; R7.3 gives P34-7, the name `dish`, and P2-Q7 and P34-6, `picks` and typed options in plan 4) or, where
  the review left them to the start of the plan (W8: P34-12, P34-13 and P34-14, and the details below), decided here
  by recommendation in the campaign at the range start, with no individual confirmation: every decision was decided
  by recommendation in the campaign at once. None is left open.
- Facts of the range start changed three items of the review: plan 2 made `alias` name states of one food
  (`CookedRice`), so `alias` cannot become a sum of candidates only (D12); plan 2 gave no heating action a `temp`
  effect, so the ledger cannot tell a hot dish (D10); and the values of `refuse` are references to data the core does
  not hold (D15). §3 lists them.
- An independent audit of the first draft (28 findings; §5.3, end) changed D2, D7–D11, D13, D14, D16–D18, added
  the std's `freeze` (D10), the check of the states written in every type (D16), the code `ASM012` (D18), S82–S95 and
  the tasks P2-1 and P2-8, and widened `G-DT-SAME` to the renderer inputs.
- A mutation check is kept as a self-test case, or as one line of the commit message when it breaks the
  implementation. §9 holds only the range start, the phase gates, the changed outputs and the end.
- Words: a **context** and a **path** are those of `scripts/compare-outputs.py` (`docs/gates.md`, "Layers and
  tables"). A **dish** is a declaration `dish NAME { … }`; a **value of a dish** is the result of a recipe whose result
  type names the dish (`recipe r -> NAME`), as a step of the recipe or as the value of a `make r` in a menu. A **leaf**
  is a food that is not a mixture, one food of a mixture, or a food held by another after `absorbs:` (plan 3's D13).
  The **entry** is the recipe or menu being run, which the core calls a "dish" at the range start (D6). A **written
  type** is a type with states written in the source: the target of an alias, a result type, a dish's `food`, the type
  of a `buy`.

---

## 1. Goal and scope

**Goal.** A cook can write what a dish is, once, and every recipe that makes it is checked against it: `dish NAME`
declares the food the result must be (the result type and its `contains`), whether it is a liquid (so a soup on a flat
plate is an error whatever the estimates say), the share of a food by mass (`concentration { Salt: 0.6..1.2 % }`),
whether it is served chilled or frozen, and its own `check` lines. A seasoning adds its mass, so the share of salt is
read from the ledger; a whipped or frozen liquid is no longer a liquid on a plate; the std can freeze a food. The
notation around it is tidied: a diner's `picks` name a recipe or a bought food, `options NAME : TYPE` is the form of
an options block of one's own type, an `alias` names one food or a set of candidates and no longer a dish, the states
written in any type are checked, and the definitions list the slots of a value with arguments. The core's file and
names that called the entry a "dish" are renamed.

### In scope

The rows of review plan34 §2 (R7.1: `dish`, the generalised `check`, liquids (F7), concentration, the serving
temperature, `alias`, `picks` and typed options) and what plans 2 and 3 sent here, by name:

- **The declaration `dish`** (P4-dish): a context word, `food`, sharing between recipes and modules (D6, D7).
- **Liquids** (P4-liquid, F7): `liquid: true` makes `TYP014` from the declaration; a single food is a liquid by its
  state (`form: foam` and `temp: frozen` are not) (D8; plan 2's D15 left the whipped cream to this plan).
- **Concentration** (P4-concentration, P34-12): the share by mass, `TYP041`, `ASM012`; `season` absorbs its seasoning
  (D9; plan 3's D16).
- **The serving temperature** (P4-serve-temp, P34-13): `serve: chilled | frozen`, `TYP042`, the hold of `@chilled`
  and `@frozen`, the std's `freeze` (D10; plan 3's D17).
- **The generalised `check`** (P4-check, P34-14): `check` in a dish and what it reads; a `check` that never runs is
  `TYP037` (D11; plan 3's D18; the finding of C2's P6 on checks of types).
- **`alias`** (P4-alias): an alias of a mixture or an assembly is `SYN018` naming `dish` (D12).
- **`picks`** (P4-picks): a pick names a recipe or a bought food; `trait Dish` leaves the std (D13; plan 2's D5).
- **Typed options** (P4-typed-options): `options NAME : TYPE`; `kitchen NAME : TYPE` for a type of options is
  `SYN018` (D14; plan 2's D5; the finding of C2's P6 on typed options blocks).
- **`refuse`**: the two lines of `scripts/unread-fields.txt` that name plan 4 (D15; plan 3's D20).
- **The states written in a type** (an alias, a result type, a dish's `food`, a `buy` of a body), which the checks do
  not read in full (D16; plan 2's §3.1 and its audit, finding 23).
- **The slots of a value with arguments** in the definitions (D17; plan 2's audit, finding 23).
- **The core's names of the entry**: `core/src/dish.c` and the identifiers that call the entry a dish (D6, R7.3).
- **The layer mark `P4`** of `scripts/check-layers.py` (D19).
- **The documents and lists**: `reference/language.md`, `reference/diagnostics.md`, `reference/std.md`,
  `reference/ai-guide.md`, `reference/estimates.md`, `docs/concept.md`, `core/README.md`, `core/grammar.ebnf`,
  `spec/coverage/concept-lists.yaml`, `spec/coverage/std-lists.yaml`, the phrases.

### Out of scope (why)

- **"Served hot"** (`serve: hot` or `warm`): the ledger has no hot dish, since plan 2's D12 gave no heating action a
  `temp` effect (a model of heating, which the layer rule puts in the estimates); the time windows (`serveWithin`,
  `piping`, `whileWarm`, `keepWarm`) stay as they are, and whether a dish is still hot is plan 5's (D10, §8).
- **`piping` and the other time windows as aliases of `serve:`** (§4.5 of the review): they are times, not
  temperatures; they stay plate annotations (D10).
- **Requirements from the menu's side** (R23 of the review): unchanged.
- **The phase of an undeclared mixture**: a soup that writes no `dish` is still judged by the estimates (`EST002`);
  the review accepted that gap (§10 of the review, Q4).
- **Evaporation, dissolving and the volume after cooking**: the estimates (the layer rule); the concentration reads
  the ledger's masses only (D9).
- **A diner who picks a dish by its name** (`picks: [OnionSoup]` for any recipe that makes it): not asked by the
  review; a pick names a recipe or a bought food (D13).
- **A dish as the type of an action's parameter or output** (`action garnish(x: OnionSoup)`): not asked; a dish name
  is a type after `->` of a recipe only (D7).
- **The fields and checks of a `type` in the definitions** (they print `members: []` at the range start): the
  definitions list a dish's fields (D7); how they list a type's is plan 6's, with the other forms of the definitions'
  output.
- **The eaten share of a food** (`refuse`): its values are references to the food composition table that the core
  cannot read (D15).
- **`spec/vocab` and the other frozen folders**: `G-VOCAB-FROZEN` keeps them.
- **The version**: unchanged; the changes ship in 0.5.0, published after this plan (R7.1, W1, D2).

---

## 2. Decisions

### D1. Where to work, commits and pushing [decided]

- **Decision:** on `main`, as `.rulesync/rules/overview.md` says. Each phase ends with a gate that runs
  `scripts/goals.sh --push-local`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads the CI runs of the push
  before the next phase. Expected outputs and the code that produces them are separate commits
  (`G-REPO-SEPARATION`); a new test fails at the parent of the commit that makes it pass (`G-REPO-RED-FIRST`).
  (2026-12-14, settled by the repository's rules.)

### D2. Version [decided]

- **Decision:** unchanged (`0.4.0`); `VERSION` and `stdlib/package.ozen` do not change in the range, nor do
  `schemas`, `bindings` and `estimates` (`G-DT-SURFACE`). A dish in the definitions is an entry of kind `dish`, which
  the schema's free `kind` and `members` already hold, and the slots of a value are members of its axis's entry
  (D17), forms the schema already has, so no schema changes. (2026-12-14, settled: R7.1 publishes 0.5.0 after this
  plan, in its own step of the campaign; no task of this plan touches the estimates' data; the place of the slots
  decided on the audit, 2026-12-14.)

### D3. Goal prefix, range start, the comparison and the form of the goals [decided]

- **Decision:** the goals are `G-DT-*` (R7.1); the range start is the `HEAD` just before the commit that starts this
  plan, recorded in §9; the changed outputs are the `- Changed output:` lines of §9. `G-DT-SAME` compares the range
  start's build on the inputs of a worktree of the range start with `HEAD`'s build on `HEAD`'s inputs
  (`scripts/compare-outputs.py --base-inputs`), over `tests/golden`, `samples` and `renderers/test/inputs`.
  `G-DT-TIME` times the range start on its own inputs. The plan's own goals are the commands of §5, run by hand at the
  tasks and the phase gates; none is a row of `ci/goals.tsv`. The rules this plan leaves are rows of standing goals
  (§5.1). (Decided by recommendation in the campaign, 2026-12-14; reason: the form of plan 3's D3, which ended green;
  `G-DT-SAME`, `G-DT-SURFACE` and `G-DT-TIME` read §9 of this file, and `G-REPO-NO-PLAN-DEPS` forbids a row that reads
  `plans/`; the renderer inputs added on the audit, 2026-12-14, since `season` changes five contexts of
  `renderers/test/inputs/record.ozen`.)

### D4. Order of the stages [decided]

- **Decision:** R (Phase 1: the rename of D6, one function for the result check, the mark `P4`, the lines of
  `refuse`; no output changes) → A (Phase 2: the check of written types, the declaration and its fields, the std's
  `freeze`, `check` in a dish, `TYP037` for a check that never runs, `options NAME : TYPE` beside the old form; only the
  outputs §4.12 lists for Phase 2 change) → M (Phase 3: liquids by state, `season` absorbs, `picks` and `trait Dish`,
  the inputs written `kitchen NAME : TYPE`, the slots in the definitions) → removal (Phase 4: `kitchen NAME : TYPE`
  and an alias of a mixture are `SYN018`) → Phase 5 (prose and end). Each phase ends at a gate (D1). The goldens are
  red between the commit of a task's new expected outputs and the commit of its implementation, as
  `G-REPO-SEPARATION` and `G-REPO-RED-FIRST` require; every other commit is green. A new golden that is green when it
  is added (it pins a behaviour the plan keeps) gets its line in `scripts/red-first-exceptions.txt`, with its reason,
  in a commit after the one that adds the golden, as that file asks. An existing golden whose output a task changes is
  not made again under a new name: it is a changed output of §4.12 and §9. (2026-12-12, R7.1 and R7.2: R → A → M; the
  order inside the phases decided by recommendation in the campaign, 2026-12-14: the check of written types before the
  dish's `food`, which calls it, the dish before its fields, the fields before the std moves, and `trait Dish` leaves
  only after `picks` no longer names it; the commit of the exceptions decided on the audit.)

### D5. Scope against plans 3, 5 and 6 [decided]

- **Decision:** the rows of §1. The phase of an undeclared mixture stays the estimates' (`EST002`); "still hot",
  evaporation and the volume after cooking go to plan 5; the fields and checks of a `type` in the definitions go to
  plan 6; the bound list, the ending, media, absorption and capacity are done by plan 3 and read here. (2026-12-12,
  R7.1 and R7.3; the split of the serving temperature decided by recommendation in the campaign, 2026-12-14, D10; the
  definitions of a type decided on the audit.)

### D6. The name `dish` (P34-7) [decided]

- **Decision:** `dish` is a context word that begins a declaration at the top of a file, as `recipe`, `menu` and
  `options` do; it is not added to the reserved words of `core/src/lex.c`, so a recipe, a value or a parameter named
  `dish` (98 tracked inputs at the range start, §3) keeps working. `trait Dish` leaves the std (D13). In Phase 1,
  `core/src/dish.c` becomes `core/src/run.c` (its lines in `scripts/layers.txt`, `scripts/unknown-exceptions.txt` and
  the table of layers of `core/README.md` follow in the same task; the build files list the sources by pattern, §3),
  and the functions, fields and locals of `core/src` and `cli/src` that name the entry a dish are renamed with `entry`
  (`eval_dish` to `eval_entry`, `ozni_sema_finish_dish` to `ozni_sema_finish_entry` with its lines of
  `scripts/ledger-functions.txt` and of the fixture of `scripts/test-rules-core.sh`, `ozni_sema_schedule_dish`,
  `ozni_sema_entry_dishes`, `ozni_sema_dish_listed`, and the others of `G-DT-ENTRY-NAMES`, §3.1);
  the IR's label `dish=`, the JSON keys `dish` of a plated input and `dishes` of a schedule (with `first_dish`),
  and the annotation target `DISH_ITEM` (an item of a plate) keep their names, since they are outputs or name what is
  plated. (2026-12-12, R7.3 P34-7: a context word, `trait Dish` out, `dish.c` renamed; the identifiers decided by
  recommendation in the campaign, 2026-12-14: once the language has a declaration `dish`, a core function named
  `finish_dish` that ends the entry would be read as the dish's; the list widened on the audit: `dish_ref`,
  `dish_makes`, `ozni_sema_dish_listed` and `ozni_sema_entry_dishes` (`core/src/sema.c:8790`–`:8850`) name the entry.)

### D7. The declaration and its fields [decided]

- **Decision:** `dish NAME { FIELDS }` declares a dish; its fields are rows of `core/src/fields.def` with the owner
  `dish`, and `core/grammar.ebnf` gains the declaration (`G-CORE-GRAMMAR`):
  - `food: TYPE`, the type the result must have, written as a result type is (`Mixture<contains Onion<form: pieces,
    doneness: done>>`, `CookedRice`, `Pork<doneness: done>`), checked by the function of the result check (`TYP019`,
    and `TYP026` for a `contains` that does not hold) after the check of written types (D16); without it the dish
    holds for any food;
  - `liquid: true` (D8), `concentration { TYPE: RANGE, … }` (D9), `serve: chilled | frozen` (D10), `meta { … }`, and
    `check` lines (D11).
  A recipe names the dish after `->` (`recipe onionSoup(servings: 2) -> OnionSoup`), and any number of recipes may
  name one dish; each is judged by its own result at each `make`, with that `make`'s arguments, as a result type is
  at the range start, and a recipe run as the entry (`check`, `build`) with its own servings. A dish name is a type
  after `->` of a recipe only: written elsewhere (a parameter, an action's output, a requirement, a `buy`) it is
  `TYP029` (`declarationKind`). A dish takes a name no other definition of its scope takes (`NAM004`); it is visible
  as a type is (`local dish` stays in its module, another module imports it by name), and a bundle keeps it. A dish is
  listed in the definitions as an entry of kind `dish` whose members are its fields and checks. Another field is
  `NAM023` (`unknownField`), as in every declaration. (Decided by recommendation in the campaign, 2026-12-14; reason:
  §4.5 of the review writes `contains` lines; writing the whole result type in `food` reuses the one check of result
  types, so a dish and a result type cannot disagree, which the alias spec of probe `p4now/09bx` does today
  (`TYP019` through an alias, `TYP026` written inline); a bare word such as `liquid` is `NAM023` in every other
  declaration, so it is written `liquid: true`; modules, bundles and the entry added on the audit.)

### D8. Liquids (F7) [decided]

- **Decision:** a value of a dish that writes `liquid: true`, plated on a vessel that is not `HoldsLiquid` (or by a
  property `vesselOrder(dryOnly: true)`, which `liquid_order` of `core/src/ledger.c:438`–`:440` reaches), is `TYP014`
  (`vesselLiquid`), from the declaration alone and whatever `--estimates` says. The estimates' request of a flow
  (`queue_flow`) is not made for a value of a dish that declares `liquid: true`, so `EST002` does not repeat the
  error; a dish without `liquid` (or with `false`) leaves a mixture to the estimates as at the range start. The
  declaration adds a liquid and never removes one: a dish with `liquid: false` whose value is a single liquid food
  still gives that food's `TYP014`. A single food is a liquid when it has the trait `Liquid` and its `form` is not
  `foam` and its `temp` is not `frozen`: a whipped cream (`Cream<form: foam>`, bought `WhippedCream` included) and a
  frozen liquid are not; boiled water still is. The core names `foam` of `form` and `frozen` of `temp` by lang items
  (`core/src/lang_items.def`), and the lines of `scripts/lang-items-allow.txt` that say it does not (`form`, `frozen`)
  change. (2026-12-12, Q4 of the review: the phase of a mixture is the declaration's only; liquids by state decided by
  recommendation in the campaign, 2026-12-14: plan 2's D15 left the whipped cream's `TYP014` (`state/whipped-plate`)
  to this plan, and `form` and `temp` are the two axes whose values say a food is not runny; the flow request left out
  because the estimate would only repeat a declared fact; `liquid: false` and the lang items decided on the audit.)

### D9. Concentration (P34-12) [decided]

- **Decision:** `concentration { TYPE: RANGE, … }` in a dish writes, for each key, the share by mass of the leaves
  whose type the key matches, as `contains` matches it (an ingredient, a trait that the leaf has, an alias of a state
  for the leaves in that state, an alias of candidates for each candidate; `NAM001` for an undefined name, `TYP029`
  for another kind) in the value of the dish, a `Dimensionless` range written with `%` (`TYP001` for a unit of
  another dimension; `TYP015` for a number without a unit, found at P5-3, which was accepted and never judged). The share is `n / (n + r)`,
  with `n` the mass of those leaves and `r` the mass of the other leaves of the result, through `ozni_sema_to_mass`
  (`G-CORE-LEDGER`): a separated medium is not in the result (plan 3's D12), an absorbed food is (D13 of plan 3),
  evaporation is not seen. The bounds are `nlo / (nlo + rhi)` and `nhi / (nhi + rlo)`, not the quotient of two
  intervals, which would widen it. The share is judged in the three values of plan 2's D6: disjoint from the written
  range, `TYP041` (`concentrationMismatch`, error) at the recipe's `-> NAME`, with the recipe, the key, the written
  range and the share; overlapping it in part, `TYP041` as a possible violation (an info, a warning with `--strict`);
  inside it, nothing. A leaf whose mass is unknown gives `ASM012` (`massUnknown`, D18) naming the leaf and the recipe,
  and the key is not judged. The std's `season` gains `absorbs: with` (Phase 3), so a seasoning adds its mass to the
  seasoned food and is a leaf of the share; at the range start this changes the amounts of 24 inputs and no
  diagnostic (probe `audit6/seasabs`), and a seasoned food counted in `pcs` gets a range of mass through its
  `unitWeight` (a tomato of 1 pcs seasoned with 3 g of salt is `153..203 g`, found at P3-2) or, without one, `TYP002` naming the seasoned food (probe
  `audit6/pcs`); the seasoning is summed the same way, so one written by volume without a `density` (`salt: 1 tsp`,
  `miso: 20 ml`) or in `pcs` without a `unitWeight` gives `TYP002` naming the seasoning, as a food of a mixing step
  does (found at P5-3). A food parameter that names neither `separates` nor `absorbs` stays consumed as plan 3 left it, adds
  no mass, and is not counted; the golden `actiondef/consumed-param`, which showed it with `season`, shows it with an
  action of its own. (Decided by recommendation in the campaign, 2026-12-14; reason: review plan34's recommendation
  (the whole dish's mass, separated media out, absorption in, no evaporation, no composition data such as the salt of
  miso); plan 3's D16 left `season` to this plan; with `absorbs:` the seasoned food keeps its printed type and only its
  amount grows, where a leaf of a mixture would rewrite the type of every seasoned food; the bounds computed from the
  two masses because the leaves counted are part of the whole; the alias keys, `ASM012` and the facts of `season`
  decided on the audit, 2026-12-14.)

### D10. The serving temperature (P34-13) [decided]

- **Decision:** `serve: chilled` or `serve: frozen` in a dish (the values of an enum `ServeTemp` of the std, named
  like the values of `temp`, which the core names by lang items; another word is `TYP013`) says how the dish is
  served. At each plate of a value of the dish, every leaf that has the axis `temp`, is not a `Seasoning`, and whose
  `temp` is above the written value (the order of the level `temp`) is `TYP042` (`serveTemperature`, error) at the
  plate, with the value, the written temperature and the leaf's; a leaf without the axis is not judged. The ledger
  reads the declared effects only: a food is chilled by `chill`, frozen by `freeze`, or by its initial value, and a
  plate held in a fridge does not chill it. A leaf at room temperature mixed into a chilled food after `chill`
  (cornflakes on a chilled salad) is `TYP042` until the mixture is chilled; a seasoning is not judged, so salting or
  dressing a chilled salad is not (the std's `Dressing` is a `Seasoning`, §3).
  The std gains `action freeze(x: Food, time: Time in 0 s<..) -> x<temp: frozen>` (`uses Freezing`, `takes time
  @unattended`), as `chill` is for `chilled`. A plate of a value of a dish with `serve: chilled` waits in a `Chilling`
  unit as `@chilled` makes it wait, and `serve: frozen` as `@frozen`; an annotation on such a plate that disagrees
  with the dish (`@frozen` for `chilled`, `@chilled` for `frozen`, `@keepWarm`) is `TYP042` at the annotation, and one
  that agrees adds nothing. The time windows (`serveWithin` and the properties `piping`, `whileWarm`, `beforeMelts`,
  `justBeforeServe`) are times and are not compared. `@chilled` and `@frozen` on a plate of a value of no dish keep
  their meaning (a hold, no check of `temp`). `serve: hot` and `serve: warm` are not accepted. (Decided by
  recommendation in the campaign, 2026-12-14, P34-13; reason: plan 2's D12 gives `temp` effects to `chill`, `warm` and
  `boilWater` only, so a simmered soup is `room` in the ledger and `serve: hot` would refuse every cooked dish; the
  cold side is decided by declared effects (§5 of the review: "a missing chill step is caught by `serve: chilled`");
  review plan34 kept `@chilled` and `@frozen` as marks of the schedule derived from `serve:` and `piping` as a time
  window; whether a dish is still hot is the estimates' (plan 5); the leaves without `temp`, the seasonings, `freeze`
  and `@keepWarm` decided on the audit, 2026-12-14: the std has no action that freezes (§3), so `serve: frozen` could
  only be met by a food bought frozen; whether a dressing added after chilling should be an error is a preference
  handed in §8.)

### D11. The names a dish's `check` reads (P34-14), and checks that never run [decided]

- **Decision:** a dish may hold `check CODE name: CONDITION else LEVEL` lines, with the rules of a type's check (the
  code is required, `TYP036`; three capital letters and 900 to 999 in a user's dish, `PKG013`; a code used twice,
  `PKG014`; the operators `<`, `<=`, `>`, `>=` only, `TYP037` otherwise; the name selects it in `allow`, `warn` and
  `deny`). Its condition reads numbers, quantities and four names of the value of the dish, each per serving of the
  `make`: `servings`, `mass`, `volume` (through `ozni_sema_to_mass` and `ozni_sema_to_volume`, `G-CORE-LEDGER`) and
  `mass(TYPE)` (the mass of the leaves the key matches, as D9 counts them); another name (an options field,
  `kitchen.…`) is `TYP037`. The check runs at each `make` of a recipe that names the dish, after the result check, and
  reports at the recipe's `-> NAME` with its own code and name; the core keeps one diagnostic per position, code
  and arguments (`diag_once_at`, `core/src/sema.c:43`), so two `make`s that fail one check give one line (a check's
  report has no arguments), and two `make`s whose results fail the dish's `food` with different values give a line
  each, as `TYP019` does (`dish/made-twice`; found at P5-3). A leaf
  whose mass is unknown gives `ASM012`, one whose volume is unknown `ASM011`, and the check does not run. A `check` with
  a code in a `type` that is not `Options` and does not extend it, which no options block can select, is `TYP037` at
  the check, since it would never run; one without a code keeps `TYP036` alone; a type whose name is reserved
  (`NAM024`, `decl/type`) is not judged further. `check` in a recipe stays `SYN009` (a reserved word out of place).
  (Decided by recommendation in the campaign, 2026-12-14, P34-14: review plan34's recommendation, the dish's amounts and
  `servings` only, the code required as C2's N-3 made it; per serving, because one dish is shared by recipes of
  different servings; the check in a plain type decided at the range start: probe `p4now/t5` declares `type Spec` with
  a check that fails, and nothing is reported; one report per position, the codes without a code and the reserved
  names decided on the audit.)

### D12. `alias` [decided]

- **Decision:** an alias names one food with states or parts (`alias CookedRice = Rice<doneness: done>`, `alias
  PorkBelly = Pork<belly>`) or a union of candidates (`alias Meats = Pork | Beef`, `alias Komagire = Pork<shoulder, …
  | …>`), as at the range start. An alias whose target is a structural ingredient (`Mixture<…>`, `Assembly<…>`), the
  role of a dish, is `SYN018` naming `dish` from Phase 4: a row `OZNI_REMOVED(ALIAS_SPEC, ALIAS, "file", "alias of a
  mixture", "dish")` of `core/src/removed.def`, of a new kind `ALIAS`. (2026-12-12, review 3.3-13: the role of a spec
  moves to `dish`; narrowed by recommendation in the campaign, 2026-12-14: plan 2's D15 made `alias` the name of a
  state of one food (`CookedRice`, `WhippedCream`), so "a sum of candidates only" would remove what plan 2 just
  added; no tracked input writes an alias of a mixture at the range start, §3.)

### D13. `picks` and `trait Dish` [decided]

- **Decision:** the std's `type Diner` declares `picks: [Pick] = []`, with `type Pick {}` in the std (an empty type,
  as `DiagnosticName` is for the levels), and `trait Dish` leaves the std, with its line of
  `spec/coverage/concept-lists.yaml` (`:79`), as plan 2 took `toss` out (`cae3e479`). Each name of `picks` must be a
  recipe or a bought food (an ingredient or an alias); an undefined name stays `NAM001`, and a name of another kind (a
  menu, a vessel, a kind, a trait, a dish) is `TYP013` (`axisValue`, args `Pick` and the name), as a wrong word in any
  typed field of an options block is (probe `p4now/t9`: `allergies: [FlatPlate]`). A pick that matches no alternative
  stays `TYP031`. (2026-12-12, §4.7 of the review and R7.3 P2-Q7: the type of `picks` is a recipe name or a bought
  type, `trait Dish` out; the form decided by recommendation in the campaign, 2026-12-14: no code of the core reads
  `trait Dish`, and the field `picks` is found by its name in `core/src/sema.c`, so an empty type marks it as
  `DiagnosticName` marks the levels; the concept list decided on the audit: `G-STD-LISTS` reads it against the std.)

### D14. Typed options [decided]

- **Decision:** `options NAME : TYPE { … }` declares an options block of the type `TYPE`, which must be `Options` or
  extend it (`TYP015` otherwise, as `kitchen tent : Trip` is at the range start); its fields and checks are judged as
  those of `kitchen NAME : TYPE` are at the range start, `options NAME { … }` keeps its meaning, and
  `core/grammar.ebnf` gives `options` its type (`G-CORE-GRAMMAR`). In Phase 3 the 11 goldens and the two examples of
  `reference/language.md` (`:1389`, `:1406`) written `kitchen NAME : TYPE` with a type of options move to
  `options NAME : TYPE`, `reference/ai-guide.md` is regenerated, and `removed/word-kitchen-options` keeps the removed
  form; the blocks of `config/kitchen-annotation` and `defs/kitchen-forms` typed with another type (`Kitchen`,
  `Cleanup`, `Trip`, `Nosuch`, `Onion`) stay. In Phase 4 the row `KITCHEN_OPTIONS` of `core/src/removed.def` covers
  every type of options, so `kitchen NAME : TYPE` with `TYPE` `Options` or extending it is `SYN018` naming `options`.
  (2026-12-12, §4.7 of the review and R7.3 P2-Q7; the form of the move decided by recommendation in the campaign,
  2026-12-14: `options` and `kitchen` have the same length, so the move keeps every position; one row for one fault
  rather than a second row; the code `TYP015` and the counts decided on the audit.)

### D15. `refuse` [decided]

- **Decision:** not read in this plan; the two lines of `scripts/unread-fields.txt` (`ingredient.props refuse`,
  `part.props refuse`) give the reason it is kept, and name no plan: "kept for the food composition table: the std
  writes it as `fct(…)`, a reference to data the core does not hold; the amounts the language compares are the
  amounts bought". (Decided by recommendation in the campaign, 2026-12-14; reason: plan 3's D20 sent it here for "the
  dish's amounts of what is eaten", but the std's values are calls `fct(mextFct2023, food: "…", field: refuse)` whose
  numbers live in `data/mext-fct-2023/refuse.csv` and `tools/fct/`, outside the core; reading the three written
  numbers of the goldens and not the std's would give two meanings to one field.)

### D16. The states written in a type [decided]

- **Decision:** one function checks the states of a written type (the target of an alias, a result type, a dish's
  `food`, the type of a `buy` in the body of a recipe or a menu): a name that is no axis of the food is `NAM001`, a
  value that is not a value of its axis `TYP013`, and the arguments of a value as at the range start (`NAM001`,
  `TYP001`); a result type with such an error is not compared with the result, so it gives one diagnostic. The valid
  states of a `buy` keep their effect on the bought value. (Decided by recommendation in the campaign, 2026-12-14;
  reason: plan 2's audit (finding 23) left "the types a `buy` may name" to this plan; probe `p4now/t12` buys
  `Carrot<form: pieces(wat, 3 kg), nosuch: x>`, which gives no diagnostic and keeps `pieces(wat, 3000 g)`, the U5
  fault; widened on the audit, 2026-12-14: an alias checks only the arguments of a value (`alias C = Carrot<nosuch:
  x>` and `Carrot<form: nosuch>` pass in silence, probe `audit6/al`) and `-> Carrot<form: nosuch>` gives `TYP019`
  only, so the function is new for aliases and result types too.)

### D17. The slots of a value with arguments in the definitions [decided]

- **Decision:** the entry of an axis in the definitions lists, for each value that declares arguments, a member
  `{"section": VALUE, "members": [{"field": SLOT, "values": [{"text": TYPE, "annotations": []}], "annotations": []},
  …], "annotations": []}`: `pieces` with `style: CutStyle` and `size: Length`, `coated` with `with: Food`, `soaked`
  with `time: Time`. The strings of `values` stay bare. (Decided by recommendation in the campaign, 2026-12-14; reason:
  plan 2's audit (finding 23) left the slots to this plan; decided on the audit, 2026-12-14: writing them in the
  strings of `values` would fail `G-STD-STATIC` (the lower-case names of `tools/stdcheck/static.py:23`) and
  `G-STD-LISTS` (the exact values of `tools/stdcheck/lists.py:35`, `:57` against `spec/coverage/std-lists.yaml:5`,
  `:13`); a section with fields is a member the schema already has (it holds an ingredient's `props`), so D2 holds, and
  `static.py` reads an axis's members only for `modes`. P3-6 confirms that no check of `tools/stdcheck` walks an
  axis's sections as data of an ingredient (`tools/stdcheck/common.py:84`); if one does and the fix would touch the
  frozen `tools/vocabcheck`, the slots leave this plan for plan 6, with the other forms of the definitions' output.)

### D18. New codes [decided]

- **Decision:** the registry gains, after `SAF007`, in this order:
  - `OZNI_DIAG(TYP041, TYP, concentrationMismatch, ERROR)`: a share outside the written range (D9); args: recipe,
    key, written range, share, and `definite` or `possible`, which the phrases select on so that a possible
    violation's message says the share may fall outside the range (the last argument added at P5-3). A possible
    violation is lowered to an info (a warning with `--strict`), as plan 3's `TYP040` is.
  - `OZNI_DIAG(ASM012, ASM, massUnknown, INFO)`: a leaf whose mass is unknown where a dish reads masses (D9, D11);
    args: ingredient, recipe.
  - `OZNI_DIAG(TYP042, TYP, serveTemperature, ERROR)`: a leaf above the written serving temperature, or an annotation
    that disagrees with it (D10); args: value, written, leaf's `temp` or the annotation's hold, and `food` or
    `annotation`, which the phrases select on so that an annotation's message says the annotation is wrong (the
    last argument added at P5-3).
  Every other fault reuses a code: `TYP001`, `TYP002`, `TYP013`, `TYP014`, `TYP015`, `TYP019`, `TYP026`, `TYP029`,
  `TYP031`, `TYP036`, `TYP037`, `PKG013`, `PKG014`, `NAM001`, `NAM004`, `NAM023`, `ASM011`, `SCH005`, `SYN018`. No
  code is retired. (Decided by recommendation in the campaign, 2026-12-14; reason: one code per new fault, as C2 and
  plans 2 and 3 did; `G-CORE-DIAG-APPEND` wants rows appended; `ASM012` decided on the audit: `ASM011` is
  `volumeUnknown` with the arguments ingredient and kind, which name neither a mass nor a recipe.)

### D19. The layer mark `P4` [decided]

- **Decision:** `scripts/check-layers.py` drops `P4` from `PLANS`, the comment of `scripts/layer-exceptions.txt`
  names "(P5)", the cases of `scripts/test-check-layers.sh` that write `P4` (`exception-plan-p3`, `:80`
  `exception-used`, `:161` `exception-stale`) write `P5`, and a case `plan-p4-refused` is added; no exception carries
  `P4` at the range start. (Decided by recommendation in the campaign, 2026-12-14; reason: plan 3's D23; a mark of an
  ended plan would keep accepting new exceptions; the two cases found on the audit.)

### D20. No codemod [decided]

- **Decision:** the only inputs this plan moves are the 11 goldens and 2 examples written `kitchen NAME : TYPE` with
  a type of options (D14); the task rewrites the word in those blocks and `G-CORE-CURRENT-SYNTAX` proves that none is
  left after Phase 4. The outputs that change because the std changes (`season`, `picks`, `freeze`, the definitions)
  are changed outputs, not moved inputs. (Decided by recommendation in the campaign, 2026-12-14; reason: a codemod with
  its self-test and its removal costs three tasks for one rewrite of one word, which a check already covers.)

### D21. Documents and tests outside the goldens [decided]

- **Decision:** a task that changes the code or the behaviour also changes, in the same task, what repeats it: the
  documents `tools/refgen/refgen.py` writes (`reference/diagnostics.md`, `reference/std.md`, `reference/ai-guide.md`,
  regenerated, never edited by hand), the tables and the examples that run of `reference/language.md`,
  `core/grammar.ebnf`, `site/index.html`, the renderer inputs, the CLI cases, the unit tests, the samples'
  `expect.yaml` and the lists of `spec/coverage/` that name what it changes (§7 lists them). Phase 5 writes prose
  only. (Decided by recommendation in the campaign, 2026-12-14; reason: plan 3's D25, which ended green;
  `G-DOCS-REFERENCE` fails at the first commit whose generated documents are stale.)

---

## 3. Facts (2026-12-14, at the range start)

- The range start is `31365d04` (the tag `v0.4.0`, after plan 3 ended at `b0ccedbc` and its file moved at
  `fb88e8d2`). After the bump `3dc1717c`, the fix of the Android build renamed `core/src/limits.h` to `limit.h` and
  `core/src/sched.h` to `schedule.h`, and added the lint goal `G-CORE-HEADER-NAMES` (no header named like a C or
  POSIX header); a new header of this plan keeps to it. The probes of review plan34 for plan 4 (`09`–`14`) rerun there with `build/core-gcc-release/ozen`
  (`ozen 0.4.0`, built after that commit), in a scratch folder; the probes written in the vocabulary of plans 2 and 3
  are `p4now/*`, those of the audit `audit6/*`. What changed since review plan34 (`aa9341d3`):
  - `alias` of a mixture written with the old axis `shape` is `SYN018` (probe 09b); in the vocabulary of plan 2
    (probe `p4now/09bx`) the alias works as a spec, and a mixture whose onion is not cut gives `TYP019`
    (`outputMismatch`), where the same type written after `->` gives `TYP026` (`containsMismatch`,
    `p4now/t11`); two recipes share one alias (probe 09c).
  - Plan 2 made `alias` the name of a state of one food: the std writes `alias CookedRice = Rice<doneness: done>` and
    `alias WhippedCream = Cream<form: foam>` (`stdlib/prelude.ozen:667`, `:591`) beside the candidate aliases
    `Komagire` and `Karubi` (`:674`, `:675`). No tracked input writes an alias of `Mixture` or `Assembly` (P2-1
    then added one, moved at P4-2); 16 inputs outside the std write an alias (candidates, states and parts).
  - A check without a code is `TYP036` (C2; probe 10c); `check` in a recipe is still `SYN009` (probe 10a). A `check`
    in a type that does not extend `Options` never runs and gives nothing (probe `p4now/t5`); one golden has such a
    type with a coded check (`defs/check-no-code`, its check `smallCrew`, beside `bigCrew` without a code, `TYP036`),
    and `decl/type` declares a user's `type Options` (`NAM024`).
  - Plan 2's D12 gives a `temp` effect to `chill`, `warm` and `boilWater` only: a simmered soup and a fried pork print
    no `temp` (`room`, their initial value), a chilled tomato prints `temp: chilled`, warmed tofu `temp: warm` (probe
    `p4now/t1`). No action of the std freezes a food; `chill` of a food without the axis `temp` is `TYP027` (probe
    `audit6/temp`). `Salt` and `Dressing` start `room`, and both are `Seasoning`s (`stdlib/prelude.ozen:525`, `:566`). A soup plated `@chilled` still passes (probe 11a); with
    `-k home` the two `@chilled` plates hold the one-unit fridge and give `SCH005` (probe 11a's second and third
    runs). `piping` is `serveWithin(0..3 min)` and a chilled salad may be `@piping` (probe 11b).
  - 300 g of salt in 400 ml of water still passes (probe 12a): the mixture is `848.26..949.988 g`, and with 3 g of
    salt `551.26..652.988 g`; `season(x, with: salt)` keeps the subject's amount (`Cabbage … 200 g`, probe 12b and
    `p4now/t6`), as plan 3's D16 left it. A separated medium leaves the output and an absorbed water adds its mass
    (plan 3).
  - A cabbage soup on a flat plate gives nothing and an onion soup gives the info `EST002`, which `--estimates off`
    removes (probe 13a). `boil(water, 3 min)` is now `NAM012`, `TYP027` and `TYP015` (plan 3); boiled water
    (`boilWater`) on a flat plate is `TYP014`, and so is a whipped cream, bought `WhippedCream` or whipped `Cream`
    (probe `p4now/t2`, golden `state/whipped-plate`). The stir-fry of cabbage and 10 ml of oil passes (probe 13b).
  - `picks: [Onion]` and `picks: [FlatPlate]` give `TYP031` only (probe 14b); `picks: [nosuch]` is `NAM001`, and a
    menu's name `picks: [lunch]` gives `TYP031` only (probe `p4now/t4`). No code of the core reads `trait Dish`
    (`stdlib/prelude.ozen:112`); `type Diner` declares `picks: [Dish] = []` (`:898`); `core/src/sema.c` finds the
    field by its name (`check_picks` `:3002`, `picks_type` `:7307`). No tracked input picks a name that is neither a
    recipe nor a bought food.
  - `options today : MyOptions` is `SYN003` (probe 14c); `kitchen today : MyOptions` works as an options block (probe
    `p4now/t10`, `core/src/resolve.c:1973` `ozni_config_decl`: a `kitchen` typed with another type than `Kitchen` is
    an options block); `kitchen today : Options` is `SYN018` (`removed/word-kitchen-options`); a `kitchen` typed with
    a type that is not a type of options (`kitchen tent : Trip`, `: Cleanup`) is `TYP015`
    (`config/kitchen-annotation`). 11 goldens and `reference/language.md:1389`, `:1406` write `kitchen NAME : TYPE`
    with a type of options; `kitchen/check-package/crew` is one of them and a package, whose bundle stops at `NAM010`
    (no entry), so no bundle's output holds the word (found at P3-5). `core/grammar.ebnf:23`–`:24` list the
    declarations without `dish`, and `:63` gives `options` no type (`G-CORE-GRAMMAR`,
    `scripts/check-grammar-coverage.py`).
- `dish` is not a reserved word (`core/src/lex.c:7`–`:11`; `check` is). 98 tracked inputs name something `dish` (95
  with `recipe dish` or `let dish`), where review plan34 counted 72. `core/src/dish.c` (267 lines, the driver:
  `eval_dish`, `ozni_sema_run`, `ozni_sema_std`) has the line `core/src/dish.c driver` in `scripts/layers.txt:70`
  and one in `scripts/unknown-exceptions.txt:3`; `core/README.md:26` names it; `core/CMakeLists.txt:26`,
  `scripts/build-configs.sh:19` and `scripts/build-plain.sh:73` take `core/src/*.c` by pattern. The identifiers of
  `core/src` and `cli/src` that contain `dish` (counted with `git grep -ohiE '\b[a-z_]*dish[a-z_]*\b'`): `dish` 76,
  `entry_dish` 23, `rec_dish` 9, `dish_node` 8, `dish_file` 7, `saved_dish` 6, `dish_ref` 6, `in_dish` 5,
  `ON_DISH_ITEM` 5, `ozni_sema_dish_listed` 4, `ozni_sema_schedule_dish`, `ozni_sema_finish_dish`,
  `ozni_sema_entry_dishes`, `first_dish` (`core/src/plan_out.c:91`–`:105`), `dish_result`, `dish_makes` 3 each,
  `save_dish`, `restore_dish`, `eval_dish`, `dish_vessel` 2 each, besides `Dishwasher`. `scripts/ledger-functions.txt:43`
  and the fixture of `scripts/test-rules-core.sh:323`–`:329` name `ozni_sema_finish_dish`.
- The definitions list an axis's values bare: `form`'s `values` are `whole`, `clumped`, `pieces`, `blended`, `foam`,
  `dissolved` (`check --emit definitions`); `schemas/result.schema.json` types `values` as strings, `kind` as a free
  string, and a member as a field with values, a section with members, a variant or a marker. A `type`'s entry prints
  `members: []`, without its fields and checks. No renderer or binding reads an axis's `values`;
  `tools/stdcheck/static.py:23` wants each value lower case, and `tools/stdcheck/lists.py:35`, `:57` compare them
  with `spec/coverage/std-lists.yaml:5`, `:13` exactly (`G-STD-STATIC`, `G-STD-LISTS`).
- The written types: an alias checks the arguments of a value (`typeargs/value-arg-alias`: `NAM001`, `TYP001`) but
  not the names of axes or values (`alias C = Carrot<nosuch: x>`, `Carrot<form: nosuch>` pass, probe `audit6/al`); a
  result type `-> Carrot<form: nosuch>` gives `TYP019` only; a `buy` in a body checks its name (`NAM001`, `TYP029`
  for a vessel) and not its states: `buy Carrot<form: pieces(wat, 3 kg), nosuch: x>` gives no diagnostic and prints
  `Carrot<form: pieces(wat, 3000 g), surface has soil>` (probe `p4now/t12`); the one tracked input that writes
  `buy X<…>` writes valid states.
- A wrong word in a typed field of an options block is `TYP013` with the field's type (`allergies: [FlatPlate]` gives
  `TYP013 ["AllergenKind", "FlatPlate"]`, probe `p4now/t9`).
- `refuse` is written as `fct(mextFct2023, food: "…", field: refuse)` by the std (`Egg`, `Onion`, `Cabbage`,
  `BeanSprouts`, parts of `Chicken`); its numbers are in `data/mext-fct-2023/refuse.csv`, written by
  `tools/fct/extract.py`, and the core reads no file. Three goldens write a number (`defs/fields-known`,
  `defs/fields-forms`, `silent/props-dim`). `scripts/unread-fields.txt:3`–`:4` say "plan 4 (the dish: the amounts that
  are eaten) reads the refuse".
- `core/src/diag_codes.def` has 164 rows ending at `SAF007`; the last codes of the categories are `TYP040`, `SYN018`,
  `NAM024`, `SAF007`, `PKG014`, `SCH013` (and the std's `SCH101`), `REC008`, `ASM011`. `core/src/removed.def` has 25
  rows, of kinds `BLOCK`, `TOKEN`, `CLAUSE`, `FIELD`, `CALL`, `AXIS`, `ARGS`, `OUTPUT`, `STRING`, `TRAIT`; the row
  `KITCHEN_OPTIONS` names `kitchen : Options`. The core keeps one diagnostic per position, code and arguments
  (`diag_once_at`, `core/src/sema.c:43`).
- `scripts/layer-exceptions.txt` has no exception; `scripts/check-layers.py:20` is `PLANS = ("P4", "P5")`;
  `scripts/test-check-layers.sh` writes `P4` in the cases `exception-plan-p3` (`:214`), `exception-used` (`:80`) and
  `exception-stale` (`:161`).
- `scripts/lang-items-allow.txt` says the core does not name `chilled` and `frozen` of `temp` (`:1`, `:5`) nor the axis
  `form` (`:4`). `G-CORE-UNREAD-FIELDS` counts a field read when its name is a string literal of the core, and
  `G-CORE-TABLES` does not read `core/src/fields.def`.
- The vessel check (`ozni_sema_check_vessels`, `core/src/ledger.c:426`) gives `TYP014` for a single food with
  `Liquid` and, for a mixture, queues a flow request to the estimates when they are on (`queue_flow`), whose answer is
  `EST002`; `liquid_order` (`:438`–`:440`) gives it for a plate on a property `vesselOrder`. 5 golden outputs report
  `TYP014` in 9 lines; 12 outputs report `EST002`.
- `season(x: Food<shell != intact>, with: Food<Seasoning>) -> x<surface has coated(with)>` (`stdlib/prelude.ozen:802`)
  declares neither `separates` nor `absorbs`; 17 goldens, 7 samples (`T1`, `T3a`, `T3b`, `T4`, `menuA`, `menuC`,
  `menuD`) and `renderers/test/inputs/record.ozen` call it, and `reference/language.md` three times. With `absorbs:
  with` (probe `audit6/seasabs`, compared over the goldens and samples, `cmpA.txt`) no diagnostic changes and no
  `TYP002` appears; 24 inputs change their `debug ir`, `debug steps`, `build` and `--format json --emit ir` contexts,
  the definitions' contexts change everywhere, `record.ozen` changes in 5 contexts, and no sample's `expect.yaml`
  changes. `reference/std.md` changes in this plan only where an action's signature changes (`freeze`); it prints no
  `absorbs:` of any action (`cookRice` neither), so `season`'s entry does not change (found at P3-2).
- Counts (`git grep -l`, `stdlib/` left out): `picks:` 31 inputs, `@chilled` 10, `@frozen` 9, the time windows
  (`serveWithin`, `whileWarm`, `beforeMelts`, `justBeforeServe`, `keepWarm`) 34, `piping` 1, a `check` with a code in a
  type 15, `options` blocks 257, `-> Mixture<` 4. Goldens and samples: 1,567 golden inputs, 1,466 outputs, 67 sample
  `.ozen` files.
- `spec/coverage/concept-lists.yaml:79` lists `{kind: trait, id: Dish}`, which `G-STD-LISTS` reads against the std's
  definitions; plan 2 removed the line of `toss` there when `toss` left the std (`cae3e479`).
- `docs/concept.md:488` describes the liquid of a dish, `:524` writes `picks: [Dish]`, `:566` the checks of types,
  `:790`–`:817` "`Dish` is a trait", the label of a dish and where its defaults are written;
  `reference/estimates.md:206` says "Until a dish can be declared liquid, a soup on a flat plate is this estimate's".
- The not-run goals of `scripts/goals.sh --push-local` on this machine are the 11 lines of §9
  (`trials/campaign-r7/not-run-baseline.txt`).
- Found by the campaign after plan 3 (`findings.md`, 2026-12-14): `G-CORE-OOM` runs about 1.6 times slower than at
  plan 3's range start; the CI job `linux` passed in 37 minutes (R5).

### 3.1 To confirm at the start of a phase

- P1-1: which identifiers that contain `dish` name the entry and which name a plated food (`dish_vessel` and the
  locals of `ir_out.c` and `record_out.c`); the list of `G-DT-ENTRY-NAMES` is fixed here. Expected: those of §5's
  command name the entry; `dish_vessel` and the uses of `dish` for the IR's label name a plated food and stay.
  Found (P1-1): the list of §5's command is fixed without `first_dish`: `core/src/plan_out.c:91` names the first item
  of a schedule's JSON list `dishes`, a plated food, and stays. The new names: `eval_entry`, `ozni_sema_finish_entry`,
  `ozni_sema_schedule_entry`, `ozni_sema_entry_reached` (was `ozni_sema_entry_dishes`), `ozni_sema_entry_listed`,
  `is_entry` (was `entry_dish`), `entry_is_recipe` (was `rec_dish`), `entry_file`, `entry_node`, `entry_result`,
  `reached_ref` (was `dish_ref`), `entry_makes`, `saved_entry`, `save_entry`, `restore_entry`, `in_entry`. The
  locals and parameters named `dish` that hold the entry (`assume_small`, `ozni_sema_has_serve`,
  `ozni_sema_wrap_plate`, `ozni_sema_no_plating`, `ozni_sema_wrap_entry`, `ozni_sema_check_diners`,
  `ozni_sema_stands_alone`, `ozni_sema_level_assumptions` in `sema.c`, the critical path in `plan.c`) are `entry`;
  the flag `dish` of `type_sort`, `default_fits`, `check_defaults` and `ozni_sema_check_definitions` (a recipe or a
  menu, not the entry) is `runnable`; the field `dish` of `ozni_ir_node` (`core/src/sema.h`), written with the
  entry's name and read nowhere, is removed. A bare `dish` stays for a plated food: `allocate_vessels`, the IR's
  label `dish=` (`ozni_ir_input`'s `dish`, `ir_out.c`, `sema.c:6252`), `dish_vessel`, and the JSON keys `dish` of
  `record_out.c` and `dishes` of `plan_out.c`. §5's command cannot count a bare `dish`.
- P1-2: where the result check (`TYP019`, `TYP026`) is made and whether one function can take a written type, a food
  and the position to report (`ozni_sema_check_result`), for the recipe's result and a dish's `food`, comparing
  through `ozni_sema_matches` and `ozni_sema_contains_ok` (`G-CORE-STATE`); the places it replaces are written here.
  Found (P1-2): the check was the static `output_mismatch` of `core/src/sema.c`, called by
  `ozni_sema_check_recipe_output` for a single result type and for each type of a tuple, which runs for the entry
  (`core/src/run.c`) and at each `make` (`eval_make`). It is now `ozni_sema_check_result(s, name, tfile, type, f,
  file, at)` in `core/src/sema.c`, declared in `core/src/sema_int.h`: `type` in `tfile` is the written type, `f` the
  food, `name` the recipe named in the message, and `TYP019` is reported at the node `at` of `file` (the recipe passes
  the type itself, a dish will pass the name after `->`); a `TYP026` is reported at its `contains` argument in `tfile`.
  Two other `TYP019` stay outside it: the shape of a result (a tuple against a single food, or a value that is not a
  food) in `ozni_sema_check_recipe_output`, and an action's body against its output (`call_composite`, an action
  with a body), which is not a recipe's result.
- P2-1: how many goldens write an alias or a result type with a name that is no axis or a value not of its axis, and
  so gain `NAM001` or `TYP013` (expected: a few of `silent/` and `typeargs/`); the count is written here.
  Found (P2-1): none gains a diagnostic; one golden changes, `removed/axis-prep`, whose result type writes the removed
  axis `prep` (`SYN018`, as before) and so loses its `TYP019`. The function is the check that a parameter's type
  already had, `written_states` of `core/src/defcheck.c` (a state's name resolved, `TYP029` for a name of another
  kind, `TYP013` for `has` or `lacks` on an axis that is not a set and for a value not of its axis, a bare word an
  ingredient, a trait or a part, the `contains` inside), now called for an alias's target, a result type and the type
  of a `buy` in a body; it replaces `removed_axes`, since a removed axis is reported through the same undefined name.
  The arguments of a value stay with `core/src/state.c` (`check_state_call`), which now walks the `buy`s of a body
  too. The result check skips a type for which `ozni_written_sound` (the same function, silent) is false; an error
  in the arguments of a value does not skip it, as at the range start.
- P2-2: which field kind of `core/src/fields.def` holds `food` (a type, written as after `->`) and `concentration` (a
  section whose keys are names); if none, the kind added and its line in `reference/language.md`'s table of field
  kinds.
  Found (P2-2): no kind is added. `food` is `OTHER` (`Type`): the dish's body has a member rule of its own,
  `dish_food`, that parses a type after `food:` as after `->`, and `check` lines as a type's; every other member is a
  member of a declaration body. `concentration` and `meta` are `SECTION`s whose keys the table does not check (P2-5
  checks the keys of `concentration`), `liquid` is `BOOL`, and `serve` is `OTHER` (`ServeTemp`) until P2-6 declares
  the enum. `reference/language.md` has no table of field kinds; `G-DOCS-REFERENCE` wants each field of
  `debug fields` named in it, so "Result types" gains a table of the dish's fields (the prose stays for P5-1). A dish
  named after `->` of a recipe is not checked by the place `FOOD`, so `TYP029` keeps its words (`ingredient, alias`)
  for other names and for a dish elsewhere; an action's output naming a dish is `TYP029` where another non-food name
  is `NAM001`. In the definitions a dish's check is a member `{"field": "check", "values": [{"text": "CODE name:
  CONDITION else LEVEL"}]}`; a type's members stay as they are (plan 6).
- P2-3 (found): a dish's `food` is resolved by the checker of definitions (`NAM001`, `TYP029` with the place `FOOD`)
  and checked by `written_states` (P2-1); the result check (`check_one_result` in `core/src/sema.c`) passes the
  dish's `food` and the dish's file to `ozni_sema_check_result`, with the recipe's `-> NAME` as the place to report.
  A `TYP026` is reported at its `contains` when the type is written after `->` and at the recipe's `-> NAME` when it
  is a dish's, so two recipes that fail one `contains` give a line each. `ozni_written_sound` is also false for a type
  whose name is undefined, so a `food` (or a result type) naming an undefined type gives its `NAM001` alone.
- P2-4 (found): a value of a dish is a food whose `made_node` is a recipe whose result type names a dish (a `make`
  in a menu, as the IR's label `dish=` reads it); `ozni_sema_dish_liquid` of `core/src/ledger.c` (a line of
  `scripts/ledger-functions.txt`) reads the dish's `liquid: true`, and the vessel check makes no flow request for such a
  value, so the estimates neither decide nor repeat it.
- P2-5 (found): the keys of `concentration` are checked by the checker of definitions (`NAM001`; `TYP029` with a
  place of their own, `CONCENTRATION`, "ingredient, alias, trait"; `TYP001` against `Dimensionless`). The share is
  `ozni_sema_check_concentration` of `core/src/ledger.c`, called by the result check of a dish after its `food`, at
  each `make` and for the entry; a leaf is matched with a key through `ozni_sema_matches` in a mode `MATCH_NAME` (the
  key's name, as `contains` names it), and a leaf that matches in part (candidates) is the key's for the upper bound
  and the rest's for the lower. The share is printed in percent to three decimals; `TYP041` and `ASM012` are
  reported at the recipe's `-> NAME`, once per position and arguments. A food held after `absorbs:` is not yet a leaf
  of its own: its mass is in its holder's until P3-2 (S37).
- P2-6 (found): the std's `Dressing` is a `Seasoning`, so the leaf of D10 added after chilling is not a dressing
  (§4's S93 and §8 now name cornflakes). `serve` is a field of the kind `VALUE` whose type is the enum `ServeTemp`
  (`TYP013` for another word). `ozni_sema_check_serve_temp` of `core/src/ledger.c` runs at each plated item after the
  vessel check and reports `TYP042` at the item, as `TYP014` is, once per item and arguments. The lang items are the
  values `chilled` and `frozen` of `temp`, the enum `ServeTemp` (its name is the type of the field in
  `core/src/fields.def`) and the trait `Seasoning`; the axis `temp` is not one, since a row reserves its name
  (`NAM024`) and `modules/import-shadows-axis` imports a user's action named `temp`: the axis judged is the leaf's
  axis that is not a set and has the written value.
- P2-7: how the hold of `@chilled` is attached to a plate (`core/src/annotations.def`, `plan.c`), so that `serve:`
  attaches the same.
  Found (P2-7): `ozni_sema_timing_of` reads the annotations of a plate (and, for a plate without one, of the recipe
  of its first value) into the plate's timing, and the scheduler (`core/src/plan.c`) holds each item of a plate whose
  timing, or whose item's own annotation, is `@chilled` or `@frozen` in a `Chilling` or `Freezing` unit. A plate's
  information now keeps, per item, the hold that its value's dish asks for (`ozni_sema_dish_hold`), which the
  scheduler takes after the item's own annotation and before the plate's. One annotation's timing is
  `ozni_sema_annotation_timing`; `ozni_sema_check_serve_hold` of `core/src/ledger.c` gives `TYP042` at an annotation
  of the plate or of the item whose hold (`chilled`, `frozen`, or `warm` for `keepWarm`, the lang item `warm` of
  `temp`) is not the dish's. A plated value held in the fridge is no longer a long wait (`SCH008`), as with
  `@chilled` (`dish/serve-chilled`).
- P2-9 (found): a dish's checks run in `check_one_result` of `core/src/sema.c` after the concentration, at each
  `make` and for the entry. An operand is a number or a quantity, `servings`, `mass`, `volume` or `mass(TYPE)`; another
  name, a member (`kitchen.…`) or another call is `TYP037` at the check with the operand (checked with the codes, in
  `check_codes`, which now walks the dishes too, so `PKG014` sees the codes of types and dishes together), and the
  `TYPE` of `mass(TYPE)` is resolved as a key of `concentration` (`NAM001`; `TYP029` with the place `CONCENTRATION`).
  The masses are the leaves' (`ozni_sema_mass_split` of `core/src/ledger.c`, which the concentration now uses too),
  the volume is `ozni_sema_to_volume` of the value, and each is divided by the servings of the `make`, read as
  `TYP020`'s amounts per serving are (`serving_count`): a recipe whose servings are not known gives `TYP020` at its
  `-> NAME` and its checks that read the value do not run (S96). `ozni_sema_dish_weighed` reports `ASM012` or
  `ASM011` for each leaf whose mass or volume is unknown, with the leaf and the recipe; the phrases of `ASM011`,
  `ASM012` and `TYP037` name the checks of a dish. The report of a failed check is the one of an options check
  (`report_check`, factored out of `run_checks`), at the recipe's `-> NAME`, once per position and check name. The
  levels collect the checks of dishes beside those of types (`core/src/levels.c`), so `--allow NAME` and `@allow(NAME)`
  select them.
- P2-10 (found): the checker of definitions (`checks` of `core/src/defcheck.c`) gives `TYP037` with the check's name
  and the type's at each check with a code of a type that is not `Options` and does not extend it (`descends`, the
  test of `kitchen NAME : TYPE`); a reserved type is not judged by that checker at all, so a user's `type Options` or
  `type Kitchen` gives its `NAM024` alone (`defs/check-reserved-type`, green when added). No other golden, sample or
  example writes a coded check in such a type. The phrase of `TYP037` says where a check runs.
- P2-11 (found): the parser gives `options NAME` an optional `: TYPE`, a `TypeRef` as the block's first child, the form
  that `kitchen NAME : TYPE` already has, so the selection of the block (`ozni_sema_setup_configs`), its fields, its
  checks and `ozni_config_decl` read it unchanged. The checker of definitions (`options_type` of
  `core/src/defcheck.c`) gives `TYP015` with `Options` and the type for a type that is not `Options` and does not
  extend it (an ingredient, `Kitchen`, a plain type), as `kitchen` does with `Kitchen`; an undefined type stays
  `NAM001`.
- P3-2 (found): the std's `season` gains `absorbs: with`; with it 10 existing goldens, 15 runs of the 7 samples and 5
  contexts of `record.ozen` change their amounts, no diagnostic changes, and no `expect.yaml`, no example of
  `reference/language.md` and no generated document changes (`reference/std.md` prints no `absorbs:`). A held food
  that a step absorbed is a leaf of its own for `concentration`, `mass` and `mass(TYPE)` (`walk_masses` of
  `core/src/ledger.c`, behind `ozni_sema_mass_split` and `ozni_sema_dish_weighed`): `ozni_sema_absorb` keeps the
  holder's own mass at its first absorb, the held copies that `ozni_sema_hold_inputs` makes for an `absorbs:`
  parameter are marked as adding their mass, a later absorb scales the earlier ones by the holder's amount over the
  sum it had, and the walk scales them by the same ratio; a mixture gathers the held foods of a seasoned mixture
  (`ozni_sema_keep_held_mass`). ASM012 names a held leaf whose mass is unknown; the three places that mark such a mass
  unknown are lines of `scripts/unknown-exceptions.txt`. The golden `actiondef/consumed-param` declares its own
  `sprinkle(x: Food, …)`: a copy of the range start's `season` with `x: Food<shell != intact>` is `TYP039` beside it.
- P3-3 (found): the std declares `type Pick {}` beside `DiagnosticName`, and `Pick` is a lang item: `check_value`
  of `core/src/sema.c` takes a name for an element of type `Pick` (a value of another sort stays `TYP015`, as
  `people/diner-picks-sorts` shows), and `check_picks` gives `TYP013` with `Pick` and the name for a name defined in
  no module as a recipe, an ingredient or an alias, beside the `NAM001` of an undefined name. A diner with such a
  pick gives no `TYP031`, as one with an undefined pick does (`diner_pick`). No existing golden changes but the
  definitions; `people/pick-undefined` and `people/pick-unoffered` are green when added and their outputs equal the
  range start's, so they have no line in §9.
- P3-4 (found): `G-STD-LISTS` checks that each item of `spec/coverage/concept-lists.yaml` is in the std, not the
  reverse, so a `trait Dish` kept in the std with its line gone passes it; the commands of §5.2 and the goldens that
  print the definitions catch it. The std's lines after `:112` move up one, which changes the position of the std's
  `mix` in `actiondef/duplicate` and in the example of a duplicate action of `reference/language.md`, and nothing
  else; the generated documents print no trait and do not change.
- P3-5 (found): the 11 goldens and the two examples move with the word alone, so no golden's `.out`, no example's
  output and no generated document changes (`reference/ai-guide.md` holds neither example); only the three `debug
  ast` contexts of each moved golden differ in `G-DT-SAME`. The bundle of `kitchen/check-package` stops at `NAM010`,
  so it prints no source. The reference's sentence that names the form of an options block of one's own type names
  `options NAME : TYPE`.
- P3-6: whether a check of `tools/stdcheck` walks an axis's sections as data (`tools/stdcheck/common.py:84`); if one
  does, it skips the entries of kind `axis`, or, if that touches `tools/vocabcheck`, D17 moves out (D17).
  Found (P3-6): `walk_values` of `tools/stdcheck/common.py` walks the sections of every definition, an axis's
  included, but its callers read a value only for its `@source` (`sources.py`, `provenance.py`, `static.py`'s
  provisional points, which take actions, ingredients and kinds only) or for the fields `refuse` and `weightChange`
  (`static.py`'s `fct_inline`); a slot has no annotation and none of those names, so no check reads it and
  `tools/stdcheck` does not change; D17 stays. The writer is `value_slots` of `core/src/defs.c`, for the entries of
  kind `axis` only (an `enum`'s values take no arguments in any tracked input). The definitions' contexts of every
  input change, and the only `.out` that change are the four that print the definitions. No renderer reads an axis's
  values or members, so `G-REND-TESTS` passes whatever they hold; `render --kind settings` of `samples/menuD` is the
  same before and after, byte for byte.
- P4-1 (found): the parser keeps skipping `kitchen NAME : Options`; the checker of definitions (`kitchen` of
  `core/src/defcheck.c`) gives the same `SYN018` of the row `KITCHEN_OPTIONS` at the word `kitchen` when the type
  extends `Options` (`descends`), where it gave nothing, and the block keeps its meaning of an options block after the
  error, as a removed conversion keeps its step (`removed/conversion`). The row's word and replacement stay, so only
  the first and last cells of the reference's row change. `core/src/parse.c` and `core/src/resolve.c` do not change.
- P4-2 (found): one tracked input wrote an alias of a mixture, against §3: `typeargs/alias-states`, added at P2-1
  (`alias Inner = Mixture<contains Carrot<nosuch: x>>`, an undefined axis inside `contains`). It moves to the food of a
  dish, which the same check of written types reads, so its `NAM001` stays and moves five columns. The checker of
  definitions (`alias_of_mixture` of `core/src/defcheck.c`) gives `SYN018` at each `TypeRef` of the target, alone or a
  candidate of a union, named `Mixture` or `Assembly` (lang items); the alias keeps its meaning after the error. The
  kind `ALIAS` is an enumerator of `core/src/ast.h`; `core/src/parse.c` does not change.
- P5-1 (found): two sentences of `reference/language.md` outside the new section were stale after Phases 2 and 3:
  the table of axes did not list `freeze` among the steps that change `temp` (P2-8), and "Water, oil and absorbed
  foods" named the seasoning of `season` as a consumed parameter (P3-2). Both are fixed with the prose, and the
  section says how a seasoned food counted in `pcs` gets a mass (R1) and that a hold does not chill (R6). The section
  "Dishes" holds four examples that run (`G-DOCS-EXAMPLES`: 41 examples); `reference/ai-guide.md` changes only in its
  quick syntax.

---

## 4. Behaviour

### 4.1 Refresh (R, no output changes) and the tools

- **S1** `core/src/dish.c` does not exist; `core/src/run.c` defines `eval_entry`, `ozni_sema_run` and `ozni_sema_std`
  and has the line `core/src/run.c driver` in `scripts/layers.txt`.
- **S2** No identifier of `core/src`, `cli/src` or `scripts` that `G-DT-ENTRY-NAMES` lists is left
  (`ozni_sema_finish_entry` is the name in `scripts/ledger-functions.txt` and in the fixture of
  `scripts/test-rules-core.sh`).
- **S3** One function, `ozni_sema_check_result`, makes the result check (`TYP019`, `TYP026`), and the recipe's result
  calls it (§3.1 P1-2).
- **S4** Every output of the goldens, the samples and the renderer inputs is the same at the end of Phase 1 as at the
  range start (`G-DT-SAME` with no `Changed output:` line).
- **S5** `scripts/check-layers.py` refuses an exception marked `P4`; `scripts/layer-exceptions.txt` names `P5` only,
  and every case of `scripts/test-check-layers.sh` that expects an exception to be accepted names `P5`.
- **S6** No line of `scripts/unread-fields.txt` names plan 4, and the two lines of `refuse` give the reason of D15
  (`G-CORE-UNREAD-FIELDS` passes).

### 4.2 The declaration `dish`

- **S7** `dish NAME { … }` at the top of a file declares a dish, and the 98 inputs that name a recipe, a value or a
  parameter `dish` keep their outputs.
- **S8** The fields of a dish are `food`, `liquid`, `concentration`, `serve` and `meta`, with `check` lines; another
  field is `NAM023`.
- **S9** A dish without fields holds for any result.
- **S10** A dish whose name another definition of its scope takes is `NAM004`.
- **S11** A dish name written as a parameter's type, in a requirement or in a `buy` is `TYP029`.
- **S12** `check --emit definitions` lists a dish as an entry of kind `dish` whose members are its fields and checks,
  and the JSON validates against `schemas/result.schema.json`.
- **S13** A recipe `-> NAME` whose result is not of the dish's `food` gives `TYP019` at `NAME`.
- **S14** A `contains` of `food` that does not hold gives `TYP026`, the code an inline result type gives for it
  (probe `p4now/09bx` and `p4now/t11` in a dish).
- **S15** Two recipes that name one dish are each judged by their own result: one passes, the other gives `TYP019`.
- **S16** The dish is judged at each `make` with its arguments: a `make r(servings: 4)` and a `make r` of one recipe
  are both judged.
- **S17** `food:` naming an undefined type is `NAM001`, and a state that is not a value of its axis is `TYP013`, by the
  check of written types (S82).

### 4.3 Liquids

- **S18** A value of a dish with `liquid: true` plated on a vessel that is not `HoldsLiquid` gives `TYP014` with the
  value and the vessel (probe 13a's cabbage soup in a dish).
- **S19** The same plate gives the same `TYP014` with `--estimates off`.
- **S20** The same value plated on a `SoupBowl` gives nothing.
- **S21** A dish without `liquid`, or with `liquid: false`, gives no `TYP014` for a mixture, and the onion soup keeps
  its `EST002` from the estimates.
- **S22** A value of a dish with `liquid: true` on a flat plate gives no `EST002` beside its `TYP014`.
- **S23** A value of a dish with `liquid: true` plated on a property `vesselOrder(dryOnly: true)` gives `TYP014`, as a
  single liquid food does.
- **S24** A single `Liquid` food whose `form` is `foam` is not a liquid: whipped cream, bought or whipped, on a flat
  plate gives nothing (`state/whipped-plate`).
- **S25** A single `Liquid` food at `temp: frozen` on a flat plate gives nothing.
- **S26** A single `Liquid` food of another state still gives `TYP014`: boiled water on a flat plate (probe
  `p4now/t2`).

### 4.4 Concentration

- **S27** `concentration { TYPE: RANGE }` accepts a key that is an ingredient, an alias or a trait and a
  `Dimensionless` range; an undefined key is `NAM001`, a key of another kind `TYP029`, a range of another dimension
  `TYP001` (`g`, `ml`, `pcs`), and a number or a range of numbers without `%` `TYP015` (S109).
- **S28** The share of a key is the mass of the leaves it matches over the mass of the result: 3 g of salt with 400 ml
  of water and an onion (probe 12a's `right`) is about `0.459..0.544 %` (`3 / (3 + 649.988)` to `3 / (3 + 548.26)`).
- **S29** A share disjoint from the written range gives `TYP041` (error) at the recipe's `-> NAME` with the recipe, the
  key, the range and the share: 300 g of salt (probe 12a's `salty`) against `Salt: 0.6..1.2 %`.
- **S30** A share that overlaps the written range in part gives `TYP041` as an info, and as a warning with `--strict`.
- **S31** A share inside the written range gives nothing: 3 g of salt against `Salt: 0.4..1.2 %`; a share whose ends
  equal the range's gives nothing.
- **S32** The bounds come from the two masses, not from dividing two intervals: `2..4 g` of salt in the soup of S28 is
  `0.307..0.724 %` and gives `TYP041` (error) against `Salt: 0.725..1.2 %`, where the quotient of the intervals
  (`0.306..0.727 %`) would make it a possible violation.
- **S33** A separated medium is not part of the result's mass (water of `boil`), and an absorbed food is (water of
  `cookRice`).
- **S34** A leaf whose mass is unknown gives `ASM012` naming the leaf and the recipe, and the key is not judged.
- **S35** A trait key counts every leaf that has the trait: `Seasoning: …` counts salt and miso.
- **S36** After Phase 3, `season(x, with: s)` gives `x` with the amount of `x` plus that of `s` by mass: 200 g of
  cabbage and 3 g of salt give `203 g` (probe `p4now/t6`).
- **S37** The salt of a seasoned food counts in its dish's concentration.
- **S38** A food counted in `pcs` without `unitWeight` and seasoned gives `TYP002` naming the seasoned food, as an
  absorbing step does (plan 3's S56); one with `unitWeight` gets a range of mass (probe `audit6/pcs`). The seasoning's
  side is summed the same way: a seasoning written by volume without a `density` (`salt: 1 tsp`, `miso: 20 ml`) or
  in `pcs` without a `unitWeight` gives `TYP002` naming the seasoning, as a food of a mixing step does (found at
  P5-3).

### 4.5 The serving temperature

- **S39** `serve: chilled` and `serve: frozen` are accepted; `serve: hot`, `warm` or another word is `TYP013` with
  `ServeTemp`.
- **S40** A plated value of a dish with `serve: chilled` with a leaf above `chilled` gives `TYP042` (error) at the
  plate with the value, `chilled` and the leaf's `temp` (probe 11a's tomato salad, never chilled).
- **S41** A plated value whose leaves are all `chilled` or `frozen` (after `chill`, or by their initial value) gives no
  `TYP042`.
- **S42** `serve: frozen` gives `TYP042` for a chilled leaf.
- **S43** A plate held in a fridge does not chill its food: the salad of S40 plated `@chilled` still gives `TYP042`.
- **S44** A plate of a value of a dish with `serve: chilled` waits in a `Chilling` unit as `@chilled` does: with `-k
  home` and a one-unit fridge, two such plates give `SCH005` (probe 11a's form without `@chilled`).
- **S45** `@frozen` on a plate of a value of a dish with `serve: chilled` is `TYP042` at the annotation; `@chilled`
  there adds nothing. With `serve: frozen`, `@chilled` is `TYP042` and `@frozen` adds nothing, and the plate waits in
  a `Freezing` unit (found at P5-3).
- **S46** `@chilled` on a plate of a value of no dish keeps its meaning: probe 11a's hot soup plated `@chilled`
  passes, as at the range start.

### 4.6 Checks

- **S47** `check CODE name: CONDITION else LEVEL` in a dish is accepted, and the definitions list it.
- **S48** A dish's check reads `servings`, `mass`, `volume` and `mass(TYPE)`, the last three per serving: `mass <=
  400 g` holds for a soup of 2 servings and 700 g in all.
- **S49** A dish's check that reads another name (`cooks`, `kitchen.floor.capacity`) is `TYP037`, and the check does
  not run.
- **S50** A dish's check that does not hold reports its own code and name at the recipe's `-> NAME`, an error without
  `else` and a warning with `else warn`, one line however many `make`s fail it.
- **S51** A dish's check without a code is `TYP036`; a code outside 900–999 is `PKG013`; a code used twice is
  `PKG014`.
- **S52** The name of a dish's check selects it in `allow`, `warn` and `deny`.
- **S53** A `check` with a code in a type that is not `Options` and does not extend it is `TYP037` at the check
  (`defs/check-no-code`'s `smallCrew`, probe `p4now/t5`), and one without a code there keeps `TYP036` alone
  (`bigCrew`).
- **S54** A dish's check that reads `volume` of a value with a leaf of unknown volume gives `ASM011`, and the check does
  not run.

### 4.7 Options, picks and the definitions

- **S55** `options NAME : TYPE { … }` with `TYPE` extending `Options` is an options block of that type: its fields are
  checked against `TYPE`, and its checks run with `--options NAME` (probe 14c gives no `SYN003`).
- **S56** `options NAME : TYPE` with a `TYPE` that is not `Options` and does not extend it is `TYP015`.
- **S57** `options NAME { … }` without a type keeps its outputs.
- **S58** The states written in a `buy` of a body are checked: `buy Carrot<form: pieces(wat, 3 kg), nosuch: x>` gives
  `NAM001` for `wat` and `nosuch` and `TYP001` for `3 kg`.
- **S59** Valid states of a `buy` keep their effect: `buy Carrot<form: pieces(dice, 10 mm), surface lacks soil>` is a
  diced carrot without soil (no `SAF007`).
- **S60** A pick that names a menu, a vessel, a kind, a trait or a dish is `TYP013` with `Pick` and the name.
- **S61** A pick that names an undefined name stays `NAM001`.
- **S62** A pick that names a recipe or a bought food not offered by the menu stays `TYP031` (`picks: [Onion]`, probe
  14b).
- **S63** The std has no `trait Dish`, `type Diner` declares `picks: [Pick] = []`, and
  `spec/coverage/concept-lists.yaml` lists no `Dish` (`G-STD-LISTS`).
- **S64** No tracked input writes `kitchen NAME : TYPE` with a type of options but `removed/word-kitchen-options` and
  the removed goldens of Phase 4, and the moved goldens keep their outputs but their `debug ast` contexts.
- **S65** The definitions list, in the entry of `form`, `surface` and `hydration`, a section for `pieces` (`style:
  CutStyle`, `size: Length`), `coated` (`with: Food`) and `soaked` (`time: Time`), and the JSON validates against the
  schema.
- **S66** The strings of `values` stay bare: `G-STD-STATIC` and `G-STD-LISTS` pass, and `render --kind settings` is
  unchanged.

### 4.8 Removal

- **S67** `kitchen NAME : TYPE` with `TYPE` extending `Options` is `SYN018` naming `options`.
- **S68** `kitchen NAME { … }` and `kitchen NAME : Kitchen { … }` keep their meaning.
- **S69** `alias NAME = Mixture<…>` and `alias NAME = Assembly<…>` are `SYN018` naming `dish`.
- **S70** An alias of one food with states or parts, and one of candidates, keep working (`CookedRice`, `Komagire`,
  `decl/alias`).
- **S71** No tracked `.ozen` file outside `tests/golden/removed` and `tests/golden/silent` gives `SYN018`
  (`G-CORE-CURRENT-SYNTAX`).

### 4.9 Documents and lists

- **S72** `reference/language.md` describes `dish` (`food`, `liquid`, `concentration`, `serve`, `check`), typed
  options, `picks` and `alias`, and its examples run (`G-DOCS-EXAMPLES`).
- **S73** `reference/diagnostics.md` describes `TYP041`, `ASM012` and `TYP042`, and `reference/std.md` gives
  `freeze` (it prints no `absorbs:`, so `season`'s entry stays), as `tools/refgen/refgen.py` writes them (`G-DOCS-REFERENCE`).
- **S74** `core/src/diag_codes.def` holds the three rows of D18, `core/tests/diag-names.txt` their names,
  `phrases/en.ftl` and `ja.ftl` a message for each, and `renderers/lib/names.mjs` their argument kinds.
- **S75** `reference/estimates.md` no longer says that a dish cannot be declared liquid, and `docs/concept.md` writes
  no `picks: [Dish]` and no "`Dish` is a trait".
- **S76** `core/README.md` names `run.c` in the driver layer and not `dish.c`.

### 4.10 Boundaries

- **S77** `schemas/`, `bindings/`, `VERSION`, `stdlib/package.ozen` and `estimates/` do not change in the range.
- **S78** Every output that differs between the range start (on its inputs) and `HEAD` (on its inputs), over the
  goldens, the samples and the renderer inputs, is a `- Changed output:` line of §9, and every such line differs
  (`G-DT-SAME`).
- **S79** `build` of `samples/T1` and `check` of the golden input C2 timed take at most 1.5 times as long at `HEAD` as
  at the range start (`G-DT-TIME`).
- **S80** The estimates change only `ASM010`, the codes of `EST` and the times (`G-API-ESTIMATES-LAYER`): `TYP014`,
  `TYP041` and `TYP042` of a dish are the same with `--estimates off`.
- **S81** `TYP041`, `TYP042` and a dish's check are the same whatever `--emit` asks (`G-API-EMIT-SAME`) and whatever
  `--format` asks (`G-API-FORMATS`).

### 4.11 Found by the audit of the first draft

- **S82** An alias whose target writes a name that is no axis of the food is `NAM001`, and one that writes a value
  not of its axis is `TYP013` (`alias C = Carrot<nosuch: x>`, `Carrot<form: nosuch>`, probe `audit6/al`).
- **S83** A result type `-> Carrot<form: nosuch>` gives `TYP013` at `nosuch` and no `TYP019`.
- **S84** A food parameter of a user's action that names neither `separates` nor `absorbs` is consumed and adds no
  mass (`actiondef/consumed-param`, rewritten with an action of its own).
- **S85** A dish declared in another module is used after `import` as a dish of the file is, and a `local dish` used
  from another module is `NAM001`.
- **S86** A bundle of a package with a dish gives the diagnostics of the package itself, the dish's `liquid`,
  `concentration`, `serve` and `check` included. The code of a user's check is printed `book:OZN901` when the package
  is checked and `OZN901` when the bundle file is, since the bundle's modules are its own (found at P5-3).
- **S87** A recipe run as the entry (`check`, `build`) with a result type naming a dish is judged with its own
  servings.
- **S88** An action whose output `->` names a dish is `TYP029`.
- **S89** `liquid: false` does not remove a single liquid food's `TYP014`: a dish with `liquid: false` whose value is
  boiled water on a flat plate gives `TYP014`.
- **S90** `@keepWarm` on a plate of a value of a dish with `serve:` is `TYP042` at the annotation, and `@piping` there
  gives nothing.
- **S91** A concentration key that is an alias counts the leaves its type matches: `CookedRice` counts cooked rice
  and not raw rice, a candidate alias counts each candidate.
- **S92** `freeze(x, time)` gives `x<temp: frozen>`, uses a `Freezing` unit, and gives no `TYP039` beside `chill`
  (`debug std-check`).
- **S93** A leaf without the axis `temp` and a `Seasoning` leaf are not judged by `serve:`: a chilled salad salted
  or dressed after chilling gives no `TYP042`, and cornflakes mixed in after chilling do. The std's `Seasoning`s are
  nine (`Miso`, `Dashi`, `Salt`, `Pepper`, `Oil`, `CurryRoux`, `WorcesterSauce`, `Dressing`, `Sugar`), so 400 ml of
  dashi and oil added after `chill` give no `TYP042` either (found at P5-3; §8).
- **S94** A check in a type whose name is reserved (`NAM024`) gives no `TYP037`.
- **S95** A dish's check that reads `mass` of a value with a leaf of unknown mass gives `ASM012`, and the check does
  not run.
- **S96** A dish's check that reads `servings`, `mass`, `volume` or `mass(TYPE)` of a recipe whose servings are not
  known gives `TYP020` at the recipe's `-> NAME`, and the check does not run (found at P2-9).
- **S97** The `TYPE` of `mass(TYPE)` in a dish's check is a key of `concentration`: undefined, `NAM001`; of another
  kind, `TYP029`; and the check does not run (found at P2-9).

### 4.13 Found by the audit of the coverage (P5-3)

- **S98** The names the core takes from the std for this plan are reserved: a user's `type Pick`, `enum ServeTemp`
  or `trait Seasoning` is `NAM024`.
- **S99** A step written in the menu after `make` (`make r |> rest(1 min)`) keeps the value a value of the dish, so
  its plate is judged by the dish (`TYP014`); a value combined with another food in the menu is a new food of no
  dish, so its plate is not judged by `serve:` (cornflakes on a chilled salad give no `TYP042` there).
- **S100** A sample declares dishes, and the renderers' gate renders a dish's diagnostic with its real arguments in
  ja and en (`samples/dishLunch`: `TYP041` as a possible violation).
- **S101** `TYP042`'s last argument is `food` for a food above the dish's temperature and `annotation` for an
  annotation of the plate that asks for another hold, and the message of each case says which is wrong, in ja and
  en.
- **S102** A dish's `liquid` takes a `Bool` (`liquid: 1` and `liquid: yes` are `TYP015`), and a range of
  `concentration` is closed (`Salt: 0.5 %..` is `TYP015`).
- **S103** A dish named inside a dish, as another dish's `food`, as a key of `concentration` or in `mass(TYPE)`, is
  `TYP029`; a dish in a tuple result is judged at the `make` as a single result is.
- **S104** `freeze` of a food without the axis `temp` is `TYP027`, `freeze(x, 0 s)` is `TYP012`, and a kitchen
  without a `Freezing` unit is `KIT002`.
- **S105** A pick may name an alias of a bought food: `picks: [CookedRice]` matches a bought `CookedRice`.
- **S106** A `local dish` is not listed in the definitions.
- **S107** A dish named like an ingredient of the std (`dish Onion`) overrides it (`NAM006`), and the ingredient
  named after it in the same file then names the dish (`TYP029`).
- **S108** A recipe run as the entry is not plated, so neither `serve:` nor `liquid: true` of its dish is judged.
- **S109** A key of `concentration` whose value is a number or a range of numbers without `%` (`Salt: 0.02..0.03`,
  `Seasoning: 2..3`, `Miso: 1`) is `TYP015` (`Quantity`, `Number`) and is not judged; before P5-3 a range of numbers
  was accepted and never judged, and a single number was judged as a ratio. A range in another unit keeps its
  `TYP001` and is not judged either.
- **S110** `TYP041`'s last argument is `definite` for a share apart from the written range and `possible` for one
  that overlaps it in part, and the message of a possible violation says that the share may fall outside the range,
  in ja and en; a definite one keeps its message.
- **S111** A key that matches no leaf of the value is a share of `0 %`, which is `TYP041` (error) for a range above
  zero.
- **S112** A value whose result fails the dish's `food` is still judged by `concentration` and by the dish's checks,
  and the lines at the recipe's `-> NAME` come in the order of their codes (`ASM012`, the check's code, `TYP019`,
  `TYP026`, `TYP041`).

### 4.12 The changed outputs (predicted; §9 holds the lines)

| Golden or context | Change | Phase | S items |
| --- | --- | --- | --- |
| goldens whose alias or result type writes a name that is no axis or a value not of its axis (counted at P2-1) | `NAM001` or `TYP013`; a result type loses its `TYP019` | 2 | S82, S83 |
| `<global> \| debug.fields` | the rows of the owner `dish` | 2 | S8 |
| every context of the definitions' paths (`check.emit-definitions`, `check.emit-all`, the masks, `debug.definitions`, `render`), `check.emit-signatures` and `<global> \| debug.embedded-std` | the registry gains `TYP041`, `ASM012` and `TYP042`; the std gains `enum ServeTemp` and `freeze` (Phase 2), then `type Pick` and `season`'s `absorbs`, and loses `trait Dish`; the axes list the sections of their values with arguments (Phase 3) | 2–3 | S39, S63, S65, S74, S92 |
| `defs/check-no-code` | `TYP037` for `smallCrew`, beside `TYP036` for `bigCrew` | 2 | S53 |
| the goldens that declare an action `freeze` of their own (`bounds/temperature-negative`, `state/level-axis`, `state/level-compare`, `state/level-effect-lower`, `until/level-axis`; found at P2-8) | `NAM006` (`localOverride`) of the std's `freeze` | 2 | S92 |
| new goldens of Phase 2 under `tests/golden/dish/`, `config/`, `menus/`, `typeargs/` and `actions/` | one or more per form | 2 | S7–S23, S27–S35, S39–S59, S82–S95 |
| `state/whipped-plate` and any plate of a foam or a frozen liquid | no `TYP014` | 3 | S24, S25 |
| the inputs that `season` and print an amount after it (10 goldens and 15 runs of 7 samples at P3-2) and 5 contexts of `renderers/test/inputs/record.ozen` | `debug ir`, `debug steps`, `build` and `--format json --emit ir`: the seasoned food's amount adds the seasoning's mass; no diagnostic changes; no `expect.yaml` changes | 3 | S36 |
| `actiondef/consumed-param` | rewritten with an action of its own; its output keeps the consumed food out of the amount | 3 | S84 |
| goldens whose `picks` name a menu, a vessel, a kind or a trait | none at the range start (§3) | 3 | S60 |
| the 11 goldens written `kitchen NAME : TYPE` with a type of options | the word `options`, same positions; their `debug ast` contexts print an options block | 3 | S64 |
| `removed/*` goldens added for D12 and D14 | `SYN018` with the replacement | 4 | S67, S69 |
| `typeargs/alias-states` (found at P4-2) | its alias of a mixture moves to a dish's `food`: the `NAM001` inside `contains` moves five columns | 4 | S71 |
| new goldens of P5-3 (`dish/reserved-names`, `dish/value-after-menu-step`, `dish/field-values`, `dish/dish-names`, `dish/ingredient-name`, `dish/entry-unplated`, `actions/freeze-misuse`, `people/pick-alias`, `bundle/dish-bundled`) and the sample `dishLunch` | pin what the dish does, found by the audit; a user's `type Pick`, `enum ServeTemp` or `trait Seasoning` is `NAM024` | 5 | S86, S98–S108 |
| the goldens of the dish that P5-3 widens (`dish/serve-leaves`, `dish/modules`, `bundle/dish`, `dish/entry`, `dish/serve-hold`, `dish/serve-annotation`, `dish/made-twice`, `dish/check-levels`, `actions/season-pcs`) | more cases in the same files | 5 | S16, S38, S44, S45, S52, S85–S87, S93 |
| every output that reports `TYP042` | the last argument `food` or `annotation` | 5 | S101 |
| every output that reports `TYP041` | the last argument `definite` or `possible` | 5 | S110 |
| `dish/concentration-unitless` (new) | `TYP015` for a share written without `%` | 5 | S109 |

---

## 5. Goals

`START` is the range start of §9. The commands run from the repository root, by hand, at the tasks and phase gates
of §6. The last run of `G-DT-SAME`, `G-DT-SURFACE` and `G-DT-TIME` is before the commit that moves this file out of
`plans/` (P5-4).

| ID | Command | Passes when |
| --- | --- | --- |
| `G-DT-LINT` | `scripts/goals.sh --lint` | exit 0, no `FAIL` line |
| `G-DT-PUSH` | `scripts/goals.sh --push-local` | `push-local: N goals, N passed, 0 failed, S not run`, and the `not run:` lines are the 11 of §9 |
| `G-DT-CI` | `scripts/check-ci-green.sh --sha "$(git rev-parse HEAD)" --ref refs/heads/main --wait 2400`, then `gh run list --workflow agents.yml --commit "$(git rev-parse HEAD)"` | both report success for the pushed SHA (for a push of `plans/` only, the `agents.yml` run alone) |
| `G-DT-SAME` | the first block below | last line `compare: N contexts, M runs, 0 differ, K allowed, 0 stale` and no `removed` (S4, S78) |
| `G-DT-ENTRY-NAMES` | the second block below (the list as fixed at P1-1, §3.1) | `entry-names: 0` (S1, S2) |
| `G-DT-NO-P4` | `grep -cP '^[a-z]+\t\S+\t\S+\tP4\t' scripts/layer-exceptions.txt; grep -c '"P4"' scripts/check-layers.py` | `0` and `0` (S5) |
| `G-DT-SURFACE` | `git diff --stat START HEAD -- schemas bindings VERSION stdlib/package.ozen estimates` | empty (S77) |
| `G-DT-TIME` | the first block below | `time: ok` (S79): both builds of `samples/T1` exit 0, both checks exit with the same status, and neither is slower than 1.5 times |

```bash
DT=plans/ozen-dish-type.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$DT")
w=$(mktemp -d)
scripts/build-plain.sh "$START" "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null
git worktree add --detach "$w/start" "$START" >/dev/null

# G-DT-SAME (S4, S78): the range start's build on its own inputs, HEAD's build on HEAD's inputs
sed -n 's/^- Changed output: //p' "$DT" > "$w/changed.txt"
python3 -B scripts/compare-outputs.py --base-inputs "$w/start" --changed "$w/changed.txt" \
  "$w/base/ozen" "$w/new/ozen" tests/golden samples renderers/test/inputs | tail -n 1

# G-DT-TIME (S79): 5 runs each of build on samples/T1 and of check on the golden input C2 timed; best time of each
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
# G-DT-ENTRY-NAMES (S1, S2): no driver file named dish.c, no identifier that calls the entry a dish
test ! -e core/src/dish.c && echo "entry-names: $(git grep -nwE \
  'eval_dish|ozni_sema_finish_dish|ozni_sema_schedule_dish|ozni_sema_entry_dishes|ozni_sema_dish_listed|entry_dish|rec_dish|dish_file|dish_node|dish_result|dish_ref|dish_makes|saved_dish|save_dish|restore_dish|in_dish' \
  -- core/src cli/src scripts | wc -l)"
```

### 5.1 Standing goals this plan adds or changes

| Goal | Gate | What it checks after this plan |
| --- | --- | --- |
| `G-CORE-GOLDEN` | `linux` | the goldens of §4.12 and §5.2: S7–S71, S82–S95 through their inputs |
| `G-CORE-GRAMMAR` | `checks` | `core/grammar.ebnf` gives `dish` and the type of `options` (D7, D14) |
| `G-CORE-LAYERS` | `lint` | S1, S5: `core/src/run.c` in the driver layer; `scripts/check-layers.py` and its self-test refuse `P4` |
| `G-CORE-LEDGER` | `lint` | S2: `ozni_sema_finish_entry` named in `scripts/ledger-functions.txt` and defined in `core/src/ledger.c`; the masses and volumes of a dish read through `ozni_sema_to_mass` and `ozni_sema_to_volume` only (D9, D11) |
| `G-CORE-STATE` | `lint` | the result check and the dish's `food` compare through `ozni_sema_matches` and `ozni_sema_contains_ok` (P1-2, P2-3) |
| `G-CORE-UNREAD-FIELDS` | `lint` | S6: the lines of `refuse` give D15's reason; it counts a field read by its literal, so the goldens of the fields, not this goal, show that `serve` and `meta` of a dish are read |
| `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, `G-REND-TESTS` | `lint`, `lint`, `checks` | S74: the three rows appended, each shown by a golden |
| `G-CORE-TABLES` | `lint` | the row `ALIAS_SPEC` of `removed.def` against the table of removed forms of `reference/language.md` (D21) |
| `G-CORE-CURRENT-SYNTAX` | `checks` | S64, S71: the rows of D12 and D14 make every old form in a tracked file fail |
| `G-CORE-UNKNOWNS` | `lint` | S34, S54, S95: a mass or a volume left unknown in a dish is reported (`ASM012`, `ASM011`) |
| `G-CORE-LANG-ITEMS` | `lint` | the lang items of `chilled`, `frozen` and `foam` and the lines of `scripts/lang-items-allow.txt` (D8, D10) |
| `G-API-EMIT-SAME`, `G-API-FORMATS` | `checks` | S81: the dish's diagnostics are the same whatever `--emit` and `--format` ask (`G-API-FORMATS` added at P5-3) |
| `G-REND-OUTPUTS` | `checks` | S100: the sample `dishLunch` renders a dish's diagnostic with real arguments in ja and en, without fallbacks or identifiers |
| `G-API-ESTIMATES-LAYER` | `checks` | S19, S80 |
| `G-API-SCHEMA` | `checks` | S12, S65: the JSON of the definitions, with a dish and the sections of values, validates against the unchanged schema |
| `G-STD-PHRASES` | `checks` | S74, S92: the phrases of the codes and of `freeze` |
| `G-STD-CHECK` | `checks` | the std after `season`'s `absorbs`, `freeze`, `type Pick` and `enum ServeTemp`: no `TYP039`, no `TYP028` |
| `G-STD-STATIC`, `G-STD-LISTS`, `G-VOCAB-CHECK` | `checks` | S63, S66, S92: the values bare, `freeze` listed in `spec/coverage/std-lists.yaml`, no `Dish` in `concept-lists.yaml` |
| `G-SAMPLE-CHECK` | `checks` | the samples that `season` keep the status of their `expect.yaml` |
| `G-DOCS-EXAMPLES`, `G-DOCS-REFERENCE` | `checks` | S72, S73, at each task that changes what they show (D21) |
| `G-DOCS-STRUCTURE` | `lint` | S76: `core/README.md` names `run.c` |
| `G-REPO-SELFTESTS`, `G-REPO-SELFTEST-COVERAGE` | `checks`, `lint` | the case `plan-p4-refused` of the layer check |
| `G-VOCAB-FROZEN` | `lint` | `spec/vocab` and `tools/vocabcheck` unchanged |

A failing test is not weakened; its cause is found, and a disagreement with §4 is fixed in §4 with its reason.

### 5.2 Self-tests and goldens

The goldens of a dish write the dish beside two recipes when the subject is sharing (S15), and run `check` with and
without `--estimates off` (S19, S80) and with `--strict` where a verdict is a possible violation (S30). The goldens of
the hold run `check -k home --emit schedule` and `debug schedule -k home` (S44), so the fridge's units are pinned.

| Test | What it decides | Task |
| --- | --- | --- |
| `G-DT-ENTRY-NAMES`; `G-CORE-LAYERS`; `G-CORE-LEDGER`; `scripts/test-rules-core.sh` (its fixture renamed) | S1, S2 | P1-1 |
| `G-DT-SAME` with no line; `G-CORE-STATE`; the function's places in §3.1 | S3 | P1-2 |
| `scripts/test-check-layers.sh` cases `plan-p4-refused` (new), `exception-plan-p3`, `exception-used`, `exception-stale` (now naming `P5`) | S5 | P1-3 |
| `G-CORE-UNREAD-FIELDS`; `grep -c 'plan 4' scripts/unread-fields.txt` is 0 | S6 | P1-4 |
| goldens `typeargs/alias-states` (probe `audit6/al`), `result/written-states`, `menus/buy-states`, `menus/buy-states-valid` | S58, S59, S82, S83 | P2-1 |
| goldens `dish/decl`, `dish/name-as-word` (a recipe and a `let` named `dish` beside a dish), `dish/unknown-field`, `dish/empty`, `dish/duplicate-name`, `dish/name-out-of-place` (a parameter, an action's output, a `uses` requirement, a `buy`), `dish/definitions` (`--format json --emit definitions`), `dish/modules` (an import, a `local dish`), `bundle/dish` | S7–S12, S85, S86, S88 | P2-2 |
| goldens `dish/food-mismatch`, `dish/food-contains`, `dish/shared`, `dish/made-twice`, `dish/food-undefined`, `dish/entry` (`check`, and `check --entry` with `-s 4`; `build` of every check context is `G-API-EMIT-SAME`'s, since a golden that builds writes `out/`) | S13–S17, S87 | P2-3 |
| goldens `dish/liquid-flat` (with and without `--estimates off`), `dish/liquid-bowl`, `dish/not-liquid`, `dish/liquid-order`, `dish/liquid-false-water` | S18–S23, S80, S89 | P2-4 |
| goldens `dish/concentration-field`, `dish/concentration` (probe 12a's two recipes; `--strict`), `dish/concentration-bounds`, `dish/concentration-media`, `dish/concentration-unknown`, `dish/concentration-trait`, `dish/concentration-alias` | S27–S35, S91 | P2-5 |
| goldens `dish/serve-field`, `dish/serve-chilled`, `dish/serve-frozen`, `dish/serve-held`, `dish/serve-leaves` (a leaf without `temp`, a salt and a dressing added after `chill`, and cornflakes) | S39–S43, S93 | P2-6 |
| goldens `dish/serve-hold` (`-k home`, `--emit schedule`, `debug schedule`), `dish/serve-annotation` (`@frozen`, `@keepWarm`, `@piping`), `serve/chilled-no-dish` (probe 11a) | S44–S46, S90 | P2-7 |
| golden `actions/freeze`; `G-STD-CHECK`; `G-STD-PHRASES`; `G-STD-LISTS` | S92 | P2-8 |
| goldens `dish/check`, `dish/check-names`, `dish/check-report`, `dish/check-codes`, `dish/check-levels`, `dish/check-unknown` (a volume, a mass and a recipe without servings) | S47–S52, S54, S95–S97 | P2-9 |
| golden `defs/check-no-code` (existing, changed); goldens `defs/check-plain-type`, `defs/check-reserved-type` | S53, S94 | P2-10 |
| goldens `config/options-typed`, `config/options-typed-not-options`, `config/options-untyped` (existing form) | S55–S57 | P2-11 |
| golden `state/whipped-plate` (existing, changed); goldens `vessels/frozen-liquid`, `vessels/boiled-water-flat` | S24–S26 | P3-1 |
| goldens `actions/season-absorbs`, `dish/concentration-seasoned`, `actions/season-pcs` (probe `audit6/pcs`), `actiondef/consumed-param` (existing, rewritten) | S36–S38, S84 | P3-2 |
| goldens `people/pick-kind`, `people/pick-undefined`, `people/pick-unoffered` | S60–S62 | P3-3 |
| `G-STD-CHECK`; `G-STD-LISTS`; `grep -c 'trait Dish' stdlib/prelude.ozen` and `grep -c 'id: Dish}' spec/coverage/concept-lists.yaml` are 0 | S63 | P3-4 |
| `G-DT-SAME` (the moved goldens have no line but their `debug ast` contexts); `git grep -nE '^kitchen [A-Za-z]+ *: *[A-Z]' -- '*.ozen' ':!tests/golden/removed'` lists only the blocks of `config/kitchen-annotation`, `defs/kitchen-forms` and `config/kitchen-plain` (added at P4-1) typed with `Kitchen`, `Cleanup`, `Trip`, `Nosuch` or `Onion` | S64 | P3-5 |
| golden `defs/value-slots` (`--format json --emit definitions`); `G-API-SCHEMA`; `G-STD-STATIC`; `G-STD-LISTS`; `G-REND-TESTS` (the settings page) | S65, S66 | P3-6 |
| goldens `removed/kitchen-typed-options`, `config/kitchen-plain` (existing form) | S67, S68 | P4-1 |
| goldens `removed/alias-spec` (a `Mixture`, an `Assembly` and a candidate `Mixture`, beside aliases of a state, a part and candidates), `decl/alias` (existing) | S69, S70 | P4-2 |
| `G-CORE-CURRENT-SYNTAX` | S71 | P4-1, P4-2 |

The goldens that are green when added, because they pin a behaviour the plan keeps (S20's
`liquid-bowl`, S21's `not-liquid`, S26's `boiled-water-flat`, S46's `chilled-no-dish`, S57's `options-untyped`, S59's
`buy-states-valid`, S61's and S62's `pick-undefined` and `pick-unoffered`, S68's `kitchen-plain`, S89's
`liquid-false-water`), get their lines in `scripts/red-first-exceptions.txt`, with their reasons, in a commit after
the one that adds them (D4). S7's `name-as-word` declares a dish beside the recipe and the values named `dish`, so it
is red when added, before the declaration exists, and needs no line.

### 5.3 Coverage

| S | Aspect | Test or goal | Break it by | Task |
| --- | --- | --- | --- | --- |
| S1 | data | `G-DT-ENTRY-NAMES`; `G-CORE-LAYERS` (a file of `core/src` without a line fails) | keep `core/src/dish.c` | P1-1 |
| S2 | data | `G-DT-ENTRY-NAMES`; `G-CORE-LEDGER` (the list names a function `ledger.c` defines) | leave `eval_dish` in `run.c` | P1-1 |
| S3 | path | `G-DT-SAME` with no line; `G-CORE-STATE`; the result check called through the function | call the old code for the result and the function for nothing | P1-2 |
| S4 | path | `G-DT-SAME` with no line at the P1 gate | change the order of `TYP019` and `TYP026` in the function | P1-5 |
| S5 | data | `G-DT-NO-P4`; `test-check-layers.sh` `plan-p4-refused` | keep `P4` in `PLANS` | P1-3 |
| S6 | data | `G-CORE-UNREAD-FIELDS`; the command of §5.2 | leave "plan 4" in a line | P1-4 |
| S7 | not applied | golden `dish/name-as-word` | reserve `dish` in `lex.c` | P2-2 |
| S7 | normal | golden `dish/decl` | parse `dish` only inside a recipe | P2-2 |
| S8 | not applied | golden `dish/unknown-field` (a bare `liquid`, a field `salt`) | accept any field | P2-2 |
| S9 | bounds | golden `dish/empty` | require `food` | P2-2 |
| S10 | not applied | golden `dish/duplicate-name` (a dish named like an ingredient) | register dishes in a scope of their own | P2-2 |
| S11 | not applied | golden `dish/name-out-of-place` (a parameter, a `uses` requirement, a `buy`) | resolve a dish as a food type everywhere | P2-2 |
| S12 | data | golden `dish/definitions`; `G-API-SCHEMA` | leave the dish out of the definitions | P2-2 |
| S13 | normal | golden `dish/food-mismatch` | skip the result check for a dish | P2-3 |
| S14 | normal | golden `dish/food-contains` (and `p4now/t11` inline, same code) | report `TYP019` for `contains` | P2-3 |
| S15 | path | golden `dish/shared` (two recipes, one fails) | judge the first recipe only | P2-3 |
| S16 | path | golden `dish/made-twice` (`make r` and `make r(servings: 4)` with a `food` that reads a value argument; a third `make` that fails with another value, a line of its own, added at P5-3) | judge the dish once per recipe | P2-3, P5-3 |
| S17 | not applied | golden `dish/food-undefined` | skip the check of written types for `food` | P2-3 |
| S18 | normal | golden `dish/liquid-flat` | read `liquid` as false | P2-4 |
| S19 | path | golden `dish/liquid-flat` with `--estimates off` | decide the liquid from the flow request | P2-4 |
| S20 | not applied | golden `dish/liquid-bowl` | report every vessel | P2-4 |
| S21 | not applied | golden `dish/not-liquid` (`liquid: false`, no field; the onion soup's `EST002`) | default `liquid` to true | P2-4 |
| S22 | side effects | golden `dish/liquid-flat` (no `EST002` line) | queue the flow request for every mixture | P2-4 |
| S23 | path | golden `dish/liquid-order` | skip `liquid_order` for a dish | P2-4 |
| S24 | normal | golden `state/whipped-plate` (existing, changed) | keep `Liquid` alone as the test | P3-1 |
| S25 | normal | golden `vessels/frozen-liquid` | read `form` only | P3-1 |
| S26 | not applied | golden `vessels/boiled-water-flat` | treat every food with `temp` as not liquid | P3-1 |
| S27 | not applied | golden `dish/concentration-field` (an undefined key, a vessel, `3 g`); golden `dish/concentration-unitless` (added at P5-3) | accept any key | P2-5, P5-3 |
| S28 | normal | golden `dish/concentration` (the share in the arguments of a possible violation) | divide by the subject's mass | P2-5 |
| S29 | normal | golden `dish/concentration` (`salty`) | report as a warning | P2-5 |
| S30 | bounds | golden `dish/concentration` with and without `--strict` | report a possible violation as definite | P2-5 |
| S31 | bounds | golden `dish/concentration-bounds` (inside; ends equal) | use `<` for `<=` at the ends | P2-5 |
| S32 | bounds | golden `dish/concentration-bounds` (`2..4 g` of salt against `0.725..1.2 %`) | divide the two intervals | P2-5 |
| S33 | side effects | golden `dish/concentration-media` (`boil` with water, `cookRice` with water) | add the separated water | P2-5 |
| S34 | not applied | golden `dish/concentration-unknown` (a leaf in `pcs` without `unitWeight`) | count the unknown leaf as 0 | P2-5 |
| S35 | normal | golden `dish/concentration-trait` | match the type name only | P2-5 |
| S36 | normal | golden `actions/season-absorbs` (probe `p4now/t6`) | keep `season` without `absorbs` | P3-2 |
| S37 | path | golden `dish/concentration-seasoned` | leave the held leaf out of the share | P3-2 |
| S38 | not applied | golden `actions/season-pcs` (with and without `unitWeight`; `salt: 1 tsp` and `miso: 20 ml` as the seasoning, added at P5-3) | sum without converting | P3-2, P5-3 |
| S39 | not applied | golden `dish/serve-field` (`hot`, `warm`, `cold`) | accept every value of `temp` | P2-6 |
| S40 | normal | golden `dish/serve-chilled` (probe 11a's salad) | compare the first leaf only | P2-6 |
| S41 | not applied | golden `dish/serve-chilled` (a chilled salad, an initially chilled milk) | report every plate | P2-6 |
| S42 | bounds | golden `dish/serve-frozen` | compare `frozen` with `<= chilled` | P2-6 |
| S43 | time | golden `dish/serve-held` | let the `@chilled` hold set `temp` | P2-6 |
| S44 | path | golden `dish/serve-hold` (`-k home`, `SCH005`; a dish with `serve: frozen` held in the freezer, added at P5-3) | attach no hold for `serve:` | P2-7, P5-3 |
| S45 | not applied | golden `dish/serve-annotation` (`@chilled` on a dish with `serve: frozen`, added at P5-3) | ignore the annotation | P2-7, P5-3 |
| S46 | not applied | golden `serve/chilled-no-dish` (probe 11a) | check `temp` for every `@chilled` | P2-7 |
| S47 | normal | golden `dish/check` | drop `check` lines in a dish | P2-9 |
| S48 | normal, bounds | golden `dish/check-names` (`mass <= 400 g` with 700 g for 2; `mass(Salt)`; `servings`) | read the whole mass | P2-9 |
| S49 | not applied | golden `dish/check-names` (`cooks`, `kitchen.floor.capacity`) | read options fields in a dish | P2-9 |
| S50 | path | golden `dish/check-report` (two `make`s that fail, `else warn` and none) | report once per `make` at distinct positions | P2-9 |
| S51 | not applied | golden `dish/check-codes` | skip the code rules in a dish | P2-9 |
| S52 | path | golden `dish/check-levels` (`--allow`, `--deny`, `--warn` (added at P5-3), an annotation) | leave the name out of the levels | P2-9, P5-3 |
| S53 | not applied | golden `defs/check-no-code` (existing, changed); golden `defs/check-plain-type` | let a plain type's check pass in silence | P2-10 |
| S54 | not applied | golden `dish/check-unknown` (a volume) | run the check on the known sum | P2-9 |
| S55 | normal, path | golden `config/options-typed` (a field of `TYPE`, its check with `--options`) | parse the type and drop it | P2-11 |
| S56 | not applied | golden `config/options-typed-not-options` | accept any type | P2-11 |
| S57 | not applied | golden `config/options-untyped` | require a type | P2-11 |
| S58 | not applied | golden `menus/buy-states` (probe `p4now/t12`) | skip the check for a `buy` | P2-1 |
| S59 | normal | golden `menus/buy-states-valid` | drop the states of a `buy` | P2-1 |
| S60 | not applied | golden `people/pick-kind` (a menu, a vessel, a kind, a trait, a dish) | accept any definition | P3-3 |
| S61 | not applied | golden `people/pick-undefined` | report `TYP013` for an undefined name | P3-3 |
| S62 | not applied | golden `people/pick-unoffered` (probe 14b's `Onion`) | refuse an ingredient not on the menu as `TYP013` | P3-3 |
| S63 | data | `G-STD-CHECK`; `G-STD-LISTS`; the commands of §5.2; the goldens that print the definitions | keep `trait Dish` | P3-4 |
| S64 | path | `G-DT-SAME`; the command of §5.2 | move one golden to `kitchen` again | P3-5 |
| S65 | data | golden `defs/value-slots`; `G-API-SCHEMA` | write no section for `coated` | P3-6 |
| S66 | data, path | `G-STD-STATIC`; `G-STD-LISTS`; `G-REND-TESTS` (`renderers/test` of the settings page, which passes under the break: no renderer reads an axis's values) | write the slots in the strings of `values` | P3-6 |
| S67 | not applied | golden `removed/kitchen-typed-options` | keep the row for `Options` only | P4-1 |
| S68 | not applied | golden `config/kitchen-plain` | refuse every typed kitchen | P4-1 |
| S69 | not applied | golden `removed/alias-spec` | skip the row for `Assembly` | P4-2 |
| S70 | not applied | golden `removed/alias-spec` (the aliases beside); golden `decl/alias` (existing; its `debug ast` prints no diagnostic of the checker); the std's `CookedRice` and `Komagire` through `G-STD-CHECK` | refuse every alias with states | P4-2 |
| S71 | data | `G-CORE-CURRENT-SYNTAX` | leave one moved input in the old form | P4-1, P4-2 |
| S72 | docs | `G-DOCS-EXAMPLES`; `grep -c '^## Dishes' reference/language.md` is 1 | an example whose output differs | P5-1 |
| S73 | docs | `G-DOCS-REFERENCE` | edit `reference/diagnostics.md` by hand | P2-5, P2-6, P2-8, P3-2 |
| S74 | data | `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, `G-STD-PHRASES`, `G-REND-TESTS` | leave the phrase of `TYP042` out | P2-5, P2-6 |
| S75 | docs | `grep -c 'Until a dish can be declared' reference/estimates.md`, `grep -cE 'picks: +\[Dish\]' docs/concept.md` and `grep -c 'is a trait\*\*: it means' docs/concept.md` are 0 | leave the sentence | P5-2 |
| S76 | docs | `G-DOCS-STRUCTURE`; `grep -c 'run.c' core/README.md` is at least 1 and `grep -c 'dish.c' core/README.md` is 0 | leave `dish.c` in the table | P1-1 |
| S77 | data | `G-DT-SURFACE` | add a key to the schema | P5-4 |
| S78 | path | `G-DT-SAME` at every gate, with `renderers/test/inputs` | change an output without a line | P1-5, P2-12, P3-7, P4-3, P5-4 |
| S79 | time | `G-DT-TIME` at P1-5 and P5-4 | compute the share of every key for every plate twice (this break does not fail it: neither `samples/T1` nor the golden input C2 declares a dish, found at P5-3; its inputs stay, and the time of a dish is left to the CI job's time of R5) | P1-5, P5-4 |
| S80 | path | `G-API-ESTIMATES-LAYER`; golden `dish/liquid-flat` with `--estimates off` | read the flow request for `liquid` | P2-4 |
| S81 | path | `G-API-EMIT-SAME`; `G-API-FORMATS` (text, JSON and SARIF give the same diagnostics, added at P5-3) | report `TYP041` only for `--emit ir` | P2-5, P2-6, P2-9 |
| S82 | not applied | golden `typeargs/alias-states` (probe `audit6/al`) | check the arguments of a value only | P2-1 |
| S83 | not applied | golden `result/written-states` | compare a result type with an unknown value | P2-1 |
| S84 | not applied | golden `actiondef/consumed-param` (rewritten) | absorb every food parameter | P3-2 |
| S85 | path | golden `dish/modules` (an import, a `local dish`; the imported dish's `liquid: true` and a failing check on a flat plate, added at P5-3) | resolve a dish in its own file only | P2-2, P5-3 |
| S86 | path | golden `bundle/dish` (the bundle keeps `liquid`, `concentration`, `serve` and a check); golden `bundle/dish-bundled` (the bundle file with a flat plate: `TYP014`, `TYP042`, `TYP041` and the check without `book:`) | leave the dish out of the bundle | P2-2, P5-3 |
| S87 | path | golden `dish/entry` (`check` of the recipe as the entry, and with `--entry`, with and without `-s 4`, where a check on `servings` warns at 2 and not at 4, added at P5-3); `G-API-EMIT-SAME` (`build`) | judge a dish only at a `make` | P2-3, P5-3 |
| S88 | not applied | golden `dish/name-out-of-place` (an action's output) | accept a dish as an action's output | P2-2 |
| S89 | not applied | golden `dish/liquid-false-water` | let `liquid: false` lower the food's `TYP014` | P2-4 |
| S90 | not applied | golden `dish/serve-annotation` (`@keepWarm`, `@piping`) | compare the time windows | P2-7 |
| S91 | normal | golden `dish/concentration-alias` (`CookedRice` and raw rice; `Meats`) | match an alias by its ingredient only | P2-5 |
| S92 | normal, data | golden `actions/freeze`; `G-STD-CHECK`; `G-STD-PHRASES`; `G-STD-LISTS` | give `freeze` `chill`'s effect | P2-8 |
| S93 | not applied | golden `dish/serve-leaves` (salt, a dressing, and 400 ml of dashi with oil, added at P5-3) | judge the seasonings | P2-6, P5-3 |
| S94 | not applied | golden `defs/check-reserved-type` | judge the checks of a reserved type | P2-10 |
| S95 | not applied | golden `dish/check-unknown` (a mass) | run the check on the known sum | P2-9 |
| S96 | not applied | golden `dish/check-unknown` (a recipe without servings) | read the whole amount when the servings are not known | P2-9 |
| S97 | not applied | golden `dish/check-names` (`mass(Nosuch)`, `mass(SoupBowl)`) | leave the key unresolved | P2-9 |
| S98 | not applied | golden `dish/reserved-names` | reserve no lang item of a type, an enum or a trait | P5-3 |
| S99 | path | golden `dish/value-after-menu-step` | follow a value of a dish through `combine` | P5-3 |
| S100 | docs, path | `G-REND-OUTPUTS` with the sample `dishLunch`; `G-SAMPLE-CHECK` (its `expect.yaml`) | drop a phrase of the sample's names | P5-3 |
| S101 | normal | `renderers/test/dt-serve-text.test.mjs` (both cases in ja and en); the goldens that report `TYP042` (the last argument) | give an annotation the argument `food` | P5-3 |
| S102 | not applied | golden `dish/field-values` | accept any value of `liquid` | P5-3 |
| S103 | not applied, path | golden `dish/dish-names` | resolve a dish as a food in a dish | P5-3 |
| S104 | not applied | golden `actions/freeze-misuse` (with and without a kitchen) | give `freeze` no `uses Freezing` | P5-3 |
| S105 | normal | golden `people/pick-alias` | match a pick against the ingredient's name only | P5-3 |
| S106 | data | golden `dish/definitions` (its `local dish Hidden` is not in the output) | list the local dishes | P2-2, P5-3 |
| S107 | not applied | golden `dish/ingredient-name` | register a dish in a scope of its own | P5-3 |
| S108 | not applied | golden `dish/entry-unplated` (`check`, and `--entry` of each recipe) | judge the entry's result as a plate | P5-3 |
| S109 | not applied | golden `dish/concentration-unitless` (two ranges and a number without `%`; ranges in `g`, `ml` and `pcs`) | accept a number as `Dimensionless` | P5-3 |
| S110 | normal | `renderers/test/dt-concentration-text.test.mjs` (both cases in ja and en); the goldens that report `TYP041` (the last argument); the sample `dishLunch` (`possible`) | give a possible violation the argument `definite` | P5-3 |
| S111 | bounds | golden `dish/decl` (no salt against `Salt: 0.6..1.2 %`); golden `dish/dish-names` | skip a key that matches no leaf | P2-5, P5-3 |
| S112 | path | golden `dish/dish-names` (a make that fails `food`, its `concentration` and its check at one position) | stop judging a dish after `TYP019` | P5-3 |

Coverage checks (run after P0 and at P5-3; the output is empty and 0):

```bash
diff <(sed -n '/^## 4\./,/^## 5\./p' plans/ozen-dish-type.md | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' plans/ozen-dish-type.md | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)
sed -n '/^## 8\./,/^## 9\./p' plans/ozen-dish-type.md | grep '^- ' | grep -vc 'Reason a command cannot decide:'
```

The audit of the first draft (2026-12-14, a subagent that read §1, §4, §8, the lists and the code, with probes in
`audit6/`; 28 findings; 27 taken, 1 answered):

- Taken, by the decision of the campaign: the slots in the strings of `values` would fail `G-STD-STATIC` and
  `G-STD-LISTS` (1): D17 writes them as sections of the axis's members, S65, S66. `trait Dish` in
  `concept-lists.yaml` (2): D13, S63, P3-4. The moved blocks are 11 goldens and 2 examples, and two goldens type a
  `kitchen` with other types (3): D14, D20, S64, P3-5. An alias does not check the names of axes and values (4): D16,
  S82, S83, P2-1, §4.12. Leaves without `temp`, a dressing after chilling, no action that freezes (5): D10, S92, S93,
  P2-8, §8. `ASM011` does not fit a mass (6): `ASM012`, D18. `core/grammar.ebnf` (7): D7, D14, §5.1. The cases of
  `test-check-layers.sh` that write `P4` (8): D19, S5. `plan_out.c`, the fixture of `test-rules-core.sh` and the
  entry's names (9): D6, `G-DT-ENTRY-NAMES`.
- Taken: `G-CORE-STATE` and `G-CORE-LEDGER` in the done conditions of P1-2, P2-3, P2-5, P2-9 (10). The lang items of
  `chilled`, `frozen` and `foam` and `scripts/lang-items-allow.txt` in P2-6 and P3-1 (11). `G-CORE-TABLES` does not
  read `fields.def` and `G-CORE-UNREAD-FIELDS` reads literals (12): §5.1 says what each shows. S32's example with a
  point of salt (13): `2..4 g`. `TYP002` for a seasoned food in `pcs` and the ranges from `unitWeight` (14): S38, D9.
  `actiondef/consumed-param` loses its subject (15): S84, P3-2. The exceptions of goldens green at their addition, in
  a later commit (16): D4, §5.2. The rows of §4.12 (`debug.embedded-std`, the bundle of `crew`; `season` changes no
  diagnostic and 24 inputs; R1 has no tracked case and stays a risk for users' inputs) (17): §3,
  §4.12, R1. `G-DT-SAME` over `renderers/test/inputs` (18): D3,
  S78. `docs/concept.md:790`–`:817` (19): S75, P5-2. `TYP015` for a type that is not of options (20): D14, S56. One
  report per position (21): D11, S50. `TYP036` beside `TYP037` and the reserved type (22): D11, S53, S94. The reused
  codes (24): D18. The aspects of modules, bundles, the entry, an action's output, `liquid: false`, `@keepWarm` and
  alias keys (25): S85–S91. The questions of §3.1 that commands decide (26): written in §3, removed from §3.1. The
  second item of §8, which a command decides, and the preference of a dressing after chilling (27): §8. The counts of
  `TYP014` and of `reference/std.md` (28): §3, S73.
- Answered: the definitions of a `type` print `members: []` without fields or checks (23) — a dish lists its fields
  and checks (S12, S47), and the output of a type's entry is a form of the definitions that plan 6 takes with the
  rest (D5, §1, out of scope); no gate of this plan reads a type's members.

The audit of the coverage (P5-3, 2026-12-14, a subagent that read §1, §4, §8, the registered lists and the tests
written, with probes in a scratch folder; 23 findings, each decided by recommendation in the campaign; 20 added to
the table, 3 not added):

- H1, a seasoning added after chilling is never judged, 400 ml of dashi and oil included: added; the judgement is
  kept and the nine `Seasoning`s of the std are written in S93 and §8 (golden `dish/serve-leaves`).
- H2, a seasoning written by volume or count gives `TYP002`: added; the behaviour is kept, as a mixing step's, and
  D9, S38, R1 and the reference say so (golden `actions/season-pcs`).
- M1, the std's new names `Pick`, `ServeTemp` and `Seasoning` are reserved for users: added (S98, golden
  `dish/reserved-names`; §4.12, §8, R8).
- M2, a value of a dish after a step in the menu: added; the output is pinned as it is (S99, golden
  `dish/value-after-menu-step`).
- M3, no sample declares a dish, so the renderers' gate never renders a dish's diagnostic: added (S100, the sample
  `dishLunch`); the inputs of `G-DT-TIME` stay, and its row says its break does not fail it (S79).
- M4, the message of `TYP042` for an annotation reads as if the food were wrong, and its Japanese text is broken:
  added; a last argument `food` or `annotation` selects the text, no code is added (S101, D18,
  `renderers/test/dt-serve-text.test.mjs`).
- M5, the fields of a dish across modules and through a bundle are not judged by a test: added (S85, S86, goldens
  `dish/modules`, `bundle/dish`, `bundle/dish-bundled`); the prefix `book:` of a check's code differs between the
  package and the bundle, written in S86.
- M6, no test shows that the entry's servings reach a dish's check: added (S87, golden `dish/entry`).
- M7, a field written twice in a dish uses the first: not added; it is the language's behaviour in every
  declaration (an options block's field written twice too), handed to plan 6.
- L1, the hold and the annotations of a frozen dish: added (S44, S45, goldens `dish/serve-hold`,
  `dish/serve-annotation`).
- L2, "one report per position and code" is wrong, since the arguments count too: added; §3 and D11 say "per
  position, code and arguments" (S16, golden `dish/made-twice`).
- L3, the diagnostics given together at one position and the judging that goes on after a failed `food`: added
  (S112, golden `dish/dish-names`); the values a dish's fields take are added beside it (S102, golden
  `dish/field-values`).
- L4, a key that matches no leaf is a share of `0 %` and `TYP041`: added (S111, goldens `dish/decl` and
  `dish/dish-names`); a dish named inside a dish or in a tuple result is added beside it (S103).

After the audit, two defects it led to were fixed (decided by recommendation in the campaign, 2026-12-14): a share of
`concentration` written without `%` was accepted and never judged, and is `TYP015` (S109); the message of a possible
violation of `TYP041` read as a definite one, and the last argument `possible` selects a message of its own
(S110).
- L5, `--warn` of a dish's check: added (S52, golden `dish/check-levels`).
- L6, the misuses of `freeze`: added (S104, golden `actions/freeze-misuse`).
- L7, a pick that names an alias: added (S105, golden `people/pick-alias`).
- L8, a `local dish` in the definitions: added (S106); the existing golden `dish/definitions` already pins it.
- L9, the std has no Japanese or English word for a trait, so a trait's name is shown as written: not added; handed
  to plan 6's review of how the output reads.
- L10, §5.2's expectation of S64 missed `config/kitchen-plain`: fixed in §5.2.
- L11, `G-API-FORMATS` is a path of the dish's diagnostics that §5.1 and the table did not name: added (S81, §5.1).
- L12, a dish named like an ingredient of the std: added; the output is pinned as it is (S107, golden
  `dish/ingredient-name`).
- L13, an entry without a plate judges neither `serve:` nor `liquid:`: added; the output is pinned as it is (S108,
  golden `dish/entry-unplated`).
- L14, a word of the frozen vocabulary: not added; `scripts/vocab-frozen.txt` freezes it (`G-VOCAB-FROZEN`).

---

## 6. Phases and tasks

Each phase gate runs `G-DT-PUSH`, `G-DT-SAME`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads `G-DT-CI` before
the next phase. Reports name each platform: "Linux: goals pass. macOS, iOS, Android, WebAssembly: in CI". A test's
mutation check (§5.3, "Break it by") is part of each task's done condition: the break makes the test fail and the
undo makes it pass, recorded as a self-test case or one line of the commit message. A task that changes outputs
writes their `- Changed output:` lines in §9 before its phase gate, and regenerates the documents of D21 in the same
task (`python3 -B tools/refgen/refgen.py`, then `G-DOCS-REFERENCE`). A task that adds a code appends its row, its
name, its phrases and its argument kinds in one commit with the code that reports it (`G-CORE-DIAG-REGISTRY` wants
each registered code shown by a golden).

### Phase 0 — start

| ID | Task | Done when |
| --- | --- | --- |
| P0-1 | Commit this file and the overview item (``- `plans/ozen-dish-type.md`: the dish type (plan 4); goals `G-DT-*`. In progress.``, generated files included); record the range start and the 11 not-run goals in §9 | the range start equals `git rev-parse HEAD~1` at that commit; `grep -c 'ozen-dish-type.md' .rulesync/rules/overview.md` is 1; `G-DT-LINT` |
| P0-2 | Phase gate (push of the start) | `G-DT-CI` |

### Phase 1 — R: names, one result check, the mark and the lines (no output change)

| ID | Task | Done when |
| --- | --- | --- |
| P1-1 | `core/src/dish.c` becomes `core/src/run.c`; the identifiers that name the entry a dish become `entry` names, the list fixed in §3.1; `scripts/layers.txt`, `scripts/unknown-exceptions.txt`, `scripts/ledger-functions.txt`, the fixture of `scripts/test-rules-core.sh` and `core/README.md`'s table of layers follow (D6, S1, S2, S76) | `G-DT-ENTRY-NAMES`; `G-CORE-LAYERS`; `G-CORE-LEDGER`; `G-DOCS-STRUCTURE`; S76's command; `scripts/test-rules-core.sh`; `scripts/run-unit.sh`; `G-DT-SAME` with no line |
| P1-2 | One function, `ozni_sema_check_result`, makes the result check (`TYP019`, `TYP026`); the recipe's result calls it; where it was made recorded in §3.1 (D7, S3) | `git grep -n 'ozni_sema_check_result(' -- core/src` shows its definition and at least one call; `G-CORE-STATE`; `G-DT-SAME` with no line |
| P1-3 | `P4` leaves `PLANS`, the comment of `scripts/layer-exceptions.txt` and the cases of `scripts/test-check-layers.sh`; the case `plan-p4-refused` first (D19, S5) | its case fails at the parent and passes; `G-DT-NO-P4`; `G-CORE-LAYERS`; `G-REPO-SELFTESTS` |
| P1-4 | The lines of `refuse` in `scripts/unread-fields.txt` give D15's reason (D15, S6) | `G-CORE-UNREAD-FIELDS`; the command of §5.2 |
| P1-5 | Phase gate | `G-DT-PUSH`, `G-DT-SAME` with no line, `G-DT-TIME`, `G-DT-CI` |

### Phase 2 — A: the dish and the forms beside the old

| ID | Task | Done when |
| --- | --- | --- |
| P2-1 | One function checks the states of a written type (an alias, a result type, a `buy`): `NAM001`, `TYP013`; a result type with such an error is not compared (D16, S58, S59, S82, S83) | its goldens; `G-CORE-STATE`; the count in §3.1; the lines in §9 |
| P2-2 | The declaration `dish` (parsed as a context word, resolved after `->`, `NAM004`, `TYP029` elsewhere, visible as a type across modules and bundles, listed in the definitions with its fields and checks); the rows of `fields.def` (owner `dish`); `core/grammar.ebnf` (D6, D7, S7–S12, S85, S86, S88) | its goldens; `G-CORE-GRAMMAR`; `G-API-SCHEMA`; `G-CORE-UNREAD-FIELDS` (the fields not read yet are lines of `scripts/unread-fields.txt` naming their task, removed by it); the line in §9 |
| P2-3 | `food` checked by `ozni_sema_check_result` after P2-1's function, at each `make` and for the entry (D7, S13–S17, S87) | its goldens; `G-CORE-STATE`; `G-CORE-UNREAD-FIELDS` |
| P2-4 | `liquid: true`: `TYP014` from the declaration, no flow request for its value; `liquid: false` removes nothing (D8, S18–S23, S80, S89) | its goldens; `G-API-ESTIMATES-LAYER`; `G-CORE-UNREAD-FIELDS` |
| P2-5 | `concentration`, `TYP041` in three values, `ASM012` for a leaf without a mass, alias keys; the registry, names, phrases, argument kinds; the generated documents (D9, D18, S27–S35, S73, S74, S81, S91) | its goldens; `G-CORE-LEDGER`; `G-CORE-STATE`; `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, `G-STD-PHRASES`, `G-REND-TESTS`, `G-CORE-UNKNOWNS`, `G-API-EMIT-SAME`, `G-DOCS-REFERENCE`; the lines in §9 |
| P2-6 | `serve:` with `enum ServeTemp` in the std and `TYP042` at the plate for the leaves with `temp` that are not seasonings; the lang items `chilled` and `frozen` and their lines of `scripts/lang-items-allow.txt`; the registry, names, phrases, argument kinds; the generated documents (D10, D18, S39–S43, S73, S74, S93) | its goldens; `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, `G-STD-PHRASES`, `G-STD-CHECK`, `G-CORE-LANG-ITEMS`, `G-DOCS-REFERENCE`; the lines in §9 |
| P2-7 | The hold of `serve:` as `@chilled` and `@frozen`; `TYP042` for an annotation that disagrees (`@keepWarm` included) (D10, S44–S46, S90) | its goldens; `G-API-EMIT-SAME` |
| P2-8 | The std's `freeze`, its phrases and its line of `spec/coverage/std-lists.yaml`; the generated documents (D10, S73, S92) | its golden; `G-STD-CHECK`; `G-STD-PHRASES`; `G-STD-LISTS`; `G-DOCS-REFERENCE`; the lines in §9 |
| P2-9 | `check` lines in a dish and the names they read; one report per position (D11, S47–S52, S54, S95–S97) | its goldens; `G-CORE-LEDGER`; `G-CORE-STATE`; `G-CORE-UNKNOWNS`; `G-API-EMIT-SAME` |
| P2-10 | `TYP037` for a check with a code in a type that no options block selects; `defs/check-no-code` changes (D11, S53, S94) | its goldens; the line in §9 |
| P2-11 | `options NAME : TYPE { … }` beside `kitchen NAME : TYPE`; `TYP015` for a type that is not of options; `core/grammar.ebnf` (D14, S55–S57) | its goldens; `G-CORE-GRAMMAR`; `G-DT-SAME` (no line for the untyped blocks) |
| P2-12 | Phase gate | `G-DT-PUSH`, `G-DT-SAME`, `G-DT-CI` |

### Phase 3 — M: the std and the inputs move

| ID | Task | Done when |
| --- | --- | --- |
| P3-1 | Liquids by state: `form: foam` and `temp: frozen` are not liquid; the lang item `foam` and the line of `form` in `scripts/lang-items-allow.txt` (D8, S24–S26) | its goldens; `G-CORE-LANG-ITEMS`; the lines in §9 |
| P3-2 | `season` gains `absorbs: with`; `actiondef/consumed-param` shows a consumed parameter with an action of its own; the examples of `reference/language.md` that show a seasoned amount; the generated documents (D9, S36–S38, S73, S84) | its goldens; `G-STD-CHECK`; `G-SAMPLE-CHECK`; `G-REND-TESTS`; `G-DOCS-EXAMPLES`; `G-DOCS-REFERENCE`; the lines in §9 |
| P3-3 | `type Pick` and `picks: [Pick]` in the std; `TYP013` for a pick of another kind (D13, S60–S62) | its goldens; `G-STD-CHECK`; the lines in §9 |
| P3-4 | `trait Dish` leaves the std and `spec/coverage/concept-lists.yaml`; the generated documents (D13, S63) | the commands of §5.2; `G-STD-CHECK`; `G-STD-LISTS`; `G-VOCAB-CHECK`; `G-DOCS-REFERENCE`; the lines in §9 |
| P3-5 | The 11 goldens and the 2 examples of `reference/language.md` written `kitchen NAME : TYPE` with a type of options move to `options NAME : TYPE`; `reference/ai-guide.md` regenerated (D14, D20, S64) | the command of §5.2; `G-DOCS-EXAMPLES`; `G-DOCS-REFERENCE`; `G-DT-SAME`; the lines in §9 |
| P3-6 | The axes list the sections of their values with arguments; the confirmation of §3.1 (D17, S65, S66) | its golden; `G-API-SCHEMA`; `G-STD-STATIC`; `G-STD-LISTS`; `G-REND-TESTS`; the lines in §9 |
| P3-7 | Phase gate | `G-DT-PUSH`, `G-DT-SAME`, `G-DT-CI` |

### Phase 4 — M: remove the old forms

| ID | Task | Done when |
| --- | --- | --- |
| P4-1 | The row `KITCHEN_OPTIONS` covers every type of options; its row in `reference/language.md`'s table of removed forms (D14, S67, S68, S71) | its goldens; `G-CORE-CURRENT-SYNTAX`; `G-CORE-TABLES`; the lines in §9 |
| P4-2 | `ALIAS_SPEC` of the new kind `ALIAS` (D12, S69–S71), with its row in the table | its goldens; `G-CORE-CURRENT-SYNTAX`; `G-CORE-TABLES`; `G-STD-CHECK` |
| P4-3 | Phase gate | `G-DT-PUSH`, `G-DT-SAME`, `G-DT-CI` |

### Phase 5 — prose and end

| ID | Task | Done when |
| --- | --- | --- |
| P5-1 | The prose of `reference/language.md`: a section "Dishes" (`food`, `liquid`, `concentration`, `serve`, `check`), typed options, `picks`, `alias`, from which `reference/ai-guide.md` is regenerated (S72) | S72's command; `G-DOCS-EXAMPLES`; `G-DOCS-REFERENCE` |
| P5-2 | `reference/estimates.md:206`, `docs/concept.md` (`:488`, `:524`, `:566`, `:790`–`:817`) (S75) | S75's commands; `G-DOCS-STRUCTURE` |
| P5-3 | Audit: a subagent reads §1, §4, §8, the registered lists and the tests written, and lists claims and aspects missing from §5.3 and items of §8 a command could decide; each is added or answered at the end of §5.3 | the two commands of §5.3 give nothing and 0 |
| P5-4 | Final gate, in this order: `G-DT-PUSH`, `G-DT-SAME`, `G-DT-SURFACE`, `G-DT-TIME`, `G-DT-NO-P4`, `G-DT-ENTRY-NAMES`; then the commit that records the end in §9, moves the plan to a line of `plans/README.md` and removes the overview item; push | the six goals before the move; `G-DT-CI` after it |

---

## 7. Dependencies and files

| ID | Depends on | Files |
| --- | --- | --- |
| P0-1 | — | this file, `.rulesync/rules/overview.md`, the generated agent files |
| P0-2 | P0-1 | — (push) |
| P1-1 | P0-2 | `core/src/dish.c` → `core/src/run.c`, `core/src/sema.c`, `core/src/sema.h`, `core/src/sema_int.h`, `core/src/plan.c`, `core/src/plan.h`, `core/src/ledger.c`, `core/src/ir_out.c`, `core/src/record_out.c`, `core/src/resolve.c`, `core/src/resolve.h`, `scripts/layers.txt`, `scripts/unknown-exceptions.txt`, `scripts/ledger-functions.txt`, `scripts/test-rules-core.sh`, `core/README.md` (the table of layers) |
| P1-2 | P1-1 | `core/src/sema.c`, `core/src/sema_int.h` |
| P1-3 | P0-2 | `scripts/check-layers.py`, `scripts/layer-exceptions.txt`, `scripts/test-check-layers.sh` |
| P1-4 | P0-2 | `scripts/unread-fields.txt` |
| P1-5 | P1-1–P1-4 | — (push) |
| P2-1 | P1-5 | `core/src/defcheck.c`, `core/src/sema.c`, `core/src/state.c`, `tests/golden/typeargs`, `tests/golden/result`, `tests/golden/menus`, `tests/golden/**/*.out` |
| P2-2 | P2-1 | `core/src/parse.c`, `core/src/ast.h`, `core/src/resolve.c`, `core/src/defcheck.c`, `core/src/defs.c`, `core/src/bundle.c`, `core/src/fields.def`, `core/grammar.ebnf`, `scripts/unread-fields.txt`, `tests/golden/dish`, `tests/golden/bundle` |
| P2-3 | P2-2 | `core/src/sema.c`, `core/src/defcheck.c`, `scripts/unread-fields.txt`, `tests/golden/dish` |
| P2-4 | P2-3 | `core/src/ledger.c`, `scripts/ledger-functions.txt`, `scripts/unread-fields.txt`, `tests/golden/dish` |
| P2-5 | P2-4 | `core/src/ledger.c`, `core/src/defcheck.c`, `core/src/diag_codes.def`, `core/tests/diag-names.txt`, `phrases/*.ftl`, `renderers/lib/names.mjs`, `scripts/unread-fields.txt`, `reference/diagnostics.md`, `reference/ai-guide.md`, `tests/golden/dish`, `tests/golden/**/*.out` (definitions) |
| P2-6 | P2-5 | `core/src/ledger.c`, `core/src/lang_items.def`, `scripts/lang-items-allow.txt`, `stdlib/prelude.ozen`, the files of P2-5 but `scripts/unread-fields.txt`, `tests/golden/dish`, `tests/golden/**/*.out` (definitions) |
| P2-7 | P2-6 | `core/src/plan.c`, `core/src/ledger.c`, `scripts/unread-fields.txt`, `tests/golden/dish`, `tests/golden/serve` |
| P2-8 | P2-7 | `stdlib/prelude.ozen`, `phrases/*.ftl`, `spec/coverage/std-lists.yaml`, `reference/std.md`, `reference/ai-guide.md`, `tests/golden/actions`, `tests/golden/**/*.out` (definitions) |
| P2-9 | P2-8 | `core/src/sema.c`, `core/src/defcheck.c`, `core/src/levels.c`, `scripts/unread-fields.txt`, `tests/golden/dish` |
| P2-10 | P2-9 | `core/src/defcheck.c`, `tests/golden/defs` |
| P2-11 | P2-10 | `core/src/parse.c`, `core/src/resolve.c`, `core/grammar.ebnf`, `tests/golden/config` |
| P2-12 | P2-1–P2-11 | — (push) |
| P3-1 | P2-12 | `core/src/ledger.c`, `core/src/lang_items.def`, `scripts/lang-items-allow.txt`, `tests/golden/state/whipped-plate.out`, `tests/golden/vessels` |
| P3-2 | P3-1 | `stdlib/prelude.ozen`, `tests/golden/**`, `tests/golden/actiondef/consumed-param.*`, `reference/language.md` (examples), `reference/std.md`, `reference/ai-guide.md`, `tests/golden/actions`, `tests/golden/dish` |
| P3-3 | P3-2 | `stdlib/prelude.ozen`, `core/src/sema.c`, `tests/golden/people`, `tests/golden/**/*.out` |
| P3-4 | P3-3 | `stdlib/prelude.ozen`, `spec/coverage/concept-lists.yaml`, `reference/std.md`, `reference/ai-guide.md`, `tests/golden/**/*.out` (definitions) |
| P3-5 | P3-4 | the 11 goldens of §3, `reference/language.md` (two examples), `reference/ai-guide.md`, no `.out` (only the `debug ast` contexts of `G-DT-SAME` change) |
| P3-6 | P3-5 | `core/src/defs.c` (the definitions' writer), `tools/stdcheck/common.py` (if §3.1 asks), `tests/golden/defs`, `tests/golden/**/*.out` (definitions) |
| P3-7 | P3-1–P3-6 | — (push) |
| P4-1 | P3-7 | `core/src/defcheck.c`, `reference/language.md` (table of removed forms), `scripts/red-first-exceptions.txt`, `tests/golden/removed`, `tests/golden/config` |
| P4-2 | P4-1 | `core/src/removed.def`, `core/src/ast.h`, `core/src/defcheck.c`, `reference/language.md` (table of removed forms), `tests/golden/removed`, `tests/golden/typeargs/alias-states.*` |
| P4-3 | P4-1, P4-2 | — (push) |
| P5-1 | P4-3 | `reference/language.md` (prose), `reference/ai-guide.md` (regenerated) |
| P5-2 | P5-1 | `reference/estimates.md`, `docs/concept.md` |
| P5-3 | P5-2 | this file |
| P5-4 | P5-3 | this file, `plans/README.md`, `.rulesync/rules/overview.md`, the generated agent files |

P1-3 and P1-4 touch files of their own and can run beside P1-1; P1-2 follows P1-1 (both touch `core/src/sema.c`).
From Phase 2 on, most tasks change `core/src/ledger.c`, `core/src/defcheck.c`, `stdlib/prelude.ozen`, the registry or
the goldens, and run in order. Each task that adds a golden green at its addition writes its line in
`scripts/red-first-exceptions.txt` in a later commit (D4). The files of P1-1 are those §3 lists; a file that names
none of the identifiers of §3.1 is left alone.

---

## 8. Handed to the user

- Whether a dish served hot should be judged by the language, which needs `temp` effects on the heating actions that plan 2's D12 refused as a model of heating, or stay with the time windows and the estimates of plan 5 as D10 decides — Reason a command cannot decide: it is a choice of the language's layers (what the ledger holds against what the estimates predict), not a fact an output shows.
  - `serve: hot` and `serve: warm` are `TYP013` (golden `dish/serve-field`); a simmered soup prints no `temp` (`ozen debug ir` of the golden `dish/serve-chilled`'s soup).
- Whether a chilled dish to which a room-temperature food is added after chilling (cornflakes on a chilled salad) should be an error, as D10 makes it, and whether seasonings, the std's `Dressing` among them, are rightly left out of the judgement — Reason a command cannot decide: whether a cold dish stays cold enough after a spoon of dressing or a handful of cornflakes is a preference of cooking, which no declared value records.
  - Cornflakes mixed in after `chill` are `TYP042`, salt and a dressing are not (golden `dish/serve-leaves`).
  - The std's `Seasoning`s are nine: `Miso`, `Dashi`, `Salt`, `Pepper`, `Oil`, `CurryRoux`, `WorcesterSauce`,
    `Dressing` and `Sugar` (`stdlib/prelude.ozen:490`–`:591`); 400 ml of dashi and oil added to a chilled salad after
    `chill` give no `TYP042` (golden `dish/serve-leaves`, found at P5-3).
- Whether the names decided by recommendation read well to a person writing a recipe: the declaration `dish` and its fields `food`, `liquid`, `concentration`, `serve`, the types `Pick` and `ServeTemp`, the action `freeze`, the codes `concentrationMismatch`, `massUnknown` and `serveTemperature`, and the file `core/src/run.c` — Reason a command cannot decide: the names are a matter of reading, which no output settles.
  - The names clash with what users write: the std's `freeze` makes the five goldens that declare an action
    `freeze` of their own give `NAM006` (§9), and a user's `type Pick`, `enum ServeTemp` or `trait Seasoning` is
    `NAM024` (golden `dish/reserved-names`, found at P5-3).
- Whether `refuse` should be read by the language later, with the numbers of the food composition table brought into the std in place of `fct(…)` (D15) — Reason a command cannot decide: it is a choice of where the data of the table lives and what "the amount of a dish" means to the owner, not a fact of the code.

---

## 9. Record

Only four kinds of line: the range start, the phase gates, the changed outputs and the end. Facts found while working
change §3, §4 and §5 directly.

- Range start: 31365d04e0e0a8b85e1b30f1ea75b16055bf9cb5
- Not run on this machine (`G-DT-PUSH`), the 11 goals of CI-only tools:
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
- Phase gates P0 and P1 (one push): `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-DT-SAME` `compare: 2172 contexts, 64315 runs, 0 differ, 0 allowed, 0 stale`; `G-DT-TIME` `time: ok`; push `d3a986b6`; ci.yml run 49186790805 and agents.yml run 49186790849 succeeded.
- Phase gate P2: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-DT-SAME` `compare: 2237 contexts, 66753 runs, 0 differ, 13481 allowed, 0 stale`; `G-DT-TIME` `time: ok`; push `6857516f`; ci.yml run 49214101253 and agents.yml run 49214101259 succeeded.
- Phase gate P3: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-DT-SAME` `compare: 2258 contexts, 67513 runs, 0 differ, 14039 allowed, 0 stale`; `G-DT-TIME` `time: ok`; push `633f7601`; ci.yml run 49234976853 and agents.yml run 49234976781 succeeded.
- Phase gate P4: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-DT-SAME` `compare: 2263 contexts, 67678 runs, 0 differ, 14137 allowed, 0 stale`; `G-DT-TIME` `time: ok`; push `b2d86315`; ci.yml run 49250357996 and agents.yml run 49250357464 succeeded.
- Phase gate P5 (final): `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-DT-SAME` `compare: 2288 contexts, 68391 runs, 0 differ, 14775 allowed, 0 stale`; `G-DT-SURFACE` empty; `G-DT-TIME` `time: ok`; `G-DT-NO-P4` `0` and `0`; `G-DT-ENTRY-NAMES` `entry-names: 0`.
- End (2026-12-14): `dish NAME { … }` declares what a recipe makes, shared across recipes, modules and bundles: its `food` is checked by one result check (`TYP019`, `TYP026`), `liquid: true` makes a plate `TYP014` whatever the estimates say, `concentration` is the share by mass in three values (`TYP041`, definite or possible, `ASM012` for a leaf without a mass, `TYP015` for a share without `%`), `serve: chilled | frozen` is `TYP042` at the plate and holds the plate in the fridge or freezer, and its `check` lines run per serving; `season` absorbs its seasoning; a whipped or frozen liquid is no liquid; the std gains `freeze` and `type Pick` and loses `trait Dish`; the states written in an alias, a result type and a `buy` are checked; `options NAME : TYPE` replaces `kitchen NAME : TYPE`, and an alias of a mixture is `SYN018`; the definitions list the slots of an axis's values; `core/src/dish.c` is `run.c`. The audit of P5-3 gave 23 findings (20 taken, 3 handed on with reasons) and two fixes. Left for plan 6: a field written twice keeps the first, the std has no translated word for a trait, the names of the estimates' package are visible to the language.
- Changed output: tests/golden/typeargs/alias-states.ozen | * | new golden: an alias's target names no axis (NAM001), a value not of its axis or has on an axis that is not a set (TYP013), and a dish's food the same inside contains, written as an alias of a mixture until P4-2 (S82)
- Changed output: tests/golden/result/written-states.ozen | * | new golden: a result type with a name that is no axis or a value not of its axis gives NAM001 or TYP013 and no TYP019 or TYP026 (S83)
- Changed output: tests/golden/menus/buy-states.ozen | * | new golden: the states of a buy in a body are checked, the axis and value names (NAM001, TYP013) and the arguments of a value (NAM001, TYP001) (S58)
- Changed output: tests/golden/removed/axis-prep.ozen | * | the result type writes the removed axis prep, so it is not compared and loses its TYP019 (D16, S83)
- Changed output: <global> | debug.fields | the rows of the owner dish (S8)
- Changed output: tests/golden/dish/decl.ozen | * | new golden: a dish declaration with every field and a check (S7, S8)
- Changed output: tests/golden/dish/name-as-word.ozen | * | new golden: a recipe and values named dish beside a dish (S7)
- Changed output: tests/golden/dish/unknown-field.ozen | * | new golden: a bare liquid and a field salt are NAM023 (S8)
- Changed output: tests/golden/dish/empty.ozen | * | new golden: a dish without fields holds for any result (S9)
- Changed output: tests/golden/dish/duplicate-name.ozen | * | new golden: a dish named like an ingredient or a type of its scope is NAM004 (S10)
- Changed output: tests/golden/dish/name-out-of-place.ozen | * | new golden: a dish as a parameter's type, an action's output, a uses requirement or a buy is TYP029 (S11, S88)
- Changed output: tests/golden/dish/definitions.ozen | * | new golden: the definitions list a dish with its fields and checks (S12)
- Changed output: tests/golden/dish/modules.ozen | * | new golden: a dish imported from another module, and a local dish NAM001 there (S85)
- Changed output: tests/golden/bundle/dish | * | new golden: a bundle keeps the dish its recipe names and drops the unused one (S86)
- Changed output: tests/golden/bundle/dish/dishes/soup.ozen | * | new golden: the dish module of the bundle golden, read as a file of its own (S86)
- Changed output: tests/golden/dish/food-mismatch.ozen | * | new golden: a recipe whose result is not of the dish's food is TYP019 at its -> NAME (S13)
- Changed output: tests/golden/dish/food-contains.ozen | * | new golden: a contains of the dish's food that does not hold is TYP026 at the recipe's -> NAME, as inline (S14)
- Changed output: tests/golden/dish/shared.ozen | * | new golden: two recipes name one dish and each is judged by its own result (S15)
- Changed output: tests/golden/dish/made-twice.ozen | * | new golden: the dish is judged at each make with its arguments (S16)
- Changed output: tests/golden/dish/food-undefined.ozen | * | new golden: food is resolved and its written states checked, and a food with an error is not compared (S17)
- Changed output: tests/golden/dish/entry.ozen | * | new golden: a recipe run as the entry is judged with its own servings (S87)
- Changed output: tests/golden/dish/entry.ozen --entry sliced -s 4 | * | new golden: the recipe that holds its dish, run as the entry with 4 servings (S87)
- Changed output: tests/golden/dish/liquid-flat.ozen | * | new golden: a value of a dish with liquid: true on a flat plate is TYP014 with the estimates on or off, and no EST002 (S18, S19, S22)
- Changed output: tests/golden/dish/liquid-order.ozen | * | new golden: the same value on a property vesselOrder(dryOnly: true) is TYP014 (S23)
- Changed output: tests/golden/dish/liquid-bowl.ozen | * | new golden: the same value in a soup bowl gives nothing (S20)
- Changed output: tests/golden/dish/not-liquid.ozen | * | new golden: a dish with liquid: false or without the field leaves the onion soup's EST002 to the estimates (S21)
- Changed output: tests/golden/dish/liquid-false-water.ozen | * | new golden: liquid: false keeps the TYP014 of boiled water on a flat plate (S89)
- Changed output: * | check.emit-definitions | the registry gains TYP041 and ASM012 (S74); then the registry gains TYP042 and the std gains enum ServeTemp (S39, S74); then the std gains freeze (S92); then season absorbs its seasoning and the std gains type Pick, Diner picking [Pick] (S36, S60); then the std loses trait Dish (S63); then the axes list the slots of their values with arguments (S65)
- Changed output: * | check.emit-all | the registry gains TYP041 and ASM012 (S74); then the registry gains TYP042 and the std gains enum ServeTemp (S39, S74); then the std gains freeze (S92); then season absorbs its seasoning and the std gains type Pick, Diner picking [Pick] (S36, S60); then the std loses trait Dish (S63); then the axes list the slots of their values with arguments (S65)
- Changed output: * | check.mask-bindings | the registry gains TYP041 and ASM012 (S74); then the registry gains TYP042 and the std gains enum ServeTemp (S39, S74); then the std gains freeze (S92); then season absorbs its seasoning and the std gains type Pick, Diner picking [Pick] (S36, S60); then the std loses trait Dish (S63); then the axes list the slots of their values with arguments (S65)
- Changed output: * | check.mask-bindings-types | the registry gains TYP041 and ASM012 (S74); then the registry gains TYP042 and the std gains enum ServeTemp (S39, S74); then the std gains freeze (S92); then season absorbs its seasoning and the std gains type Pick, Diner picking [Pick] (S36, S60); then the std loses trait Dish (S63); then the axes list the slots of their values with arguments (S65)
- Changed output: * | check.mask-golden-json | the registry gains TYP041 and ASM012 (S74); then the registry gains TYP042 and the std gains enum ServeTemp (S39, S74); then the std gains freeze (S92); then season absorbs its seasoning and the std gains type Pick, Diner picking [Pick] (S36, S60); then the std loses trait Dish (S63); then the axes list the slots of their values with arguments (S65)
- Changed output: * | debug.definitions | the registry gains TYP041 and ASM012 (S74); then the registry gains TYP042 and the std gains enum ServeTemp (S39, S74); then the std gains freeze (S92); then season absorbs its seasoning and the std gains type Pick, Diner picking [Pick] (S36, S60); then the std loses trait Dish (S63); then the axes list the slots of their values with arguments (S65)
- Changed output: * | render | the registry gains TYP041 and ASM012 (S74); then the registry gains TYP042 and the std gains enum ServeTemp (S39, S74); then the std gains freeze (S92); then season absorbs its seasoning and the std gains type Pick, Diner picking [Pick] (S36, S60); then the std loses trait Dish (S63); then the axes list the slots of their values with arguments (S65)
- Changed output: tests/golden/dish/concentration-field.ozen | * | new golden: a key of concentration that is undefined (NAM001), of another kind (TYP029) or with a range of another dimension (TYP001) (S27)
- Changed output: tests/golden/dish/concentration.ozen | * | new golden: a share apart from the range is TYP041, one that overlaps it in part TYP041 as an info, a warning with --strict (S28, S29, S30)
- Changed output: tests/golden/dish/concentration-bounds.ozen | * | new golden: a share inside the range or with its ends gives nothing, and the bounds come from the two masses (S31, S32)
- Changed output: tests/golden/dish/concentration-media.ozen | * | new golden: a separated medium is not part of the result's mass, and a simmered or absorbed water is (S33)
- Changed output: tests/golden/dish/concentration-unknown.ozen | * | new golden: a leaf of unknown mass gives ASM012, and the keys are not judged (S34)
- Changed output: tests/golden/dish/concentration-trait.ozen | * | new golden: a trait key counts every leaf that has the trait (S35)
- Changed output: tests/golden/dish/concentration-alias.ozen | * | new golden: an alias key counts the leaves its type matches, a state alias and a candidate alias (S91)
- Changed output: <global> | debug.embedded-std | the std gains enum ServeTemp (S39); then the std gains freeze (S92); then season absorbs its seasoning and the std gains type Pick, Diner picking [Pick] (S36, S60); then the std loses trait Dish (S63)
- Changed output: * | check.emit-signatures | the std gains freeze (S92)
- Changed output: tests/golden/dish/serve-field.ozen | * | new golden: serve: takes chilled or frozen, and hot, warm or cold is TYP013 (S39)
- Changed output: tests/golden/dish/serve-chilled.ozen | * | new golden: a plated value with a leaf above chilled is TYP042, one whose leaves are chilled gives nothing (S40, S41)
- Changed output: tests/golden/dish/serve-frozen.ozen | * | new golden: serve: frozen gives TYP042 for a chilled leaf (S42)
- Changed output: tests/golden/dish/serve-held.ozen | * | new golden: a plate held @chilled does not chill its food, so it still gives TYP042 (S43)
- Changed output: tests/golden/dish/serve-leaves.ozen | * | new golden: a leaf without temp and a seasoning are not judged, and cornflakes added after chilling are TYP042 (S93)
- Changed output: tests/golden/dish/serve-hold.ozen | * | new golden: a plate of a value of a dish with serve: chilled waits in the fridge, so two such plates and a fridge of one unit give SCH005 (S44)
- Changed output: tests/golden/dish/serve-hold.ozen --kitchen home --options today | * | new golden: the schedule as JSON holds both plates in the fridge of one unit, which is SCH005 (S44)
- Changed output: tests/golden/dish/serve-hold.ozen --entry dinner --kitchen home --options today | * | new golden: the schedule holds both plates in the fridge (S44)
- Changed output: tests/golden/dish/serve-annotation.ozen | * | new golden: @frozen and @keepWarm on a plate of a chilled dish are TYP042 at the annotation, and @piping and @chilled add nothing (S45, S90)
- Changed output: tests/golden/serve/chilled-no-dish.ozen | * | new golden: a hot soup of no dish plated @chilled passes and is held in the fridge (S46)
- Changed output: tests/golden/serve/chilled-no-dish.ozen --entry dinner --kitchen home --options today | * | new golden: the schedule of the soup held in the fridge (S46)
- Changed output: tests/golden/actions/freeze.ozen | * | new golden: freeze gives temp: frozen in a Freezing unit, which meets serve: frozen where chill does not (S92)
- Changed output: tests/golden/bounds/temperature-negative.ozen | * | the golden declares an action freeze of its own, which now overrides the std's freeze (NAM006) (S92)
- Changed output: tests/golden/state/level-axis.ozen | * | the golden declares an action freeze of its own, which now overrides the std's freeze (NAM006) (S92)
- Changed output: tests/golden/state/level-compare.ozen | * | the golden declares an action freeze of its own, which now overrides the std's freeze (NAM006) (S92)
- Changed output: tests/golden/state/level-effect-lower.ozen | * | the golden declares an action freeze of its own, which now overrides the std's freeze (NAM006) (S92)
- Changed output: tests/golden/until/level-axis.ozen | * | the golden declares an action freeze of its own, which now overrides the std's freeze (NAM006) (S92)
- Changed output: tests/golden/dish/check.ozen | * | new golden: a dish's check runs per serving of the value, and one that fails is reported at the recipe's -> NAME (S47)
- Changed output: tests/golden/dish/check-names.ozen | * | new golden: a dish's check reads servings, mass, volume and mass(TYPE) per serving; cooks and a member of the kitchen are TYP037, and an undefined key or one of another kind NAM001 or TYP029 (S48, S49, S97)
- Changed output: tests/golden/dish/check-report.ozen | * | new golden: a check that two makes fail is one line at the recipe's -> NAME, an error without else and a warning with else warn (S50)
- Changed output: tests/golden/dish/check-report.ozen --entry dinner | * | new golden: the menu's two makes fail the checks, and each is one line (S50)
- Changed output: tests/golden/dish/check-codes.ozen | * | new golden: a dish's check without a code is TYP036, a code outside 900 to 999 PKG013, a code used twice PKG014, a form of its own TYP037 (S51)
- Changed output: tests/golden/dish/check-levels.ozen | * | new golden: the name of a dish's check selects it in an annotation (S52)
- Changed output: tests/golden/dish/check-levels.ozen --allow hearty | * | new golden: --allow selects a dish's check by its name (S52)
- Changed output: tests/golden/dish/check-levels.ozen --deny filling | * | new golden: --deny selects a dish's check by its name, and the annotation keeps its own (S52)
- Changed output: tests/golden/dish/check-unknown.ozen | * | new golden: a leaf of unknown volume gives ASM011 and of unknown mass ASM012, and a recipe without servings TYP020, and the checks that read them do not run (S54, S95, S96)
- Changed output: tests/golden/defs/check-no-code.ozen | * | the coded check smallCrew of a type that does not extend Options never runs, so it is TYP037 beside the TYP036 of bigCrew (S53)
- Changed output: tests/golden/defs/check-plain-type.ozen | * | new golden: a coded check in a plain type is TYP037, and a type that extends Options through another keeps its checks (S53)
- Changed output: tests/golden/defs/check-reserved-type.ozen | * | new golden: a type whose name is reserved gives its NAM024 alone (S94)
- Changed output: tests/golden/config/options-typed.ozen | * | new golden: options NAME : TYPE is an options block of TYPE, whose fields and checks are read against it, and TYPE may be Options (S55)
- Changed output: tests/golden/config/options-typed.ozen --entry gohan --options today | * | new golden: the block typed MyOptions runs the checks of MyOptions and refuses a field it lacks (S55)
- Changed output: tests/golden/config/options-typed.ozen --entry gohan --options base | * | new golden: the block typed Options is selected as an options block (S55)
- Changed output: tests/golden/config/options-typed-not-options.ozen | * | new golden: options NAME : TYPE with a type that is not Options and does not extend it is TYP015, and an undefined type NAM001 (S56)
- Changed output: tests/golden/actiondef/signature-until.ozen | as-written: debug definitions | the registry gains TYP041 and ASM012 (S74); then the registry gains TYP042 and the std gains enum ServeTemp (S39, S74); then the std gains freeze (S92); then season absorbs its seasoning and the std gains type Pick, Diner picking [Pick] (S36, S60); then the std loses trait Dish (S63); then the axes list the slots of their values with arguments (S65)
- Changed output: tests/golden/api/local-not-listed.ozen | as-written: check --format json --emit definitions | the registry gains TYP041 and ASM012 (S74); then the registry gains TYP042 and the std gains enum ServeTemp (S39, S74); then the std gains freeze (S92); then season absorbs its seasoning and the std gains type Pick, Diner picking [Pick] (S36, S60); then the std loses trait Dish (S63); then the axes list the slots of their values with arguments (S65)
- Changed output: tests/golden/estimates/definitions-section.ozen | as-written: debug definitions | the registry gains TYP041 and ASM012 (S74); then the registry gains TYP042 and the std gains enum ServeTemp (S39, S74); then the std gains freeze (S92); then season absorbs its seasoning and the std gains type Pick, Diner picking [Pick] (S36, S60); then the std loses trait Dish (S63); then the axes list the slots of their values with arguments (S65)
- Changed output: tests/golden/api/signatures-json.ozen | as-written: check --format json --emit signatures | the std gains freeze (S92)
- Changed output: tests/golden/state/whipped-plate.ozen | * | a whipped cream, bought or whipped, is foam and so no liquid on a flat plate: no TYP014 (S24)
- Changed output: tests/golden/vessels/frozen-liquid.ozen | * | new golden: a frozen milk, made by freeze or bought frozen, is no liquid on a flat plate, and a chilled milk still is (S25)
- Changed output: tests/golden/vessels/boiled-water-flat.ozen | * | new golden: boiled and plain water on a flat plate keep their TYP014 (S26)
- Changed output: tests/golden/actions/season-absorbs.ozen | * | new golden: season gives the seasoned food its amount plus the seasoning's mass, once and twice (S36)
- Changed output: tests/golden/actions/season-pcs.ozen | * | new golden: a seasoned tomato in pcs gets a range of mass through its unitWeight, and wakame without one is TYP002 (S38)
- Changed output: tests/golden/dish/concentration-seasoned.ozen | * | new golden: the salt that a seasoned food or mixture holds counts in the share and in mass(Salt), after a mix and a split (S37)
- Changed output: tests/golden/actiondef/consumed-param.ozen | * | rewritten with an action sprinkle of its own, which consumes the salt and keeps the pork's amount (S84)
- Changed output: renderers/test/inputs/record.ozen | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: samples/T1 --kitchen home --entry buriDinner | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: samples/T3a --kitchen noCooker --entry curryRice | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: samples/T3a --kitchen noCooker --entry dinner | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: samples/T3b --kitchen withDishwasher --cleanup afterMeal --entry dinner | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: samples/T3b --kitchen withDishwasher --entry curryRice --cleanup afterMeal | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: samples/T3b --kitchen withDishwasher --entry dinner --cleanup afterMeal | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: samples/T4 --entry karubiDon | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: samples/T4 --entry rawKarubi | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: samples/T4 --kitchen home --entry karubiDon | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: samples/menuA --entry yakisoba | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: samples/menuA --kitchen home --entry yakisoba | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: samples/menuC --kitchen home --cooks 2 --entry dinner | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: samples/menuC --kitchen home --entry dinner | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: samples/menuD --kitchen home --entry dinner | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: samples/menuD --kitchen home --options family --entry dinner | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: tests/golden/composite/effect-none-declared.ozen | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: tests/golden/composite/leaf-without-axis-outputs.ozen | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: tests/golden/record/supplied-kinds.ozen | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: tests/golden/result/no-dish-type.ozen --entry dinner | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: tests/golden/samepot/through-season.ozen --kitchen home --options today | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: tests/golden/stages/no-entry-all.ozen | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: tests/golden/state/axes-reached.ozen | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: tests/golden/state/coated-twice.ozen | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: tests/golden/state/identity-effects.ozen | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: tests/golden/typeargs/coated-food.ozen | * | season absorbs its seasoning, so the seasoned food's amount adds the seasoning's mass in the IR, the steps and the build; no diagnostic changes (S36)
- Changed output: tests/golden/people/pick-kind.ozen | * | new golden: a file that declares a dish beside the picks (S60)
- Changed output: tests/golden/people/pick-kind.ozen --entry lunch --options today | * | new golden: a pick that names a menu, a vessel, a kind, a trait or a dish is TYP013 with Pick, and gives no TYP031 (S60)
- Changed output: tests/golden/actiondef/duplicate.ozen | * | the std loses trait Dish, so the position of its action mix, which the duplicate names, moves up a line (S63)
- Changed output: tests/golden/defs/value-slots.ozen | * | new golden: the definitions list each value of an axis that takes arguments as a section with a field per slot, and the values stay bare (S65, S66)
- Changed output: tests/golden/config/typed-options-cooks-zero.ozen | debug.ast | the options block is written options NAME : TYPE, so the AST prints an Options node where it printed Kitchen (S64)
- Changed output: tests/golden/config/typed-options-cooks-zero.ozen | debug.ast.no-spans | the options block is written options NAME : TYPE, so the AST prints an Options node where it printed Kitchen (S64)
- Changed output: tests/golden/config/typed-options-cooks-zero.ozen | debug.ast.rules | the options block is written options NAME : TYPE, so the rules the parse used name options where they named kitchen (S64)
- Changed output: tests/golden/config/typed-options-servings.ozen | debug.ast | the options block is written options NAME : TYPE, so the AST prints an Options node where it printed Kitchen (S64)
- Changed output: tests/golden/config/typed-options-servings.ozen | debug.ast.no-spans | the options block is written options NAME : TYPE, so the AST prints an Options node where it printed Kitchen (S64)
- Changed output: tests/golden/config/typed-options-servings.ozen | debug.ast.rules | the options block is written options NAME : TYPE, so the rules the parse used name options where they named kitchen (S64)
- Changed output: tests/golden/defs/kitchen-forms.ozen | debug.ast | the options block is written options NAME : TYPE, so the AST prints an Options node where it printed Kitchen (S64)
- Changed output: tests/golden/defs/kitchen-forms.ozen | debug.ast.no-spans | the options block is written options NAME : TYPE, so the AST prints an Options node where it printed Kitchen (S64)
- Changed output: tests/golden/defs/kitchen-forms.ozen | debug.ast.rules | the options block is written options NAME : TYPE, so the rules the parse used name options where they named kitchen (S64)
- Changed output: tests/golden/diag/check-codes.ozen | debug.ast | the options block is written options NAME : TYPE, so the AST prints an Options node where it printed Kitchen (S64)
- Changed output: tests/golden/diag/check-codes.ozen | debug.ast.no-spans | the options block is written options NAME : TYPE, so the AST prints an Options node where it printed Kitchen (S64)
- Changed output: tests/golden/diag/check-codes.ozen | debug.ast.rules | the options block is written options NAME : TYPE, so the rules the parse used name options where they named kitchen (S64)
- Changed output: tests/golden/kitchen/check-diamond.ozen | debug.ast | the options block is written options NAME : TYPE, so the AST prints an Options node where it printed Kitchen (S64)
- Changed output: tests/golden/kitchen/check-diamond.ozen | debug.ast.no-spans | the options block is written options NAME : TYPE, so the AST prints an Options node where it printed Kitchen (S64)
- Changed output: tests/golden/kitchen/check-diamond.ozen | debug.ast.rules | the options block is written options NAME : TYPE, so the rules the parse used name options where they named kitchen (S64)
- Changed output: tests/golden/kitchen/check-form.ozen | debug.ast | the options block is written options NAME : TYPE, so the AST prints an Options node where it printed Kitchen (S64)
- Changed output: tests/golden/kitchen/check-form.ozen | debug.ast.no-spans | the options block is written options NAME : TYPE, so the AST prints an Options node where it printed Kitchen (S64)
- Changed output: tests/golden/kitchen/check-form.ozen | debug.ast.rules | the options block is written options NAME : TYPE, so the rules the parse used name options where they named kitchen (S64)
- Changed output: tests/golden/kitchen/check-fuel.ozen | debug.ast | the options block is written options NAME : TYPE, so the AST prints an Options node where it printed Kitchen (S64)
- Changed output: tests/golden/kitchen/check-fuel.ozen | debug.ast.no-spans | the options block is written options NAME : TYPE, so the AST prints an Options node where it printed Kitchen (S64)
- Changed output: tests/golden/kitchen/check-fuel.ozen | debug.ast.rules | the options block is written options NAME : TYPE, so the rules the parse used name options where they named kitchen (S64)
- Changed output: tests/golden/kitchen/check-many.ozen | debug.ast | the options block is written options NAME : TYPE, so the AST prints an Options node where it printed Kitchen (S64)
- Changed output: tests/golden/kitchen/check-many.ozen | debug.ast.no-spans | the options block is written options NAME : TYPE, so the AST prints an Options node where it printed Kitchen (S64)
- Changed output: tests/golden/kitchen/check-many.ozen | debug.ast.rules | the options block is written options NAME : TYPE, so the rules the parse used name options where they named kitchen (S64)
- Changed output: tests/golden/kitchen/check-no-code.ozen | debug.ast | the options block is written options NAME : TYPE, so the AST prints an Options node where it printed Kitchen (S64)
- Changed output: tests/golden/kitchen/check-no-code.ozen | debug.ast.no-spans | the options block is written options NAME : TYPE, so the AST prints an Options node where it printed Kitchen (S64)
- Changed output: tests/golden/kitchen/check-no-code.ozen | debug.ast.rules | the options block is written options NAME : TYPE, so the rules the parse used name options where they named kitchen (S64)
- Changed output: tests/golden/kitchen/check-operand.ozen | debug.ast | the options block is written options NAME : TYPE, so the AST prints an Options node where it printed Kitchen (S64)
- Changed output: tests/golden/kitchen/check-operand.ozen | debug.ast.no-spans | the options block is written options NAME : TYPE, so the AST prints an Options node where it printed Kitchen (S64)
- Changed output: tests/golden/kitchen/check-operand.ozen | debug.ast.rules | the options block is written options NAME : TYPE, so the rules the parse used name options where they named kitchen (S64)
- Changed output: tests/golden/kitchen/check-package/crew.ozen | debug.ast | the options block is written options NAME : TYPE, so the AST prints an Options node where it printed Kitchen (S64)
- Changed output: tests/golden/kitchen/check-package/crew.ozen | debug.ast.no-spans | the options block is written options NAME : TYPE, so the AST prints an Options node where it printed Kitchen (S64)
- Changed output: tests/golden/kitchen/check-package/crew.ozen | debug.ast.rules | the options block is written options NAME : TYPE, so the rules the parse used name options where they named kitchen (S64)
- Changed output: tests/golden/removed/kitchen-typed-options.ozen | * | new golden: kitchen NAME : TYPE with a type that extends Options is SYN018 naming options, where the range start read it as an options block and options NAME : TYPE was SYN003 (S67)
- Changed output: tests/golden/removed/alias-spec.ozen | * | new golden: an alias of Mixture or Assembly, alone or a candidate, is SYN018 naming dish, beside aliases of a state, a part and candidates that pass (S69, S70)
- Changed output: tests/golden/dish/reserved-names.ozen | * | new golden: a user's type Pick, enum ServeTemp and trait Seasoning are NAM024 (S98)
- Changed output: tests/golden/dish/value-after-menu-step.ozen | * | new golden: a step in the menu keeps a value of a dish, and a combine makes a food of no dish (S99)
- Changed output: tests/golden/actions/freeze-misuse.ozen | * | new golden: freeze of a food without temp is TYP027 and for 0 s TYP012 (S104)
- Changed output: tests/golden/actions/freeze-misuse.ozen --kitchen small | * | new golden: a kitchen without a Freezing unit is KIT002 for freeze (S104)
- Changed output: tests/golden/dish/ingredient-name.ozen | * | new golden: a dish named like an ingredient of the std overrides it, and the ingredient then names the dish (S107)
- Changed output: tests/golden/dish/entry-unplated.ozen | * | new golden: a recipe run as the entry is not plated, so serve: and liquid: are not judged (S108)
- Changed output: tests/golden/dish/entry-unplated.ozen --entry salad | * | new golden: the recipe of a chilled dish run as the entry is not judged by serve: (S108)
- Changed output: tests/golden/dish/entry-unplated.ozen --entry soup | * | new golden: the recipe of a liquid dish run as the entry is not judged by liquid: (S108)
- Changed output: tests/golden/dish/field-values.ozen | * | new golden: liquid takes a Bool and a range of concentration is closed, TYP015 otherwise (S102)
- Changed output: tests/golden/dish/dish-names.ozen | * | new golden: a dish named inside a dish is TYP029, and a dish in a tuple result is judged at the make, by its food, a key that matches no leaf (0 %) and its check, in the order of the codes (S103, S111, S112)
- Changed output: tests/golden/bundle/dish-bundled.ozen | * | new golden: a bundle file judges its dish's liquid, concentration, serve and check, the check's code without the package's prefix (S86)
- Changed output: tests/golden/dish/entry.ozen --entry sliced | * | new golden: the recipe run as the entry with its own 2 servings fails the dish's check on servings (S87)
- Changed output: tests/golden/dish/check-levels.ozen --warn hearty | * | new golden: --warn selects a dish's check by its name (S52)
- Changed output: samples/dishLunch | * | new sample: a miso soup and a chilled tofu that name dishes (S100)
- Changed output: samples/dishLunch/dishes.ozen | * | new sample: the dishes of dishLunch, read as a file of their own (S100)
- Changed output: samples/dishLunch --kitchen home --entry lunch | * | new sample: the soup's share of miso is a possible violation (TYP041 as an info), and the chilled tofu waits in the fridge (S100)
- Changed output: samples/dishLunch --kitchen home --entry lunch --strict | * | new sample: with --strict the possible violation is a warning (S100)
- Changed output: tests/golden/dish/concentration-unitless.ozen | * | new golden: a share of concentration written without % is TYP015 and not judged, and one in g, ml or pcs TYP001 (S109)

---

## 10. Risks

- **R1. `season` with a seasoned food or a seasoning not written by mass**: `absorbs:` sums by mass, so a food
  counted in `pcs` without `unitWeight`, and a seasoning written by volume without a `density` (`salt: 1 tsp`) or in
  `pcs` without a `unitWeight`, becomes `TYP002` when seasoned (S38). No tracked input does so at the range start
  (§3); a user's recipe may, and the reference says how to give the food a mass (P5-1, and the seasoning's case at
  P5-3).
- **R2. A tool that walks an axis's sections**: D17 adds sections to the members of three axes; a check of
  `tools/stdcheck` that walks sections as an ingredient's data would read the slots' types as values. P3-6 confirms
  (§3.1); if the fix would touch the frozen `tools/vocabcheck`, D17 moves to plan 6.
- **R3. A dish checked twice at one plate**: a dish's `liquid`, a single liquid food and the estimates' flow could
  report one plate two or three times. S22, S89 and the goldens of P2-4 pin one report per plate.
- **R4. The rename meets the open worktrees**: `.claude/worktrees/` hold old copies naming `dish.c`; they are not
  tracked, and `G-DT-ENTRY-NAMES` greps tracked files only.
- **R5. Time**: `G-CORE-OOM` is already 1.6 times slower than before plan 3 (§3), and the dish adds a share and a
  check per `make`; `G-DT-TIME` measures the two commands of §5, not the OOM test. The CI job `linux`'s time is read
  at each phase gate; above 45 minutes, the cost is measured and the share computed once per value.
- **R6. A cold dish never chilled in the ledger**: a jelly set in a fridge by a hold, not by `chill`, is `TYP042`
  (S43); the error's message names `chill`, and the language reference says so (P5-1).
- **R7. New written-type errors in existing goldens**: P2-1 reports names and values that aliases and result types
  dropped in silence; a golden whose subject is something else gains a line. P2-1 counts them (§3.1) and lists each in
  §9.
- **R8. Names users already write**: the std's new names reach users' files: an action `freeze` of one's own now
  overrides the std's (`NAM006`, five goldens in §9), and a user's `type Pick`, `enum ServeTemp` or `trait Seasoning`
  is `NAM024` (S98). Among the tracked inputs only those five goldens and `dish/reserved-names` write them (found at
  P5-3); a user's recipes may.
