# States and effects: one vocabulary of axes, effects and value arguments (plan 2)

- Written: 2026-12-13
- Source: the review `ozen-structure-redesign.md` (outside the repository): §1.3 (three values), §4.1 (the axes), §4.2
  (the four kinds of effect, D-1 to D-6), §4.7 (notation), §9 (plan 2), and revision 7 (R7.1–R7.3, the campaign of C2
  and plans 2–6). Its trials for plan 2 are cited as "review plan2" (`trials/campaign-r7/plan2.md`, 27 rows, with
  probes in `plan2-probes/`; the probes rerun at the range start are cited as "probe NN").
- Repository: `atsuki-seo/Ozen`, on `main`, after C2 (`plans/README.md`, `ozen-judgment-consistency.md`, range end
  `17a1a06d`).
- Rules: `.rulesync/rules/overview.md` (layers, gates, plans, publishing), `docs/gates.md` (goals, tiers, CI, the
  comparison of outputs). C2's standing goals (`G-API-EMIT-SAME`, `G-CORE-UNKNOWNS`, `G-CORE-UNREAD-FIELDS`, the time
  codes of `core/src/diag_times.def`) are prerequisites and are not redefined here.

## 0. How to read this plan

- This plan changes outputs. It ends when every output that differs between the range start and `HEAD` is a line of
  §9 with its reason, and nothing else differs (`G-SX-SAME`). Because the plan moves the inputs too, the comparison
  runs the range start's build on the range start's inputs and `HEAD`'s build on `HEAD`'s inputs, paired by path
  (`scripts/compare-outputs.py --base-inputs`, P1-1).
- The work is in three stages, in this order: **R** (refresh: no output changes, Phase 1), **A** (add beside the old:
  every input of the range start keeps its diagnostics but those §4.8 lists for Phase 2, Phase 2), **M** (move and
  remove: outputs change, Phases 3–5). Phase 6 holds the documents and the end.
- Each task ends in a command whose result decides it. The goals `G-SX-*` (§5) check only what the plan reaches; none
  of them counts decisions or lines of this file. A rule that outlives the plan is a row of `ci/goals.tsv` (§5.1).
- §2's decisions were settled by the review (revision 7: W1–W10 and R7.3, all taken as recommended by the owner on
  2026-12-12), by the campaign on the audit of the first draft (D11), or, where the review left them to the start of
  the plan (W8: P2-Q9 to P2-Q11 and the details below), decided here by recommendation in the campaign, with no
  individual confirmation: every decision was decided by recommendation in the campaign at once. None is left open.
- An independent audit of the first draft (34 findings; §5.3, end) changed D3, D4, D9–D11, D14–D17, D19, D20, D22,
  D23 and added D24–D26. The audit of P6-4 (26 findings; §5.3, end) changed D7, D20 and D25 and added §4.9.
- A mutation check is kept as a self-test case, or as one line of the commit message when it breaks the
  implementation. §9 holds only the range start, the phase gates, the changed outputs and the end.
- Words: a **context** and a **path** are those of `scripts/compare-outputs.py` (`docs/gates.md`, "Layers and
  tables"). A **value argument** is an argument of an axis value (`size` of `pieces(style, size)`, `time` of
  `soaked(time)`). The **reached leaves** of an action are the leaves of its input that have an axis its effect
  changes, as `TYP027` (`effectLost`) defines them. An **identity action** is one whose output is its input
  unchanged (`-> x` with no state). A **conversion** is an action whose output names a type that is not one of its
  parameters (`-> CookedRice`). The **codemod** is `scripts/migrate-states.py` (D22).

---

## 1. Goal and scope

**Goal.** The states of a food and the effects of an action get one vocabulary, in which every fact has one place and
one meaning (U3): the axis `shape` becomes `form`, `skin` and `shell`, the axis `prep` becomes `surface` and
`hydration`, a new kind of axis `level` carries `temp`; every action declares an effect of one of four kinds (state,
in and out, place, wait), and an action with none, or two actions with the same declaration, is an error of the
definitions; a value argument means the same in a requirement and in a result type, is resolved by name, checked for
its dimension and compared by value in three values; single-food conversions (`-> CookedRice`) go; and the notation
is tidied (units only after a number, `<>` for type arguments such as `Allergen<wheat>`, names in the options, the
global properties moved to the types that own them). The std's actions, its ingredients, the goldens, the samples and
the documents move to the new vocabulary; the old forms become `SYN018`.

### In scope

The rows of review plan2 §2 that still hold at the range start (§3), by number:

- **The axes** (#1, #2, #3, #4): `form`, `skin`, `shell`, `surface`, `hydration`; the kind `level` and the axis
  `temp` (D16, D13, D24).
- **The effects and the rules of the definitions** (#5–#9, #12, #13): `waits` and `joins` (D9), D-1, D-2, D-3 (D14),
  D-4 (single-food conversions removed, D15), list parameters (D26), the std's actions and its identity actions.
- **Value arguments** (#10, F9, D-5): names, dimensions, containment and comparisons in three values (D6, D7).
- **D-6** (#11): a golden that pins that an effect does not depend on a time.
- **Notation** (#14 S11, #15 S12, #17, #18, #19): units only after a number, `Allergen<wheat>`, the four global
  properties moved to their owners, options with names (D20, D21).
- **`until:` in the declaration** (#25 S7): the signature names `until` (D19).
- **N-8 and `boilWater`** (#24, #26, P2-Q6): `Water` loses `doneness`, `boilWater` makes `temp: boiling` (D12).
- **The split of `sema.c`** (#27, Q21): the states, requirements and effects move to `core/src/state.c` (D23).
- **The four layer exceptions marked `P2`** in `scripts/layer-exceptions.txt` (C2's D12 and D15), the report of an
  `[unstated]` time among them (D18).
- **The comparison of moved inputs**: `scripts/compare-outputs.py --base-inputs` (D3).
- **The documents and lists**: `reference/language.md`, `reference/std.md`, `reference/ai-guide.md`,
  `reference/diagnostics.md`, `docs/concept.md`, `site/index.html`, `spec/coverage/concept-lists.yaml`,
  `spec/coverage/concept-relations.yaml`, `spec/sources/search-log.yaml`, the phrases.

### Out of scope (why)

- **N-5, the nominal cut sizes** (#23, P2-Q5): plan 5 (`ozen-estimates-models.md`); this plan does not touch
  `nominalCutSize`, `EST010`, `EST012` or the variants of `G-API-ESTIMATES-LAYER` (D11).
- **Data on enum values** (#16): its only use in §4.7 of the review was the nominal cut size, which stays in the
  estimates (D11); syntax that no std definition uses would be vocabulary that nothing reads (D17).
- **`picks` and typed options** (#20, #21): plan 4, with `dish` and the place of `check` (P2-Q7, R7.3).
- **The meaning of the ledger** (media, absorption, the ends of a food, `minDoneness`, `soil` and its checks, the
  windows of waiting): plan 3 (P2-Q8, R7.3). Plan 2 gives the axes (`surface`, `temp`, `hydration`) only.
- **Liquids by state** (F7): plan 4; until then `Liquid` is a trait of the ingredient (D15).
- **`alias` as a sum of candidates only** (3.3-13): plan 4.
- **Temperatures that change with time** (heating, cooling): the layer rule of the overview; `temp` holds written
  values and effects only (D12).
- **S14, the result is the last value**: kept, as §4.7 of the review decided.
- **`spec/vocab` and the other frozen folders**: `G-VOCAB-FROZEN` keeps them; no gate compares them with the std
  (§3).
- **The version**: unchanged; the changes ship in 0.4.0 after plan 3 (Q13, Q22, W1).

---

## 2. Decisions

### D1. Where to work, commits and pushing [decided]

- **Decision:** on `main`, as `.rulesync/rules/overview.md` says. Each phase ends with a gate that runs
  `scripts/goals.sh --push-local`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads the CI runs of the push
  before the next phase. Expected outputs and the code that produces them are separate commits
  (`G-REPO-SEPARATION`); a new test fails at the parent of the commit that makes it pass (`G-REPO-RED-FIRST`).
  (2026-12-13, settled by the repository's rules.)

### D2. Version [decided]

- **Decision:** unchanged (`0.3.0`); `VERSION` and `stdlib/package.ozen` do not change in the range
  (`G-SX-SURFACE`). (2026-12-13, settled: Q13, Q22 and W1 put plan 2 in 0.4.0, published after plan 3.)

### D3. Goal prefix, range start, the comparison and the form of the goals [decided]

- **Decision:** the goals are `G-SX-*`; the range start is the `HEAD` just before the commit that starts this plan,
  recorded in §9; the changed outputs are the `- Changed output:` lines of §9. `G-SX-SAME` compares the range start's
  build on the inputs of a worktree of the range start with `HEAD`'s build on `HEAD`'s inputs, paired by their path
  under the repository, through a new option `--base-inputs DIR` of `scripts/compare-outputs.py` (P1-1, self-test
  cases first); a moved input's changed output is a `Changed output:` line; an input only at `HEAD` is run by both
  builds on `HEAD`'s copy, as without the option; an input only at the range start is reported unless a line names
  it. `G-SX-TIME` times the range start on its own inputs. The plan's own goals are the commands of §5, run by hand at
  the tasks and the phase gates; none is a row of `ci/goals.tsv` (P2-Q11). The rules this plan leaves are rows of
  standing goals (§5.1). (Decided by recommendation in the campaign, 2026-12-13; reason: `G-SX-SAME`, `G-SX-SURFACE`
  and `G-SX-TIME` read §9 of this file, and `G-REPO-NO-PLAN-DEPS` forbids a row that reads `plans/`; the audit found
  that `compare-outputs.py` runs both builds on the same inputs, which says nothing once the inputs move; the option
  was decided in the campaign on the audit, 2026-12-13.)

### D4. Order of the stages [decided]

- **Decision:** R (Phase 1: no output changes) → A (Phase 2: added beside the old forms) → M (Phase 3: value
  arguments; Phase 4: the std and the inputs move; Phase 5: the old forms are removed and D-1 to D-3 are enforced).
  Each phase ends at a gate (D1). Between the commit of a task's expected outputs and the commit of its
  implementation the goldens are red, as `G-REPO-SEPARATION` and `G-REPO-RED-FIRST` require; every other commit is
  green. D-1 to D-3 come last so that no commit makes the std's identity actions and the goldens' 250 fail at once. A
  new golden that is green when it is added (it pins a behaviour that the plan keeps, such as S65 or S69) is a line of
  `scripts/red-first-exceptions.txt` with its reason. An existing golden whose output a task changes is not made
  again under a new name: it is a changed output of §4.8 and §9. (2026-12-12, R7.1 and R7.2 as recommended; the
  wording about red commits, the exceptions and the existing goldens decided in the campaign on the audit,
  2026-12-13.)

### D5. Scope against plans 3, 4 and 5 [decided]

- **Decision:** the rows of §1; `picks` and typed options go to plan 4 (P2-Q7); plans 2 and 3 stay apart, plan 2
  ending with the whole vocabulary moved (the axes, the std's actions, `boilWater`) and plan 3 adding the ledger's
  meaning only (P2-Q8); N-5 goes to plan 5 (D11). (2026-12-12, R7.3; N-5 decided in the campaign on the audit,
  2026-12-13.)

### D6. A value written by position in a requirement or a result type [decided]

- **Decision:** a value argument written by position (`pieces(dice, 20..40 mm)`) means "the food's value lies in the
  written range"; a point is the range of one value. It is judged in the three values of §1.3 of the review: the
  food's value (an interval) inside the written range satisfies; disjoint from it, the requirement or the result type
  is violated for every value and keeps its diagnostic's default severity (`TYP006`, `TYP019`); overlapping it only in
  part is a possible violation, an info, which `--strict` raises to a warning, as C2's D12 does. A value argument
  written by name means the same as by position. (2026-12-12, P2-Q2 in R7.3.)

### D7. Comparisons in value arguments and the codes of their errors [decided]

- **Decision:** a value argument may be a comparison by `<`, `<=`, `>` or `>=` of its name with a value
  (`soaked(time >= 30 min)`, `pieces(size <= 5 mm)`), judged in the three values of D6; the parser already accepts
  this form (probe 08), so only its meaning is new. A value argument whose name the axis value does not declare is
  `NAM001` (`undefined`) at the name; a value of another dimension than the declared one is `TYP001` (`dimension`)
  at the value; both in requirements, result types and effects. No new code. (2026-12-12, P2-Q12 in R7.3.) A
  comparison is written in a requirement or a result type only: in an effect it is `TYP028` (`effectForm`), and on a
  slot of an enum that is not `ordered` (`pieces(style >= dice)`) it is `TYP013` (`axisValue`) at the comparison, the
  code that `lacks` on an axis that is not a set already gives in a requirement; an argument past the declared ones is
  `NAM012` (`arity`) and a slot written twice `NAM014` (`duplicateArgument`). (Decided by recommendation in P6-4: a
  comparison that no order can judge was accepted in silence.)

### D8. The identity actions of the goldens [decided]

- **Decision:** the codemod marks each user action of the goldens and samples that has no effect with `waits: true`
  (250 actions in 164 files at the range start); the tests keep their intent (names, schedule, record). New goldens
  test D-1 itself. (2026-12-12, P2-Q3 in R7.3.)

### D9. The marks `waits` and `joins` [decided]

- **Decision:** two body fields of an action, as `combine: true` and `structural: true` are: the rows
  `OZNI_FIELD("action", "waits", BOOL, "Bool", "")` and `OZNI_FIELD("action", "joins", BOOL, "Bool", "")` of
  `core/src/fields.def`, read by `field_on`. `waits: true` declares the wait effect: time passes and nothing else
  changes. `joins: true` declares the in-and-out effect of an action that is the step where the foods given to it
  become one (`mix`); the core's handling of a list given to a food parameter is unchanged (a `combine` node, then the
  step). Neither changes the IR or the schedule. `@unattended` keeps its meaning for the schedule. (Decided by
  recommendation in the campaign, 2026-12-13, P2-Q9; reason: the marks that the core reads in an action's body are
  rows of `core/src/fields.def` read by `field_on` (`sema.c:5274`, `:5379`, `:9543`), not rows of `lang_items.def` as
  review plan2 wrote; `joins` is needed because `combine: true` is not a mark of the declaration only (D10).)

### D10. `mix` and `toss` [decided]

- **Decision:** `mix` stays `mix(x: Food<shell != intact>) -> x` with `joins: true` (D9); `toss` leaves the std. A call
  of `toss` is `SYN018` whose replacement is `mix`, through a row of `core/src/removed.def`; the codemod replaces it in
  the 11 `.ozen` files of the goldens and samples that call it and in the documents. (2026-12-12, P2-Q4 in R7.3: the
  two differ only in `takes`, which D-3 does not count. The form of `mix` decided by recommendation in the campaign,
  2026-12-13, from runs at the range start (`audit2/comb*.ozen`, `sx2/m*.ozen`): with `combine: true` the step of
  `mix` leaves the IR and becomes a `combine` node of `0 s`; a parameter `xs: [Food]` refuses one food (`TYP015`); a
  list parameter without `combine: true` drops its foods (D26). Only a mark that changes nothing else keeps every call
  of `mix` as it is.)

### D11. The nominal cut sizes and N-5 [decided]

- **Decision:** N-5 goes to plan 5 (`ozen-estimates-models.md`, the models of the estimates). Plan 2 does not touch
  `nominalCutSize`, `EST010`, `EST012`, `core/src/estimate*.c` or the variants of `G-API-ESTIMATES-LAYER`; the default
  `size` of `cut` stays `3 mm`. (Decided in the campaign, 2026-12-13: the campaign's P2-Q5 moved the nominal sizes
  into the std, but the repository's rules keep model data out of the std (`G-CORE-ESTIMATES-SEPARATE`:
  `scripts/rules_core.py` forbids `nominalCutSize` under `stdlib`; `reference/estimates.md` and
  `estimates/README.md` treat it as a provisional value of the estimates) and say an estimate never decides a type
  or an error, which the size in the IR would do through D6 and `TYP007`; the repository's rules win.)

### D12. `boilWater`, `Water` and the scope of `temp` [decided]

- **Decision:** `boilWater(x: Water) -> x<temp: boiling>`; `Water` has the axis `temp` and not `doneness`. Plan 2
  gives a `temp` effect only to the actions whose whole meaning is a temperature: `chill` (`temp: chilled`), `warm`
  (`temp: warm`) and `boilWater` (`temp: boiling`). The heating actions (`boil`, `fry`, `simmer` and the rest) keep
  their `doneness` and `browning` effects and set no `temp`; the medium of `boil(pasta, in: water)` and the
  requirement of hot water stay in plan 3. `temp` holds the written values and the effects only; no model of how a
  temperature changes with time enters the language. (2026-12-12, P2-Q6 in R7.3; the list of `temp` effects decided by
  recommendation in the campaign, 2026-12-13: an effect of `temp` on a heating action would be a model of heating,
  which the layer rule of the overview puts in the estimates.)

### D13. `temp` on every ingredient [decided]

- **Decision:** the codemod adds `temp` to the `axes:` of every ingredient, in the std and in the goldens and samples,
  and writes its initial value in `initial:`: `chilled` for a food with `Refrigerated`, `frozen` for one with
  `Frozen`, `room` otherwise. No mechanism of "an axis that every food has" is added. (Decided by recommendation in
  the campaign, 2026-12-13, P2-Q10; reason: the initial value of an axis is its first value unless `initial:` names
  another (`sema.c:880`), and `temp`'s first value is `frozen`, so the codemod writes the value; plan 3, which reads
  `temp`, can revisit the form with the windows of waiting.)

### D14. The four kinds of effect, D-1, D-2 and D-3 [decided]

- **Decision:** an action has an effect when its declaration shows one of these:
  - state: its output changes an axis (`-> x<axis: value>`, `has`, `lacks`);
  - in and out: `combine: true`, `joins: true`, an output of parts (a tuple), or two or more food parameters
    (`season`'s `with:`, a conversion of several foods, D15);
  - place: no output (`plate`, `store`, `discard`, `clean`, `wipe`), or a requirement of a `Vessel` in `uses`
    (`layer`);
  - wait: `waits: true` (D9).
  D-1: an action with none of these is `TYP038` (`effectMissing`, error) at its name. D-3: two actions visible in one
  scope (the std, packages, imported modules and the file's own) whose parameters (names, types and order), output,
  `uses`, `leaves`, marks (`waits`, `joins`, `combine`, `structural`) and variants (each variant's name, `uses` and
  `leaves`) are the same are `TYP039` (`duplicateAction`, error) at the later declaration, naming the earlier; `takes`
  is not compared (a time is data, not a meaning); an action that overrides another by its name is `NAM006`, not
  `TYP039`; a pair whose two actions are in the std is reported by `debug std-check` only, and a pair of a std action
  and a user's at the user's. D-2: the requirement of an action with a state effect applies to the reached leaves
  only; the requirement of an action with no state effect applies to every leaf. The registry gains
  `OZNI_DIAG(TYP038, TYP, effectMissing, ERROR)` and `OZNI_DIAG(TYP039, TYP, duplicateAction, ERROR)` after `TYP037`,
  with names, messages and argument kinds as C2's D9 lists. (2026-12-12, D-1 to D-3 of the review, Q6–Q8 and P2-Q12
  in R7.3; the list of what counts as an effect and what D-3 compares decided by recommendation in the campaign,
  2026-12-13: each kind is read from the declaration alone, as the review's D-1 asks; the scope of D-3 widened on the
  audit, so that a user's copy of a std action under another name (probe 05) is found.) An action with `steps` shows
  its effects through its steps, so D-1 accepts it and D-3 compares it with none, and an optional food parameter
  (`prev: Food?`) counts as a food parameter, as the codemod counts it. (Decided by recommendation in P5-3 and P5-4:
  two composite actions with different steps mean different things, and `waits: true` would misstate one that washes.)

### D15. The old forms that become `SYN018`, and conversions [decided]

- **Decision:** rows of `core/src/removed.def`, each with its replacement: the axis `shape` (`form, skin, shell`) and
  the axis `prep` (`surface, hydration`) when the name resolves to no axis the program declares (a user's own `axis
  shape` stays a user's axis); a trait argument in parentheses `Allergen(wheat)` (`Allergen<wheat>`); a conversion of
  one food (`alias of a state`, D-4); a string in `allow`, `warn` or `deny` of an options block (`a name`); a call of
  `toss` (`mix`). An output that names another type stays allowed for an action with `structural: true` or
  `combine: true` (`combine(xs: [Food]) -> Mixture`) and for one with two or more food parameters, which makes a new
  food from several (a user's `mixBatter(x, y) -> Batter`): that is an in-and-out effect, and no alias of a state can
  say it. `CookedRice` becomes `alias CookedRice = Rice<doneness: done>` and `WhippedCream` becomes
  `alias WhippedCream = Cream<form: foam>`; what an alias changes is decided here: a bought `CookedRice` is
  `Rice<doneness: done>` with `Rice`'s traits and props (the IR prints `CookedRice<doneness: done>`); `WhippedCream`
  gets `Cream`'s traits, so it carries `Allergen<milk>` (which the ingredient lacked) and `Liquid` (a foam plated on a
  vessel that holds no liquid is `TYP014` until plan 4 decides liquids by state); the goldens whose subject is a
  conversion of one food move to `tests/golden/removed/` as cases of the row, and the others are rewritten to the
  alias or to a state effect. The rows come in Phase 5, after every tracked `.ozen` file has moved
  (`G-CORE-CURRENT-SYNTAX`). (2026-12-12, §4.2 D-4 and §4.7 of the review, R7.1; the replacements, the rule for
  outputs of several foods and the consequences of the aliases decided by recommendation in the campaign, 2026-12-13,
  on the audit: 27 user conversions at the range start, 12 of them of two or more foods or lists.) An output that
  names an alias is a conversion as one that names an ingredient (the resolver called it `NAM001`), and the row of a
  trait argument in parentheses names `Trait(...)`, since any trait that declares parameters takes them; a trait
  declared with its parameters in parentheses keeps that form. (Decided by recommendation in P5-1.)

### D16. The new axes, their values and `lacks` [decided]

- **Decision:** the std declares:
  `axis form : { whole, clumped, pieces(style: CutStyle, size: Length), blended, foam, dissolved }`,
  `axis skin : { intact, removed }`, `axis shell : { intact, open }`,
  `axis surface : set { soil, wet, coated(with: Food) }`, `axis hydration : { dry, soaked(time: Time) }`,
  `axis temp : level { frozen, chilled, room, warm, hot, boiling }`; `doneness`, `browning` and `cleaning` stay.
  A `level` axis takes any of its values through an effect, lower ones included, and is compared by order. An effect
  or a requirement `axis lacks item` on a `set` axis means the item is absent: as an effect it removes the item, as a
  requirement it holds when the item is absent. The lang items `shape` and `cut` become `form` and `pieces`. `until:`
  accepts the `ordered` axes only, as today. `level`, `lacks`, `waits` and `joins` are words only where the grammar
  expects them, so a parameter named `level` or a recipe named `waits` keeps working. (Decided by recommendation in
  the campaign, 2026-12-13; reason: the value names are those of §4.1 of the review, which left them to the plan,
  except `skin`'s, which are `intact` and `removed` in place of `on` and `off` (D25); one word `lacks` has one meaning
  in both places; `until:` on `temp` would need a model of heating.)

### D17. Data on enum values [decided]

- **Decision:** not added in plan 2. (Decided by recommendation in the campaign, 2026-12-13, after D11; reason: the
  only use §4.7 of the review gave was the nominal cut size, which stays in the estimates; the hand-written `"size"`
  of `sema.c:2500` goes through the structured value arguments of P1-3, not through enum data.)

### D18. The four layer exceptions of plan 2 [decided]

- **Decision:** at the range start `scripts/layer-exceptions.txt` has four lines marked `P2`; each goes in Phase 1:
  - `ASM007` (`provisionalValue`, `plan.c:515`): the schedule is its only reporter and decides it from its own
    verdict, so `core/src/diag_layers.def` gains `OZNI_DIAG_CODE_LAYER(ASM007, SCHEDULE)`.
  - `MAC001` (`fuelExhausted`, `plan.c:547`): the report moves to a function of `core/src/limits.c` (check layer),
    which the driver calls once the schedule is made; the count of steps is unchanged (C2's S9).
  - `SCH012` (`durationUnknown`, `sema.c:5484`): the check records an `[unstated]` time on its request, as it does
    for an `until:` time, and the schedule reports it in `ozni_sema_unknown_times` (`plan.c:1156`).
  - `SCH002` (`kitchenDependent`, `sema.c:5855`, `:6188`, `:6391`): the info is decided from the program text alone,
    so `core/src/diag_layers.def` gains `OZNI_DIAG_CODE_LAYER(SCH002, CHECK)`.
  `scripts/check-layers.py` then drops `P2` from `PLANS`. (Decided by recommendation in the campaign, 2026-12-13;
  reason: C2 named only the `[unstated]` time as plan 2's, but the four lines carry the mark `P2`, and a mark of an
  ended plan would keep accepting new exceptions.)

### D19. `until:` in the declaration (S7) [decided]

- **Decision:** the rule stays (an action accepts `until:` when its output raises an `ordered` axis), and the
  signature of such an action in the definitions (`--emit definitions`, `debug definitions`) lists a parameter
  `{"name": "until", "type": {"text": "until AXIS[, AXIS…]", "name": "until"}, "default": null}`, the form of
  `$defs/type` in `schemas/result.schema.json`; the renderer does not show it as an argument of a step; the reference
  states the rule. The schema is unchanged. (Decided by recommendation in the campaign, 2026-12-13; reason: review
  plan2 found the argument no longer implicit (`NAM013`, `TYP023`, probe 17), only absent from the declaration; an
  explicit parameter in every action would rewrite every user action with a state effect; the type's form corrected
  on the audit.)

### D20. The global properties and their owners (S8) [decided]

- **Decision:** `smallTools` becomes the default of a field of `type Kitchen`, `longWait` of a field of
  `type Options`, `soakTime` of a field of `type EquipmentSpec`, and `tablewareWashTime` of the field `washTime` of
  `type VesselSpec`, each with the value and the `@source` it has at the range start; a kitchen or options block that
  writes the field overrides the default for that entry; a default gives no `ASM007` and no slot of the record, as
  the property gave none (found in Phase 4, §3.1). A kitchen writes `smallTools` as the list that `type Kitchen`
  declares (`[Tool]`), each name a tool (P6-4). The four rows of `property` in `core/src/lang_items.def`
  go, those names are no longer reserved (`NAM024`), and the ids of `spec/sources/search-log.yaml` that name them
  (`property.soakTime`, `property.tablewareWashTime`) name the new places. `property` keeps the names of annotations
  (`whileWarm = serveWithin(…)`), the groups of diagnostics (`strict`), `vesselOrder` and the estimates' data. (§4.7 of
  the review; the owners of `soakTime` and `tablewareWashTime` and the rules of an override decided by recommendation
  in the campaign, 2026-12-13: the types of a kitchen entry already give defaults that a kitchen may override, which
  `props` of a kind cannot.)

### D21. Units after a number, names in the options (S11, S13) [decided]

- **Decision:** a unit is looked up only after a number (`5 min`); a recipe named `min` no longer overrides it, and
  gives no `NAM006` (probe 10). `allow`, `warn` and `deny` of an options block take names, as annotations do; an
  unknown name is `NAM017` at the name, whenever the file is checked, not only when the options are used (probe 13
  reports it at `1:1-1:1`). Strings become `SYN018` in Phase 5 (D15). (§4.7 of the review; the time of the report
  decided by recommendation in the campaign, 2026-12-13: a name written and not checked until use is the U5 fault.)

### D22. The codemod [decided]

- **Decision:** `scripts/migrate-states.py [--only REWRITE[,REWRITE…]] FILE…` rewrites `.ozen` files from the old
  vocabulary to the new by the tables of D24; the rewrites are `axes` (the `axes:` and `initial:` lines), `types` (the
  states in types, effects and requirements), `allergen`, `toss`, `conversion`, `options`, `temp` and `waits`, and
  `--only` applies the named ones. Running it twice changes nothing. It has a self-test
  (`scripts/test-migrate-states.sh`) with one case per rewrite, one for `--only`, one for a file it must leave alone
  and one for an empty input. It is written in Phase 1 and not applied; Phases 4 and 5 apply it; Phase 6 removes it
  with its self-test line, and the release notes of 0.4.0 name the commit that holds it. It applies to
  `tests/golden/silent` and `tests/golden/removed` too, except the rewrite whose old form is the case's subject.
  (Decided by recommendation in the campaign, 2026-12-13; reason: R7.1's R4; a one-time tool kept would need a gate
  of its own for a syntax that `SYN018` already names with its replacement; `--only` and the cases added on the
  audit.)

### D23. The split of `sema.c` [decided]

- **Decision:** the states of a food, the axes, requirements and effects, the check of a food argument, `until:` and
  the checks of the definitions of axes and effects move from `core/src/sema.c` to `core/src/state.c` (check layer,
  a line of `scripts/layers.txt`); the functions that `call_action` and the other parts of `sema.c` call
  (`apply_until`, `check_food_arg`, the matcher and the effects) become external, declared in `core/src/sema_int.h`.
  A lint goal `G-CORE-STATE` (`scripts/rules_core.py state`) keeps the split: the functions of its list are defined in
  `state.c` only, one function matches a food against a type, and no code of `state.c` or `sema.c` names a value
  argument by a literal. (2026-12-12, Q21: the check's parts are split when plans 2 and 3 rewrite them; the name, the
  external functions and the goal decided by recommendation in the campaign, 2026-12-13, on the audit: those rules
  were commands run by hand in the first draft.)

### D24. From the old vocabulary to the new [decided]

- **Decision:** the codemod and the std follow these tables.

  | Old | New, in types and effects | New, in requirements |
  | --- | --- | --- |
  | `shape: whole` | `form: whole` | `form: whole` |
  | `shape: peeled` | `skin: removed` | `skin: removed` |
  | `shape: inShell` | `shell: intact` | `shell: intact` |
  | `shape != inShell` | — | `shell != intact` |
  | `shape: cracked` | `shell: open` | `shell: open` |
  | `shape: beaten`, `shape: pureed` | `form: blended` | `form: blended` |
  | `shape: cut(ARGS)`, `shape: cut` | `form: pieces(ARGS)`, `form: pieces` | the same |
  | `shape: OTHER` (a value the axis lacks) | `form: OTHER` | `form: OTHER` |
  | `prep has washed` | `surface has wet` | `surface has wet` |
  | `prep has soaked(T)`, `prep has soaked` | `hydration: soaked(T)` | `hydration: soaked` |
  | `prep has salted` | `surface has coated(Salt)` | the same |
  | `prep has marinated(S)` | `surface has coated(S)` | the same |
  | `prep has OTHER` | `surface has OTHER` | the same |

  A value the old axis lacks (`grated`, `peeld`, `scrubbed`) keeps its error on the new axis (`TYP013`).

  | Ingredient (std and user) | Axes it gets | Initial values written |
  | --- | --- | --- |
  | every ingredient but `Water` and structural ones | `form`, `surface`, `temp`, and its `doneness`, `browning` as before | `temp` by D13 |
  | one with `Peelable` | also `skin` | — (`intact` is the first value) |
  | one whose `initial:` had `shape: inShell` (`Egg`) | also `shell` | — (`intact`); the old `initial` entry goes |
  | one that had `prep` | also `hydration` | — (`dry`) |
  | one with `Noodle` (`SteamedNoodles`) | as above | `form: clumped` |
  | `Water` | `temp` only | `temp: room` |

  The std's actions:

  | Action | Requirement | Effect |
  | --- | --- | --- |
  | `wash` | `Food` | `surface has wet` |
  | `soak(x, time)` | `Food` | `hydration: soaked(time)`, `surface has wet` |
  | `drain` | `Food<surface has wet>` | `surface lacks wet` |
  | `peel` | `Food<Peelable, form: whole, skin: intact \| shell: intact, doneness >= done>` | `skin: removed`, `shell: open` |
  | `crack` | `Food<shell: intact, doneness: raw>` | `shell: open` |
  | `beat` | `Food<shell: open>` | `form: blended` |
  | `cut` | `Food<form: whole, skin != intact, shell != intact \| form: whole, SkinEdible \| form: pieces>` | `form: pieces(style, size)` |
  | `tear` | `Food<LeafyVegetable>` | `form: pieces(biteSize)` |
  | `loosen` | `Food<Noodle, form: clumped>` | `form: whole` |
  | `dissolve`, `blend`, `whip` | `shell != intact` (and `Liquid` for `whip`) | `form: dissolved`, `form: blended`, `form: foam` |
  | `season(x, with:)` | `shell != intact` | `surface has coated(with)` |
  | `cookRice` | `Rice<hydration: soaked>` | `doneness: done` |
  | `chill`, `warm`, `boilWater` | as before | `temp: chilled`, `temp: warm`, `temp: boiling` |
  | `fry`, `deepFry`, `mix`, `layer` | `shape != inShell` becomes `shell != intact` | as before; `mix` gets `joins: true` |
  | `rest` | as before | `waits: true` |
  | `plate`, `store`, `discard`, `layer`, `clean`, `wipe` | as before | place (no output, or a `Vessel`) |

  (Decided by recommendation in the campaign, 2026-12-13, on the audit; reason: an effect that reaches no leaf is
  `TYP027`, and at the range start 13 std ingredients have `axes: []` (`Cream`, `Oil`, `Miso`, `Sugar` among them),
  so `season(oil, …)`, `cream |> whip` and `dissolve(miso)` would fail unless every food has `form`, `surface` and
  `temp`; a washed food is `wet` until it is drained, and the soil that washing removes is plan 3's, so plan 2 gives no
  initial `soil`; a peeled boiled egg is `shell: open`; values outside the axis keep their error so that the goldens
  of typos keep testing them.)

### D25. Names that meet [decided]

- **Decision:** the axis `skin` and the part `skin` of `RoundFish` keep their names: the axis goes only to `Peelable`
  foods, which in the std have no part `skin`, and the IR prints parts before axes. The value `boiling` of `temp` and
  the cue `boiling` of `enum Cue` both stay: an axis value is read only after its axis (`temp: boiling`, `temp >=
  hot`), a cue only after `until:`. The values of `skin` are `intact` and `removed`, not `on` and `off`, whose phrase
  keys `value-on` and `value-off` already mean the options `strict` and `estimates`. The user's actions named `shell`
  and `skin` in `tests/golden/defs/name-param-requirement.ozen` become `NAM006` infos (an override of a std name) once
  the std declares the axes; that golden's output is a changed output of Phase 2. (Decided by recommendation in the
  campaign, 2026-12-13, on the audit; reason: renaming a std part or a cue would change outputs the plan has no reason
  to change, and the phrase keys are keyed by value name.) Three more meetings are facts that commands decided in
  P6-4, with no collision: the phrase key `value-surface` is the value `surface` of `doneness` and no key names the axis
  `surface` (`grep -c '^value-surface' phrases/en.ftl` is 1 and `grep -c '^axis-' phrases/en.ftl` is 0); the values
  `intact` of `skin` and of `shell` share the key `value-intact`, one word for one meaning; and the parameter `temp` of
  `deepFry`, a user's parameters named `temp` and `skin` and the value `surface` of `doneness` beside the axes of the
  same names give no diagnostic (golden `names/axis-param-names`).

### D26. List parameters without `combine: true` [decided]

- **Decision:** a parameter of type `[Food]` (a list of foods) in an action without `combine: true` is `TYP028`
  (`effectForm`) at the parameter. (Decided by recommendation in the campaign, 2026-12-13; reason: at the range start
  such an action takes no food from its list (`sx2/m.ozen`: the IR step has no input, every listed food gives
  `LIN005`; `composite/convert-list` shows the same), so what is written is dropped in silence (U5); a new food from
  several is written with two food parameters (D15).)

---

## 3. Facts (2026-12-13, at the range start)

- The range start is `a51bfe06` (the end of C2). The probes of review plan2 rerun there (`p2now/*.out`): P2-N1 is
  fixed (`Allergen<wheat>` and any other supertrait argument is `TYP035`, probes 11, 26–28); every other row still
  reproduces as review plan2 wrote: a peeled onion loses `shape: peeled` when cut (01), `drain` passes twice (02),
  `axis … : level` is `SYN003` (03), the identity actions pass (04), a duplicate of `mix` passes (05), `whip` gives
  `TYP006` on the sugar (06), boiled rice does not match `CookedRice` and cooked rice does not match
  `Rice<doneness: done>` (07), requirements ignore value arguments (08), result types match by text (09, 22, 29),
  `recipe min` gives `NAM006` and `NAM011` (10), the four properties are `NAM024` (12), option strings give `NAM017`
  at `1:1-1:1` only when used (13), `until:` picks `Water` when it is written first (16), enum value data is `SYN003`
  (19), `boilWater` gives `Water<doneness: done>` (21).
- Runs at the range start for the form of `mix` (`audit2/comb.ozen`, `comb2.ozen`, `list1.ozen`, `sx2/m.ozen`,
  `m2.ozen`): an action with `combine: true` and `x: Food` becomes a `combine` node of `0 s` and its own step leaves
  the IR; `xs: [Food]` refuses one food with `TYP015`; an action with `xs: [Food]` and no `combine: true` has no
  input in the IR, and its foods give `LIN005`.
- Goldens (review plan2's script rerun): 1412 inputs, 1320 outputs; 557 inputs touch the vocabulary of this plan
  (286 name the axes, a conversion, `Allergen(` or `boilWater`; 164 files hold 250 identity user actions; 187 call an
  identity action of the std); 233 outputs print a state, 179 of them `shape` or `prep`; 14 print `Water<doneness`;
  121 inputs use `until:`; 11 have `allow`/`warn`/`deny` lists; 28 use `picks`. `Allergen(` is in 18 outputs and 9
  inputs (goldens and samples); 60 `.ozen` files name `cookRice`, `CookedRice`, `whip` or `WhippedCream` (18 of them
  `whip` or `WhippedCream`, among them `samples/menuD`); 16 name `boilWater`; 11 call `toss` (25 tracked files name
  it with the documents and the std). The values written for `shape` and `prep` in tracked `.ozen` files are `cut`
  (39), `peeled` (14), `washed` (11), `whole` (9), `soaked` (6), `inShell` (3), `pureed`, `cracked`, `salted` (2
  each), `beaten` and the typos `grated`, `shaved`, `peeld`, `cutt`, `washd`, `scrubbed`, `to`, `style` (1 each).
- User conversions at the range start: 27 actions whose output names another type: `-> Paste` 7, `-> Mixture` 5,
  `-> CookedRice` 4, `-> WhippedCream`, `SafePaste`, `RiceCake`, `Patty`, `Nothing`, `Butter`, `Batter` 1 each (and
  the std's `combine`, `cookRice`, `whip`); 12 of them take a list or two foods.
- `stdlib/prelude.ozen` (829 lines): the axes at `:20`–`:24` (`shape` `:22`, `prep` `:23`), `enum CutStyle` `:25`,
  `enum Cue` `:35` (with `boiling`), `trait Noodle` `:42`, `trait Refrigerated` `:50`, `Frozen` `:51`,
  `Allergen(kind: AllergenKind)` `:52`, 40 ingredients of which 38 have an `axes:` line (13 of them `axes: []`), 8
  ingredients with `Allergen(` (`Naan` and `CurryRoux` with two), `SteamedNoodles` `:282`, `Egg` `:370` (`initial: {
  shape: inShell }`), `WhippedCream` `:518` (`Dairy, Refrigerated, RawEdible`, no `Allergen`, no `Liquid`), `Water`
  `:570`, `CookedRice` `:577`, the 33 actions at `:590`–`:752` (`loosen` `:612`, `cut` `:620`, `cookRice` `:634`,
  `boilWater` `:674`, `mix` `:696`, `toss` `:701`, `whip` `:706`, `combine` `:749`), the four properties at
  `:825`–`:828`. `plate`, `store`, `discard`, `clean` and `wipe` have no output.
- `core/src/sema.c` has 10,241 lines (review plan2: 10,031); the functions moved since `eb381bd0`: `initial_value`
  `:880`, `finer_enum` `:2075`, `value_args_match` `:2214`, `satisfies_alt` `:2257`, `satisfies_at` `:2339` (declared)
  and `:2364` (defined), `output_satisfies` `:2406`, `leaf_effects` `:2443` (the literal `"size"` at `:2500`),
  `effects_lost` `:2582`, `check_food_arg` `:4507`, `ordered_output_arg` `:4594`, `apply_until` `:4705`,
  `call_action` `:5101` (the conversion at `:5424`), `effect_reaches` `:9285`, `check_contradictions` `:9342`,
  `ozni_sema_check_axes` `:9387`, `check_output` `:9629`, `ozni_sema_check_definitions` `:10048`. `Allergen` is read
  at `:1856` (the text `Allergen(`), `:1865`, `:1892`, `:3913`, `:3922`, `:4002`, `:9722`. Requirements call the
  matching with mode 0 (no value arguments); result types with `MATCH_ARGS`. `!=` on an axis a food lacks holds
  (`:2281`). `core/src/annotations.def:30`, `:33` hold the text `"time"`.
- `core/src/sema_int.h:28`: `axis_kind` is `AX_TAGGED`, `AX_ORDERED`, `AX_SET`. `core/src/parse.c:1945`–`:1968`
  parses `axis` and `enum`; `:1958` accepts the words `ordered` and `set`. `core/grammar.ebnf:108`: a state argument
  is `IDENT (':' | '>=' | '<=' | '!=' | 'has') sum`, so `soaked(time >= 30 min)` already parses (probe 08).
- `core/src/defcheck.c:87` reports `TYP035`; its message in `phrases/en.ftl` and `ja.ftl` tells the user to write
  `Allergen(…)`, and `renderers/test/jc-diag-kinds.test.mjs:32`, `:42` pin that text.
- `core/src/fields.def` has `action.combine` and `action.structural` (BOOL), `kind.props` with `washTime`,
  `wipeTime`, `runTime`, `preheatTime`, and no `vessel.props`. `core/src/lang_items.def` names `shape` and its value
  `cut`, and the four properties, read at `plan.c:95`, `:876`, `:1021` and `sema.c:4174`.
- `core/src/removed.def` has 17 rows (`PARALLEL` to `HEATING_CALL`), kinds `BLOCK`, `TOKEN`, `CLAUSE`, `FIELD`, `CALL`.
- The registry ends at `TYP037`; `core/tests/diag-retired.txt` lists 9 codes.
- `scripts/layer-exceptions.txt` has four lines marked `P2` (`ASM007` and `MAC001` in `plan.c`, `SCH012` and `SCH002`
  in `sema.c`) and one marked `P3`; its comment names "PLAN (P2 to P5)"; `scripts/check-layers.py:20` accepts
  `P2`–`P5`.
- `NAM017` for an unknown name in the options is reported by `core/src/levels.c:287` without a position, and only
  when the options are chosen.
- The definitions' schema (`schemas/result.schema.json`): a parameter of a signature is `name`, `type` (an object of
  `$defs/type`: `text`, `name` and more) and `default`; an axis's `ordering` is a free string; an `alts` entry's `op`
  is a free string; the record's origins include `definition`.
- `renderers/tools/phrases-check.mjs:23`–`:40` wants a key for each action, ingredient, vessel, property, alias, part
  and diagnostic, and none for the values of an axis.
- `scripts/rules_core.py:88`–`:89` (`G-CORE-ESTIMATES-SEPARATE`) forbids `nominalCutSize` under `stdlib`.
- `spec/coverage/concept-relations.yaml:46`, `:49`, `:50` relate `cookRice`, `peel` and `fry` to `prep` and `shape`
  (`G-STD-LISTS`); `spec/sources/search-log.yaml:299`, `:482` name `property.soakTime` and
  `property.tablewareWashTime` (`G-STD-SOURCES`, `G-STD-PROVENANCE`).
- `site/index.html` (checked by `G-DOCS-SITE`) shows `axes: ripeness, shape`, `x<shape: cut(biteSize)>` and
  `Rice<prep has washed>`, escaped as `&lt;`; review plan2's list of documents did not name it.
- `spec/vocab/` names `shape` and `prep`; it is frozen (`G-VOCAB-FROZEN`), and no gate compares it with the std
  (`tools/vocabcheck` reads neither `stdlib` nor a prelude).
- `scripts/red-first-exceptions.txt` lists the commits whose new tests were green when added, with a reason each.
- The tag `v0.3.0` exists and `VERSION` is `0.3.0` (review plan2 found no tag).
- The not-run goals of `scripts/goals.sh --push-local` on this machine are the 11 lines of §9 (tools of CI only).

### 3.1 To confirm at the start of a phase

- P1-2: the functions of D23 move without a cycle of `static` helpers between `sema.c` and `state.c`; a helper that
  both need is declared in `sema_int.h`. If the move of `call_action` drags the IR recording with it, `call_action`
  stays and only its state part moves; the list of `G-CORE-STATE` names what moved. (Confirmed in P1-2:
  `call_action` stays; 38 functions moved, listed in `scripts/state-functions.txt`; the functions both files call
  are external and named `ozni_sema_*` (`G-API-EXPORTS` wants the prefix), and the small helpers both need are
  `static inline` in `sema_int.h`. `sema.c` went from 10,241 to 9,058 lines, `state.c` has 1,149.) P1-3 and P1-4: the value
  arguments are a list `value_args` of `value_arg` (the name from the axis value's declaration, the value, whether
  the caller wrote it, whether it is still unread text); the matcher is `ozni_sema_matches` with the flags
  `MATCH_ARGS`, `MATCH_RESULT` and `MATCH_NO_TYPE`, and `scripts/state-functions.txt` marks it `matcher` and its
  helpers `part`. P1-5: the `SCH012` of an `[unstated]` time is kept in a small table of the call
  (`unstated_times`) that the schedule layer reports before the `until:` requests, not in the requests of D18,
  because a new kind of request would mix with the `until:` ones and could change their order; `MAC001` of the
  schedule's steps is reported by `ozni_limit_steps` in `core/src/limits.c`, called by `dish.c`.
- P5-2 (found in P1-6): the codemod's `waits` rewrite touches 165 golden files and 225 actions, not 164 and 250: of
  the 263 actions written `-> x`, it leaves out the 37 with two or more food arguments, the one with `combine: true`
  and the one with a list argument, as D14 counts them as in and out.
- P5-4: how many pairs of user actions in one golden become `TYP039` after the codemod of D8 (actions with the same
  `uses` and no effect but `waits`); each pair is merged into one action in that golden, and the count is written
  here.
- Found in Phase 2: `spec/coverage/concept-lists.yaml` and `concept-relations.yaml` are read by the frozen
  `tools/vocabcheck` and its unit tests against the frozen `spec/vocab`, so they cannot gain the new axes (S91); the
  std's concepts that the vocabulary lacks are listed in `spec/coverage/std-lists.yaml` and `std-relations.yaml`, a
  second row of `G-STD-LISTS` (P2-6), and P5-1 moves the relations of `cookRice`, `peel` and `fry` there.
- Found in Phase 2: the definitions give a `type` no fields, so `phrases-check.mjs` takes the fields of S33 from the
  types of an empty program (`--emit types`: the kitchen, the options, each equipment and vessel), which the new
  subcommand `types` of `scripts/rules_build.py` writes to `build/types.json` for `G-STD-PHRASES` (P2-6).
- Found in Phase 2: the message of `TYP035` is a phrase of the renderers, and no context of `compare-outputs.py`
  renders it, so `safety/trait-angle-other` has no changed output; `renderers/test/sx-diag-kinds.test.mjs` holds S28
  (P2-3). The new fields `waits` and `joins` change `debug fields` (`<global> | debug.fields`), which §4.8 did not
  list (P2-2).
- Decided in Phase 2 by recommendation: `<…>` on a supertrait is read when the trait declares parameters, in
  `(…)` or in `<…>` (P2-3); `lacks` on an axis that is not a set is `TYP013` in a requirement with the arguments the
  axis and `lacks ITEM` (P2-2); an unknown name in the options is `NAM017` for every options block of the program's
  own modules, and a user's unit named like a std definition that is not a unit stays `NAM006` (P2-4, P2-5).
- Found in Phase 3: the flag `MATCH_ARGS` is gone, since a requirement reads its value arguments as a result type
  does, and `ozni_sema_matches` returns a verdict (`MATCH_HOLDS`, `MATCH_SOME`, `MATCH_FAILS`) instead of a bool; a
  `value_arg` holds its slot of the declaration in place of the mark of unread text, because an effect now reads its
  literal and named value arguments (P3-1, P3-2). A possible verdict marks its diagnostic `possible`, which the levels
  of C2 already raise to a warning with `--strict`, so `core/src/levels.c` did not change (P3-2). No existing golden
  changes its verdict; the alias `Komagire`, whose value argument is written by name, prints `cut(biteSize)` where it
  printed `cut()` (§4.8).
- Decided in Phase 3 by recommendation: a bare name in a value argument that is not a value of the slot's enum, nor in
  an effect a parameter of the action, is `NAM001`, and so is one in a slot of a quantity unless it names a
  definition; the definitions' check covers the requirements, result types and effects of actions, recipes, menus
  and aliases (P3-1). A value of another dimension is reported by `TYP001` alone and not compared; a value the food
  does not carry or does not know is possible; a comparison on an enum slot is not judged; a comparison with a
  written range uses its lower end for `>` and `>=` and its upper end for `<` and `<=`; a possible requirement does
  not make the argument unfit and suggests no fix (P3-2).
- Found in Phase 4: with D12, a heating action on water alone, or on a mixture whose foods have no doneness, is
  `TYP027`, and a result type or requirement `doneness: done` on a mixture fails for its water. 107 golden input files,
  five CLI tests and the renderer tests heated water as a filler for another subject, so they heat dashi (which keeps
  doneness), and the reference's examples boil water with `boilWater`; the schedule names the stage of water `-` (P4-1).
- Found in Phase 4: the codemod's `types` rewrite moves shape and prep in one pass, and its `axes` rewrite drops them from
  an ingredient, so P4-1 left the 40 inputs that name them to P4-2 (`--only axes,temp,types`), the std's ingredients kept
  shape and prep beside the new axes until P4-2, and P4-2 moved the std's actions of prep by the first table of D24 with
  those of shape; P4-3 gave them D24's effects. The codemod reads no `lacks` (two inputs moved by hand), and its conversion
  rewrite also moved the three inputs whose actions convert one food to `CookedRice`, since an output naming an alias is
  `NAM001`.
- Found in Phase 4: once every food has `form` and `surface` (D24) and soak leaves it wet, seven goldens lost their subject
  (an effect lost on milk, `!=` on a set, a result type of a soaked food, the user's actions named `shell` and `skin`);
  each keeps it by a change of its input named in the commit. With two calls of `mix`, `safety/allergen-bowl` needed a
  rest before its second mix to keep the wash after the allergen.
- Found in Phase 4: the definitions give a type no fields, so the defaults moved by D20 are seen by neither
  `G-STD-SOURCES` nor `G-STD-PROVENANCE`; the search log names them `type.EquipmentSpec.soakTime` and
  `type.VesselSpec.washTime`. The record has no slot for a value of a kitchen or of the options, and the properties gave
  no `ASM007`, so S67 holds as no `ASM007` and no slot (`record/property-default-origin`). The frozen
  `spec/vocab` still reads `actions.toss.time`, which the search log keeps. The relations of `cookRice`, `peel` and `fry`
  moved to `std-relations.yaml` in P4-2, not P5-1, when their states moved, and `concept-lists.yaml` lost `toss` and the
  ingredient `CookedRice`, which `std-lists.yaml` lists as an alias with `WhippedCream`.
- Decided in Phase 4 by recommendation: `@source` may stand on a field of a type; a kitchen writes `smallTools` as a field
  (a row of `core/src/fields.def`); the schedule takes the soak of each unit from its entry; the phrases of the four
  properties become phrases of the four fields (P4-5).
- Found in Phase 5: a name `shape` or `prep` that resolves to no axis was `NAM001` in the requirements, effects,
  `axes:` and `initial:`, and nothing in an alias or a result type; the row reports `SYN018` in all six places. Of the
  conversion goldens of §4.8, `composite/convert-cooked` moved to `removed/conversion`, `composite/convert-traits`,
  `silent/convert-hazard` and `actiondef/convert-no-args` take two foods to keep their subjects, `defs/name-output` and
  `actiondef/out-undefined` name no defined type and keep `NAM001`, and `composite/convert-state` and
  `silent/convert-allergen` hold no conversion since P4-3. `debug options` wrote the options' lists as strings and now
  writes names; the phrases of the values of `shape` and `prep` went with the axes (P5-1).
- Found in Phase 5: of the goldens §4.8 named for D26, `defs/fields-known`, `defs/fields-sort` and
  `defs/name-param-requirement-forms` have `combine: true` (written `"yes"` in `fields-sort`, which reads as on) and the
  list of `defs/kind-params` holds a dirt, so they do not change; `defs/fields-forms` and `record/default-food` do (P5-2).
- Found in Phase 5: the codemod's `waits` rewrite marks 248 actions in 176 golden inputs at P5-3 (Phases 2–4 added
  goldens since P1-6); 10 actions with `steps` were left unmarked (D14). The samples have no action of their own.
- P5-4: 23 pairs of user actions in 21 goldens became `TYP039`: 21 by the marks of D8 (13 in the 11 `serve/use-within-*`
  goldens), `sched/objective-order`'s two heating actions that differ only in `takes`, and the pair that P5-1 made in
  `composite/convert-traits`. 19 pairs in 17 goldens are merged into the earlier action, which takes its time as a
  parameter where the two took different times; in the 4 whose subject is the pair or each action's own errors
  (`actiondef/source-takes`, `api/local-not-listed`, `defs/local-same`, `silent/takes-undefined`) the later action gets
  another tool or a state. Three user copies of the std's `combine` and `discard` (`actiondef/takes-not-needed` and two
  goldens of Phase 5) lose `structural: true` or use another tool.
- Found in Phase 5: with D24 every food but `Water` has `form`, so `whip` reaches the sugar of probe 06 and its
  `TYP006` stays; D-2 is pinned by `cookRice` of soaked rice with salt, which has no `doneness`, and no existing golden
  changes (S85, P5-5).
- Decided in P6-4 by recommendation: a slot of type `Food` holds the type of the food given to it, and a written name
  holds for that type or a trait of it; the code of a slot written twice is `NAM014` (`duplicateArgument`; `NAM013` is
  `unknownArgument`); a name in a slot of a quantity is read only when it names a `property` whose value is a
  quantity, since a definition is not a value elsewhere in the language either; `has` on an axis that is not a set is
  not judged at a call once the definition reports it; D-3 decides "visible in one scope" by resolving both names from
  each module, so a pair seen only qualified (`jp.x`) is not compared; the related span of `TYP039` has the kind `via`,
  the only kind `schemas/result.schema.json` allows (S94); the settings page shows `smallTools` beside the kitchen's
  blocks.
- Found in P6-4: a `buy` in the body of a recipe or a menu writes a type whose states the definitions' check does not
  read (`buy Carrot<form: pieces(wat, 3 kg), nosuch: x>` gives no diagnostic); the bodies are left to the check of the
  calls, and §5.3 answers it with finding 23.

---

## 4. Behaviour

### 4.1 Refresh (R, no output changes) and the tools

- **S1** The functions of D23 are defined in `core/src/state.c` and not in `core/src/sema.c` (`G-CORE-STATE`).
- **S2** `core/src/state.c` has a line in `scripts/layers.txt` with the layer `check`.
- **S3** No code of `core/src/state.c` or `core/src/sema.c` names a value argument by a literal (`"size"`, `"style"`,
  `"time"`, `"with"`): the arguments of an axis value are a structured list taken from the axis's declaration
  (`G-CORE-STATE`).
- **S4** The printed text of a state with value arguments is the same as at the range start (`shape: cut(dice,
  10 mm)`).
- **S5** One function matches a food against a type for both a requirement and a result type; its callers differ only
  in the flags they pass (`G-CORE-STATE`).
- **S6** Every output of the goldens and samples is the same at the end of Phase 1 as at the range start (`G-SX-SAME`
  with no `Changed output:` line).
- **S7** `scripts/layer-exceptions.txt` has no exception marked `P2`, and `scripts/check-layers.py` refuses the mark
  `P2`.
- **S8** `ASM007` is a code of the schedule layer in `core/src/diag_layers.def`, and `SCH002` a code of the check
  layer.
- **S9** `MAC001` is reported from no file of the schedule layer, and `--max-steps` counts the same steps as at the
  range start (`limits/steps-exact` passes at 47 and fails at 46).
- **S10** The `SCH012` of an `[unstated]` time is reported from the schedule layer only, with the same position and
  argument as at the range start.
- **S11** The codemod applied to its own output changes nothing.
- **S12** The codemod leaves a file without the old vocabulary byte for byte unchanged, and an empty input gives an
  empty output.
- **S13** `--only REWRITE` applies the named rewrites and no other.
- **S14** `compare-outputs.py --base-inputs DIR` runs the first build on `DIR/PATH` and the second on `PATH`, and
  compares the outputs of the pair.
- **S15** An input that exists only under the second tree is run by both builds on that copy.
- **S16** An input that exists only under `DIR` is reported as `removed` unless a `Changed output:` line names it.

### 4.2 Additions (A)

- **S17** `axis temp : level { … }` is accepted (probe 03 gives no `SYN003`).
- **S18** An effect on a `level` axis sets the value, lower than the current one included (`chill` after `warm`
  gives `temp: chilled`).
- **S19** A requirement `temp >= hot` on a `level` axis compares by the order of the values.
- **S20** `until: temp >= hot` is `TYP023`, and `until: boiling` still names the cue.
- **S21** `waits: true` and `joins: true` in an action body are accepted and change neither the IR nor the schedule;
  a non-boolean value is the field's type error.
- **S22** An effect `surface lacks wet` removes `wet`; a requirement `surface lacks wet` holds only when `wet` is
  absent.
- **S23** `lacks` on an axis that is not a `set` is `TYP028` (`effectForm`) in an effect and `TYP013` in a
  requirement.
- **S24** A parameter named `level`, a recipe named `waits` and a field named `lacks` keep working.
- **S25** `trait Allergen<kind: AllergenKind>` is the std's declaration, and `ingredient UdonB : Noodle,
  Allergen<wheat>` carries the allergen `wheat` into the IR (the existing golden `safety/allergen-angle` changes).
- **S26** A menu for a person allergic to wheat that uses `UdonB` gives `SAF004`.
- **S27** A food with `Allergen<wheat>, Allergen<milk>` carries both allergens.
- **S28** `<...>` on a supertrait that declares no type parameter (`Noodle<x>`) is still `TYP035`, and its message
  names the form `Allergen<…>`.
- **S29** `allow: [vagueAmount]` (a name) is accepted and acts as the string did.
- **S30** An unknown name in `allow`, `warn` or `deny` is `NAM017` at the name, also when the options are not chosen.
- **S31** A recipe named `min` gives no `NAM006` and no `NAM011`, and `5 min` in it is five minutes.
- **S32** The definitions list the axes `form`, `skin`, `shell`, `surface`, `hydration` and `temp` with their kinds
  and values.
- **S33** Every value of an axis of the std, every alias and every field of `Kitchen`, `Options`, `EquipmentSpec`
  and `VesselSpec` has a phrase in `phrases/en.ftl` and `ja.ftl`, and `renderers/tools/phrases-check.mjs` wants them
  (`G-STD-PHRASES`).
- **S34** The signature of an action whose output raises an `ordered` axis lists the parameter `until` in the form
  of D19; the signature of `wash` does not; the renderer shows no `until` argument for a step.
- **S35** At the end of Phase 2 the only differing outputs are those §4.8 lists for Phase 2.

### 4.3 Value arguments (M1)

- **S36** A value argument whose name the axis value does not declare is `NAM001` in a requirement
  (`soaked(nosuch)`, probe 08) and in a result type (`cut(nonsense)`, probe 09).
- **S37** A value argument of another dimension (`30 kg` for a size) is `TYP001`, in a requirement and in a result
  type.
- **S38** A requirement `pieces(julienne, 2 mm)` refuses a food cut to `dice, 30 mm` with `TYP006` (probe 08 passes
  today).
- **S39** A result type `pieces(dice, 20..40 mm)` accepts a food cut to `30 mm` (probe 29).
- **S40** A food whose size is `25..35 mm` against `pieces(dice, 30..40 mm)` gives `TYP019` as an info.
- **S41** With `--strict`, the possible violation of S40 is a warning.
- **S42** A requirement `soaked(time >= 30 min)` refuses rice soaked `3 s` with `TYP006` (probe 08).
- **S43** The same text as a requirement and as a result type gives the same verdict on the same food (probe 22).
- **S44** A value argument written by name gives the same verdict as by position (`size: 30 mm`, `style: dice`).

### 4.4 The std's vocabulary (M2)

- **S45** Every std ingredient has the axes of D24, and `debug std-check` gives no `TYP027`.
- **S46** `season(oil, with: pepper)`, `cream |> whip` and `dissolve(miso)` give no `TYP027`.
- **S47** A codemodded state with a value the axis lacks (`form: grated`) keeps its `TYP013`.
- **S48** A peeled onion cut to dice passes the requirement of an action that wants `skin: removed` (probe 01).
- **S49** `cut` refuses a whole onion with `skin: intact` with `TYP006`.
- **S50** `cut` accepts a whole food that is `SkinEdible` with `skin: intact`, and a food already in `pieces`.
- **S51** `cut` refuses an egg in its shell (`shell: intact`).
- **S52** `crack` wants `shell: intact` and gives `shell: open`; `beat` wants `shell: open` and gives `form: blended`.
- **S53** `peel` of a boiled egg gives `shell: open`.
- **S54** `drain` wants `surface has wet` and gives `surface lacks wet`, so a second `drain` is `TYP006` (probe 02).
- **S55** `soak` gives `surface has wet`, so `soak` then `drain` passes.
- **S56** `cookRice` gives `x<doneness: done>`; rice cooked by `boil` and by `cookRice` both match `CookedRice` and
  `Rice<doneness: done>` (probe 07).
- **S57** A bought `CookedRice` is printed `CookedRice<doneness: done>` and converts its amount with `Rice`'s props.
- **S58** `whip` gives `x<form: foam>`, which matches `WhippedCream`.
- **S59** `WhippedCream` carries the allergen `milk`.
- **S60** Each of these std actions has the effect of D24: `loosen`, `drain`, `dissolve`, `warm`, `mix` (`joins`),
  `season`, `chill`, `rest` (`waits`), `layer` (place); and `plate`, `store`, `discard` are places by having no
  output.
- **S61** `toss` is not an action of the std, which has 32 actions.
- **S62** `boilWater` gives `Water<temp: boiling>`, and `Water` has no `doneness` (probe 21).
- **S63** `simmer([water, c], until: doneness >= done)` targets `c` whichever comes first (probe 16).
- **S64** A food of the std starts at `temp: chilled` when `Refrigerated`, `frozen` when `Frozen` and `room`
  otherwise; `SteamedNoodles` starts `form: clumped`.
- **S65** A kitchen that writes none of the moved fields gives the same schedule as at the range start.
- **S66** A kitchen entry that writes `soakTime` or `washTime`, and options that write `longWait`, override the
  default for that entry or run.
- **S67** A kitchen that writes none of the moved fields gives no `ASM007` for their defaults and no slot of the record
  for them, as the properties gave none (§3.1, Phase 4).
- **S68** A user's `property soakTime` (and the other three names) gives no `NAM024` (probe 12).
- **S69** An effect does not depend on a time argument: `fry(x, 10 s)` and `fry(x, 10 min)` give the same state
  (D-6).

### 4.5 Removal and the rules of the definitions (M4)

- **S70** The axis `shape` in a type, an effect or a requirement is `SYN018` naming `form, skin, shell`.
- **S71** The axis `prep` is `SYN018` naming `surface, hydration`.
- **S72** A user's own `axis shape` is accepted and used as an axis.
- **S73** `Allergen(wheat)` as a supertrait is `SYN018` naming `Allergen<wheat>`.
- **S74** A conversion of one food (`-> CookedRice`, `-> RiceCake`) is `SYN018`.
- **S75** An output that names another type is accepted with `structural: true`, `combine: true` or two food
  parameters (`combine`, `mixBatter(x, y) -> Batter`).
- **S76** A `[Food]` parameter of an action without `combine: true` is `TYP028` at the parameter.
- **S77** A string in `allow`, `warn` or `deny` is `SYN018`.
- **S78** A call of `toss` is `SYN018` naming `mix`.
- **S79** An action whose declaration shows no effect (D14) is `TYP038` at its name (probe 04's `noop`).
- **S80** An action with `waits: true` and no other effect gives no `TYP038`.
- **S81** An action with `combine: true`, `joins: true`, a tuple of parts, two food parameters, no output, or a
  `Vessel` in `uses`, and no state effect, gives no `TYP038`.
- **S82** Two actions with the same parameters, output, `uses`, `leaves` and marks are `TYP039` at the later one
  (probe 05's `stir` against the std's `mix`).
- **S83** Two actions that differ only in `takes` are `TYP039`; two that differ in `uses` or in a variant's `uses`
  are not.
- **S84** A user's action that overrides a std action by its name is `NAM006`, not `TYP039`.
- **S85** The requirement of an action with a state effect is checked on the reached leaves only:
  `cookRice([soaked, salt])` gives no `TYP006` for the salt, which has no `doneness`; `whip([cream, sugar])` keeps its
  `TYP006` (probe 06), since the sugar has `form` by D24 (§3.1).
- **S86** The requirement of an action with no state effect is checked on every leaf: `layer` of a mixture that holds
  an egg in its shell gives `TYP006` for the egg.
- **S87** No tracked `.ozen` file outside `tests/golden/removed` and `tests/golden/silent` gives `SYN018`
  (`G-CORE-CURRENT-SYNTAX`).
- **S88** `debug std-check` of the bundled std gives no `TYP038` and no `TYP039` (`G-STD-CHECK`).

### 4.6 Documents and lists

- **S89** `reference/language.md` describes `level`, `lacks`, `waits`, `joins`, the four kinds of effect, D-1 to
  D-5, D26 and the rows of D15; its examples run (`G-DOCS-EXAMPLES`).
- **S90** `reference/std.md`, `reference/ai-guide.md`, `docs/concept.md` and the unescaped text of
  `site/index.html` name no `shape` or `prep` axis (`G-DOCS-SITE` runs the site's examples).
- **S91** `spec/coverage/concept-lists.yaml` and `concept-relations.yaml` name the new axes and not `shape` or `prep`
  (`G-STD-LISTS`).
- **S92** The ids of `spec/sources/search-log.yaml` name the new places of the moved properties (`G-STD-SOURCES`,
  `G-STD-PROVENANCE`).
- **S93** `core/src/diag_codes.def` holds the two lines of D14, `core/tests/diag-names.txt` their names,
  `phrases/en.ftl` and `ja.ftl` a message for each, and `renderers/lib/names.mjs` their argument kinds.

### 4.7 Boundaries

- **S94** `schemas/`, `bindings/`, `VERSION` and `stdlib/package.ozen` do not change in the range.
- **S95** Every output that differs between the range start (on its inputs) and `HEAD` (on its inputs) is a
  `- Changed output:` line of §9, and every such line differs (`G-SX-SAME`).
- **S96** `build` of `samples/T1` and `check` of the golden input C2 timed take at most 1.5 times as long at `HEAD` as
  at the range start (`G-SX-TIME`).
- **S97** No std definition holds estimates data (`G-CORE-ESTIMATES-SEPARATE`), and `estimates/` does not change in
  the range.

### 4.8 The changed outputs (predicted; §9 holds the lines)

| Golden or context | Change | Phase | S items |
| --- | --- | --- | --- |
| every context of the definitions' paths (`check.emit-definitions`, `check.emit-all`, the masks, `debug.definitions`, `render`) | the new axes and fields, the signatures with `until`, then the removed axes, `toss`, the moved properties, the aliases, `TYP038`, `TYP039` in the registry | 2, 4, 5 | S32–S34, S93 |
| `safety/allergen-angle` | no `TYP035`; the allergen is carried and `SAF004` appears | 2 | S25, S26 |
| `safety/trait-angle-other` | the message of `TYP035` names `Allergen<…>` (text paths that render messages) | 2 | S28 |
| `defs/name-param-requirement` | `NAM006` infos for the user's actions `shell` and `skin` | 2 | D25 |
| goldens of the options with names (after P4-6, 11 inputs) | `NAM017` at the name | 2, 4 | S29, S30 |
| new goldens of Phase 2 (about 12) | one or more per new form | 2 | S17–S31 |
| goldens with value arguments in requirements or result types (counted at P3-1: no existing golden changes its verdict; the 8 new goldens of `typeargs/`) | new `NAM001`, `TYP001`, `TYP006`, `TYP019`; possible violations as infos | 3 | S36–S44 |
| `defs/kind-food-type` (`debug.steps`) and the samples `menuA` (`yakisoba`) and `menuD` (`dinner`), which print the alias `Komagire` | `cut(biteSize)` where `cut()` was printed: a value argument written by name is read | 3 | S44 |
| the 179 outputs that print `shape` or `prep`, and the others that print a state (233 in all) | the states printed with `form`, `skin`, `shell`, `surface`, `hydration`, `temp` by D24 | 4 | S45–S64 |
| goldens where a washed food is drained before a requirement of `prep has washed` (none at P4-3; `egg/ne-set` and `result/alias-type`, where soak now leaves the food wet, drain it to keep their subject) | `TYP006`: `surface has wet` no longer holds after `drain` | 4 | S54 |
| the goldens and samples with `cookRice`, `CookedRice`, `whip`, `WhippedCream` (60 inputs) | the result is `Rice<doneness: done>` or `Cream<form: foam>`; `TYP019` of probe 07 gone; a bought `CookedRice` uses `Rice`'s props; `WhippedCream` carries `milk`, and `TYP014` where a foam is plated on a vessel without `HoldsLiquid` | 4 | S56–S59 |
| the 14 outputs with `Water<doneness` and the inputs with `until:` that print a target | `Water<temp: boiling>`; the target of `until:` is the food, not the water | 4 | S62, S63 |
| the goldens that heated water alone or with foods without doneness (107 input files; §3.1) | the input heats dashi; the outputs differ by the name, and the schedule names the stage of water `-` | 4 | D12 |
| `langitems/reserved-each-kind` (`linear/unused-non-food` binds `soakTime` with `let`, which was never `NAM024`, and does not change) | no `NAM024` for the four properties | 4 | S68 |
| goldens whose inputs call `toss` (10, and `samples/menuD`) | the step is `mix`, with its time `0.5..2 min` | 4 | S61 |
| goldens with `Allergen(` (18 outputs) | the IR prints `Allergen<wheat>` | 4 | S25 |
| goldens of the identity actions of the std that print a state (about 40–80) | the effects of S60 appear | 4 | S60 |
| `silent/*` and `removed/props-hardness`, `removed/props-heating`, whose inputs name `shape` in `axes:` | the codemod rewrites them; the printed states follow D24 | 4 | S47 |
| goldens whose subject is a conversion of one food (`composite/convert-cooked`, `composite/convert-traits`, `composite/convert-state`, `defs/name-output`, `actiondef/out-undefined`, `actiondef/convert-no-args`, `silent/convert-hazard`, `silent/convert-allergen`) | at P5-1: `convert-cooked` moved to `removed/conversion`; `convert-traits`, `convert-hazard` and `convert-no-args` take two foods; the other four do not change (§3.1) | 5 | S74 |
| goldens with a `[Food]` parameter without `combine: true` (counted at P5-2: `composite/convert-list`, `defs/fields-forms`, `record/default-food`; the others named in the first draft have `combine: true` or a list of a dirt) | `TYP028` at the parameter | 5 | S76 |
| goldens where a leaf not reached had `TYP006` (counted at P5-5: none; the sugar of `whip` has `form` by D24) | none changes; the new `composite/reach-whip` and `composite/reach-place` | 5 | S85, S86 |
| `removed/*` goldens added for D15 (6, and `removed/conversion` moved from `composite/convert-cooked`); `defs/kind-params` and `modules/import-shadows-axis`, which named the std's `prep`; `<global> \| option.long-forms` (`debug options` writes names) | `SYN018` with the replacement | 5 | S70–S78 |
| new goldens of D-1 and D-3, the 176 inputs that the codemod marks with `waits: true` (positions), and the goldens of §3.1's merged pairs (step names) | `TYP038`, `TYP039` | 5 | S79–S84 |
| `names/unit-recipe-name` (new) | no `NAM006`, no `NAM011` | 2 | S31 |
| the goldens and samples that print a seasoned food (at P6-4) | `coated(Salt)` where the name of the variable was printed | 6 | S98 |
| `actiondef/duplicate`, `actiondef/duplicate-takes` (at P6-4) | the related span of `TYP039` | 6 | S107 |

### 4.9 Found by the audit of P6-4

- **S98** A food given to a value argument whose slot is of type `Food` is held and printed by its type:
  `season(x, with: salt)` gives `surface has coated(Salt)`; a requirement `surface has coated(Salt)` refuses a food
  coated with pepper, and `surface lacks coated(Salt)` holds for it.
- **S99** An item of a set axis is one item for each value of its arguments: two coatings stay two items,
  `lacks coated(Salt)` removes the salt only and `lacks coated` every coating.
- **S100** A value argument past the declared ones is `NAM012` (`arity`) and a slot written twice `NAM014`
  (`duplicateArgument`), in requirements, effects, result types and aliases.
- **S101** A comparison in a value argument of an effect is `TYP028` (`effectForm`).
- **S102** A name in a slot of a quantity that names a `property` with a quantity is read as that value, checked for its
  dimension and compared; a name of another definition there, or a quantity or a property in a slot of a food, is
  `TYP015` (`type`).
- **S103** A comparison on a slot of an enum that is not `ordered` (`pieces(style >= dice)`) is `TYP013` (`axisValue`)
  in a requirement, a result type and an alias.
- **S104** `has` on an axis that is not a set is `TYP013` in a requirement and `TYP028` in an effect, at the
  definition, as `lacks` is, and gives no `TYP006` at a call.
- **S105** A kitchen writes `smallTools` as the list that `type Kitchen` declares (`[Peeler, MixingBowl]`); an unknown
  name is `NAM001`, a name that is not a tool `TYP015`, and names without brackets are `TYP015`.
- **S106** D-3 compares two actions only when one module sees both: two `local` actions of two modules, and two
  actions that no module imports together, are not `TYP039`.
- **S107** `TYP039` gives the position of the earlier declaration as a related span (`via`) in text, JSON and SARIF.
- **S108** `render --kind settings` shows the kitchen's small tools, the defaults of `type Kitchen` checked, and writes
  `smallTools: [...]` in the kitchen text when they change.

---

## 5. Goals

`START` is the range start of §9. The commands run from the repository root, by hand, at the tasks and phase gates
of §6. The last run of `G-SX-SAME`, `G-SX-SURFACE` and `G-SX-TIME` is before the commit that moves this file out of
`plans/` (P6-5).

| ID | Command | Passes when |
| --- | --- | --- |
| `G-SX-LINT` | `scripts/goals.sh --lint` | exit 0, no `FAIL` line |
| `G-SX-PUSH` | `scripts/goals.sh --push-local` | `push-local: N goals, N passed, 0 failed, S not run`, and the `not run:` lines are the 11 of §9 |
| `G-SX-CI` | `scripts/check-ci-green.sh --sha "$(git rev-parse HEAD)" --ref refs/heads/main --wait 2400`, then `gh run list --workflow agents.yml --commit "$(git rev-parse HEAD)"` | both report success for the pushed SHA (for a push of `plans/` only, the `agents.yml` run alone) |
| `G-SX-SAME` | the block below | last line `compare: N contexts, M runs, 0 differ, K allowed, 0 stale` and no `removed` (S6, S35, S95) |
| `G-SX-NO-P2` | `grep -cP '^[a-z]+\t\S+\t\S+\tP2\t' scripts/layer-exceptions.txt; grep -c '"P2"' scripts/check-layers.py` | `0` and `0` (S7) |
| `G-SX-SURFACE` | `git diff --stat START HEAD -- schemas bindings VERSION stdlib/package.ozen estimates` | empty (S94, S97) |
| `G-SX-TIME` | the block below | `time: ok` (S96) |

```bash
SX=plans/ozen-states-effects.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$SX")
w=$(mktemp -d)
scripts/build-plain.sh "$START" "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null
git worktree add --detach "$w/start" "$START" >/dev/null

# G-SX-SAME (S6, S35, S95): the range start's build on its own inputs, HEAD's build on HEAD's inputs
sed -n 's/^- Changed output: //p' "$SX" > "$w/changed.txt"
python3 -B scripts/compare-outputs.py --base-inputs "$w/start" --changed "$w/changed.txt" \
  "$w/base/ozen" "$w/new/ozen" tests/golden samples | tail -n 1

# G-SX-TIME (S96): 5 runs each of build on samples/T1 and of check on the golden input C2 timed; best time of each
big=tests/golden/menus/output-contains.ozen
t() { python3 -c 'import subprocess,sys,time
b=min((lambda s:(subprocess.run(sys.argv[1:],capture_output=True),time.perf_counter()-s)[1])(time.perf_counter()) for _ in range(5)); print(b)' "$@"; }
tb=$(cd "$w/start/samples/T1" && t "$w/base/ozen" build) tn=$(cd samples/T1 && t "$w/new/ozen" build)
gb=$(cd "$w/start" && t "$w/base/ozen" check "$big") gn=$(t "$w/new/ozen" check "$big")
rm -rf samples/T1/out
python3 -c "import sys; a=list(map(float,sys.argv[1:])); print('time: ok' if a[1]<=1.5*a[0]+0.01 and a[3]<=1.5*a[2]+0.01 else 'time: slow %s' % a)" "$tb" "$tn" "$gb" "$gn"
git worktree remove --force "$w/start"
rm -rf "$w"
```

### 5.1 Standing goals this plan adds or changes

| Goal | Gate | What it checks after this plan |
| --- | --- | --- |
| `G-CORE-STATE` (new) | `lint` | S1, S3, S5, through `scripts/rules_core.py state` and its self-test cases |
| `G-CORE-GOLDEN` | `linux` | the goldens of §4.8 and of §5.2: S17–S88 through their inputs |
| `G-STD-CHECK` | `checks` | S45, S88 |
| `G-CORE-CURRENT-SYNTAX` | `checks` | S87: the rows of D15 make every old form in a tracked file fail |
| `G-CORE-LAYERS` | `lint` | S2, S7–S10, through `scripts/check-layers.py` and its self-test |
| `G-CORE-ESTIMATES-SEPARATE` | `lint` | S97 |
| `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, `G-REND-TESTS` | `lint`, `checks` | S93 |
| `G-STD-PHRASES` | `checks` | S33, S93: `phrases-check.mjs` wants a key for each axis value and each field of the four types |
| `G-STD-LISTS` | `checks` | S91 |
| `G-STD-SOURCES`, `G-STD-PROVENANCE` | `checks` | S67, S92 |
| `G-DOCS-EXAMPLES`, `G-DOCS-SITE`, `G-DOCS-REFERENCE` | `checks` | S89, S90 |
| `G-CORE-GRAMMAR` | `checks` | S17, S22: each new rule of `core/grammar.ebnf` is covered by a golden |
| `G-CORE-TABLES` | `lint` | the rows of `removed.def` and `fields.def` against the reference |
| `G-CORE-LANG-ITEMS` | `lint` | the lang items `form`, `pieces`, and the four properties gone (D16, D20) |
| `G-REPO-SELFTESTS`, `G-REPO-SELFTEST-COVERAGE` | `checks`, `lint` | the cases of `compare-outputs.py`, `rules_core.py state`, the layer check and, while it exists, the codemod |
| `G-VOCAB-FROZEN` | `lint` | `spec/vocab` unchanged |

A failing test is not weakened; its cause is found, and a disagreement with §4 is fixed in §4 with its reason.

### 5.2 Self-tests and goldens

| Test | What it decides | Task |
| --- | --- | --- |
| `scripts/test-compare-outputs.sh` cases `base-inputs-pair`, `base-inputs-moved`, `base-inputs-new-only`, `base-inputs-removed`, `base-inputs-removed-listed` | S14–S16 | P1-1 |
| `scripts/test-rules-core.sh` cases `state-defined-in-sema`, `state-literal-arg`, `state-two-matchers`, `state-clean` | S1, S3, S5 | P1-2 |
| `scripts/test-check-layers.sh` cases `plan-p2-refused`, `code-layer-asm007`, `code-layer-sch002` | S7, S8 | P1-5 |
| `scripts/test-migrate-states.sh` cases `axes`, `types`, `typo-value`, `allergen`, `toss`, `conversion`, `options`, `temp`, `waits`, `only`, `idempotent`, `untouched`, `empty-input` | S11–S13, S47 | P1-6 |
| goldens `state/level-axis`, `state/level-effect-lower`, `state/level-compare`, `until/level-axis` (with `until: boiling`) | S17–S20 | P2-1 |
| goldens `actiondef/marks-field`, `state/lacks-effect`, `state/lacks-requirement`, `state/lacks-not-set`, `names/new-words` | S21–S24 | P2-2 |
| goldens `safety/allergen-angle` (existing, changed), `safety/allergen-two`; `safety/trait-angle-other` (existing); renderer test `renderers/test/sx-diag-kinds.test.mjs` | S25–S28 | P2-3 |
| goldens `levels/options-names`, `levels/options-unknown-name` (with and without `--options`) | S29, S30 | P2-4 |
| golden `names/unit-recipe-name` | S31 | P2-5 |
| the definitions' paths of every golden; `G-STD-PHRASES` with the extended check and its case `phrases-check.test.mjs` `axis-value-missing` | S32, S33 | P2-6 |
| golden `actiondef/signature-until`; renderer test of a step of `simmer` | S34 | P2-7 |
| goldens `typeargs/value-arg-name`, `typeargs/value-arg-dimension`, `typeargs/requirement-args` | S36–S38 | P3-1 |
| goldens `typeargs/contained`, `typeargs/partly` (with and without `--strict`), `typeargs/compare-time`, `typeargs/same-text`, `typeargs/named-positional` | S39–S44 | P3-2 |
| goldens `state/axes-reached` (`season(oil, …)`, `cream \|> whip`, `dissolve(miso)`), `state/temp-initial`, `state/boil-water`, `until/water-first` | S45, S46, S62–S64 | P4-1 |
| goldens `state/skin-cut`, `state/skin-cut-refused`, `state/skin-edible-cut`, `egg/shell`, `egg/peel-boiled` | S48–S53 | P4-2 |
| goldens `wash/drain-twice`, `wash/soak-drain`, `state/cooked-rice-alias`, `state/cooked-rice-bought`, `state/whipped-alias`, `state/identity-effects`, `state/effect-time` | S54–S60, S69 | P4-3 |
| `grep -c '^action toss' stdlib/prelude.ozen` is 0 and `grep -c '^action' stdlib/prelude.ozen` is 32; golden `removed/toss` (P5-1) | S61, S78 | P4-4, P5-1 |
| goldens `sched/property-defaults`, `sched/property-override`, `record/property-default-origin`, `langitems/reserved-each-kind` (existing) | S65–S68 | P4-5 |
| goldens `removed/axis-shape`, `removed/axis-prep`, `decl/axis-shape-user`, `removed/allergen-paren`, `removed/conversion`, `composite/convert-several`, `removed/options-string`, `removed/toss` | S70–S75, S77, S78 | P5-1 |
| golden `actiondef/list-param` | S76 | P5-2 |
| goldens `actiondef/effect-missing`, `actiondef/effect-kinds` | S79–S81 | P5-3 |
| goldens `actiondef/duplicate`, `actiondef/duplicate-takes`, `actiondef/not-duplicate-uses`, `actiondef/override-not-duplicate` | S82–S84 | P5-4 |
| goldens `composite/reach-whip`, `composite/reach-place` | S85, S86 | P5-5 |
| goldens `typeargs/coated-food`, `state/coated-twice`, `typeargs/value-arg-count`, `typeargs/effect-compare`, `typeargs/value-arg-definition`, `typeargs/compare-enum`, `levels/small-tools-names`, the additions to `state/lacks-not-set`; project goldens `modules/duplicate-local`, `modules/duplicate-import`; `renderers/test/settings-small-tools.test.mjs` | S98–S108 | P6-4 |
| goldens `typeargs/compare-range`, `typeargs/value-arg-alias`, `state/whipped-plate`, `names/axis-param-names`, the additions to `actiondef/effect-kinds`, `actiondef/effect-missing`, `actiondef/not-duplicate-uses`, `composite/convert-several`, `state/temp-initial`; project goldens `levels/options-file-names`, `modules/options-names`; the std action without an effect and the pair of std actions of `core/tests/unit/stdcheck/stdcheck_test.c` | S18, S24, S30, S36, S37, S40, S42, S59, S64, S75, S79, S81, S83, S88 | P6-4 |

The goldens that are green when added, because they pin a behaviour the plan keeps (S20's cue, S24, S65, S69, S72,
S80, S83's `not-duplicate-uses`, S84, and the six new goldens of the second row of P6-4), are lines of
`scripts/red-first-exceptions.txt` with their reasons (D4).

### 5.3 Coverage

| S | Aspect | Test or goal | Break it by | Task |
| --- | --- | --- | --- | --- |
| S1 | data | `G-CORE-STATE`; `test-rules-core.sh` `state-defined-in-sema` | leave `apply_until` in `sema.c` | P1-2 |
| S2 | data | `G-CORE-LAYERS` (a file of `core/src` without a line fails) | drop the line of `state.c` | P1-2 |
| S3 | data | `G-CORE-STATE`; `test-rules-core.sh` `state-literal-arg` | keep the literal `"size"` in `leaf_effects` | P1-3 |
| S4 | normal | `G-SX-SAME` at the P1 gate (every IR output prints the same) | print the arguments by name | P1-3 |
| S5 | data | `G-CORE-STATE`; `test-rules-core.sh` `state-two-matchers` | keep `output_satisfies` beside the matcher | P1-4 |
| S6 | path | `G-SX-SAME` with no line at the P1 gate | change the order of two value arguments | P1-7 |
| S7 | data | `G-SX-NO-P2`; `test-check-layers.sh` `plan-p2-refused` | keep `P2` in `PLANS` | P1-5 |
| S8 | data | `test-check-layers.sh` `code-layer-asm007`, `code-layer-sch002` | drop a row of `diag_layers.def` | P1-5 |
| S9 | bounds | goldens `limits/steps-exact`, `limits/steps-over`; `G-CORE-LIMIT-PAIRS` | report `MAC001` before the schedule's steps are counted | P1-5 |
| S10 | path | `G-SX-SAME` at the P1 gate; `G-API-ESTIMATES-LAYER` | report the `[unstated]` time from the check again | P1-5 |
| S11 | normal | `test-migrate-states.sh` `idempotent` | add `temp` again when it is already listed | P1-6 |
| S12 | not applied, bounds | `test-migrate-states.sh` `untouched`, `empty-input` | rewrite whitespace of every file | P1-6 |
| S13 | not applied | `test-migrate-states.sh` `only` | ignore `--only` | P1-6 |
| S14 | normal | `test-compare-outputs.sh` `base-inputs-pair`, `base-inputs-moved` | read both inputs from the second tree | P1-1 |
| S15 | path | `test-compare-outputs.sh` `base-inputs-new-only` | report a new input as removed | P1-1 |
| S16 | bounds | `test-compare-outputs.sh` `base-inputs-removed`, `base-inputs-removed-listed` | skip inputs that exist only under `DIR` | P1-1 |
| S17 | normal | golden `state/level-axis` | refuse the word `level` | P2-1 |
| S18 | normal | golden `state/level-effect-lower`; golden `state/temp-initial` (the std's `chill` after `warm`) | treat `level` as `ordered` (raise only) | P2-1 |
| S19 | normal | golden `state/level-compare` | compare `level` values by name | P2-1 |
| S20 | not applied | golden `until/level-axis` (`until: temp >= hot`, `until: boiling`) | accept `until:` on a `level` axis | P2-1 |
| S21 | normal, side effects | golden `actiondef/marks-field` (`waits: true`, `joins: true`, `waits: 3`; IR and schedule) | make `joins` insert a `combine` node | P2-2 |
| S22 | normal | goldens `state/lacks-effect`, `state/lacks-requirement` | read `lacks` as `has` | P2-2 |
| S23 | not applied | golden `state/lacks-not-set` | accept `lacks` on a tagged axis | P2-2 |
| S24 | not applied | golden `names/new-words`; golden `names/axis-param-names` (the meetings of D25) | reserve `level` as a word | P2-2 |
| S25 | normal | golden `safety/allergen-angle` (IR) | report `TYP035` for `Allergen<…>` | P2-3 |
| S26 | path | golden `safety/allergen-angle --options wheatFree` | carry the allergen into the IR but not the menu | P2-3 |
| S27 | bounds | golden `safety/allergen-two` | keep only the first allergen | P2-3 |
| S28 | not applied, docs | golden `safety/trait-angle-other`; `renderers/test/sx-diag-kinds.test.mjs` (both languages) | accept `<...>` on every trait | P2-3 |
| S29 | normal | golden `levels/options-names` | ignore a name that is not a string | P2-4 |
| S30 | path | golden `levels/options-unknown-name` (with and without `--options`); golden `levels/options-file-names` (options of `--options FILE`), project golden `modules/options-names` (an imported module) | report only when the options are chosen | P2-4 |
| S31 | normal | golden `names/unit-recipe-name` | look units up in the global scope | P2-5 |
| S32 | data | `G-SX-SAME` lines of the definitions' paths; `G-STD-LISTS` | leave `temp` out of the std | P2-6 |
| S33 | data | `G-STD-PHRASES`; `phrases-check.test.mjs` `axis-value-missing` | leave a value without its phrase | P2-6 |
| S34 | path, not applied | golden `actiondef/signature-until`; the renderer test of a `simmer` step | list `until` for every action | P2-7 |
| S35 | data | `G-SX-SAME` at the P2 gate, with only the lines §4.8 lists for Phase 2 | change a state's text in Phase 2 | P2-8 |
| S36 | normal | golden `typeargs/value-arg-name` (requirement and result type); golden `typeargs/value-arg-alias` (aliases) | keep mode 0 for requirements | P3-1 |
| S37 | normal | golden `typeargs/value-arg-dimension`; golden `typeargs/value-arg-alias` (aliases) | compare the numbers only | P3-1 |
| S38 | path | golden `typeargs/requirement-args` | match the style only | P3-1 |
| S39 | bounds | golden `typeargs/contained` (`20..40 mm` against `20 mm`, `30 mm`, `40 mm`, `41 mm`) | test equality | P3-2 |
| S40 | bounds | golden `typeargs/partly`; golden `typeargs/compare-range` (a food without the value gives an info) | report a partial overlap as an error | P3-2 |
| S41 | path | golden `typeargs/partly` with `--strict` | leave `--strict` out of the possible verdict | P3-2 |
| S42 | normal | golden `typeargs/compare-time` (`3 s`, `30 min`, `1 h`); golden `typeargs/compare-range` (a range on the right of `>=` and `<=`, `>` at its bound) | ignore the operator | P3-2 |
| S43 | data | golden `typeargs/same-text` | keep a flag that differs between the callers | P3-2 |
| S44 | normal | golden `typeargs/named-positional` | match named arguments by position | P3-2 |
| S45 | data | `G-STD-CHECK` | leave `form` off `Cream` | P4-1 |
| S46 | path | golden `state/axes-reached` | give `form` only to foods that had `shape` | P4-1 |
| S47 | not applied | `test-migrate-states.sh` `typo-value`; the typo goldens keep `TYP013` | map an unknown value to `whole` | P1-6, P4-2 |
| S48 | normal | golden `state/skin-cut` | drop `skin: removed` from `peel` | P4-2 |
| S49 | not applied | golden `state/skin-cut-refused` | drop the `skin` condition from `cut` | P4-2 |
| S50 | path | golden `state/skin-edible-cut` (a carrot whole, and pieces cut again) | refuse `SkinEdible` | P4-2 |
| S51 | not applied | golden `egg/shell` (cut of an egg in its shell) | drop `shell != intact` from `cut` | P4-2 |
| S52 | normal | golden `egg/shell` (crack, beat, crack twice) | leave `shell` unchanged in `crack` | P4-2 |
| S53 | normal | golden `egg/peel-boiled` | drop `shell: open` from `peel` | P4-2 |
| S54 | normal, side effects | golden `wash/drain-twice` | drop `lacks wet` from `drain` | P4-3 |
| S55 | path | golden `wash/soak-drain` | drop `wet` from `soak` | P4-3 |
| S56 | path | golden `state/cooked-rice-alias` (boil and cookRice, both types) | keep `CookedRice` an ingredient | P4-3 |
| S57 | data | golden `state/cooked-rice-bought` (amount in `gou`) | give the alias its own props | P4-3 |
| S58 | normal | golden `state/whipped-alias` | keep `WhippedCream` an ingredient | P4-3 |
| S59 | path | golden `state/whipped-alias --options milkFree`; golden `state/whipped-plate` (`TYP014` on a flat plate, D15) | drop the traits of `Cream` from the alias | P4-3 |
| S60 | data | golden `state/identity-effects` (each action, IR); `G-STD-CHECK` after P5-3 | leave `season` without its effect | P4-3 |
| S61 | data | the two commands of §5.2; golden `removed/toss` | keep `toss` in the std | P4-4 |
| S62 | normal | golden `state/boil-water` | keep `doneness` on `Water` | P4-1 |
| S63 | path | golden `until/water-first` (both orders) | pick the first leaf with any ordered axis | P4-1 |
| S64 | data | golden `state/temp-initial` (`Egg`, `Ice`, `Onion`, `SteamedNoodles`, IR after `warm`); golden `state/temp-initial` (a user's ingredient with `temp` and no `initial:` starts `frozen`, D13) | write `room` for every food | P4-1 |
| S65 | side effects | golden `sched/property-defaults`; `G-SX-SAME` shows no schedule change but the lines of §4.8 | change a default while moving it | P4-5 |
| S66 | path | golden `sched/property-override` | read the default only | P4-5 |
| S67 | not applied | golden `record/property-default-origin`; `G-STD-PROVENANCE` | report `ASM007` for a default | P4-5 |
| S68 | not applied | golden `langitems/reserved-each-kind` | keep the lang items of the four properties | P4-5 |
| S69 | not applied | golden `state/effect-time` | make `fry` raise `browning` with time | P4-3 |
| S70 | normal | golden `removed/axis-shape` | drop the row of `shape` | P5-1 |
| S71 | normal | golden `removed/axis-prep` | drop the row of `prep` | P5-1 |
| S72 | not applied | golden `decl/axis-shape-user` | report the row for a declared axis | P5-1 |
| S73 | normal | golden `removed/allergen-paren` | accept `Allergen(` | P5-1 |
| S74 | normal | golden `removed/conversion` | accept an output that names another type | P5-1 |
| S75 | not applied | golden `composite/convert-several`; `G-STD-CHECK` (`combine`); golden `composite/convert-several` (an optional food as the second) | refuse every output that names another type | P5-1 |
| S76 | normal | golden `actiondef/list-param` | accept a list without `combine: true` | P5-2 |
| S77 | normal | golden `removed/options-string` | accept strings | P5-1 |
| S78 | normal | golden `removed/toss` | treat `toss` as an unknown action (`NAM001`) | P5-1 |
| S79 | normal | golden `actiondef/effect-missing` (probe 04's `noop`); golden `actiondef/effect-missing` (`waits: false`, `joins: false`) | count `-> x` as a state effect | P5-3 |
| S80 | not applied | golden `actiondef/effect-kinds` (`waits`) | ignore `waits` | P5-3 |
| S81 | not applied | golden `actiondef/effect-kinds` (`combine`, `joins`, tuple, two foods, no output, `Vessel`); golden `actiondef/effect-kinds` (an optional food parameter) | count only state effects | P5-3 |
| S82 | normal | golden `actiondef/duplicate` (probe 05) | compare user actions only with each other | P5-4 |
| S83 | bounds | goldens `actiondef/duplicate-takes`, `actiondef/not-duplicate-uses` (a variant's `uses` differs); golden `actiondef/not-duplicate-uses` (the same `steps`, a variant's name, `leaves`, marks, output) | compare `takes` too | P5-4 |
| S84 | not applied | golden `actiondef/override-not-duplicate` | report an override as a duplicate | P5-4 |
| S85 | path | golden `composite/reach-whip` (`cookRice` of rice with salt; probe 06's `whip`) | check every leaf | P5-5 |
| S86 | not applied | golden `composite/reach-place` (`layer` of a mixture with an egg in its shell) | check no leaf of an action without a state effect | P5-5 |
| S87 | data | `G-CORE-CURRENT-SYNTAX` | leave one `toss` in a sample | P5-1 |
| S88 | data | `G-STD-CHECK`; `core/tests/unit/stdcheck/stdcheck_test.c` (a std action without an effect, a pair of std actions) | give `rest` no `waits` | P5-3, P5-4 |
| S89 | docs | `G-DOCS-EXAMPLES`; `grep -c` of `level`, `lacks`, `waits`, `joins`, `effectMissing`, `duplicateAction` in `reference/language.md` is at least 1 each | drop a section | P6-1 |
| S90 | docs | `G-DOCS-SITE`; `git grep -nwE '(shape\|prep)(:\| has\| !=)' -- reference docs site \| grep -vE '^reference/language\.md:[0-9]+:\\\| .(shape\|prep)[: ]'` gives no line (the rows of the table of removed forms stay); `python3 -B -c 'import html,re; t=html.unescape(open("site/index.html").read()); print(len(re.findall(r"<[^<>]*\b(shape\|prep)\b[^<>]*>\|axes:.*\b(shape\|prep)\b", t)))'` prints 0 | leave `shape` in `site/index.html` | P4-7 |
| S91 | data | `G-STD-LISTS` | keep `shape` in `concept-relations.yaml` | P2-6, P5-1 |
| S92 | data | `G-STD-SOURCES`, `G-STD-PROVENANCE` | keep `property.soakTime` in the search log | P4-5 |
| S93 | data | `G-CORE-DIAG-REGISTRY`, `G-STD-PHRASES`, `renderers/test/sx-diag-kinds.test.mjs`; `grep -cxF` of each line of D14 in `core/src/diag_codes.def` is 1 | leave a name out of `ARG_KINDS` | P5-3, P5-4 |
| S94 | not applied | `G-SX-SURFACE` | change a schema | P6-5 |
| S95 | data, order | `G-SX-SAME`, run before the plan file moves | add an unlisted change | every phase gate |
| S96 | cost | `G-SX-TIME` | match every leaf twice | P3-3, P6-5 |
| S97 | not applied | `G-CORE-ESTIMATES-SEPARATE`; `G-SX-SURFACE` (`estimates`) | put `nominalCutSize` in the std | P6-5 |
| S98 | normal | golden `typeargs/coated-food` | print the variable's name and compare names | P6-4 |
| S99 | bounds | golden `state/coated-twice` | keep one item for each value name | P6-4 |
| S100 | not applied | golden `typeargs/value-arg-count` | skip the arguments past the declared ones | P6-4 |
| S101 | not applied | golden `typeargs/effect-compare` | apply the compared value as the effect | P6-4 |
| S102 | path | golden `typeargs/value-arg-definition` | skip a name in a slot of a quantity | P6-4 |
| S103 | not applied | golden `typeargs/compare-enum` | leave a comparison on an enum unreported | P6-4 |
| S104 | not applied | golden `state/lacks-not-set` (`form has whole`) | judge `has` at each call | P6-4 |
| S105 | data | goldens `levels/small-tools-names`, `levels/small-tools-field` | accept any name in the list | P6-4 |
| S106 | path | project goldens `modules/duplicate-local`, `modules/duplicate-import` | compare every pair of the program | P6-4 |
| S107 | data | project golden `modules/duplicate-import` (text, JSON, SARIF); goldens `actiondef/duplicate`, `actiondef/duplicate-takes` | leave `related` empty | P6-4 |
| S108 | path | `renderers/test/settings-small-tools.test.mjs` | leave `smallTools` off the page | P6-4 |

```bash
diff <(sed -n '/^## 4\./,/^## 5\./p' plans/ozen-states-effects.md | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' plans/ozen-states-effects.md | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)
sed -n '/^## 8\./,/^## 9\./p' plans/ozen-states-effects.md | grep '^- ' | grep -vc 'Reason a command cannot decide:'
```

The audit of the first draft (an independent subagent, 2026-12-13) gave 34 findings; 33 are taken, 1 is answered:

- `combine: true` is not a mark of the declaration, and §3.1 could not hold (1, 14): `joins` (D9), the form of `mix`
  (D10), the in-and-out kinds of D14; the item left §3.1.
- New `TYP027` on foods with `axes: []`, the map from old values, the new declarations of `peel`, `wash`, `soak`
  (2, 3, 4): D24, S45–S47, S53, S55.
- Names that meet (5): D25, S20, the `NAM006` row of §4.8; the wording is in §8.
- The phrases of axis values, aliases and fields (6): S33 and the extended `phrases-check.mjs`.
- What an alias changes (7): D15, S57, S59 and §4.8.
- Overrides of the moved properties (8): D20, S66, S67.
- The user's `nominalCutSize` and the estimates' version after D11 (9): answered. D11 now leaves the estimates as they
  are, so neither changes.
- The scope of D-3 (10): D14, S82–S84.
- Two `Allergen<…>` on one food (11): S27. The break of S86 that no check caught (12): S86 uses `layer`.
- Words that stay names (13): S24, S72. The static helpers and S1's command (15): D23, §3.1, `G-CORE-STATE`.
- §8 (16): the wording of D25 joins the first item; the layer question of finding 34 was decided in the campaign.
- The commands of S3, S5 and S79 (17, 18, 21): `G-CORE-STATE` and the unescaped check of S90.
- `G-SX-OLD-FORMS` missed forms and silent goldens (19): the goal is gone; `G-CORE-CURRENT-SYNTAX` holds the rule, and
  the codemod applies to `silent/` and `removed/` (D22, §4.8).
- The comparison of moved inputs (20): D3, P1-1, S14–S16, `G-SX-SAME` and `G-SX-TIME`.
- `G-SX-NO-P2` matched the comment (22): the command matches exception lines only.
- The codemod's `empty-input` case and `--only` (23, 25): D22, S12, S13.
- The type of the signature's `until` (24): D19.
- Red commits, red-first and existing goldens (26, 27, 28, 29): D4, §5.2 (the red-first exceptions), §4.8, S35.
- Conversions of several foods and `combine` (30): D15, D26, S74–S76.
- The facts of §3 (31): 17 rows of `removed.def`, 8 std ingredients with `Allergen(`, `plan.c:1156`, the actions of
  S60, the 32 actions of S61.
- Missing files and checks (32): `concept-relations.yaml` (S91), `search-log.yaml` (S92),
  `G-CORE-ESTIMATES-SEPARATE` (S97); the estimates' files and `G-EST-ORACLE` are no longer touched (D11).
- Rules left as commands run by hand (33): `G-CORE-STATE`; S55 of the first draft went with D11.
- D11 against the layer rule (34): D11 sends N-5 to plan 5.

The audit of P6-4 (an independent subagent, 2026-12-13) gave 26 findings; 24 are taken, 2 are answered:

- Value arguments of a food (1, 2): S98, S99; `typeargs/coated-food`, `state/coated-twice`.
- The count, repetition, comparisons and names of value arguments (3, 4, 5, 6): D7, S100–S103; the four goldens of
  `typeargs/` of S100–S103.
- The names of a kitchen's small tools and their form (7): D20, S105; `levels/small-tools-names`.
- The scope of D-3 (8) and its related span (18): S106, S107; `modules/duplicate-local`, `modules/duplicate-import`.
- Behaviours without a test (9–16, 26): the rows of S18, S24, S30, S36, S37, S40, S42, S59, S64, S75, S79, S81, S83 and
  S88; the second row of P6-4 in §5.2.
- `has` on an axis that is not a set (17): it gave `TYP006` at each call, apart from `lacks`; S104 aligns it.
- S67 and D20 against the facts of Phase 4 (19): both state no `ASM007` and no slot.
- `shape: peeled` left in `docs/concept.md` and the narrow command of S90 (20): the example is `skin: removed`, and S90's
  command greps for the axes by their forms.
- The meetings of names that commands decide (21): D25 states them as facts; §8 keeps the wording only.
- The commit of the codemod for the notes of 0.4.0 (22): a line of §9.
- The definitions do not list the slots of value arguments (23): answered. S32 asks for the axes with their kinds and
  values, which the definitions list; the slots of a value (`pieces(style: CutStyle, size: Length)`) belong with the
  types of a dish in plan 4, which reads them. The states written in a `buy` of a body, which the definitions' check
  does not read (§3.1), are answered with them: the bodies are the calls' to check, and plan 4 decides the types a
  `buy` may name.
- The settings page without the kitchen's small tools (24): S108; `render --kind settings` shows them.
- The initial `temp` of §8's second item (25): answered. A script run once at P6-4 finds that the initial `temp` of the
  36 std ingredients with `temp` follows D13 by their traits; a standing goal would freeze the codemod's rule, which
  D13 leaves to plan 3 to revisit, and what §8 asks, whether the traits state the facts of storage, no command
  decides.

---

## 6. Phases and tasks

Each phase gate runs `G-SX-PUSH`, `G-SX-SAME`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads `G-SX-CI` before
the next phase. Reports name each platform: "Linux: goals pass. macOS, iOS, Android, WebAssembly: in CI". A test's
mutation check (§5.3, "Break it by") is part of each task's done condition: the break makes the test fail and the
undo makes it pass, recorded as a self-test case or one line of the commit message.

### Phase 0 — start

| ID | Task | Done when |
| --- | --- | --- |
| P0-1 | Commit this file and the overview item (``- `plans/ozen-states-effects.md`: …; goals `G-SX-*`. In progress.``, generated files included); record the range start and the 11 not-run goals in §9 | the range start equals `git rev-parse HEAD~1` at that commit; `grep -c 'ozen-states-effects.md' .rulesync/rules/overview.md` is 1; `G-SX-LINT` |
| P0-2 | Phase gate (push of the start) | `G-SX-CI` |

### Phase 1 — R: tools and refresh (no output change)

| ID | Task | Done when |
| --- | --- | --- |
| P1-1 | `compare-outputs.py --base-inputs DIR` (D3, S14–S16), self-test cases first | its cases fail at the parent and pass; `G-REPO-SELFTESTS` |
| P1-2 | Move the states, axes, requirements, effects, `until:` and their definition checks to `core/src/state.c`; `G-CORE-STATE` with its first rule (D23, S1, S2) | its cases; `G-CORE-STATE`; `G-CORE-LAYERS`; `G-SX-SAME` with no line |
| P1-3 | Value arguments as a structured list from the axis's declaration; the literal rule of `G-CORE-STATE` (S3, S4) | its case; `G-CORE-STATE`; `G-SX-SAME` with no line |
| P1-4 | One matching function for requirements and result types, the difference kept as a flag; the matcher rule of `G-CORE-STATE` (S5) | its case; `G-CORE-STATE`; `G-SX-SAME` with no line |
| P1-5 | The four `P2` layer exceptions (D18, S7–S10), self-test cases first | its cases fail at the parent and pass; `G-SX-NO-P2`; `G-CORE-LAYERS`; `G-SX-SAME` with no line |
| P1-6 | The codemod and its self-test, not applied (D22, D24, S11–S13, S47) | its cases; `G-REPO-SELFTEST-COVERAGE` |
| P1-7 | Phase gate | `G-SX-PUSH`, `G-SX-SAME` with no line, `G-SX-TIME`, `G-SX-CI` |

### Phase 2 — A: add beside the old forms

| ID | Task | Done when |
| --- | --- | --- |
| P2-1 | The axis kind `level` (parser, grammar, `axis_kind`, effects and comparisons) (S17–S20) | its goldens; `G-CORE-GRAMMAR` |
| P2-2 | `waits: true`, `joins: true` and `lacks` (D9, D16, S21–S24) | its goldens; `G-CORE-GRAMMAR`; `G-CORE-TABLES` |
| P2-3 | `trait Allergen<kind: AllergenKind>` beside `(…)`; the message of `TYP035` (S25–S28) | its goldens and renderer test; `G-REND-TESTS`; the line of `safety/allergen-angle` in §9 |
| P2-4 | Names in `allow`, `warn`, `deny` beside strings; `NAM017` at the name (D21, S29, S30) | its goldens |
| P2-5 | Units only after a number (D21, S31) | its golden |
| P2-6 | The new axes in the std beside `shape` and `prep`; their phrases and the extended `phrases-check.mjs`; `concept-lists.yaml` (D16, D25, S32, S33) | `G-STD-CHECK`, `G-STD-PHRASES`, `G-STD-LISTS`; the definitions' lines and `defs/name-param-requirement` in §9 |
| P2-7 | `until` in the signatures (D19, S34) | its golden and renderer test; `G-API-SCHEMA` |
| P2-8 | Phase gate | `G-SX-PUSH`, `G-SX-SAME` (S35), `G-SX-CI` |

### Phase 3 — M1: value arguments

| ID | Task | Done when |
| --- | --- | --- |
| P3-1 | Names and dimensions of value arguments in requirements, result types and effects; the flag of P1-4 always on (D7, S36–S38) | its goldens; the changed goldens and their lines in §9 |
| P3-2 | Containment and comparisons in three values; `--strict` (D6, D7, S39–S44) | its goldens; the changed goldens and their lines in §9 |
| P3-3 | Phase gate | `G-SX-PUSH`, `G-SX-SAME`, `G-SX-TIME`, `G-SX-CI` |

### Phase 4 — M2 and M3: the std, the inputs and the documents move

| ID | Task | Done when |
| --- | --- | --- |
| P4-1 | Ingredients by D24 and D13 with `--only axes,temp` in the std, goldens and samples; `Water` without `doneness`; `boilWater` (D12, D13, D24, S45, S46, S62–S64) | its goldens; `G-STD-CHECK`; `G-SAMPLE-CHECK`; the lines in §9 |
| P4-2 | `peel`, `crack`, `beat`, `cut`, `tear`, `blend`, `fry`, `deepFry` on `form`, `skin`, `shell`; `--only types` on the inputs (S47–S53) | its goldens; `G-STD-CHECK`; the lines in §9 |
| P4-3 | `wash`, `soak`, `drain`, `season`, `cookRice`, `whip`, `dissolve`, `loosen`, `chill`, `warm`, `rest`, `mix`, `layer` by D24; `CookedRice` and `WhippedCream` become aliases; `--only conversion` for the std's two (S54–S60, S69) | its goldens; `G-STD-CHECK`; `G-SAMPLE-CHECK`; the lines in §9 |
| P4-4 | `toss` leaves the std; `--only toss` (D10, S61) | S61's commands; `G-SX-SAME` lines |
| P4-5 | The four properties to their owners; `search-log.yaml` (D20, S65–S68, S92) | its goldens; `G-CORE-LANG-ITEMS`; `G-STD-SOURCES`; `G-STD-PROVENANCE` |
| P4-6 | `--only allergen,options` in the std, goldens and samples | `git grep -c 'Allergen(' -- '*.ozen'` gives nothing; `git grep -cE '(allow\|warn\|deny): \["' -- '*.ozen'` gives nothing; `G-SX-SAME` lines |
| P4-7 | The samples, `site/index.html`, `docs/concept.md`, `reference/ai-guide.md`, `reference/std.md` in the new vocabulary (S90) | S90's commands; `G-DOCS-SITE`; `G-SAMPLE-CHECK` |
| P4-8 | Phase gate | `G-SX-PUSH`, `G-SX-SAME`, `G-SX-CI` |

### Phase 5 — M4: remove the old forms, enforce D-1 to D-3

| ID | Task | Done when |
| --- | --- | --- |
| P5-1 | The rows of D15 in `removed.def`; the conversion goldens of §4.8 moved or rewritten; `shape` and `prep` leave the std, `concept-lists.yaml` and `concept-relations.yaml` (S70–S75, S77, S78, S87, S91) | its goldens; `G-CORE-CURRENT-SYNTAX`; `G-STD-LISTS` |
| P5-2 | List parameters without `combine: true` (D26, S76) | its golden; the changed goldens and their lines in §9 |
| P5-3 | D-1, `TYP038`; `--only waits` on the goldens and samples (D8, D14, S79–S81, S88, S93) | its goldens; `G-STD-CHECK`; `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, `G-STD-PHRASES`, `G-REND-TESTS` |
| P5-4 | D-3, `TYP039`; the pairs of §3.1 merged (D14, S82–S84, S88, S93) | its goldens; `G-STD-CHECK`; the count in §3.1 |
| P5-5 | D-2, requirements on the reached leaves (D14, S85, S86) | its goldens; the changed goldens and their lines in §9 |
| P5-6 | Phase gate | `G-SX-PUSH`, `G-SX-SAME`, `G-SX-CI` |

### Phase 6 — documents and end

| ID | Task | Done when |
| --- | --- | --- |
| P6-1 | `reference/language.md` and `reference/diagnostics.md` (S89) | S89's command; `G-DOCS-EXAMPLES`; `G-DOCS-REFERENCE` |
| P6-2 | `core/README.md` (Layers: `state.c`), `docs/gates.md` (`--base-inputs`, `G-CORE-STATE`) | `G-DOCS-STRUCTURE`; `grep -c 'state.c' core/README.md` and `grep -c 'base-inputs' docs/gates.md` are at least 1 |
| P6-3 | Remove the codemod and its self-test line (D22) | `test ! -e scripts/migrate-states.py`; `G-REPO-SELFTESTS`; `G-REPO-SELFTEST-COVERAGE` |
| P6-4 | Audit: a subagent reads §1, §4, §8, the registered lists and the tests written, and lists claims and aspects missing from §5.3 and items of §8 a command could decide; each is added or answered at the end of §5.3 | the two commands of §5.3 give nothing and 0 |
| P6-5 | Final gate, in this order: `G-SX-PUSH`, `G-SX-SAME`, `G-SX-SURFACE`, `G-SX-TIME`, `G-SX-NO-P2`; then the commit that records the end in §9, moves the plan to a line of `plans/README.md` and removes the overview item; push | the five goals before the move; `G-SX-CI` after it |

---

## 7. Dependencies and files

| ID | Depends on | Files |
| --- | --- | --- |
| P0-1 | — | this file, `.rulesync/rules/overview.md`, the generated agent files |
| P0-2 | P0-1 | — (push) |
| P1-1 | P0-2 | `scripts/compare-outputs.py`, `scripts/test-compare-outputs.sh` |
| P1-2 | P0-2 | `core/src/sema.c`, `core/src/state.c` (new), `core/src/sema_int.h`, `scripts/layers.txt`, `core/CMakeLists.txt`, `scripts/build-configs.sh`, `scripts/build-plain.sh`, `scripts/rules_core.py`, `scripts/test-rules-core.sh`, `ci/goals.tsv` |
| P1-3 | P1-2 | `core/src/state.c`, `core/src/sema_int.h`, `scripts/rules_core.py`, `scripts/test-rules-core.sh` |
| P1-4 | P1-3 | `core/src/state.c`, `scripts/rules_core.py`, `scripts/test-rules-core.sh` |
| P1-5 | P0-2 | `scripts/check-layers.py`, `scripts/test-check-layers.sh`, `scripts/layer-exceptions.txt`, `core/src/diag_layers.def`, `core/src/plan.c`, `core/src/limits.c`, `core/src/dish.c` |
| P1-6 | P0-2 | `scripts/migrate-states.py`, `scripts/test-migrate-states.sh`, `scripts/selftests.txt` |
| P1-7 | P1-1–P1-6 | — (push) |
| P2-1 | P1-7 | `core/src/parse.c`, `core/grammar.ebnf`, `core/src/sema_int.h`, `core/src/state.c`, `tests/golden/state`, `tests/golden/until` |
| P2-2 | P2-1 | `core/src/fields.def`, `core/src/parse.c`, `core/grammar.ebnf`, `core/src/state.c`, `reference/language.md` (tables), `tests/golden/actiondef`, `tests/golden/state`, `tests/golden/names` |
| P2-3 | P2-2 | `core/src/sema.c`, `core/src/defcheck.c`, `stdlib/prelude.ozen` (the trait), `phrases/*.ftl`, `renderers/test/`, `tests/golden/safety` |
| P2-4 | P2-3 | `core/src/levels.c`, `tests/golden/levels` |
| P2-5 | P2-4 | `core/src/resolve.c`, `core/src/sema.c`, `core/src/defcheck.c`, `tests/golden/names` |
| P2-6 | P2-5 | `stdlib/prelude.ozen`, `phrases/*.ftl`, `renderers/tools/phrases-check.mjs`, `renderers/test/phrases-check.test.mjs`, `spec/coverage/concept-lists.yaml`, `tests/golden/**/*.out` (definitions) |
| P2-7 | P2-6 | `core/src/defs.c`, `renderers/lib/`, `renderers/test/`, `tests/golden/actiondef`, `tests/golden/**/*.out` (definitions) |
| P2-8 | P2-1–P2-7 | — (push) |
| P3-1 | P2-8 | `core/src/state.c`, `tests/golden/typeargs`, `tests/golden/**/*.out` |
| P3-2 | P3-1 | `core/src/state.c`, `core/src/levels.c`, `tests/golden/typeargs`, `tests/golden/**/*.out` |
| P3-3 | P3-1, P3-2 | — (push) |
| P4-1 | P3-3 | `stdlib/prelude.ozen`, `tests/golden/**/*.ozen`, `tests/golden/**/*.out`, `samples/`, `core/src/state.c` |
| P4-2 | P4-1 | `stdlib/prelude.ozen`, `core/src/lang_items.def`, `core/src/state.c`, `tests/golden/**`, `samples/` |
| P4-3 | P4-2 | `stdlib/prelude.ozen`, `core/src/state.c`, `phrases/*.ftl`, `tests/golden/**`, `samples/` |
| P4-4 | P4-3 | `stdlib/prelude.ozen`, `tests/golden/**`, `samples/menuD`, `reference/`, `spec/coverage/concept-lists.yaml` |
| P4-5 | P4-4 | `stdlib/prelude.ozen`, `core/src/lang_items.def`, `core/src/plan.c`, `core/src/sema.c`, `phrases/*.ftl`, `spec/sources/search-log.yaml`, `tests/golden/langitems`, `tests/golden/linear`, `tests/golden/sched`, `tests/golden/record` |
| P4-6 | P4-5 | `stdlib/prelude.ozen`, `tests/golden/**`, `samples/` |
| P4-7 | P4-6 | `samples/`, `site/index.html`, `docs/concept.md`, `reference/ai-guide.md`, `reference/std.md` |
| P4-8 | P4-1–P4-7 | — (push) |
| P5-1 | P4-8 | `core/src/removed.def`, `core/src/parse.c`, `core/src/state.c`, `stdlib/prelude.ozen`, `core/src/lang_items.def`, `spec/coverage/concept-lists.yaml`, `spec/coverage/concept-relations.yaml`, `tests/golden/removed`, `tests/golden/composite`, `tests/golden/defs`, `tests/golden/actiondef`, `tests/golden/silent`, `tests/golden/decl` |
| P5-2 | P5-1 | `core/src/state.c`, `tests/golden/actiondef`, `tests/golden/composite`, `tests/golden/defs` |
| P5-3 | P5-2 | `core/src/state.c`, `core/src/diag_codes.def`, `core/tests/diag-names.txt`, `phrases/*.ftl`, `renderers/lib/names.mjs`, `renderers/test/sx-diag-kinds.test.mjs`, `tests/golden/**/*.ozen`, `samples/`, `tests/golden/actiondef` |
| P5-4 | P5-3 | the same as P5-3, and the goldens of §3.1's pairs |
| P5-5 | P5-4 | `core/src/state.c`, `tests/golden/composite`, `tests/golden/**/*.out` |
| P5-6 | P5-1–P5-5 | — (push) |
| P6-1 | P5-6 | `reference/language.md`, `reference/diagnostics.md`, `reference/ai-guide.md` |
| P6-2 | P6-1 | `core/README.md`, `docs/gates.md` |
| P6-3 | P6-2 | `scripts/migrate-states.py`, `scripts/test-migrate-states.sh`, `scripts/selftests.txt` |
| P6-4 | P6-3 | this file |
| P6-5 | P6-4 | this file, `plans/README.md`, `.rulesync/rules/overview.md`, the generated agent files |

P1-1, P1-2, P1-5 and P1-6 touch different files and can run at the same time (P1-5's `plan.c` and `dish.c` are not
touched by P1-2); P1-3 and P1-4 follow P1-2. From Phase 2 on, most tasks change `stdlib/prelude.ozen`,
`core/src/state.c` or the goldens, and run in order. Each task that adds a golden green at its addition writes its
line in `scripts/red-first-exceptions.txt` (D4).

---

## 8. Handed to the user

- Whether the names decided by recommendation read well to a person writing a recipe: the axes and values of D16 (`form: pieces`, `clumped`, `blended`, `skin: intact`/`removed`, `shell: intact`/`open`, `surface`, `hydration`, `temp`), the names that meet in D25 (the axis and the fish part `skin`, `temp: boiling` and the cue `boiling`, the axis `surface` and the value `surface` of `doneness`), whose collisions commands decided, the words `lacks`, `waits` and `joins`, and the codes `effectMissing` and `duplicateAction` — Reason a command cannot decide: it is a judgement of wording, not of a collision.
- Whether the initial `temp` of each std ingredient (D13: `chilled`, `frozen` or `room` by its trait) is the fact the owner wants before plan 3 reads `temp` for the windows of waiting — Reason a command cannot decide: whether the values follow the traits a script decides (36 of 36 at P6-4, §5.3), but whether a trait states how the food is kept is a fact of food storage that the std states, not one the program can derive.
- Whether a whipped cream that is a liquid for the vessel check until plan 4 (D15) is acceptable in the menus the owner writes — Reason a command cannot decide: whether a foam should be plated on a flat plate is a judgement of cooking practice that plan 4 settles with liquids by state.

---

## 9. Record

- Range start: a51bfe06a68a1f3205e8cbff3593c3ee21f5bb8f
- Not run on this machine (`G-SX-PUSH`), the 11 goals of CI-only tools:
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
- Phase gate P0: push `ef835ea7` (the start); ci.yml run 49024870414 and agents.yml run 49024870236 succeeded.
- Phase gate P1: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-SX-SAME` `compare: 1967 contexts, 57494 runs, 0 differ, 0 allowed, 0 stale`; `G-SX-TIME` `time: ok`; push `596b7ba6`; ci.yml run 49032795870 and agents.yml run 49032795865 succeeded.
- Phase gate P2: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-SX-SAME` `compare: 1984 contexts, 58123 runs, 0 differ, 9273 allowed, 0 stale`; push `689fa454`; ci.yml run 49038358948 and agents.yml run 49038358962 succeeded.
- Phase gate P3: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-SX-SAME` `compare: 1992 contexts, 58460 runs, 0 differ, 9581 allowed, 0 stale`; `G-SX-TIME` `time: ok`; push `ac892a08`; ci.yml run 49041747015 and agents.yml run 49041747126 succeeded.
- Phase gate P4: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-SX-SAME` `compare: 2017 contexts, 59337 runs, 0 differ, 22689 allowed, 0 stale`; push `0534dada`; ci.yml run 49046754758 and agents.yml run 49046754770 succeeded.
- Phase gate P5: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-SX-SAME` `compare: 2033 contexts, 60009 runs, 0 differ, 26664 allowed, 0 stale`; push `07c128a6`; ci.yml run 49052957346 and agents.yml run 49052957374 succeeded.
- Phase gate P6 (final): `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-SX-SAME` `compare: 2064 contexts, 60756 runs, 0 differ, 27325 allowed, 0 stale`; `G-SX-SURFACE` empty; `G-SX-TIME` `time: ok`; `G-SX-NO-P2` `0` and `0`; the CI of the push that moves this file is `G-SX-CI`, recorded in the line of `plans/README.md`.
- End (2026-12-13): the states and effects of the std are one vocabulary: the axes `form`, `skin`, `shell`, `surface`, `hydration` and `temp`, the axis kind `level` and `lacks`; every action declares its effect (`waits` and `joins` included) or is `TYP038`, and two actions of one scope with the same requirements, effects and equipment are `TYP039`; value arguments are judged by name, dimension and value in three values; `shape`, `prep`, `Allergen(...)`, option strings, `toss` and the conversion of one food are `SYN018`; the checks of a food live in `core/src/state.c` (`G-CORE-STATE`). The nominal cut sizes (N-5) go to plan 5, `picks` and typed options to plan 4. The goals that keep a rule are rows: `G-CORE-STATE`, and the gates the plan changed; `G-SX-*` ran by hand and leave with this file.
- The codemod is in the tree at `a0b1e18e` (the parent of `be5b628a`, which removed it).
- Changed output: * | check.emit-definitions | the definitions gain the std's axes form, skin, shell, surface, hydration and temp, and the parameter until in the signature of each action that takes until: (S32, S34); then the std's ingredients, actions, aliases and types move by D24, D12, D10, D15 and D20 (P4-1 to P4-6); then the std drops the axes shape and prep, and the registry gains TYP038 and TYP039 (P5-1, P5-3, P5-4)
- Changed output: * | check.emit-all | the definitions gain the std's axes form, skin, shell, surface, hydration and temp, and the parameter until in the signature of each action that takes until: (S32, S34); then the std's ingredients, actions, aliases and types move by D24, D12, D10, D15 and D20 (P4-1 to P4-6); then the std drops the axes shape and prep, and the registry gains TYP038 and TYP039 (P5-1, P5-3, P5-4)
- Changed output: * | check.mask-bindings | the definitions gain the std's axes form, skin, shell, surface, hydration and temp, and the parameter until in the signature of each action that takes until: (S32, S34); then the std's ingredients, actions, aliases and types move by D24, D12, D10, D15 and D20 (P4-1 to P4-6); then the std drops the axes shape and prep, and the registry gains TYP038 and TYP039 (P5-1, P5-3, P5-4)
- Changed output: * | check.mask-bindings-types | the definitions gain the std's axes form, skin, shell, surface, hydration and temp, and the parameter until in the signature of each action that takes until: (S32, S34); then the std's ingredients, actions, aliases and types move by D24, D12, D10, D15 and D20 (P4-1 to P4-6); then the std drops the axes shape and prep, and the registry gains TYP038 and TYP039 (P5-1, P5-3, P5-4)
- Changed output: * | check.mask-golden-json | the definitions gain the std's axes form, skin, shell, surface, hydration and temp, and the parameter until in the signature of each action that takes until: (S32, S34); then the std's ingredients, actions, aliases and types move by D24, D12, D10, D15 and D20 (P4-1 to P4-6); then the std drops the axes shape and prep, and the registry gains TYP038 and TYP039 (P5-1, P5-3, P5-4)
- Changed output: * | debug.definitions | the definitions gain the std's axes form, skin, shell, surface, hydration and temp, and the parameter until in the signature of each action that takes until: (S32, S34); then the std's ingredients, actions, aliases and types move by D24, D12, D10, D15 and D20 (P4-1 to P4-6); then the std drops the axes shape and prep, and the registry gains TYP038 and TYP039 (P5-1, P5-3, P5-4)
- Changed output: * | render | the definitions gain the std's axes form, skin, shell, surface, hydration and temp, and the parameter until in the signature of each action that takes until: (S32, S34); then the std's ingredients, actions, aliases and types move by D24, D12, D10, D15 and D20 (P4-1 to P4-6); then the std drops the axes shape and prep, and the registry gains TYP038 and TYP039 (P5-1, P5-3, P5-4)
- Changed output: tests/golden/api/local-not-listed.ozen | as-written: check --format json --emit definitions | the definitions gain the std's axes form, skin, shell, surface, hydration and temp, and the parameter until in the signature of each action that takes until: (S32, S34); then the std's ingredients, actions, aliases and types move by D24, D12, D10, D15 and D20 (P4-1 to P4-6); then the old forms become SYN018 (D15); then the codemod marks its actions without an effect with waits: true, which moves positions (D8); then the later of two actions that declared the same thing uses another tool or declares a state, to keep its subject (D-3)
- Changed output: tests/golden/estimates/definitions-section.ozen | as-written: debug definitions | the definitions gain the std's axes form, skin, shell, surface, hydration and temp, and the parameter until in the signature of each action that takes until: (S32, S34); then the std's ingredients, actions, aliases and types move by D24, D12, D10, D15 and D20 (P4-1 to P4-6); then the old forms become SYN018 (D15); then the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: <global> | debug.embedded-std | the std declares the axes form, skin, shell, surface, hydration and temp, and trait Allergen<kind: AllergenKind> (S25, S32); then the std's ingredients, actions, aliases and types move by D24, D12, D10, D15 and D20 (P4-1 to P4-6); then the std drops the axes shape and prep (D15)
- Changed output: <global> | debug.fields | an action has the fields waits and joins (S21); a kitchen has the field smallTools (D20); then smallTools of a kitchen is a list of tools, [Tool] (S105)
- Changed output: tests/golden/defs/name-param-requirement.ozen | * | the requirements are written in form and surface by D24, and the user's actions named shell and skin, which the std's axes now name (D25), are named shuck and pare, since the requirements shell and skin of the valid action would otherwise name them; then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/safety/allergen-angle.ozen --options wheatFree | * | Allergen<wheat> is read: no TYP035, the allergen is carried and SAF004 appears (S25, S26); then the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/config/options-sort-lists.ozen --entry dinner --options today | * | a name in deny is taken: no TYP015 (S29)
- Changed output: tests/golden/state/level-axis.ozen | * | new golden: an axis declared level is accepted (S17)
- Changed output: tests/golden/state/level-effect-lower.ozen | * | new golden: an effect on a level axis sets a lower value (S18)
- Changed output: tests/golden/state/level-compare.ozen | * | new golden: a requirement compares a level axis by order (S19); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/until/level-axis.ozen | * | new golden: until: on a level axis is TYP023, until: boiling names the cue (S20)
- Changed output: tests/golden/actiondef/marks-field.ozen | * | new golden: waits and joins are accepted and change neither the IR nor the schedule (S21)
- Changed output: tests/golden/state/lacks-effect.ozen | * | new golden: an effect with lacks removes the item (S22)
- Changed output: tests/golden/state/lacks-requirement.ozen | * | new golden: a requirement with lacks holds when the item is absent (S22); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/state/lacks-not-set.ozen | * | new golden: lacks on an axis that is not a set is TYP028 or TYP013 (S23); then the codemod marks its actions without an effect with waits: true, which moves positions (D8); then has on an axis that is not a set is TYP013 in a requirement and TYP028 in an effect (S104)
- Changed output: tests/golden/safety/allergen-two.ozen --options both | * | new golden: a food with two Allergen<…> carries both (S27)
- Changed output: tests/golden/levels/options-names.ozen --options today | * | new golden: names in allow, warn and deny act as the strings did (S29)
- Changed output: tests/golden/levels/options-unknown-name.ozen | * | new golden: an unknown name in the options is NAM017 at the name when the options are not chosen (S30)
- Changed output: tests/golden/levels/options-unknown-name.ozen --options today | * | new golden: an unknown name in the options is NAM017 at the name when the options are chosen (S30)
- Changed output: tests/golden/names/unit-recipe-name.ozen | * | new golden: a recipe named like a unit gives no NAM006 and no NAM011 (S31)
- Changed output: tests/golden/actiondef/signature-until.ozen | * | new golden: the signature of an action that takes until: lists the parameter until (S34); then the old forms become SYN018 (D15); then the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/defs/kind-food-type.ozen | debug.steps | the value argument written by name in the alias Komagire is read: cut(biteSize) where cut() was printed (S44)
- Changed output: samples/menuA --entry yakisoba | * | the value argument written by name in the alias Komagire is read: cut(biteSize) where cut() was printed (S44); then the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: samples/menuA --kitchen home --entry yakisoba | * | the value argument written by name in the alias Komagire is read: cut(biteSize) where cut() was printed (S44); then the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: samples/menuD --kitchen home --entry dinner | * | the value argument written by name in the alias Komagire is read: cut(biteSize) where cut() was printed (S44); then the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); the input calls mix where it called toss, which leaves the std (D10, S61); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: samples/menuD --kitchen home --options family --entry dinner | * | the value argument written by name in the alias Komagire is read: cut(biteSize) where cut() was printed (S44); then the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); the input calls mix where it called toss, which leaves the std (D10, S61); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: tests/golden/typeargs/value-arg-name.ozen | * | new golden: a value argument whose name the axis value does not declare is NAM001 in a requirement, an effect and a result type (S36); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/typeargs/value-arg-dimension.ozen | * | new golden: a value argument of another dimension is TYP001 in a requirement, an effect and a result type (S37); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/typeargs/requirement-args.ozen | * | new golden: a requirement reads its value arguments and refuses a food cut to another style or size with TYP006 (S38); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/typeargs/contained.ozen | * | new golden: a result type holds a food whose value lies in the written range, ends included (S39)
- Changed output: tests/golden/typeargs/partly.ozen | * | new golden: a value overlapping the written range in part is TYP006 or TYP019 as an info, a warning with --strict (S40, S41); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/typeargs/compare-time.ozen | * | new golden: a comparison in a value argument is judged by its operator (S42); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/typeargs/same-text.ozen | * | new golden: the same text as a requirement and as a result type gives the same verdict (S43); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/typeargs/named-positional.ozen | * | new golden: a value argument written by name gives the verdict it gives by position (S44); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: * | check.emit-types | the types gain the fields smallTools of Kitchen, longWait of Options, soakTime of EquipmentSpec and washTime of VesselSpec (D20); then new golden: a program's own axes named shape and prep stay its axes (S72); then new golden: a parameter [Food] of an action without combine: true is TYP028 at the parameter (S76); then new golden: an action that declares no effect is TYP038 at its name (S79); then new golden: two actions that differ only in takes are TYP039 (S83); then new golden: a state effect's requirement is checked on the reached leaves, and whip reaches the sugar, which has form by D24 (S85)
- Changed output: * | check.emit-signatures | the signatures of the std's actions move to the axes and effects of D24, boilWater sets temp: boiling, toss leaves the std (D12, D10, D24); then the std drops the axes shape and prep, and the registry gains TYP038 and TYP039 (P5-1, P5-3, P5-4)
- Changed output: <global> | debug.annotations | @source may stand on a field of a type, where the moved defaults keep their sources (D20)
- Changed output: <global> | option.short-output | the bundle of a golden input that heats dashi where it heated water, which has no doneness by D12 (P4-1)
- Changed output: tests/golden/actiondef/convert-no-args.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); then its conversions take two foods to keep its subject, since a conversion of one food is SYN018 (D15)
- Changed output: tests/golden/actiondef/effect-form.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/actiondef/effect-parameter-value.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/actiondef/equipment-param.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/actiondef/food-param.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/actiondef/ingredient-param.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/actiondef/no-typevar.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/actiondef/out-bare.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/actiondef/out-param.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/actiondef/out-undefined.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/actiondef/takes-missing-variant.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/actiondef/takes-not-needed.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then a user's copy of a std action uses another tool or drops structural: true (D-3)
- Changed output: tests/golden/actiondef/takes-until.ozen --options today | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/actiondef/takes-until.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/actions/capacity-from-amount.ozen --kitchen home | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/actions/capacity-from-amount.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1)
- Changed output: tests/golden/actions/composite-expand.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/actions/composite-schedule.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/actions/composite-schedule.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/actions/composite-types.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/actions/extend-in-assumptions.ozen --entry naanPlate | * | the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/actions/extend-order.ozen | * | the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/actions/requires-auto.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/actions/uses-capability.ozen --kitchen home | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/api/diag-json-fields.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/api/entry-made-errors.ozen --entry dinner | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/api/ir-allergens-choices.ozen --entry dinner --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/api/ir-display.ozen --entry porkStew | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/api/plate-notes.ozen --entry dinner | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/api/sarif-mapping.ozen --entry onionSalad | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/api/signatures-json.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/api/types-json.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the types gain the fields smallTools, longWait, soakTime and washTime of D20
- Changed output: tests/golden/argcheck/assemble-amount.ozen | * | the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/argcheck/choose-word.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/argcheck/enum-other-enum.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/argcheck/item-lists.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/argcheck/item-sorts.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/argcheck/make-sort.ozen | * | the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/argcheck/refused-use.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/argcheck/sorts.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/argcheck/too-many.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/args/composite.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/args/continues-after.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/args/issue1.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/args/mass-for-length.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/args/named-arg.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/args/ok-units.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/args/pipe-arg.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/args/range-reversed-size.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/args/range-reversed-takes.ozen | * | Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/args/range-reversed-time.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/args/range-units-dimension.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/args/range-units-mixed.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/args/range-units-steps.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/args/unitless-time.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/args/unknown-value.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/args/variable-arg.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/args/volume-for-time.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/bounds/amount-negative.ozen | * | the std's actions have the effects of D24 (S54, S55, S60); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/bounds/composite-range.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/bounds/dimension-before-range.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/bounds/issue2.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/bounds/range-units-negative-time.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/bounds/servings-flag-dimension.ozen -s 3ml | * | the std's actions have the effects of D24 (S54, S55, S60); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/bounds/servings-flag-header-range.ozen -s 0 | * | the std's actions have the effects of D24 (S54, S55, S60); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/bounds/servings-flag-negative.ozen -s -1 | * | the std's actions have the effects of D24 (S54, S55, S60); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/bounds/servings-flag-one-ok.ozen -s 1 | * | the std's actions have the effects of D24 (S54, S55, S60); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/bounds/servings-flag-over-header.ozen -s 25 | * | the std's actions have the effects of D24 (S54, S55, S60); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/bounds/servings-flag-zero.ozen -s 0 | * | the std's actions have the effects of D24 (S54, S55, S60); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/bounds/servings-header-zero.ozen | * | the std's actions have the effects of D24 (S54, S55, S60); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/bounds/servings-make-invalid.ozen | * | the std's actions have the effects of D24 (S54, S55, S60); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/bounds/servings-make-own-range.ozen | * | the std's actions have the effects of D24 (S54, S55, S60); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/bounds/servings-make-positional.ozen | * | the std's actions have the effects of D24 (S54, S55, S60); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/bounds/servings-make-zero.ozen | * | the std's actions have the effects of D24 (S54, S55, S60); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/bounds/servings-menu-header.ozen | * | the std's actions have the effects of D24 (S54, S55, S60); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/bounds/servings-one-ok.ozen | * | the std's actions have the effects of D24 (S54, S55, S60); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/bounds/servings-options-zero.ozen --options today | * | the std's actions have the effects of D24 (S54, S55, S60); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/bounds/servings-own-range.ozen | * | the std's actions have the effects of D24 (S54, S55, S60); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/bounds/servings-typed-zero.ozen | * | the std's actions have the effects of D24 (S54, S55, S60); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/bounds/size-negative.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/bounds/size-zero.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/bounds/small-positive.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/bounds/soak-default.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/bounds/time-negative.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/bounds/time-zero.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/bounds/types-json-exclusive.ozen | * | the types gain the fields smallTools, longWait, soakTime and washTime of D20
- Changed output: tests/golden/bundle/annotation-scope.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/bundle/build-standalone.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/bundle/contents | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/bundle/contents/recipes/soup.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1)
- Changed output: tests/golden/bundle/contents/recipes/unused.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1)
- Changed output: tests/golden/bundle/dep-partial | * | Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/bundle/dep-partial/deps/dashi/sauce.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/bundle/dep-partial/deps/dashi/stock.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/bundle/dep-partial/recipes/soup.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/bundle/global-effects | * | the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/bundle/global-effects/pantry/ovens.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/bundle/header | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/bundle/header/soup.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1)
- Changed output: tests/golden/bundle/header-license-from | * | Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/bundle/header-license-from/deps/dashi/stock.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/bundle/header-license-from/recipes/soup.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/bundle/import-pruned | * | Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/bundle/import-pruned/deps/dashi/stock.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/bundle/import-pruned/pantry/sauce.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/bundle/import-pruned/soup.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/bundle/import-two-versions | * | Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/bundle/import-two-versions/deps/dashi/stock.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/bundle/import-two-versions/shared/soup.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/bundle/inline-modules | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/bundle/inline-modules/recipes/soup.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1)
- Changed output: tests/golden/bundle/local-closed | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/bundle/local-closed/soup.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1)
- Changed output: tests/golden/bundle/local-import-rejected.ozen | * | Water has temp only and boilWater gives temp: boiling (D12, S62); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/bundle/new-syntax | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/bundle/order-by-name | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/bundle/order-by-name/deps/aaa/fish.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/bundle/order-by-name/recipes/soup.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1)
- Changed output: tests/golden/bundle/phrases-included | * | Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/bundle/phrases-included/deps/dashi/stock.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/bundle/phrases-included/recipes/soup.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/bundle/relative-import.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/bundle/same-name | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/bundle/same-name/pantry/a.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/bundle/same-name/pantry/b.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/bundle/same-name/soup.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1)
- Changed output: tests/golden/bundle/std-module-rejected.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/bundle/std-version-bad.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/bundle/std-version-check.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/bundle/std-version-incompatible.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/cleanup/food-wash-not-dishwasher.ozen --kitchen home --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/composite/assembly-order.ozen | * | cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59)
- Changed output: tests/golden/composite/assembly-traits.ozen | * | cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/composite/assembly-type.ozen | * | cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59)
- Changed output: tests/golden/composite/bound-equals-list.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/composite/coarser-once.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/composite/contains-leaves.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/composite/convert-allergens-each.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/composite/convert-cooked.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); then moved to removed/conversion: a conversion of one food is SYN018 (S74)
- Changed output: tests/golden/composite/convert-list.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25); then a list of foods as a parameter of an action without combine: true is TYP028 (D26, S76)
- Changed output: tests/golden/composite/convert-state.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/composite/convert-traits.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25); then its conversions take two foods to keep its subject, since a conversion of one food is SYN018 (D15); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/composite/display.ozen | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/composite/effect-each-axis.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/composite/effect-lost-forms.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/composite/effect-none-declared.ozen | * | the std's actions have the effects of D24 (S54, S55, S60); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: tests/golden/composite/effect-partial.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/composite/empty-and-until.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/composite/leaf-without-axis-below.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/composite/leaf-without-axis-outputs.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); then the codemod marks its actions without an effect with waits: true, which moves positions (D8); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: tests/golden/composite/leaf-without-axis.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/composite/list-as-whole.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/composite/part-forms.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/composite/requirement-leaves.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the input calls mix where it called toss, which leaves the std (D10, S61); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/composite/traits.ozen | * | cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/composite/types-by-leaf.ozen | * | Water has temp only and boilWater gives temp: boiling (D12, S62); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/composite/wash-tofu.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/config/kitchen-reserved-name.ozen -k plate | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/config/level-flag-order-allow.ozen | * | the options name their diagnostics where they had strings (D21, S29, S30)
- Changed output: tests/golden/config/level-flag-order-deny.ozen | * | the options name their diagnostics where they had strings (D21, S29, S30)
- Changed output: tests/golden/config/level-flag-order-json.ozen | * | the options name their diagnostics where they had strings (D21, S29, S30)
- Changed output: tests/golden/config/level.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/config/lists-json.ozen | * | the options name their diagnostics where they had strings (D21, S29, S30)
- Changed output: tests/golden/config/options-bad-field.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/config/options-bad-value.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/config/options-decl.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/config/options-kitchen-same-name.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/config/options-no-bind.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/config/options-recipe-people.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/config/options-sort-names.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/config/options-sort-scalars.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the options name their diagnostics where they had strings (D21, S29, S30)
- Changed output: tests/golden/config/options-sort-scalars.ozen | * | the options name their diagnostics where they had strings (D21, S29, S30)
- Changed output: tests/golden/config/severity-conflict.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the options name their diagnostics where they had strings (D21, S29, S30)
- Changed output: tests/golden/config/severity-conflict.ozen | * | the options name their diagnostics where they had strings (D21, S29, S30)
- Changed output: tests/golden/config/severity-flag-json.ozen | * | the options name their diagnostics where they had strings (D21, S29, S30)
- Changed output: tests/golden/config/severity-order.ozen --options today --deny leftoverPart --deny vagueAmount | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the options name their diagnostics where they had strings (D21, S29, S30)
- Changed output: tests/golden/config/severity-order.ozen | * | the options name their diagnostics where they had strings (D21, S29, S30)
- Changed output: tests/golden/config/severity-saf-block.ozen | * | the options name their diagnostics where they had strings (D21, S29, S30)
- Changed output: tests/golden/config/severity-same-list.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the options name their diagnostics where they had strings (D21, S29, S30)
- Changed output: tests/golden/config/severity-same-list.ozen | * | the options name their diagnostics where they had strings (D21, S29, S30)
- Changed output: tests/golden/config/typed-options-cooks-zero.ozen --entry gohan --options today -c 0 | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/config/typed-options-servings.ozen --entry gohan --options today -s 5 | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/control/condition-on-an-error.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/control/condition-on-an-unknown-name.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/control/if-else.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/control/kitchen-local-name.ozen --entry gohan | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/control/kitchen-unwritten-field.ozen --kitchen home | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/control/repeat-count.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/control/repeat-zero-body.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/control/skip-chain.ozen --entry porkGinger | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/control/skip-in-made.ozen --entry top | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/control/skip-last-result.ozen --entry porkGinger | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/control/skip-last-result.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/control/skip-made-result.ozen --entry main | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/control/skip-serve.ozen --entry dinner | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/control/untaken-annotation.ozen --entry main | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/control/untaken-argument-name.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/control/untaken-arity.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/control/untaken-checks.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/control/untaken-dimension.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/control/untaken-refused.ozen --entry main | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/control/untaken-sort.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/control/untaken-undefined.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/cue/attended.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/cue/fragrant.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/cue/json.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/cue/no-time.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/decl/action.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/decl/axis.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the four global properties are fields of their owners, so their names are not reserved (D20, S68); then the old forms become SYN018 (D15)
- Changed output: tests/golden/decl/ingredient.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/decl/menu.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25); the four global properties are fields of their owners, so their names are not reserved (D20, S68); then the old forms become SYN018 (D15)
- Changed output: tests/golden/decl/recipe.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25); the four global properties are fields of their owners, so their names are not reserved (D20, S68); then the old forms become SYN018 (D15)
- Changed output: tests/golden/deepfry/burner.ozen --kitchen home --options today | * | Water has temp only and boilWater gives temp: boiling (D12, S62); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/defs/annotation-args.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62); the allergens are written and printed Allergen<...> (S25); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/annotation-forms.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/annotation-info.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/defs/annotation-property.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/defs/annotation-record-off.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/defs/annotation-targets.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/check-no-code.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/fields-forms.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22); then a list of foods as a parameter of an action without combine: true is TYP028 (D26, S76)
- Changed output: tests/golden/defs/fields-known.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/fields-sort.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/defs/fields-unknown.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/kind-axes.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/kind-dirt-parent.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/kind-enum-param.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/kind-equipment-param.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/kind-follow-unit.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/defs/kind-follow-uses.ozen --kitchen home | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/kind-follow-vessel.ozen --kitchen home | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/defs/kind-follow-vessel.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1)
- Changed output: tests/golden/defs/kind-food-type.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/kind-ingredient-parent.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/kind-kind-parent.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/kind-kitchen-places.ozen --kitchen home | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/kind-kitchen-tableware.ozen --kitchen home | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/kind-leaves-dirt.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/kind-leaves-target.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/kind-params.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the parameter names the axis surface to keep its subject, since the std no longer declares prep (D15)
- Changed output: tests/golden/defs/kind-part-extends.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/kind-part-traits.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/kind-plate-vessel.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/kind-rule-after.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/kind-trait-parent.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/kind-unit-dimension.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/kind-untyped-line.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/kind-uses.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/kind-value-param.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/kind-vessel-parent.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/local-same.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8); then the later of two actions that declared the same thing uses another tool or declares a state, to keep its subject (D-3)
- Changed output: tests/golden/defs/marker-in-parts.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/defs/meta-ignored-schedule.ozen --kitchen home --options today | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/defs/meta-ignored-schedule.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/defs/meta-ignored.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/defs/meta-syntax-error.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/defs/name-axes.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/name-builtins.ozen --kitchen home --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/name-builtins.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/name-check.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/name-default-food.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/name-default.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/name-initial-key.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/name-initial-value.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/name-kitchen-entry.ozen --kitchen home | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/name-leaves-dirt.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/name-leaves-target.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/name-output.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/name-param-requirement-forms.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/name-param-type.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/name-parent.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/name-part-extends.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/name-part-traits.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/name-plate-vessel.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/name-property.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/name-rule-after.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/name-rule-case.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/name-rule-target.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/name-takes.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/name-uses.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/name-value-param.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/param-angle-ok.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/unused-definition.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/defs/uses-args-known.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/diag/annotation-scope.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/diag/expect-suppresses.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/diag/expect-unfulfilled.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/diag/fix-suggestion.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/diag/nested-annotations.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/diag/precedence.ozen --deny leftoverPart | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/diag/select-by-name-prefix-group.ozen --warn LIN --deny strict | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/diag/severity-override.ozen --deny leftoverPart --allow vagueAmount | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/dim/density-convert.ozen | * | Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/dim/density-missing.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/dim/strict-group-extended.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/egg/beat-in-shell.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/egg/beat-mix.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/egg/beat.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/egg/boiled-peeled-cut.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/egg/crack-boiled.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/egg/crack-dirt.ozen --kitchen home | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/egg/crack-fry.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/egg/crack-twice.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/egg/crack.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/egg/cut-in-shell.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/egg/list-alt-mixed.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/egg/list-bound.ozen | * | the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/egg/list-fail.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/egg/list-ok.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/egg/list-pipe.ozen | * | the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/egg/list-trait-fail.ozen | * | cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/egg/list-trait.ozen | * | cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/egg/mix-list-in-shell.ozen | * | the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/egg/mixture-chicken-par.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/egg/mixture-par.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/egg/ne-match.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/egg/ne-no-axis.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/egg/ne-other.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/egg/ne-set.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/egg/no-shell-value.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/egg/peel-boiled.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/egg/peel-raw.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/egg/served-raw.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/egg/shell.ozen | * | new golden: cut refuses an egg in its shell, crack opens the shell, beat blends, a second crack is refused (S51, S52)
- Changed output: tests/golden/egg/water-mix.ozen | * | Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/builtins-other.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/estimates/bundle-extend | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/bundle-extend/pantry.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/cut-default.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/cut-explicit-default.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/cut-named-size.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/cut-nominal.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/cut-recut.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/cut-size-bounds.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/cut-size-keys.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/cut-size-not-property.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/cut-size-values.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/cut-through-make.ozen --entry dinner | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/cut-through-make.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/cut-type-same.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/cut-written.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/data-reversed.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/definitions-section.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/expect-mixed.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/estimates/expect-no-data.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/expect-off.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/extend-ingredient | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/extend-ingredient/pantry.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/extend-twice.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/inline-and-extend.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/json-off.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/json-on.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/json-unused.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/line-allowed.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/line-sorted.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/line-unsourced.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/liquid-all-liquid.ozen | * | the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/estimates/liquid-assembly.ozen | * | the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/estimates/liquid-contains.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/liquid-dry.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/liquid-equal.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/estimates/liquid-maybe-deny.ozen | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/liquid-maybe.ozen | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/liquid-off.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/liquid-order.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/liquid-single.ozen | * | Water has temp only and boilWater gives temp: boiling (D12, S62); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/estimates/liquid-soup-bowl.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/liquid-soup.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/liquid-substituted.ozen --kitchen home | * | the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/estimates/liquid-unknown.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/model-incomplete.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/off-bad-data.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/options-field-type.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/options-flag-wins.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/options-flag-wins.ozen --options other | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/options-off.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/order-deny-category.ozen --deny EST | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/order-deny-flag.ozen --deny unevenAddition | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/order-deny-options.ozen --options careful | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the options name their diagnostics where they had strings (D21, S29, S30)
- Changed output: tests/golden/estimates/order-deny-options.ozen | * | the options name their diagnostics where they had strings (D21, S29, S30)
- Changed output: tests/golden/estimates/order-deny.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/order-direct.ozen | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/order-equal.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/order-leaves.ozen | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/order-medium.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/order-no-doneness.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/order-no-hardness.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/order-no-heat.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/order-off.ozen | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/order-once.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/order-second.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/order-soft-medium.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/package-visible.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/sarif.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/schedule-kept.ozen --entry dinner --kitchen home --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/estimates/schedule-lowered-wash.ozen --kitchen home --options today --warn washInserted | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/schedule-lowered-wash.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/schedule-lowered.ozen --entry dinner --kitchen home --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/estimates/schedule-per-dish.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/section-annotations.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/section-dims.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/section-forms.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/section-hardness-value.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/section-heating-keys.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/section-inline.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/section-source.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/section-unknown-field.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/until-cue-no-time.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/until-estimated.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/until-fraction.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/until-mixture-hull.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/until-nested.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/until-no-data.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/until-off.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/until-record-origin.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/until-record.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/until-stage-first.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/estimates/until-stage-value.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/until-target.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/until-timed.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/until-uncut.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/until-vague-no-time.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/value-zero-at.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/estimates/value-zero-done.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/ir/group-display-only.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/ir/rational-amounts.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/ir/servings-changes-ir.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/ir/text-dump-format.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/ir/variants-as-choice.ozen --kitchen home | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/ir/waves-in-ir.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/kitchen/default-places.ozen --kitchen tiny | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/kitchen/no-variant-left.ozen --kitchen bare | * | the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/kitchen/recipe-arg-range.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/kitchen/requires-unmet.ozen --kitchen home | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/kitchen/variant-filtered.ozen --kitchen home | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/langitems/non-definition-names.ozen --kitchen home | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/langitems/other-name-override.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/langitems/reserved-each-kind.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the four global properties are fields of their owners, so their names are not reserved (D20, S68)
- Changed output: tests/golden/levels/check-stops.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/levels/critical-path.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/levels/first-variant-assumed.ozen --entry rice | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/levels/level-1-human-only.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/levels/provisional-assumed.ozen --entry gohan | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/levels/small-tools-assumed.ozen --entry greenSalad --kitchen home --options today | * | the input calls mix where it called toss, which leaves the std (D10, S61)
- Changed output: tests/golden/levels/small-tools-assumed.ozen | * | the input calls mix where it called toss, which leaves the std (D10, S61)
- Changed output: tests/golden/levels/small-tools-field.ozen --entry greenSalad --kitchen home --options today | * | new golden: a kitchen that writes smallTools replaces the tools it is taken to have (D20); then the kitchen writes smallTools as a list, as type Kitchen does (S105)
- Changed output: tests/golden/levels/small-tools-field.ozen --entry greenSalad --kitchen bare --options today | * | new golden: a kitchen that writes smallTools replaces the tools it is taken to have (D20); then the kitchen writes smallTools as a list, as type Kitchen does (S105)
- Changed output: tests/golden/limits-shared/bundle-exact.ozen --max-input-bytes 212 | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/limits-shared/bundle-exact.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1)
- Changed output: tests/golden/limits-shared/kitchen-exact --max-input-bytes 116 -k kitchen.ozen soup.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/limits-shared/kitchen-exact/soup.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1)
- Changed output: tests/golden/limits/internal-aliasDepth-exact.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/limits/internal-allergens-exact.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/limits/internal-allergens-over.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/limits/internal-allergens-twice.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/limits/internal-containsDepth-exact.ozen | * | the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/limits/internal-containsDepth-over.ozen | * | the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/limits/internal-dimensions-exact.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/limits/internal-dimensions-over.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/limits/internal-diners-exact.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/limits/internal-diners-over.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/limits/internal-makeDepth-exact.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/limits/internal-makeDepth-over.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/limits/internal-recipeParams-exact.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/limits/internal-recipeParams-over.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/limits/internal-typeDepth-exact.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/limits/internal-typeDepth-over.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/limits/internal-unitDepth-exact.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/limits/internal-unitDepth-over.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/limits/steps-exact.ozen --max-steps 47 | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/limits/steps-unknown-time.ozen --entry dinner --kitchen home --options today --max-steps 100 | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/linear/bound-list-edges.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/linear/bound-list.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/linear/double-use.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/linear/exact-amount.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/linear/leftover-part.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/linear/store-discard-silent.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/linear/unused-alias.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/linear/unused-allow.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/linear/unused-composite.ozen | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/linear/unused-expr.ozen | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/linear/unused-if.ozen | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/linear/unused-in-make-alone.ozen --entry dinner | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/linear/unused-in-make-only.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/linear/unused-in-make.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/linear/unused-ingredient.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/linear/unused-let.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/linear/unused-non-food.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/linear/unused-part.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/linear/unused-repeat.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/linear/unused-store-discard.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/menus/assemble-order.ozen --entry dinner | * | the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/menus/choose-breakdown.ozen --entry dinner --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/menus/choose-default-even.ozen --entry dinner | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/menus/make-bare.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/menus/make-buy-swap.ozen | * | the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/menus/make-servings-per-serving.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/menus/multiple-outputs.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/menus/output-contains.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/menus/output-properties.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/menus/output-type-checked.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/menus/output-type-default.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/menus/output-type-explicit.ozen | * | the input calls mix where it called toss, which leaves the std (D10, S61)
- Changed output: tests/golden/menus/recipe-arg-external.ozen --entry ramenTopping | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/menus/recipe-arg-external.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/menus/single-recipe-ir.ozen --entry curry | * | the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/menus/single-recipe-schedule.ozen --entry curry | * | the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/menus/single-recipe-wrap.ozen --entry curry | * | the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/menus/split-pass.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/menus/waves.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/mix/contents-shown.ozen | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/mix/explicit-combine.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/mix/mixture-hazard-allergen.ozen | * | the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/mix/new-value.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/modules/ambiguous-unused-ok | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/modules/forward-reference.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/modules/import-shadows-axis --entry gohan | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60); then the imported action shadows the axis temp to keep its subject, since the std no longer declares prep (D15)
- Changed output: tests/golden/modules/import-shadows-axis | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60); then the imported action shadows the axis temp to keep its subject, since the std no longer declares prep (D15)
- Changed output: tests/golden/modules/import-shadows-axis/pantry/house.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the imported action shadows the axis temp to keep its subject, since the std no longer declares prep (D15)
- Changed output: tests/golden/modules/name-from-path/pantry/fish.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/modules/prelude-implicit.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/modules/qualified-call-state.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/modules/qualified-call.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/modules/qualified-make --entry dinner | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/modules/qualified-make/pantry/house.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/modules/qualified-pipe.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/modules/qualified-unit-unknown.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/modules/qualified-unit.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/modules/top-folder-clash/deps/dashi/pantry/stock.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/names/case-insensitive-free.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/names/let-rebind.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/names/value-field-param.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/names/value-field.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/packages/dep-diag-suppressed/deps/dashi/stock.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/packages/dep-saf-shown | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/packages/dep-saf-shown/deps/dashi/stock.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/packages/requires-ok | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/packages/requires-ok/deps/dashi/stock.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/pan/backward-preheat.ozen --kitchen home --options today | * | Water has temp only and boilWater gives temp: boiling (D12, S62); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/pan/preheat-burner-two.ozen --kitchen home --options today | * | Water has temp only and boilWater gives temp: boiling (D12, S62); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/pan/preheat-burner.ozen --kitchen home --options today | * | Water has temp only and boilWater gives temp: boiling (D12, S62); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/pan/unattended.ozen --kitchen home --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/parts/aibiki-contains.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/parts/alias-hazard-any.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/parts/alias-name-in-diag.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/parts/alias-widest-range.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/parts/auto-discard.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/parts/fillet-yield.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/parts/part-trait-clash.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/people/allergy-choice.ozen --entry lunch --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/people/allergy-made.ozen --entry lunch --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/people/allergy-unmatched.ozen --entry lunch --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/people/choice-index-per-dish.ozen --entry lunch --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/people/choice-json.ozen --entry lunch --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/people/choice-use.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the input calls mix where it called toss, which leaves the std (D10, S61)
- Changed output: tests/golden/people/choose-buy-amount.ozen --entry lunch --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/people/choose-servings.ozen --entry lunch --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/people/choose-zero.ozen --entry lunch --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/people/count-recipe.ozen --entry gohan --kitchen home | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/people/diner-without-picks.ozen --entry lunch --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/people/even-split-servings.ozen --entry lunch | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/people/local-alternative-json.ozen --entry lunch --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/people/local-alternative.ozen --entry lunch --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/people/make-for-the-diners.ozen --entry lunch --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/people/member-after-an-error.ozen --entry bowl | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the input calls mix where it called toss, which leaves the std (D10, S61)
- Changed output: tests/golden/people/member-after-an-error.ozen | * | the input calls mix where it called toss, which leaves the std (D10, S61)
- Changed output: tests/golden/people/picks-buy.ozen --entry lunch --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/people/picks-make.ozen --entry lunch --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/people/picks-two.ozen --entry lunch --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/people/plate-default-vessel.ozen --entry dinner | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/people/plated-twice.ozen --entry lunch | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/people/recipe-entry.ozen --entry plainRice --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/people/servings-equal-to-people.ozen --entry lunch --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/people/unpicked-checked-options.ozen --options two | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/people/unpicked-checked.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/people/vessels-for-the-diners.ozen --entry lunch --options today --kitchen home | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/people/zero.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/pipe/ast-rules.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/pipe/ast.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/pipe/bare-name.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/pipe/chain.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/pipe/first-arg.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/pipe/named-only.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/pipe/precedence.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/pipe/unattended-builtin.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/pipe/unattended.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/quantity/count-options.ozen -s 2 | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/quantity/count-times-mass.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/quantity/count-with-pcs.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/quantity/ingredient-dimension-ok.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/quantity/ingredient-dimension.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/quantity/per-serving-json.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/quantity/per-serving-options.ozen -s 2 | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/quantity/per-serving-param.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/quantity/per-serving.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/quantity/servings-unknown.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/quantity/undetermined-amount.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/quantity/undetermined-once.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/quantity/undetermined-size.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/amount-missing.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/annotation-defined.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/annotation-unknown.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/buy-inline.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/category-allow-annotation.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/category-allow-record.ozen --allow REC | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/category-allow-warn.ozen --warn REC | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/category-allow.ozen --allow REC | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/continuation-ast.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/record/continuation-blank-comment.ozen | * | Water has temp only and boilWater gives temp: boiling (D12, S62); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/record/continuation-menu.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/record/continuation-one-line.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/record/continuation.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/record/coverage-json.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/coverage-parts.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/coverage-shared.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/coverage-uncovered.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/coverage.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/cue-added-off.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/cue-added-steps.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/cue-added.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/cue-collision.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/record/cue-json.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/cue-not-marked.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/default-argument.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/default-composite.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/default-food.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then a list of foods as a parameter of an action without combine: true is TYP028 (D26, S76)
- Changed output: tests/golden/record/default-ranged.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/default-time-with-until-record.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/record/default-time-with-until.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/record/default-written.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/header-annotation-order.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/lines-bad.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/lines.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/mark-problems | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/mark-problems/broth.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1)
- Changed output: tests/golden/record/marks-off-record.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/marks-off.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/marks-wrong-place.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/record/not-recorded-and-referred-record.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/not-recorded-and-referred.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/not-recorded-bad.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/not-recorded-json.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/not-recorded-kinds.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/not-recorded-outside.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/not-recorded-twice.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/not-recorded.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/origin-amount.ozen | * | Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/origin-argument-order.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/origin-argument.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/origin-choose.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/record/origin-composite-call.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/origin-duration-takes.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/origin-duration.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/origin-ingredient.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/origin-plate.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/origin-servings.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/origin-step.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/origins-json.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: tests/golden/record/origins-off.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: tests/golden/record/origins-scale.ozen -s 4 | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: tests/golden/record/origins-text.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: tests/golden/record/plate-supplied.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/position-bad.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/position-location-json.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/position-location-text.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/position-missing-servings.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/position-missing.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/position-nested-blocks.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/record/position-no-step.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/position-other-source-coverage.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/position-other-source.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/position-outside.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/position-pipe.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/position-plate-coverage.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/position-plate.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/position-range.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/position-servings.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/position-several.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/schedule-estimate.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/schedule-menu.ozen --entry dinner | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/schedule-none-json.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/schedule-none-sibling.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/schedule-none-two.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/record/schedule-none.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/servings-missing.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/record/servings-ways.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/source-default.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/source-missing.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/source-not-a-source.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/source-undefined.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/sum-two-units.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/supplied-amount-range.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/supplied-amount-unstated.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/supplied-bad-kind.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/supplied-kinds.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: tests/golden/record/supplied-no-reason.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/supplied-position.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/supplied-split-alone.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/supplied-step-pipe.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/supplied-twice.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/supplied-wrong-target.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/switch-bad-value | * | the std's actions have the effects of D24 (S54, S55, S60); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/record/switch-debug.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/switch-off-bare.ozen | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/switch-off-marked.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/switch-option.ozen | * | the std's actions have the effects of D24 (S54, S55, S60); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/record/time-unknown-ir.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/time-unknown-json.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/time-unknown-off.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/time-unknown.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/unstated-amount.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/record/unstated-argument.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/unstated-ast.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/unstated-enum.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/record/unstated-ir-json.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/record/unstated-ir-text.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/record/unstated-named-argument.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/unstated-no-range.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/unstated-place-off.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/unstated-place-tool.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/record/unstated-place.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/unstated-servings-per.ozen | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/unstated-servings-scale.ozen -s 4 | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/unstated-servings.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/unstated-steps-text.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/record/unstated-unused.ozen | * | Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/record/until-no-time-off-record.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/until-no-time-record.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/until-no-time.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/until-unstated.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/until-vague-off.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/until-vague-record.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/until-vague.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/vague-amount-quiet.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/vague-amount-strict.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/vague-argument-off.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/vague-argument.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/record/whole-bare.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: tests/golden/record/whole.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: tests/golden/removed/heating-bare.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/removed/props-hardness.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/removed/props-heating.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/removed/retired-select.ozen --allow parallelConsume --warn quotePlacement --deny whereUnsatisfied | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/result/alias-type.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/result/checked-in-make.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/result/declaration-kind.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/result/label-distinct.ozen --entry lunch --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/result/label-ir.ozen --entry dinner | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/result/label-json.ozen --entry dinner | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/result/label-kept.ozen --entry dinner | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60); the input calls mix where it called toss, which leaves the std (D10, S61)
- Changed output: tests/golden/result/label-kept.ozen | * | the input calls mix where it called toss, which leaves the std (D10, S61)
- Changed output: tests/golden/result/label-op-input.ozen --entry dinner | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the input calls mix where it called toss, which leaves the std (D10, S61)
- Changed output: tests/golden/result/label-op-input.ozen | * | the input calls mix where it called toss, which leaves the std (D10, S61)
- Changed output: tests/golden/result/nested-make.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/result/no-dish-type.ozen --entry dinner | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60); the input calls mix where it called toss, which leaves the std (D10, S61); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: tests/golden/result/no-dish-type.ozen | * | the input calls mix where it called toss, which leaves the std (D10, S61)
- Changed output: tests/golden/result/shape.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/safety/allergen-angle.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/safety/allergen-bowl.ozen --entry lunch --kitchen home --options today | * | the input calls mix where it called toss, which leaves the std (D10, S61)
- Changed output: tests/golden/safety/allergen-bowl.ozen | * | the input calls mix where it called toss, which leaves the std (D10, S61)
- Changed output: tests/golden/safety/allergen-in-portion.ozen --entry lunch --options today | * | the input calls mix where it called toss, which leaves the std (D10, S61)
- Changed output: tests/golden/safety/allergen-in-portion.ozen | * | the input calls mix where it called toss, which leaves the std (D10, S61)
- Changed output: tests/golden/safety/allergen-paren.ozen --options wheatFree | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/safety/allergen-paren.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/safety/allow-saf-stays-error.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/safety/cli-allow-saf.ozen --allow SAF --warn SAF | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/safety/raw-edible-exception.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/safety/raw-edible-mixture.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/safety/trait-angle-other.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/safety/undercooked-pork.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/samepot/bowl-continue.ozen --kitchen home --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/samepot/different-kind.ozen | * | Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/samepot/first-element.ozen --kitchen home --options today | * | Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/samepot/held.ozen --kitchen home --options today | * | Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/samepot/ir-json-continues.ozen | * | Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/samepot/new-vessel-single.ozen --kitchen home --options today | * | Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/samepot/new-vessel.ozen --kitchen home --options today | * | Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/samepot/no-wash.ozen --kitchen home --options today | * | Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/samepot/same-individual.ozen --kitchen home --options today | * | Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/samepot/same-vessel-fail.ozen | * | Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/samepot/same-vessel-ok.ozen | * | Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/samepot/through-season.ozen --kitchen home --options today | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the std's actions have the effects of D24 (S54, S55, S60); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: tests/golden/sched/backward-serve-at.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/sched/forward.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/sched/heat-direct-attribute.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/sched/heat-model.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/sched/heat-thickness-by-cut.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/sched/person-attributes.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/sched/preheat-occupies.ozen --kitchen home --options today | * | the allergens are written and printed Allergen<...> (S25); then the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/sched/priority-longest-path.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/sched/property-override.ozen --entry dinner --kitchen home --options today | * | new golden: soakTime and washTime of a kitchen entry and longWait of the options override the defaults (S66); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/range-duration-upper.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/sched/store-discard-in-schedule.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/sched/tie-node-order.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/sched/unattended-frees-hands.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/sched/unknown-time-certain.ozen --entry dinner --kitchen home | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/sched/unknown-time-expect.ozen --entry dinner --kitchen home --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/sched/unknown-time-far.ozen --entry dinner --kitchen home --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/sched/unknown-time-far.ozen --entry dinner --kitchen home --options today --deny washInserted | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/sched/unknown-time-long.ozen --entry dinner --kitchen home --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/sched/unknown-time-possible.ozen --entry dinner --kitchen home --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/sched/unknown-time-possible.ozen --entry dinner --kitchen home --options today --deny washInserted | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/sched/variant-earliest.ozen --kitchen home --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/sched/variant-info.ozen --kitchen home --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/serve/holds-json.ozen --entry dinner --kitchen home --options today | * | the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/serve/item-frozen.ozen --entry dinner --kitchen home --options today | * | the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/serve/long-wait-info.ozen --entry dinner --options today | * | Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/serve/use-within-backward.ozen --options today | * | the allergens are written and printed Allergen<...> (S25); then the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/serve/use-within-bad-arg.ozen | * | the allergens are written and printed Allergen<...> (S25); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/serve/use-within-basic.ozen --options today | * | the allergens are written and printed Allergen<...> (S25); then the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/serve/use-within-expr.ozen --entry bananaCream --options today | * | the allergens are written and printed Allergen<...> (S25); then the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/serve/use-within-ir.ozen | * | the allergens are written and printed Allergen<...> (S25); then the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/serve/use-within-json.ozen --options today | * | the allergens are written and printed Allergen<...> (S25); then the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/serve/use-within-kakiage.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/serve/use-within-missed-json.ozen --options today | * | the allergens are written and printed Allergen<...> (S25); then the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/serve/use-within-missed-no-delay.ozen --options today | * | the allergens are written and printed Allergen<...> (S25); then the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/serve/use-within-missed.ozen --options today | * | the allergens are written and printed Allergen<...> (S25); then the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/serve/use-within-no-consumer.ozen --options today | * | the allergens are written and printed Allergen<...> (S25); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/serve/use-within-on-alias.ozen | * | the allergens are written and printed Allergen<...> (S25); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/serve/use-within-on-ingredient.ozen | * | the allergens are written and printed Allergen<...> (S25); then the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/serve/use-within-range.ozen --options today | * | the allergens are written and printed Allergen<...> (S25); then the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/serve/use-within-two-consumers.ozen --options today | * | the allergens are written and printed Allergen<...> (S25); then the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/silent/annotation-dim.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/silent/annotation-keepwarm-name.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/silent/annotation-target.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/silent/body-marker.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/silent/check-undefined.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/choose-plate.ozen --entry lunch --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/convert-allergen.ozen --options today | * | cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/silent/convert-hazard.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25); then its conversions take two foods to keep its subject, since a conversion of one food is SYN018 (D15)
- Changed output: tests/golden/silent/default-enum.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/definition-as-value.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/effect-axis.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/effect-form.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/effect-value.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/field-typo.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/silent/heating-keys.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/silent/leaves-undefined.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/level-diners.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/levels-unknown.ozen --allow QQQ | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/local-unchecked.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/silent/make-args.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/silent/make-inner.ozen --entry dinner | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/make-not-recipe.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/silent/menu-no-serve.ozen --entry dinner | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/mixture-effects.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/mixture-shell.ozen | * | the allergens are written and printed Allergen<...> (S25); then a state effect's requirement is checked on the reached leaves (D-2)
- Changed output: tests/golden/silent/parent-kind.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/part-over.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/picks-undefined.ozen --entry lunch --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/picks-unmatched.ozen --entry lunch --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/plate-on-kind.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/plate-word.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/props-dim.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/silent/props-enum.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/silent/props-typo.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/silent/quantity-for-food.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/record-as-value.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/result-tuple.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/result-typo.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/silent/rule-unknown.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/servings-mismatch.ozen --entry lunch --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/std-replaced.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/takes-undefined.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8); then the later of two actions that declared the same thing uses another tool or declares a state, to keep its subject (D-3)
- Changed output: tests/golden/silent/unit-dim.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/uses-args.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/silent/uses-kind.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/stages/definitions-first --entry gohan | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/stages/entry-only.ozen --entry gohan | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/stages/made-lints-entry.ozen --entry dinner | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/stages/made-lints-every-make.ozen --entry dinner | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/stages/made-lints-no-entry.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/stages/make-entry-only.ozen --entry dinner | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/stages/make-fix.ozen --entry dinner | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/stages/make-trail-json.ozen --entry dinner | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/stages/make-trail-sarif.ozen --entry dinner | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/stages/no-entry-all.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: tests/golden/state/axes-reached.ozen | * | new golden: Oil, Cream and Miso, which had no axes, take effects on form, surface and temp without TYP027, and season, whip and dissolve give theirs (S45, S46); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: tests/golden/state/axis-contradiction.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/state/axis-unreachable.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22)
- Changed output: tests/golden/state/blend-after-pureed.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/state/blend-list.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/state/blend-single.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/state/boil-then-peel.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/state/boil-water.ozen | * | new golden: boilWater gives Water<temp: boiling>, and boil of water alone is TYP027, since Water has no doneness (S62); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/state/cooked-rice-alias.ozen | * | new golden: rice boiled or cooked by cookRice matches CookedRice and Rice<doneness: done> (S56)
- Changed output: tests/golden/state/cooked-rice-bought.ozen | * | new golden: a bought CookedRice prints CookedRice<doneness: done> and weighs by Rice's density (S57)
- Changed output: tests/golden/state/cut-coarser.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/state/cut-finer.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/state/grill-then-cut.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/state/identity-effects.ozen | * | new golden: the effects of loosen, drain, dissolve, warm, chill and season, and mix, rest and layer beside them (S60); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: tests/golden/state/omit-axis.ozen | * | the input heats dashi where it heated water, which has no doneness by D12, to keep its subject (P4-1); Water has temp only and boilWater gives temp: boiling (D12, S62)
- Changed output: tests/golden/state/peel-missing.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/state/prep-set-args.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/state/skin-cut-refused.ozen | * | new golden: cut refuses a whole onion whose skin is intact (S49)
- Changed output: tests/golden/state/skin-cut.ozen | * | new golden: a peeled onion cut to dice keeps skin: removed and passes a requirement of it (S48); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/state/skin-edible-cut.ozen | * | new golden: cut takes a whole SkinEdible carrot and pieces again (S50)
- Changed output: tests/golden/state/temp-initial.ozen | * | new golden: the std's foods start chilled, frozen or at room temperature by their traits, steamed noodles clumped, and warm gives temp: warm (S64); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/state/unwritten-axis-inherit.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/state/user-axis.ozen | * | the codemod moves the input to the new vocabulary, which moves positions (D22); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/state/whipped-alias.ozen | * | new golden: whip gives a food that matches WhippedCream, which carries milk (S58, S59)
- Changed output: tests/golden/state/whipped-alias.ozen --options milkFree | * | new golden: whip gives a food that matches WhippedCream, which carries milk (S58, S59)
- Changed output: tests/golden/std/prelude-contents.ozen | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/std/round-fish-fillet.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/syntax/annotation-target.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/syntax/omit-parens.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/typeargs/alternatives.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/typeargs/combination.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/typeargs/state-exact.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/typeargs/state-has.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/until/attended.ozen --options today | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/until/axis-not-declared.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/until/composite-until.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/until/food-data-later.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/until/fry-golden.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/until/json-until.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/until/list-time-and-until.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/until/list-time.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/until/missing-time.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/until/mix-until.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/until/model-done.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/until/nested-list.ozen | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/until/no-data.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/until/not-later.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/until/other-operator.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/until/pipe.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/until/schedule-range.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/until/simmer-par.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/until/syntax-ast.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/until/time-and-until.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/until/time-from-data.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/until/unordered-axis.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/until/user-action.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/until/value-only.ozen | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/until/water-first.ozen | * | new golden: the target of until: is the onion whichever is written first, since Water has no doneness (S63)
- Changed output: tests/golden/vessels/liquid-vessel-order.ozen --entry dinner | * | Water has temp only and boilWater gives temp: boiling (D12, S62); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: tests/golden/vessels/missing-own-vessel.ozen --entry don | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/vessels/missing-vessel-of-an-alternative.ozen --entry dinner | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/vessels/missing-vessel-of-the-second-dish.ozen --entry dinner | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53)
- Changed output: tests/golden/wash/allergen-not-relaxed.ozen | * | the std's actions have the effects of D24 (S54, S55, S60)
- Changed output: tests/golden/wash/drain-twice.ozen | * | new golden: drain removes wet, so a second drain is TYP006 (S54)
- Changed output: tests/golden/wash/soak-drain.ozen | * | new golden: soak leaves the food wet, so drain follows it (S55)
- Changed output: tests/golden/wash/uses-sink-hands.ozen --kitchen home --options today | * | Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12); then the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: samples/T1 --kitchen home --entry buriDinner | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the std's actions have the effects of D24 (S54, S55, S60); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: samples/T2 --kitchen home --options family --entry dinner | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: samples/T2 --kitchen home --options mixedUp --entry dinner | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12)
- Changed output: samples/T3a --kitchen noCooker --entry curryRice | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: samples/T3a --kitchen noCooker --entry dinner | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: samples/T3b --kitchen withDishwasher --entry curryRice --cleanup afterMeal | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: samples/T3b --kitchen withDishwasher --entry dinner --cleanup afterMeal | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: samples/T3b --kitchen withDishwasher --cleanup afterMeal --entry dinner | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: samples/T4 --entry karubiDon | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: samples/T4 --kitchen home --entry karubiDon | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: samples/T4 --entry rawKarubi | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: samples/curryRice --entry curryRice | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25)
- Changed output: samples/curryRice --kitchen home --entry curryRice | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25)
- Changed output: samples/curryRice --cooks 1 --entry curryRice | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25)
- Changed output: samples/curryRice --cooks 2 --entry curryRice | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25)
- Changed output: samples/curryRice --kitchen home --cooks 2 --entry curryRice | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25)
- Changed output: samples/menuB --entry curryRice | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25)
- Changed output: samples/menuB --kitchen home --entry curryRice | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25)
- Changed output: samples/menuB --kitchen home --cooks 2 --entry curryRice | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); the allergens are written and printed Allergen<...> (S25)
- Changed output: samples/menuC --kitchen home --entry dinner | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: samples/menuC --kitchen home --cooks 2 --entry dinner | * | Water has temp only and boilWater gives temp: boiling (D12, S62); the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); cookRice and whip give states, which the aliases CookedRice and WhippedCream name (S56-S59); the std's actions have the effects of D24 (S54, S55, S60); Water has no doneness, so the schedule names the stage of water, or of a mixture of foods without doneness, - where it named raw (D12); then a food in a value argument is held and printed by its type, coated(Salt) where coated(salt) was printed (S98)
- Changed output: samples/menuD | * | the input calls mix where it called toss, which leaves the std (D10, S61)
- Changed output: samples/menuD/salad.ozen | * | the input calls mix where it called toss, which leaves the std (D10, S61)
- Changed output: samples/menuE --kitchen home --entry juiceTime | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: samples/menuE --kitchen home --cooks 2 --entry juiceTime | * | the states are written and printed in form, skin, shell, surface and hydration by D24 (S45-S53); the allergens are written and printed Allergen<...> (S25)
- Changed output: tests/golden/decl/axis-shape-user.ozen | * | new golden: a program's own axes named shape and prep stay its axes (S72)
- Changed output: tests/golden/modules/import-shadows-axis/main.ozen | * | the imported action shadows the axis temp to keep its subject, since the std no longer declares prep (D15)
- Changed output: tests/golden/removed/allergen-paren.ozen | * | new golden: a trait argument in parentheses on an ingredient or a trait is SYN018 naming Trait<...> (S73)
- Changed output: tests/golden/removed/axis-prep.ozen | * | new golden: the std's old axis prep in an ingredient's axes, a requirement, an effect and a result type is SYN018 naming surface, hydration (S71)
- Changed output: tests/golden/removed/axis-shape.ozen | * | new golden: the std's old axis shape in an ingredient's axes and initial state, a requirement, an effect, an alias and a result type is SYN018 naming form, skin, shell (S70)
- Changed output: tests/golden/removed/conversion.ozen | * | moved from composite/convert-cooked, with a conversion to the alias CookedRice: a conversion of one food is SYN018 (S74)
- Changed output: tests/golden/removed/options-string.ozen | * | new golden: a string in allow, warn or deny is SYN018 (S77)
- Changed output: tests/golden/removed/toss.ozen | * | new golden: a call of toss, also after a pipe, is SYN018 naming mix (S78)
- Changed output: <global> | option.long-forms | debug options writes names in allow, warn and deny, not strings (D21)
- Changed output: tests/golden/actiondef/not-duplicate-uses.ozen | * | new golden: actions apart by their uses, a variant's uses or their parameters are not TYP039 (S83)
- Changed output: tests/golden/actiondef/override-not-duplicate.ozen | * | new golden: an action that overrides a std action by its name is NAM006, not TYP039 (S84)
- Changed output: tests/golden/composite/reach-place.ozen | * | new golden: an action without a state effect checks its requirement on every leaf (S86)
- Changed output: tests/golden/actiondef/list-param.ozen | * | new golden: a parameter [Food] of an action without combine: true is TYP028 at the parameter (S76)
- Changed output: tests/golden/actiondef/effect-missing.ozen | * | new golden: an action that declares no effect is TYP038 at its name (S79)
- Changed output: tests/golden/actiondef/source-takes.ozen --entry gohan | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8); then the later of two actions that declared the same thing uses another tool or declares a state, to keep its subject (D-3)
- Changed output: tests/golden/actiondef/source-takes.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8); then the later of two actions that declared the same thing uses another tool or declares a state, to keep its subject (D-3)
- Changed output: tests/golden/actiondef/source-uses.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/actiondef/takes-call.ozen --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/actiondef/takes-call.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/actiondef/takes-parameter.ozen --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/actiondef/takes-parameter.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/actiondef/takes-range.ozen --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/actiondef/takes-range.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/actiondef/takes-zero.ozen --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/actiondef/takes-zero.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/actiondef/time-name.ozen --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/actiondef/time-name.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/actiondef/unattended-action.ozen --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/actiondef/unattended-action.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/actiondef/unattended-takes.ozen --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/actiondef/unattended-takes.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/actiondef/unattended-uses.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/actiondef/unattended-variant.ozen --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/actiondef/unattended-variant.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/actions/no-overload.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/api/local-not-listed.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8); then the later of two actions that declared the same thing uses another tool or declares a state, to keep its subject (D-3)
- Changed output: tests/golden/args/count-param.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/args/default-unchecked.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/args/user-dimension.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/bounds/closed-zero-ok.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/bounds/exclusive-count.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/bounds/exclusive-empty.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/bounds/exclusive-from.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/bounds/exclusive-interval.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/bounds/exclusive-upper-inclusive.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/bounds/exclusive-upper-over.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/bounds/temperature-negative.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/cleanup/after-meal.ozen --entry dinner --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/cleanup/after-meal.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/cleanup/before-meal.ozen --entry dinner --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/cleanup/before-meal.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/cleanup/dishwasher-during-meal.ozen --entry dinner --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/cleanup/dishwasher-during-meal.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/cleanup/store-to-fridge.ozen --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/cleanup/store-to-fridge.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/cleanup/wipe-places.ozen --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/cleanup/wipe-places.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/composite/trait-as-type.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/composite/undefined-leaf.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/config/calibration-known.ozen --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/config/calibration-known.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/control/untaken-default-argument.ozen --entry main | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/control/untaken-default-argument.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/decl/local.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/fields-false.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/hands-builtin.ozen --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/hands-builtin.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/kind-follow-uses.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/kind-leaves-lines.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/kind-variant.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/defs/uses-args-inherited.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/estimates/schedule-kept.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/estimates/schedule-lowered.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/langitems/non-definition-names.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/limits/internal-actionParams-exact.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/limits/internal-actionParams-over.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/limits/internal-actionVariants-exact.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/limits/internal-actionVariants-over.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/modules/ambiguous-on-use/a.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/modules/ambiguous-on-use/b.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/modules/ambiguous-unused-ok/a.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/modules/ambiguous-unused-ok/b.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/modules/entry-recipe-only.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/modules/import-local/a.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/modules/no-entry.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/names/duplicate-definition.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/names/new-words.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/record/continuation-decl.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/record/default-every-dimension.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/record/schedule-none-serve-within.ozen --entry dinner --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/record/schedule-none-serve-within.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/removed/word-uses-for.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/improvement.ozen --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/improvement.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/meal-blocks-hands.ozen --entry dinner --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/sched/meal-blocks-hands.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/sched/meal-duration-from-interval.ozen --entry dinner --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/sched/meal-duration-from-interval.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/sched/prefer-fewer-tools.ozen --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/prefer-fewer-tools.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/prefer-fewer-washes.ozen --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/prefer-fewer-washes.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/prefer-less-waiting.ozen --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/prefer-less-waiting.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/prefer-pace-then-tools.ozen --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/prefer-pace-then-tools.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/prefer-steady-pace.ozen --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/prefer-steady-pace.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/prefer-tools-then-pace.ozen --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/prefer-tools-then-pace.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/preheat-backward.ozen --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/preheat-backward.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/preheat-cooled.ozen --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/preheat-cooled.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/preheat-lookahead.ozen --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/preheat-lookahead.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/preheat-occupies.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/sched/preheat-short-prep.ozen --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/preheat-short-prep.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/preheat-unattended.ozen --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/preheat-unattended.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/property-defaults.ozen --entry dinner --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/shared-cutting.ozen --entry dinner --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/shared-cutting.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/veg-before-meat.ozen --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/sched/veg-before-meat.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/serve/chilled-frozen.ozen --entry dinner --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/serve/chilled-frozen.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/serve/fridge-capacity-when-written.ozen --entry dinner --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/serve/fridge-capacity-when-written.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/serve/just-before-serve.ozen --entry dinner --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/serve/just-before-serve.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/serve/keep-warm-occupies.ozen --entry dinner --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/serve/keep-warm-occupies.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/serve/missed-json.ozen --entry dinner --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/serve/missed-json.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/serve/serve-within-missed.ozen --entry dinner --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/serve/serve-within-missed.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/serve/use-within-backward.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/serve/use-within-basic.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/serve/use-within-expr.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/serve/use-within-json.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/serve/use-within-kakiage.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/serve/use-within-missed-json.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/serve/use-within-missed-no-delay.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/serve/use-within-missed.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/serve/use-within-no-consumer.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/serve/use-within-range.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/serve/use-within-two-consumers.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/silent/annotation-typo.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/silent/default-dim.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/silent/duration-name.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/stages/definitions-first/pantry/house.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/state/ordered-ge.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/wash/dirt-from-leaves.ozen --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/wash/dirt-from-leaves.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/wash/hazard-not-relaxed.ozen --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/wash/hazard-not-relaxed.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/wash/no-drying.ozen --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/wash/no-drying.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/wash/rule-override.ozen --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/wash/rule-override.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/wash/same-food-same-state.ozen --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/wash/same-food-same-state.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/wash/staining-info.ozen --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/wash/staining-info.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/wash/uses-sink-hands.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8)
- Changed output: tests/golden/wash/wait-or-wash.ozen --kitchen home --options today | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/wash/wait-or-wash.ozen | * | the codemod marks its actions without an effect with waits: true, which moves positions (D8); then two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/actiondef/duplicate-takes.ozen | * | new golden: two actions that differ only in takes are TYP039 (S83); then TYP039 gives the position of the earlier declaration as a related span (S107)
- Changed output: tests/golden/actiondef/duplicate.ozen | * | new golden: a user's copy of the std's mix and a pair of user actions are TYP039 at the later one (S82); then TYP039 gives the position of the earlier declaration as a related span (S107)
- Changed output: tests/golden/actiondef/effect-kinds.ozen | * | a user's copy of a std action uses another tool or drops structural: true (D-3)
- Changed output: tests/golden/composite/convert-several.ozen | * | a user's copy of a std action uses another tool or drops structural: true (D-3)
- Changed output: tests/golden/sched/objective-order.ozen --entry dinner --options today | * | two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/sched/objective-order.ozen | * | two actions that declared the same thing are merged into one, which takes its time as a parameter where they took different times (D-3)
- Changed output: tests/golden/composite/reach-whip.ozen | * | new golden: a state effect's requirement is checked on the reached leaves, and whip reaches the sugar, which has form by D24 (S85)
- Changed output: tests/golden/typeargs/coated-food.ozen | * | new golden: a food in a value argument is compared and printed by its type, and lacks coated(Salt) removes the salt only (S98)
- Changed output: tests/golden/state/coated-twice.ozen | * | new golden: two coatings stay two items of the set (S99)
- Changed output: tests/golden/typeargs/value-arg-count.ozen | * | new golden: a value argument past the declared ones is NAM012 and a slot written twice NAM014 (S100)
- Changed output: tests/golden/typeargs/effect-compare.ozen | * | new golden: a comparison in an effect is TYP028 (S101)
- Changed output: tests/golden/typeargs/value-arg-definition.ozen | * | new golden: a property in a slot of a quantity is read for its value, and another definition or a quantity in a slot of a food is TYP015 (S102)
- Changed output: tests/golden/typeargs/compare-enum.ozen | * | new golden: a comparison on a slot of an enum that is not ordered is TYP013 (S103)
- Changed output: tests/golden/levels/small-tools-names.ozen --entry greenSalad --kitchen listed | * | new golden: a kitchen lists its small tools as type Kitchen does, and a name that is unknown or not a tool is an error (S105)
- Changed output: tests/golden/levels/small-tools-names.ozen --entry greenSalad --kitchen none | * | new golden: a kitchen lists its small tools as type Kitchen does, and a name that is unknown or not a tool is an error (S105)
- Changed output: tests/golden/modules/duplicate-local | * | new golden: local actions of two modules are not compared for D-3 (S106)
- Changed output: tests/golden/modules/duplicate-import | * | new golden: only the pair that one module sees is TYP039, with the earlier declaration as a related span (S106, S107)
- Changed output: tests/golden/typeargs/compare-range.ozen | * | new golden: a comparison with a range uses its lower end for >= and its upper end for <=, and > excludes its bound (S40, S42)
- Changed output: tests/golden/typeargs/value-arg-alias.ozen | * | new golden: aliases and the result types they name read value arguments (S36, S37)
- Changed output: tests/golden/state/whipped-plate.ozen | * | new golden: whipped cream plated on a flat plate is TYP014 (S59, D15)
- Changed output: tests/golden/names/axis-param-names.ozen | * | new golden: parameters named temp and skin and the value surface of doneness meet the axes without a diagnostic (D25)
- Changed output: tests/golden/levels/options-file-names --options extra.ozen main.ozen | * | new golden: an unknown name in options given by --options FILE is NAM017 (S30)
- Changed output: tests/golden/modules/options-names | * | new golden: an unknown name in the options of an imported module is NAM017 (S30)
- Changed output: tests/golden/modules/options-names --options today | * | new golden: an unknown name in the options of an imported module is NAM017 (S30)

---

## 10. Risks

- **R1. Hundreds of goldens change in Phase 4.** Each task lists its own lines in §9 before the gate; a line names one
  reason, so a change with two reasons is two lines. `G-SX-SAME` fails on any change not listed.
- **R2. The codemod rewrites a test's intent.** Its self-test has one case per rewrite, one untouched file and one
  empty input; `--only` keeps each task's rewrite apart; a golden whose diagnostics change beyond the predicted ones of
  §4.8 is read by hand before its line is written.
- **R3. D-3 finds duplicates among the goldens' own actions once D8 marks them `waits`.** §3.1 counts them at P5-4;
  each pair is merged in its golden, and the count is recorded there.
- **R4. `temp` starts at `frozen` for a user's ingredient that lists `temp` without `initial:`.** The reference
  states the rule (the first value unless `initial:` names another); plan 3 reads `temp` first and may give the axis
  a declared initial value.
- **R5. Matching value arguments slows the check.** `G-SX-TIME` bounds it at 1.5 times the range start, at P3-3 and
  at the end.
- **R6. A washed food is no longer "washed" once drained.** `surface has wet` is the only trace of washing until plan
  3 adds `soil`; the goldens that required `prep has washed` after a `drain` are listed in §9 and their tests keep
  their subject by requiring before the `drain` or by dropping the requirement.
- **R7. The new errors (`TYP038`, `TYP039`, `TYP028` for list parameters, the `SYN018` rows, value arguments) break
  user files that were accepted.** Each message names the fix; the changes ship in 0.4.0 with notes that name the
  commit of the codemod (D22).
