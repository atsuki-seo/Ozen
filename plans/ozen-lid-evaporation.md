# The lid and evaporation: a simmer's lid written, and a liquid that boils away (plan 8)

- Written: 2026-12-16
- Source: the owner's scope for plan 8, decided as recommended: the two models plan 5 left out to keep the
  language's outputs unchanged, the lid (plan 5's D14, `df4497c2:plans/ozen-estimates-models.md`; plan 3's D19,
  `b0ccedbc:plans/ozen-ledger-safety.md`) and evaporation (plan 5's D15), designed again as a change of the language.
  Plan 7 (`ozen-judgment-repairs.md`, now a line of `plans/README.md`) named them in its "Out of scope" as plan 8. Facts
  of the campaign outside the repository are cited as "findings" (the campaign's list of defects found outside a
  plan's scope); probes written for this plan are cited as "probe `p8now/NAME`", kept in a scratch folder, not in the
  repository.
- Repository: `atsuki-seo/Ozen`, on `main`, after plan 7 and its release `0.7.0`.
- Rules: `.rulesync/rules/overview.md` (language, layers, "every new check runs at a gate", plans, publishing),
  `docs/gates.md` (goals, tiers, the comparison of outputs, releases), `reference/estimates.md` (the estimates' layer).
  The standing goals of the earlier plans are prerequisites and are not redefined here.

## 0. How to read this plan

- This plan changes the language in two places and adds one model to the estimates. Every output that differs
  between the range start and `HEAD` is a `- Changed output:` line of §9 with its reason, and nothing else differs
  (`G-LE-SAME`); the folders the plan does not touch are listed in `G-LE-SURFACE`.
- It has three parts, ordered by what they depend on (D4). **An absent argument** (Phase 1): a recipe that leaves out
  an argument whose default is `none` states nothing, so `--record` asks nothing for it (D7); the comparison of
  outputs learns to accept a difference that is only a given text (D3). **The lid** (Phase 2): `simmer` takes
  `lid: Lid? = none`, written `lid: covered` or `lid: uncovered`, and a rendered recipe says it (D5, D6, D8, D9).
  **Evaporation** (Phase 3): an uncovered `simmer` whose written time is longer than its liquid can last is `EST015
  liquidBoilsAway`, a warning of the estimates, from the package's `evaporationRate` (D10 to D15). Phase 4 audits,
  raises the versions, releases `0.8.0` and ends.
- Each task ends in a command whose result decides it. The goals `G-LE-*` (§5) check only what the plan reaches;
  they run by hand and leave with this file. A rule that outlives the plan is a row of `ci/goals.tsv` (§5.1).
- Every decision of §2 was decided by recommendation, with its reason; none is left open. The ones a later reading
  may overturn are named in the report that hands this plan over (D6's optional lid, D7's rule for `none`, D10's
  "a lid that is not written is not judged", D11's provisional rates).
- A mutation check is kept as a self-test case, or as one line of the commit message when it breaks the
  implementation. §9 holds only the range start, the phase gates, the changed outputs and the end.
- Words: a **free liquid** of a step is a leaf of the food the step heats that is runny (`ozni_sema_runny`: a
  `Liquid` that is not frozen or foamed), as the rise of plan 5's D10 reads it; the **boil-away time** of a step is
  the time its free liquids take to evaporate at the step's heat (D10); the **estimates' places** are those of plan
  7's D10.

---

## 1. Goal and scope

**Goal.** A cook can write whether a simmering pot is covered, and the written lid reaches the IR, the steps, the
record and the rendered recipe. A recipe that does not write it stays as it is: no new error, no new warning, the
same rendered text and, under `--record`, no new `REC002`. When a recipe says a pot simmers uncovered for longer than
its liquid can last, the estimates say so with a warning, and that warning decides no type and no error. The release
`0.8.0` carries the two.

### In scope

- **The lid** (plan 3's D19, plan 5's D14): `enum Lid { uncovered, covered }` in the std and an argument `lid: Lid? =
  none` of `simmer` (D5, D6); a default `none` that `--record` does not ask for (D7); the inputs left as they are (D8);
  the words of the lid in both languages (D9).
- **Evaporation** (plan 5's D15): the package's `property evaporationRate` with its checks (D11), the code `EST015
  liquidBoilsAway` for an uncovered `simmer` whose written time outlasts its liquid (D10, D12), within the layer rule
  (D13), with a search for a source of the rate (D14) and an oracle (D15).
- **The comparison's `except`** (D3): a reason of `scripts/compare-outputs.py` that accepts an output only when its
  difference is a given text, so that the lines of §9 for the lid say exactly what changed.
- **The release** `0.8.0` and the estimates' next minor version at the end (D2).

### Out of scope (why)

- **The readability candidates C26 to C28**: they stay rows of `plans/ozen-authoring-support.md`.
- **The human judgements** of plan 6's §8 (the judging sheet, a dish's specification, recipes from outside): a
  person's reading; this plan hands on only what it changes (§8).
- **A lid for other actions** (`boilFromCold`, which plan 3's D19 named, `boil`, `parboil`, `deepFry`, `cookRice`): D5.
- **A lid ajar** (plan 3's D19's `ajar`): D5.
- **What a lid does to a time**: a covered pot comes to the boil sooner, but the rise of plan 5's D10 and the times of
  the heating model do not read the lid (D5). The lid decides only whether evaporation is judged.
- **Evaporation in the ledger**: the amounts, the volumes and the concentration of a dish (`TYP041`) are the
  language's and do not see evaporation (`reference/language.md:490`, `docs/concept.md:814`); an estimate may not
  change them (the layer rule). A reduced sauce is not modelled.
- **The evaporation of steps in a row**: each step is judged alone (D10); the ledger does not lower a liquid by its
  evaporation, so a second step does not know what the first lost.
- **A step with `until:` and no time** is not judged for evaporation: its time is itself an estimate (D10).
- **A lid that is not written** is not judged as uncovered (D10); the alternative is named in §8.
- **Rewriting the samples or the goldens with a lid** (D8).
- **The campaign's evaluation tools** (`$EVAL/eval.sh`): no sample and no rewrite of the evaluation writes a lid, so
  the evaluation's tables cannot move with this plan; not run (R6).

---

## 2. Decisions

### D1. Where to work, commits and pushing [decided]

- **Decision:** on `main`, as `.rulesync/rules/overview.md` says. Each phase ends with a gate that runs
  `scripts/goals.sh --push-local`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads the CI runs of the push
  before the next phase. Expected outputs and the code that produces them are separate commits (`G-REPO-SEPARATION`);
  a new test fails at the parent of the commit that makes it pass (`G-REPO-RED-FIRST`); a new golden that is green
  when added is a commit of its own, named in `scripts/red-first-exceptions.txt` in a later commit, as plan 7's D1
  did. (2026-12-16, settled by the repository's rules and plan 7's D1.)

### D2. Version and release [decided]

- **Decision:** the std changes (D6: `simmer` gains a parameter, the std gains `enum Lid`), so `VERSION` and
  `stdlib/package.ozen` go from `0.7.0` to `0.8.0` by `scripts/bump-version.sh 0.8.0`, in the commit `Release 0.8.0`
  after the last `G-LE-SAME`; the tag `v0.8.0` at that commit runs `.github/workflows/release.yml`, and
  `G-REPO-RELEASE-PUBLISHED` (its `publish` job) and `gh release view v0.8.0` confirm it. The package `estimates`
  gains a property (D11), so its version goes from `0.3.0`, which plan 7 left (§3), to the next minor, `0.4.0`, in
  one commit before the release commit and after the last `G-LE-SAME`, with the two
  lines of `reference/estimates.md` and the bundle header of `cli/README.md` that print it, as plan 7's D2 did.
  `schemas` and `bindings` do not change (§3). (Decided by recommendation, 2026-12-16; reason: a new parameter and a
  new name of the std are additions a minor version says; no recipe that passed at the range start fails after it
  (D8), so no major version; bumping after the last comparison keeps the comparison from listing every output that
  prints a version, as plans 5 to 7 did.)

### D3. Goal prefix, range start, the comparison and the form of the goals [decided]

- **Decision:** the goals are `G-LE-*`; the range start is the `HEAD` of `origin/main` just before the commit that
  starts this plan, recorded in §9 (`c8b854e5`, the commit that ended plan 7). `G-LE-SAME` compares the range start's build on the inputs of a worktree of the range start with
  `HEAD`'s build on `HEAD`'s inputs, over `tests/golden`, `samples` and `renderers/test/inputs`
  (`scripts/compare-outputs.py --base-inputs`), with the `- Changed output:` lines of §9 as its `--changed` file.
  `scripts/compare-outputs.py` gains a reason of its own: a reason that begins with `except REGEX: ` (the regular
  expression ends at the first colon followed by a space and holds no ` | `) accepts an output only when removing every match of
  `REGEX` from the second build's output, each part of it (stdout, stderr, the files it writes), gives the first
  build's output exactly; otherwise the output is reported as `differ:`, as a line `info-only` that does not hold.
  A run that differs counts only for the one most specific line that names it (the exact line, then `* | PATH`, then
  `CONTEXT | *`, then `* | *`, the rule plan 7 left in the tool), so an `except` line that does not hold is not passed
  on to a wider line: a new golden of Phases 2 and 3, whose outputs at the range start are other errors (`NAM013` of
  `lid`), gets an exact line `CONTEXT | PATH | REASON` for each of its paths that an `except` line names, beside its
  `CONTEXT | *` line for the other paths, and a `CONTEXT | *` line that no run counts for is stale and is left out.
  The lid's lines of §9 use it, path by path, so that the 427 contexts whose arguments print the lid (§3) are each
  checked to differ only by it. `G-LE-SURFACE` wants no change in the folders the plan does not touch and, in `core/`,
  none outside the files of §4.11. `G-LE-LANG` compares the phase gate P2's push with `HEAD` on the paths with the
  estimates off (D13). `G-LE-TIME` times the range start on its own inputs. The plan's goals run by hand at the tasks
  and the phase gates; none is a row of `ci/goals.tsv`, and they leave with this file. (Decided by recommendation,
  2026-12-16; reason: the form of plan 7's D3, which ran green through its gates; a line `* | debug.ir` alone would
  accept any change of the IR of every input, and a line per context and path would be about 3,060 lines (§3), while `except`
  states the one change the lid makes and fails on any other; it is the same kind of rule as `info-only`, which plan
  5 added for the same reason, and its self-test cases make it a standing part of the tool.)

### D4. Order of the stages [decided]

- **Decision:** an absent argument and the comparison's `except` (Phase 1: D7, D3) → the lid (Phase 2: D5, D6, D8,
  D9) → evaporation (Phase 3: D10 to D15) → the audit, the versions, the release and the end (Phase 4: D2, D16). Each
  phase ends at a gate (D1). (Decided by recommendation, 2026-12-16; reason: D7 first, so that no commit of the range
  makes a `simmer` of a recipe an error under `--record`, and `except` before the first output that needs it; the
  lid before evaporation, which reads it; Phase 2 changes the outputs of every `simmer` and Phase 3 changes none of
  them (no input writes a lid before Phase 3's goldens), so Phase 3 is measured against Phase 2's gate with the
  estimates off (`G-LE-LANG`); the release reads every earlier result.)

### D5. What plan 8 does and leaves [decided]

- **Decision:** the lid is an argument of `simmer` only, with two values, `uncovered` and `covered`. `boilFromCold`,
  which plan 3's D19 named, `boil` and `parboil` (their water is drained: `separates: water`), `deepFry`, `fry` and
  `cookRice` take no lid; `simmer(…, lid: covered)` is the only place a lid is written. The lid decides only whether
  evaporation is judged (D10): it changes no type, no state, no amount, no time of a step and no schedule, and the
  rise of a liquid (plan 5's D10) and the heating model do not read it. The items of §1's "Out of scope" are left as
  they are and named in §8 where a person decides them. (Decided by the owner, as recommended, 2026-12-16: the scope;
  the details decided by recommendation: `boilFromCold` has no `heat` argument, so the estimates have no rate for it
  (the rate is keyed by `Heat`, D11) and a lid there would be a value no code reads; a third value `ajar` would need
  a datum of its own (a share of the uncovered rate) that no source gives, and an enum of the std gains a value later
  without breaking a recipe; a lid's effect on the rise is a second model with no datum either.)

### D6. The notation of the lid [decided]

- **Decision:** the std declares

  ```ozen
  enum Lid { uncovered, covered }
  action simmer(x: Food, time: Time in 0 s<.., heat: Heat = low, lid: Lid? = none) -> x<doneness: done> {
    uses HeatSource<stovetop>, Pot
    takes time @unattended
    leaves: x on Pot
  }
  ```

  with `enum Lid` placed after `enum Preference` (`stdlib/prelude.ozen:851`), after the actions, so that no line of
  an action moves (§3: `actiondef/duplicate` names `mix`'s line 791). A recipe writes `simmer([onion, water], 20 min,
  lid: covered)`. `lid: none` written is the same as no lid. A value of no enum (`lid: ajar`) is `NAM001`, a value of
  another enum (`lid: low`) `TYP013 axisValue ["Lid", "low"]`, a string `TYP015`, and `lid:` on another action
  `NAM013 unknownArgument` (probe `p8now/lid3` on the prototype). A project's own `enum Lid` is `NAM006
  localOverride` (an info), and the std's `simmer` keeps the std's values (probe `p8now/lid4`). The name `uncovered`
  is also the text of a line's status in the record's coverage (`core/src/record_out.c:109`), which `G-CORE-LANG-ITEMS`
  then reads as a literal of a std name: P2-1 gives it a line of `scripts/lang-items-allow.txt`, as `none` and `on`
  have, since the core names the status there and not the value of `Lid` (found at P2-1). (Decided by
  recommendation, 2026-12-16; reason: plan 3's D19 chose `lid: Lid = uncovered`, but a default value states for every
  recipe a lid it did not write, which plan 5's D15 refused for evaporation, and `--record` asks every `simmer` for a
  default (`REC002 ["simmer", "lid", "uncovered"]`, probe `p8now/lid1`), a new error in every recorded recipe; an
  optional lid with `none` says "the recipe does not say", which is what the 442 inputs that name `simmer` or
  `boilFromCold` mean (§3); the values avoid `on` and `off`, whose phrase keys mean the options (plan 2's D25), and
  `open`, which reads as a state of a food (`shell: open`).)

### D7. The record of an absent argument [decided]

- **Decision:** with the record checks on, a call in a recipe that leaves out an argument whose parameter is of an
  optional type (`T?`) with the default `none` gets no `REC002 defaultArgument`, and the record has no slot for that
  argument: nothing gives it a value, so there is nothing to record. The rule is the core's, for every action, the
  std's or a project's, and for every optional type (`Lid?`, `Heat?`, `Length?`), with one exception: the parameter
  that gives a step its time (`Time`, the `dur` mask of the call) keeps its `REC002`, its slot and its origin as at
  the range start, since the origin of the step's time and the estimate of an `until:` step are read from that slot
  (`rslot_call`, `core/src/sema.c:4229`–`:4248`). A default other than `none` keeps its `REC002` and its slot with the
  origin `definition`: `time: Time? = 1 min` (`record/default-ranged`), `flame: Flame = weak`
  (`record/default-every-dimension`), and a value named `none` of an enum that is not optional, `mode: Cleanup = none`
  (`enum Cleanup { none, beforeMeal, afterMeal }` of the std). A written `lid: none` is `stated`, with its slot.
  Without `--record`, nothing changes. The check is in `core/src/sema.c`: the `REC002` of the call's defaults
  (`:4571`) and the slots of a call (`rslot_call`). (Decided by recommendation, 2026-12-16; reason: `REC002` asks a
  recipe to write a value its definition supplies, and `none` of an optional type supplies no value; the audit found
  that a slot with the origin `null` is a fault of `G-API-SCHEMA` (`scripts/check-record-origins.py:66`–`:77`, read by
  `scripts/rules_build.py:231`–`:233`) unless a `REC` error stops the recipe, and 10 goldens of `tests/golden/record`
  hold a `simmer` that is not stopped, so a slot is left out rather than given `null`, which also leaves every record
  output of the range start's inputs unchanged; keeping the slot with `definition` would say a definition gave a value
  it did not; the type is read, not the name `none`, since the prototype's test of the name alone dropped the
  `REC002` of `mode: Cleanup = none` (audit probe `cl`); the alternative, a mark on the std's parameter that exempts
  it from the record, would add a word to the language for one parameter.)

### D8. The existing inputs and the outputs that print arguments [decided]

- **Decision:** no input is rewritten: every `simmer` of the samples, the goldens, the renderer inputs and the
  documents keeps meaning "the recipe does not say whether the pot is covered", gets no new diagnostic with the
  estimates on or off and with `--record`, and renders the same text. The outputs that print a step's arguments print
  the new one as they print every default (`prev=none` of a project's `trim` at the range start, §3): the IR's
  `lid=none`, the JSON's `{"name":"lid","value":"none"}` in `ir` and `steps`; the record has no slot for it (D7), so the
  record's outputs do not change; the outputs that print the std's definitions print `enum Lid` and the parameter. Each is a line of
  §9, written by P2-1: the definitions by path (`* | PATH`), the arguments by path with `except` (D3). The three
  examples of `reference/language.md` that print an IR with `simmer` (`:1003`, `:1282`, `:1608`) take the new text (`G-DOCS-EXAMPLES`). `spec/vocab/actions.yaml` keeps `simmer` without the
  lid: `spec/vocab` is frozen (`G-VOCAB-FROZEN`) and no gate compares its parameters with the std's (plan 7's §3).
  (Decided by recommendation, 2026-12-16; reason: the owner asked that a `simmer` without a lid becomes no new error;
  a default of `none` (D6, D7) gives exactly that with no rewrite; a sample written with a lid would state for its
  source what the source may not say; printing `lid=none` keeps the rule that the IR prints every argument, which
  `debug ir` and the bindings read.)

### D9. The words of the lid [decided]

- **Decision:** the renderer gives each argument whose value is a name its value as `NAME-kind`, as it gives a food's
  kind (`renderers/lib/recipe.mjs`, `stepValues`; `renderers/tools/phrases-check.mjs:35` already allows
  `PARAM-kind` for every parameter), and the phrases of `simmer` choose their sentence by `$lid-kind`:

  ```ftl
  action-simmer = { $lid-kind ->
      [covered] Cover and simmer { $x } over { $heat } heat for { $time }
      [uncovered] Simmer { $x } uncovered over { $heat } heat for { $time }
     *[other] Simmer { $x } over { $heat } heat for { $time }
  }
  ```

  with `.next` and `.until` in the same form, and in Japanese `{ $x }にふたをして{ $heat }で{ $time }煮込む` and
  `{ $x }をふたをせずに{ $heat }で{ $time }煮込む`, the other branch as at the range start. No `value-uncovered` or `value-covered` is added:
  the sentences choose by `$lid-kind` and never print the value, and `phrases-check.mjs` asks a `value-*` phrase only
  for an axis's values (`:34`). A `simmer` without a lid renders as at the range start, so
  `renderers/test/expected` does not change. (Decided by recommendation, 2026-12-16; reason: a cook must read the lid
  the recipe writes; a select on the formatted value would compare Japanese words with English keys, while the
  value's name is the same in both; `-kind` is the renderer's existing way of letting a phrase choose by a value, so
  `phrases-check` needs no change; the wording is §8's.)

### D10. The evaporation model and which steps it judges [decided]

- **Decision:** a step of an action with a parameter whose type is the std's `Lid` (optional or not), whose argument
  is `uncovered`, with a written time, is judged; with the estimates on, the estimates compute its **boil-away time**
  `B`: the volume `V` of its free liquids (the sum of the volumes the ledger gives, `ozni_sema_to_volume`) divided by
  the value of `evaporationRate` for the step's `heat` (the argument whose parameter is the std's `Heat`, plan 5's
  D10), plus the rise of the step's liquids where the time of `until:` would add it (no leaf heated, every liquid
  below `boiling`: `rise_of`, `core/src/estimate.c:245`). When the written time's lower end, rounded down to a whole
  second, is above `B`'s upper end, rounded up to a whole second, the step is `EST015 liquidBoilsAway` (D12), a
  warning, at the step. Nothing is reported: for a lid `covered` or not written (`none`); for a step with `until:`
  and no time (a step with a time and `until:` is judged by its written time); for a step without a free liquid, with
  a free liquid whose volume is unknown, whose heat has no usable value in `evaporationRate` (D11), or whose
  arithmetic overflows, the rise's included (an overflow of the rise is told apart from no rise: a heated leaf, no
  cold liquid, or a heat that `riseTime` does not give add no rise and the step is judged without it); for a step
  whose foods without the trait `Liquid` may weigh more than its free liquids hold, a gram counted as a millilitre
  (the upper end of the summed mass of those whose mass is known above the lower end of the free liquids' volume):
  such a pot is wet mostly with what its foods give out, as tomatoes do, which the ledger does not count, so the
  estimates do not warn (P4-1); with the estimates off. `Oil` does not boil away: an oil is not a free liquid of the
  volume `V`, though the rise still reads it; a `Sauce` stays a free liquid and a frozen liquid is neither a free
  liquid nor a food of that mass. With `--record`, the step is judged as without it (a written lid and
  a written time are stated values). A step gets at most one `EST015`. A parameter named `lid` of another enum is no
  lid; a project's action with a parameter of the std's `Lid` under another name is judged. The request is made
  beside the call of `ozni_sema_written_time` (`core/src/sema.c:4830`), from the same written time and the food the
  step heats, but whether or not a leaf's `doneness` rises (`ozni_sema_written_time` makes its request only when one
  does, `core/src/state.c:1323`–`:1327`, and a pot already heated raises none), only when the estimates are on, as
  the requests of plan 5's D11 and D13 are. Each step is judged alone: two uncovered steps in a row whose times
  together outlast the liquid give nothing, since the ledger does not lower the liquid's volume (§1). The volume is
  the ledger's, so `--servings` scales it with the amounts; the kitchen's calibration of a heat source is not read, as
  the rise does not read it. A written `lid: none` is no lid. Example
  (with D11's values): an onion `cut(slice, 3 mm)` simmered uncovered with `500 ml` of water at `heat: low`: `V =
  500 ml`, `500 ml ÷ 2..8 ml/min = 62.5..250 min`, the rise `0.5 L × 8..15 min/L = 4..7.5 min`, `B = 66.5..257.5
  min = 3990..15450 s`; for `258 min` (`15480 s`) it is `EST015 ["simmer", "15480 s", "3960..15480 s"]` (`B` printed
  rounded outward to whole minutes, D12); for `257.5 min` or `250..260 min`, nothing. The same onion already simmered (a heated pot): no rise, `B = 3750..15000 s`.
  (Decided by recommendation, 2026-12-16; reason: the owner's scope, "an uncovered `simmer` whose liquid is estimated
  to run out"; definite only, as `EST013` and `EST014` (plan 5's D11, D13), since the rate is provisional; a lid that
  is not written is not judged, as plan 5's D15 refused to state for a recipe what it did not write: the estimates
  guess what a recipe leaves out of its times and amounts, while a lid is a cook's choice the language now lets the
  recipe say (the alternative, judging an unstated lid as uncovered, is §8's: at D11's rates it adds no warning to
  any sample, §3); the step's own written time, not an estimate, because a time estimated from a heating model would
  judge an estimate with an estimate; the rise because the liquid does not boil away before it boils, and adding it
  only makes `B` longer, so fewer and surer warnings.)

### D11. The property `evaporationRate` and its checks [decided]

- **Decision:** the package declares `property evaporationRate = { low: 2..8 ml/min, medium: 5..15 ml/min, high:
  10..30 ml/min } @source(provisional)` in `estimates/prelude.ozen`, a `Volume / Time` for each value of `Heat`, read
  by name through a lang item of `core/src/estimate_items.def`. It is checked as `riseTime` is (plan 5's D16), only
  with the estimates on: a key that is no value of `Heat`, or written twice (at its second), is `EST003`; a value of
  another kind or dimension, or a property that is not a record, `EST004`; a value whose lower end is not above 0
  `EST008`; a range written from high to low `EST011`; such a value is not used, and a step that would read it gets
  no `EST015`. A project's `property evaporationRate` replaces the package's (`EST007 estimatesOverride`). A bundle keeps
  a project's `evaporationRate` as it keeps its `riseTime` and `waitLimit` (`take_estimates`, `core/src/bundle.c:133`,
  which names the properties the estimates read). `ozen debug std-check` runs the same checks on the package. The property has the phrase `property-evaporation-rate` in both
  languages. `G-CORE-ESTIMATES-SEPARATE` refuses the name under `stdlib/` (the rule `estimates-separate` of
  `scripts/rules_core.py`, with a case of `scripts/test-rules-core.sh`). Like every name of the package, it is seen
  only in the estimates' places (plan 7's D10): a project's `property r = evaporationRate` is `NAM001`, with the
  estimates on and off. (Decided by recommendation, 2026-12-16; reason: the rise's form, so the checks, the codes
  and the override are those the package already has and no code is added for them; a rate keyed by `Heat` folds the
  burner's power and the pot's area, which no layer holds, into a provisional range, as `riseTime` folds the power;
  the values are wide and consistent with `riseTime`: the power that brings a litre to the boil in `riseTime`'s time
  evaporates at most about 18, 37 and 50 ml a minute at low, medium and high if all of it went to evaporation (§3),
  and a simmer loses less; a `Volume / Time` because a source, if one is found (D14), states a volume lost in a time.)

### D12. The code `EST015` [decided]

- **Decision:** the registry gains `OZNI_DIAG(EST015, EST, liquidBoilsAway, WARNING)` after `EST014`
  (`G-CORE-DIAG-APPEND`), with the arguments: the action, the written time in whole seconds rounded outward as
  `ASM010`'s (`ozni_estimate_seconds`), and the boil-away time rounded outward with each end of a minute or more at a
  whole minute and a shorter end at a whole second (`ozni_estimate_minutes`, P4-1), so that a renderer prints it in
  the unit of a written time (`66..258 min`, not `3990..15450 s` beside `258 min`); the comparison still reads `B` to
  the second, so the printed upper end may equal the written time (§8). Its phrase, `diag-liquid-boils-away`: "{ $arg1 }
  uncovered for { $arg2 } boils its liquid away, which lasts { $arg3 } by the estimates; cover the pot, add liquid, or
  shorten the time", and in Japanese the same; `renderers/lib/names.mjs` gives its arguments the kinds `['action', 'duration',
  'duration']` (`EST013`'s are `['action', 'ingredient', 'duration', 'duration']`, `:301`), with a case of `renderers/test/em-diag-kinds.test.mjs`; `core/tests/diag-names.txt` gains the
  name; `reference/diagnostics.md` and `reference/ai-guide.md` are regenerated. `EST015` reads no time of the
  schedule, so it is not a line of `core/src/diag_times.def`. (Decided by recommendation, 2026-12-16; reason: one code
  per new fault, as plans 2 to 7 did; the category `EST` is the analysis layer, so `G-API-ESTIMATES-LAYER` lets it
  change; no code of `EST` is an error by default; the volume is left out of the arguments because the core has no
  formatter of a volume for a diagnostic and the step names its liquids.)

### D13. The layer: the variants and the comparison with the estimates off [decided]

- **Decision:** the lid is the language's (a written value of the std, D6); evaporation is the estimates': `EST015`,
  the property and its checks change only the codes of `EST`, as the overview's layer rule says. Three checks hold it:
  `G-API-ESTIMATES-LAYER` (standing) compares every input with the estimates on and off and with its variants, and
  the variant `no-properties` of `scripts/check-estimates-layer.py --make-variants` drops `property evaporationRate`
  with `riseTime` and `waitLimit` (the pattern `PROPERTY`, `:33`; a case of `scripts/test-check-estimates-layer.sh`);
  `no-names` drops it with the other names, as it is written; and `G-LE-LANG` (this plan) wants no difference on the
  seven paths with the estimates off between the phase gate P2's push and `HEAD`, so that Phase 3 changes nothing
  the language prints. (Decided by recommendation, 2026-12-16; reason: plan 5's D3 held its whole range to the paths
  with the estimates off; here Phase 2 changes the language on purpose, so the same rule applies from its gate on.)

### D14. The source of the rate [decided]

- **Decision:** P3-1 searches a source for the three values of `evaporationRate`, under plan 7's criterion (a
  primary source, or a guide: a cooking guide of a government, a public body or a university, whose quote holds the
  value's numbers, D12 of plan 7) or as a calculation (a source of the kind `calculation`, whose `title` names it and
  whose `basis`, the sentence of the calculation, holds the numbers of each value, from parameters that have a source
  of their own, `docs/concept.md`'s order of sources and `tools/stdcheck/sources.py`), and records the search as an entry of `spec/sources/search-log.yaml` dated within
  the range, its `reason` in English, its `covers` naming `property.evaporationRate.low`, `.medium` and `.high`. The
  property carries one `@source`, since the estimates name the source of a property as a whole (`note_source`,
  `core/src/estimate.c:131`): a source is accepted only when it gives the three values, which then take its numbers
  and cite it (`estimates/sources.ozen`: the fields `url`, `title`, `retrieved`, `location` and `quote` of a primary
  source, with `publisher` for a guide, or `title` and `basis` for a calculation); otherwise the property stays
  `@source(provisional)` with the search. The bound of §3 is no calculation in this sense: it reads `riseTime`, whose
  values are provisional, and gives an upper limit, not a rate. (Decided by recommendation, 2026-12-16; reason: `G-STD-SOURCES` refuses a
  provisional value without a search (`provisional without search`), so the search is a part of adding the value;
  the 2026-12 searches of plans 5 and 7 found no source for `riseTime` and none that gives a rate of evaporation, so
  provisional is the likely end.)

### D15. The oracle [decided]

- **Decision:** `scripts/es-oracle.py` gains the cases of `EST015`: for each value of `Heat` with a usable rate, it
  writes an onion `cut(slice, 3 mm)` simmered uncovered with `500 ml` of water, raw and already simmered, for the
  written time just above `B`'s upper end and for `B`'s upper end itself, computes `B` with `Fraction` from the
  package's `evaporationRate` and `riseTime` as D10 says, and wants `EST015` with its arguments for the first and
  nothing for the second; `G-EST-ORACLE`'s least count of cases (`ge=36`, `scripts/rules_build.py:173`) rises by the
  number of new cases. The oracle also checks the package's data as it checks `riseTime`'s
  (`scripts/es-oracle.py:133`): the rates rise from `low` to `high` (each end), and each upper end is below what the
  power of the same heat in `riseTime` evaporates (D11, §3). A case of `scripts/test-es-oracle.sh` breaks the
  expectation, and one breaks the order of the rates. (Decided by recommendation,
  2026-12-16; reason: the expected values are computed apart from the core, from the package's text, as the oracle
  does for `ASM010`, `EST013`, `EST001` and `EST014`, so a change of a rate is checked against the core without a
  golden to rewrite.)

### D16. The end [decided]

- **Decision:** after the release, the last commit writes §9's end, moves this file to a line of `plans/README.md`
  and removes the overview item, with `scripts/rulesync.sh generate`; the goals `G-LE-*` leave with the file; the
  standing goals of §5.1 and the `except` of `scripts/compare-outputs.py` stay. (Settled by the overview's Plans.)

---

## 3. Facts (2026-12-16, at writing; taken again by P0-1 at the range start)

- At writing, plan 7 was in progress (its phase gate P3, `8edff77a`), and the facts were taken with
  `scripts/build-plain.sh` builds of `8edff77a` in a scratch folder. Plan 7 has since ended: `ozen-judgment-repairs.md`
  is a line of `plans/README.md`, the overview lists no plan 7, and the release `v0.7.0` is published with its 4
  assets (`gh release view v0.7.0`). P0-1 took the facts again at the range start, `c8b854e5` (§9), with builds of it
  and of a prototype on a copy of its sources; where they moved, the range start's value is written. `VERSION` and
  `stdlib/package.ozen` are `0.7.0`, and the package `estimates` is `0.3.0`. After `8edff77a`, plan 7 changed
  `core/src/sema.c` (the reading of the list of diners, `ozni_sema_diner_next`; `TYP015` fixed at a `Diner`'s place;
  `AllergenKind`'s place read as vague), which moves every line of it cited here by 48; `scripts/compare-outputs.py`,
  which counts a run that differs only for its most specific line (D3); `tools/stdcheck/sources.py`, which knows the
  kind `calculation` (D14); and `reference/language.md`, whose examples after `:929` moved by 4 lines.
- **The std** (`stdlib/prelude.ozen`): `enum Heat : ordered { low, medium, high }` (`:38`); `simmer(x: Food, time:
  Time in 0 s<.., heat: Heat = low) -> x<doneness: done>` (`:742`); `fry` has `heat: Heat = medium`; `boil`,
  `parboil` and `boilFromCold` have no `heat` and `separates: water`; `deepFry` has `temp`; `enum Cleanup` and `enum
  Preference` are at `:850`–`:851`, after the actions; the file has 929 lines. The only line of the std that an input
  or a document names is `std/prelude.ozen:791` (`mix`, in `actiondef/duplicate`; `git grep -hoE
  'std/prelude.ozen:[0-9]+' -- tests samples reference renderers`). No input names `Lid`, `uncovered`,
  `evaporationRate`, `liquidBoilsAway` or `EST015`; `covered` is a variant's name in `defs/annotation-targets`
  (`git grep -nwE 'covered|uncovered|Lid' -- '*.ozen'`), which the prototype leaves unchanged.
- **At the range start** (probe `p8now/lid2`, at `8edff77a` and again at `c8b854e5`): `simmer([a, water], 10 min,
  lid: covered)` is `NAM013 unknownArgument ["simmer", "lid"]` and `NAM001 ["covered"]`.
- **`REC002`** (`core/src/sema.c:4571`): with the record checks on, an argument left to its default in a recipe's
  body is `REC002 ["ACTION", "PARAM", "DEFAULT"]` when the parameter is a quantity or an enum (`quantity_param`,
  `:8945`, which sees through `?`). Probe `p8now/lid1` (a project's `simmer2(…, lid: Lid = uncovered)` and
  `simmer3(…, lid: Lid? = none)`): `REC002 ["simmer2", "lid", "uncovered"]` and `REC002 ["simmer3", "lid", "none"]`.
  The record's origin of a slot is `arg_origin` (`:4206`), `definition` for an argument left to its default; the
  origin `null` exists (`core/src/record_out.c:9`). No input declares a quantity or enum parameter with the default
  `none`: the inputs with `? = none` are `Food? = none` parameters of projects' actions and a field `host:
  AllergenKind? = none` of an options type (`git grep -n '? = none' -- '*.ozen'`). The IR prints a default `none`
  (`%2 = op trim %1 prev=none`, `tests/golden/cleanup/none.ozen`). Confirmed by P1-1 at the range start:
  `arg_origin` is the only source of an argument's origin `definition` and the `REC002` of `:4571` the only report of
  a default, and the two take the same parameters (`quantity_param`); a dry run does not evaluate a default, so a
  default `none` is read from the parameter's default node (a `Name` `none` under `optional_type`, as `check_value`
  reads it, `:2505`), not from the value `V_ENUM` of `:4417`. A step's `time: Time? = none` left out is `REC002
  ["ACTION", "time", "none"]` with the slot `definition`, with `until:` (and `SCH012`) and without it.
- **The prototype** (first a scratch clone of `8edff77a` with `enum Lid` after `enum Heat`; taken again by P0-1 on a
  copy of the range start's sources with `enum Lid { uncovered, covered }` after `enum Preference` (D6), `lid: Lid? =
  none` on `simmer`, and, for a parameter of an optional type whose default is `none` and that is not the step's
  time, no `REC002` and no record slot (D7); probe `p8now/proto`): `compare-outputs.py` against the range start's
  build: `compare: 2505 contexts, 78740 runs, 16052 differ, 0 allowed, 0 stale` in 1722 contexts, in 2 min 18 s. By
  path: `check.emit-signatures`, `check.emit-definitions`, `check.emit-all`, `check.mask-bindings`,
  `check.mask-bindings-types` and `check.mask-golden-json` 1721 contexts each, `debug.definitions` 1467, `render`
  1192 (it prints the renderer's input, with the definitions), `debug.ir`, `debug.ir.estimates-off`, `check.emit-ir`
  and `check.json.estimates-off` 427, `check.emit-steps` 426, `build`, `build.sarif` and `build.estimates-off` 290,
  62 runs of 22 commands as written in goldens (`as-written: debug ir` 23 runs, `check --format json --emit ir` 11,
  …; three of them, 6 runs, print only definitions: `check --format json --emit definitions`, `debug definitions`,
  `check --format json --emit signatures`; the other 19, 56 runs, print a step's arguments), and `<global> |
  debug.embedded-std`. `actiondef/duplicate` differs only in the paths of the definitions, as every context does:
  its `via std/prelude.ozen:791` stays (the draft's prototype, with the enum before `mix`, moved it to `:792`). The
  texts that differ in the arguments: ` lid=none` in the IR's text (`debug ir`, `build`'s `ir.txt`) and
  `,{"name":"lid","value":"none"}` in the JSON's `args` (`ir`, `steps`); every line that the 3,060 runs of those paths
  add holds one of the two. No path of the record differs (`debug.record`, `check.record.json`, `check.emit-record`,
  and `check.record`, which the draft's prototype changed in 375 contexts with a slot `{"slot":"argument",
  "origin":"definition",…,"name":"lid"}` and a line `  argument %N lid definition`), and no path that prints
  diagnostics (`check`, `check.json`, `check.record`, …) differs. 442 `.ozen` files of `tests/golden`, `samples` and
  `renderers/test/inputs` name `simmer` or `boilFromCold` (`git grep -l`, as at `8edff77a`); the 12 samples (`T1`,
  `T2`, `T3a`, `T3b`, `T4`, `curryRice`, `dishLunch`, `menuA` to `menuE`) are among the contexts.
  `record/default-ranged` and `record/default-every-dimension` keep their `REC002`. On the prototype, `lid: ajar` is
  `NAM001 ["ajar"]`, `lid: low` `TYP013 ["Lid", "low"]`, `lid: "covered"` `TYP015 ["Lid", "String"]`, `boil(…, lid:
  covered)` `NAM013 ["boil", "lid"]` (probe `p8now/lid3`); a project's `enum Lid { open, shut }` is `NAM006
  localOverride ["Lid", "std.prelude"]` and `simmer(…, lid: covered)` passes (probe `p8now/lid4`), at `8edff77a` and
  at the range start.
- Confirmed by P2-1 (§3.1): with the std's change on `HEAD`, `compare-outputs.py` against the range start gives,
  outside P1-1's and P2-1's new goldens, the same 16,052 runs that differ as the prototype, with the same counts by
  path and the same 22 commands written in goldens; the record's paths and the paths of diagnostics do not differ.
  48 expected outputs of `tests/golden` change, each only by ` lid=none`, `,{"name":"lid","value":"none"}`, the
  definition of `simmer` and the line of `enum Lid`. `G-STD-LISTS`, `G-STD-STATIC` and `G-VOCAB-CHECK` pass without a
  line for `enum Lid`. The six new goldens of P2-1 all fail at their parent (the range start's `NAM013` of `lid`), so
  P2-1 has no green golden and no line of `scripts/red-first-exceptions.txt`. `G-CORE-LANG-ITEMS` reads the record's
  coverage status `"uncovered"` (`core/src/record_out.c:109`) as a literal of the new std name (D6). Of the two
  goldens of S15, a covered `simmer` made to take half its time fails `state/simmer-lid` (its IR's times), while
  `sched/simmer-lid` as P2-1 wrote it still passed: its recipes were named `covered` and `uncovered`, which hid the
  values of `Lid`, so both lids were `TYP015 ["Lid", "Definition"]`, no step read a lid, and the expected outputs
  held the two errors. P4-1 named the recipes `coveredPot`, `uncoveredPot` and `unsaidPot`: the expected outputs have
  no error and the break fails both goldens. No other golden the range adds names a recipe after a value of an enum
  (`TYP015` with `Definition` in no other expected output the range adds).
- `scripts/compare-outputs.py` shows at most 20 lines of a unified diff per part (`:286`), so a check of what
  differs cannot read its report; since plan 7 it takes for a run the one most specific line in the order exact,
  `* | PATH`, `CONTEXT | *`, `* | *` (`:498`), and the run counts only for that line (`found`, `:510`), so a line
  that every run of its context or path leaves to a narrower line is `stale:` (`:524`); it takes `info-only CODES:`
  by the pattern `INFO_ONLY` (`:290`, read at `:500`). Its self-test is `scripts/test-compare-outputs.sh`
  (`info-only` cases from `:194`, the cases of the most specific line at `:251`–`:260`).
- **The CLI cases** with the prototype build in a scratch folder: `cli: 57 cases, 7 failed`, the same 7 render
  cases as the range start's build there (they need `OZEN_RENDERER`); `tests/cli/record-emit.sh` and
  `record-switch-same.sh`, which run `simmer` with `--record`, pass.
- **The renderer** formats an argument whose value is a name by its phrase `value-NAME` (`argValue`,
  `renderers/lib/recipe.mjs:51`) and gives each food parameter its kind as `PARAM-kind` (`stepValues`, `:65`);
  `phrases-check.mjs:35` allows `PARAM` and `PARAM-kind` in an action's phrase. `action-simmer` is `Simmer { $x }
  over { $heat } heat for { $time }` (`phrases/en.ftl:41`) and `{ $x }を{ $heat }で{ $time }煮込む`
  (`phrases/ja.ftl:42`). `value-none = none` exists (`phrases/en.ftl:534`). `renderers/test/expected` holds no
  step's arguments (`git grep '"name":"heat"' -- renderers/test/expected` is empty).
- Confirmed by P2-2 (§3.1): after P2-1, a `simmer` without a lid has `{"name":"lid","value":"none"}` in its node's
  `args`, so `lid-kind` is `none` and the phrases take the other branch; `renderers/test/expected` does not change.
  `renderers/test/expected` is compared by `recipe-text.test.mjs` (`G-REND-TESTS`), not by `G-REND-OUTPUTS`, whose
  checks are the phrases' fallbacks and unresolved variables, the HTML and its references: an other branch that
  prints `{ $lid }` passes `G-REND-OUTPUTS` and fails `G-REND-TESTS`. `phrases-check.mjs` (`parseFtl`) reads a
  message's lines only while they are indented, so a select closed by a `}` at the start of a line hides the
  attributes after it; the selects of `action-simmer` close with an indented `}`, and `G-STD-PHRASES` reads
  `$lid-kind` in `.next` and `.until` too.
- **The estimates** (`core/src/estimate.c`): a step's parts carry `liquid` (`ozni_sema_runny`), `volume`
  (`ozni_sema_to_volume`), `hot`, `cold` and `heated` (`ozni_sema_est_part`, `core/src/state.c:1175`); `rise_rate`
  (`:222`) reads `riseTime` by `ITEM_riseTime` and checks a value with `ozni_estimate_value`; `rise_of` (`:245`) adds
  the volumes of the cold liquids and returns nothing when a leaf is heated; the requests are kinds of
  `core/src/estimate_req.h:31` (`UNTIL`, `ORDER`, `FLOW`, `LIQUID`, `WRITTEN`, `WAIT`) handled in
  `core/src/estimate_stage.c`; the heat is `heat_argument` (`core/src/sema.c:4106`, the parameter whose type is the
  std's `Heat`, `std_heat`, `:4099`). `ozni_ival_div` exists (`core/src/num.h:54`). `scripts/es-oracle.py` computes
  `ASM010`, `EST013`, `EST001` and `EST014` from the package's text; `G-EST-ORACLE` wants at least 36 cases
  (`scripts/rules_build.py:173`). The variant `no-properties` drops `property riseTime` and `property waitLimit`
  (`scripts/check-estimates-layer.py:33`).
- **The rates' bound** (arithmetic, not a source): `riseTime`'s `8..15`, `4..8` and `3..5 min/L` bring a litre from
  20 °C to the boil (about 335 kJ) at about 0.37 to 0.70, 0.70 to 1.4 and 1.1 to 1.9 kW; spent wholly on evaporation
  (2257 kJ/kg), that is at most about 18, 37 and 50 g a minute. D11's upper ends (8, 15, 30 ml/min) are below them.
  At D11's rates, no sample and no renderer input would get `EST015` even if every `simmer` were uncovered: a
  warning needs the liquid to last less than the written time at the lowest rate (`2 ml/min` at low), and the
  longest `simmer` of the samples, `20 min` (`T1`, `T3a`, `T3b`, `curryRice`, `menuB`), is judged only with less than
  `40 ml` of liquid, against `100 ml` to `200 ml` of water in each; the least ratio is `toriDon`'s `10 min` with `70
  ml` of water and its sauce, and the renderer inputs simmer `50 ml` or more for `5 min` to `30 min`.
- `spec/sources/search-log.yaml` has entries for `property.riseTime.*` (2026-10-26 to 2026-12-16), none for a rate of
  evaporation. `G-STD-SOURCES` reads `tools/stdcheck/sources.py`'s last line through `scripts/rules_build.py`
  (`sources: P primary, G guide, C calculation, V provisional, …`). Since plan 7 the tool knows the kinds `primary`,
  `guide`, `calculation`, `fct` and `provisional`; it wants `url`, `title`, `retrieved`, `location` and `quote` of a
  primary source, those and `publisher` of a guide, and `title` and `basis` of a calculation, and it reads a value's
  numbers in the `quote` of a primary source or a guide and in the `basis` of a calculation (`REQUIRED`, `NUMBERS`).
- `reference/language.md` writes `simmer` (`:285`, `:391` and others); three examples print its IR (`:1003`, `:1282`,
  `:1608`). `G-DOCS-EXAMPLES` runs the examples of `reference/estimates.md` with a count (`ci/goals.tsv:19`, `^readme:
  (2) examples`), and the two print `estimates version=` (`:61`, `:211`).
- `take_estimates` (`core/src/bundle.c:133`–`:134`) keeps in a bundle the project's properties `riseTime` and
  `waitLimit` only (audit probe `bpkg`: a project's `evaporationRate` is dropped by `ozen bundle`).
- `scripts/check-record-origins.py:66`–`:77` counts a slot with the origin `null` as a fault (`null origin`) in a
  recipe with the record checks on that no `REC` error stops; `G-API-SCHEMA` runs it on `tests/golden/record`
  (`scripts/rules_build.py:231`–`:233`), where 10 goldens hold such a `simmer` (`servings-ways`, `coverage-shared`,
  `not-recorded*`, …).
- `spec/coverage/std-lists.yaml` lists axes and their values, actions, aliases, an ingredient, a unit, traits and a
  capability, no enum (`Heat` and `Cue` are in no list), so `G-STD-LISTS` asks nothing for `enum Lid` (§3.1).
- Confirmed by P3-2 (§3.1): `std_heat` reads a parameter's type node as written, so it does not see through `?`; the
  lid is found through `base_type` (`uncovered_lid`, `core/src/sema.c`), and `std_heat` keeps its reading. The
  request reads the parts of the step's food parameter before its effects and before the joining of plan 7's D6
  (`simmer` joins nothing). `G-CORE-STATE` asks no line of `scripts/state-functions.txt` for
  `ozni_sema_evaporation`. The allow list of `G-CORE-LANG-ITEMS` allowed a literal in every file of the core, so
  S57's break (the literal `"uncovered"` in `core/src/sema.c`) passed; an allow line may now name the files it
  allows (`uncovered record_out.c`), and the break fails. `G-CORE-DIAG-APPEND` reads the registry's committed
  history and sees no deleted line when `EST015` is inserted before `EST014`, so S46's break passes it; the five
  goldens that print the registry (`actiondef/signature-until`, `api/local-not-listed`, `defs/value-slots`,
  `dish/definitions`, `estimates/definitions-section`) fail on it. A `reference/estimates.md` without the table
  row of `EST015` passes `G-DOCS-EXAMPLES`, `G-DOCS-REFERENCE` and a count of `EST015`, so S66's grep reads the
  row. Of the paths that print the definitions, all but the signatures (`check.emit-signatures` and `check --format
  json --emit signatures`) list `EST015`. With the package's three rates the oracle gives `oracle: 827 cases, 0
  differ` (815 before), and S79's command rewrites 29 calls of `simmer` and gives no `EST015` in 83 runs.

### 3.1 To confirm at the start of a phase

- P0-1: that plan 7 has ended (its file is a line of `plans/README.md`) and `v0.7.0` is published (`gh release view
  v0.7.0`); that the range start is `HEAD~1` of the commit that starts this plan; the facts of §3 retaken at the range
  start (the counts of the prototype by path, the lines of the std, `quantity_param` and `arg_origin`), with §3, §4
  and D2 (the estimates' version plan 7 leaves) corrected where they moved.
- P1-1: that `arg_origin` and the `REC002` of `:4571` are the only places that decide a default's record, and how a
  default `none` is seen there (the value `V_ENUM` named `none`, as `core/src/sema.c:4417` reads it, or the default's
  node); that no output of the range start's inputs changes (`G-LE-SAME` with only the new goldens' lines).
- P2-1: that `G-STD-LISTS`, `G-STD-STATIC` and `G-VOCAB-CHECK` ask nothing for `enum Lid` (if one does, its list gains
  the line in the same task); that the outputs differ only as the prototype's (§3); a file outside §4.11 that the
  change needs is added to §4.11 and to `G-LE-SURFACE` with its reason.
- P2-2: that the renderer's `node.args` holds the name `none` for a `lid` not written, so `$lid-kind` falls to the
  other branch; that `renderers/test/expected` does not change.
- P3-2: whether `std_heat`'s check of the type sees through `?` (a parameter `lid: Lid?`) or needs `base_type`; that
  the request reads the parts of the food the step heats before the joining of plan 7's D6 (`simmer` joins nothing);
  whether a new function of `core/src/state.c` needs a line of `scripts/state-functions.txt` (`G-CORE-STATE`).

---

## 4. Behaviour

### 4.1 An absent argument (D7)

- **S1** With `--record`, a recipe's call that leaves out an argument whose parameter is optional with the default
  `none` gets no `REC002` (a project's `steep(x: Food, time: Time, cover: Shade? = none)` called without `cover`), in a
  recipe's body and in a menu's, for a dependency's action as for a project's, and for an optional `Time` that does
  not give the step its time (`rest: Time? = none` beside `time: Time = 5 min`).
- **S2** The record has no slot for that argument: `debug record` prints no line `argument %N cover`, and the record's
  JSON has no slot named `cover`; `G-API-SCHEMA` passes on `tests/golden/record`.
- **S3** A default other than `none` of an optional type keeps its `REC002` and its slot with the origin
  `definition`: `time: Time? = 1 min` (`record/default-ranged`) and `flame: Flame = weak`
  (`record/default-every-dimension`) print as at the range start, and `mode: Cleanup = none` (a value `none` of an
  enum that is not optional) keeps its `REC002`, as do `cover: Tint? = pale`, a dependency's `cover: Shade? = light`
  and the step's `time: Time = 5 min` beside `rest: Time? = none`.
- **S4** A written `none` (`cover: none`) has the origin `stated` and no `REC002`.
- **S5** Without `--record`, a call that leaves out such an argument gives no diagnostic, as at the range start.
- **S74** A step's time parameter with the default `none` (`time: Time? = none`) keeps its `REC002` and its slot, and
  a step with `until:` and that time left out keeps the origin and the estimate of the range start.

### 4.2 The lid (D5, D6, D8)

- **S6** The std declares `enum Lid { uncovered, covered }` after `enum Preference`, and no line of an action of the
  std moves (`actiondef/duplicate`'s output does not change).
- **S7** The std's `simmer` is `simmer(x: Food, time: Time in 0 s<.., heat: Heat = low, lid: Lid? = none)`.
- **S8** `simmer(…, lid: covered)` and `simmer(…, lid: uncovered)` give no diagnostic, and the IR prints
  `lid=covered` and `lid=uncovered`.
- **S9** A `simmer` without a lid prints `lid=none` in the IR's text and `{"name":"lid","value":"none"}` in the JSON's
  `ir` and `steps`; nothing else of its outputs changes, the record's included (`G-LE-SAME`'s `except` lines).
- **S10** With `--record`, a `simmer` without a lid gets no `REC002` for `lid` (S1 for the std's parameter).
- **S11** `lid: ajar` is `NAM001 ["ajar"]`.
- **S12** `lid: low` is `TYP013 axisValue ["Lid", "low"]`.
- **S13** `lid: "covered"` is `TYP015 ["Lid", "String"]`.
- **S14** `lid:` on `boil`, `boilFromCold`, `parboil`, `fry`, `deepFry` and `cookRice` is `NAM013 unknownArgument`.
- **S15** The lid changes no type, state, amount, time or schedule: the same recipe with `lid: covered`, `lid:
  uncovered` and no lid computes the same types and amounts and the same schedule, with the estimates on and off.
- **S16** A project's `enum Lid` is `NAM006 localOverride` (an info), and the std's `simmer` still takes the std's
  values.
- **S17** No input of the range start is rewritten for the lid: the `.ozen` files the range modifies
  (`git diff --diff-filter=M --name-only START HEAD -- '*.ozen'`) are among `stdlib/prelude.ozen`,
  `stdlib/package.ozen`, `estimates/prelude.ozen`, `estimates/package.ozen` and `estimates/sources.ozen`.

### 4.3 The words of the lid (D9)

- **S18** The renderer gives an argument whose value is a name that value as `NAME-kind` (`lid-kind` is `covered`).
- **S19** A `simmer` with `lid: covered` renders in English as a sentence that begins `Cover and simmer`, in the
  recipe's step, in its `.next` and `.until` forms and in a schedule (`--kind schedule`).
- **S20** It renders in Japanese with `ふたをして`.
- **S21** A `simmer` with `lid: uncovered` renders `uncovered` in English and `ふたをせずに` in Japanese.
- **S22** A `simmer` without a lid renders as at the range start in both languages: `renderers/test/expected` does
  not change.
- **S23** The phrases of `simmer` use only the arguments `phrases-check` allows, in both languages (`G-STD-PHRASES`),
  and a written `lid: none` renders as no lid.
- **S24** `reference/language.md` says how a lid is written and that a lid not written is not asked for by
  `--record`, with an example that runs (`G-DOCS-EXAMPLES`).

### 4.4 Evaporation (D10, D12)

- **S25** An onion `cut(slice, 3 mm)` simmered with `500 ml` of water at `heat: low`, `lid: uncovered`, for `258 min`
  is `EST015 liquidBoilsAway ["simmer", "15480 s", "3960..15480 s"]`, a warning, at the step.
- **S26** The same for `257.5 min` (the written time equal to `B`'s upper end) gives no `EST015`; with `555 ml` of
  water, whose `B`'s upper end is not a whole second (`277.5 min` and `8.325 min` of rise, `17149.5 s`), `17150 s`
  gives no `EST015` and `17151 s` gives `EST015 ["simmer", "17151 s", "4380..17160 s"]`: the end is rounded up.
- **S27** The same for `250..260 min` (a written range whose lower end is below `B`'s upper end) gives no `EST015`.
- **S28** The same with `lid: covered` gives no `EST015`.
- **S29** The same without a lid, or with `lid: none` written, gives no `EST015`.
- **S30** The same with `--estimates off` gives no `EST015`, and with the estimates off the outputs of Phase 3's
  inputs are those of Phase 2's build (`G-LE-LANG`).
- **S31** The same with `--record` gives the `EST015` of S25.
- **S32** A step with `until:` and no time gives no `EST015`; a step with a written time and `until:` is judged by
  its written time.
- **S33** A step whose free liquid has an unknown volume (a liquid bought by count without a `unitWeight`) gives no
  `EST015`.
- **S34** A step without a free liquid (an onion simmered alone) gives no `EST015`.
- **S35** A step whose leaves are already heated adds no rise: the onion already simmered, with `500 ml` of water,
  `lid: uncovered`, at low for `251 min` is `EST015 ["simmer", "15060 s", "3720..15000 s"]`; for `250 min`, nothing.
- **S36** A step whose heat has no usable value in `evaporationRate` (a project's property without `high`, a step at
  `heat: high`) gives no `EST015`.
- **S37** Without `evaporationRate` (the variants `no-properties` and `no-names` of the package; `empty` keeps the
  properties) the input of S25 gives no `EST015`.
- **S38** A step with two free liquids (water and dashi) sums their volumes and gives at most one `EST015`.
- **S75** Each step is judged alone: two uncovered steps of `200 min` in a row on `500 ml` of water at low give no
  `EST015`.
- **S76** `--servings` scales the liquid's volume: the recipe of S25 for twice its servings, with `258 min`, gives no
  `EST015`; a kitchen whose heat source has a calibration gives the same `EST015` as without.
- **S77** A bundle keeps a project's `evaporationRate`, and the bundle checked gives the project's `EST015` as the
  project does.
- **S82** A step whose foods without the trait `Liquid` may weigh more than its free liquids hold, a gram counted as a
  millilitre, is not judged: `1000 g` of tomato simmered uncovered with `100 ml` of water for `60 min` gives no
  `EST015`, nor do `301 g` of tomato on `300 ml` or two onions (`300..500 g`) on `400 ml`; `200 g` or `300 g` of tomato
  on `300 ml` for `200 min` is `EST015 ["simmer", "12000 s", "2340..9300 s"]`.
- **S83** `Oil` does not boil away: a pot of an onion, `500 ml` of water and `100 ml` of oil is judged by the water,
  with the rise of both (`260 min` is `EST015 ["simmer", "15600 s", "4020..15540 s"]`), and a pot of an onion and oil
  alone is not judged.
- **S84** `EST015` prints the boil-away time rounded outward with each end of a minute or more at a whole minute
  (`3960..15480 s`, rendered `66–258 min`), and the written time in whole seconds; the comparison reads the
  boil-away time to the second.
- **S85** A project's action with a parameter of the std's `Lid` and none of the std's `Heat` is not judged, since
  `evaporationRate` is keyed by the heat.
- **S86** A composite action whose steps simmer uncovered gives the `EST015` of a call at the line of the step in
  the action's body.
- **S87** A dependency's `property evaporationRate` judges only the steps of a module that imports it; a project's
  module that does not import it is judged by the package's rate.
- **S39** A project's `property evaporationRate` replaces the package's: `EST007`, and the step is judged by the
  project's values.
- **S40** A project's action whose parameter `lid` is of another enum gives no `EST015`; one whose parameter of the
  std's `Lid` has another name (`cover: Lid? = none`, `cover: uncovered`) is judged.
- **S41** `EST015` follows the levels: `--allow liquidBoilsAway` and `@allow(liquidBoilsAway)` hide it, `--deny
  liquidBoilsAway` and `--deny EST` make it an error.
- **S42** `EST015` changes nothing else: the recipe of S25 and the same with `lid: covered` give the same outputs but
  `EST015` and the line `estimates version=… sources=…`; no amount, volume or `TYP041` reads evaporation.
- **S43** A dish of a menu whose step is that of S25 gets the `EST015` in the menu's run.
- **S44** When `EST015` is reported, the line `estimates version=… sources=…` names the rate's source (`provisional`
  at writing), and the JSON's `estimates.sources` holds it.
- **S45** A volume or a rate whose division or sum overflows the rational arithmetic gives no `EST015` and no other
  diagnostic of the estimates; so does a rise that overflows (a project's `riseTime` whose `high` upper end overflows
  the rise of `500 ml`), while a heat that `riseTime` does not give adds no rise and the step is judged without it.
- **S46** The registry has `EST015 liquidBoilsAway` (warning) after `EST014`, with its phrase in both languages, the
  kinds of its arguments in `renderers/lib/names.mjs`, and its row in `reference/diagnostics.md` and
  `reference/estimates.md`. `G-CORE-DIAG-APPEND` refuses a commit that inserts a code before a later code of its
  category: the parent's codes of each category are the first codes of that category in the commit; the four
  commits of the history that did so are excused in `scripts/diag-order-exceptions.txt` with their reasons, and an
  exception that excuses nothing fails (P4-1).

### 4.5 The property (D11)

- **S47** The package declares `property evaporationRate = { low: 2..8 ml/min, medium: 5..15 ml/min, high: 10..30
  ml/min }` with one `@source` on the property (D14).
- **S48** A key of `evaporationRate` that is no value of `Heat`, or that is written twice, is `EST003`.
- **S49** A value of another dimension (`low: 2 min/L`), or a property that is not a record, is `EST004`.
- **S50** A value whose lower end is not above 0 is `EST008`.
- **S51** A range written from high to low is `EST011`.
- **S52** A value that S48 to S51 refuse is not used: a step at that heat gives no `EST015` (a key written twice, whose
  second value would give one).
- **S53** `ozen debug std-check` gives no diagnostic for the package's `evaporationRate`.
- **S54** `G-CORE-ESTIMATES-SEPARATE` refuses `evaporationRate` under `stdlib/`.
- **S55** `evaporationRate` is seen only in the estimates' places: a project's `property r = evaporationRate` is
  `NAM001`, with the estimates on and off.
- **S56** `property-evaporation-rate` is a phrase of both languages.
- **S57** `evaporationRate` is a lang item of `core/src/estimate_items.def` and `uncovered` one of
  `core/src/lang_items.def` (kind `value`, owner `Lid`), and the core names neither in a string literal
  (`G-CORE-LANG-ITEMS`).

### 4.6 The layer and the oracle (D13, D15)

- **S58** `G-API-ESTIMATES-LAYER` passes, and the variant `no-properties` drops `property evaporationRate`.
- **S59** Phase 3 changes no output with the estimates off (`G-LE-LANG`).
- **S60** The oracle's cases of `EST015` agree with the core (`G-EST-ORACLE`), and their count is part of its least
  count.
- **S78** The package's rates rise from `low` to `high`, and each upper end is below what the same heat's power in
  `riseTime` evaporates (`G-EST-ORACLE`'s data check).
- **S79** With `lid: uncovered` written on every `simmer` of copies of the samples and the renderer inputs, no
  `EST015` is reported (the fact behind D10's alternative, §8).

### 4.7 The comparison's `except` (D3)

- **S61** `scripts/compare-outputs.py` accepts an output whose line's reason is `except REGEX: …` when removing every
  match of `REGEX` from the second build's output gives the first's.
- **S62** It reports such an output as `differ:` when the two differ in anything else: another text, stderr, the exit
  status, or a written file that only one build writes; the removal applies to stdout, stderr and each written file.
- **S80** A regular expression that does not compile is an error of the comparison, named with its line, not a
  crash.
- **S63** It reports such a line as `stale:` when no output that differs counts for it.
- **S81** An `except` line takes its place in the order of the lines: an exact line `CONTEXT | PATH` takes its run
  before a `* | PATH | except …` line, and a run that an `except` line takes and refuses is `differ:`, not passed on
  to a `CONTEXT | *` line of the same context.
- **S88** An `except` line whose regular expression matches the empty text (`.*`) or may consume a line break (`\s`,
  `[^a]`, `(?s).`) is a bad line of the comparison, named with its number (exit 1); the 27 `except` lines of §9 are
  not refused.

### 4.8 Sources and documents (D14)

- **S64** Each of `property.evaporationRate.low`, `.medium` and `.high` is covered by a search entry the range adds,
  dated no earlier than the range start's commit (`G-LE-SEARCHED`), with an English `reason` (`G-STD-SOURCES`).
- **S65** `G-STD-SOURCES` passes: each provisional value of `evaporationRate` has its search, and an accepted
  source's quote (a calculation's `basis`) holds its numbers.
- **S66** `reference/estimates.md` describes the property, its checks and the model of `EST015` with an example that
  runs, and `estimates/README.md` lists the property. Each live code of `EST` has exactly one row of the table of
  `reference/estimates.md`, with its name, no row names another code, and each `property` of
  `estimates/prelude.ozen` is named in `reference/estimates.md` and `estimates/README.md` (`G-DOCS-ESTIMATES`, P4-1).
- **S67** `reference/diagnostics.md`, `reference/ai-guide.md` and `reference/std.md` are as `tools/refgen/refgen.py`
  writes them (`G-DOCS-REFERENCE`).

### 4.9 Boundaries and the release

- **S68** Every output of the goldens, the samples and the renderer inputs that differs between the range start and
  `HEAD` is accepted by a `- Changed output:` line of §9, every such line is the line that at least one output that
  differs counts for (D3), and nothing else differs (`G-LE-SAME`).
- **S69** No file of `cli/src`, `schemas/`, `bindings/`, `spec/vocab/`, `spec/coverage/concept-lists.yaml`,
  `tools/vocabcheck/` or `renderers/test/expected/` changes, no file of `renderers/` but `renderers/lib/recipe.mjs`,
  `renderers/lib/names.mjs` and `renderers/test/*.test.mjs`, and no file of `core/` outside §4.11's list
  (`G-LE-SURFACE`).
- **S70** No commit message of the range, and no line it adds outside `plans/`, names a path under a home folder or
  the review's folder (`G-LE-PUBLIC`).
- **S71** `build` of `samples/T1` and `check` of `tests/golden/menus/output-contains.ozen` take at most 1.5 times as
  long at `HEAD` as at the range start (`G-LE-TIME`).
- **S72** `VERSION` and `stdlib/package.ozen` are `0.8.0` at the commit of the tag `v0.8.0`, and the release
  `v0.8.0` is published with its assets (`G-LE-RELEASE`, `G-REPO-RELEASE-PUBLISHED`).
- **S73** The package's version is the next minor of the range start's, since its definitions differ
  (`G-LE-EST-VERSION`).

### 4.10 The changed outputs (predicted; §9 holds the lines)

- Phase 1: the new goldens of P1-1 only.
- Phase 2 (P2-1): `* | PATH` for `check.emit-signatures`, `check.emit-definitions`, `check.emit-all`,
  `check.mask-bindings`, `check.mask-bindings-types`, `check.mask-golden-json`, `debug.definitions` and `render` (the
  std's definitions print `enum Lid` and `simmer`'s `lid`), `<global> | debug.embedded-std`; `* | PATH | except …`
  for `debug.ir`, `debug.ir.estimates-off`, `build`, `build.sarif`, `build.estimates-off` (` lid=none`),
  `check.emit-ir`, `check.json.estimates-off`, `check.emit-steps` (`,{"name":"lid","value":"none"}`), and one such line for each command written in a golden that
  prints a step's arguments (19 at the range start, §3), and a plain `* | as-written: …` line for each of the three that print
  only definitions; no line for the record's paths (D7 leaves them unchanged); the new goldens of P2-1 by context
  (`CONTEXT | *`), with an exact line `CONTEXT | PATH` for each of their paths that an `except` line names, since a
  run counts only for its most specific line and the `except` refuses an output that is an error at the range start
  (D3).
- Phase 3 (P3-1, P3-2): `<global> | debug.embedded-estimates` (`debug.std-check` prints only its result line and does
  not change); `debug.definitions` and the paths of the definitions where they print the package, and, but the
  signatures, the registry with `EST015` (their line of Phase 2 gains the reasons); the new goldens by context,
  with their exact lines on the paths of the `except` lines (D3).
- Phase 4 (P4-1): the fixes of the audit change only the outputs of goldens the range adds (`EST015`'s boil-away
  time in whole minutes, no error in `sched/simmer-lid`, the cases added to `record/none-default` and
  `estimates/evaporation-overflow`), whose lines of §9 already name them by context, and add new goldens by context,
  with their exact lines on the paths of the `except` lines (D3).

### 4.11 Where the code goes

| Part | Files |
| --- | --- |
| D7 | `core/src/sema.c` (the `REC002` of a default, `:4571`; the slots of `rslot_call`, `:4213`) |
| D3 | `scripts/compare-outputs.py` (`except`), `scripts/test-compare-outputs.sh`, `docs/gates.md` (the paragraph on the comparison) |
| D6, D8 | `stdlib/prelude.ozen`, `reference/language.md` (the three IR examples, the lid, the record's `null`), `reference/std.md`, `reference/ai-guide.md` (generated), `scripts/lang-items-allow.txt` (`uncovered`, D6) |
| D9 | `renderers/lib/recipe.mjs` (`stepValues`), `phrases/en.ftl`, `phrases/ja.ftl`, `renderers/test/lid-text.test.mjs` (new) |
| D10, D12 | `ci/goals.tsv` (the count of `G-DOCS-EXAMPLES`'s examples of `reference/estimates.md`, `2` to `3`), `core/src/sema.c` (the lid's argument, the request beside the written time), `core/src/state.c` (the request's parts), `core/src/estimate.c` (the boil-away time), `core/src/estimate.h`, `core/src/estimate_req.h` (a kind `OZNI_EST_EVAPORATION`), `core/src/estimate_stage.c` (the diagnostic), `core/src/sema_int.h` (a declaration, if needed), `core/src/diag_codes.def`, `core/src/lang_items.def` (`uncovered`), `core/tests/diag-names.txt`, `phrases/en.ftl`, `phrases/ja.ftl`, `renderers/lib/names.mjs`, `renderers/test/em-diag-kinds.test.mjs`, `reference/estimates.md`, `reference/diagnostics.md`, `reference/ai-guide.md` (generated), `scripts/state-functions.txt` if `G-CORE-STATE` asks |
| D11 | `estimates/prelude.ozen`, `core/src/estimate_items.def`, `core/src/estimate_check.c` (the property's checks), `core/src/bundle.c` (`take_estimates`), `scripts/rules_core.py` and `scripts/test-rules-core.sh` (`estimates-separate`), `phrases/en.ftl`, `phrases/ja.ftl`, `reference/estimates.md`, `estimates/README.md` |
| D13 | `scripts/check-estimates-layer.py` (`PROPERTY`), `scripts/test-check-estimates-layer.sh`, `docs/gates.md` (the variant's list) |
| D14 | `spec/sources/search-log.yaml`, `estimates/sources.ozen` (if a source is accepted) |
| D15 | `scripts/es-oracle.py`, `scripts/test-es-oracle.sh`, `scripts/rules_build.py` (`est_oracle`'s least count), `scripts/test-rules-build.sh` if its fake oracle needs it |
| D2 | `estimates/package.ozen`, `reference/estimates.md` (each line `estimates version=`), `cli/README.md`; `VERSION`, `stdlib/package.ozen`, `cli/README.md` (`scripts/bump-version.sh`) |

`core/README.md` may name the lid and the request of `EST015`; it is in `G-LE-SURFACE`'s list.

P4-1's fixes stay in the files above: `core/src/estimate.c`, `core/src/estimate.h`, `core/src/estimate_req.h`,
`core/src/estimate_stage.c`, `core/src/state.c` and `core/src/lang_items.def` (`Oil`) for the core; its gates are
scripts and documents outside `G-LE-SURFACE`'s folders: `scripts/rules_core.py`, `scripts/diag-order-exceptions.txt`
(new), `scripts/rules_docs.py`, `scripts/rules_build.py`, `scripts/compare-outputs.py`, `scripts/es-oracle.py`,
their self-tests, `ci/goals.tsv` (`G-DOCS-ESTIMATES`) and `docs/gates.md`.

---

## 5. Goals

`START` is the range start of §9 and `P2` the push of the phase gate P2 recorded there. The commands run from the
repository root, by hand, at the tasks and phase gates of §6.

| ID | Command | Passes when |
| --- | --- | --- |
| `G-LE-LINT` | `scripts/goals.sh --lint` | exit 0, no `FAIL` line |
| `G-LE-PUSH` | `scripts/goals.sh --push-local` | `push-local: N goals, N passed, 0 failed, S not run`, and the `not run:` lines are the 11 of §9 |
| `G-LE-CI` | the fifth block below | `ci: ok`; for a push of `plans/` only (`ci.yml` ignores `plans/**`), the `agents.yml` run of `HEAD` and the `ci.yml` run of the last commit outside `plans/` |
| `G-LE-SAME` | the first block below | one line `compare: N contexts, M runs, 0 differ, K allowed, 0 stale`, with no `removed:` or `stale:` line (S68), each output that differs counted for its one most specific line (D3); `K` is 0 before Phase 1's goldens |
| `G-LE-TIME` | the first block below | `time: ok` (S71) |
| `G-LE-SURFACE` | the second block below | `surface: 0 0 0` (S69) |
| `G-LE-LANG` | the third block below | `lang: 0 differ, 1 compare` (S30, S59); from the phase gate P3 on |
| `G-LE-SEARCHED` | the fourth block below | `searched: 3 keys, 0 unsearched` (S64) |
| `G-LE-EST-VERSION` | the fourth block below | `est-version: ok` (S73) |
| `G-LE-PUBLIC` | the fifth block below | `public: 0 0` (S70) |
| `G-LE-RELEASE` | the fifth block below | `release: ok` (S72) |

```bash
LE=plans/ozen-lid-evaporation.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$LE")
w=$(mktemp -d)
scripts/build-plain.sh "$START" "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null
git worktree add --detach "$w/start" "$START" >/dev/null

# G-LE-SAME (S68): the range start's build on its own inputs, HEAD's build on HEAD's inputs; the lines of §9 allowed
sed -n 's/^- Changed output: //p' "$LE" > "$w/changed.txt"
python3 -B scripts/compare-outputs.py --base-inputs "$w/start" --changed "$w/changed.txt" \
  "$w/base/ozen" "$w/new/ozen" tests/golden samples renderers/test/inputs | grep -E '^(removed|stale|compare): '

# G-LE-TIME (S71): 5 runs each of build on samples/T1 and of check on menus/output-contains; best time of each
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
# G-LE-SURFACE (S69): the folders the plan does not touch, core/ outside §4.11's files, and the renderer's expected outputs
LE=plans/ozen-lid-evaporation.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$LE")
a=$(git diff --name-only "$START" HEAD -- cli/src schemas bindings spec/vocab spec/coverage/concept-lists.yaml \
  tools/vocabcheck renderers ':!renderers/lib/recipe.mjs' ':!renderers/lib/names.mjs' ':!renderers/test/*.test.mjs' | wc -l)
b=$(git diff --name-only "$START" HEAD -- core ':!core/README.md' ':!core/src/sema.c' ':!core/src/sema_int.h' \
  ':!core/src/state.c' ':!core/src/estimate.c' ':!core/src/estimate.h' ':!core/src/estimate_req.h' \
  ':!core/src/estimate_stage.c' ':!core/src/estimate_check.c' ':!core/src/estimate_items.def' \
  ':!core/src/lang_items.def' ':!core/src/diag_codes.def' ':!core/src/bundle.c' ':!core/tests/diag-names.txt' | wc -l)
c=$(git diff --name-only "$START" HEAD -- renderers/test/expected | wc -l)
echo "surface: $a $b $c"
```

```bash
# G-LE-LANG (S30, S59): on the inputs of the phase gate P2's push, its build and HEAD's print the same with the estimates off
LE=plans/ozen-lid-evaporation.md
P2=$(sed -n 's/^- Phase gate P2: .*push `\([0-9a-f]\{8,40\}\)`.*$/\1/p' "$LE")
here=$PWD; w=$(mktemp -d)
scripts/build-plain.sh "$P2" "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null
git worktree add --detach "$w/p2" "$P2" >/dev/null
(cd "$w/p2" && python3 -B "$here/scripts/compare-outputs.py" "$w/base/ozen" "$w/new/ozen" \
  tests/golden samples renderers/test/inputs) > "$w/out.txt"
n=$(grep -cE '^differ: .* \| ((check|check\.json|check\.record|debug\.ir|debug\.schedule|build|bundle)\.estimates-off|as-written: .*--estimates off.*)$' "$w/out.txt")
c=$(grep -c '^compare: ' "$w/out.txt")
echo "lang: $n differ, $c compare"
git worktree remove --force "$w/p2"
rm -rf "$w"
```

```bash
# G-LE-SEARCHED (S64): each key of evaporationRate is covered by a search the range adds (an entry absent at START)
LE=plans/ozen-lid-evaporation.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$LE")
old=$(mktemp)
git show "$START:spec/sources/search-log.yaml" > "$old"
python3 -B -c 'import sys, yaml
keys = ["property.evaporationRate.low", "property.evaporationRate.medium", "property.evaporationRate.high"]
old = yaml.safe_load(open(sys.argv[1]))["searches"]
new = [e for e in yaml.safe_load(open("spec/sources/search-log.yaml"))["searches"] if e not in old]
since = sys.argv[2]
done = {k for e in new if str(e.get("date", "")) >= since for k in (e.get("covers") or [])}
print("searched: %d keys, %d unsearched" % (len(keys), len([k for k in keys if k not in done])))' "$old" \
  "$(git show -s --format=%cs "$START")"
rm -f "$old"

# G-LE-EST-VERSION (S73): the package's version is the next minor of START's when its definitions differ, else START's
w=$(mktemp -d)
scripts/build-plain.sh "$START" "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null
for b in base new; do "$w/$b/ozen" debug definitions | python3 -B -c 'import json, sys
d = json.load(sys.stdin)["definitions"]
def keep(v):
    if isinstance(v, dict):
        return {k: keep(x) for k, x in v.items() if k not in ("annotations", "file", "span")}
    return [keep(x) for x in v] if isinstance(v, list) else v
print(json.dumps(sorted([keep(x) for x in d if x["module"].startswith("estimates.") and x["kind"] != "source"],
      key=json.dumps), sort_keys=True))' > "$w/$b.json"; done
s=$(git show "$START:estimates/package.ozen" | sed -n 's/^ *version: "\(.*\)"$/\1/p')
v=$(sed -n 's/^ *version: "\(.*\)"$/\1/p' estimates/package.ozen)
if cmp -s "$w/base.json" "$w/new.json"; then want=$s
else want=$(python3 -c 'import sys; a, b, _ = sys.argv[1].split("."); print("%s.%d.0" % (a, int(b) + 1))' "$s"); fi
[ "$v" = "$want" ] && echo "est-version: ok" || echo "est-version: $v, want $want"
rm -rf "$w"
```

```bash
# G-LE-CI, G-LE-PUBLIC, G-LE-RELEASE
LE=plans/ozen-lid-evaporation.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$LE")
# G-LE-CI: the ci.yml run of the newest pushed commit with HEAD's files outside plans/, and the agents.yml run of HEAD
B=""; for c in $(gh run list --workflow ci.yml --branch main --event push -L 20 --json headSha -q '.[].headSha'); do
  git merge-base --is-ancestor "$c" HEAD 2>/dev/null && git diff --quiet "$c" HEAD -- ':!plans' && { B=$c; break; }; done
scripts/check-ci-green.sh --sha "$B" --ref refs/heads/main --wait 3000 >/dev/null && c1=ok || c1=failed
c2=$(gh run list --workflow agents.yml --commit "$(git rev-parse HEAD)" --json conclusion -q '.[0].conclusion')
[ "$c1" = ok ] && [ "$c2" = success ] && echo "ci: ok" || echo "ci: ci.yml $c1, agents.yml $c2"
# G-LE-PUBLIC (S70): no personal path in a commit message or in a line the range adds outside plans/
p1=$(git log "$START..HEAD" --format=%B | grep -cE '/hom[e]/|ipsj[8]9')
p2=$(git diff "$START" HEAD -- ':!plans' | grep '^+' | grep -cE '/hom[e]/|ipsj[8]9')
echo "public: $p1 $p2"
# G-LE-RELEASE (S72): the tag is at the commit "Release 0.8.0", its VERSION is 0.8.0, and the release has assets
r=$(git log --grep '^Release 0.8.0$' -1 --format=%H)
n=$(gh release view v0.8.0 --json assets -q '.assets | length')
[ -n "$r" ] && [ "$(git rev-parse 'v0.8.0^{commit}')" = "$r" ] && [ "$(git show v0.8.0:VERSION)" = 0.8.0 ] &&
  [ "${n:-0}" -ge 1 ] && echo "release: ok" || echo "release: tag, version or assets wrong"
```

`G-LE-LANG` reads the seven paths with the estimates off of `docs/gates.md` (`check.estimates-off`,
`check.json.estimates-off`, `check.record.estimates-off`, `debug.ir.estimates-off`, `debug.schedule.estimates-off`,
`build.estimates-off`, `bundle.estimates-off`) and each command written in a golden with `--estimates off`. Both builds run on the inputs of P2's push only: an
input added in Phase 3 may name `EST015` (`--allow liquidBoilsAway`), which P2's build refuses (`NAM017`), so it is
held by its own goldens with the estimates off, not here. Before the phase gate P2 is recorded, the
block has no `P2` and is not run. `G-LE-LANG` does not see the language's outputs with the estimates on, which also
print the codes of `EST`: that they change only those codes is `G-API-ESTIMATES-LAYER`'s, which compares every
input with the estimates on and off and with the package's variants (S42, S59).

`G-LE-EST-VERSION` compares the package's definitions without their `source` declarations and annotations, as
plan 7's `G-JR-EST-VERSION`; the new property makes them differ, so it wants the next minor.

### 5.1 Standing goals this plan adds or changes

| Goal | Gate | What it checks after this plan |
| --- | --- | --- |
| `G-CORE-GOLDEN` | `linux` | S1–S16, S25–S45, S48–S52, S55: the goldens of §5.2 and the changed outputs of §9 |
| `G-SAMPLE-CHECK` | `checks` | S9, S17: the samples unchanged in their diagnostics |
| `G-STD-PHRASES` | `checks` | S23, S46, S56: the phrases of the lid, of `EST015` and of the property |
| `G-REND-TESTS`, `G-REND-OUTPUTS` | `checks` | S18–S22: `lid-text.test.mjs`; the rendered outputs unchanged; `em-diag-kinds.test.mjs` for `EST015` |
| `G-DOCS-EXAMPLES`, `G-DOCS-REFERENCE` | `checks` | S24, S66, S67: the examples of the lid and of `EST015`; the generated references |
| `G-API-EMIT-SAME`, `G-API-ESTIMATES-LAYER` | `checks` | S41, S58: `EST015` the same whatever `--emit` asks; the variants, `no-properties` without `evaporationRate` |
| `G-EST-ORACLE` | `checks` | S60, S78: the cases of `EST015`; the order and the bound of the rates |
| `G-API-SCHEMA` | `checks` | S2: no slot with the origin `null` in the record's goldens |
| `G-BUNDLE-STABLE` | `checks` | S77: a bundle with a project's `evaporationRate` |
| `G-STD-SOURCES`, `G-STD-PROVENANCE` | `checks` | S47, S64, S65: the property's `@source` and its search |
| `G-STD-CHECK` | `checks` | S53: `debug std-check` on the package |
| `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, `G-CORE-TABLES` | `lint` | S46: `EST015` appended, its tables in step |
| `G-CORE-LANG-ITEMS` | `lint` | S57: `uncovered` and `evaporationRate` as lang items |
| `G-CORE-ESTIMATES-SEPARATE` | `lint` | S54: `evaporationRate` refused under `stdlib/` |
| `G-REPO-SELFTESTS`, `G-REPO-SELFTEST-COVERAGE` | `checks`, `lint` | the cases of `scripts/test-compare-outputs.sh`, `scripts/test-check-estimates-layer.sh`, `scripts/test-rules-core.sh` and `scripts/test-es-oracle.sh` (§5.2) |
| `G-REPO-RED-FIRST`, `G-REPO-SEPARATION` | `checks`, `lint` | the goldens and cases red at their parent; the green ones in `scripts/red-first-exceptions.txt` |
| `G-REPO-VERSION` | `checks` | S72, S73: no literal version in a golden; the versions in step |
| `G-REPO-RELEASE-PUBLISHED` | `publish` | S72: the release `v0.8.0` |
| `G-VOCAB-FROZEN` | `lint` | `spec/vocab` unchanged (S69) |
| `G-CORE-DIAG-APPEND` | `lint` | S46: no code inserted before a later code of its category; `scripts/diag-order-exceptions.txt` (P4-1) |
| `G-DOCS-ESTIMATES` (new) | `lint` | S66: the rows of `EST` in `reference/estimates.md` and the properties in both documents (P4-1) |
| `G-API-ESTIMATES-LAYER` | `checks` | S37: no `EST015` on `estimates/evaporation-uncovered` with the variants `no-properties` and `no-names` (P4-1) |
| `G-REPO-SELFTESTS` | `checks` | S88: `test-compare-outputs.sh` `except-newline`, `except-empty-match`, `except-any`; the cases of `test-rules-core.sh`, `test-rules-docs.sh`, `test-rules-build.sh` and `test-es-oracle.sh` that P4-1 adds |

`9c7a983b` (before the phase gate P2) changed a standing goal: `tests/props/std_copy.py`'s `shadows` leaves out of
`G-CORE-PROPS`'s copy of the std a project that declares a name the copy uses, since `names/lid-local-enum`'s local
`enum Lid` broke the property while the compiler was right; the goal's inputs went from 788 to 786.

A failing test is not weakened; its cause is found, and a disagreement with §4 is fixed in §4 with its reason.

### 5.2 Self-tests and goldens

The cases are written first, at the parent of the change they pin, and fail there (`G-REPO-RED-FIRST`); a golden
green when added is a commit of its own (D1). Each golden's expected values are written by hand from §4 (the
arithmetic of D10 for `EST015`), not copied from the build that passes.

| Test | What it decides | Task |
| --- | --- | --- |
| red goldens `record/none-default` (`check --record`: a project's `steep(…, cover: Shade? = none)` without `cover`, with `cover: none`, an action with `time: Time? = 1 min` beside it, one with `mode: Cleanup = none`, and one with `time: Time? = none` called with `until:` and without; S1, S3, S4, S74), `record/none-default-origin` (`debug record --record`, and a run with `--format json --emit record`; S2, S4); green golden `record/none-default-plain` (the same input without `--record`; S5); `record/default-ranged` and `record/default-every-dimension` unchanged (`G-LE-SAME`, S3) | S1–S5, S74 | P1-1 |
| `scripts/test-compare-outputs.sh`: `except-pass` (two builds whose stdout and written file differ by a text the regex removes: `0 differ, N allowed`), `except-other` (a difference besides the text: `differ:`), `except-stderr`, `except-status` and `except-file-one-side` (the text removed, but stderr, the exit status, or a file written by one build only differs: `differ:`), `except-stale` (no output differs: `stale:`), `except-colon` (a regex with `":` and no `: ` is read whole), `except-bad-regex` (an error naming the line, exit 2), `except-exact-first` (an exact line beside an `except` line of the context `*` takes its context's run: `0 differ`), `except-no-fallback` (an `except` line of the context `*` that does not hold, beside the context's line of the path `*`: `differ:`), `except-no-reason` (a reason that starts with `except ` but has no `: ` is a bad line, exit 1, so it never reads as a plain reason that allows anything) | S61–S63, S80, S81 | P1-2 |
| red goldens `state/simmer-lid` (`--format json --emit ir`, and `--estimates off`: `lid: covered`, `lid: uncovered` and no lid on one recipe, the same types, amounts and IR but the argument; S8, S15), `argcheck/lid-values` (S11–S13), `actions/lid-only-simmer` (S14), `names/lid-local-enum` (S16), `record/simmer-lid` (`check --record`: a `simmer` without a lid and one with `lid: covered`, no `REC002` for `lid`; S10), `sched/simmer-lid` (`--emit schedule`: the same schedule with and without a lid; S15); `G-SAMPLE-CHECK`; the outputs of `actiondef/duplicate` unchanged (S6) | S6–S16 | P2-1 |
| `renderers/test/lid-text.test.mjs` (the render of `simmer` with `lid: covered`, `lid: uncovered`, `lid: none` and no lid, in English and Japanese, through `renderers/cli.mjs`, as a recipe's step, as the `.next` and `.until` forms and in a schedule; S18–S21, S23); `G-REND-TESTS` (`recipe-text.test.mjs`) and `G-REND-OUTPUTS` with `renderers/test/expected` unchanged (S22); `G-STD-PHRASES` (S23); `G-DOCS-EXAMPLES` and `grep -c 'lid:' reference/language.md` at least 2 more than at `START` (S24) | S18–S24 | P2-2 |
| red golden `estimates/evaporation-rate-faults` (a project's `evaporationRate` with an unknown key, a key twice, `low: 2 min/L`, `medium: 0..5 ml/min`, `high: 30..10 ml/min`, and a property that is no record; S39, S48–S51; a package of two modules, since a module declares the property once); green golden `estimates/evaporation-name-hidden` (`property r = evaporationRate`, on and off: `NAM001` at the parent too; S55); a package golden `bundle/estimates-evaporation` (S77: a project's `low: 20..40 ml/min` and a `simmer` uncovered for `60 min` on `500 ml`, which P3-2's `EST015` judges by the project's rate and not by the package's); `ozen debug std-check`'s last line before and after (S53); `scripts/test-rules-core.sh` `estimates-separate-evaporation` (S54); `scripts/test-check-estimates-layer.sh` `no-properties-evaporation` (the variant drops the property; S58); `G-STD-PHRASES` (S56); `G-STD-SOURCES`, `G-LE-SEARCHED` (S47, S64, S65) | S47–S56, S58, S64, S65, S77 | P3-1 |
| red goldens `estimates/evaporation-uncovered` (S25–S27: `258 min`, `257.5 min`, `250..260 min`, and `555 ml` at the rounded end), `estimates/evaporation-until-timed` (S32, a time and `until:`), `estimates/evaporation-heated` (S35), `estimates/evaporation-two-liquids` (S38), `estimates/evaporation-rate-twice` (S52, a key written twice whose second value would give `EST015`, beside a step at `medium` that gives one, so that it fails at its parent), `estimates/evaporation-servings` (S76, `--servings` and a calibrated kitchen), `estimates/evaporation-override` (S39), `estimates/evaporation-other-enum` (S40), `estimates/evaporation-levels` (S41: `@allow`, and runs with `--allow`, `--deny liquidBoilsAway`, `--deny EST`), `estimates/evaporation-same` (S42: the recipe of S25 covered and uncovered, `--format json --emit ir`), `estimates/evaporation-menu` (S43), `estimates/evaporation-json` (S44, `--format json`), `estimates/evaporation-record` (S31, `--record`), and the expected output of P3-1's `bundle/estimates-evaporation` with the project's `EST015` (S77), and the expected outputs of the five goldens that print the registry (S46, §3); green goldens (they give no `EST015`, so they pass at the parent) `estimates/evaporation-off` (S30, `--estimates off`), `estimates/evaporation-not-judged` (S28, S29, S32, S33, S34: covered, no lid, `lid: none`, `until:` without a time, a liquid of unknown volume, no liquid), `estimates/evaporation-heat-missing` (S36, a project's rate without `high`), `estimates/evaporation-overflow` (S45), `estimates/evaporation-per-step` (S75); the variants `no-properties` and `no-names` built with `scripts/build-plain.sh --estimates` and run on `estimates/evaporation-uncovered`: no `EST015` (S37); `renderers/test/em-diag-kinds.test.mjs` (S46); `G-CORE-DIAG-APPEND`, `G-CORE-LANG-ITEMS` (S46, S57); `G-API-ESTIMATES-LAYER` (S37, S58) | S25–S46, S57, S58, S75, S76 | P3-2 |
| `scripts/es-oracle.py`'s cases of `EST015` and its check of the rates' data, and `scripts/test-es-oracle.sh` `evaporation-broken` (a want of the wrong time fails) and `evaporation-rates-unordered` (a package whose `medium` is above `high` fails); `G-EST-ORACLE` with its least count raised | S60, S78 | P3-2 |
| copies of `samples` and `renderers/test/inputs` in a scratch folder with `lid: uncovered` added to every `simmer(` (a `sed` of the call's closing parenthesis), checked: `grep -c EST015` is 0 | S79 | P3-2 |
| `G-DOCS-EXAMPLES`, `G-DOCS-REFERENCE`; `grep -c '^| `EST015` |' reference/estimates.md` is 1, `grep -c 'EST015' reference/estimates.md` at least 2, and `G-DOCS-EXAMPLES` at `readme: 3 examples` and `grep -c 'evaporationRate' estimates/README.md` at least 1 | S66, S67 | P3-1, P3-2 |
| `G-LE-LANG` | S30, S59 | P3-3, P4-2 |
| `G-LE-EST-VERSION` | S73 | P4-3 |
| `G-LE-SAME`, `G-LE-SURFACE`, `G-LE-PUBLIC`, `G-LE-TIME` at each gate | S17, S68–S71 | every gate |
| `G-LE-RELEASE`; `G-REPO-RELEASE-PUBLISHED` | S72 | P4-4 |
| red golden `estimates/evaporation-released-liquid` (S82, S83) and the oracle's cases of a pot's food and oil with `test-es-oracle.sh` `evaporation-released-judged` and `evaporation-oil-evaporates`; the case of a rise that overflows added to `estimates/evaporation-overflow` (S45); the expected outputs of `EST015` in whole minutes, `em-diag-kinds.test.mjs` and the oracle (S84); `sched/simmer-lid` without the recipes that hid `Lid` (S15); green goldens `bundle/estimates-evaporation-bundled` (S77), `estimates/evaporation-composite` (S85, S86), `estimates/evaporation-rate-twice-reversed` (S52), `estimates/evaporation-dep-rate` (S87), `record/none-default-package` and the cases added to `record/none-default` (S1, S3); `test-rules-core.sh` (S46), `test-rules-docs.sh` (S66), `test-compare-outputs.sh` (S88), `test-rules-build.sh` (S37) | S1, S3, S15, S37, S45, S46, S52, S66, S77, S82–S88 | P4-1 |

The machine checks cover the record's rule, the lid, the model, the property, the layer, the documents and the
release; §8 holds what a person reads: the words of the lid and of `EST015`, whether the provisional rates are
plausible, and the choice of judging only a written lid.

### 5.3 Coverage

| S | Aspect | Test or goal | Break it by | Task |
| --- | --- | --- | --- | --- |
| S1 | normal | golden `record/none-default` | keep `REC002` for a default `none` | P1-1 |
| S1 | path | golden `record/none-default` (a project's action, not the std's) | exempt only the std's parameters | P1-1 |
| S2 | data | golden `record/none-default-origin` (text and JSON); `G-API-SCHEMA` on `tests/golden/record` | give the slot the origin `null` | P1-1 |
| S3 | not applied | golden `record/none-default` (`time: Time? = 1 min` keeps `REC002`); `G-LE-SAME` on `record/default-ranged`, `record/default-every-dimension` | exempt every optional parameter | P1-1 |
| S3 | bounds | golden `record/none-default` (`mode: Cleanup = none` keeps `REC002`) | test the value's name `none` and not the optional type | P1-1 |
| S74 | not applied | golden `record/none-default` (`time: Time? = none`, with and without `until:`) | apply the rule to the time parameter | P1-1 |
| S4 | bounds | golden `record/none-default-origin` (`cover: none` is `stated`) | treat a written `none` as left out | P1-1 |
| S5 | not applied | golden `record/none-default-plain` | report the rule without `--record` | P1-1 |
| S61 | normal | `test-compare-outputs.sh` `except-pass`, `except-other`, `except-no-reason` | remove the matches from both outputs and accept any difference | P1-2 |
| S62 | not applied | `test-compare-outputs.sh` `except-other`, `except-stderr`, `except-status`, `except-file-one-side` | remove the text from stdout only and accept the rest | P1-2 |
| S80 | bounds | `test-compare-outputs.sh` `except-bad-regex` | compile the regex inside the worker thread | P1-2 |
| S63 | bounds | `test-compare-outputs.sh` `except-stale`, `except-colon` | end the regex at the first colon | P1-2 |
| S81 | path | `test-compare-outputs.sh` `except-exact-first`, `except-no-fallback` | apply the `except` of a line of the context `*` before the exact line; pass a refused run on to the context's line of the path `*` | P1-2 |
| S6 | data | `G-LE-SAME` (no line for `actiondef/duplicate`) | put `enum Lid` after `enum Heat` | P2-1 |
| S7 | data | `G-STD-PHRASES`; golden `state/simmer-lid` (the IR's arguments) | name the parameter `cover` | P2-1 |
| S8 | normal | golden `state/simmer-lid` | drop `covered` from the enum | P2-1 |
| S9 | path | `G-LE-SAME` (the `except` lines of §9 on 427 contexts) | print `lid=?` for an argument left out | P2-1 |
| S10 | path | golden `record/simmer-lid` | give `lid` the default `uncovered` | P2-1 |
| S11 | bounds | golden `argcheck/lid-values` | accept any name as a lid | P2-1 |
| S12 | bounds | golden `argcheck/lid-values` | type `lid` as `Heat?` | P2-1 |
| S13 | bounds | golden `argcheck/lid-values` | type `lid` as `String?` | P2-1 |
| S14 | not applied | golden `actions/lid-only-simmer` (each of the six actions) | add `lid` to `boilFromCold` | P2-1 |
| S15 | not applied | goldens `state/simmer-lid`, `sched/simmer-lid` (with the estimates on and off; 0 errors, its recipes named `coveredPot`, `uncoveredPot` and `unsaidPot` since P4-1) | make a covered `simmer` take half its time | P2-1, P4-1 |
| S16 | path | golden `names/lid-local-enum` | resolve `simmer`'s `Lid` in the project | P2-1 |
| S17 | data | `G-LE-SAME`; S17's `git diff --diff-filter=M` lists only the five files | write `lid: covered` in `samples/T2/misoSoup.ozen` | every gate |
| S18 | normal | `lid-text.test.mjs` (the values `stepValues` gives) | give a food's kind only | P2-2 |
| S19 | normal | `lid-text.test.mjs` (English: the step, `.next`, `.until`, the schedule) | leave `[covered]` out of `action-simmer`'s `.next` | P2-2 |
| S20 | normal | `lid-text.test.mjs` (Japanese) | leave `[covered]` out of the Japanese phrase | P2-2 |
| S21 | normal | `lid-text.test.mjs` | render `uncovered` as the other branch | P2-2 |
| S22 | not applied | `G-REND-TESTS` (`recipe-text.test.mjs` against `renderers/test/expected`; `lid-text.test.mjs`); `G-REND-OUTPUTS`; `G-LE-SURFACE`'s third number | make the other branch `Simmer { $x } with the lid { $lid }` | P2-2 |
| S23 | data | `G-STD-PHRASES` (`unknown args`); `lid-text.test.mjs` (`lid: none`) | select on `$lid-value`; give `[none]` a sentence of its own | P2-2 |
| S24 | documents | `G-DOCS-EXAMPLES`; §5.2's grep | write the example with `lid: ajar` | P2-2 |
| S25 | normal | golden `estimates/evaporation-uncovered` (`258 min`); `G-EST-ORACLE` | compare with `B`'s lower end | P3-2 |
| S26 | bounds | golden `estimates/evaporation-uncovered` (`257.5 min`, and the `555 ml` case at the rounded end); `G-EST-ORACLE` (the case at `B`'s upper end) | compare with `>=`; round `B`'s upper end down | P3-2 |
| S27 | bounds | golden `estimates/evaporation-uncovered` (`250..260 min`) | compare the written time's upper end | P3-2 |
| S28 | not applied | golden `estimates/evaporation-not-judged` (covered) | judge every value of `Lid` | P3-2 |
| S29 | not applied | golden `estimates/evaporation-not-judged` (no lid, `lid: none`) | judge `none` as `uncovered` | P3-2 |
| S30 | not applied | golden `estimates/evaporation-off`; `G-LE-LANG` | make the request with the estimates off | P3-2, P3-3 |
| S31 | path | golden `estimates/evaporation-record` | skip the request under `--record` | P3-2 |
| S32 | time | goldens `estimates/evaporation-not-judged` (`until:` alone), `estimates/evaporation-until-timed` | judge an `until:` step by its estimated time | P3-2 |
| S33 | not applied | golden `estimates/evaporation-not-judged` (a volume unknown) | count an unknown volume as 0 | P3-2 |
| S34 | not applied | golden `estimates/evaporation-not-judged` (no liquid) | report a step without a liquid | P3-2 |
| S35 | time | golden `estimates/evaporation-heated`; `G-EST-ORACLE` (the heated case) | add the rise to a heated pot; make the request inside `ozni_sema_written_time` | P3-2 |
| S36 | not applied | golden `estimates/evaporation-heat-missing` | fall back to the `low` rate | P3-2 |
| S37 | not applied | the variants `no-properties` and `no-names` built with `build-plain.sh --estimates`, on `estimates/evaporation-uncovered` (§5.2) | read a built-in rate when the property is missing | P3-2 |
| S38 | normal | golden `estimates/evaporation-two-liquids` | judge the first liquid's volume only; report once per liquid | P3-2 |
| S75 | time | golden `estimates/evaporation-per-step` | carry the evaporated volume to the next step | P3-2 |
| S76 | path | golden `estimates/evaporation-servings` | read the recipe's written amounts in place of the ledger's; scale the rate by the calibration | P3-2 |
| S77 | path | golden `bundle/estimates-evaporation`; `G-BUNDLE-STABLE` | leave `evaporationRate` out of `take_estimates` | P3-1 |
| S39 | path | goldens `estimates/evaporation-override`, `estimates/evaporation-rate-faults` (`EST007`) | read the package's property only | P3-1, P3-2 |
| S40 | path | golden `estimates/evaporation-other-enum` | find the lid by the parameter's name | P3-2 |
| S41 | path | golden `estimates/evaporation-levels`; `G-API-EMIT-SAME` | report `EST015` at the level `ERROR` | P3-2 |
| S42 | not applied | golden `estimates/evaporation-same` (the IR's amounts equal, covered and uncovered); `G-API-ESTIMATES-LAYER` (every input with the estimates on and off) | lower the liquid's volume in the ledger | P3-2 |
| S43 | path | golden `estimates/evaporation-menu` | make the request only in a recipe's own run | P3-2 |
| S44 | data | golden `estimates/evaporation-json` (`estimates.sources`) | leave the rate's source out of `ozni_estimates_note` | P3-2 |
| S45 | bounds | golden `estimates/evaporation-overflow` | ignore the status of `ozni_ival_div` | P3-2 |
| S46 | data | `G-CORE-GOLDEN` (the five goldens that print the registry, §3), `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, `G-STD-PHRASES`, `em-diag-kinds.test.mjs`, `G-DOCS-REFERENCE` | insert `EST015` before `EST014` | P3-2 |
| S47 | data | `G-STD-PROVENANCE`; `G-STD-SOURCES` | leave the property without `@source` | P3-1 |
| S48 | bounds | golden `estimates/evaporation-rate-faults` (an unknown key; a key twice) | skip the keys' check | P3-1 |
| S49 | bounds | golden `estimates/evaporation-rate-faults` (`min/L`; not a record) | check the kind of `riseTime` | P3-1 |
| S50 | bounds | golden `estimates/evaporation-rate-faults` (`0..5 ml/min`) | accept a lower end of 0 | P3-1 |
| S51 | bounds | golden `estimates/evaporation-rate-faults` (`30..10 ml/min`) | skip the reversed check | P3-1 |
| S52 | not applied | golden `estimates/evaporation-rate-twice` | use the second value of a key written twice | P3-2 |
| S53 | normal | `debug std-check`'s last line before and after; `G-STD-CHECK` | write the package's `high` as `30..10 ml/min` | P3-1 |
| S54 | data | `test-rules-core.sh` `estimates-separate-evaporation`; `G-CORE-ESTIMATES-SEPARATE` | leave the name out of the rule's list | P3-1 |
| S55 | path | golden `estimates/evaporation-name-hidden` | declare the property in `stdlib/` | P3-1 |
| S56 | data | `G-STD-PHRASES` | leave `property-evaporation-rate` out of `phrases/ja.ftl` | P3-1 |
| S57 | data | `G-CORE-LANG-ITEMS` (the allow line of `uncovered` names `record_out.c` only, §3); `test-check-lang-items.sh` `allow-other-file` | write `"uncovered"` in `core/src/sema.c` | P3-2 |
| S58 | path | `test-check-estimates-layer.sh` `no-properties-evaporation`; `G-API-ESTIMATES-LAYER` | leave `evaporationRate` out of `PROPERTY` | P3-1 |
| S59 | path | `G-LE-LANG`; `G-API-ESTIMATES-LAYER` (the outputs with the estimates on, which `G-LE-LANG` does not read) | report `EST015` with the estimates off | P3-3, P4-2 |
| S60 | path | `G-EST-ORACLE`; `test-es-oracle.sh` `evaporation-broken` | leave the rise out of the core's `B` | P3-2 |
| S78 | data | `G-EST-ORACLE`; `test-es-oracle.sh` `evaporation-rates-unordered` | write the package's `high` as `40..60 ml/min` | P3-1 |
| S79 | not applied | §5.2's command on copies of the samples and renderer inputs | judge `until:` steps by their estimated time | P3-2 |
| S64 | data | `G-LE-SEARCHED` | add no search entry | P3-1 |
| S65 | data | `G-STD-SOURCES` | cite a source whose quote lacks the upper number | P3-1 |
| S66 | documents | `G-DOCS-EXAMPLES`; §5.2's greps (the table row) | leave the table row of `EST015` out | P3-2 |
| S67 | documents | `G-DOCS-REFERENCE` | edit `reference/diagnostics.md` by hand | P3-2 |
| S68 | path | `G-LE-SAME` at each gate | change `fry`'s default heat to `high` (a phrase is not seen by the comparison, whose renderer is a stand-in) | every gate |
| S69 | data | `G-LE-SURFACE` at each gate; `G-VOCAB-FROZEN` | add `lid` to `spec/vocab/actions.yaml` | every gate |
| S70 | data | `G-LE-PUBLIC` at each gate | name the scratch folder's path in a commit message | every gate |
| S71 | time | `G-LE-TIME` | build the range end with `-O0` | every gate |
| S72 | path | `G-LE-RELEASE`; `G-REPO-RELEASE-PUBLISHED` | tag before `scripts/bump-version.sh` | P4-4 |
| S73 | data | `G-LE-EST-VERSION`; `G-REPO-VERSION` | add the property and leave the version | P4-3 |
| S1 | path | golden `record/none-default` (a menu's body; `rest: Time? = none`), golden `record/none-default-package` (a dependency's action) | exempt only the actions of the recipe's own module | P4-1 |
| S3 | not applied | golden `record/none-default` (`cover: Tint? = pale`, the step's `time: Time = 5 min`), golden `record/none-default-package` (`cover: Shade? = light`) | exempt every optional parameter | P4-1 |
| S37 | not applied | `G-API-ESTIMATES-LAYER` (the variants on `estimates/evaporation-uncovered`); `test-rules-build.sh` `api-estimates-layer-no-properties-keeps-rate`, `-no-names-keeps-rate`, `-no-est015` | leave `evaporationRate` out of `PROPERTY` | P4-1 |
| S45 | bounds | golden `estimates/evaporation-overflow` (`slowRise`: a `riseTime` whose `high` overflows the rise) | read an overflow of the rise as no rise | P4-1 |
| S46 | data | `G-CORE-DIAG-APPEND` (the order of each category); `test-rules-core.sh` `diag-append-inserted-in-category`, `diag-append-inserted-excused`, `diag-append-excuse-unused`, `diag-append-other-category-after` | insert `EST015` before `EST014`; compare the whole file's order instead of each category's | P4-1 |
| S52 | not applied | golden `estimates/evaporation-rate-twice-reversed` | use the first value of a key written twice | P4-1 |
| S66 | documents | `G-DOCS-ESTIMATES`; `test-rules-docs.sh` `estimates-docs-row-missing`, `-row-twice`, `-row-name`, `-row-retired`, `-property-readme`, `-property-reference` | leave the table row of `EST015` out; drop `evaporationRate` from `estimates/README.md` | P4-1 |
| S77 | path | golden `bundle/estimates-evaporation-bundled` (the bundled file checked) | read the package's `evaporationRate` in place of the module's | P4-1 |
| S82 | not applied | golden `estimates/evaporation-released-liquid` (`tomatoPot`, `heavierPot`, `twoOnions`); `G-EST-ORACLE` (`501 g` of onion); `test-es-oracle.sh` `evaporation-released-judged` | judge every pot whatever its food weighs | P4-1 |
| S82 | bounds | golden `estimates/evaporation-released-liquid` (`evenPot`: `300 g` on `300 ml` is judged; `twoOnions`: a mass that may exceed); `G-EST-ORACLE` (`500 g` of onion) | skip a pot whose mass equals its liquid; skip only a mass whose lower end is above the liquid's upper end | P4-1 |
| S83 | normal | golden `estimates/evaporation-released-liquid` (`oiledPot`, `oilOnly`); `G-EST-ORACLE` (the pot with oil); `test-es-oracle.sh` `evaporation-oil-evaporates` | count oil as boiling away | P4-1 |
| S84 | data | the goldens that print `EST015`; `em-diag-kinds.test.mjs`; `G-EST-ORACLE` | print the boil-away time with `ozni_estimate_seconds` | P4-1 |
| S85 | not applied | golden `estimates/evaporation-composite` (`noHeatParam`) | read the heat as `low` when the action has no `Heat` | P4-1 |
| S86 | path | golden `estimates/evaporation-composite` (`viaComposite`) | report the composite's `EST015` at the recipe's call | P4-1 |
| S87 | path | golden `estimates/evaporation-dep-rate` | read a dependency's `evaporationRate` for every module | P4-1 |
| S88 | bounds | `test-compare-outputs.sh` `except-newline`, `except-empty-match`, `except-any` | drop the test of a line break; drop the test of the empty text | P4-1 |

The coverage check (after P0-1 and at P4-1; nothing and 0):

```bash
diff <(sed -n '/^## 4\./,/^## 5\./p' plans/ozen-lid-evaporation.md | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' plans/ozen-lid-evaporation.md | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)
sed -n '/^## 8\./,/^## 9\./p' plans/ozen-lid-evaporation.md | grep '^- ' | grep -vc 'Reason a command cannot decide:'
```

The independent audit of the draft (2026-12-16, a subagent that read §1, §3, §4, §8 and the lists, the core, the
scripts and the goldens, and ran probes on builds of `8edff77a` and of the prototype) gave 26 findings (4 high, 9
medium, 13 low). 25 were taken; one is answered:

- High: a record slot with the origin `null` fails `G-API-SCHEMA` on 10 goldens (1): D7 leaves the slot out, S2, R2,
  §3. A bundle drops a project's `evaporationRate` (2): D11, S77, §4.11, `G-LE-SURFACE`. `G-LE-LANG` with
  `--base-inputs` runs Phase 3's goldens on P2's build, which refuses `liquidBoilsAway` (3): it runs on P2's inputs
  only. The prototype's rule tested the name `none`, not the optional type (4): D7, S3.
- Medium: a step's time with the default `none` and `until:` (5): D7's exception, S74. Four goldens are green at their
  parent (6): §5.2. `G-STD-PHRASES` asks no `value-*` of an enum, and the sentences never print the value (7): D9
  adds none, S23. `empty` keeps the properties, and the layer check does not compare `EST` codes (8): S37 and its
  command. `G-DOCS-EXAMPLES` counts the examples of `reference/estimates.md` (9): `ci/goals.tsv` in §4.11, §5.2, §3.
  Steps in a row (10): §1, D10, S75. §8's parts a command decides (11): S78, S79, §8. `except`'s cases on stderr, the
  status, the files and a bad regex (12): S62, S80, §5.2. The request inside `ozni_sema_written_time` misses a heated
  pot (13): D10, S35's break.
- Low: §9's order `CONTEXT | PATH | REASON` (14). Three written commands print only definitions (15): §4.10. The
  kinds of `EST015`'s arguments (16): D12. The facts of §3 (17). `debug.std-check` does not change (18): §4.10.
  `cookRice` in S14 (19). `.next`, `.until` and the schedule (20): S19, §5.2. A source of one value only (21): D14.
  The date of a search (22): `G-LE-SEARCHED`, S64. The rounded end, `lid: none` written, S52's break (23): S26, S29,
  S23, S52. S17's "among" (24). The servings and the calibration (25): D10, S76. S68's break, which the comparison
  could not see: a default heat.
- Answered (26): a line `* | PATH` for a path that prints the definitions and the IR together (`check.emit-all`,
  `check.mask-*`) accepts any change of the IR in it — the same context's `check.emit-ir` and `debug.ir` are
  `except` lines, which fail on any IR change but the lid, so a change of the IR is still reported there.

The audit of P4-1 (2026-12-16, a subagent that read §1, §4, §8, the lists of §3 and §4.10, the goldens and cases
written, and ran probes on a build of the range) gave 18 findings (2 high, 5 medium, 9 low, and 2 checks that ran at
no gate). Each fault was fixed with its test first; each finding is a row of the table above or answered here:

- High: `sched/simmer-lid` checked nothing, its recipes `covered` and `uncovered` hiding the values of `Lid` (1):
  the recipes renamed, the expected outputs with no error, S15's row, §3; no other golden the range adds hides a value
  of an enum. A pot of `1000 g` of tomato and `100 ml` of water was `EST015` (2): D10, S82, S83, R4, §8, the golden
  `estimates/evaporation-released-liquid` and the oracle's cases.
- Medium: a rise that overflows was read as no rise (3): D10, S45. A bundled file checked (4): S77's row. The
  variants without `evaporationRate` ran at no gate (5): S37's row, `G-API-ESTIMATES-LAYER`. `EST015`'s text mixed
  minutes and seconds (6): D12, S84, §8. `G-LE-LANG` does not read the outputs with the estimates on (7): §5, the
  rows of S42 and S59.
- Low: an absent argument in a menu's body, of a dependency's action, of an optional `Time` that is not the step's
  time, and an optional default that is a value (8): S1, S3. A key written twice in the other order (9): S52. A
  `Lid` without a `Heat` (10): S85. A composite action's `simmer` (11): S86. A dependency's `evaporationRate` (12):
  S87. `render` beside the paths of R8 (13): R8. `9c7a983b` (14): §5.1. An `except` line whose pattern matches a line
  break or anything (15): S88.
- Gates: the order of the registry in its history (16): S46, `G-CORE-DIAG-APPEND`. The rows of `EST` and the
  properties in the estimates' documents (17): S66, `G-DOCS-ESTIMATES`.
- Answered (18): an `except` pattern that matches any text that is not empty (`.+`) is not refused by S88's rule;
  the 27 lines of §9 are plain texts, and a wider rule would need to guess which patterns are too wide, so it is
  left for a later plan that writes a pattern of that kind.

---

## 6. Phases and tasks

Each phase gate runs `G-LE-PUSH`, `G-LE-SAME`, `G-LE-SURFACE`, `G-LE-TIME`, `G-LE-PUBLIC`,
`scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads `G-LE-CI` before the next phase; from the phase gate P3 on, it
runs `G-LE-LANG` too. Reports name each platform: "Linux: goals pass. macOS, iOS, Android, WebAssembly: in CI". A
test's mutation check (§5.3, "Break it by") is part of each task's done condition: the break makes the test fail and
the undo makes it pass, recorded as a self-test case or one line of the commit message. A task that changes outputs
writes their `- Changed output:` lines in §9 before its phase gate; its red expected outputs, its green goldens and
its code are separate commits, in that order, and the green commit's SHA is a line of
`scripts/red-first-exceptions.txt` (D1).

### Phase 0 — start

| ID | Task | Done when |
| --- | --- | --- |
| P0-1 | Commit this file and the overview item (``- `plans/ozen-lid-evaporation.md`: the lid of `simmer`, `EST015` for a liquid that boils away, and the release 0.8.0 (plan 8); goals `G-LE-*`. In progress.``, generated files included); record the range start and the 11 not-run goals in §9; the confirmation of §3.1 for P0-1 | the range start equals `git rev-parse HEAD~1` at that commit; the two commands of §5.3 give nothing and 0; `G-LE-LINT` |
| P0-2 | Phase gate (push of the start) | `G-LE-CI` |

### Phase 1 — an absent argument and the comparison's `except`

| ID | Task | Done when |
| --- | --- | --- |
| P1-1 | D7: the red goldens of §5.2, then the green one, each in a commit; in `core/src/sema.c`, no `REC002` and no slot for an argument of an optional type left to the default `none`, but a step's time; the line of the green commit; a sentence of `reference/language.md`'s records (`:1824`–`:1832`); the new goldens' lines in §9; the confirmation of §3.1 (S1–S5, S74) | its goldens fail at the parent and pass; `G-CORE-GOLDEN`; `G-API-SCHEMA`; `G-DOCS-EXAMPLES`; `G-LE-SAME` with the lines of §9 |
| P1-2 | D3: the cases of `scripts/test-compare-outputs.sh` first; `except` in `scripts/compare-outputs.py` (a pattern beside `INFO_ONLY`, applied in `one`); the paragraph of `docs/gates.md` on the comparison (S61–S63, S80, S81) | the script fails at the parent (9 of its cases; `except-pass`, `except-stale`, `except-colon` and `except-exact-first` pin what must not change and pass there too) and passes; `G-REPO-SELFTESTS`; `G-DOCS-LINKS` |
| P1-3 | Phase gate | `G-LE-PUSH`, `G-LE-SAME`, `G-LE-SURFACE`, `G-LE-TIME`, `G-LE-PUBLIC`, `G-LE-CI` |

### Phase 2 — the lid

| ID | Task | Done when |
| --- | --- | --- |
| P2-1 | D5, D6, D8: the red goldens and expected outputs of §5.2, then the green ones, each in a commit; then one commit of `stdlib/prelude.ozen` (`enum Lid` after `enum Preference`, `simmer`'s `lid`), the three IR examples of `reference/language.md`, and `reference/std.md` and `reference/ai-guide.md` regenerated; the lines of §9 of §4.10 for Phase 2 (the definitions by path, the arguments by path with `except`, each command written in a golden, the new goldens by context); the confirmation of §3.1 (S6–S17) | its goldens fail at the parent and pass; `G-CORE-GOLDEN`; `G-SAMPLE-CHECK`; `G-STD-STATIC`; `G-STD-LISTS`; `G-DOCS-EXAMPLES`; `G-DOCS-REFERENCE`; `G-LE-SAME` with the lines of §9 |
| P2-2 | D9: `renderers/test/lid-text.test.mjs` first; `NAME-kind` of a named argument in `renderers/lib/recipe.mjs`; the phrases of `simmer` (the step, `.next`, `.until`) in `phrases/en.ftl` and `phrases/ja.ftl`; the lid in `reference/language.md` (how it is written, that `--record` does not ask for it, an example) (S18–S24) | the test fails at the parent and passes; `G-REND-TESTS`; `G-REND-OUTPUTS`; `G-STD-PHRASES`; `G-DOCS-EXAMPLES`; §5.2's grep; `G-LE-SURFACE`'s third number 0 |
| P2-3 | Phase gate; its line in §9 names its push (`G-LE-LANG` reads it) | `G-LE-PUSH`, `G-LE-SAME`, `G-LE-SURFACE`, `G-LE-TIME`, `G-LE-PUBLIC`, `G-LE-CI` |

### Phase 3 — evaporation

| ID | Task | Done when |
| --- | --- | --- |
| P3-1 | D11, D13, D14: the search of `evaporationRate`'s three values, an entry of `spec/sources/search-log.yaml` with an English `reason` (and a `source` of `estimates/sources.ozen` if one is accepted); the cases of `scripts/test-rules-core.sh` and `scripts/test-check-estimates-layer.sh` and the red goldens first; the property in `estimates/prelude.ozen`, its lang item, its checks in `core/src/estimate_check.c`, `take_estimates` of `core/src/bundle.c`, `PROPERTY` of `scripts/check-estimates-layer.py`, the rule `estimates-separate`, the phrases `property-evaporation-rate`; `reference/estimates.md` (the property and its checks), `estimates/README.md`, `docs/gates.md` (the variant `no-properties`); the lines of §9 (S47–S56, S58, S64, S65, S77) | its cases and goldens fail at the parent and pass; `G-STD-SOURCES`; `G-STD-PROVENANCE`; `G-STD-CHECK`; `G-LE-SEARCHED`; `G-CORE-ESTIMATES-SEPARATE`; `G-API-ESTIMATES-LAYER`; `G-BUNDLE-STABLE`; `G-STD-PHRASES`; `G-DOCS-EXAMPLES`; `G-LE-SAME` |
| P3-2 | D10, D12, D15: the red goldens, the case of `scripts/test-es-oracle.sh` and the oracle's cases and its check of the rates first; then one commit of the implementation: `EST015` appended to `core/src/diag_codes.def`, the lang item `uncovered`, the request beside the written time (`core/src/sema.c`, `core/src/state.c`, `core/src/estimate_req.h`), the boil-away time (`core/src/estimate.c`, `core/src/estimate.h`), the diagnostic (`core/src/estimate_stage.c`), `core/tests/diag-names.txt`, the phrases `diag-liquid-boils-away`, `renderers/lib/names.mjs` and `em-diag-kinds.test.mjs`; `G-EST-ORACLE`'s least count in `scripts/rules_build.py`; the model, its example and the table row in `reference/estimates.md`, the count of its examples in `ci/goals.tsv`, `reference/diagnostics.md` and `reference/ai-guide.md` regenerated; the lines of §9; the confirmation of §3.1; §5.2's commands of the variants (S37) and of the samples with a lid (S79) (S25–S46, S57, S60, S66, S67, S75, S76, S78, S79) | its goldens and cases fail at the parent and pass; the two commands of §5.2 give no `EST015`; `G-CORE-GOLDEN`; `G-EST-ORACLE`; `G-API-ESTIMATES-LAYER`; `G-API-EMIT-SAME`; `G-CORE-DIAG-APPEND`; `G-CORE-DIAG-REGISTRY`; `G-CORE-LANG-ITEMS`; `G-CORE-TABLES`; `G-STD-PHRASES`; `G-REND-TESTS`; `G-DOCS-EXAMPLES`; `G-DOCS-REFERENCE`; `G-LE-SAME` |
| P3-3 | Phase gate, with `G-LE-LANG` | `G-LE-PUSH`, `G-LE-SAME`, `G-LE-SURFACE`, `G-LE-TIME`, `G-LE-PUBLIC`, `G-LE-LANG`, `G-LE-CI` |

### Phase 4 — the audit, the versions, the release and the end

| ID | Task | Done when |
| --- | --- | --- |
| P4-1 | Audit: a subagent reads §1, §4, §8, the lists of §3 and §4.10, the goldens and cases written, and lists claims and aspects missing from §5.3 and items of §8 a command could decide; each is added or answered at the end of §5.3, and a fault it finds is fixed with its test first | the two commands of §5.3 give nothing and 0; the goals of each fix |
| P4-2 | Last gate: `G-LE-PUSH`, `G-LE-SAME`, `G-LE-SURFACE`, `G-LE-TIME`, `G-LE-PUBLIC`, `G-LE-LANG`; push | the six goals; `G-LE-CI` |
| P4-3 | The estimates' version to the next minor (D2), in one commit with `reference/estimates.md`'s lines `estimates version=` (three after P3-2) and `cli/README.md`'s bundle header (S73) | `G-LE-EST-VERSION`; `G-REPO-VERSION`; `G-DOCS-EXAMPLES` |
| P4-4 | The release: `scripts/bump-version.sh 0.8.0`, the commit `Release 0.8.0`, push, `G-LE-CI` on it; the tag `v0.8.0` at it, pushed; the `release.yml` run read (S72) | `G-LE-PUSH` before the tag; `G-LE-CI`; `G-LE-RELEASE`; the `release.yml` run of the tag succeeded (`gh run list --workflow release.yml --branch v0.8.0`) |
| P4-5 | The commit that records the end in §9, moves this file to a line of `plans/README.md` and removes the overview item; push (D16) | after it, `test ! -e plans/ozen-lid-evaporation.md`, `grep -c 'ozen-lid-evaporation' .rulesync/rules/overview.md` is 0, `grep -c 'ozen-lid-evaporation.md' plans/README.md` is 1, `grep -c 'G-LE-' ci/goals.tsv` is 0, `G-LE-PUBLIC`, and `G-LE-CI` |

---

## 7. Dependencies and files

| ID | Depends on | Files |
| --- | --- | --- |
| P0-1 | — | this file, `.rulesync/rules/overview.md`, the generated agent files |
| P0-2 | P0-1 | — (push) |
| P1-1 | P0-2 | `core/src/sema.c` (the record of a default; the slots of a call), `tests/golden/record/none-default*`, `scripts/red-first-exceptions.txt`, `reference/language.md` (one sentence), this file (§9; §3 for the facts found at the task) |
| P1-2 | P0-2 | `scripts/compare-outputs.py`, `scripts/test-compare-outputs.sh`, `docs/gates.md` |
| P1-3 | P1-1, P1-2 | — (push) |
| P2-1 | P1-3 | `stdlib/prelude.ozen`, `tests/golden/state`, `tests/golden/argcheck`, `tests/golden/actions`, `tests/golden/names`, `tests/golden/record/simmer-lid.*`, `tests/golden/sched`, the expected outputs §4.10 names, `scripts/red-first-exceptions.txt`, `reference/language.md` (the three IR examples), `reference/std.md`, `reference/ai-guide.md`, `scripts/lang-items-allow.txt` (D6), this file (§9; §2, §3, §4.11 for the facts found at the task) |
| P2-2 | P2-1 | `renderers/lib/recipe.mjs`, `renderers/test/lid-text.test.mjs`, `phrases/en.ftl`, `phrases/ja.ftl`, `reference/language.md` (the lid's paragraph) |
| P2-3 | P2-2 | this file (§9) |
| P3-1 | P2-3 | `spec/sources/search-log.yaml`, `estimates/sources.ozen` (if a source is accepted), `estimates/prelude.ozen`, `core/src/estimate_items.def`, `core/src/estimate_check.c`, `core/src/bundle.c`, `tests/golden/bundle/estimates-evaporation`, `scripts/check-estimates-layer.py`, `scripts/test-check-estimates-layer.sh`, `scripts/rules_core.py`, `scripts/test-rules-core.sh`, `phrases/en.ftl`, `phrases/ja.ftl` (the property's phrase), `tests/golden/estimates/evaporation-rate-faults/`, `tests/golden/estimates/evaporation-name-hidden.*`, `reference/estimates.md` (the property), `estimates/README.md`, `docs/gates.md` (the variant), this file (§9) |
| P3-2 | P3-1 | `ci/goals.tsv` (`G-DOCS-EXAMPLES`'s count), `core/src/diag_codes.def`, `core/src/lang_items.def`, `core/src/sema.c`, `core/src/sema_int.h`, `core/src/state.c`, `core/src/estimate.c`, `core/src/estimate.h`, `core/src/estimate_req.h`, `core/src/estimate_stage.c`, `core/tests/diag-names.txt`, `scripts/state-functions.txt` (if asked), `phrases/en.ftl`, `phrases/ja.ftl` (the diagnostic's phrase), `renderers/lib/names.mjs`, `renderers/test/em-diag-kinds.test.mjs`, `scripts/es-oracle.py`, `scripts/test-es-oracle.sh`, `scripts/rules_build.py`, `scripts/test-rules-build.sh` (if its fake oracle needs it), `tests/golden/estimates/evaporation-*` (but P3-1's), `tests/golden/bundle/estimates-evaporation/expected.out`, the expected outputs of the five goldens that print the registry (§3), `scripts/check-lang-items.py`, `scripts/test-check-lang-items.sh`, `scripts/lang-items-allow.txt`, `scripts/rules_core.py` and `scripts/test-rules-core.sh` (an allow line names its files, §3), `scripts/red-first-exceptions.txt`, `reference/estimates.md` (the model, the table), `reference/diagnostics.md`, `reference/ai-guide.md`, this file (§3, §4.10, §5, §9) |
| P3-3 | P3-2 | — (push) |
| P4-1 | P3-3 | this file; for its findings, the files of the part they concern |
| P4-2 | P4-1 | this file (§9) |
| P4-3 | P4-2 | `estimates/package.ozen`, `reference/estimates.md`, `cli/README.md` |
| P4-4 | P4-3 | `VERSION`, `stdlib/package.ozen`, `cli/README.md` (by `scripts/bump-version.sh`); the tag |
| P4-5 | P4-4 | this file, `plans/README.md`, `.rulesync/rules/overview.md`, the generated agent files |

P1-1 and P1-2 touch no file in common and run beside each other, each in its own worktree. P2-2 runs after P2-1:
both change `reference/language.md`, and P2-2's test renders the std's `simmer` with a lid. P3-1 and P3-2 both change
`phrases/*.ftl` and `reference/estimates.md` (different keys and sections) and run in order: P3-2 reads the property
P3-1 adds.

---

## 8. Handed to the user

- The words a cook reads for the lid, in English and Japanese (D9: `Cover and simmer …`, `Simmer … uncovered …`, `ふたをして`, `ふたをせずに`), and for `EST015` (D12); that the sentences are chosen by the lid is pinned by `lid-text.test.mjs` — Reason a command cannot decide: whether a sentence reads well to a cook is a person's reading.
- Whether `EST015` reads well with its boil-away time in whole minutes (D12, S84): `simmer uncovered for 258 min boils its liquid away, which lasts 66–258 min by the estimates`; the comparison reads the time to the second (`257.5 min`), so the printed upper end may equal the written time; the alternative is to compare with the printed upper end, which drops the warnings within its last minute — Reason a command cannot decide: whether a sentence reads well to a cook is a person's reading, and the alternative changes the model the goldens of S25 and S26 pin.
- Whether D10's rule for a pot whose liquid comes from its food is the right line (S82: the foods without `Liquid` that may weigh more than the liquids, a gram as a millilitre; S83: oil does not boil away): a pot of less food than liquid whose food gives out water may still be warned, and one of more food than liquid that gives out little is not — Reason a command cannot decide: how much water a food gives out in a pot is a datum no source of the plan gives, and where the line falls is a choice of how wary the estimates are.
- Whether D11's provisional rates (`low: 2..8`, `medium: 5..15`, `high: 10..30 ml/min`) are plausible for a home pot, and each source P3-1 accepts or refuses; their order and their bound by `riseTime` are `G-EST-ORACLE`'s (S78) — Reason a command cannot decide: `G-STD-SOURCES` checks that a quote or a calculation's `basis` holds the numbers, not that the numbers describe a home kitchen's pot or that a page is a guide in plan 7's sense.
- Whether a lid that is not written should be judged as uncovered (D10's alternative: at D11's rates it adds no warning to any sample or renderer input, S79, but it states for a recipe a lid it did not write) — Reason a command cannot decide: it is a choice of what the estimates may assume, not a fact an output shows.
- Whether a later plan gives the lid to `boilFromCold` or a value `ajar`, or lets a covered pot shorten the rise (D5) — Reason a command cannot decide: each needs a datum no source gives yet, and the scope is the owner's choice.

---

## 9. Record

Only four kinds of line: the range start, the phase gates, the changed outputs (`- Changed output: CONTEXT | PATH |
REASON`, the order `scripts/compare-outputs.py` reads, written by the task that changes them) and the end. Facts found while working change §3, §4
and §5 directly.

- Range start: c8b854e5195909b4af85c51c66859be060d50634
- Not run on this machine (`G-LE-PUSH`), the 11 goals of CI-only tools:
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
- Phase gate P0: push `3cd41561` (the start); ci.yml run 49679327300 and agents.yml run 49679327468 succeeded.
- Phase gate P1: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-LE-SAME` `compare: 2508 contexts, 78873 runs, 0 differ, 21 allowed, 0 stale`; `G-LE-SURFACE` `surface: 0 0 0`; `G-LE-TIME` `time: ok`; `G-LE-PUBLIC` `public: 0 0`; push `cf3d3f9c`; ci.yml run 49684461659 and agents.yml run 49684461652 succeeded.
- Phase gate P2: `push-local: 52 goals, 52 passed, 0 failed, 11 not run` (after `9c7a983b`, which leaves out of `G-CORE-PROPS`'s std copy a project that declares a name the copy uses: `names/lid-local-enum`'s local `enum Lid` broke it while the compiler was right); `G-LE-SAME` `compare: 2514 contexts, 79140 runs, 0 differ, 16326 allowed, 0 stale`; `G-LE-SURFACE` `surface: 0 0 0`; `G-LE-TIME` `time: ok`; `G-LE-PUBLIC` `public: 0 0`; push `9c7a983b0056fe785b27e605286a08c1f906e6fa`; ci.yml run 49694873138 and agents.yml run 49694873146 succeeded.
- Phase gate P3: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-LE-SAME` `compare: 2546 contexts, 80289 runs, 0 differ, 17317 allowed, 0 stale`; `G-LE-SURFACE` `surface: 0 0 0`; `G-LE-TIME` `time: ok`; `G-LE-LANG` `lang: 0 differ, 1 compare`; `G-LE-SEARCHED` `searched: 3 keys, 0 unsearched`; `G-LE-PUBLIC` `public: 0 0`; push `b6a4d7ca`; ci.yml run 49705032446 and agents.yml run 49705032459 succeeded.
- Phase gate P4-2 (the last gate, after the audit's repairs of P4-1): `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-LE-SAME` `compare: 2561 contexts, 80582 runs, 0 differ, 17533 allowed, 0 stale`; `G-LE-SURFACE` `surface: 0 0 0`; `G-LE-TIME` `time: ok`; `G-LE-LANG` `lang: 0 differ, 1 compare`; `G-LE-SEARCHED` `searched: 3 keys, 0 unsearched`; `G-LE-PUBLIC` `public: 0 0`; push `9324210b`; ci.yml run 49715497127 and agents.yml run 49715497076 succeeded.
- Release (P4-3, P4-4): the estimates' version `0.4.0` (`b036c89d`, `est-version: ok`); `Release 0.8.0` `74e1cd5b`, ci.yml run 49720261635 succeeded; the tag `v0.8.0`, ci.yml run 49723322285 and release.yml run 49723322240 succeeded; `G-LE-RELEASE` `release: ok`; the release was published on 2026-12-16 at 05:55 UTC with 4 assets.
- End (2026-12-16): `simmer` takes `lid: Lid? = none` (`uncovered`, `covered`), which changes no time, type or amount and which `--record` does not ask for when it is left out; the rendered recipe says the lid; the estimates gain `evaporationRate` (provisional, no source holds all three values) and `EST015 liquidBoilsAway` for an uncovered, timed simmer whose liquid boils away, judged only where the liquid is not mostly the food's own and the rise does not overflow; `compare-outputs.py` accepts `except REGEX:` lines; `G-CORE-DIAG-APPEND` sees a code inserted before a later code of its category and `G-DOCS-ESTIMATES` ties the estimates' documents to the live EST codes and properties; v0.8.0 with the estimates 0.4.0.
- Changed output: tests/golden/record/none-default.ozen | * | new golden: with the record checks on, a project's `steep` that leaves out `cover: Shade? = none` gets no `REC002` (the range start gives `REC002 ["steep", "cover", "none"]`); `time: Time? = 1 min`, `mode: Cleanup = none`, `cover: Tint? = pale` and a step's time, `time: Time? = none` with `until:` and without or `time: Time = 5 min`, keep theirs, while `rest: Time? = none` and a menu's `steep` get none; only the paths that run with the record checks differ (D7, S1, S3, S74)
- Changed output: tests/golden/record/none-default-origin.ozen | * | new golden: with the record checks on, the record has no slot `argument %N cover` for a `cover: Shade? = none` left out (the range start gives it the origin `definition`) and no `REC002` for it; a written `cover: none` stays `stated` and an `until:` step's `time: Time? = none` stays `definition`; only the paths that run with the record checks differ (D7, S2, S4, S74)
- Changed output: tests/golden/record/none-default-plain.ozen | * | new golden: its own run, without `--record`, is the same at the range start; the comparison's paths that turn the record checks on lose the `REC002` and the record slot of `cover: Shade? = none` left out, as `record/none-default` (D7, S5)
- Changed output: * | check.emit-signatures | the std's definitions print enum Lid and simmer's parameter lid: Lid? = none (D6, D8, S7)
- Changed output: * | check.emit-definitions | the std's definitions print enum Lid and simmer's parameter lid: Lid? = none (D6, D8, S7); the estimates' definitions print property evaporationRate (D11, S47); the definitions list the diagnostic EST015 liquidBoilsAway (D12, S46)
- Changed output: * | check.emit-all | the std's definitions print enum Lid and simmer's parameter lid: Lid? = none (D6, D8, S7); the estimates' definitions print property evaporationRate (D11, S47); the definitions list the diagnostic EST015 liquidBoilsAway (D12, S46)
- Changed output: * | check.mask-bindings | the std's definitions print enum Lid and simmer's parameter lid: Lid? = none (D6, D8, S7); the estimates' definitions print property evaporationRate (D11, S47); the definitions list the diagnostic EST015 liquidBoilsAway (D12, S46)
- Changed output: * | check.mask-bindings-types | the std's definitions print enum Lid and simmer's parameter lid: Lid? = none (D6, D8, S7); the estimates' definitions print property evaporationRate (D11, S47); the definitions list the diagnostic EST015 liquidBoilsAway (D12, S46)
- Changed output: * | check.mask-golden-json | the std's definitions print enum Lid and simmer's parameter lid: Lid? = none (D6, D8, S7); the estimates' definitions print property evaporationRate (D11, S47); the definitions list the diagnostic EST015 liquidBoilsAway (D12, S46)
- Changed output: * | debug.definitions | the std's definitions print enum Lid and simmer's parameter lid: Lid? = none (D6, D8, S7); the estimates' definitions print property evaporationRate (D11, S47); the definitions list the diagnostic EST015 liquidBoilsAway (D12, S46)
- Changed output: * | render | the renderer's input holds the std's definitions, which print enum Lid and simmer's parameter lid: Lid? = none (D6, D8, S7); the estimates' definitions print property evaporationRate (D11, S47); the definitions list the diagnostic EST015 liquidBoilsAway (D12, S46)
- Changed output: <global> | debug.embedded-std | the embedded std declares enum Lid and simmer's lid: Lid? = none (D6)
- Changed output: * | as-written: check --format json --emit definitions | the std's definitions print enum Lid and simmer's parameter lid: Lid? = none (D6, D8, S7); the estimates' definitions print property evaporationRate (D11, S47); the definitions list the diagnostic EST015 liquidBoilsAway (D12, S46)
- Changed output: * | as-written: debug definitions | the std's definitions print enum Lid and simmer's parameter lid: Lid? = none (D6, D8, S7); the estimates' definitions print property evaporationRate (D11, S47); the definitions list the diagnostic EST015 liquidBoilsAway (D12, S46)
- Changed output: * | as-written: check --format json --emit signatures | the std's definitions print enum Lid and simmer's parameter lid: Lid? = none (D6, D8, S7)
- Changed output: * | debug.ir | except  lid=none: a simmer without a lid prints its argument lid=none in the IR's text, and nothing else differs (D8, S9)
- Changed output: * | debug.ir.estimates-off | except  lid=none: a simmer without a lid prints its argument lid=none in the IR's text, and nothing else differs (D8, S9)
- Changed output: * | check.emit-ir | except ,\{"name":"lid","value":"none"\}: a simmer without a lid prints its argument {"name":"lid","value":"none"} in the JSON's ir and steps, and nothing else differs (D8, S9)
- Changed output: * | check.json.estimates-off | except ,\{"name":"lid","value":"none"\}: a simmer without a lid prints its argument {"name":"lid","value":"none"} in the JSON's ir and steps, and nothing else differs (D8, S9)
- Changed output: * | check.emit-steps | except ,\{"name":"lid","value":"none"\}: a simmer without a lid prints its argument {"name":"lid","value":"none"} in the JSON's ir and steps, and nothing else differs (D8, S9)
- Changed output: * | build | except  lid=none|,\{"name":"lid","value":"none"\}: a simmer without a lid prints lid=none in the IR's text and {"name":"lid","value":"none"} in the JSON that build writes, and nothing else differs (D8, S9)
- Changed output: * | build.sarif | except  lid=none|,\{"name":"lid","value":"none"\}: a simmer without a lid prints lid=none in the IR's text and {"name":"lid","value":"none"} in the JSON that build writes, and nothing else differs (D8, S9)
- Changed output: * | build.estimates-off | except  lid=none|,\{"name":"lid","value":"none"\}: a simmer without a lid prints lid=none in the IR's text and {"name":"lid","value":"none"} in the JSON that build writes, and nothing else differs (D8, S9)
- Changed output: * | as-written: debug ir | except  lid=none: a simmer without a lid prints its argument lid=none in the IR's text, and nothing else differs (D8, S9)
- Changed output: * | as-written: debug ir --entry dinner | except  lid=none: a simmer without a lid prints its argument lid=none in the IR's text, and nothing else differs (D8, S9)
- Changed output: * | as-written: debug ir --record | except  lid=none: a simmer without a lid prints its argument lid=none in the IR's text, and nothing else differs (D8, S9)
- Changed output: * | as-written: debug ir --options today | except  lid=none: a simmer without a lid prints its argument lid=none in the IR's text, and nothing else differs (D8, S9)
- Changed output: * | as-written: debug ir --estimates off | except  lid=none: a simmer without a lid prints its argument lid=none in the IR's text, and nothing else differs (D8, S9)
- Changed output: * | as-written: debug ir --entry reversedWhole | except  lid=none: a simmer without a lid prints its argument lid=none in the IR's text, and nothing else differs (D8, S9)
- Changed output: * | as-written: debug ir --entry curry | except  lid=none: a simmer without a lid prints its argument lid=none in the IR's text, and nothing else differs (D8, S9)
- Changed output: * | as-written: check --format json --emit ir | except ,\{"name":"lid","value":"none"\}: a simmer without a lid prints its argument {"name":"lid","value":"none"} in the JSON's ir and steps, and nothing else differs (D8, S9)
- Changed output: * | as-written: check --format json --emit ir,schedule,steps --kitchen home --options family --entry dinner | except ,\{"name":"lid","value":"none"\}: a simmer without a lid prints its argument {"name":"lid","value":"none"} in the JSON's ir and steps, and nothing else differs (D8, S9)
- Changed output: * | as-written: check --format json --emit ir,schedule,steps --kitchen home --entry curryRice | except ,\{"name":"lid","value":"none"\}: a simmer without a lid prints its argument {"name":"lid","value":"none"} in the JSON's ir and steps, and nothing else differs (D8, S9)
- Changed output: * | as-written: check --format json --emit ir --estimates off | except ,\{"name":"lid","value":"none"\}: a simmer without a lid prints its argument {"name":"lid","value":"none"} in the JSON's ir and steps, and nothing else differs (D8, S9)
- Changed output: * | as-written: check --record --format json --emit ir | except ,\{"name":"lid","value":"none"\}: a simmer without a lid prints its argument {"name":"lid","value":"none"} in the JSON's ir and steps, and nothing else differs (D8, S9)
- Changed output: * | as-written: check --format json --emit steps | except ,\{"name":"lid","value":"none"\}: a simmer without a lid prints its argument {"name":"lid","value":"none"} in the JSON's ir and steps, and nothing else differs (D8, S9)
- Changed output: * | as-written: check --format json --emit ir,schedule,steps --kitchen withDishwasher --cleanup afterMeal --entry dinner | except ,\{"name":"lid","value":"none"\}: a simmer without a lid prints its argument {"name":"lid","value":"none"} in the JSON's ir and steps, and nothing else differs (D8, S9)
- Changed output: * | as-written: check --format json --emit ir,schedule,steps --kitchen noCooker --entry curryRice | except ,\{"name":"lid","value":"none"\}: a simmer without a lid prints its argument {"name":"lid","value":"none"} in the JSON's ir and steps, and nothing else differs (D8, S9)
- Changed output: * | as-written: check --format json --emit ir,schedule,steps --kitchen home --entry lunch | except ,\{"name":"lid","value":"none"\}: a simmer without a lid prints its argument {"name":"lid","value":"none"} in the JSON's ir and steps, and nothing else differs (D8, S9)
- Changed output: * | as-written: check --format json --emit ir,schedule,steps --kitchen home --entry dinner | except ,\{"name":"lid","value":"none"\}: a simmer without a lid prints its argument {"name":"lid","value":"none"} in the JSON's ir and steps, and nothing else differs (D8, S9)
- Changed output: * | as-written: check --format json --emit ir,schedule,steps --kitchen home --entry buriDinner | except ,\{"name":"lid","value":"none"\}: a simmer without a lid prints its argument {"name":"lid","value":"none"} in the JSON's ir and steps, and nothing else differs (D8, S9)
- Changed output: * | as-written: check --format json --emit ir --entry porkStew | except ,\{"name":"lid","value":"none"\}: a simmer without a lid prints its argument {"name":"lid","value":"none"} in the JSON's ir and steps, and nothing else differs (D8, S9)
- Changed output: tests/golden/state/simmer-lid.ozen | * | new golden: simmer with lid: covered, lid: uncovered and no lid gives the same types, amounts and times and prints the lid in the IR; the range start gives NAM013 unknownArgument and NAM001 for the lid (D6, D8, S8, S9, S15)
- Changed output: tests/golden/state/simmer-lid.ozen | check.emit-ir | new golden: simmer with lid: covered, lid: uncovered and no lid gives the same types, amounts and times and prints the lid in the IR; the range start gives NAM013 unknownArgument and NAM001 for the lid (D6, D8, S8, S9, S15)
- Changed output: tests/golden/state/simmer-lid.ozen | check.emit-steps | new golden: simmer with lid: covered, lid: uncovered and no lid gives the same types, amounts and times and prints the lid in the IR; the range start gives NAM013 unknownArgument and NAM001 for the lid (D6, D8, S8, S9, S15)
- Changed output: tests/golden/state/simmer-lid.ozen | check.json.estimates-off | new golden: simmer with lid: covered, lid: uncovered and no lid gives the same types, amounts and times and prints the lid in the IR; the range start gives NAM013 unknownArgument and NAM001 for the lid (D6, D8, S8, S9, S15)
- Changed output: tests/golden/state/simmer-lid.ozen | debug.ir | new golden: simmer with lid: covered, lid: uncovered and no lid gives the same types, amounts and times and prints the lid in the IR; the range start gives NAM013 unknownArgument and NAM001 for the lid (D6, D8, S8, S9, S15)
- Changed output: tests/golden/state/simmer-lid.ozen | debug.ir.estimates-off | new golden: simmer with lid: covered, lid: uncovered and no lid gives the same types, amounts and times and prints the lid in the IR; the range start gives NAM013 unknownArgument and NAM001 for the lid (D6, D8, S8, S9, S15)
- Changed output: tests/golden/state/simmer-lid.ozen | build | new golden: simmer with lid: covered, lid: uncovered and no lid gives the same types, amounts and times and prints the lid in the IR; the range start gives NAM013 unknownArgument and NAM001 for the lid (D6, D8, S8, S9, S15)
- Changed output: tests/golden/state/simmer-lid.ozen | build.sarif | new golden: simmer with lid: covered, lid: uncovered and no lid gives the same types, amounts and times and prints the lid in the IR; the range start gives NAM013 unknownArgument and NAM001 for the lid (D6, D8, S8, S9, S15)
- Changed output: tests/golden/state/simmer-lid.ozen | build.estimates-off | new golden: simmer with lid: covered, lid: uncovered and no lid gives the same types, amounts and times and prints the lid in the IR; the range start gives NAM013 unknownArgument and NAM001 for the lid (D6, D8, S8, S9, S15)
- Changed output: tests/golden/state/simmer-lid.ozen | as-written: debug ir | new golden: simmer with lid: covered, lid: uncovered and no lid gives the same types, amounts and times and prints the lid in the IR; the range start gives NAM013 unknownArgument and NAM001 for the lid (D6, D8, S8, S9, S15)
- Changed output: tests/golden/state/simmer-lid.ozen | as-written: check --format json --emit ir | new golden: simmer with lid: covered, lid: uncovered and no lid gives the same types, amounts and times and prints the lid in the IR; the range start gives NAM013 unknownArgument and NAM001 for the lid (D6, D8, S8, S9, S15)
- Changed output: tests/golden/state/simmer-lid.ozen | as-written: check --format json --emit ir --estimates off | new golden: simmer with lid: covered, lid: uncovered and no lid gives the same types, amounts and times and prints the lid in the IR; the range start gives NAM013 unknownArgument and NAM001 for the lid (D6, D8, S8, S9, S15)
- Changed output: tests/golden/argcheck/lid-values.ozen | * | new golden: lid: ajar is NAM001, lid: low TYP013 and lid: "covered" TYP015; the range start gives NAM013 unknownArgument for each lid (D6, S11-S13)
- Changed output: tests/golden/argcheck/lid-values.ozen | check.emit-ir | new golden: lid: ajar is NAM001, lid: low TYP013 and lid: "covered" TYP015; the range start gives NAM013 unknownArgument for each lid (D6, S11-S13)
- Changed output: tests/golden/argcheck/lid-values.ozen | check.emit-steps | new golden: lid: ajar is NAM001, lid: low TYP013 and lid: "covered" TYP015; the range start gives NAM013 unknownArgument for each lid (D6, S11-S13)
- Changed output: tests/golden/argcheck/lid-values.ozen | check.json.estimates-off | new golden: lid: ajar is NAM001, lid: low TYP013 and lid: "covered" TYP015; the range start gives NAM013 unknownArgument for each lid (D6, S11-S13)
- Changed output: tests/golden/argcheck/lid-values.ozen | debug.ir | new golden: lid: ajar is NAM001, lid: low TYP013 and lid: "covered" TYP015; the range start gives NAM013 unknownArgument for each lid (D6, S11-S13)
- Changed output: tests/golden/argcheck/lid-values.ozen | debug.ir.estimates-off | new golden: lid: ajar is NAM001, lid: low TYP013 and lid: "covered" TYP015; the range start gives NAM013 unknownArgument for each lid (D6, S11-S13)
- Changed output: tests/golden/actions/lid-only-simmer.ozen | * | new golden: simmer takes lid: covered and six other actions give NAM013 unknownArgument; the range start gives NAM013 for simmer too and NAM001 for covered (D5, S14)
- Changed output: tests/golden/actions/lid-only-simmer.ozen | check.emit-ir | new golden: simmer takes lid: covered and six other actions give NAM013 unknownArgument; the range start gives NAM013 for simmer too and NAM001 for covered (D5, S14)
- Changed output: tests/golden/actions/lid-only-simmer.ozen | check.emit-steps | new golden: simmer takes lid: covered and six other actions give NAM013 unknownArgument; the range start gives NAM013 for simmer too and NAM001 for covered (D5, S14)
- Changed output: tests/golden/actions/lid-only-simmer.ozen | check.json.estimates-off | new golden: simmer takes lid: covered and six other actions give NAM013 unknownArgument; the range start gives NAM013 for simmer too and NAM001 for covered (D5, S14)
- Changed output: tests/golden/actions/lid-only-simmer.ozen | debug.ir | new golden: simmer takes lid: covered and six other actions give NAM013 unknownArgument; the range start gives NAM013 for simmer too and NAM001 for covered (D5, S14)
- Changed output: tests/golden/actions/lid-only-simmer.ozen | debug.ir.estimates-off | new golden: simmer takes lid: covered and six other actions give NAM013 unknownArgument; the range start gives NAM013 for simmer too and NAM001 for covered (D5, S14)
- Changed output: tests/golden/names/lid-local-enum.ozen | * | new golden: a project's enum Lid is NAM006 localOverride and simmer keeps the std's values; the range start has no std Lid (D6, S16)
- Changed output: tests/golden/names/lid-local-enum.ozen | check.emit-ir | new golden: a project's enum Lid is NAM006 localOverride and simmer keeps the std's values; the range start has no std Lid (D6, S16)
- Changed output: tests/golden/names/lid-local-enum.ozen | check.emit-steps | new golden: a project's enum Lid is NAM006 localOverride and simmer keeps the std's values; the range start has no std Lid (D6, S16)
- Changed output: tests/golden/names/lid-local-enum.ozen | check.json.estimates-off | new golden: a project's enum Lid is NAM006 localOverride and simmer keeps the std's values; the range start has no std Lid (D6, S16)
- Changed output: tests/golden/names/lid-local-enum.ozen | debug.ir | new golden: a project's enum Lid is NAM006 localOverride and simmer keeps the std's values; the range start has no std Lid (D6, S16)
- Changed output: tests/golden/names/lid-local-enum.ozen | debug.ir.estimates-off | new golden: a project's enum Lid is NAM006 localOverride and simmer keeps the std's values; the range start has no std Lid (D6, S16)
- Changed output: tests/golden/record/simmer-lid.ozen | * | new golden: with --record a simmer without a lid and one with lid: covered get no REC002 for lid; the range start gives NAM013 unknownArgument for the written lid (D6, D7, S10)
- Changed output: tests/golden/record/simmer-lid.ozen | check.emit-ir | new golden: with --record a simmer without a lid and one with lid: covered get no REC002 for lid; the range start gives NAM013 unknownArgument for the written lid (D6, D7, S10)
- Changed output: tests/golden/record/simmer-lid.ozen | check.emit-steps | new golden: with --record a simmer without a lid and one with lid: covered get no REC002 for lid; the range start gives NAM013 unknownArgument for the written lid (D6, D7, S10)
- Changed output: tests/golden/record/simmer-lid.ozen | check.json.estimates-off | new golden: with --record a simmer without a lid and one with lid: covered get no REC002 for lid; the range start gives NAM013 unknownArgument for the written lid (D6, D7, S10)
- Changed output: tests/golden/record/simmer-lid.ozen | debug.ir | new golden: with --record a simmer without a lid and one with lid: covered get no REC002 for lid; the range start gives NAM013 unknownArgument for the written lid (D6, D7, S10)
- Changed output: tests/golden/record/simmer-lid.ozen | debug.ir.estimates-off | new golden: with --record a simmer without a lid and one with lid: covered get no REC002 for lid; the range start gives NAM013 unknownArgument for the written lid (D6, D7, S10)
- Changed output: tests/golden/record/simmer-lid.ozen | build | new golden: with --record a simmer without a lid and one with lid: covered get no REC002 for lid; the range start gives NAM013 unknownArgument for the written lid (D6, D7, S10)
- Changed output: tests/golden/record/simmer-lid.ozen | build.sarif | new golden: with --record a simmer without a lid and one with lid: covered get no REC002 for lid; the range start gives NAM013 unknownArgument for the written lid (D6, D7, S10)
- Changed output: tests/golden/record/simmer-lid.ozen | build.estimates-off | new golden: with --record a simmer without a lid and one with lid: covered get no REC002 for lid; the range start gives NAM013 unknownArgument for the written lid (D6, D7, S10)
- Changed output: tests/golden/sched/simmer-lid.ozen | * | new golden: a covered, an uncovered and an unsaid simmer give the same schedule; the range start gives NAM013 unknownArgument for the lid (D5, S15)
- Changed output: tests/golden/sched/simmer-lid.ozen | check.emit-ir | new golden: a covered, an uncovered and an unsaid simmer give the same schedule; the range start gives NAM013 unknownArgument for the lid (D5, S15)
- Changed output: tests/golden/sched/simmer-lid.ozen | check.emit-steps | new golden: a covered, an uncovered and an unsaid simmer give the same schedule; the range start gives NAM013 unknownArgument for the lid (D5, S15)
- Changed output: tests/golden/sched/simmer-lid.ozen | check.json.estimates-off | new golden: a covered, an uncovered and an unsaid simmer give the same schedule; the range start gives NAM013 unknownArgument for the lid (D5, S15)
- Changed output: tests/golden/sched/simmer-lid.ozen | debug.ir | new golden: a covered, an uncovered and an unsaid simmer give the same schedule; the range start gives NAM013 unknownArgument for the lid (D5, S15)
- Changed output: tests/golden/sched/simmer-lid.ozen | debug.ir.estimates-off | new golden: a covered, an uncovered and an unsaid simmer give the same schedule; the range start gives NAM013 unknownArgument for the lid (D5, S15)
- Changed output: <global> | debug.embedded-estimates | the embedded estimates declare property evaporationRate = { low: 2..8 ml/min, medium: 5..15 ml/min, high: 10..30 ml/min } @source(provisional) (D11, S47)
- Changed output: tests/golden/estimates/evaporation-rate-faults | * | new golden: a project's evaporationRate with a key that is no value of Heat, a key twice, a value of another dimension, a lower end of 0, a range from high to low and a value that is no record gives EST003, EST004, EST008, EST011 and EST007; the range start gives no diagnostic (D11, S39, S48-S51)
- Changed output: tests/golden/estimates/evaporation-rate-faults | check.emit-ir | new golden: a project's evaporationRate with a key that is no value of Heat, a key twice, a value of another dimension, a lower end of 0, a range from high to low and a value that is no record gives EST003, EST004, EST008, EST011 and EST007; the range start gives no diagnostic (D11, S39, S48-S51)
- Changed output: tests/golden/estimates/evaporation-rate-faults | check.emit-steps | new golden: a project's evaporationRate with a key that is no value of Heat, a key twice, a value of another dimension, a lower end of 0, a range from high to low and a value that is no record gives EST003, EST004, EST008, EST011 and EST007; the range start gives no diagnostic (D11, S39, S48-S51)
- Changed output: tests/golden/estimates/evaporation-rate-faults | debug.ir | new golden: a project's evaporationRate with a key that is no value of Heat, a key twice, a value of another dimension, a lower end of 0, a range from high to low and a value that is no record gives EST003, EST004, EST008, EST011 and EST007; the range start gives no diagnostic (D11, S39, S48-S51)
- Changed output: tests/golden/bundle/estimates-evaporation | * | new golden: a bundle keeps a project's evaporationRate, which replaces the package's (EST007) and gives the project's EST015 with 960..1980 s (P3-2); the range start gives NAM013 unknownArgument and NAM001 for the lid, and its bundle stops at the error (D11, D12, S39, S77)
- Changed output: tests/golden/bundle/estimates-evaporation | check.emit-ir | new golden: a bundle keeps a project's evaporationRate, which replaces the package's (EST007) and gives the project's EST015 with 960..1980 s (P3-2); the range start gives NAM013 unknownArgument and NAM001 for the lid, and its bundle stops at the error (D11, D12, S39, S77)
- Changed output: tests/golden/bundle/estimates-evaporation | check.emit-steps | new golden: a bundle keeps a project's evaporationRate, which replaces the package's (EST007) and gives the project's EST015 with 960..1980 s (P3-2); the range start gives NAM013 unknownArgument and NAM001 for the lid, and its bundle stops at the error (D11, D12, S39, S77)
- Changed output: tests/golden/bundle/estimates-evaporation | check.json.estimates-off | new golden: a bundle keeps a project's evaporationRate, which replaces the package's (EST007) and gives the project's EST015 with 960..1980 s (P3-2); the range start gives NAM013 unknownArgument and NAM001 for the lid, and its bundle stops at the error (D11, D12, S39, S77)
- Changed output: tests/golden/bundle/estimates-evaporation | debug.ir | new golden: a bundle keeps a project's evaporationRate, which replaces the package's (EST007) and gives the project's EST015 with 960..1980 s (P3-2); the range start gives NAM013 unknownArgument and NAM001 for the lid, and its bundle stops at the error (D11, D12, S39, S77)
- Changed output: tests/golden/bundle/estimates-evaporation | debug.ir.estimates-off | new golden: a bundle keeps a project's evaporationRate, which replaces the package's (EST007) and gives the project's EST015 with 960..1980 s (P3-2); the range start gives NAM013 unknownArgument and NAM001 for the lid, and its bundle stops at the error (D11, D12, S39, S77)
- Changed output: tests/golden/bundle/estimates-evaporation | build | new golden: a bundle keeps a project's evaporationRate, which replaces the package's (EST007) and gives the project's EST015 with 960..1980 s (P3-2); the range start gives NAM013 unknownArgument and NAM001 for the lid, and its bundle stops at the error (D11, D12, S39, S77)
- Changed output: tests/golden/bundle/estimates-evaporation | build.sarif | new golden: a bundle keeps a project's evaporationRate, which replaces the package's (EST007) and gives the project's EST015 with 960..1980 s (P3-2); the range start gives NAM013 unknownArgument and NAM001 for the lid, and its bundle stops at the error (D11, D12, S39, S77)
- Changed output: tests/golden/bundle/estimates-evaporation | build.estimates-off | new golden: a bundle keeps a project's evaporationRate, which replaces the package's (EST007) and gives the project's EST015 with 960..1980 s (P3-2); the range start gives NAM013 unknownArgument and NAM001 for the lid, and its bundle stops at the error (D11, D12, S39, S77)
- Changed output: tests/golden/estimates/evaporation-heat-missing.ozen | * | new golden: a heat without a value in a project's evaporationRate gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S36)
- Changed output: tests/golden/estimates/evaporation-heat-missing.ozen | build | new golden: a heat without a value in a project's evaporationRate gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S36)
- Changed output: tests/golden/estimates/evaporation-heat-missing.ozen | build.estimates-off | new golden: a heat without a value in a project's evaporationRate gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S36)
- Changed output: tests/golden/estimates/evaporation-heat-missing.ozen | build.sarif | new golden: a heat without a value in a project's evaporationRate gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S36)
- Changed output: tests/golden/estimates/evaporation-heat-missing.ozen | check.emit-ir | new golden: a heat without a value in a project's evaporationRate gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S36)
- Changed output: tests/golden/estimates/evaporation-heat-missing.ozen | check.emit-steps | new golden: a heat without a value in a project's evaporationRate gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S36)
- Changed output: tests/golden/estimates/evaporation-heat-missing.ozen | check.json.estimates-off | new golden: a heat without a value in a project's evaporationRate gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S36)
- Changed output: tests/golden/estimates/evaporation-heat-missing.ozen | debug.ir | new golden: a heat without a value in a project's evaporationRate gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S36)
- Changed output: tests/golden/estimates/evaporation-heat-missing.ozen | debug.ir.estimates-off | new golden: a heat without a value in a project's evaporationRate gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S36)
- Changed output: tests/golden/estimates/evaporation-heated.ozen | * | new golden: a pot already simmered adds no rise, 251 min is EST015 with 3720..15000 s and 250 min nothing; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S35)
- Changed output: tests/golden/estimates/evaporation-heated.ozen | check.emit-ir | new golden: a pot already simmered adds no rise, 251 min is EST015 with 3720..15000 s and 250 min nothing; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S35)
- Changed output: tests/golden/estimates/evaporation-heated.ozen | check.emit-steps | new golden: a pot already simmered adds no rise, 251 min is EST015 with 3720..15000 s and 250 min nothing; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S35)
- Changed output: tests/golden/estimates/evaporation-heated.ozen | check.json.estimates-off | new golden: a pot already simmered adds no rise, 251 min is EST015 with 3720..15000 s and 250 min nothing; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S35)
- Changed output: tests/golden/estimates/evaporation-heated.ozen | debug.ir | new golden: a pot already simmered adds no rise, 251 min is EST015 with 3720..15000 s and 250 min nothing; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S35)
- Changed output: tests/golden/estimates/evaporation-heated.ozen | debug.ir.estimates-off | new golden: a pot already simmered adds no rise, 251 min is EST015 with 3720..15000 s and 250 min nothing; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S35)
- Changed output: tests/golden/estimates/evaporation-json.ozen | * | new golden: with EST015 the JSON's estimates.sources names provisional; the range start gives NAM013 unknownArgument and NAM001 for the lid (D12, S44)
- Changed output: tests/golden/estimates/evaporation-json.ozen | build | new golden: with EST015 the JSON's estimates.sources names provisional; the range start gives NAM013 unknownArgument and NAM001 for the lid (D12, S44)
- Changed output: tests/golden/estimates/evaporation-json.ozen | build.estimates-off | new golden: with EST015 the JSON's estimates.sources names provisional; the range start gives NAM013 unknownArgument and NAM001 for the lid (D12, S44)
- Changed output: tests/golden/estimates/evaporation-json.ozen | build.sarif | new golden: with EST015 the JSON's estimates.sources names provisional; the range start gives NAM013 unknownArgument and NAM001 for the lid (D12, S44)
- Changed output: tests/golden/estimates/evaporation-json.ozen | check.emit-ir | new golden: with EST015 the JSON's estimates.sources names provisional; the range start gives NAM013 unknownArgument and NAM001 for the lid (D12, S44)
- Changed output: tests/golden/estimates/evaporation-json.ozen | check.emit-steps | new golden: with EST015 the JSON's estimates.sources names provisional; the range start gives NAM013 unknownArgument and NAM001 for the lid (D12, S44)
- Changed output: tests/golden/estimates/evaporation-json.ozen | check.json.estimates-off | new golden: with EST015 the JSON's estimates.sources names provisional; the range start gives NAM013 unknownArgument and NAM001 for the lid (D12, S44)
- Changed output: tests/golden/estimates/evaporation-json.ozen | debug.ir | new golden: with EST015 the JSON's estimates.sources names provisional; the range start gives NAM013 unknownArgument and NAM001 for the lid (D12, S44)
- Changed output: tests/golden/estimates/evaporation-json.ozen | debug.ir.estimates-off | new golden: with EST015 the JSON's estimates.sources names provisional; the range start gives NAM013 unknownArgument and NAM001 for the lid (D12, S44)
- Changed output: tests/golden/estimates/evaporation-levels.ozen | * | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-levels.ozen | check.emit-ir | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-levels.ozen | check.emit-steps | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-levels.ozen | check.json.estimates-off | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-levels.ozen | debug.ir | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-levels.ozen | debug.ir.estimates-off | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-levels.ozen --allow liquidBoilsAway | * | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-levels.ozen --allow liquidBoilsAway | check.emit-ir | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-levels.ozen --allow liquidBoilsAway | check.emit-steps | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-levels.ozen --allow liquidBoilsAway | check.json.estimates-off | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-levels.ozen --allow liquidBoilsAway | debug.ir | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-levels.ozen --allow liquidBoilsAway | debug.ir.estimates-off | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-levels.ozen --deny EST | * | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-levels.ozen --deny EST | check.emit-ir | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-levels.ozen --deny EST | check.emit-steps | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-levels.ozen --deny EST | check.json.estimates-off | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-levels.ozen --deny EST | debug.ir | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-levels.ozen --deny EST | debug.ir.estimates-off | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-levels.ozen --deny liquidBoilsAway | * | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-levels.ozen --deny liquidBoilsAway | check.emit-ir | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-levels.ozen --deny liquidBoilsAway | check.emit-steps | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-levels.ozen --deny liquidBoilsAway | check.json.estimates-off | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-levels.ozen --deny liquidBoilsAway | debug.ir | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-levels.ozen --deny liquidBoilsAway | debug.ir.estimates-off | new golden: EST015 is a warning that @allow and --allow hide and --deny liquidBoilsAway and --deny EST make an error; the range start gives NAM013 unknownArgument and NAM001 for the lid, and NAM017 for liquidBoilsAway (D12, S41)
- Changed output: tests/golden/estimates/evaporation-menu.ozen | * | new golden: a menu's own uncovered simmer is EST015 in the menu's run; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S43)
- Changed output: tests/golden/estimates/evaporation-menu.ozen | check.emit-ir | new golden: a menu's own uncovered simmer is EST015 in the menu's run; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S43)
- Changed output: tests/golden/estimates/evaporation-menu.ozen | check.emit-steps | new golden: a menu's own uncovered simmer is EST015 in the menu's run; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S43)
- Changed output: tests/golden/estimates/evaporation-menu.ozen | check.json.estimates-off | new golden: a menu's own uncovered simmer is EST015 in the menu's run; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S43)
- Changed output: tests/golden/estimates/evaporation-menu.ozen | debug.ir | new golden: a menu's own uncovered simmer is EST015 in the menu's run; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S43)
- Changed output: tests/golden/estimates/evaporation-menu.ozen | debug.ir.estimates-off | new golden: a menu's own uncovered simmer is EST015 in the menu's run; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S43)
- Changed output: tests/golden/estimates/evaporation-not-judged.ozen | * | new golden: covered, no lid, lid: none, until: without a time, a liquid of unknown volume and no liquid give no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S28, S29, S32-S34)
- Changed output: tests/golden/estimates/evaporation-not-judged.ozen | check.emit-ir | new golden: covered, no lid, lid: none, until: without a time, a liquid of unknown volume and no liquid give no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S28, S29, S32-S34)
- Changed output: tests/golden/estimates/evaporation-not-judged.ozen | check.emit-steps | new golden: covered, no lid, lid: none, until: without a time, a liquid of unknown volume and no liquid give no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S28, S29, S32-S34)
- Changed output: tests/golden/estimates/evaporation-not-judged.ozen | check.json.estimates-off | new golden: covered, no lid, lid: none, until: without a time, a liquid of unknown volume and no liquid give no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S28, S29, S32-S34)
- Changed output: tests/golden/estimates/evaporation-not-judged.ozen | debug.ir | new golden: covered, no lid, lid: none, until: without a time, a liquid of unknown volume and no liquid give no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S28, S29, S32-S34)
- Changed output: tests/golden/estimates/evaporation-not-judged.ozen | debug.ir.estimates-off | new golden: covered, no lid, lid: none, until: without a time, a liquid of unknown volume and no liquid give no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S28, S29, S32-S34)
- Changed output: tests/golden/estimates/evaporation-off.ozen | * | new golden: with the estimates off the step of S25 gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S30)
- Changed output: tests/golden/estimates/evaporation-off.ozen | build | new golden: with the estimates off the step of S25 gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S30)
- Changed output: tests/golden/estimates/evaporation-off.ozen | build.estimates-off | new golden: with the estimates off the step of S25 gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S30)
- Changed output: tests/golden/estimates/evaporation-off.ozen | build.sarif | new golden: with the estimates off the step of S25 gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S30)
- Changed output: tests/golden/estimates/evaporation-off.ozen | check.emit-ir | new golden: with the estimates off the step of S25 gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S30)
- Changed output: tests/golden/estimates/evaporation-off.ozen | check.emit-steps | new golden: with the estimates off the step of S25 gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S30)
- Changed output: tests/golden/estimates/evaporation-off.ozen | check.json.estimates-off | new golden: with the estimates off the step of S25 gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S30)
- Changed output: tests/golden/estimates/evaporation-off.ozen | debug.ir | new golden: with the estimates off the step of S25 gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S30)
- Changed output: tests/golden/estimates/evaporation-off.ozen | debug.ir.estimates-off | new golden: with the estimates off the step of S25 gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S30)
- Changed output: tests/golden/estimates/evaporation-other-enum.ozen | * | new golden: a project's lid of its own enum gives no EST015 and a parameter of the std's Lid named cover gives EST015; the range start has no std Lid and gives NAM001 for it (D10, S40)
- Changed output: tests/golden/estimates/evaporation-other-enum.ozen | check.emit-ir | new golden: a project's lid of its own enum gives no EST015 and a parameter of the std's Lid named cover gives EST015; the range start has no std Lid and gives NAM001 for it (D10, S40)
- Changed output: tests/golden/estimates/evaporation-other-enum.ozen | check.emit-steps | new golden: a project's lid of its own enum gives no EST015 and a parameter of the std's Lid named cover gives EST015; the range start has no std Lid and gives NAM001 for it (D10, S40)
- Changed output: tests/golden/estimates/evaporation-other-enum.ozen | check.json.estimates-off | new golden: a project's lid of its own enum gives no EST015 and a parameter of the std's Lid named cover gives EST015; the range start has no std Lid and gives NAM001 for it (D10, S40)
- Changed output: tests/golden/estimates/evaporation-other-enum.ozen | debug.ir | new golden: a project's lid of its own enum gives no EST015 and a parameter of the std's Lid named cover gives EST015; the range start has no std Lid and gives NAM001 for it (D10, S40)
- Changed output: tests/golden/estimates/evaporation-other-enum.ozen | debug.ir.estimates-off | new golden: a project's lid of its own enum gives no EST015 and a parameter of the std's Lid named cover gives EST015; the range start has no std Lid and gives NAM001 for it (D10, S40)
- Changed output: tests/golden/estimates/evaporation-overflow.ozen | * | new golden: a rate, a sum of volumes or a rise that overflows gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S45)
- Changed output: tests/golden/estimates/evaporation-overflow.ozen | check.emit-ir | new golden: a rate, a sum of volumes or a rise that overflows gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S45)
- Changed output: tests/golden/estimates/evaporation-overflow.ozen | check.emit-steps | new golden: a rate, a sum of volumes or a rise that overflows gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S45)
- Changed output: tests/golden/estimates/evaporation-overflow.ozen | check.json.estimates-off | new golden: a rate, a sum of volumes or a rise that overflows gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S45)
- Changed output: tests/golden/estimates/evaporation-overflow.ozen | debug.ir | new golden: a rate, a sum of volumes or a rise that overflows gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S45)
- Changed output: tests/golden/estimates/evaporation-overflow.ozen | debug.ir.estimates-off | new golden: a rate, a sum of volumes or a rise that overflows gives no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S45)
- Changed output: tests/golden/estimates/evaporation-override.ozen | * | new golden: a project's evaporationRate replaces the package's (EST007) and gives EST015 with 960..1980 s; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S39)
- Changed output: tests/golden/estimates/evaporation-override.ozen | build | new golden: a project's evaporationRate replaces the package's (EST007) and gives EST015 with 960..1980 s; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S39)
- Changed output: tests/golden/estimates/evaporation-override.ozen | build.estimates-off | new golden: a project's evaporationRate replaces the package's (EST007) and gives EST015 with 960..1980 s; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S39)
- Changed output: tests/golden/estimates/evaporation-override.ozen | build.sarif | new golden: a project's evaporationRate replaces the package's (EST007) and gives EST015 with 960..1980 s; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S39)
- Changed output: tests/golden/estimates/evaporation-override.ozen | check.emit-ir | new golden: a project's evaporationRate replaces the package's (EST007) and gives EST015 with 960..1980 s; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S39)
- Changed output: tests/golden/estimates/evaporation-override.ozen | check.emit-steps | new golden: a project's evaporationRate replaces the package's (EST007) and gives EST015 with 960..1980 s; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S39)
- Changed output: tests/golden/estimates/evaporation-override.ozen | check.json.estimates-off | new golden: a project's evaporationRate replaces the package's (EST007) and gives EST015 with 960..1980 s; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S39)
- Changed output: tests/golden/estimates/evaporation-override.ozen | debug.ir | new golden: a project's evaporationRate replaces the package's (EST007) and gives EST015 with 960..1980 s; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S39)
- Changed output: tests/golden/estimates/evaporation-override.ozen | debug.ir.estimates-off | new golden: a project's evaporationRate replaces the package's (EST007) and gives EST015 with 960..1980 s; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S39)
- Changed output: tests/golden/estimates/evaporation-per-step.ozen | * | new golden: two uncovered steps of 200 min in a row on 500 ml are each judged alone and give no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S75)
- Changed output: tests/golden/estimates/evaporation-per-step.ozen | build | new golden: two uncovered steps of 200 min in a row on 500 ml are each judged alone and give no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S75)
- Changed output: tests/golden/estimates/evaporation-per-step.ozen | build.estimates-off | new golden: two uncovered steps of 200 min in a row on 500 ml are each judged alone and give no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S75)
- Changed output: tests/golden/estimates/evaporation-per-step.ozen | build.sarif | new golden: two uncovered steps of 200 min in a row on 500 ml are each judged alone and give no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S75)
- Changed output: tests/golden/estimates/evaporation-per-step.ozen | check.emit-ir | new golden: two uncovered steps of 200 min in a row on 500 ml are each judged alone and give no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S75)
- Changed output: tests/golden/estimates/evaporation-per-step.ozen | check.emit-steps | new golden: two uncovered steps of 200 min in a row on 500 ml are each judged alone and give no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S75)
- Changed output: tests/golden/estimates/evaporation-per-step.ozen | check.json.estimates-off | new golden: two uncovered steps of 200 min in a row on 500 ml are each judged alone and give no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S75)
- Changed output: tests/golden/estimates/evaporation-per-step.ozen | debug.ir | new golden: two uncovered steps of 200 min in a row on 500 ml are each judged alone and give no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S75)
- Changed output: tests/golden/estimates/evaporation-per-step.ozen | debug.ir.estimates-off | new golden: two uncovered steps of 200 min in a row on 500 ml are each judged alone and give no EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S75)
- Changed output: tests/golden/estimates/evaporation-rate-twice.ozen | * | new golden: a project's evaporationRate with low written twice is EST003 and low gives no EST015, while medium gives EST015 with 420..840 s; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S52)
- Changed output: tests/golden/estimates/evaporation-rate-twice.ozen | check.emit-ir | new golden: a project's evaporationRate with low written twice is EST003 and low gives no EST015, while medium gives EST015 with 420..840 s; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S52)
- Changed output: tests/golden/estimates/evaporation-rate-twice.ozen | check.emit-steps | new golden: a project's evaporationRate with low written twice is EST003 and low gives no EST015, while medium gives EST015 with 420..840 s; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S52)
- Changed output: tests/golden/estimates/evaporation-rate-twice.ozen | check.json.estimates-off | new golden: a project's evaporationRate with low written twice is EST003 and low gives no EST015, while medium gives EST015 with 420..840 s; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S52)
- Changed output: tests/golden/estimates/evaporation-rate-twice.ozen | debug.ir | new golden: a project's evaporationRate with low written twice is EST003 and low gives no EST015, while medium gives EST015 with 420..840 s; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S52)
- Changed output: tests/golden/estimates/evaporation-rate-twice.ozen | debug.ir.estimates-off | new golden: a project's evaporationRate with low written twice is EST003 and low gives no EST015, while medium gives EST015 with 420..840 s; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S52)
- Changed output: tests/golden/estimates/evaporation-record.ozen | * | new golden: with --record the step of S25 is EST015 beside the record's errors; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S31)
- Changed output: tests/golden/estimates/evaporation-record.ozen | build | new golden: with --record the step of S25 is EST015 beside the record's errors; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S31)
- Changed output: tests/golden/estimates/evaporation-record.ozen | build.estimates-off | new golden: with --record the step of S25 is EST015 beside the record's errors; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S31)
- Changed output: tests/golden/estimates/evaporation-record.ozen | build.sarif | new golden: with --record the step of S25 is EST015 beside the record's errors; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S31)
- Changed output: tests/golden/estimates/evaporation-record.ozen | check.emit-ir | new golden: with --record the step of S25 is EST015 beside the record's errors; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S31)
- Changed output: tests/golden/estimates/evaporation-record.ozen | check.emit-steps | new golden: with --record the step of S25 is EST015 beside the record's errors; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S31)
- Changed output: tests/golden/estimates/evaporation-record.ozen | check.json.estimates-off | new golden: with --record the step of S25 is EST015 beside the record's errors; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S31)
- Changed output: tests/golden/estimates/evaporation-record.ozen | debug.ir | new golden: with --record the step of S25 is EST015 beside the record's errors; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S31)
- Changed output: tests/golden/estimates/evaporation-record.ozen | debug.ir.estimates-off | new golden: with --record the step of S25 is EST015 beside the record's errors; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S31)
- Changed output: tests/golden/estimates/evaporation-same.ozen | * | new golden: the step of S25 covered and uncovered gives the same IR but the lid, and EST015 only uncovered; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S42)
- Changed output: tests/golden/estimates/evaporation-same.ozen | as-written: check --format json --emit ir | new golden: the step of S25 covered and uncovered gives the same IR but the lid, and EST015 only uncovered; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S42)
- Changed output: tests/golden/estimates/evaporation-same.ozen | check.emit-ir | new golden: the step of S25 covered and uncovered gives the same IR but the lid, and EST015 only uncovered; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S42)
- Changed output: tests/golden/estimates/evaporation-same.ozen | check.emit-steps | new golden: the step of S25 covered and uncovered gives the same IR but the lid, and EST015 only uncovered; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S42)
- Changed output: tests/golden/estimates/evaporation-same.ozen | check.json.estimates-off | new golden: the step of S25 covered and uncovered gives the same IR but the lid, and EST015 only uncovered; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S42)
- Changed output: tests/golden/estimates/evaporation-same.ozen | debug.ir | new golden: the step of S25 covered and uncovered gives the same IR but the lid, and EST015 only uncovered; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S42)
- Changed output: tests/golden/estimates/evaporation-same.ozen | debug.ir.estimates-off | new golden: the step of S25 covered and uncovered gives the same IR but the lid, and EST015 only uncovered; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S42)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup | * | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup | build | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup | build.estimates-off | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup | build.sarif | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup | check.emit-ir | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup | check.emit-steps | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup | check.json.estimates-off | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup | debug.ir | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup | debug.ir.estimates-off | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup --kitchen calibrated | * | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup --kitchen calibrated | build | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup --kitchen calibrated | build.estimates-off | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup --kitchen calibrated | build.sarif | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup --kitchen calibrated | check.emit-ir | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup --kitchen calibrated | check.emit-steps | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup --kitchen calibrated | check.json.estimates-off | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup --kitchen calibrated | debug.ir | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup --kitchen calibrated | debug.ir.estimates-off | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup --servings 2 | * | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup --servings 2 | build | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup --servings 2 | build.estimates-off | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup --servings 2 | build.sarif | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup --servings 2 | check.emit-ir | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup --servings 2 | check.emit-steps | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup --servings 2 | check.json.estimates-off | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup --servings 2 | debug.ir | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-servings.ozen --entry soup --servings 2 | debug.ir.estimates-off | new golden: the step of S25 written per serving is EST015 for one serving, nothing for --servings 2 and the same EST015 in a calibrated kitchen; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S76)
- Changed output: tests/golden/estimates/evaporation-two-liquids.ozen | * | new golden: 300 ml of water and 200 ml of dashi are summed and give one EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S38)
- Changed output: tests/golden/estimates/evaporation-two-liquids.ozen | build | new golden: 300 ml of water and 200 ml of dashi are summed and give one EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S38)
- Changed output: tests/golden/estimates/evaporation-two-liquids.ozen | build.estimates-off | new golden: 300 ml of water and 200 ml of dashi are summed and give one EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S38)
- Changed output: tests/golden/estimates/evaporation-two-liquids.ozen | build.sarif | new golden: 300 ml of water and 200 ml of dashi are summed and give one EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S38)
- Changed output: tests/golden/estimates/evaporation-two-liquids.ozen | check.emit-ir | new golden: 300 ml of water and 200 ml of dashi are summed and give one EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S38)
- Changed output: tests/golden/estimates/evaporation-two-liquids.ozen | check.emit-steps | new golden: 300 ml of water and 200 ml of dashi are summed and give one EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S38)
- Changed output: tests/golden/estimates/evaporation-two-liquids.ozen | check.json.estimates-off | new golden: 300 ml of water and 200 ml of dashi are summed and give one EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S38)
- Changed output: tests/golden/estimates/evaporation-two-liquids.ozen | debug.ir | new golden: 300 ml of water and 200 ml of dashi are summed and give one EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S38)
- Changed output: tests/golden/estimates/evaporation-two-liquids.ozen | debug.ir.estimates-off | new golden: 300 ml of water and 200 ml of dashi are summed and give one EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S38)
- Changed output: tests/golden/estimates/evaporation-uncovered.ozen | * | new golden: 500 ml of water simmered uncovered at low for 258 min is EST015 ["simmer", "15480 s", "3960..15480 s"], 257.5 min and 250..260 min give nothing, and with 555 ml 17150 s gives nothing and 17151 s EST015 with 4380..17160 s; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S25-S27)
- Changed output: tests/golden/estimates/evaporation-uncovered.ozen | check.emit-ir | new golden: 500 ml of water simmered uncovered at low for 258 min is EST015 ["simmer", "15480 s", "3960..15480 s"], 257.5 min and 250..260 min give nothing, and with 555 ml 17150 s gives nothing and 17151 s EST015 with 4380..17160 s; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S25-S27)
- Changed output: tests/golden/estimates/evaporation-uncovered.ozen | check.emit-steps | new golden: 500 ml of water simmered uncovered at low for 258 min is EST015 ["simmer", "15480 s", "3960..15480 s"], 257.5 min and 250..260 min give nothing, and with 555 ml 17150 s gives nothing and 17151 s EST015 with 4380..17160 s; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S25-S27)
- Changed output: tests/golden/estimates/evaporation-uncovered.ozen | check.json.estimates-off | new golden: 500 ml of water simmered uncovered at low for 258 min is EST015 ["simmer", "15480 s", "3960..15480 s"], 257.5 min and 250..260 min give nothing, and with 555 ml 17150 s gives nothing and 17151 s EST015 with 4380..17160 s; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S25-S27)
- Changed output: tests/golden/estimates/evaporation-uncovered.ozen | debug.ir | new golden: 500 ml of water simmered uncovered at low for 258 min is EST015 ["simmer", "15480 s", "3960..15480 s"], 257.5 min and 250..260 min give nothing, and with 555 ml 17150 s gives nothing and 17151 s EST015 with 4380..17160 s; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S25-S27)
- Changed output: tests/golden/estimates/evaporation-uncovered.ozen | debug.ir.estimates-off | new golden: 500 ml of water simmered uncovered at low for 258 min is EST015 ["simmer", "15480 s", "3960..15480 s"], 257.5 min and 250..260 min give nothing, and with 555 ml 17150 s gives nothing and 17151 s EST015 with 4380..17160 s; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S25-S27)
- Changed output: tests/golden/estimates/evaporation-until-timed.ozen | * | new golden: a step with 258 min and until: is judged by its written time, EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S32)
- Changed output: tests/golden/estimates/evaporation-until-timed.ozen | build | new golden: a step with 258 min and until: is judged by its written time, EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S32)
- Changed output: tests/golden/estimates/evaporation-until-timed.ozen | build.estimates-off | new golden: a step with 258 min and until: is judged by its written time, EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S32)
- Changed output: tests/golden/estimates/evaporation-until-timed.ozen | build.sarif | new golden: a step with 258 min and until: is judged by its written time, EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S32)
- Changed output: tests/golden/estimates/evaporation-until-timed.ozen | check.emit-ir | new golden: a step with 258 min and until: is judged by its written time, EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S32)
- Changed output: tests/golden/estimates/evaporation-until-timed.ozen | check.emit-steps | new golden: a step with 258 min and until: is judged by its written time, EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S32)
- Changed output: tests/golden/estimates/evaporation-until-timed.ozen | check.json.estimates-off | new golden: a step with 258 min and until: is judged by its written time, EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S32)
- Changed output: tests/golden/estimates/evaporation-until-timed.ozen | debug.ir | new golden: a step with 258 min and until: is judged by its written time, EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S32)
- Changed output: tests/golden/estimates/evaporation-until-timed.ozen | debug.ir.estimates-off | new golden: a step with 258 min and until: is judged by its written time, EST015; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S32)
- Changed output: tests/golden/bundle/estimates-evaporation-bundled.ozen | * | new golden: a bundled file whose module declares evaporationRate, checked, gives the project's EST015 at the project's rate; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S77)
- Changed output: tests/golden/bundle/estimates-evaporation-bundled.ozen | build | new golden: a bundled file whose module declares evaporationRate, checked, gives the project's EST015 at the project's rate; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S77)
- Changed output: tests/golden/bundle/estimates-evaporation-bundled.ozen | build.estimates-off | new golden: a bundled file whose module declares evaporationRate, checked, gives the project's EST015 at the project's rate; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S77)
- Changed output: tests/golden/bundle/estimates-evaporation-bundled.ozen | build.sarif | new golden: a bundled file whose module declares evaporationRate, checked, gives the project's EST015 at the project's rate; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S77)
- Changed output: tests/golden/bundle/estimates-evaporation-bundled.ozen | check.emit-ir | new golden: a bundled file whose module declares evaporationRate, checked, gives the project's EST015 at the project's rate; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S77)
- Changed output: tests/golden/bundle/estimates-evaporation-bundled.ozen | check.emit-steps | new golden: a bundled file whose module declares evaporationRate, checked, gives the project's EST015 at the project's rate; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S77)
- Changed output: tests/golden/bundle/estimates-evaporation-bundled.ozen | check.json.estimates-off | new golden: a bundled file whose module declares evaporationRate, checked, gives the project's EST015 at the project's rate; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S77)
- Changed output: tests/golden/bundle/estimates-evaporation-bundled.ozen | debug.ir | new golden: a bundled file whose module declares evaporationRate, checked, gives the project's EST015 at the project's rate; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S77)
- Changed output: tests/golden/bundle/estimates-evaporation-bundled.ozen | debug.ir.estimates-off | new golden: a bundled file whose module declares evaporationRate, checked, gives the project's EST015 at the project's rate; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S77)
- Changed output: tests/golden/estimates/evaporation-composite.ozen | * | new golden: a composite action's uncovered simmer gives its EST015 at the step in the action's body, and an action with a Lid and no Heat is not judged; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S85, S86)
- Changed output: tests/golden/estimates/evaporation-composite.ozen | check.emit-ir | new golden: a composite action's uncovered simmer gives its EST015 at the step in the action's body, and an action with a Lid and no Heat is not judged; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S85, S86)
- Changed output: tests/golden/estimates/evaporation-composite.ozen | check.emit-steps | new golden: a composite action's uncovered simmer gives its EST015 at the step in the action's body, and an action with a Lid and no Heat is not judged; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S85, S86)
- Changed output: tests/golden/estimates/evaporation-composite.ozen | check.json.estimates-off | new golden: a composite action's uncovered simmer gives its EST015 at the step in the action's body, and an action with a Lid and no Heat is not judged; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S85, S86)
- Changed output: tests/golden/estimates/evaporation-composite.ozen | debug.ir | new golden: a composite action's uncovered simmer gives its EST015 at the step in the action's body, and an action with a Lid and no Heat is not judged; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S85, S86)
- Changed output: tests/golden/estimates/evaporation-composite.ozen | debug.ir.estimates-off | new golden: a composite action's uncovered simmer gives its EST015 at the step in the action's body, and an action with a Lid and no Heat is not judged; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S85, S86)
- Changed output: tests/golden/estimates/evaporation-dep-rate | * | new golden: a dependency's evaporationRate judges only the module that imports it; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S87)
- Changed output: tests/golden/estimates/evaporation-dep-rate | build | new golden: a dependency's evaporationRate judges only the module that imports it; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S87)
- Changed output: tests/golden/estimates/evaporation-dep-rate | build.estimates-off | new golden: a dependency's evaporationRate judges only the module that imports it; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S87)
- Changed output: tests/golden/estimates/evaporation-dep-rate | build.sarif | new golden: a dependency's evaporationRate judges only the module that imports it; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S87)
- Changed output: tests/golden/estimates/evaporation-dep-rate | check.emit-ir | new golden: a dependency's evaporationRate judges only the module that imports it; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S87)
- Changed output: tests/golden/estimates/evaporation-dep-rate | check.emit-steps | new golden: a dependency's evaporationRate judges only the module that imports it; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S87)
- Changed output: tests/golden/estimates/evaporation-dep-rate | check.json.estimates-off | new golden: a dependency's evaporationRate judges only the module that imports it; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S87)
- Changed output: tests/golden/estimates/evaporation-dep-rate | debug.ir | new golden: a dependency's evaporationRate judges only the module that imports it; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S87)
- Changed output: tests/golden/estimates/evaporation-dep-rate | debug.ir.estimates-off | new golden: a dependency's evaporationRate judges only the module that imports it; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S87)
- Changed output: tests/golden/estimates/evaporation-rate-twice-reversed.ozen | * | new golden: neither value of a key of evaporationRate written twice is used, the first one either; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S52)
- Changed output: tests/golden/estimates/evaporation-rate-twice-reversed.ozen | check.emit-ir | new golden: neither value of a key of evaporationRate written twice is used, the first one either; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S52)
- Changed output: tests/golden/estimates/evaporation-rate-twice-reversed.ozen | check.emit-steps | new golden: neither value of a key of evaporationRate written twice is used, the first one either; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S52)
- Changed output: tests/golden/estimates/evaporation-rate-twice-reversed.ozen | check.json.estimates-off | new golden: neither value of a key of evaporationRate written twice is used, the first one either; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S52)
- Changed output: tests/golden/estimates/evaporation-rate-twice-reversed.ozen | debug.ir | new golden: neither value of a key of evaporationRate written twice is used, the first one either; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S52)
- Changed output: tests/golden/estimates/evaporation-rate-twice-reversed.ozen | debug.ir.estimates-off | new golden: neither value of a key of evaporationRate written twice is used, the first one either; the range start gives NAM013 unknownArgument and NAM001 for the lid (D11, S52)
- Changed output: tests/golden/estimates/evaporation-released-liquid.ozen | * | new golden: a pot whose food may weigh more than its liquid is not judged and oil does not boil away, so 1000 g of tomato on 100 ml of water gives no EST015 and 200 g on 300 ml gives one; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S82, S83)
- Changed output: tests/golden/estimates/evaporation-released-liquid.ozen | check.emit-ir | new golden: a pot whose food may weigh more than its liquid is not judged and oil does not boil away, so 1000 g of tomato on 100 ml of water gives no EST015 and 200 g on 300 ml gives one; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S82, S83)
- Changed output: tests/golden/estimates/evaporation-released-liquid.ozen | check.emit-steps | new golden: a pot whose food may weigh more than its liquid is not judged and oil does not boil away, so 1000 g of tomato on 100 ml of water gives no EST015 and 200 g on 300 ml gives one; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S82, S83)
- Changed output: tests/golden/estimates/evaporation-released-liquid.ozen | check.json.estimates-off | new golden: a pot whose food may weigh more than its liquid is not judged and oil does not boil away, so 1000 g of tomato on 100 ml of water gives no EST015 and 200 g on 300 ml gives one; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S82, S83)
- Changed output: tests/golden/estimates/evaporation-released-liquid.ozen | debug.ir | new golden: a pot whose food may weigh more than its liquid is not judged and oil does not boil away, so 1000 g of tomato on 100 ml of water gives no EST015 and 200 g on 300 ml gives one; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S82, S83)
- Changed output: tests/golden/estimates/evaporation-released-liquid.ozen | debug.ir.estimates-off | new golden: a pot whose food may weigh more than its liquid is not judged and oil does not boil away, so 1000 g of tomato on 100 ml of water gives no EST015 and 200 g on 300 ml gives one; the range start gives NAM013 unknownArgument and NAM001 for the lid (D10, S82, S83)
- Changed output: tests/golden/record/none-default-package | * | new golden: with the record checks on, a dependency's action that leaves out cover: Shade? = none gets no REC002 and one whose cover defaults to light keeps it; only the paths that run with the record checks differ (D7, S1, S3)

---

## 10. Risks

- **R1. The lid's text reaches more than the lid**: an `except` line accepts any output that differs only by its
  text; an output of another action whose argument printed `lid=none` would be accepted too. No action but `simmer`
  has a parameter named `lid` at the range start (§3), and S14 keeps it so.
- **R2. A record that counted the slots**: the record has no slot for a lid not written (D7), so a tool that reads the
  record sees a slot of `lid` only where a recipe writes one; a step's time keeps its slot (S74), so the estimate of
  an `until:` step is linked as at the range start. `G-API-SCHEMA` reads the record's goldens.
- **R3. The `none` rule reaches a project's parameter**: a project whose `--record` relied on `REC002` for a
  parameter `X? = none` loses it; no input of the repository has one (§3), and S1 pins the new behaviour.
- **R4. A false warning**: a recipe that simmers uncovered for hours with little liquid on purpose (a reduction) gets
  `EST015`. It is a warning of the estimates, definite only, and `@allow(liquidBoilsAway)` or `lid: covered` says
  otherwise; no sample writes a lid. A pot whose liquid comes from its foods (tomatoes, which give out water the
  ledger does not count) was a false warning the audit of P4-1 found: a step whose foods without `Liquid` may weigh
  more than its liquids is not judged (D10, S82), and oil, which does not boil away, is not counted (S83). A pot of
  less food than liquid whose food still gives out water may still be warned.
- **R5. No source is found**: P3-1 may accept none; the search is still recorded, the values stay provisional, and
  `G-STD-SOURCES` passes with the search (D14).
- **R6. The evaluation is not run**: the campaign's tables are those of plan 7's end; a later plan that rewrites the
  samples with a lid runs them again.
- **R7. The release's CI time**: the tag's `ci.yml` run must succeed before `release.yml` publishes (its `publish` job
  waits, `scripts/check-ci-green.sh --wait`); since plan 6 the longest job takes about 11 minutes, within the wait.
- **R8. A path that prints the definitions and the IR together** (`check.emit-all`, `check.mask-*`, and `render`,
  whose renderer's input holds the definitions and the steps) is allowed by path, so a change of the IR in it is not
  refused there; the same context's `check.emit-ir` and `debug.ir` are `except` lines and refuse it (§5.3, the audit's
  finding 26).
- **R9. Plan 7 changed the facts**: plan 7's Phase 4 and Phase 5 landed after this draft; P0-1 took §3 again at the
  range start and corrected the line numbers and counts that moved (§3's first item); a fact that moves later is
  corrected where a task finds it.
