# The repairs of four judgments: a dissolved soup's cuts, a diner's misspelt allergy, the estimates' names, and the estimates' sources (plan 7)

- Written: 2026-12-15
- Source: the owner's scope for plan 7, decided as recommended: L18 and the rest of L17 of plan 6's §4.6
  (`4d1d8fb2:plans/ozen-evaluation.md`), L9 of the same list (the estimates' names the language sees; plan 5's D12,
  `df4497c2:plans/ozen-estimates-models.md`), and a wider rule for the estimates' sources than plan 5's D18. Facts of
  the campaign outside the repository are cited as "the evaluation tools" (`$EVAL/eval.sh`, `ozen-mutate2.py`,
  `ozen-mutate3.py`, D15) and "findings" (the campaign's list of defects found outside a plan's scope); probes written
  for this plan are cited as "probe `p7now/NAME`", kept in a scratch folder, not in the repository.
- Repository: `atsuki-seo/Ozen`, on `main`, after plan 6 (`plans/README.md`, `ozen-evaluation.md`, range end
  `4d1d8fb2`, moved to the index at `4ee05f3a`) and the release `0.6.1`.
- Rules: `.rulesync/rules/overview.md` (language, layers, "every new check runs at a gate", plans, publishing),
  `docs/gates.md` (goals, tiers, the comparison of outputs, releases), `reference/estimates.md` (the estimates' layer).
  The standing goals of the earlier plans are prerequisites and are not redefined here.

## 0. How to read this plan

- This plan changes the language in three places and the estimates' data in one. Every output that differs between
  the range start and `HEAD` is a `- Changed output:` line of §9 with its reason, and nothing else differs
  (`G-JR-SAME`); the folders the plan does not touch are listed in `G-JR-SURFACE`.
- It has four parts, ordered by what they depend on (D4). **A diner's allergy** (Phase 1): a misspelt kind in a
  diner's `allergies` keeps its error whatever relaxes it, as the checks of `Allergen`'s argument do since plan 6
  (D9). **A dissolved soup** (Phase 2): `dissolve` names what dissolves and what it dissolves into, so a soup's tofu
  keeps its cut and the 12 rewrites the declared table lost from plan 2 on are caught again (D6 to D8, D15).
  **The estimates' names** (Phase 3): the names of the package `estimates` are seen only inside the estimates' own
  places, so they decide no error of the language (D10, D11). **The estimates' sources** (Phase 4): a government's,
  a public body's or a university's published cooking guide is accepted as a source, and the values that give the
  warnings are searched again (D12 to D14). Phase 5 audits, raises the versions, releases `0.7.0` and ends.
- Each task ends in a command whose result decides it. The goals `G-JR-*` (§5) check only what the plan reaches;
  they run by hand and leave with this file. A rule that outlives the plan is a row of `ci/goals.tsv` (§5.1).
- The independent audit of the draft (28 findings, all taken; §5.3, end) widened D6 (the forms `joins` does not
  join, the order of the joining, a reversed call), D9 (a dependency's options, a diner's other fields, the other
  relaxations), D10 (imports, picks, the enum values, a variant `no-names` of the layer check) and D12 (the kinds,
  the guide's publisher and host), and made `G-JR-SOURCES` two goals that decide.
- Every decision of §2 was decided by recommendation, with its reason; none is left open. The ones a later reading
  may overturn are named in the report that hands this plan over (D6's form of `dissolve`, D10's places, D12's kind).
- A mutation check is kept as a self-test case, or as one line of the commit message when it breaks the
  implementation. §9 holds only the range start, the phase gates, the changed outputs, the evaluation's lines and the
  end.
- Words: the **subject** of an action is its first food parameter, the one its output names (`-> x<…>`); a
  **joined** food is a food parameter other than the subject that an action with `joins: true` puts into its result;
  the **estimates' places** are the modules of the package `estimates` and every `estimates { … }` section, of an
  ingredient or of an `extend ingredient`; a **guide** is a cooking guide that a government, a public body or a
  university (an extension service included) publishes.

---

## 1. Goal and scope

**Goal.** A soup that dissolves miso keeps the states of what was already in it, so a result type declared from the
computed one again holds each food's cut and catches a cut that is left out or changed. A misspelt allergy of a
diner cannot be silenced. The estimates' data decides no error of the language: a name of the package `estimates`
is an error outside the estimates' places whether the estimates are on or off. The values that give the estimates'
warnings are searched again against a wider kind of source, and recorded. The release `0.7.0` carries the four.

### In scope

- **L18, a dissolved soup** (plan 6's §4.6): the effect of `dissolve` reaches only the food that dissolves
  (D6 to D8), with the evaluation's declared table as its measure (D15).
- **The rest of L17 for a diner** (plan 6's D19 and D21): a diner's `allergies` written with a kind that
  `AllergenKind` lacks keeps its `TYP013` under every relaxation (D9). `LIN001` stays relaxable (D5).
- **L9, the estimates' names** (plan 5's D12, S80): seen only in the estimates' places (D10, D11).
- **The estimates' sources** (plan 5's D18): guides are accepted (D12, D13); the values of the onion's heating, the
  high rise of a liquid and the whole foods' thickness are searched again (D14).
- **The release** `0.7.0` at the end (D2).

### Out of scope (why)

- **The lid and evaporation**: plan 8.
- **The readability candidates C26 to C28**: they stay rows of `plans/ozen-authoring-support.md`.
- **The human judgements** of plan 6's §8 (the judging sheet, a dish's specification, recipes from outside): a
  person's reading; this plan hands on only what it changes (§8).
- **Removing `enum Hardness` and `property nominalCutSize`** from the package: after D10 the language no longer sees
  them, so the reason plan 5's D12 kept them is gone, but removing a name of the package and the codes that check
  `nominalCutSize` (`EST010`, `EST012`) is a removal the owner decides (§8, D10).
- **The estimates' version printed with the estimates off** (`"estimates":{"on":false,"version":…}`, plan 6's L9):
  a line of the output, not an error or a type; left as it is.
- **A name inside an estimates section that resolves to nothing** (`@source(nosuch)` in a section is `NAM001` with
  the estimates on and off, probe `p7now/hv`): an error the package can decide only through a source it declares;
  the section is the estimates' own place, so the comparison of a variant of `G-API-ESTIMATES-LAYER` leaves out a
  diagnostic at an annotation inside a section (D10, found at P3-1); left as it is and named in §8.
- **A default of a field typed `AllergenKind` in a project's `type`** (`avoid: [AllergenKind] = [wheet]` gives no
  diagnostic, probe `p7now/ak`): found while writing this plan; a check of a type's defaults is a change of every
  type's declaration, outside the four parts; named in §8.
- **The other non-`SAF` diagnostics of a dependency** (the rest of plan 6's L17): a rule of the levels for every
  code; unchanged. A dependency's options are read when a project selects them (`--options NAME`), so D9's mark
  shows a misspelt allergy of a dependency's diner as plan 6's D21 shows a dependency's `Allergen<wheet>`.
- **A run without `--options`**: no diner is read, so a misspelt allergy in an options block that is not selected is
  not reported (`reference/language.md`, the options are checked when selected); unchanged.

---

## 2. Decisions

### D1. Where to work, commits and pushing [decided]

- **Decision:** on `main`, as `.rulesync/rules/overview.md` says. Each phase ends with a gate that runs
  `scripts/goals.sh --push-local`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads the CI runs of the push
  before the next phase. Expected outputs and the code that produces them are separate commits (`G-REPO-SEPARATION`);
  a new test fails at the parent of the commit that makes it pass (`G-REPO-RED-FIRST`); a new golden that is green
  when added is a commit of its own, named in `scripts/red-first-exceptions.txt` in a later commit, as plan 6's D4
  did. (2026-12-15, settled by the repository's rules and plan 6's D1 and D4.)

### D2. Version and release [decided]

- **Decision:** the std changes (D6: `dissolve` gains a parameter), so `VERSION` and `stdlib/package.ozen` go from
  `0.6.1` to `0.7.0` by `scripts/bump-version.sh 0.7.0`, in the commit `Release 0.7.0` after the last `G-JR-SAME`;
  the tag `v0.7.0` at that commit runs `.github/workflows/release.yml`, and `G-REPO-RELEASE-PUBLISHED` (its `publish`
  job) and `gh release view v0.7.0` confirm it. The package `estimates` goes from `0.2.0` to `0.3.0` only if a value
  of `estimates/*.ozen` changes (D14), in one commit before the release commit and after the last `G-JR-SAME`, with
  the two lines of `reference/estimates.md` and the bundle header of `cli/README.md` that print it, as plan 5's D19
  did; D10 changes no value of the package, so it alone raises nothing. `schemas` and `bindings` do not change.
  (Decided by recommendation, 2026-12-15; reason: a recipe that called `dissolve` with one food no longer passes,
  which a minor version says; bumping after the last comparison keeps the comparison from listing every output that
  prints a version, as plans 5 and 6 did.)

### D3. Goal prefix, range start, the comparison and the form of the goals [decided]

- **Decision:** the goals are `G-JR-*`; the range start is the `HEAD` of `origin/main` just before the commit that
  starts this plan, recorded in §9. `G-JR-SAME` compares the range start's build on the inputs of a worktree of the
  range start with `HEAD`'s build on `HEAD`'s inputs, over `tests/golden`, `samples` and `renderers/test/inputs`
  (`scripts/compare-outputs.py --base-inputs`), with the `- Changed output:` lines of §9 as its `--changed` file.
  `G-JR-SURFACE` wants no change in the folders the plan does not touch and, in `core/`, none outside the files of
  §4.6. `G-JR-TIME` times the range start on its own inputs. `G-JR-EVAL` runs the evaluation tools outside the
  repository (D15). The plan's goals run by hand at the tasks and the phase gates; none is a row of `ci/goals.tsv`,
  and they leave with this file. (Decided by recommendation, 2026-12-15; reason: the form of plan 6's D3, which ran
  green through six gates.)
- **Widened at P5-1** (by recommendation, 2026-12-16): `scripts/compare-outputs.py` credits a run that differs to the
  one line that allows it, taken in the order exact, `* | PATH`, `CONTEXT | *`, `* | *`, where it credited all four
  keys; the reason is taken in the same order, and `docs/gates.md` says so. A `CONTEXT | *` line whose runs all
  differ by a narrower line is therefore `stale` (S67). (Reason: the audit added a false `CONTEXT | *` line for an
  input whose outputs change only by the std's signatures, which `* | check.emit-definitions` and its kin already
  allow, and the comparison did not report it, so a line of §9 could outlive its cause; a `* | PATH` line names the
  cause of a whole kind of output, so it is the narrower line for a run of that path. Under the new credit no line of
  §9 is stale.)

### D4. Order of the stages [decided]

- **Decision:** a diner's allergy (Phase 1: D9) → a dissolved soup (Phase 2: D6 to D8, D15) → the estimates' names
  (Phase 3: D10, D11) → the estimates' sources (Phase 4: D12 to D14) → the audit, the versions, the release and the
  end (Phase 5: D2, D16). Each phase ends at a gate (D1). (Decided by recommendation, 2026-12-15; reason: the safety
  hole first, as plan 6 did; Phase 2 changes the samples, which the evaluation reads, so it is measured at its own
  gate before Phase 4 changes the estimates' warnings, which the evaluation's `warnings` column counts; Phase 3
  changes no sample and no estimate, and Phase 4's values are read by the layer check that Phase 3 changes, so Phase
  3 comes first; the release reads every earlier result.)

### D5. What plan 7 fixes and what it leaves [decided]

- **Decision:** the four parts of §1 are fixed with their goldens; their changed outputs are lines of §9. A diner's
  `LIN001` stays relaxable: `--allow doubleUse` hides the `LIN001` of a bound list used twice, as at the range start.
  The items of §1's "Out of scope" are left as they are and named in §8 where a person decides them. (Decided by the
  owner, as recommended, 2026-12-15: the scope; `LIN001` relaxable, since a double use is a fault of the recipe's
  bookkeeping, not of a food a diner must not eat.)

### D6. L18: what makes a dissolved soup lose its cuts, and the fix [decided]

- **Decision:** the std's `dissolve` takes the food that dissolves and the food it dissolves into:

  ```ozen
  action dissolve(x: Food<shell != intact, form != pieces>, into: Food) -> x<form: dissolved> {
    joins: true
    uses hands, HeatSource<stovetop>, Ladle
    takes 1..3 min @source(provisional)
  }
  ```

  and the core gives `joins: true` a meaning for an action with food parameters besides its subject. The **subject** is the
  food parameter the output names (`-> x<…>`, `-> into<…>`); each other parameter of type `Food` or `Food?` (given)
  that `separates` and `absorbs` do not name is **joined**: the result is the mixture of the joined foods, in the
  order of the parameters, and then the subject after its effect, as `combine` makes a mixture of a list. The
  joining is the last step of building the result (`core/src/sema.c:4669`–`:4673`): the effect, `ozni_sema_absorb`,
  `ozni_sema_hold_inputs` (whose comparison of the leaves before and after, `core/src/ledger.c:960`–`:967`, reads the
  subject's leaves by index), the written time (`written_time`, `core/src/state.c:1302`), `until:` and the wait
  (`ozni_sema_wait`) read the subject alone, as at the range start, and only then are the joined foods put in. The
  effect of the output (`x<form: dissolved>`) reaches the subject's leaves only; a joined food keeps its states. A
  recipe writes `let soup = miso |> dissolve(into: simmered)`. A call with one food (`dissolve([simmered, miso])`,
  `miso |> dissolve`) is `NAM012 arity ["dissolve", "into"]`. The reversed call `simmered |> dissolve(into: miso)`,
  the likeliest slip of the rewrite, is `TYP006` when the soup holds a cut food, since the subject's requirement
  refuses `form: pieces` on a reached leaf (probe `p7now/f`). Joining does not apply to an action with `steps` (its
  steps say what becomes one), with `combine: true` (it returns its list's mixture first, `:4629`), with an output
  of parts (a tuple), or with an output that names no food parameter; in those, `joins: true` keeps its meaning of
  the range start (an effect of D-1 only). An action with `joins: true` and one food parameter (`mix`) is
  unchanged, and an action without `joins: true` keeps its food parameters as at the range start (consumed, or held
  for safety: `season` and `cookRice` absorb theirs, `boil` separates its water).
- **The cause, found at writing** (§3): at C2 the std's `dissolve` was `-> x` with no state effect, and the samples
  wrote `dissolve([simmered, miso])`, the whole soup as its one food. Plan 2's D24 gave `dissolve` the effect `form:
  dissolved`; a list given to a `Food` parameter is one mixture, and an effect reaches every leaf of its subject
  that has the axis (`ozni_sema_apply_effects`, `core/src/state.c:858`, which calls `leaf_effects` on each leaf), so
  the soup's dashi, tofu and wakame became `form: dissolved` with the miso, and the tofu's `form: pieces(dice,
  15 mm)` was replaced (plan 2's D16 put the cut and `dissolved` on one axis, `form`). The declared table writes the
  computed type in place of the dish, so from plan 2 on it holds no cut, and a rewrite that removes the cut or
  changes its size gives nothing (12 rewrites: T2's `misoSoup` tofu, T3a's cabbage, menuD's onion and carrot).
- (Decided by recommendation, 2026-12-15; reason: the owner's recommendation, "the effect of dissolving reaches only
  the food that dissolves", holds for the facts; the language had no way to say which of a list's foods dissolves,
  so the fix gives `dissolve` that parameter; three other forms were tried and refused (probes `p7now/a` to
  `p7now/g`): `absorbs: into` keeps the subject's type, so the soup's type loses `contains Miso`, which dishLunch's
  `dish MisoSoup { food: Mixture<contains Miso> }` needs (`TYP026`); a two-food action whose output is `-> Mixture`
  or `-> into` gives a bare `Mixture`, or drops the miso, since a food parameter that is neither the subject nor
  named by `separates` or `absorbs` is held out of the type (`ozni_sema_hold_inputs`, `core/src/ledger.c:948`); and
  keeping the one-food `dissolve` with a requirement `form != pieces` and writing `combine([simmered, miso |>
  dissolve])` in the samples restores the same types (`TYP006` for the old form, probe `p7now/f`) but renders
  "4. Dissolve miso." with no word of where it goes, and still dissolves a whole food given in the list. `joins` is
  the std's mark for "the step where the foods given to it become one" (`reference/language.md:1433`); at the range
  start it is read only by the checks of an effect (`core/src/state.c:1619`, `:1726`) and no action of the std or of
  an input marks an action of two food parameters with it (§3), so the new meaning changes no other output. An
  `into:` that is required makes the old call an error at the call (`NAM012`, probe `p7now/g`) rather than a silent
  change of the soup's type. The requirement `form != pieces` on the subject was decided on the audit: a reversed
  call would otherwise pass and dissolve the soup's cut tofu again, silently undoing the fix; its cost is that a cut
  food is not dissolved directly, which no input of the repository does (§3).)

- **Widened at P2-2** (by recommendation, 2026-12-16; facts in §3): a schedule whose pass that moves the steps toward
  the serving (the backward schedule of `pull_forward`, `core/src/sched.c`) cannot place a step keeps the forward
  schedule of that round, as a round that does not shorten the schedule already does, in place of dropping the
  whole schedule with no diagnostic. `core/src/sched.c` joins §4.6 and leaves `G-JR-SURFACE`'s count (S60).
  (Reason: T2's soup now ends in a step straight after its simmer, with no structural `combine` between, and with
  the scaled package of `G-API-ESTIMATES-LAYER` its dinner hit this fault of the range start, so the variant printed
  no schedule and the layer check saw a `SCH003` only with the program; the fault is the scheduler's, since the
  range start's build drops the same dinner's schedule when its soup ends in `simmered |> mix` and oyakodon's last
  step is an attended 18 minutes; dropping a schedule that exists is worse than keeping a forward one, and the
  change reaches only an input whose backward pass fails, which no other output of the repository meets
  (`G-JR-SAME`).)
- **Widened at P5-1** (by recommendation, 2026-12-16; the audit's probes): the join's bound (`join_inputs`,
  `core/src/sema.c`) is the limit of an action's parameters (`OZNI_LV_actionParams`) in place of a literal 32 of its
  own. An action takes at most 32 parameters, one of them the subject, so the range start dropped no food, and the
  golden `actiondef/joins-all-params` pins the most an action joins (S65). The reversed call with a whole food in the
  soup (`simmered |> dissolve(into: miso)` with an uncut tofu) passes and gives the tofu `form: dissolved`, since
  `form != pieces` refuses only a cut leaf; `state/dissolve-requirement` prints its IR (S64), and whether the subject
  should refuse a mixture is §8's. (Reason: the audit asked for the `MAC005` of `combineItems` at the bound, as
  `combine` gives; the bound cannot be reached while the parameters' limit holds, so a diagnostic there would have no
  input that reaches it, and tying the two limits removes the silent drop a raised limit would bring.)

### D7. The calls of `dissolve` in the repository [decided]

- **Decision:** the seven samples write `let soup = miso |> dissolve(into: simmered)` (T2, T3a, T3b, menuC and
  dishLunch's `misoSoup`), `let seasoned = miso |> dissolve(into: simmered)` (T1's `araNi`) and `let curry = roux |>
  dissolve(into: simmered)` (menuD's `curry`); their `expect.yaml` do not change (dishLunch's `tasks: [chill,
  simmer, dissolve, plate]` keeps the step's name). The four golden inputs that call it take the new form with the
  liquid they already have or one more ingredient: `linear/unused-expr` (`dissolve(miso, into: boiled)`),
  `state/identity-effects` and `state/axes-reached` (a `water: 300 ml` added, `miso |> dissolve(into: water)`), and
  `estimates/whole-at`, which declares its own one-food `action melt(x: Food) -> x<form: dissolved>` (as
  `state/axes-reached` does) and writes `taro |> melt`, so its estimate keeps reading a dissolved taro alone rather
  than a mixture with water; their outputs are lines of §9. A
  golden `removed/`-style row is not added: `NAM012` names the missing parameter. (Decided by recommendation,
  2026-12-15; reason: the goldens test effects, linearity and an estimate, not the one-food form, so they keep their
  subject in the new form; no codemod, since the calls are eleven lines of the repository.)

### D8. The words of `dissolve` [decided]

- **Decision:** `phrases/en.ftl`: `action-dissolve = Dissolve { $x } in { $into }`, `.next = dissolve in { $into }`;
  `phrases/ja.ftl`: `action-dissolve = { $x }を{ $into }に溶き入れる`, `.next = { $into }に溶き入れる`; `.name` as
  they are. `reference/std.md` and `reference/ai-guide.md` are regenerated by `tools/refgen/refgen.py`. (Decided by
  recommendation, 2026-12-15; reason: the form of `boil`'s `in { $water }` and `season`'s `with { $with }`, the
  std's two actions whose second food is named in the sentence; the wording a cook reads is §8's.)

### D9. A diner's misspelt allergy keeps its severity [decided]

- **Decision:** three diagnostics of the check of a value (`check_value`, `core/src/sema.c:2400`–`:2490`) carry the
  mark `fixed` of plan 6's D21 (`ozni_diag.fixed`, `core/src/ctx.h:31`): a `TYP013 axisValue` against the std's enum
  `AllergenKind`; inside a record of the std's `Diner`, a `NAM013 unknownArgument` (a field `Diner` has not, such as
  `allergy:`); and a `TYP015` of the field `allergies` (a value that is not a list, `allergies: milk`). The std's
  `AllergenKind` and `Diner` are found as lang items (`OZNI_LANG(AllergenKind, enum, …)` and
  `OZNI_LANG(Diner, type, …)` in `core/src/lang_items.def`; a string literal of the name is refused by
  `G-CORE-LANG-ITEMS`). `core/src/levels.c` treats a fixed diagnostic as `SAF`: `@allow`, `@warn`, `@expect`,
  `--allow`, `--warn`, a category (`--allow TYP`), a project's group of diagnostics (`property g =
  diagnostics(axisValue)` with `--allow g`) and an options' `allow:` or `warn:` do not lower or hide it, the one that
  tries is `SAF002 fixedSeverity`, and a dependency's options selected by `--options` show it. This covers a diner's
  `allergies` (`type Diner { allergies: [AllergenKind] }`, `stdlib/prelude.ozen:904`), and any field of a project's
  options type typed `AllergenKind` or `[AllergenKind]`. A value checked against another enum (`cleanup:`, a `Pick`,
  a project's enum) keeps the levels of every code. No code and no phrase is added. (Decided by the owner, as recommended, 2026-12-15: the same fixed severity as the checks of
  `Allergen`'s argument; the key is the std's enum rather than the field's name, so a project's own options type that
  lists allergies is held too, and the mark is set where the value is checked, as `report_kept` sets it in
  `core/src/defcheck.c:96`; the `NAM013` and `TYP015` were added on the audit, which found that `allergy: [milk]`
  with `--allow unknownArgument` and `allergies: milk` with `--allow type` serve milk to a diner allergic to it with
  no diagnostic, the same hole by another field's error.)
- **Widened at P1-1** (by recommendation, 2026-12-16; facts in §3): the `TYP015` is keyed, as the `TYP013` is, by the
  std's enum: a value that is not a list where `[AllergenKind]` is wanted, so a diner's `allergies: milk` and a
  project's options field `guests: milk` are both held. A record written without its type's name (`diners: [{
  allergies: [wheet] }]`), which the range start reads as a diner but whose fields it never checked, is checked
  against the field's type as `Diner { … }` is, so its `TYP013` and `NAM013` are reported and held (S58). `AllergenKind`
  and `Diner` as lang items are reserved names, so a program's own `enum AllergenKind` or `type Diner` is `NAM024
  reservedName` (an error) where the range start gave `NAM006 localOverride` (an info) (S59). (Reason: a misspelt
  allergy that gives no diagnostic at all is the hole D9 closes, by a form the audit did not try; checking a record
  by the field's type is the rule a `Construct` already follows, and no other input of the repository writes a
  record without its name where a type is wanted (`G-JR-SAME`); a program that shadows the std's allergen enum or
  diner type cannot widen or narrow what a diner's allergies mean, which is the point of D9, and every other lang
  item is reserved the same way.)
- **Widened at P5-1** (by recommendation, 2026-12-16; the audit's probes): a list of diners with an item that is not
  a record (`diners: [Diner { allergies: [milk] }, milk]`, `…, 3]`) was dropped whole (`ozni_sema_diners_list`), so
  the other diners' `SAF004` went with it, and `--allow type` or a dependency's options left no diagnostic at all; a
  diner written without the list (`diners: Diner { … }`) was dropped the same way. The diners are now the records of
  the list, or the one record written in its place (`ozni_sema_diner_next`), read so by the allergen checks, the
  picks and the plan's targets of an allergic person (`core/src/plan.c`, which joins §4.6 and `G-JR-SURFACE`'s
  exclusions); the diners are compared with the menu's people only when every item is a record, so the bad item adds
  no `TYP030` (`config/options-sort-diner-items` holds it). The `TYP015` at a `Diner` place (an item of `[Diner]`, or
  a value that is not a list there) carries `fixed`. `allergies: [unstated]`, whose `TYP024` the syntactic check
  gives before the options are checked, is marked `fixed` where the value meets an `AllergenKind` place, and
  `[any amount]` there, which the range start accepted with no diagnostic, is `TYP015` where a list is wanted and
  `TYP013` where one value is, both `fixed`; no code is added (S61–S63). (Reason: each drops a diner's allergy with
  no error the flags cannot hide, the hole D9 closes; skipping the bad item rather than the list keeps every allergy
  written correctly, and one record in place of the list is one diner by any reading.)

### D10. The estimates' names are seen only in the estimates' places [decided]

- **Decision:** a name declared by the package `estimates` (`Hardness` and its values, `nominalCutSize`, `riseTime`,
  `waitLimit`, the sources of `estimates/sources.ozen`) resolves only from the estimates' places: the package's own
  modules, and the inside of an `estimates { … }` section, of an ingredient of any module or of an `extend ingredient`
  (values and annotations, `@source` included). Elsewhere it resolves as a name no module declares: `NAM001
  undefined` with the name, with the estimates on and off, and a value of `Hardness` written as another enum's
  argument (`heat: hard`) is `NAM001 ["hard"]` in place of `TYP013`. The place is decided by the syntax around the
  reference, not by what the package declares, so every variant of `G-API-ESTIMATES-LAYER` (`empty`, `scaled`,
  `no-properties`, `typo-key`) gives the same language diagnostics. The estimates stage keeps reading the package's
  `riseTime` and `waitLimit` (`ozni_sema_find` in `core/src/estimate.c:225`, `:346`): its lookup is the estimates' own,
  which sees the package; the language's lookups (`ozni_project_find`, `core/src/resolve.c:1925`, and the resolver's
  walk, `:1003`) stop consulting the package (`packaged_def`, `:631`) outside a section. The same holds for the
  other paths the audit found: an `import estimates.prelude.{Hardness}` or `import estimates.prelude` outside the
  package is the diagnostic an import of a module no package declares gives at the range start (§3.1 confirms its
  code; the import's bindings are read before `packaged_def`, `core/src/resolve.c:969`, `:1900`); the values of the
  package's enums are not in the language's set of enum values (`pr->values`, `:489`, `:1010`; `value_name`,
  `core/src/sema.c:4228`); and the searches of every module (`defined_anywhere`, `core/src/sema.c:732`, and
  `pickable`, `:3130`, which a diner's `picks` reads) skip the package's modules, so `picks: [waitLimit]` is
  `NAM001` as a name no module declares. `scripts/check-estimates-layer.py --make-variants` gains a variant
  `no-names` (the package without `enum Hardness`, its `property` lines and the sources of `estimates/sources.ozen`
  but `provisional`, its citations made `@source(provisional)`), which `scripts/rules_build.py api_estimates_layer`
  compares on the goldens and samples as the other variants, so the rule has a gate: a reference that the package's
  names decide differs in that variant. `tests/cli/es-names-off.sh`
  leaves: its input becomes the golden `estimates/names-hidden`, which the variants can now hold, with the estimates
  on and off. `enum Hardness` and `property nominalCutSize` stay in the package (§1, §8).
- **Widened at P3-1:** the variant `no-names` drops the sources a section may cite, so a section's
  `@source(cdcPreventingFoodPoisoning)` (`estimates/names-in-section`) is `NAM001` in it; the comparison of a variant
  (`compare_variant` of `scripts/check-estimates-layer.py`) leaves out a diagnostic at an annotation inside an
  estimates section, as the blanked comparison already skips such an input, since the section is the estimates'
  place. The checker of definitions reads a section's annotations (`annotated`, and `std_declares` for a source of
  the std or the package), so `core/src/defcheck.c` joins §4.6 and `G-JR-SURFACE`'s list: the place is the flag
  `estimates` of the checker's resolver, set inside a section. `core/src/estimate.c` and `core/src/bundle.c` need no
  change: the stage's lookups go through `ozni_sema_find`, and a bundle takes only what a project's own modules and
  bindings name.
- **Widened at P5-1:** the description of `nominalCutSize` in `core/src/estimate_items.def` said the language sees
  its name; it now says the language does not, so the file joins §4.6 and `G-JR-SURFACE`'s exclusions, and the line
  of `sources.ozen` in `estimates/README.md` names the guides it holds (S34).
- (Decided by recommendation, 2026-12-15; reason: the overview's layer rule says an estimate never decides whether
  there is an error, and at the range start a project's `type Texture { firmness: Hardness = hard }` passes only
  because the package declares `Hardness` (four goldens and one CLI case change when the package loses its names,
  probe `p7now/nonames`, §3); a rule by syntax is the one that every variant agrees on, where a rule by what the
  package holds would move with it; `NAM001` is what the same reference gives at the range start when the package
  lacks the name, so the change makes the two the same, and no code is added; the sections stay the package's places
  because a section's `@source` names the package's sources by design (plan 5's D18).)

### D11. A project's declaration with a name of the package [decided]

- **Decision:** a project's `property riseTime`, `property waitLimit` or `enum Hardness` is the project's own
  declaration, visible as any of its names; the estimates stage reads the project's `riseTime` and `waitLimit` in
  place of the package's and says so with `EST007 estimatesOverride`, as at the range start. Its body is a place of
  the language, not of the estimates: a `@source(cdcPreventingFoodPoisoning)` on a project's `property waitLimit` is
  `NAM001`. A project's own `source cdcPreventingFoodPoisoning` is likewise its own, with the `EST007` the
  estimates give it (`package_override`, `core/src/estimate_check.c:270`–`:283`). (Decided by recommendation,
  2026-12-15; reason: whether a declaration replaces the package's depends on
  what the package declares (the variant `no-properties` has no `waitLimit` to replace), so treating its body as an
  estimates' place would let the package decide an error again; the override itself is read only by the estimates,
  whose codes the layer rule leaves free.)

### D12. A guide is a source [decided]

- **Decision:** `source` declarations gain the kind `guide`: a cooking guide that a government, a public body or a
  university (its extension service included) publishes, cited with the same fields as `primary` (`url`, `title`,
  `retrieved`, `location`, `quote`) and checked the same way by `tools/stdcheck/sources.py`: each value that cites it
  has its lower and upper numbers in the quote. The checker's last line becomes `sources: P primary, G guide, V
  provisional, M missing fields, Q quote mismatches, U provisional without search, F pdf in repo`, and a value that
  cites a source whose kind is none of `primary`, `guide`, `calculation`, `fct` and `provisional` fails (`unknown
  kind: KEY KIND`). A `guide` also needs `publisher`, and its `url`'s host ends with one of the suffixes the checker
  lists (`.gov`, `.edu`, `.go.jp`, `.ac.jp`, `.lg.jp`, `.gov.uk`, `.ac.uk`, `.gc.ca`), else `guide host: SOURCE
  HOST` (once per source, as `missing field:`; fixed at P4-1, the draft said `KEY`); a later guide of another country adds its suffix in a commit that names it. The checker's last line is read by
  `scripts/rules_build.py` (`SOURCES`, `:150`; the pick, `:166`), whose pattern and pick take the new line and the
  new refusals, and `scripts/test-rules-build.sh` (`:90`–`:100`) writes its fake line in the new form. The rule is
  written in `estimates/README.md`, `spec/README.md`'s paragraph on the search log and `docs/concept.md` §12.3,
  whose list of kinds becomes: primary (a measurement, a specification, a standard or a public body's table of
  data), guide, calculation, provisional; "documents from public bodies" in primary narrows to a public body's data,
  so a public body's cooking guide is a guide. A cookbook, a recipe site, a magazine's test kitchen and an
  encyclopedia stay refused. (Decided by the owner, as recommended, 2026-12-15: the
  wider criterion; the kind decided by recommendation: a guide's time is a practical cooking time, not a measurement
  or a specification, and a kind of its own keeps that visible to a reader and to a later plan, at the cost of one
  word in the checker's line; `calculation` is accepted because `docs/concept.md` names it as a kind; the host and
  `publisher` make part of the criterion a command's, as the audit asked, while whether a page is a guide stays §8's.)
- **Widened at P5-1** (by recommendation, 2026-12-16): a source of the kind `calculation` names `title` and `basis`,
  the sentence of its calculation; the numbers of each value that cites it are matched in the basis as a primary's
  are in its quote, and the checker's last line counts them: `sources: P primary, G guide, C calculation, V
  provisional, …`, which `SOURCES` of `scripts/rules_build.py` reads (S66). `fct` keeps the check it has: a value of
  the tables is written `fct(…)`, which `tools/stdcheck/static.py` requires (`fct-inline`, `G-STD-STATIC`). (Reason:
  the audit found that a value citing a `calculation` passed with no field at all, so the third kind of
  `docs/concept.md` §12.3 could carry any number; the basis is a calculation's quote. No source of the repository is
  a calculation yet, so no value changes.)

### D13. How a guide's time becomes a value [decided]

- **Decision:** a guide quotes a total time for a food prepared one way (sliced, chopped, whole). For a section of
  the onion's heating model (`heatUp` at `at`, then `soften`), the guide's range becomes `soften`, cited to the guide;
  `heatUp`, the share of seconds to a minute that the thermal diffusivity gives (plan 5's search of 2026-12-15),
  stays `@source(provisional)` with its search, its lower end as near 0 as the language takes, so that the lower end
  of the guide's total is the lower end of the leaf's time; `at` takes the guide's thickness when the quote states one in
  millimetres or centimetres, and stays as it is otherwise. A total time for a whole food sources `done:` only for a
  food whose section has no model. A guide's value is written as the guide writes it (its numbers, in the unit the
  quote uses when the language has it), so the quote's numbers match the value's. (Decided by recommendation,
  2026-12-15; reason: no source found so far splits the heating up from the softening (plan 5's D18, the 2026-12-15
  searches), and `heatUp` at 3 mm to 10 mm is seconds to a minute of a total of minutes, so citing the total for
  `soften` is the closest a quoted number gets; the match of numbers is what `G-STD-SOURCES` checks and stays as it
  is. The lower end of `heatUp`, decided by recommendation at P4-2: with the guide's `5..7 min` in `soften` and the
  provisional `5..10 s` kept, a 3 mm onion fried for the guide's 5 minutes was `EST013` (`305..430 s`), a false
  warning; `heatUp`'s lower end is therefore the guide's lower end carried to the leaf. It is `0.1 s`, not `0 s`, since
  a time whose lower end is not above 0 is `EST008` and drops the section's data (`reference/estimates.md`, the
  checks of a section).)

### D14. Which values are searched, and the estimates' version [decided]

- **Decision:** P4-2 searches, in this order, the values that give the warnings at the range start (§3: every one of
  the 18 `EST013` of the plain table names the onion): `Onion.estimates.heating.fry.soften`, `.fry.heatUp`,
  `.simmer.soften`, `.simmer.heatUp`, `property.riseTime.high`, and the `thickness` of `Onion`, `Carrot` and `Potato`.
  Each search is an entry of `spec/sources/search-log.yaml` dated within the range, its `reason` in English
  (`G-STD-SOURCES` refuses another, plan 6's D8), its `covers` naming the keys. A value whose guide is accepted
  changes to the guide's numbers and cites it (`estimates/sources.ozen`); every other stays with its search. If a
  value of `estimates/*.ozen` changes, the package's version goes to `0.3.0` (D2), and every output that the change
  moves (an `EST013` range, an `ASM010` time, a schedule that reads an estimated time, and the line `estimates
  version=… sources=…` and the JSON's `estimates.sources` of every output that names a source the values now cite,
  `core/src/estimate.c:55`–`:80`, 115 outputs print `sources=provisional` at the range start) is a line of §9 written
  by P4-3; a value that cites a guide with the same numbers changes that line too.
  Candidates at writing (§3.1): the Oregon State University Extension's "Sautéed Onions" (a cook time of 15 minutes
  for one medium onion), the U.S. Department of Veterans Affairs' "Simple Guide to Vegetable Preparation" (onions
  `5 - 7 minutes`, refused by plan 5's D18 as a teaching kitchen's guide, accepted as a guide now). (Decided by the
  owner, as recommended, 2026-12-15: the values that weigh most on the warnings first; the order inside decided by
  recommendation: the fried onion gives 8 of the 18 warnings and its `soften` is most of its time.)

### D15. The measure of L18: the evaluation tools [decided]

- **Decision:** `G-JR-EVAL` runs `$EVAL/eval.sh --lines START plan6 HEAD plan7` (the campaign's tool outside the
  repository, plan 6's D14) and reads its four `- Evaluation pairs: plan6 -> plan7` lines: `lost` is 0 in each, and
  the declared table's `caught` is at least 12. Its lines are written in §9 at P2-3 and at the last gate, as
  `- Evaluation:` lines. (Decided by recommendation, 2026-12-15; reason: the 12 lost rewrites were found by the pair
  lines of plan 6's §9 (`C2 -> plan2 | declared | 467 | 28 | 13 | 12`); the cut lines of the samples do not change
  in this plan, so their rewrites pair across the two revisions, and a prototype of D6's types (§3) gives `plan6 ->
  proto | declared | 483 | 12 | 12 | 0`; a pair lost anywhere would say the fix weakened another check; the tools
  count a warning on the quiet side, so Phase 4's `EST013` changes add no lost pair.)

### D16. The end [decided]

- **Decision:** after the release, the last commit writes §9's end, moves this file to a line of `plans/README.md`
  and removes the overview item, with `scripts/rulesync.sh generate`; the goals `G-JR-*` leave with the file; the
  standing goals of §5.1 stay. (Settled by the overview's Plans.)

---

## 3. Facts (2026-12-15, at the range start)

- The range start is `3af14e6b` (`Release 0.6.1`: `VERSION`, `stdlib/package.ozen`, `cli/README.md`), pushed and
  tagged `v0.6.1` after plan 6's file moved to the index at `4ee05f3a`. The facts below were taken with `scripts/build-plain.sh` builds of
  `3af14e6b` and `4ee05f3a` in a scratch folder; the two differ only in the version.
- **L18** (probe `p7now/t2`): T2's `misoSoup` declared `-> Water` gives `TYP019` whose computed type is
  `Mixture<contains Water<temp: boiling>, contains Dashi<doneness: done, form: dissolved>, contains Tofu<doneness:
  done, form: dissolved>, contains Wakame<form: dissolved>, contains Miso<form: dissolved>>`: every leaf with the
  axis `form` is dissolved. The std declares `action dissolve(x: Food<shell != intact>) -> x<form: dissolved>`
  (`stdlib/prelude.ozen:772`); at C2 (`a51bfe06`) it was `-> x` with no effect, and the samples already wrote
  `dissolve([simmered, miso])`. `ozni_sema_apply_effects` (`core/src/state.c:858`) applies an output's state effect to
  each leaf of the subject (`leaf_effects`, `:757`); the call builds the output at `core/src/sema.c:4641`–`:4673`
  (`apply_effects`, then `ozni_sema_absorb`, then `ozni_sema_hold_inputs`, `core/src/ledger.c:948`, which holds a
  food parameter other than the subject out of the type unless `separates` names it). `simmer` keeps the cut
  (`Tofu<doneness: done, form: pieces(dice, 15 mm)>` in the same soup before `dissolve`).
- The seven samples that call `dissolve` (D7) all write `dissolve([simmered, X])`; four golden inputs call it
  (`linear/unused-expr`, `state/identity-effects`, `state/axes-reached`, `estimates/whole-at`), and six outputs print
  its signature (`api/signatures-json`, `api/local-not-listed`, `defs/value-slots`, `actiondef/signature-until`,
  `estimates/definitions-section`, `dish/definitions`). No renderer input calls it. `spec/vocab/actions.yaml:153`
  records `dissolve` with one parameter; `spec/vocab` is frozen (`G-VOCAB-FROZEN`) and no gate compares it with the
  std's signatures (§3.1). `reference/std.md` and `reference/ai-guide.md` are generated by `tools/refgen/refgen.py`.
- **The forms tried for D6** (probes in a scratch folder, `p7now/a` to `p7now/g`): `action melt(x, solute) -> x {
  absorbs: solute }` gives `Mixture<contains Water<temp: boiling>, contains Tofu<…, form: pieces(dice, 15 mm)>>` (no
  miso; `dish MisoSoup { food: Mixture<contains Miso, …> }` is `TYP026`); a composite `action dissolveIn(x, liquid)
  -> Mixture { steps { combine([liquid, x |> dissolve]) } }` and `combine([simmered, miso |> dissolve])` both give
  `Mixture<contains Water<temp: boiling>, contains Tofu<doneness: done, form: pieces(dice, 15 mm)>, contains
  Miso<form: dissolved>>`; a primitive `d2(x, into) -> Mixture { joins: true }` gives `Mixture`, and `-> into` drops
  the miso; `d2([simmered, miso])` with two required parameters is `NAM012 arity ["d2", "into"]`; a requirement
  `form != pieces` on the one-food form gives `TYP006 ["dissolve2", "x", "simmered"]` for the old call. The
  rendered recipe of the `combine` form ends "4. Dissolve miso." (the range start renders "4. Dissolve water, dashi,
  tofu, wakame, miso."). `joins: true` is written by `mix` and five golden actions, each of one food parameter
  (`actiondef/effect-kinds`, `duplicate`, `override-not-duplicate`, `not-duplicate-uses`, `marks-field`).
- **The prototype of D6's types** (a scratch clone whose seven samples write `combine([simmered, X |> dissolve])`,
  the same computed types as D6; `eval.sh --lines 4ee05f3a plan6 <proto> proto`, 68 seconds): plan6 declared `508 |
  83 | 91 | 16 | 21 | 0 | 5 | 113 | 13 | 6 | 160`, the prototype `505 | 86 | 91 | 19 | 18 | 0 | 5 | 119 | 13 | 1 |
  153`; pairs `plain 483 | 0 | 0 | 0`, `off 483 | 0 | 0 | 0`, `declared 483 | 12 | 12 | 0`, `amounts 248 | 0 | 0 | 0`.
  The 25 unpaired mutants are those of the seven `dissolve` lines.
- **A diner's allergy** (probe `p7now/dal`, `tests/golden/people/allergy-shared.ozen` with `wheet`): `TYP013
  axisValue ["AllergenKind", "wheet"]` at the value; with `--allow axisValue`, `--allow TYP`, `--estimates off --allow
  axisValue`, `@allow(axisValue)` on the line `options today @allow(axisValue) {` or on the field `diners: […]
  @allow(axisValue)`: `result ok` with nothing; `--warn axisValue`: a warning; an options' `allow: [axisValue]`: not
  run at writing (§3.1). The value is checked by `check_value` (`core/src/sema.c:2480`), which calls `diag_node`; the
  mark `fixed` is set only in `core/src/defcheck.c` (`report_kept`, `:96`) and read in `core/src/levels.c:355`.
  `allergies` is read by `ozni_sema_person_allergic` (`core/src/sema.c:7641`), which matches the text only.
- **Found at P1-1** (probes on a build of `2f829d66`): a diner written as a record without its type's name, `diners:
  [{ allergies: [wheet] }]`, gives no diagnostic at all, with no relaxation; `[{ allergies: [milk] }]` gives `SAF004`,
  so it is read as a diner (`ozni_sema_diners_list`, `core/src/sema.c:2747`, accepts `OZNI_N_Record`), but
  `check_value` checks the fields of a `Construct` only, and `{ allergy: [milk] }` is silent too. A lang item is a
  reserved name outside `std` (`reserved_name`, `core/src/resolve.c:472`), so adding `AllergenKind` and `Diner` makes
  `enum AllergenKind { wheet }` of `safety/allergen-kind-local-enum` `NAM024 reservedName` in place of `NAM006
  localOverride`; no other input of `tests/golden`, `samples`, `renderers/test/inputs` or the documents declares
  either name (`git grep -nE '(enum|type|ingredient|trait|kind|alias|property) (AllergenKind|Diner)\b'`).
- **Found by the audit** (probes in its scratch folder): a dependency's `options depopt { diners: [Diner {
  allergies: [wheet] }] }` selected by `--options depopt` gives nothing, since a dependency's non-`SAF` diagnostics
  are hidden (`core/src/levels.c:374`), while one with `wheat` gives `SAF004`; `Diner { allergies: milk }` is
  `TYP015` and `Diner { allergy: [milk] }` `NAM013`, hidden by `--allow type` and `--allow unknownArgument`, after
  which milk is served with no `SAF004`; an options' `allow:` gives its `SAF002` at the start of the file
  (`core/src/levels.c:364`–`:367`, as plan 6's `safety/allergen-kind-kept-flags`); `@expect`, an options' `warn:`,
  a project's group of diagnostics and an annotation on one item of `diners` reach the same levels;
  `import estimates.prelude.{Hardness}`, `import estimates.prelude` with `prelude.Hardness`, and `import
  estimates.prelude.{waitLimit}` pass with the estimates on and off and are `NAM001` with the package without the
  names; `options today { diners: [Diner { picks: [waitLimit] }] }` is `TYP013 ["Pick", "waitLimit"]`, and `NAM001`
  without the names. No variant of `G-API-ESTIMATES-LAYER` removes `Hardness`, `nominalCutSize` or a source
  (`scripts/check-estimates-layer.py:386`–`:404`). `G-STD-SOURCES` reads the checker's line in
  `scripts/rules_build.py:150`, not in `ci/goals.tsv`. The search log already holds three searches dated 2026-12-15
  covering the eight keys of D14, the date of the range start's commit.
- **Found at P2-1** (a build of `972c4e8c` with the change): the joining is one function of the core,
  `join_inputs` in `core/src/sema.c` (a static function beside `combine`, whose `gather` it reuses), called after the
  wait; which parameter is joined is `ozni_sema_joined` in `core/src/ledger.c`, declared in `core/src/sema_int.h`
  (already in `G-JR-SURFACE`'s list; added to §4.6's D6 row), and read by `ozni_sema_hold_inputs` too. `until:` read the
  first food parameter, not the subject; for an action with `joins: true` it now reads the subject. The line
  `joins: true` added to the std's `dissolve` moves the std's later lines by one: `actiondef/duplicate`'s related
  span and the example of `reference/language.md` that names `mix`'s line (`G-DOCS-EXAMPLES`) follow. The outputs
  that print the std's definitions or signatures (`check.emit-definitions`, `-signatures`, `-all`, the three
  `check.mask-*`, `debug.definitions`, `render`, `debug.embedded-std`) differ for every input, as for a std change of
  plan 6. `Food?` with `= none` is what "a default" means for a food parameter: `into: Food?` without it still asks
  for the argument (`NAM012`). Putting the subject before the joined foods changes no expectation of the samples;
  `state/dissolve-into`'s IR decides it.
- **Found at P2-2**: the renderer names a step's input that an earlier step made by the foods it holds
  (`valueName`, `renderers/lib/recipe.mjs`), so `samples/T2` renders `15. Dissolve miso in water, dashi, tofu,
  wakame.` and `15. 味噌を水、だし、豆腐、わかめに溶き入れる。` (the range start: `15. Dissolve water, dashi, tofu,
  wakame, miso.`); a sentence that names the step (`in step 14`) is a change of `renderers/lib`, which
  `G-JR-SURFACE` keeps out, so the words are §8's. T2's schedule moves with the new step, and the menu's `topping`
  waits 2010 s (`SCH008 longWait`), which the rendered pages show by its name; the sample's phrases gain
  `name-topping` (`G-REND-OUTPUTS`, `render-phrases`), as they had `name-soup`.
- **Found at P2-2** (`G-API-ESTIMATES-LAYER` on a build of `6a5adbec`): `samples/T2 --options mixedUp` reported
  `SCH003 variantChosen` only with the program; with the variant `scaled` its dinner had no schedule at all.
  `ozni_schedule_best` (`core/src/sched.c`) returned `OZNI_SCHED_OUT_OF_FUEL` from its attempt `pull_forward`, whose
  backward `schedule_once` found no step to place and no time to wait for (`run`, the branch `!found`), and
  `schedule_steps` (`core/src/plan.c`) then drops the schedule with no diagnostic. The scaled package makes
  oyakodon's last step (`simmer(until:)`, attended) 420..1080 s; an attended 18-minute step written in its place
  gives the same with the std's estimates, and the range start's build drops the same dinner's schedule when the
  soup ends in `simmered |> mix` (probes, scratch folder), so the fault predates the plan; T2 meets it because its
  soup's last step now consumes the simmered soup directly, where `dissolve([simmered, miso])` had a structural
  `combine` between. D6 is widened (S60).
- **Found at P3-1** (builds of `e14445fa` and of `239b8ade`, each with its variant `no-names`): at `e14445fa` the
  variant differs on the four goldens of the estimates' names below and on nothing else of `tests/golden` and
  `samples` (1663 inputs). With the names hidden, the variant differs only on `estimates/names-in-section`, whose
  section cites the CDC source that `no-names` drops (D10, widened). An import of a package's module that a project
  writes gives `NAM007 unknownModule` with the module's name, as `import nosuch.prelude` does. `pickable` is reached
  only for a name `defined_anywhere` finds, and the package declares no recipe, ingredient or alias, so its skip of
  the package's modules shows in no output; `defined_anywhere`'s does (S55).
- **A default of a type's field** (probe `p7now/ak`): `type Guest { avoid: [AllergenKind] = [wheet], one:
  AllergenKind = mlk }` gives no diagnostic (out of scope, §1).
- **The estimates' names** (probe `p7now/nonames`: a build of `HEAD` with `--estimates` a copy of the package without
  `enum Hardness`, its properties and its sources, and `scripts/check-estimates-layer.py --variant` on
  `tests/golden`): 4 of 1643 inputs differ, each by a `NAM001` only with the variant: `argcheck/enum-other-enum`
  (`["hard"]`, `heat: hard` is `TYP013` at the range start), `estimates/nominal-name` (`["nominalCutSize"]`),
  `estimates/package-visible` (`["Hardness"]`), `estimates/rise-not-heat` (`["Hardness"]`, a parameter
  `firmness: Hardness` of a project's action). `tests/cli/es-names-off.sh` (plan 5's S80) wants `waitLimit`,
  `riseTime` and `@source(cdcPreventingFoodPoisoning)` on a project's `props` to pass with the estimates on and off;
  its comment says a golden cannot hold it because the variant `no-properties` removes the names. Probe `p7now/hv`:
  a project's `enum Hardness { a, b }` and `property waitLimit = 1 h @source(cdcPreventingFoodPoisoning)` give
  `EST007` for each (on only) and no `NAM001`; `@source(nosuch)` in a section's value is `NAM001`, on and off.
  The package declares `enum Hardness`, `property nominalCutSize`, `riseTime`, `waitLimit` (`estimates/prelude.ozen`)
  and `source cdcPreventingFoodPoisoning` (`estimates/sources.ozen`). Names of the package are found by
  `packaged_def` (`core/src/resolve.c:631`), called by the resolver's walk (`:1003`) and by `ozni_project_find`
  (`:1925`), through which `ozni_sema_find` and `ozni_sema_find_def` look every name up, the estimate stage's
  `riseTime` and `waitLimit` included (`core/src/estimate.c:225`, `:346`). The variants of
  `G-API-ESTIMATES-LAYER` are `empty`, `scaled`, `broken`, `no-properties` and `typo-key`
  (`scripts/check-estimates-layer.py:388`; `no-properties` removes the lines `property riseTime` and
  `property waitLimit`).
- **The estimates' warnings** (`ozen-mutate2.py` at the range start, its file of added diagnostics): the 18 `EST013`
  all name `Onion` (fry 8, simmer 10; e.g. `["simmer", "Onion", "600 s", "1920..3060 s"]`), and the one `EST014`
  names `Pork` and the package's `waitLimit` (`7200 s`, cited to the CDC since plan 5). Every value of
  `estimates/ingredients.ozen` and the properties but `waitLimit` is `@source(provisional)`; the search of
  2026-12-15 on `riseTime` found articles giving about 6 to 8 minutes per litre at high heat, against `3..5 min/L`,
  refused as not primary.
- **The criterion** at the range start: plan 5's D18 accepts a government's or a standards body's guidance, a
  manufacturer's specification or a peer-reviewed measurement that quotes the numbers; `docs/concept.md:1582` lists
  "documents from public bodies" among primary sources. `tools/stdcheck/sources.py` counts `primary` and `provisional`
  and ignores another kind (`fct` is the std's `mextFct2023`); its last line is `sources: P primary, V provisional, M
  missing fields, Q quote mismatches, U provisional without search, F pdf in repo`.
- A search at writing (one query; not a source accepted) found the Oregon State University Extension's "Sautéed
  Onions" (cook time 15 minutes, one medium onion) and Montana State University Extension's onion fact sheet (sweat
  until soft, no time); plan 5's D18 recorded the VA guide's onions `5 - 7 minutes`.

### 3.1 To confirm at the start of a phase

- P0-1: that `3af14e6b` (`Release 0.6.1`) is pushed and its tag published (`gh release view v0.6.1`), and that the
  range start is `HEAD~1` of the commit that starts this plan; if a commit came between, §9's range start and the
  facts of §3 are retaken there.
- P1-1: that `check_value` is the only path of a diner's `allergies` to `TYP013`, `TYP015` and `NAM013` (`--emit`,
  `--estimates off`, a bundle and a dependency's options alike), and where `NAM013` and `TYP015` of a `Diner` record
  are reported (`core/src/sema.c:2400`–`:2470`). Confirmed at P1-1: the three are reported by `check_value` alone
  (the `NAM013` in its loop over a record's fields, the `TYP015` by `sort_mismatch` at its list type), reached from
  `check_options` for a block's field and recursively for a `Diner`'s fields; with the marks of `check_value` undone
  every new golden of P1-1 fails, in the runs with `--estimates off`, `--options FILE` and a dependency's options
  alike, and `G-API-EMIT-SAME` reads the same diagnostics whatever `--emit` asks. `ozen bundle` leaves a project's options
  blocks out; a bundle checked with `--options FILE` reads the block by the same path, and its misspelt allergy and
  `allergy:` stay errors under `--allow TYP --allow NAM` (probe). A record without its type's name was not checked (§3).
- P2-1: that the joining fits after `ozni_sema_hold_inputs`, the written time, `until:` and the wait, each reading
  the subject alone (D6); a file of `core/` outside §4.6 that the joining needs is added to §4.6 and to
  `G-JR-SURFACE` with its reason; a new function of `core/src/ledger.c` gets its line in
  `scripts/ledger-functions.txt` (`G-CORE-LEDGER`). That no gate compares `spec/vocab/actions.yaml`'s parameters with the std's (`git grep -n 'vocab/actions'
  -- scripts tools ci`, expected: only `scripts/vocab-frozen.txt`); that the renderer passes a call's parameters to
  the phrase by name (`renderers/lib/recipe.mjs`), so `{ $into }` needs no renderer change; if it does, the change is
  in `renderers/lib/` and `G-JR-SURFACE` excepts that file with its reason. Confirmed at P2-1: the effect, `absorbs`,
  `ozni_sema_hold_inputs`, the written time, `until:` and the wait read the subject, and the joining comes after
  them (`actiondef/joins-timed`); no core file outside §4.6 and `core/src/sema_int.h` changed; `ozni_sema_joined` is
  a line of `scripts/ledger-functions.txt`; `git grep -n 'vocab/actions' -- scripts tools ci` names only
  `scripts/vocab-frozen.txt`; `renderers/lib/recipe.mjs` gives a step's inputs to the phrase by the action's
  parameter names (`stepValues`), and the IR lists the subject's input before `into`'s, so `{ $into }` needs no
  renderer change.
- P3-1: every lookup that can reach the package: `ozni_sema_find`, `ozni_sema_find_def` and `ozni_sema_find_from`
  (about 93 calls), the callers of `ozni_project_find` (`core/src/defs.c`, `core/src/defcheck.c`,
  `core/src/resolve.c:1149`, `:1441`, `:1480`, `:1680`), `find_unit`, `ozni_project_candidates` (`take_name` of
  `core/src/bundle.c`), the imports (`:969`, `:1900`), `pr->values`, `defined_anywhere` and `pickable`; which of them
  the estimate stage uses (they keep the package); the code an import of an unknown module gives; and the inputs
  whose outputs change (expected: the four of §3 and the new goldens). A file outside §4.6 is added to it and to
  `G-JR-SURFACE` with its reason. Confirmed at P3-1: `ozni_project_find`, `ozni_project_find_unit` and the
  resolver's `find_global` consult the package only from its own modules or with the flag `estimates` of the
  resolver, which the checker of definitions sets inside an estimates section; `ozni_sema_find_def` and
  `ozni_sema_find_from` (and so every `ozni_sema_find_*` of `core/src/sema.c`, `core/src/state.c` and
  `core/src/ledger.c`) go through `ozni_project_find`; the callers of `ozni_project_find` in `core/src/defs.c`,
  `core/src/defcheck.c` and `core/src/resolve.c` look up names of the language; `ozni_project_candidates` reads a
  module's own definitions and bindings only, and no binding reaches the package from a project now; the estimate
  stage's only lookups by name are `ozni_sema_find` (`riseTime`, `waitLimit`, `CutStyle`), which keeps the package
  through `ozni_project_find_estimates`, and `package_override`, which reads the package's modules directly; the
  values of the package's enums are a table of their own (`pr->packaged_values`), read only from the estimates'
  places; `std_declares` of `core/src/defcheck.c` (a source of the std named by `@source`) skips the package's
  modules outside a section, a file outside §4.6 (added, D10). The outputs that change are the four of §3 and the
  three red goldens (§9); `estimates/names-in-section` is the same at the parent and after.
- P4-2: each candidate's page can be fetched and quoted (a page that refuses automated retrieval is a `consulted` entry
  with that reason, as FSIS's was in plan 5). Confirmed at P4-2 (the four searches of 2026-12-16 in the log): the
  Oregon State page is fetched, but its `3 to 5 minutes` is for crisp-tender onions and its cook time of 15 minutes
  includes browning; the VA guide is a PDF and was not retrieved. Accepted: NDSU Extension's "A Pocket Guide to
  Preparing Fruits and Vegetables" (FN1955, reviewed June 2025, HTML), "cook sliced onions for 5 to 7 minutes until
  tender", as `ndsuPreparingFruitsVegetables`, the source of `Onion`'s `fry.soften: 5..7 min` (was `295..710 s`);
  `fry.heatUp` (now `0.1..10 s`, was `5..10 s`) and `fry.at` stay provisional (D13: a total time, no thickness in
  mm or cm). Refused or not usable:
  New Mexico State's onion page (`6 to 9 minutes` sautéed, for `¼-inch` slices, and the boiling times of whole
  onions, which D13 keeps out of a section with a model), UMass Amherst's onion page (HTTP 403), the recipes of
  USDA MyPlate Kitchen, MAFF and cities (recipes, not guides), the energy-saving pages of public bodies (no time to
  the boil), a page on a university's domain with no author (not a guide), and the prefectures' shipping standards
  (PDF, by weight). Nothing was found for `simmer.soften`, `simmer.heatUp`, `riseTime.high` or the three
  thicknesses, which stay provisional with their searches. The language has no inch unit, so a guide's size in
  inches cannot be written as the guide writes it (D13). With the provisional `heatUp` of `5..10 s` kept, a 3 mm onion
  fried for 5 minutes got `EST013` (`305..430 s`), where the range start gave nothing (`300..720 s`); with `heatUp`
  at `0.1..10 s` (D13) it gets nothing again (`300..425 s`, rounded down), T4's dinner loses the `EST013` it had at
  the range start (`308..738 s`, now `300..448 s` against its `300 s`), and a whole onion fried starts at `340 s`
  (was `2295 s`). `heatUp: 0..10 s` was probed and is `EST008` in `ozen debug std-check`, and the onion's fried data
  is then dropped (`until/fry-golden` loses its estimate).

---

## 4. Behaviour

### 4.1 A dissolved soup (D6 to D8)

- **S1** The std declares `action dissolve(x: Food<shell != intact, form != pieces>, into: Food) -> x<form:
  dissolved>` with
  `joins: true`, `uses hands, HeatSource<stovetop>, Ladle` and `takes 1..3 min @source(provisional)`.
- **S2** T2's `misoSoup`, written `miso |> dissolve(into: simmered)`, computes `Mixture<…>` with `contains
  Tofu<doneness: done, form: pieces(dice, 15 mm)>` and `contains Miso<form: dissolved>`, the soup's leaves first and
  the miso last.
- **S3** The effect of `dissolve` changes no leaf of `into`: each keeps the states it had before the step.
- **S4** The requirement `shell != intact` is checked on the subject's leaves only; an egg in its shell given as
  `into` is not refused, and one given as the subject is `TYP006`.
- **S48** The reversed call `simmered |> dissolve(into: miso)`, whose subject holds a cut tofu, is `TYP006` at the
  subject.
- **S64** The reversed call with a whole tofu in the soup passes, and the tofu of its result is `form: dissolved`
  (the IR of `reversedWhole` in `state/dissolve-requirement`); §8 asks whether the subject should refuse a mixture.
- **S5** Declared with the computed type, T2's `misoSoup` gives `TYP026` when its cut is removed and when its size
  changes (`cut(dice, 5 mm)`), with the estimates on and off.
- **S6** `dissolve([simmered, miso])` and `miso |> dissolve` are `NAM012 arity ["dissolve", "into"]` at the call.
- **S7** A project's action with `joins: true`, a subject and a second food parameter (`action fold(x: Food, into:
  Food) -> x<form: blended> { joins: true … }`) returns the mixture of the second food and the subject.
- **S8** A food parameter named by `separates` or `absorbs` is not joined, in an action with `joins: true`: the
  first ends at the step, the second is held, as at the range start.
- **S49** An action with `joins: true` and `steps`, with `combine: true`, or with an output of parts joins nothing
  and gives the output it gives at the range start.
- **S50** In a project's action with `joins: true`, a time parameter and a joined food, the written time, `until:`
  and the step's wait read the subject alone: its `ASM010`, `EST013` and schedule are those of the same call without
  the joined food.
- **S60** A menu whose backward pass of `pull_forward` cannot place a step keeps a schedule: T2's dinner with the
  soup of `dissolve(into:)` and an attended 18-minute last step of oyakodon prints its forward schedule
  (`sched/pull-forward-fallback`), and the variant `scaled` of `G-API-ESTIMATES-LAYER` gives T2 a schedule.
- **S9** An action with `joins: true` and one food parameter (`mix`), and an action with two food parameters and no
  `joins: true` (`boil`, `season`, `cookRice`, a project's `dress(x, y) -> x`), give the outputs they give at the
  range start.
- **S65** A project's action with `joins: true`, a subject and 31 more food parameters, the most an action takes,
  joins every one: the step has 32 inputs and the amount is their sum (`actiondef/joins-all-params`).
- **S10** The result's amount is the sum of the joined foods and the subject, as `combine` sums a list; a food joined
  and then used again is `LIN001`.
- **S11** A raw `Hazard` food joined by `dissolve` and served is `SAF001`, as one combined by a list is.
- **S51** A food of `Allergen<milk>` joined by `dissolve` and served to a diner allergic to milk is `SAF004`.
- **S12** The step of `dissolve` is one step with both foods as inputs; the schedule orders it after both; dishLunch's
  `tasks: [chill, simmer, dissolve, plate]` holds.
- **S13** The rendered recipe of T2's `misoSoup` says `Dissolve miso in` and names the step of the soup, in English,
  and `に溶き入れる` in Japanese; every phrase key of the std has its words (`G-STD-PHRASES`).
- **S14** The seven samples call `dissolve` with `into:` and pass their `expect.yaml` (`G-SAMPLE-CHECK`).
- **S15** The evaluation's pairs from plan 6 to plan 7 lose no rewrite in any table, and the declared table catches
  at least 12 more (D15).
- **S16** `reference/language.md` says what `joins: true` does with a second food parameter, with an example that
  `G-DOCS-EXAMPLES` runs; `reference/std.md` and `reference/ai-guide.md` show the new signature.
- **S17** The diagnostics and types of S2 to S11 are the same whatever `--emit` asks and with the estimates off.

### 4.2 A diner's allergy (D9)

- **S18** A diner's `allergies: [wheet]` is `TYP013 axisValue ["AllergenKind", "wheet"]`, an error, under `--allow
  axisValue`, `--warn axisValue` and `--allow TYP`, each with `SAF002 fixedSeverity`, and in SARIF and JSON as in
  text.
- **S19** The same under an options' `allow: [axisValue]` and `warn: [axisValue]`, `--options FILE` holding them,
  `@allow(axisValue)`, `@warn(axisValue)` and `@expect(axisValue)` on the options block, on its `diners` field and on
  one item of the list, and a project's group (`property g = diagnostics(axisValue)`, `--allow g`), each with
  `SAF002` at the annotation, or at the start of the file for a flag, a group or the options' field.
- **S52** A dependency's options selected by `--options` with a diner's `allergies: [wheet]` show its `TYP013` to the
  project, with and without `--allow axisValue`, and its `Diner { allergy: [wheat] }` (`NAM013`), `allergies: wheat`
  (`TYP015`) and `[{ allergies: [wheet] }]` (`TYP013`) are shown the same way.
- **S53** Inside a record of the std's `Diner`, `allergy: [milk]` (`NAM013`) and `allergies: milk` (`TYP015`) stay
  errors under `--allow unknownArgument`, `--allow type` and `--allow NAM`, with `SAF002`.
- **S20** A field of a project's options type typed `[AllergenKind]` (`type HomeOptions : Options { guests:
  [AllergenKind] = [] }`, `guests: [mlk]`) keeps its `TYP013` under `--allow axisValue`, and one typed
  `AllergenKind?` (`host: eg`) too; `guests: milk` keeps its `TYP015` under `--allow type`.
- **S58** A diner written as a record without its type's name, `diners: [{ allergies: [mlk] }]`, is `TYP013
  ["AllergenKind", "mlk"]`, and `[{ allergy: [milk] }]` is `NAM013 ["Diner", "allergy"]`; both stay errors under
  `--allow axisValue` and `--allow unknownArgument`, with `SAF002`, and with the estimates off.
- **S59** A program's own `enum AllergenKind` is `NAM024 reservedName ["AllergenKind"]`, an error, and `Allergen`'s
  argument is still read against the std's enum.
- **S61** A list of diners with an item that is not a record (`[Diner { allergies: [milk] }, milk]`, `…, 3]`) keeps
  its other diners: their `SAF004` is reported, the item's `TYP015` stays an error under `--allow type` and `--allow
  TYP` with `SAF002`, and no `TYP030` is added for the count; a diner written without the list (`diners: Diner { …
  }`) is read as one diner, with its `TYP015` kept the same way; with the estimates off too.
- **S62** A diner's `allergies: [unstated]` is `TYP024` and `allergies: [any amount]` is `TYP015 ["List", "Value"]`,
  and a project's options field typed `AllergenKind?` written `[any amount]` is `TYP013`; each stays an error under
  `--allow` of its code or category, with `SAF002`.
- **S63** A dependency's options selected by `--options` show the `TYP015` of S61 beside the other diner's
  `SAF004`, and the `TYP024` and `TYP015` of S62.
- **S21** A value checked against another enum (a project's `enum Spice` in its options type, `cleanup: sometimes`)
  is still hidden by `--allow axisValue` and lowered by `--warn axisValue`.
- **S22** `--allow doubleUse` still hides the `LIN001` of a bound list used twice (D5).
- **S23** S18 to S20 and S58 hold with the estimates off.

### 4.3 The estimates' names (D10, D11)

- **S24** A project's `type Texture { firmness: Hardness = hard }` is `NAM001 undefined ["Hardness"]`, with the
  estimates on and off.
- **S25** `property mine = waitLimit`, `= riseTime` and `= nominalCutSize` in a project are each `NAM001`, on and off.
- **S26** `@source(cdcPreventingFoodPoisoning)` on a project's `props` value, and on a project's `property waitLimit`,
  is `NAM001 ["cdcPreventingFoodPoisoning"]`, on and off.
- **S27** `fry(pork, 3 min, heat: hard)` is `NAM001 ["hard"]` in place of `TYP013 ["Heat", "hard"]`.
- **S28** `@source(cdcPreventingFoodPoisoning)` inside a project's `estimates { … }` section, of an ingredient and of
  an `extend ingredient`, gives no `NAM001`, on and off.
- **S29** The package's own modules see each other's names: `ozen debug std-check` gives the result it gives at the
  range start.
- **S30** The estimate stage still reads the package's `riseTime` and `waitLimit`: every `EST014`, `ASM010` and
  estimated time of the goldens and samples is as at the range start.
- **S31** A project's `property riseTime` and `property waitLimit` still replace the package's (`EST007`, and the
  estimate reads the project's values), and a project's `enum Hardness` and `source cdcPreventingFoodPoisoning`
  still give `EST007`.
- **S54** `import estimates.prelude.{Hardness}`, `import estimates.prelude.{waitLimit}` and `import estimates.prelude`
  in a project's module are each the diagnostic of an import of an unknown module, with the estimates on and off.
- **S55** A diner's `picks: [waitLimit]` is `NAM001 ["waitLimit"]`, on and off.
- **S56** `G-API-ESTIMATES-LAYER` builds the variant `no-names` and compares it on the goldens and samples, and a
  reference outside the estimates' places that the package's names decide differs in it.
- **S32** `G-API-ESTIMATES-LAYER` passes with each of its variants, on the goldens of S24 to S28 included.
- **S33** `tests/cli/es-names-off.sh` is gone, and the golden `estimates/names-hidden` holds its input with the
  estimates on and off.
- **S34** `reference/estimates.md` (its paragraph on the package's names, `:85`–`:94`) and `estimates/README.md` say
  that the package's names are seen only in the estimates' places, with `NAM001` elsewhere; the description of
  `nominalCutSize` in `core/src/estimate_items.def` says the language does not see it, and `estimates/README.md`'s
  line of `sources.ozen` names its guides.

### 4.4 The estimates' sources (D12 to D14)

- **S35** `tools/stdcheck/sources.py` counts the values that cite a `guide` and prints `sources: P primary, G guide, C
  calculation, V provisional, M missing fields, Q quote mismatches, U provisional without search, F pdf in repo` (the
  count of `calculation` added at P5-1, S66).
- **S36** A `guide` without one of `url`, `title`, `retrieved`, `location`, `quote` fails with `missing field:`.
- **S37** A value citing a `guide` whose quote lacks the value's lower or upper number fails with `quote mismatch:`.
- **S38** A value citing a source of another kind than `primary`, `guide`, `calculation`, `fct` and `provisional`
  fails with `unknown kind:`.
- **S57** A `guide` without `publisher` fails with `missing field:`, and one whose `url`'s host ends with none of the
  checker's suffixes fails with `guide host:`.
- **S66** A `calculation` without `basis` fails with `missing field:`, one whose basis lacks the value's lower or
  upper number fails with `quote mismatch:`, and the values citing a calculation are counted as `C calculation`.
- **S39** `estimates/README.md`, `spec/README.md` and `docs/concept.md` §12.3 state the criterion of a guide.
- **S40** Each key of D14 is covered by a search that the range adds to `spec/sources/search-log.yaml` (an entry
  absent at the range start), with a `reason` in English.
- **S41** A value set from a guide's total time is the section's `soften` (or `done:` without a model), and the
  section's `heatUp` stays `provisional` with a search (D13).
- **S42** When a value of the package `estimates` (as `ozen debug definitions` prints it) differs from the range
  start, `estimates/package.ozen`'s version is `0.3.0` at the release; when none does, it is `0.2.0`.

### 4.5 Boundaries and the release

- **S43** Every output of the goldens, the samples and the renderer inputs that differs between the range start and
  `HEAD` is a `- Changed output:` line of §9, every such line differs, and nothing else differs (`G-JR-SAME`).
- **S67** A run that differs counts only for the most specific line that allows it (exact, `* | PATH`, `CONTEXT | *`,
  `* | *`), so a line no run counts for is stale, a `CONTEXT | *` left unused by narrower lines included.
- **S44** No file of `cli/src`, `schemas/`, `bindings/`, `renderers/`, `spec/vocab/`,
  `spec/coverage/concept-lists.yaml` or `tools/vocabcheck/` changes, and no file of `core/` outside §4.6's list
  (`G-JR-SURFACE`).
- **S45** No commit message of the range, and no line it adds outside `plans/`, names a path under a home folder or
  the review's folder (`G-JR-PUBLIC`).
- **S46** `build` of `samples/T1` and `check` of `tests/golden/menus/output-contains.ozen` take at most 1.5 times as
  long at `HEAD` as at the range start (`G-JR-TIME`).
- **S47** `VERSION` and `stdlib/package.ozen` are `0.7.0` at the commit of the tag `v0.7.0`, and the release `v0.7.0`
  is published with its assets (`G-REPO-RELEASE-PUBLISHED`).

### 4.6 Where the code goes

| Part | Files |
| --- | --- |
| D6 (`joins` with a second food) | `core/src/sema.c` (the output of a call, `:4641`–`:4673`), `core/src/ledger.c` (`ozni_sema_hold_inputs` skips a joined food; the amounts of the mixture), `scripts/ledger-functions.txt` (a new function of the ledger), `core/src/sema_int.h` (its declaration) |
| D6, D8 (the std, the words) | `stdlib/prelude.ozen`, `phrases/en.ftl`, `phrases/ja.ftl`, `reference/language.md` (at P2-1, the std's line that an example's output names), `reference/std.md`, `reference/ai-guide.md` (generated) |
| D7 | the seven samples of §3, the four golden inputs of D7 |
| D9 | `core/src/sema.c` (`check_value` sets `fixed`; at P5-1 the diners' records, `ozni_sema_diner_next`), `core/src/lang_items.def` (`AllergenKind`, `Diner`), `scripts/lang-items-allow.txt` if `G-CORE-LANG-ITEMS` needs a line, `core/src/sema_int.h` and `core/src/plan.c` (at P5-1: the declaration of `ozni_sema_diner_next`, and the plan's targets of an allergic person read through it) |
| D10, D11 | `core/src/resolve.c` (the lookups, the imports, `pr->values`), `core/src/resolve.h` or `core/src/sema_int.h` (a declaration), `core/src/estimate.c` (the stage's lookups; unchanged at P3-1, they go through `ozni_sema_find`), `core/src/sema.c` (`ozni_sema_find`, `defined_anywhere`, `pickable`, `value_name`), `core/src/defcheck.c` (a section's annotations and `std_declares`, added at P3-1, D10), `core/src/bundle.c` if `ozni_project_candidates` needs it (§3.1; it did not), `scripts/check-estimates-layer.py` and `scripts/test-check-estimates-layer.sh` (the variant `no-names`, and a variant's diagnostics at a section's annotations left out), `scripts/rules_build.py` and `scripts/test-rules-build.sh` (its comparisons), `reference/estimates.md`, `estimates/README.md`, `tests/cli/es-names-off.sh` (removed), `core/src/estimate_items.def` (at P5-1, the description of `nominalCutSize`) |
| D12 to D14 | `tools/stdcheck/sources.py`, `scripts/test-stdcheck.sh`, `scripts/rules_build.py` (`SOURCES`, `:150`, and the pick, `:166`), `scripts/test-rules-build.sh` (`:90`–`:100`), `estimates/ingredients.ozen`, `estimates/prelude.ozen`, `estimates/sources.ozen`, `estimates/package.ozen`, `spec/sources/search-log.yaml`, `estimates/README.md`, `spec/README.md`, `docs/concept.md` |
| D6, widened at P2-2 (a schedule kept) | `core/src/sched.c` (`pull_forward`: a failed backward pass reverts to the round's rank) |
| D2 | `VERSION`, `stdlib/package.ozen`, `cli/README.md` (`scripts/bump-version.sh`) |
| D3, widened at P5-1 (the comparison's credit) | `scripts/compare-outputs.py`, `scripts/test-compare-outputs.sh`, `docs/gates.md` |

`core/README.md` may name the new rule of `joins` and the lookup of the package's names; it is in `G-JR-SURFACE`'s
list.

---

## 5. Goals

`START` is the range start of §9 and `EVAL` the campaign's evaluation folder outside the repository (plan 6's D14).
The commands run from the repository root, by hand, at the tasks and phase gates of §6.

| ID | Command | Passes when |
| --- | --- | --- |
| `G-JR-LINT` | `scripts/goals.sh --lint` | exit 0, no `FAIL` line |
| `G-JR-PUSH` | `scripts/goals.sh --push-local` | `push-local: N goals, N passed, 0 failed, S not run`, and the `not run:` lines are the 11 of §9 |
| `G-JR-CI` | the sixth block below | `ci: ok`; for a push of `plans/` only (`ci.yml` ignores `plans/**`), the `agents.yml` run of `HEAD` and the `ci.yml` run of the last commit outside `plans/` |
| `G-JR-SAME` | the first block below | one line `compare: N contexts, M runs, 0 differ, K allowed, 0 stale`, with no `removed:` or `stale:` line (S43); `K` is 0 before Phase 1's goldens |
| `G-JR-TIME` | the first block below | `time: ok` (S46) |
| `G-JR-SURFACE` | the second block below | `surface: 0 0` (S44) |
| `G-JR-PUBLIC` | the sixth block below | `public: 0 0` (S45) |
| `G-JR-EVAL` | the third block below | the four pair lines `plan6 -> plan7` have `lost` 0, and the declared one `caught` at least 12 (S15) |
| `G-JR-SEARCHED` | the fourth block below | `searched: 8 keys, 0 unsearched` (S40) |
| `G-JR-EST-VERSION` | the fifth block below | `est-version: ok` (S42) |
| `G-JR-RELEASE` | the sixth block below | `release: ok` (S47) |

```bash
JR=plans/ozen-judgment-repairs.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$JR")
w=$(mktemp -d)
scripts/build-plain.sh "$START" "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null
git worktree add --detach "$w/start" "$START" >/dev/null

# G-JR-SAME (S43): the range start's build on its own inputs, HEAD's build on HEAD's inputs; the lines of §9 allowed
sed -n 's/^- Changed output: //p' "$JR" > "$w/changed.txt"
python3 -B scripts/compare-outputs.py --base-inputs "$w/start" --changed "$w/changed.txt" \
  "$w/base/ozen" "$w/new/ozen" tests/golden samples renderers/test/inputs | grep -E '^(removed|stale|compare): '

# G-JR-TIME (S46): 5 runs each of build on samples/T1 and of check on menus/output-contains; best time of each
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
# G-JR-SURFACE (S44): the folders the plan does not touch, and core/ outside §4.6's files
JR=plans/ozen-judgment-repairs.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$JR")
a=$(git diff --name-only "$START" HEAD -- cli/src schemas bindings renderers spec/vocab spec/coverage/concept-lists.yaml tools/vocabcheck | wc -l)
b=$(git diff --name-only "$START" HEAD -- core ':!core/README.md' ':!core/src/sema.c' ':!core/src/ledger.c' \
  ':!core/src/resolve.c' ':!core/src/resolve.h' ':!core/src/sema_int.h' ':!core/src/estimate.c' \
  ':!core/src/lang_items.def' ':!core/src/sched.c' ':!core/src/defcheck.c' ':!core/src/plan.c' \
  ':!core/src/estimate_items.def' | wc -l)
echo "surface: $a $b"
```

```bash
# G-JR-EVAL (S15): the pairs of the range start and HEAD, by the campaign's tools outside the repository
JR=plans/ozen-judgment-repairs.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$JR")
out=$(mktemp)
OZEN="$PWD" "$EVAL/eval.sh" --lines "$START" plan6 HEAD plan7 > "$out"
grep '^- Evaluation pairs: plan6 -> plan7 ' "$out" |
  python3 -c 'import sys
rows = [l.rstrip("\n").split(" | ") for l in sys.stdin]
t = {r[1]: list(map(int, r[2:6])) for r in rows if len(r) == 6}
ok = sorted(t) == ["amounts", "declared", "off", "plain"] and all(v[3] == 0 for v in t.values()) and t["declared"][2] >= 12
print("eval-pairs: %s %s" % ("ok" if ok else "failed", t))'
rm -f "$out"
```

```bash
# G-JR-SEARCHED (S40): each key of D14 is covered by a search that the range adds (an entry absent at START)
JR=plans/ozen-judgment-repairs.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$JR")
old=$(mktemp)
git show "$START:spec/sources/search-log.yaml" > "$old"
python3 -B -c 'import sys, yaml
keys = ["ingredients.Onion.estimates.heating.fry.soften", "ingredients.Onion.estimates.heating.fry.heatUp",
        "ingredients.Onion.estimates.heating.simmer.soften", "ingredients.Onion.estimates.heating.simmer.heatUp",
        "property.riseTime.high", "ingredients.Onion.estimates.thickness", "ingredients.Carrot.estimates.thickness",
        "ingredients.Potato.estimates.thickness"]
old = yaml.safe_load(open(sys.argv[1]))["searches"]
new = [e for e in yaml.safe_load(open("spec/sources/search-log.yaml"))["searches"] if e not in old]
done = {k for e in new for k in (e.get("covers") or [])}
print("searched: %d keys, %d unsearched" % (len(keys), len([k for k in keys if k not in done])))' "$old"
rm -f "$old"
```

```bash
# G-JR-EST-VERSION (S42): the package's version is 0.3.0 when a value of the package differs from START, else 0.2.0
JR=plans/ozen-judgment-repairs.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$JR")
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
v=$(sed -n 's/^ *version: "\(.*\)"$/\1/p' estimates/package.ozen)
if cmp -s "$w/base.json" "$w/new.json"; then want=0.2.0; else want=0.3.0; fi
[ "$v" = "$want" ] && echo "est-version: ok" || echo "est-version: $v, want $want"
rm -rf "$w"
```

`G-JR-SEARCHED` counts only the searches the range adds; at the range start it prints `searched: 8 keys, 8
unsearched`, since the three searches of 2026-12-15 that cover the keys are already in the log.

`G-JR-EST-VERSION` compares the package's definitions without their `source` declarations and without annotations
(`ozen debug definitions` prints a value's `@source` as an annotation, `{"name": "source", "args": ["provisional"]}`),
so a new source or a citation alone does not ask for a new version; a value or a field does. At the range start it
prints `est-version: ok` (11 definitions of `estimates.*`, the same at both builds).

```bash
# G-JR-CI, G-JR-PUBLIC, G-JR-RELEASE
JR=plans/ozen-judgment-repairs.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$JR")
# G-JR-CI: the ci.yml run of the newest pushed commit with HEAD's files outside plans/, and the agents.yml run of HEAD
B=""; for c in $(gh run list --workflow ci.yml --branch main --event push -L 20 --json headSha -q '.[].headSha'); do
  git merge-base --is-ancestor "$c" HEAD 2>/dev/null && git diff --quiet "$c" HEAD -- ':!plans' && { B=$c; break; }; done
scripts/check-ci-green.sh --sha "$B" --ref refs/heads/main --wait 3000 >/dev/null && c1=ok || c1=failed
c2=$(gh run list --workflow agents.yml --commit "$(git rev-parse HEAD)" --json conclusion -q '.[0].conclusion')
[ "$c1" = ok ] && [ "$c2" = success ] && echo "ci: ok" || echo "ci: ci.yml $c1, agents.yml $c2"
# G-JR-PUBLIC (S45): no personal path in a commit message or in a line the range adds outside plans/
p1=$(git log "$START..HEAD" --format=%B | grep -cE '/home/|ipsj89')
p2=$(git diff "$START" HEAD -- ':!plans' | grep '^+' | grep -cE '/home/|ipsj89')
echo "public: $p1 $p2"
# G-JR-RELEASE (S47): the tag is at the commit "Release 0.7.0", its VERSION is 0.7.0, and the release has assets
r=$(git log --grep '^Release 0.7.0$' -1 --format=%H)
n=$(gh release view v0.7.0 --json assets -q '.assets | length')
[ -n "$r" ] && [ "$(git rev-parse 'v0.7.0^{commit}')" = "$r" ] && [ "$(git show v0.7.0:VERSION)" = 0.7.0 ] &&
  [ "${n:-0}" -ge 1 ] && echo "release: ok" || echo "release: tag, version or assets wrong"
```

### 5.1 Standing goals this plan adds or changes

| Goal | Gate | What it checks after this plan |
| --- | --- | --- |
| `G-CORE-GOLDEN` | `linux` | S2–S12, S17–S31, S33: the goldens of §5.2 and the changed outputs of §9 |
| `G-SAMPLE-CHECK` | `checks` | S12, S14: the samples with `into:` |
| `G-STD-PHRASES` | `checks` | S13: the words of `dissolve` in both languages |
| `G-DOCS-EXAMPLES`, `G-DOCS-REFERENCE` | `checks` | S16, S34: the examples of `joins` and of the package's names; `reference/std.md` regenerated |
| `G-API-EMIT-SAME`, `G-API-ESTIMATES-LAYER` | `checks` | S17, S23, S32, S56: the new diagnostics are the same whatever `--emit` asks, and the same in every variant of the package, `no-names` included |
| `G-CLI-TESTS` | `linux` | S33: one case fewer (`es-names-off.sh`) |
| `G-STD-SOURCES` | `checks` | S35–S38, S41, S57: the kinds, a guide's fields, host and quotes; `scripts/rules_build.py`'s `SOURCES` reads the new line |
| `G-CORE-LANG-ITEMS` | `lint` | D9: `AllergenKind` and `Diner` as lang items, no string literal of them in the core |
| `G-CORE-LEDGER` | `checks` | D6: a new function of the ledger listed in `scripts/ledger-functions.txt` |
| `G-REPO-SELFTESTS`, `G-REPO-SELFTEST-COVERAGE` | `checks`, `lint` | the cases of `scripts/test-stdcheck.sh`, `scripts/test-check-estimates-layer.sh` and `scripts/test-rules-build.sh` (§5.2) |
| `G-REPO-RED-FIRST`, `G-REPO-SEPARATION` | `checks`, `lint` | the goldens and cases red at their parent; the green ones in `scripts/red-first-exceptions.txt` |
| `G-REPO-VERSION` | `checks` | S42, S47: no literal version in a golden; the versions in step |
| `G-REPO-RELEASE-PUBLISHED` | `publish` | S47: the release `v0.7.0` |
| `G-VOCAB-FROZEN` | `lint` | `spec/vocab` unchanged (S44) |

A failing test is not weakened; its cause is found, and a disagreement with §4 is fixed in §4 with its reason.

### 5.2 Self-tests and goldens

The cases are written first, at the parent of the change they pin, and fail there (`G-REPO-RED-FIRST`); a golden
green when added is a commit of its own (D1).

| Test | What it decides | Task |
| --- | --- | --- |
| red goldens `safety/diner-allergy-kept` (a folder, for `--options FILE`; S18, S19: `--allow axisValue`, `--warn axisValue`, `--allow TYP`, an options' `allow:` and `warn:`, `--options FILE`, `@allow`, `@warn` and `@expect` on the options block, on `diners` and on one item, a project's group with `--allow g`; `--estimates off`), `safety/diner-allergy-options-type` (S20, a project's options type with `guests: [AllergenKind]` and `host: AllergenKind?`), `safety/diner-allergy-fields` (S53: `allergy: [milk]` and `allergies: milk` with a dish of milk, under `--allow unknownArgument`, `--allow type`, `--allow NAM`, `--allow TYP`), `safety/diner-allergy-record` (S58), `packages/dep-diner-allergy` (S52, a dependency's options selected, with and without `--allow axisValue`, and with the estimates off); the expected output of `safety/allergen-kind-local-enum` (S59); green goldens `safety/diner-allergy-other-enum` (S21, a project's enum and `cleanup:` hidden and lowered), `linear/list-allow-double-use` (S22: `--allow doubleUse` and an options' `allow:`) | S18–S23, S52, S53, S58, S59 | P1-1 |
| red goldens `state/dissolve-into` (S2, S3; `--format json --emit ir`, `--estimates off`), `state/dissolve-requirement` (S4, S48), `result/dissolve-declared` (S5: T2's soup declared with the cut, the cut removed, the size changed), `actions/dissolve-one-food` (S6), `actiondef/joins-second-food` (S7, S8: an `absorbs` and a `separates` parameter), `actiondef/joins-timed` (S50: a project's joining action with a time and `until:`), `linear/joins-used-again` (S10), `safety/joins-raw` (S11), `safety/joins-allergen` (S51), `sched/dissolve-step` (S12, `--emit schedule`); green goldens `actiondef/joins-not-marked` (S9: `boil`, `season`, `cookRice`, a project's `dress`, `mix`), `actiondef/joins-not-joining` (S49: `steps`, `combine: true`, a tuple output); `G-SAMPLE-CHECK` (S14) | S2–S12, S14, S17, S48–S51 | P2-1 |
| red golden `sched/pull-forward-fallback` (S60); `G-API-ESTIMATES-LAYER` (the variant `scaled` on `samples/T2`) | S60 | P2-2 |
| `G-STD-PHRASES`; the render of `samples/T2` in both languages through `renderers/cli.mjs` (`grep -c 'Dissolve miso in'` and `grep -c 'に溶き入れる'`, each at least 1) | S13 | P2-2 |
| `G-DOCS-EXAMPLES`; `grep -c 'joins' reference/language.md` at least 1 more than at `START`; `python3 -B tools/refgen/refgen.py --check` (or the row of `G-DOCS-REFERENCE` that runs it) | S16 | P2-2 |
| `G-JR-EVAL` | S15 | P2-3, P5-2 |
| red goldens `estimates/names-hidden` (S24–S26, S31, on and off; the input of `tests/cli/es-names-off.sh`, a project's `enum Hardness` and `source cdcPreventingFoodPoisoning`), `modules/estimates-import` (S54), `people/picks-estimates-name` (S55); green golden `estimates/names-in-section` (S28, a project's section and an `extend ingredient` citing the CDC source); the outputs of `argcheck/enum-other-enum` (S27), `estimates/package-visible`, `estimates/nominal-name`, `estimates/rise-not-heat` (S24, S25, S31) | S24–S28, S31, S33, S54, S55 | P3-1 |
| `scripts/test-check-estimates-layer.sh`: `no-names` (the variant drops `enum Hardness`, the properties and the package's sources, and keeps the sections), `variant-section-annotation`, `variant-section-value` and `variant-outside-section` (a variant's diagnostic at an annotation inside a section is left out, one on a section's value or outside it is not; D10, widened at P3-1); `scripts/test-rules-build.sh`: the layer's comparisons include `no-names` (`api-estimates-layer-no-names-differs`); `ozen debug std-check` before and after (the same last line); `G-API-ESTIMATES-LAYER` with its variants | S29, S30, S32, S56 | P3-1 |
| `scripts/test-stdcheck.sh`: `sources-guide-ok` (a value citing a `guide` with its numbers passes, counted in `G guide`), `sources-guide-missing-field` (no `location` fails; no `publisher` fails), `sources-guide-host` (a guide at `example.com` fails), `sources-guide-mismatch` (the upper number not in the quote fails), `sources-unknown-kind` (`kind: blog` fails), `sources-fct-ok` and `sources-calculation-ok` (the two kinds pass); `scripts/test-rules-build.sh`: its fake line of `std-sources` in the new form | S35–S38, S57 | P4-1 |
| `grep -c 'guide' estimates/README.md spec/README.md docs/concept.md` each at least 1 more than at `START` | S39 | P4-1 |
| `G-JR-SEARCHED`; `G-STD-SOURCES` | S40, S41 | P4-2 |
| `G-JR-EST-VERSION` | S42 | P5-3 |
| `G-JR-SAME`, `G-JR-SURFACE`, `G-JR-PUBLIC`, `G-JR-TIME` at each gate | S43–S46 | every gate |
| `G-JR-RELEASE`; `G-REPO-RELEASE-PUBLISHED` | S47 | P5-4 |
| red goldens `safety/diner-list-bad-item` (S61), `safety/diner-allergy-vague` (S62) and the runs `named`, `single`, `unstated`, `vague` of `packages/dep-diner-allergy` (S63); the expected output of `config/options-sort-diner-items` kept (S61); green: the runs `misnamed`, `bare`, `record` of `packages/dep-diner-allergy` (S52), the SARIF and JSON runs of `safety/diner-allergy-kept` (S18), the IR of `reversedWhole` in `state/dissolve-requirement` (S64), the golden `actiondef/joins-all-params` (S65); `scripts/test-stdcheck.sh`: `sources-calculation-ok`, `sources-calculation-no-basis`, `sources-calculation-mismatch`, and the line with `calculation` in the others; `scripts/test-rules-build.sh`: `std-sources-calculation-only` (S66); `scripts/test-compare-outputs.sh`: `changed-context-star-shadowed-stale`, `changed-context-star-path-shadowed-stale` (S67) | S18, S34, S52, S61–S67 | P5-1 |

The machine checks cover the four parts, their documents and the release; §8 holds what a person reads: the words of
the new sentences, which guide is trustworthy, and the removals the plan leaves.

### 5.3 Coverage

| S | Aspect | Test or goal | Break it by | Task |
| --- | --- | --- | --- | --- |
| S1 | data | `G-STD-PHRASES`; golden `actions/dissolve-one-food` (the arity names `into`) | name the parameter `in` | P2-1 |
| S2 | normal | golden `state/dissolve-into` (the IR's type) | apply the effect to every leaf of the result | P2-1 |
| S2 | path | golden `state/dissolve-into` (the IR's type lists the soup's leaves first); `G-SAMPLE-CHECK`; `G-JR-EVAL` | put the subject before the joined foods | P2-1, P2-3 |
| S3 | not applied | golden `state/dissolve-into` (the tofu keeps `pieces(dice, 15 mm)`) | call `ozni_sema_apply_effects` on the mixture after joining | P2-1 |
| S4 | not applied | golden `state/dissolve-requirement` (an egg in its shell as `into` passes) | check the requirement on every parameter | P2-1 |
| S4 | normal | golden `state/dissolve-requirement` (the egg as the subject is `TYP006`) | drop the requirement from the std | P2-1 |
| S48 | not applied | golden `state/dissolve-requirement` (the reversed call is `TYP006`) | drop `form != pieces` from the subject's requirement | P2-1 |
| S64 | data | golden `state/dissolve-requirement` (the IR of `reversedWhole`) | drop the effect `form: dissolved` from the std's `dissolve` | P5-1 |
| S65 | bounds | golden `actiondef/joins-all-params` (the amount of 32 foods) | bound the join at half the parameters' limit | P5-1 |
| S5 | path | golden `result/dissolve-declared`; `G-JR-EVAL` (declared `caught` ≥ 12) | keep the one-food `dissolve` | P2-1, P2-3 |
| S6 | bounds | golden `actions/dissolve-one-food` | give `into` a default (`into: Food? = none`) | P2-1 |
| S7 | normal | golden `actiondef/joins-second-food` | join only for the std's `dissolve` | P2-1 |
| S8 | not applied | golden `actiondef/joins-second-food` (an `absorbs` parameter is held and a `separates` one ends, neither joined) | join every food parameter | P2-1 |
| S49 | not applied | golden `actiondef/joins-not-joining` | join in an action with `steps` or `combine: true` | P2-1 |
| S50 | time | golden `actiondef/joins-timed` | join before the written time and `until:` are read | P2-1 |
| S60 | path | golden `sched/pull-forward-fallback`; `G-API-ESTIMATES-LAYER` | return `OZNI_SCHED_OUT_OF_FUEL` on a failed backward pass, as at the range start | P2-2 |
| S9 | not applied | golden `actiondef/joins-not-marked`; `G-JR-SAME` (no output of `boil`, `season`, `cookRice`, `mix` changes) | join without `joins: true` | P2-1 |
| S10 | side effects | golden `linear/joins-used-again`; golden `state/dissolve-into` (the IR's amount is the sum) | skip `consume` of a joined food | P2-1 |
| S11 | path | golden `safety/joins-raw` | keep the joined food out of the leaves the safety check reads | P2-1 |
| S51 | path | golden `safety/joins-allergen` | drop the joined food's traits from the mixture | P2-1 |
| S12 | time | golden `sched/dissolve-step`; `G-SAMPLE-CHECK` (dishLunch's tasks) | give the step only the subject as input | P2-1 |
| S13 | documents | §5.2's render greps; `G-STD-PHRASES` | leave `{ $into }` out of the English phrase | P2-2 |
| S14 | path | `G-SAMPLE-CHECK` | leave one sample in the old form | P2-1 |
| S15 | path | `G-JR-EVAL` | measure plan 7 with the range start's build | P2-3, P5-2 |
| S16 | documents | `G-DOCS-EXAMPLES`; §5.2's grep; `G-DOCS-REFERENCE` | leave `reference/std.md` unregenerated | P2-2 |
| S17 | path | `G-API-EMIT-SAME`; `G-API-ESTIMATES-LAYER`; the goldens' runs with `--emit` and `--estimates off` | join only when the IR is emitted | P2-1 |
| S18 | normal | golden `safety/diner-allergy-kept` | mark only the `TYP013` of `core/src/defcheck.c` | P1-1 |
| S19 | path | golden `safety/diner-allergy-kept` (the options' `allow:`, the annotations) | fix the severity for flags only | P1-1 |
| S20 | path | golden `safety/diner-allergy-options-type` | mark by the field's name `allergies` | P1-1 |
| S61 | normal | golden `safety/diner-list-bad-item` | drop the list whole when an item is not a record, as at the range start | P5-1 |
| S61 | bounds | golden `config/options-sort-diner-items` (no `TYP030` beside the bad item) | compare the diners with the menu's people whatever the items | P5-1 |
| S62 | normal | golden `safety/diner-allergy-vague` | return before the place's type for `unstated` and `[any amount]`, as at the range start | P5-1 |
| S63 | path | golden `packages/dep-diner-allergy` (`named`, `single`, `unstated`, `vague`) | drop the list whole when an item is not a record | P5-1 |
| S52 | path | golden `packages/dep-diner-allergy` (`misnamed`, `bare`, `record`) | drop `fixed` from the `NAM013` of a field `Diner` has not | P5-1 |
| S18 | path | golden `safety/diner-allergy-kept` (`--format sarif` and `--format json`) | drop `fixed` from the `TYP013` of `AllergenKind` | P5-1 |
| S21 | not applied | golden `safety/diner-allergy-other-enum` | mark every `TYP013` of `check_value` | P1-1 |
| S22 | not applied | golden `linear/list-allow-double-use` | mark `LIN001` too | P1-1 |
| S23 | path | golden `safety/diner-allergy-kept` with `--estimates off` | set the mark in the estimates' stage | P1-1 |
| S52 | path | golden `packages/dep-diner-allergy` | mark only a project's own options | P1-1 |
| S53 | normal | golden `safety/diner-allergy-fields` | mark the `TYP013` of `AllergenKind` only | P1-1 |
| S58 | normal | golden `safety/diner-allergy-record` | check the fields of a `Construct` only, as at the range start | P1-1 |
| S59 | data | the output of `safety/allergen-kind-local-enum` | leave `AllergenKind` out of the reserved names | P1-1 |
| S24 | normal | golden `estimates/names-hidden`; the output of `estimates/package-visible` | keep `packaged_def` in `ozni_project_find` | P3-1 |
| S25 | normal | golden `estimates/names-hidden` | hide types only | P3-1 |
| S26 | path | golden `estimates/names-hidden` (`props` and a project's `waitLimit`) | resolve annotations through the package | P3-1 |
| S27 | path | the output of `argcheck/enum-other-enum` | look enum values up in the package | P3-1 |
| S28 | not applied | golden `estimates/names-in-section` | hide the package inside sections too | P3-1 |
| S29 | not applied | `ozen debug std-check`'s last line before and after | hide the package from its own modules | P3-1 |
| S30 | path | `G-JR-SAME` (no `EST014` or `ASM010` changes before Phase 4); `G-API-ESTIMATES-LAYER` | give the estimate stage the language's lookup | P3-1 |
| S31 | path | the output of `estimates/rise-not-heat` (`EST007` and the project's rise); golden `estimates/names-hidden` (`enum Hardness` gives `EST007`) | refuse a project's declaration of a package name | P3-1 |
| S32 | path | `G-API-ESTIMATES-LAYER` (the variants on `estimates/names-hidden`) | decide the place by what the package declares | P3-1 |
| S54 | path | golden `modules/estimates-import` | read an import's bindings before the place's check | P3-1 |
| S55 | path | golden `people/picks-estimates-name` | let `defined_anywhere` visit the package's modules (`pickable` is asked only after it, §3) | P3-1 |
| S56 | normal | `test-check-estimates-layer.sh` `no-names`; `G-API-ESTIMATES-LAYER` (with the fix of S54 undone, the variant `no-names` differs on `modules/estimates-import`) | leave `no-names` out of `api_estimates_layer`'s list | P3-1 |
| S33 | data | `test ! -e tests/cli/es-names-off.sh`; golden `estimates/names-hidden` | keep the CLI case | P3-1 |
| S34 | documents | `grep -c 'NAM001' reference/estimates.md` at least 1 more than at `START`; `G-DOCS-EXAMPLES` | leave `:91` saying the names pass with the estimates off | P3-2 |
| S34 | documents | `grep -c 'the language does not see' core/src/estimate_items.def` is 1; `grep -c 'primary sources and' estimates/README.md` is 1 | leave the description saying the language sees the name | P5-1 |
| S35 | normal | `test-stdcheck.sh` `sources-guide-ok`; `G-STD-SOURCES` | count a guide as provisional | P4-1 |
| S36 | not applied | `test-stdcheck.sh` `sources-guide-missing-field` | check the fields of `primary` only | P4-1 |
| S37 | not applied | `test-stdcheck.sh` `sources-guide-mismatch` | match the lower number only | P4-1 |
| S38 | bounds | `test-stdcheck.sh` `sources-unknown-kind`, `sources-fct-ok`, `sources-calculation-ok` | ignore an unknown kind, as at the range start | P4-1 |
| S66 | not applied | `test-stdcheck.sh` `sources-calculation-no-basis`, `sources-calculation-mismatch`, `sources-calculation-ok`; `test-rules-build.sh` `std-sources-calculation-only` | require no field of a calculation, as at the range start | P5-1 |
| S57 | not applied | `test-stdcheck.sh` `sources-guide-missing-field` (no `publisher`), `sources-guide-host` | check a guide's fields as a primary's only | P4-1 |
| S39 | documents | §5.2's grep | leave `docs/concept.md` §12.3 as it is | P4-1 |
| S40 | data | `G-JR-SEARCHED` (`0 unsearched`); `G-STD-SOURCES` (the English reasons) | add no search in the range (the three searches of 2026-12-15 at the range start cover the keys, and the goal counts only the entries the range adds) | P4-2 |
| S41 | data | `G-STD-SOURCES` (every `heatUp` provisional is covered by a search; every guide's value matches its quote) | cite `heatUp` to the guide | P4-2 |
| S42 | data | `G-JR-EST-VERSION`; `G-REPO-VERSION` | change a value and leave the version | P5-3 |
| S43 | path | `G-JR-SAME` at each gate | change a phrase of another action | every gate |
| S67 | bounds | `test-compare-outputs.sh` `changed-context-star-shadowed-stale`, `changed-context-star-path-shadowed-stale` | credit a run to all four keys, as at the range start | P5-1 |
| S44 | data | `G-JR-SURFACE` at each gate; `G-VOCAB-FROZEN` | touch `core/src/parse.c` | every gate |
| S45 | data | `G-JR-PUBLIC` at each gate | name `$EVAL`'s real path in P2-3's commit message | every gate |
| S46 | time | `G-JR-TIME` | build the range end with `-O0` | every gate |
| S47 | path | `G-JR-RELEASE`; `G-REPO-RELEASE-PUBLISHED` | tag before `scripts/bump-version.sh` | P5-4 |

The coverage check (after P0-1 and at P5-1; nothing and 0):

```bash
diff <(sed -n '/^## 4\./,/^## 5\./p' plans/ozen-judgment-repairs.md | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' plans/ozen-judgment-repairs.md | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)
sed -n '/^## 8\./,/^## 9\./p' plans/ozen-judgment-repairs.md | grep '^- ' | grep -vc 'Reason a command cannot decide:'
```

The independent audit of the draft (2026-12-15, a subagent that read §1, §3, §4, §8 and the lists, the core, the
scripts and the goldens, and ran probes on builds of the range start and of the package without its names) gave 28
findings (7 high, 11 medium, 10 low). All were taken:

- High: `G-JR-SOURCES` passed before any work, since the search log's entries of 2026-12-15 covered the keys (1):
  `G-JR-SEARCHED` counts the entries the range adds, S40. Imports of the package's modules decide errors (2): D10,
  S54. A diner's `picks` reaches the package through `pickable` (3): D10, S55. A dependency's options (4): D9, S52.
  `allergy:` and `allergies: milk` silence the same hole (5): D9, S53. `G-STD-SOURCES`'s pattern lives in
  `scripts/rules_build.py:150` (6): D12, §4.6, §7. No variant of the layer check removes the names (7): D10, S56.
- Medium: `AllergenKind` as a lang item and `core/src/lang_items.def` (8): D9, §4.6, `G-JR-SURFACE`. The lookups and
  `pr->values` (9): D10, §3.1, §4.6. `SAF002` of an options' `allow:` at the start of the file (10): S19. `@expect`,
  `warn:`, a group, an item's annotation, `--options FILE` (11): D9, S19, §5.2. The samples move with the std in
  P2-1 (12): §6. The version's goal at the release and by the definitions (13): `G-JR-EST-VERSION`, S42, P5-3. The
  line `sources=` (14): D14, R5. `calculation` and the primary of `docs/concept.md` (15): D12, S38. The reversed
  call (16): D6, S48. The joining after the comparisons by leaf index (17): D6, S50. The forms `joins` does not join
  (18): D6, S49.
- Low: `estimates/whole-at` keeps a one-food action (19): D7. `boil` separates its water (20): D6. `report_kept` at
  `:96` (21): D9, §3. §8's first and third items split from what a command decides (22): S57, §8. The commands of
  `G-JR-PUBLIC`, `G-JR-CI` and `G-JR-RELEASE` in a block, unescaped (23): §5. `separates` in S8, an allergen in S51
  (24). `Dissolve miso in step` (25): §5.2. A project's own source (26): D11, S31. The release's commit found by a
  command (27): `G-JR-RELEASE`. `scripts/ledger-functions.txt` (28): §4.6, §3.1.

The audit of P5-1 (2026-12-16, a subagent that read §1, §4, §8, the lists of §3, the goldens and cases, and ran
probes on the range end) gave 11 findings. Each was taken or answered:

- Fixed, test first: a list of diners with a bad item, and a diner without the list, lost every diner (high): D9,
  S61, S63. A diner's `allergies: [unstated]` and `[any amount]` were silent under a flag or in a dependency
  (medium): D9, S62, S63. `G-JR-SAME` credited a run to all four keys, so a `CONTEXT | *` line was never stale
  (medium): D3, S67; no line of §9 is stale under the new credit. A `calculation` passed with no field (medium): D12,
  S66; `fct` keeps `G-STD-STATIC`'s `fct-inline`. The description of `nominalCutSize` and the line of `sources.ozen`
  were stale (low): D10, S34.
- Pinned as they are: a dependency's `allergy:`, `allergies: wheat` and a diner without its type's name (S52); the
  SARIF and JSON of a kept allergy (S18); the reversed call with a whole food (S64, and §8).
- Answered without a fix: the join dropped foods beyond 32 (low). It cannot: an action takes at most 32 parameters,
  one the subject (`call_action` stops at `OZNI_LV_actionParams` with `MAC005`), so the bound is tied to that limit
  and `actiondef/joins-all-params` pins the most (D6, S65); a `MAC005` of `combineItems` at the join would have no
  input that reaches it, so `G-CORE-LIMIT-PAIRS` could not pair it, and `internal-actionParams-exact` and `-over` are
  the pair that holds. A diner in the default of a project's options type is not read (medium), as no default of
  such a type is: §8. The quote's numbers are matched without units or dates (low): §8.

---

## 6. Phases and tasks

Each phase gate runs `G-JR-PUSH`, `G-JR-SAME`, `G-JR-SURFACE`, `G-JR-TIME`, `G-JR-PUBLIC`,
`scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads `G-JR-CI` before the next phase. Reports name each platform:
"Linux: goals pass. macOS, iOS, Android, WebAssembly: in CI". A test's mutation check (§5.3, "Break it by") is part
of each task's done condition: the break makes the test fail and the undo makes it pass, recorded as a self-test
case or one line of the commit message. A task that changes outputs writes their `- Changed output:` lines in §9
before its phase gate; its red expected outputs, its green goldens and its code are separate commits, in that order,
and the green commit's SHA is a line of `scripts/red-first-exceptions.txt` (D1).

### Phase 0 — start

| ID | Task | Done when |
| --- | --- | --- |
| P0-1 | Commit this file and the overview item (``- `plans/ozen-judgment-repairs.md`: a dissolved soup's cuts, a diner's allergy, the estimates' names and sources, and the release 0.7.0 (plan 7); goals `G-JR-*`. In progress.``, generated files included); record the range start and the 11 not-run goals in §9; the confirmation of §3.1 for P0-1 | the range start equals `git rev-parse HEAD~1` at that commit; `grep -c 'ozen-judgment-repairs.md' .rulesync/rules/overview.md` is 1; `G-JR-LINT`; the two commands of §5.3 give nothing and 0 |
| P0-2 | Phase gate (push of the start) | `G-JR-CI` |

### Phase 1 — a diner's allergy

| ID | Task | Done when |
| --- | --- | --- |
| P1-1 | D9: the red goldens of §5.2, then the green ones, each in a commit; the lang items `AllergenKind` and `Diner`, and the mark `fixed` in `check_value` for the three diagnostics of D9; the line of the green commit; a sentence of `reference/language.md` (its rule that the `Hazard` and `Allergen` rules cannot be relaxed names a diner's allergies) and of `docs/concept.md`; the changed outputs (the new goldens and `safety/allergen-kind-local-enum`) in §9; the confirmation of §3.1 (S18–S23, S52, S53, S58, S59) | its goldens fail at the parent and pass; `G-CORE-GOLDEN`; `G-CORE-LANG-ITEMS`; `G-REPO-RED-FIRST`; `G-REPO-SEPARATION`; `G-DOCS-EXAMPLES`; `G-API-EMIT-SAME`; `G-API-ESTIMATES-LAYER`; `G-JR-SAME` with the lines of §9 |
| P1-2 | Phase gate | `G-JR-PUSH`, `G-JR-SAME`, `G-JR-SURFACE`, `G-JR-TIME`, `G-JR-PUBLIC`, `G-JR-CI` |

### Phase 2 — a dissolved soup

| ID | Task | Done when |
| --- | --- | --- |
| P2-1 | D6, D7: the red goldens and expected outputs of §5.2, then the green ones, each in a commit; then one commit of the implementation: in the core, a food parameter of an action with `joins: true` that `separates` and `absorbs` do not name joins the result last, after the subject's effect, time and wait (`core/src/sema.c`, `core/src/ledger.c`), the std's `dissolve` with `into:` and `form != pieces`, the seven samples and the four golden inputs of D7 in the new form (the samples and the std pass only together); the changed outputs in §9; the confirmation of §3.1 (S1–S12, S14, S17, S48–S51) | its goldens fail at the parent and pass; `G-CORE-GOLDEN`; `G-CORE-LEDGER`; `G-CORE-STATE`; `G-SAMPLE-CHECK`; `G-REPO-RED-FIRST`; `G-REPO-SEPARATION`; `G-API-EMIT-SAME`; `G-API-ESTIMATES-LAYER`; `G-JR-SAME` with the lines of §9 |
| P2-2 | D8: the words of `dissolve` in `phrases/`; `reference/language.md` (the row of `joins` in the fields' table, `:1433`, and an example), `reference/std.md` and `reference/ai-guide.md` regenerated; the changed rendered outputs in §9 (S13, S16) | `G-STD-PHRASES`; `G-DOCS-EXAMPLES`; `G-DOCS-REFERENCE`; §5.2's greps; `G-JR-SAME` with the lines of §9 |
| P2-3 | Phase gate, with the evaluation: `G-JR-EVAL`, its four pair lines and the plan 7 lines in §9 as `- Evaluation:` lines (S15) | `G-JR-PUSH`, `G-JR-SAME`, `G-JR-SURFACE`, `G-JR-TIME`, `G-JR-PUBLIC`, `G-JR-EVAL`, `G-JR-CI` |

### Phase 3 — the estimates' names

| ID | Task | Done when |
| --- | --- | --- |
| P3-1 | D10, D11: the case `no-names` of the layer check first, and the variant in `scripts/check-estimates-layer.py` and `scripts/rules_build.py`; the red goldens of §5.2 and the expected outputs of the four goldens of §3, then the green `estimates/names-in-section`; in the core, the package's names found only from the estimates' places (the lookups, the imports, the enum values, `defined_anywhere`, `pickable`), and the estimate stage's own lookup; `tests/cli/es-names-off.sh` removed (with its lines in `scripts/red-first-exceptions.txt` left, since they name commits); the changed outputs in §9; the confirmation of §3.1 (S24–S33, S54–S56) | its goldens and cases fail at the parent and pass; `G-CORE-GOLDEN`; `G-CLI-TESTS`; `G-API-ESTIMATES-LAYER`; `G-REPO-SELFTESTS`; `G-REPO-RED-FIRST`; `G-REPO-SEPARATION`; `ozen debug std-check` unchanged; `G-JR-SAME` with the lines of §9 |
| P3-2 | The documents of D10: `reference/estimates.md` (`:85`–`:94`, `:133`–`:138`), `estimates/README.md` (why `Hardness` stays) (S34) | S34's grep; `G-DOCS-EXAMPLES`; `G-DOCS-LINKS` |
| P3-3 | Phase gate | `G-JR-PUSH`, `G-JR-SAME`, `G-JR-SURFACE`, `G-JR-TIME`, `G-JR-PUBLIC`, `G-JR-CI` |

### Phase 4 — the estimates' sources

| ID | Task | Done when |
| --- | --- | --- |
| P4-1 | D12: the kinds `guide` and `calculation`, a guide's `publisher` and host, and `unknown kind:` in `tools/stdcheck/sources.py`, with its cases first; `SOURCES` and the pick of `scripts/rules_build.py` and the fake line of `scripts/test-rules-build.sh`; the criterion in `estimates/README.md`, `spec/README.md` and `docs/concept.md` §12.3 (S35–S39, S57) | its cases fail at the parent and pass; `G-STD-SOURCES`; `G-REPO-SELFTESTS`; `G-REPO-SELFTEST-COVERAGE`; §5.2's grep |
| P4-2 | D13, D14: the searches of the eight keys in D14's order, each a new entry of `spec/sources/search-log.yaml` with an English `reason`; each accepted guide a `source` of `estimates/sources.ozen` and the values that cite it; the confirmation of §3.1 (S40, S41) | `G-STD-SOURCES`; `G-JR-SEARCHED`; `G-DOCS-ENGLISH` |
| P4-3 | The outputs the changed values and citations move (an `EST013` range, an `ASM010` time, a schedule, the line `estimates version=… sources=…` and the JSON's `estimates.sources`), as lines of §9; when nothing changed, none (S43) | `G-JR-SAME` with the lines of §9; `G-CORE-GOLDEN`; `G-SAMPLE-CHECK` |
| P4-4 | Phase gate | `G-JR-PUSH`, `G-JR-SAME`, `G-JR-SURFACE`, `G-JR-TIME`, `G-JR-PUBLIC`, `G-JR-CI` |

### Phase 5 — the audit, the versions, the release and the end

| ID | Task | Done when |
| --- | --- | --- |
| P5-1 | Audit: a subagent reads §1, §4, §8, the lists of §3, the goldens and cases written, and lists claims and aspects missing from §5.3 and items of §8 a command could decide; each is added or answered at the end of §5.3, and a fault it finds is fixed with its test first | the two commands of §5.3 give nothing and 0; the goals of each fix |
| P5-2 | Last gate: the lines of plan 7 (the range end) in §9 by `G-JR-EVAL`; then, in this order, `G-JR-PUSH`, `G-JR-SAME`, `G-JR-SURFACE`, `G-JR-TIME`, `G-JR-PUBLIC`, `G-JR-EVAL`; push | the six goals; `G-JR-CI` |
| P5-3 | The estimates' version to `0.3.0` if a value changed (D2, D14), in one commit with `reference/estimates.md`'s two lines and `cli/README.md`'s bundle header (S42) | `G-JR-EST-VERSION`; `G-REPO-VERSION`; `G-DOCS-EXAMPLES` |
| P5-4 | The release: `scripts/bump-version.sh 0.7.0`, the commit `Release 0.7.0`, push, `G-JR-CI` on it; the tag `v0.7.0` at it, pushed; the `release.yml` run read (S47) | `G-JR-PUSH` before the tag; `G-JR-CI`; `G-JR-RELEASE`; the `release.yml` run of the tag succeeded (`gh run list --workflow release.yml --branch v0.7.0`) |
| P5-5 | The commit that records the end in §9, moves this file to a line of `plans/README.md` and removes the overview item; push (D16) | after it, `test ! -e plans/ozen-judgment-repairs.md`, `grep -c 'ozen-judgment-repairs' .rulesync/rules/overview.md` is 0, `grep -c 'ozen-judgment-repairs.md' plans/README.md` is 1, `grep -c 'G-JR-' ci/goals.tsv` is 0, `G-JR-PUBLIC`, and `G-JR-CI` |

---

## 7. Dependencies and files

| ID | Depends on | Files |
| --- | --- | --- |
| P0-1 | — | this file, `.rulesync/rules/overview.md`, the generated agent files |
| P0-2 | P0-1 | — (push) |
| P1-1 | P0-2 | `core/src/sema.c` (`check_value`), `core/src/lang_items.def`, `tests/golden/safety`, `tests/golden/packages/dep-diner-allergy`, `tests/golden/linear/list-allow-double-use.*`, `scripts/red-first-exceptions.txt`, `reference/language.md`, `docs/concept.md` (one sentence each), this file (§9; §3, D9, §4.2 and §5 for the facts found at the task) |
| P1-2 | P1-1 | — (push) |
| P2-1 | P1-2 | `core/src/sema.c` (the output of a call), `core/src/ledger.c`, `core/src/sema_int.h`, `scripts/ledger-functions.txt`, `reference/language.md` (the std's line in an example's output), `stdlib/prelude.ozen`, the seven samples, `tests/golden/state`, `tests/golden/result`, `tests/golden/actions`, `tests/golden/actiondef`, `tests/golden/linear`, `tests/golden/safety`, `tests/golden/sched`, `tests/golden/estimates/whole-at.*`, the six outputs of §3 that print the signature, `tests/golden/actiondef/duplicate.out` (the std's line of `mix`), `scripts/red-first-exceptions.txt`, this file (§9) |
| P2-2 | P2-1 | `core/src/sched.c` and `tests/golden/sched/pull-forward-fallback.*` (S60, §3), `phrases/en.ftl`, `phrases/ja.ftl`, `samples/T2/phrases/en.ftl` and `ja.ftl` (`name-topping`, §3), `reference/language.md`, `reference/std.md`, `reference/ai-guide.md`, this file (§9) |
| P2-3 | P2-2 | this file (§9); outside the repository, `$EVAL` (read only) |
| P3-1 | P2-3 | `core/src/resolve.c`, `core/src/resolve.h` or `core/src/sema_int.h`, `core/src/estimate.c`, `core/src/sema.c` (`ozni_sema_find`, `defined_anywhere`, `pickable`, `value_name`), `core/src/defcheck.c` (a section's annotations, D10), `scripts/check-estimates-layer.py`, `scripts/test-check-estimates-layer.sh`, `scripts/rules_build.py`, `scripts/test-rules-build.sh`, `tests/golden/estimates`, `tests/golden/modules/estimates-import`, `tests/golden/people/picks-estimates-name.*`, `tests/golden/argcheck/enum-other-enum.out`, `tests/cli/es-names-off.sh`, `scripts/red-first-exceptions.txt`, this file (§9) |
| P3-2 | P3-1 | `reference/estimates.md`, `estimates/README.md`, `docs/gates.md` (the variant `no-names` and the annotations a variant's comparison leaves out, added at P3-2) |
| P3-3 | P3-1, P3-2 | — (push) |
| P4-1 | P3-3 | `tools/stdcheck/sources.py`, `scripts/test-stdcheck.sh`, `scripts/rules_build.py` (`SOURCES`, the pick), `scripts/test-rules-build.sh`, `estimates/README.md`, `spec/README.md`, `docs/concept.md` (one paragraph each) |
| P4-2 | P4-1 | `spec/sources/search-log.yaml`, `estimates/sources.ozen`, `estimates/ingredients.ozen`, `estimates/prelude.ozen` |
| P4-3 | P4-2 | the expected outputs the values move (18 outputs of `tests/golden`, `samples/T4/expect.yaml`), this file (§9) |
| P4-4 | P4-3 | — (push) |
| P5-1 | P4-4 | this file; for its findings, the files of the part they concern |
| P5-2 | P5-1 | this file (§9) |
| P5-3 | P5-2 | `estimates/package.ozen`, `reference/estimates.md`, `cli/README.md` |
| P5-4 | P5-3 | `VERSION`, `stdlib/package.ozen`, `cli/README.md` (by `scripts/bump-version.sh`); the tag |
| P5-5 | P5-4 | this file, `plans/README.md`, `.rulesync/rules/overview.md`, the generated agent files |

Phase 1 and Phase 2 touch `core/src/sema.c` in different functions (`check_value` and the output of a call) and
could run beside each other, but Phase 2's comparison then lists Phase 1's goldens; they run in order (D4). P3-2 can
run beside P3-1 once P3-1's behaviour is fixed (its documents name only the rule). P3-1 and P4-1 both change
`scripts/rules_build.py` and `scripts/test-rules-build.sh` (different functions) and run in order. P4-2 runs after P4-1.

---

## 8. Handed to the user

- The words a cook reads for `dissolve`, in English and Japanese (D8; the render of `samples/T2`, rendered `Dissolve miso in water, dashi, tofu, wakame.` and `味噌を水、だし、豆腐、わかめに溶き入れる。`; a sentence naming the step, `in step 14`, needs a change of the renderer); that the diner's errors stay is pinned by `safety/diner-allergy-kept` — Reason a command cannot decide: whether a sentence reads well to a cook is a person's reading, which the goldens pin but do not judge.
- Whether to remove `enum Hardness` and `property nominalCutSize` from the package now that the language does not see them, with the codes that check `nominalCutSize` (`EST010`, `EST012`) — Reason a command cannot decide: a removal of a name and of two codes is the owner's choice of what the package keeps (§1, D10).
- Each guide accepted in P4-2 and each refused (§3.1, P4-2: NDSU Extension's guide accepted for the fried onion, with the provisional `heatUp` lowered to `0.1..10 s` so that its 5 minutes are not short; Oregon State's and New Mexico State's onion pages not used): whether the page is a cooking guide in D12's sense and one the owner trusts for a cooking time — Reason a command cannot decide: `G-STD-SOURCES` checks the fields, the host's suffix and the quote's numbers, not what kind of page a host serves.
- A default of a field typed `AllergenKind` in a project's `type` is not checked (§3, probe `p7now/ak`), and a name inside an estimates section that resolves to nothing is `NAM001` whatever the estimates' setting (§1): whether a later plan takes them — Reason a command cannot decide: both are choices of scope for the next plan.
- A diner written in the default of a project's options type (`type HomeOptions : Options { diners: [Diner] = [Diner { allergies: [milk] }] }`) is not read, as no default of a project's options type is: an options block of that type that leaves out `cleanup:` takes no `cleanup` from the type's default (the probe of P5-1 gives no `TYP018`, which the same value written in the block gives), and `ozni_sema_options_field` reads the defaults of the std's `Options` only; whether a later plan reads them, the diners first — Reason a command cannot decide: which defaults an options type gives is a choice of the language's design, beyond the repairs of this plan.
- The quote's numbers are matched without their units or dates (`quote_numbers` of `tools/stdcheck/sources.py` reads the numbers alone), so a quote that says `2 hours` matches a value of `2 min`, and a year in the quote can match a value; whether the checker reads units — Reason a command cannot decide: which forms a quote may write (`5 - 7 minutes`, `1 1/2 hours`, `2 h`) and how each maps to a value is a rule a person sets with the sources in hand.
- Whether the std's `dissolve` refuses a mixture as its subject: `simmered |> dissolve(into: miso)` with an uncut tofu passes and gives the tofu `form: dissolved` (S64, pinned by `state/dissolve-requirement`) — Reason a command cannot decide: such a requirement would also refuse dissolving a ready mixture (a roux of several foods into a stew), a choice of what the std's action means.
- The judging sheet of the plain table at the range end (`$EVAL/eval.sh --sheet HEAD`), as plan 6 handed on — Reason a command cannot decide: whether a rewrite is a plausible mistake is a person's judgement.

---

## 9. Record

Only five kinds of line: the range start, the phase gates, the changed outputs (`- Changed output: PATH | CONTEXT |
REASON`, as plan 6's, written by the task that changes them), the evaluation's lines and the end. Facts found while
working change §3, §4 and §5 directly.

- Range start: 3af14e6bec67f5dc4bdc457b7101f70e3b652355
- Not run on this machine (`G-JR-PUSH`), the 11 goals of CI-only tools:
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
- Phase gate P0: push `c47427e4` (the start); ci.yml run 49568017995 and agents.yml run 49568017835 succeeded.
- Phase gate P1: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-JR-SAME` `compare: 2459 contexts, 77125 runs, 0 differ, 1101 allowed, 0 stale`; `G-JR-SURFACE` `surface: 0 0`; `G-JR-TIME` `time: ok`; `G-JR-PUBLIC` `public: 0 0`; push `619fdc60`; ci.yml run 49586320409 and agents.yml run 49586320464 succeeded.
- Phase gate P2: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-JR-SAME` `compare: 2474 contexts, 77714 runs, 0 differ, 14570 allowed, 0 stale`; `G-JR-SURFACE` `surface: 0 0`; `G-JR-TIME` `time: ok`; `G-JR-PUBLIC` `public: 0 0`; `G-JR-EVAL` `eval-pairs: ok` (declared 483, 12 caught, 12 now errors, 0 lost); push `d97ce187`; ci.yml run 49608168949 and agents.yml run 49608169242 succeeded.
- Phase gate P3: `push-local: 52 goals, 52 passed, 0 failed, 11 not run` (after `a867839b`, which calls the two finds of a declaration directly: choosing them by address read the global offset table, which `G-CORE-PURE` refused); `G-JR-SAME` `compare: 2483 contexts, 77907 runs, 0 differ, 14837 allowed, 0 stale`; `G-JR-SURFACE` `surface: 0 0`; `G-JR-TIME` `time: ok`; `G-JR-PUBLIC` `public: 0 0`; push `a867839b`; ci.yml run 49628274044 and agents.yml run 49628274001 succeeded.
- Phase gate P4: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-JR-SAME` `compare: 2483 contexts, 77907 runs, 0 differ, 15242 allowed, 0 stale`; `G-JR-SURFACE` `surface: 0 0`; `G-JR-TIME` `time: ok`; `G-JR-SEARCHED` `searched: 8 keys, 0 unsearched`; `G-JR-PUBLIC` `public: 0 0`; push `8edff77a`; ci.yml run 49635713323 and agents.yml run 49635712869 succeeded.
- Phase gate P5-2 (the last gate, after the audit's repairs of P5-1): `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-JR-SAME` `compare: 2505 contexts, 78740 runs, 0 differ, 15991 allowed, 0 stale`; `G-JR-SURFACE` `surface: 0 0`; `G-JR-TIME` `time: ok`; `G-JR-SEARCHED` `searched: 8 keys, 0 unsearched`; `G-JR-PUBLIC` `public: 0 0`; `G-JR-EVAL` `eval-pairs: ok` (declared 483, 12 caught, 12 now errors, 0 lost); push `dac8f761`; ci.yml run 49653322111 and agents.yml run 49653322130 succeeded.
- Release (P5-3, P5-4): the estimates' version `0.3.0` (`bdeb1964`, `est-version: ok`); `Release 0.7.0` `e2cc5746`, ci.yml run 49662007878 succeeded; the tag `v0.7.0`, ci.yml run 49665525641 and release.yml run 49665525776 succeeded; the release was published on 2026-12-15 at 23:31 UTC with 4 assets.
- End (2026-12-16): `dissolve(x, into:)` joins a soup's foods and keeps their cuts, so the 12 declared rewrites that plan 2 had lost are errors again (declared 483, 12 caught, 0 lost); the scheduler keeps the forward schedule when the backward pass cannot place a step; a diner's `allergies` keep their severity, and a bad item, a single value, `unstated` or a vague amount no longer drops the diners that are written well; the estimates' names are seen only in the estimates' places (`NAM001` elsewhere, `NAM007` for an import); the sources take the kinds `guide` and `calculation` (with a checked `basis`), the fried onion's softening comes from a guide and its heating through starts at 0.1 s; `compare-outputs.py` credits a changed output to the one most specific line that allows it, so a shadowed line is stale; v0.7.0 with the estimates 0.3.0.
- Evaluation: plan7 0e602c99 | plain | 505 | 86 | 91 | 16 | 18 | 0 | 5 | - | 89 | 11 | 189 | 0 | 51
- Evaluation: plan7 0e602c99 | off | 505 | 86 | 91 | 16 | 18 | 0 | 5 | - | 89 | 4 | 196 | 0 | -
- Evaluation: plan7 0e602c99 | declared | 505 | 86 | 91 | 16 | 18 | 0 | 5 | 122 | 13 | 1 | 153 | 0 | -
- Evaluation: plan7 0e602c99 | amounts | 248 | 0 | 0 | 0 | 0 | 0 | 0 | - | 11 | 0 | 237 | 0 | -
- Evaluation check: plan7 0e602c99 | plain | folders with errors before any rewrite: T4 (2 errors)
- Evaluation check: plan7 0e602c99 | plain | files no entry reaches: none
- Evaluation check: plan7 0e602c99 | declared | recipes declared: 32; not declared: none
- Evaluation check: plan7 0e602c99 | declared | before the rewrites: dishLunch: the declarations change the diagnostics: added nothing; removed info TYP041 ["misoSoup", "Miso", "5..6 %", "5.146..6.25 %", "possible"]
- Evaluation layer: plan7 0e602c99 | 622 mutants, 0 changed by the estimates
- Changed output: <global> | debug.embedded-estimates | the package prints the new source `ndsuPreparingFruitsVegetables`, the fried onion's `soften: 5..7 min` cited to it and its provisional `heatUp: 0.1..10 s` (D13, D14, S41)
- Changed output: samples/T4 --entry karubiDon | * | the dinner's fried onion, fried `300 s`, is no longer `EST013` (was `308..738 s`; now `300..448 s`), so the warning and the estimates' line `sources=provisional` go: the fried onion's `soften` is `5..7 min` cited to NDSU Extension's guide (was `295..710 s`) and its provisional `heatUp` `0.1..10 s` (was `5..10 s`) (D13, D14, S41)
- Changed output: samples/T4 --entry rawKarubi | * | the build of the entry `karubiDon` beside it loses the fried onion's `EST013` (was `308..738 s`): the fried onion's `soften` is `5..7 min` cited to NDSU Extension's guide (was `295..710 s`) and its provisional `heatUp` `0.1..10 s` (was `5..10 s`) (D13, D14, S41)
- Changed output: samples/T4 --kitchen home --entry karubiDon | * | the dinner's fried onion, fried `300 s`, is no longer `EST013` (was `308..738 s`; now `300..448 s`), so the warning and the estimates' line `sources=provisional` go: the fried onion's `soften` is `5..7 min` cited to NDSU Extension's guide (was `295..710 s`) and its provisional `heatUp` `0.1..10 s` (was `5..10 s`) (D13, D14, S41)
- Changed output: tests/golden/cue/fragrant.ozen | * | the range of the fried onion's `EST013` moves to `300..425 s` (was `297..715 s`); the estimates' line `sources=` and the JSON's `estimates.sources` name `ndsuPreparingFruitsVegetables`: the fried onion's `soften` is `5..7 min` cited to NDSU Extension's guide (was `295..710 s`) and its provisional `heatUp` `0.1..10 s` (was `5..10 s`) (D13, D14, S41)
- Changed output: tests/golden/cue/json.ozen | * | the range of the whole fried onion's `EST013` moves to `340..7532 s` (was `2295..7822 s`); the estimates' line `sources=` and the JSON's `estimates.sources` name `ndsuPreparingFruitsVegetables`: the fried onion's `soften` is `5..7 min` cited to NDSU Extension's guide (was `295..710 s`) and its provisional `heatUp` `0.1..10 s` (was `5..10 s`) (D13, D14, S41)
- Changed output: tests/golden/estimates/line-unsourced.ozen | * | the range of the fried onion's `EST013` moves to `300..425 s` (was `297..715 s`); the estimates' line `sources=` and the JSON's `estimates.sources` name `ndsuPreparingFruitsVegetables`: the fried onion's `soften` is `5..7 min` cited to NDSU Extension's guide (was `295..710 s`) and its provisional `heatUp` `0.1..10 s` (was `5..10 s`) (D13, D14, S41)
- Changed output: tests/golden/estimates/liquid-dry.ozen | * | the range of the fried onion's `EST013` moves to `300..425 s` (was `297..715 s`); the estimates' line `sources=` and the JSON's `estimates.sources` name `ndsuPreparingFruitsVegetables`: the fried onion's `soften` is `5..7 min` cited to NDSU Extension's guide (was `295..710 s`) and its provisional `heatUp` `0.1..10 s` (was `5..10 s`) (D13, D14, S41)
- Changed output: tests/golden/estimates/rise-fry.ozen | * | the fried onion's `ASM010` moves to `336..466 s` (was `336..756 s`) and the critical path to `766 s` (was `1056 s`); the estimates' line `sources=` and the JSON's `estimates.sources` name `ndsuPreparingFruitsVegetables`: the fried onion's `soften` is `5..7 min` cited to NDSU Extension's guide (was `295..710 s`) and its provisional `heatUp` `0.1..10 s` (was `5..10 s`) (D13, D14, S41)
- Changed output: tests/golden/estimates/written-until.ozen | * | the range of the fried onion's `EST013` moves to `301..532 s` (was `350..822 s`); the estimates' line `sources=` and the JSON's `estimates.sources` name `ndsuPreparingFruitsVegetables`: the fried onion's `soften` is `5..7 min` cited to NDSU Extension's guide (was `295..710 s`) and its provisional `heatUp` `0.1..10 s` (was `5..10 s`) (D13, D14, S41)
- Changed output: tests/golden/names/arity-duplicate.ozen | * | the range of the whole fried onion's `EST013` moves to `340..7532 s` (was `2295..7822 s`); the estimates' line `sources=` and the JSON's `estimates.sources` name `ndsuPreparingFruitsVegetables`: the fried onion's `soften` is `5..7 min` cited to NDSU Extension's guide (was `295..710 s`) and its provisional `heatUp` `0.1..10 s` (was `5..10 s`) (D13, D14, S41)
- Changed output: tests/golden/names/arity-unknown.ozen | * | the range of the whole fried onion's `EST013` moves to `340..7532 s` (was `2295..7822 s`); the estimates' line `sources=` and the JSON's `estimates.sources` name `ndsuPreparingFruitsVegetables`: the fried onion's `soften` is `5..7 min` cited to NDSU Extension's guide (was `295..710 s`) and its provisional `heatUp` `0.1..10 s` (was `5..10 s`) (D13, D14, S41)
- Changed output: tests/golden/names/unit-recipe-name.ozen | * | the range of the whole fried onion's `EST013` moves to `340..7532 s` (was `2295..7822 s`); the estimates' line `sources=` and the JSON's `estimates.sources` name `ndsuPreparingFruitsVegetables`: the fried onion's `soften` is `5..7 min` cited to NDSU Extension's guide (was `295..710 s`) and its provisional `heatUp` `0.1..10 s` (was `5..10 s`) (D13, D14, S41)
- Changed output: tests/golden/record/origin-duration.ozen | * | the fried onion's `EST013` and `ASM010` move to `300..430 s` (was `300..720 s`); the estimates' line `sources=` and the JSON's `estimates.sources` name `ndsuPreparingFruitsVegetables`: the fried onion's `soften` is `5..7 min` cited to NDSU Extension's guide (was `295..710 s`) and its provisional `heatUp` `0.1..10 s` (was `5..10 s`) (D13, D14, S41)
- Changed output: tests/golden/record/schedule-estimate.ozen | * | the fried onion's `ASM010` moves to `300..430 s` (was `300..720 s`) and the critical path to `730 s` (was `1020 s`); the estimates' line `sources=` and the JSON's `estimates.sources` name `ndsuPreparingFruitsVegetables`: the fried onion's `soften` is `5..7 min` cited to NDSU Extension's guide (was `295..710 s`) and its provisional `heatUp` `0.1..10 s` (was `5..10 s`) (D13, D14, S41)
- Changed output: tests/golden/record/vague-argument-off.ozen | * | the range of the fried onion's `EST013` moves to `300..430 s` (was `300..720 s`); the estimates' line `sources=` and the JSON's `estimates.sources` name `ndsuPreparingFruitsVegetables`: the fried onion's `soften` is `5..7 min` cited to NDSU Extension's guide (was `295..710 s`) and its provisional `heatUp` `0.1..10 s` (was `5..10 s`) (D13, D14, S41)
- Changed output: tests/golden/record/vague-argument.ozen | * | the range of the fried onion's `EST013` moves to `300..430 s` (was `300..720 s`); the estimates' line `sources=` and the JSON's `estimates.sources` name `ndsuPreparingFruitsVegetables`: the fried onion's `soften` is `5..7 min` cited to NDSU Extension's guide (was `295..710 s`) and its provisional `heatUp` `0.1..10 s` (was `5..10 s`) (D13, D14, S41)
- Changed output: tests/golden/silent/mixture-effects.ozen | * | the range of the whole fried onion's `EST013` moves to `340..7532 s` (was `2295..7822 s`); the estimates' line `sources=` and the JSON's `estimates.sources` name `ndsuPreparingFruitsVegetables`: the fried onion's `soften` is `5..7 min` cited to NDSU Extension's guide (was `295..710 s`) and its provisional `heatUp` `0.1..10 s` (was `5..10 s`) (D13, D14, S41)
- Evaluation pairs: plan6 -> plan7 | plain | 483 | 3 | 0 | 0
- Evaluation pairs: plan6 -> plan7 | off | 483 | 0 | 0 | 0
- Evaluation pairs: plan6 -> plan7 | declared | 483 | 12 | 12 | 0
- Evaluation pairs: plan6 -> plan7 | amounts | 248 | 0 | 0 | 0
- Changed output: tests/golden/safety/allergen-kind-local-enum.ozen --options wheatFree | * | a program's `enum AllergenKind` is `NAM024 reservedName` (an error) in place of `NAM006 localOverride`, since `AllergenKind` is a lang item; `Allergen<wheet>` is still `TYP013` against the std's enum (D9, S59)
- Changed output: tests/golden/safety/diner-allergy-kept --options today --allow axisValue main.ozen | * | new golden: under `--allow axisValue`, also with the estimates off, a diner's `allergies: [wheet]` stays `TYP013 ["AllergenKind", "wheet"]`, an error, with `SAF002 fixedSeverity` for the one that tries (D9, S18, S19, S23)
- Changed output: tests/golden/safety/diner-allergy-kept --options today --warn axisValue main.ozen | * | new golden: under `--warn axisValue`, a diner's `allergies: [wheet]` stays `TYP013 ["AllergenKind", "wheet"]`, an error, with `SAF002 fixedSeverity` for the one that tries (D9, S18, S19, S23)
- Changed output: tests/golden/safety/diner-allergy-kept --options today --allow TYP main.ozen | * | new golden: under the category `--allow TYP`, a diner's `allergies: [wheet]` stays `TYP013 ["AllergenKind", "wheet"]`, an error, with `SAF002 fixedSeverity` for the one that tries (D9, S18, S19, S23)
- Changed output: tests/golden/safety/diner-allergy-kept --options today --allow hush main.ozen | * | new golden: under a project's group `property hush = diagnostics(axisValue)` with `--allow hush`, a diner's `allergies: [wheet]` stays `TYP013 ["AllergenKind", "wheet"]`, an error, with `SAF002 fixedSeverity` for the one that tries (D9, S18, S19, S23)
- Changed output: tests/golden/safety/diner-allergy-kept --options laxAllow main.ozen | * | new golden: under an options' `allow: [axisValue]`, a diner's `allergies: [wheet]` stays `TYP013 ["AllergenKind", "wheet"]`, an error, with `SAF002 fixedSeverity` for the one that tries (D9, S18, S19, S23)
- Changed output: tests/golden/safety/diner-allergy-kept --options laxWarn main.ozen | * | new golden: under an options' `warn: [axisValue]`, a diner's `allergies: [wheet]` stays `TYP013 ["AllergenKind", "wheet"]`, an error, with `SAF002 fixedSeverity` for the one that tries (D9, S18, S19, S23)
- Changed output: tests/golden/safety/diner-allergy-kept --options blockAllow main.ozen | * | new golden: under `@allow(axisValue)` on the options block, a diner's `allergies: [wheet]` stays `TYP013 ["AllergenKind", "wheet"]`, an error, with `SAF002 fixedSeverity` for the one that tries (D9, S18, S19, S23)
- Changed output: tests/golden/safety/diner-allergy-kept --options blockWarn main.ozen | * | new golden: under `@warn(axisValue)` on the options block, a diner's `allergies: [wheet]` stays `TYP013 ["AllergenKind", "wheet"]`, an error, with `SAF002 fixedSeverity` for the one that tries (D9, S18, S19, S23)
- Changed output: tests/golden/safety/diner-allergy-kept --options blockExpect main.ozen | * | new golden: under `@expect(axisValue)` on the options block, a diner's `allergies: [wheet]` stays `TYP013 ["AllergenKind", "wheet"]`, an error, with `SAF002 fixedSeverity` for the one that tries (D9, S18, S19, S23)
- Changed output: tests/golden/safety/diner-allergy-kept --options fieldAllow main.ozen | * | new golden: under `@allow(axisValue)` on the field `diners`, a diner's `allergies: [wheet]` stays `TYP013 ["AllergenKind", "wheet"]`, an error, with `SAF002 fixedSeverity` for the one that tries (D9, S18, S19, S23)
- Changed output: tests/golden/safety/diner-allergy-kept --options fieldWarn main.ozen | * | new golden: under `@warn(axisValue)` on the field `diners`, a diner's `allergies: [wheet]` stays `TYP013 ["AllergenKind", "wheet"]`, an error, with `SAF002 fixedSeverity` for the one that tries (D9, S18, S19, S23)
- Changed output: tests/golden/safety/diner-allergy-kept --options fieldExpect main.ozen | * | new golden: under `@expect(axisValue)` on the field `diners`, a diner's `allergies: [wheet]` stays `TYP013 ["AllergenKind", "wheet"]`, an error, with `SAF002 fixedSeverity` for the one that tries (D9, S18, S19, S23)
- Changed output: tests/golden/safety/diner-allergy-kept --options itemAllow main.ozen | * | new golden: under `@allow(axisValue)` on one item of `diners`, a diner's `allergies: [wheet]` stays `TYP013 ["AllergenKind", "wheet"]`, an error, with `SAF002 fixedSeverity` for the one that tries (D9, S18, S19, S23)
- Changed output: tests/golden/safety/diner-allergy-kept --options itemWarn main.ozen | * | new golden: under `@warn(axisValue)` on one item of `diners`, a diner's `allergies: [wheet]` stays `TYP013 ["AllergenKind", "wheet"]`, an error, with `SAF002 fixedSeverity` for the one that tries (D9, S18, S19, S23)
- Changed output: tests/golden/safety/diner-allergy-kept --options itemExpect main.ozen | * | new golden: under `@expect(axisValue)` on one item of `diners`, a diner's `allergies: [wheet]` stays `TYP013 ["AllergenKind", "wheet"]`, an error, with `SAF002 fixedSeverity` for the one that tries (D9, S18, S19, S23)
- Changed output: tests/golden/safety/diner-allergy-kept --options lax.ozen main.ozen | * | new golden: under an options file whose block has `allow: [axisValue]`, also with the estimates off, a diner's `allergies: [wheet]` stays `TYP013 ["AllergenKind", "wheet"]`, an error, with `SAF002 fixedSeverity` for the one that tries (D9, S18, S19, S23)
- Changed output: tests/golden/safety/diner-allergy-fields.ozen --options misnamed --allow unknownArgument | * | new golden: under `--allow unknownArgument`, `Diner { allergy: [milk] }` stays `NAM013 ["Diner", "allergy"]`, an error, with `SAF002`; the range start hid it and served milk to the diner (D9, S53)
- Changed output: tests/golden/safety/diner-allergy-fields.ozen --options misnamed --allow NAM | * | new golden: under `--allow NAM`, `Diner { allergy: [milk] }` stays `NAM013 ["Diner", "allergy"]`, an error, with `SAF002`; the range start hid it and served milk to the diner (D9, S53)
- Changed output: tests/golden/safety/diner-allergy-fields.ozen --options bare --allow type | * | new golden: under `--allow type`, also with the estimates off, `Diner { allergies: milk }` stays `TYP015 ["List", "Value"]`, an error, with `SAF002`; the range start hid it and served milk to the diner (D9, S53)
- Changed output: tests/golden/safety/diner-allergy-fields.ozen --options bare --allow TYP | * | new golden: under `--allow TYP`, `Diner { allergies: milk }` stays `TYP015 ["List", "Value"]`, an error, with `SAF002`; the range start hid it and served milk to the diner (D9, S53)
- Changed output: tests/golden/safety/diner-allergy-options-type.ozen --options today --allow axisValue | * | new golden: a project's options fields `guests: [mlk]` (`[AllergenKind]`) and `host: eg` (`AllergenKind?`) stay `TYP013` under `--allow axisValue`, also with the estimates off, with `SAF002` (D9, S20, S23)
- Changed output: tests/golden/safety/diner-allergy-options-type.ozen --options flat --allow axisValue --allow type | * | new golden: `guests: milk` where `[AllergenKind]` is wanted stays `TYP015` under `--allow type`, with `SAF002` (D9, S20)
- Changed output: tests/golden/safety/diner-allergy-record.ozen --options typo | * | new golden: a diner written `{ allergies: [mlk] }` without `Diner` is `TYP013 ["AllergenKind", "mlk"]`, also with the estimates off, where the range start gave nothing (D9, S58)
- Changed output: tests/golden/safety/diner-allergy-record.ozen --options typo --allow axisValue | * | new golden: the record's `TYP013` stays an error under `--allow axisValue`, with `SAF002` (D9, S58)
- Changed output: tests/golden/safety/diner-allergy-record.ozen --options misnamed --allow unknownArgument | * | new golden: `{ allergy: [milk] }` is `NAM013 ["Diner", "allergy"]` and stays an error under `--allow unknownArgument`, with `SAF002` (D9, S58)
- Changed output: tests/golden/packages/dep-diner-allergy --options misspelt | * | new golden: a dependency's options selected by `--options`, with a diner's `allergies: [wheet]`, show its `TYP013` to the project, also with the estimates off, where the range start gave nothing (D9, S52)
- Changed output: tests/golden/packages/dep-diner-allergy --options misspelt --allow axisValue | * | new golden: the dependency's `TYP013` stays an error under `--allow axisValue`, with `SAF002` (D9, S52)
- Changed output: * | check.emit-definitions | the std's `dissolve` takes `into: Food`, refuses a cut subject (`form != pieces`) and has `joins: true`, so every output that prints the std's definitions or signatures prints the new one (D6, S1)
- Changed output: * | check.emit-signatures | the std's `dissolve` takes `into: Food`, refuses a cut subject (`form != pieces`) and has `joins: true`, so every output that prints the std's definitions or signatures prints the new one (D6, S1)
- Changed output: * | check.emit-all | the std's `dissolve` takes `into: Food`, refuses a cut subject (`form != pieces`) and has `joins: true`, so every output that prints the std's definitions or signatures prints the new one (D6, S1)
- Changed output: * | check.mask-bindings | the std's `dissolve` takes `into: Food`, refuses a cut subject (`form != pieces`) and has `joins: true`, so every output that prints the std's definitions or signatures prints the new one (D6, S1)
- Changed output: * | check.mask-bindings-types | the std's `dissolve` takes `into: Food`, refuses a cut subject (`form != pieces`) and has `joins: true`, so every output that prints the std's definitions or signatures prints the new one (D6, S1)
- Changed output: * | check.mask-golden-json | the std's `dissolve` takes `into: Food`, refuses a cut subject (`form != pieces`) and has `joins: true`, so every output that prints the std's definitions or signatures prints the new one (D6, S1)
- Changed output: * | debug.definitions | the std's `dissolve` takes `into: Food`, refuses a cut subject (`form != pieces`) and has `joins: true`, so every output that prints the std's definitions or signatures prints the new one (D6, S1)
- Changed output: * | render | the std's `dissolve` takes `into: Food`, refuses a cut subject (`form != pieces`) and has `joins: true`, so every output that prints the std's definitions or signatures prints the new one (D6, S1)
- Changed output: * | debug.embedded-std | the std's `dissolve` takes `into: Food`, refuses a cut subject (`form != pieces`) and has `joins: true`, so every output that prints the std's definitions or signatures prints the new one (D6, S1)
- Changed output: tests/golden/actiondef/duplicate.ozen | * | the std's `mix` is one line later (`joins: true` added to `dissolve`), so `TYP039`'s related span names line 791 (D6)
- Changed output: tests/golden/actiondef/joins-second-food.ozen | * | new golden: a project's two-food action with `joins: true` returns the mixture of the second food and the subject; a food that `absorbs` names is held and one that `separates` names ends (D6, S7, S8)
- Changed output: tests/golden/actiondef/joins-timed.ozen | * | new golden: a project's joining action reads its written time (`EST013`), `until:` (`ASM010`) and wait (`EST014`) from the subject alone, as the same call without the joined food (D6, S50)
- Changed output: tests/golden/actiondef/signature-until.ozen | * | prints the std's signature of `dissolve` (D6, S1)
- Changed output: tests/golden/actions/dissolve-one-food.ozen | * | new golden: `dissolve([boiled, miso])` and `miso |> dissolve` are `NAM012 arity ["dissolve", "into"]` (D6, S6)
- Changed output: tests/golden/api/local-not-listed.ozen | * | prints the std's signature of `dissolve` (D6, S1)
- Changed output: tests/golden/api/signatures-json.ozen | * | prints the std's signature of `dissolve` (D6, S1)
- Changed output: tests/golden/defs/value-slots.ozen | * | prints the std's signature of `dissolve` (D6, S1)
- Changed output: tests/golden/dish/definitions.ozen | * | prints the std's signature of `dissolve` (D6, S1)
- Changed output: tests/golden/estimates/definitions-section.ozen | * | prints the std's signature of `dissolve` (D6, S1)
- Changed output: tests/golden/estimates/whole-at.ozen | * | the input declares its own one-food `action melt(x: Food) -> x<form: dissolved>` and writes `taro |> melt`, so its lines move by four and its estimate reads a dissolved taro alone, as before (D7)
- Changed output: tests/golden/linear/joins-used-again.ozen | * | new golden: a food joined by `dissolve` and used again is `LIN001` (D6, S10)
- Changed output: tests/golden/linear/unused-expr.ozen | * | the input writes `dissolve(miso, into: boiled)`; its unused result is the mixture of the water and the miso (D7)
- Changed output: tests/golden/result/dissolve-declared.ozen | * | new golden: T2's soup declared with the computed type passes, and gives `TYP026` when its cut is removed and when its size changes, with the estimates on and off (D6, S5)
- Changed output: tests/golden/safety/joins-allergen.ozen --options today | * | new golden: a milk joined by `dissolve` and served to a diner allergic to milk is `SAF004`, and the mixture carries `Allergen<milk>` (D6, S51)
- Changed output: tests/golden/safety/joins-raw.ozen | * | new golden: a raw pork joined by `dissolve` and served is `SAF001` (D6, S11)
- Changed output: tests/golden/sched/dissolve-step.ozen | * | new golden: the step of `dissolve` has both foods as inputs and is scheduled after both (D6, S12)
- Changed output: tests/golden/state/axes-reached.ozen | * | the input writes `miso / 2 |> dissolve(into: water)` with a `water: 300 ml` added; the step joins the water (D7)
- Changed output: tests/golden/state/dissolve-into.ozen | * | new golden: T2's soup computes `Mixture<…, contains Tofu<doneness: done, form: pieces(dice, 15 mm)>, …, contains Miso<form: dissolved>>`, the soup's leaves first and the miso last, the amount the sum, with the estimates on and off (D6, S2, S3, S10, S17)
- Changed output: tests/golden/state/dissolve-requirement.ozen | * | new golden: an egg in its shell as `into` passes, as the subject is `TYP006`, and the reversed call `simmered |> dissolve(into: miso)` is `TYP006` (D6, S4, S48)
- Changed output: tests/golden/state/dissolve-requirement.ozen --entry reversedWhole | * | new golden run: the reversed call with an uncut tofu passes and its IR gives the tofu `form: dissolved` (D6 widened at P5-1, S64)
- Changed output: tests/golden/state/identity-effects.ozen | * | the input writes `miso |> dissolve(into: water)` with a `water: 300 ml` added; the step joins the water and the lines below move by three (D7)
- Changed output: samples/T1 --kitchen home --entry buriDinner | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/T1 | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/T1/araNi.ozen | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/T2 --kitchen home --options family --entry dinner | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/T2 --kitchen home --options mixedUp --entry dinner | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/T2 | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/T2/misoSoup.ozen | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/T3a --kitchen noCooker --entry curryRice | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/T3a --kitchen noCooker --entry dinner | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/T3a/misoSoup.ozen | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/T3b --kitchen withDishwasher --entry curryRice --cleanup afterMeal | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/T3b --kitchen withDishwasher --entry dinner --cleanup afterMeal | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/T3b --kitchen withDishwasher --cleanup afterMeal --entry dinner | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/T3b/misoSoup.ozen | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/dishLunch --kitchen home --entry lunch | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/dishLunch --kitchen home --entry lunch --strict | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/dishLunch | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/dishLunch/misoSoup.ozen | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/menuC --kitchen home --entry dinner | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/menuC --kitchen home --cooks 2 --entry dinner | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/menuC | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/menuC/misoSoup.ozen | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/menuD --kitchen home --options family --entry dinner | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/menuD --kitchen home --entry dinner | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/menuD | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: samples/menuD/curry.ozen | * | the sample writes `X |> dissolve(into: simmered)` (D7, S14): the dissolved food is a step input of its own, the soup keeps its other foods' states (a cut tofu, onion or carrot keeps its cut), the step's span and `ASM007`'s span cover the new call, and the schedule, IR, steps, bundle, build and AST follow; the rendered step names the food it dissolves into (`Dissolve miso in water, dashi, tofu, wakame.`, `味噌を水、だし、豆腐、わかめに溶き入れる。`, D8, S13), and T2's `topping` waits long enough for `SCH008` and has its name in the sample's phrases
- Changed output: tests/golden/sched/pull-forward-fallback.ozen --kitchen home --options family --entry dinner | * | new golden: T2's dinner whose backward pass of `pull_forward` cannot place a step keeps its forward schedule, where the range start printed none (D6 widened at P2-2, S60)

- Changed output: tests/golden/argcheck/enum-other-enum.ozen | * | `fry(pork, 3 min, heat: hard)` is `NAM001 ["hard"]` in place of `TYP013 ["Heat", "hard"]`: the values of the package's `Hardness` are no values of the language outside the estimates' places (D10, S27)
- Changed output: tests/golden/estimates/nominal-name.ozen | * | a project's `property mine = nominalCutSize` is `NAM001 ["nominalCutSize"]`, with the estimates on and off (D10, S25)
- Changed output: tests/golden/estimates/package-visible.ozen | * | a project's `type Texture { firmness: Hardness = hard }` is `NAM001 ["Hardness"]`, with the estimates on and off (D10, S24)
- Changed output: tests/golden/estimates/rise-not-heat.ozen | * | a project action's parameter `firmness: Hardness` is `NAM001 ["Hardness"]`; the project's `riseTime` still replaces the package's (`EST007`) and every estimated time is as before (D10, D11, S24, S31)
- Changed output: tests/golden/estimates/names-hidden | * | new golden: the input of `tests/cli/es-names-off.sh` with `Hardness`, `nominalCutSize` and a project's own `enum Hardness`, `property waitLimit` and `source cdcPreventingFoodPoisoning`: each name of the package is `NAM001` outside the estimates' places, the project's `@source(cdcPreventingFoodPoisoning)` on `props` and on its `waitLimit` included, with the estimates on and off, and the project's declarations give `EST007` (D10, D11, S24–S26, S31, S33)
- Changed output: tests/golden/modules/estimates-import.ozen | * | new golden: `import estimates.prelude.{Hardness}`, `.{waitLimit}`, `import estimates.prelude` and `import estimates.sources.{cdcPreventingFoodPoisoning}` are each `NAM007 unknownModule`, with the estimates on and off (D10, S54)
- Changed output: tests/golden/people/picks-estimates-name.ozen --entry lunch --options today | * | new golden: a diner's `picks: [waitLimit]` and `picks: [riseTime, Naan]` are `NAM001` in place of `TYP013 ["Pick", …]`, with the estimates on and off (D10, S55)
- Changed output: tests/golden/safety/diner-list-bad-item.ozen --options named | * | new golden: a list of diners with an item that is not a record keeps the other diner, so the milk's `SAF004` is reported beside the item's `TYP015`, where the range start dropped the list and reported the `TYP015` alone (D9 widened at P5-1, S61)
- Changed output: tests/golden/safety/diner-list-bad-item.ozen --options named --allow type | * | new golden: under `--allow type`, also with the estimates off, the item's `TYP015` stays an error with `SAF002` and the other diner's `SAF004` is reported, where the range start gave `result ok` (D9 widened at P5-1, S61)
- Changed output: tests/golden/safety/diner-list-bad-item.ozen --options counted --allow TYP | * | new golden: under `--allow TYP`, an item `3` in the list is `TYP015 ["Record", "Quantity"]`, kept with `SAF002`, beside the other diner's `SAF004` (D9 widened at P5-1, S61)
- Changed output: tests/golden/safety/diner-list-bad-item.ozen --options single | * | new golden: a diner written without the list is read as one diner, so its `SAF004` is reported beside the `TYP015 ["List", "Record"]` (D9 widened at P5-1, S61)
- Changed output: tests/golden/safety/diner-list-bad-item.ozen --options single --allow type | * | new golden: under `--allow type`, the `TYP015` of a diner written without the list stays an error with `SAF002`, beside its `SAF004` (D9 widened at P5-1, S61)
- Changed output: tests/golden/safety/diner-allergy-vague.ozen --options unstated --allow unstatedPlace | * | new golden: a diner's `allergies: [unstated]` keeps its `TYP024` under `--allow unstatedPlace`, with `SAF002` (D9 widened at P5-1, S62)
- Changed output: tests/golden/safety/diner-allergy-vague.ozen --options unstated --allow TYP | * | new golden: a diner's `allergies: [unstated]` keeps its `TYP024` under `--allow TYP`, with `SAF002` (D9 widened at P5-1, S62)
- Changed output: tests/golden/safety/diner-allergy-vague.ozen --options vague | * | new golden: a diner's `allergies: [any amount]` is `TYP015 ["List", "Value"]`, where the range start gave nothing (D9 widened at P5-1, S62)
- Changed output: tests/golden/safety/diner-allergy-vague.ozen --options vague --allow type | * | new golden: under `--allow type`, also with the estimates off, the `TYP015` of `allergies: [any amount]` stays an error with `SAF002` (D9 widened at P5-1, S62)
- Changed output: tests/golden/safety/diner-allergy-vague.ozen --options hostVague --allow axisValue | * | new golden: a project's options field typed `AllergenKind?` written `[any amount]` is `TYP013 ["AllergenKind", "[any amount]"]`, kept under `--allow axisValue` with `SAF002` (D9 widened at P5-1, S62)
- Changed output: tests/golden/packages/dep-diner-allergy --options named | * | new golden run: a dependency's list of diners with an item that is not a record shows its `TYP015` and the other diner's `SAF004` (D9 widened at P5-1, S63)
- Changed output: tests/golden/packages/dep-diner-allergy --options single | * | new golden run: a dependency's diner written without the list shows its `TYP015` and its `SAF004` (D9 widened at P5-1, S63)
- Changed output: tests/golden/packages/dep-diner-allergy --options unstated | * | new golden run: a dependency's `allergies: [unstated]` shows its `TYP024` (D9 widened at P5-1, S63)
- Changed output: tests/golden/packages/dep-diner-allergy --options vague | * | new golden run: a dependency's `allergies: [any amount]` shows its `TYP015` (D9 widened at P5-1, S63)
- Changed output: tests/golden/packages/dep-diner-allergy --options misnamed | * | new golden run: a dependency's `Diner { allergy: [wheat] }` shows its `NAM013`, as since P1-1 (D9, S52)
- Changed output: tests/golden/packages/dep-diner-allergy --options bare | * | new golden run: a dependency's `allergies: wheat` shows its `TYP015`, as since P1-1 (D9, S52)
- Changed output: tests/golden/packages/dep-diner-allergy --options record | * | new golden run: a dependency's `[{ allergies: [wheet] }]` shows its `TYP013`, as since P1-1 (D9, S52)
- Changed output: tests/golden/actiondef/joins-all-params.ozen | * | new golden: a project's action with `joins: true`, a subject and 31 more food parameters joins all of them, 32 inputs whose amount is the sum (D6 widened at P5-1, S65)
---

## 10. Risks

- **R1. The new meaning of `joins` reaches more than `dissolve`**: an input that marks an action of two food
  parameters with `joins: true` changes its result. At the range start none does (§3); `G-JR-SAME` shows any output
  that changes, and one that is not `dissolve`'s is a fault of the fix, not a line of §9.
- **R2. The order of a mixture's leaves**: the joined foods come before the subject so that the soup's computed type
  lists its leaves as before; a matcher that read the order would change a declared type's result. Result types
  match by content since plan 2; the golden `result/dissolve-declared` would show an order dependence.
- **R3. A lookup of the package missed by the estimate stage**: if a lookup of the estimates stage goes through the
  language's lookup after D10, an estimate silently loses `riseTime` or `waitLimit`. `G-JR-SAME` before Phase 4
  wants no `EST014`, `ASM010` or time to change (S30), and `G-API-ESTIMATES-LAYER` reads the variants.
- **R4. No guide is found or fetched**: P4-2 may accept none; the searches are still recorded, no value and no
  version changes, and `G-JR-EST-VERSION` passes at `0.2.0`.
- **R5. A changed value moves many outputs**: a new `riseTime.high` changes every `until:` step's estimated time
  heated high, and the schedules that read it; a value cited to a guide changes the line `sources=` of every output
  that reads it (115 print `sources=provisional` at the range start); P4-3 lists them by folder (`* | PATH`) and
  `G-JR-SAME` holds the rest.
- **R6. The tools outside the repository change**: `G-JR-EVAL` reads `eval.sh` as plan 6 left it; P2-3's commit
  message names the tools' file hashes, not their paths.
- **R7. The release's CI time**: the tag's `ci.yml` run must succeed before `release.yml` publishes (its `publish` job
  waits, `scripts/check-ci-green.sh --wait`); since plan 6 the longest job takes about 11 minutes, within the wait.
