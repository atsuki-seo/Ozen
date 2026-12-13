# The ledger of amounts and safety: every value ends, edibility in one place, capacity, media and soil (plan 3)

- Written: 2026-12-13
- Source: the review `ozen-structure-redesign.md` (outside the repository): §4.1 (the axes and their initial values),
  §4.3 (the ledger of amounts), §4.4 (safety and edibility), §9 (plan 3), and revision 7 (R7.1–R7.3 and R7.5, the
  campaign of C2 and plans 2–6). Its trials for plans 3 and 4 are cited as "review plan34"
  (`trials/campaign-r7/plan34.md`, 12 rows for plan 3, with probes in `plan34-probes/`; the probes rerun at the range
  start are cited as "probe NN", and the copies of the probes moved to the vocabulary of plan 2 as "probe NNx").
- Repository: `atsuki-seo/Ozen`, on `main`, after plan 2 (`plans/README.md`, `ozen-states-effects.md`, range end
  `991eba6f`; the file moved to the index at `5b2ac2f7`).
- Rules: `.rulesync/rules/overview.md` (layers, gates, plans, publishing), `docs/gates.md` (goals, tiers, CI, the
  comparison of outputs). The standing goals of C2 and plan 2 (`G-API-EMIT-SAME`, `G-CORE-UNKNOWNS`,
  `G-CORE-UNREAD-FIELDS`, `G-CORE-STATE`, the time codes of `core/src/diag_times.def`) are prerequisites and are not
  redefined here.

## 0. How to read this plan

- This plan changes outputs. It ends when every output that differs between the range start and `HEAD` is a line of
  §9 with its reason, and nothing else differs (`G-LS-SAME`). Because the plan moves the inputs too (the codemod of
  D22 rewrites calls of `boil`, `parboil` and `cookRice`, and the names of retired codes), the comparison runs the
  range start's build on the range start's inputs and `HEAD`'s build on `HEAD`'s inputs, paired by path
  (`scripts/compare-outputs.py --base-inputs`, made by plan 2).
- The work is in the stages of plan 2: **R** (refresh: no output changes, Phase 1), then the rows that do not depend on
  plan 2 (edibility, the ending of every value, capacity: Phase 2), then the rows that read the vocabulary of plan 2
  (media, absorption, soil, whole sizes): **A** (added beside, Phase 3) and **M** (the std and the inputs move,
  Phase 4), then the removal of the old forms (Phase 5). Phase 6 holds the documents and the end (R7.1, D4).
- Each task ends in a command whose result decides it. The goals `G-LS-*` (§5) check only what the plan reaches; none
  of them counts decisions or lines of this file. A rule that outlives the plan is a row of `ci/goals.tsv` (§5.1).
- §2's decisions were settled by the review (revision 7: W1–W10 and R7.3, all taken as recommended by the owner on
  2026-12-12) or, where the review left them to the start of the plan (W8: P34-9, P34-11 to P34-14, and P56-Q6,
  which R7.3 gives to plan 3, and the details below), decided here by recommendation in the campaign, with no
  individual confirmation: every decision was decided by recommendation in the campaign at once. None is left open.
- An independent audit of the first draft (34 findings; §5.3, end) changed D4, D6–D9, D11–D13 and D15, added
  D25, §4.11 and the tasks P1-6, P2-1 and P2-6, and moved the generated documents into the tasks that change their
  sources.
- The values of `minDoneness` (D9) are facts of food safety decided by recommendation; R7.5 asks that they be listed
  in §9 at the end and in the report, and §8 hands them to the owner.
- A mutation check is kept as a self-test case, or as one line of the commit message when it breaks the
  implementation. §9 holds only the range start, the phase gates, the changed outputs and the end.
- Words: a **context** and a **path** are those of `scripts/compare-outputs.py` (`docs/gates.md`, "Layers and
  tables"). A **leaf** is a food that is not a mixture, or one food of a mixture (`Mixture<contains …>`). A value is
  **served** when it is plated in a menu or is the result of a recipe that ends a dish (`ozni_sema_finish_dish`). A
  value **ends** when it is served, stored, discarded, given to a step, absorbed or separated (D7). The **subject**
  of an action is its first food parameter. The **codemod** is `scripts/migrate-ledger.py` (D22).

---

## 1. Goal and scope

**Goal.** The amounts of a recipe add up in one ledger, and the checks of safety read one place each. Every value
ends (served, stored, discarded, given to a step, absorbed or separated), and a value that does not is an error;
every food has one `minDoneness` that decides whether it may be served at its doneness, from which `RawEdible`
follows, and `Hazard` keeps only its meaning for the dirt rules; a mixture's volume is the sum of its leaves' and is
compared with the vessel, pot and rice cooker that hold it; the liquid of `boil`, `parboil` and `deepFry` is an
argument that the action separates, the water of `cookRice` is an argument that the rice absorbs; a food that leaves
soil starts with soil on its surface, which washing and peeling remove and serving with it is an error; and a cut
size written larger than the whole food is reported. The std, the goldens, the samples and the documents move to
these forms; `safeDoneness` and a written `RawEdible` become `SYN018`, and `LIN005`, `LIN003` and `SAF005` are
retired for new codes.

### In scope

The rows of review plan34 §1 for plan 3 that still hold at the range start (§3), by name (R7.1: the 12 rows but the
windows of waiting):

- **The ending of every value** (P3-ending): `LIN006` (`unended`, error) for an unended value and an unended part;
  `LIN005` and `LIN003` retired (D6, D7).
- **Retired names** (found on the audit): the names of retired codes are `NAM017`, through a compiled list (D6).
- **The rest of the parts** (P3-parts): a part with `discard: true` ends by itself; another part must be ended (D7).
- **`minDoneness`** (P3-minDoneness): one field per ingredient; `safeDoneness` replaced; `RawEdible` derived; the
  std's values (D8, D9).
- **The successor of `SAF005`** (P3-SAF005): `SAF006` (`lightlyCooked`) (D6, D10).
- **`Hazard`** (P3-Hazard): read only by the dirt rules and the default of `minDoneness` (D8).
- **Capacity** (P3-capacity): the volume of a mixture, vessels in the check, pots, pans and rice cookers in the
  schedule, `ASM011` for a leaf without a volume (D11).
- **Media** (P3-medium): the water of `boil` and `parboil`, `boilFromCold`, the oil of `deepFry`, `separates:` (D12).
- **Absorption** (P3-absorption): the water of `cookRice`, `absorbs:` (D13).
- **Soil** (P3-soil): the initial `surface has soil`, `wash` and `peel` remove it, `SAF007` (`soilServed`), the dirt
  `soil` follows the surface (D14).
- **Whole sizes** (P3-whole-size): the field `size`, `TYP040` (`cutLarger`), the std's sizes (D15).
- **The split of the ledger** from `core/src/sema.c` into `core/src/ledger.c` (Q21, D21).
- **The layer exception marked `P3`** in `scripts/layer-exceptions.txt` (`SCH001` from the check layer, D23) and the
  two lines of `scripts/unread-fields.txt` that name plan 3 (`refuse`, D20).
- **The documents and lists**: `reference/language.md`, `reference/std.md`, `reference/ai-guide.md`,
  `reference/diagnostics.md`, `docs/concept.md`, `site/index.html`, `spec/coverage/std-lists.yaml`,
  `spec/coverage/std-relations.yaml`, `spec/sources/search-log.yaml`, the phrases.

### Out of scope (why)

- **The bound list** (P3-bound-list): done by C2's D6 (a list bound with `let` that ends a dish is its result element
  by element; probe 01d gives `SAF001` for the raw pork and no `LIN005`, §3). This plan adds only `LIN001` for an
  element that has already ended (S109, D7).
- **The windows of waiting** (P3-wait-window): plan 5, with the model of cooling (R7.3 P34-10, D5). The ledger's
  `temp: hot` never cools, so a window in the language would report only raw foods left out and read as "safe".
- **Concentration** (P4-concentration): plan 4 (D16); this plan gives it the masses of the leaves (separated media out,
  absorbed water in).
- **The serving temperature** (P4-serve-temp) and **the names a `dish`'s `check` reads** (P4-check): plan 4 (D17,
  D18).
- **The lid** (P56-Q6): its notation is decided here (D19); plan 5 adds it with the model of evaporation that reads it.
- **The refuse of an ingredient and of a part**: not read here; their lines of `scripts/unread-fields.txt` name plan 4
  (D20).
- **The initial `temp` of the std's meats** (`Pork`, `Chicken`, `Beef` start `room`, since they are not
  `Refrigerated`): a fact the windows of waiting read, so plan 5 (§8 of plan 2 handed it to the owner).
- **Boiled water that cools before it is used**: the ledger's `temp: boiling` holds until an effect changes it, so a
  long wait between `boilWater` and `boil` is not reported; plan 5, with the model of cooling.
- **The model of heating, the rise of a medium's temperature, evaporation**: the estimates (the layer rule of the
  overview); the ledger holds written values, declared effects and their arithmetic only.
- **`spec/vocab` and the other frozen folders**: `G-VOCAB-FROZEN` keeps them.
- **The version**: unchanged; the changes ship in 0.4.0, published after this plan (R7.1, W1, D2).

---

## 2. Decisions

### D1. Where to work, commits and pushing [decided]

- **Decision:** on `main`, as `.rulesync/rules/overview.md` says. Each phase ends with a gate that runs
  `scripts/goals.sh --push-local`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads the CI runs of the push
  before the next phase. Expected outputs and the code that produces them are separate commits
  (`G-REPO-SEPARATION`); a new test fails at the parent of the commit that makes it pass (`G-REPO-RED-FIRST`).
  (2026-12-13, settled by the repository's rules.)

### D2. Version [decided]

- **Decision:** unchanged (`0.3.0`); `VERSION` and `stdlib/package.ozen` do not change in the range, nor do
  `schemas`, `bindings` and `estimates` (`G-LS-SURFACE`). (2026-12-13, settled: R7.1 publishes 0.4.0 after this plan,
  in its own step of the campaign; no task of this plan touches the estimates' data, D11, D12.)

### D3. Goal prefix, range start, the comparison and the form of the goals [decided]

- **Decision:** the goals are `G-LS-*`; the range start is the `HEAD` just before the commit that starts this plan,
  recorded in §9; the changed outputs are the `- Changed output:` lines of §9. `G-LS-SAME` compares the range start's
  build on the inputs of a worktree of the range start with `HEAD`'s build on `HEAD`'s inputs
  (`scripts/compare-outputs.py --base-inputs`). `G-LS-TIME` times the range start on its own inputs. The plan's own
  goals are the commands of §5, run by hand at the tasks and the phase gates; none is a row of `ci/goals.tsv`. The
  rules this plan leaves are rows of standing goals (§5.1). (Decided by recommendation in the campaign, 2026-12-13;
  reason: the form of plan 2's D3, which ended green; `G-LS-SAME`, `G-LS-SURFACE` and `G-LS-TIME` read §9 of this
  file, and `G-REPO-NO-PLAN-DEPS` forbids a row that reads `plans/`.)

### D4. Order of the stages [decided]

- **Decision:** R (Phase 1: no output changes) → the rows that do not depend on plan 2 (Phase 2: edibility, the
  ending, capacity; each task adds its form and moves its inputs) → the rows that read plan 2's vocabulary, A (Phase 3:
  `separates:`, `absorbs:`, `size`, `SAF007` added beside, no std change) and M (Phase 4: the std's actions and data
  and the inputs move) → removal (Phase 5: `safeDoneness` and a written `RawEdible` become `SYN018`) → Phase 6
  (documents and end). Each phase ends at a gate (D1). The goldens are red between the commit of a task's new expected
  outputs and the commit of its implementation, as `G-REPO-SEPARATION` and `G-REPO-RED-FIRST` require, and, in a task
  that retires a code, also between its implementation and the commit that updates the existing outputs (D6); every
  other commit is green. A new golden that is green when it is added (it pins a behaviour the plan keeps) is a line of
  `scripts/red-first-exceptions.txt` with its reason. An existing golden whose output a task changes is not made again
  under a new name: it is a changed output of §4.12 and §9. (2026-12-12, R7.1 and R7.2: the rows that do not depend on
  plan 2 go first; the order inside the phases decided by recommendation in the campaign, 2026-12-13: the std's table
  of `minDoneness` comes before `RawEdible` is derived from it, so that no food is `RawEdible` for one task only; the
  second red stretch of a retirement decided on the audit, 2026-12-13.)

### D5. Scope against plans 4 and 5 [decided]

- **Decision:** the rows of §1. The windows of waiting go to plan 5 (R7.3 P34-10); concentration, the serving
  temperature and the names of a `dish`'s `check` stay in plan 4 (D16–D18); the bound list is out, done by C2.
  (2026-12-12, R7.1 and R7.3; the bound list found done at the range start, decided by recommendation in the
  campaign, 2026-12-13: probe 01d and `tests/golden/linear/bound-list` give `SAF001` for the raw pork and no
  `LIN005`, and a bound list left unused gives `LIN005` for each element, probe 01f.)

### D6. New codes and retired codes [decided]

- **Decision:** the registry gains, after `TYP039`, in this order:
  - `OZNI_DIAG(LIN006, LIN, unended, ERROR)`: a value or a part that does not end (D7); args: name, type.
  - `OZNI_DIAG(SAF006, SAF, lightlyCooked, WARNING)`: a food served at or above its `minDoneness` and below `done`,
    when its `minDoneness` lies strictly between `raw` and `done` (D10); args: ingredient.
  - `OZNI_DIAG(SAF007, SAF, soilServed, ERROR)`: a food served with `surface has soil` (D14); args: ingredient.
  - `OZNI_DIAG(ASM011, ASM, volumeUnknown, INFO)`: a leaf whose volume is unknown where a capacity is compared
    (D11); args: ingredient, the vessel or equipment.
  - `OZNI_DIAG(SCH013, SCH, equipmentOverflow, WARNING)`: a step whose food does not fit the capacity of the unit
    that holds it (D11); args: kind, amount, capacity.
  - `OZNI_DIAG(TYP040, TYP, cutLarger, WARNING)`: a written cut size larger than the whole food (D15); args:
    ingredient, size, whole size.
  `LIN005` (`unusedValue`), `LIN003` (`leftoverPart`) and `SAF005` (`lightlyCookedEgg`) become lines of
  `core/tests/diag-retired.txt`; their rows stay, as `G-CORE-DIAG-APPEND` wants, no code names them, and the
  reference lists them in its section of retired codes (C2's D14). A task that retires a code makes three commits, in
  this order, so that both `scripts/check-diag-registry.sh` (no registered code unused in the outputs, no retired
  code shown) and `scripts/rules_core.py diag-registry` (no retired code named in the code) pass at each: (1) the new
  goldens only (red); (2) the implementation: the new row, the new code reported, the old code's symbol gone from the
  code, the old code not yet retired, its existing outputs still showing it (red); (3) the existing `.out` files
  updated and the line of `core/tests/diag-retired.txt` added (green); since `scripts/rules_core.py diag-registry` wants
`core/src/diag_retired.def` equal to that list, the row joins commit (3), and the first rule of
`scripts/separation-rules.txt` excepts that file (a third column, found and decided at P2-5). The retired codes are also a compiled list,
  `core/src/diag_retired.def` (`OZNI_DIAG_RETIRED(CODE)`), which `core/src/levels.c` reads: a name of a retired code,
  the 9 of the range start and these three, written in `allow`, `warn`, `deny` or an annotation is `NAM017` like any
  unknown name, and `scripts/rules_core.py diag-registry` wants the list equal to `core/tests/diag-retired.txt`. The
  codemod rewrites the inputs that write one of the three new retired names (18, 14 and 1 at the range start); the
  golden `removed/retired-select` and `tests/cli/lr-retired-select.sh`, which pin today's silent acceptance of the 9
  old names, change. `SCH013` is a
  code of the schedule layer, the others of the layers of their categories (`core/src/diag_layers.def`). (2026-12-12,
  R7.3 P34-1: new codes, the old retired, `G-CORE-DIAG-APPEND` kept; one code for values and parts, the names, the
  other four codes and the treatment of retired names decided by recommendation in the campaign, 2026-12-13: an
  unended part and an unended value are one fault (U3); a retired name that still silenced something would be a
  name that does nothing, the U5 fault; the order of the commits and the compiled list decided on the audit,
  2026-12-13: at the range start `@allow(softBeforeHard)` of the retired `SCH004` passes in silence (`audit4/ann`).)

### D7. What ends a value [decided]

- **Decision:** a value ends when it is served, stored (`store`), discarded (`discard`), given to a step (any
  argument of a call, a combination, a `make`), absorbed (D13) or separated (D12), or when it is the result of its
  recipe. A part with `discard: true` ends by itself at the step that makes it. Every other value of a recipe or a
  menu (a `let`, an ingredient never used, a part of a tuple) is `LIN006` at its binding, with its name and type, an
  error. `allow` lowers it as it lowers any `LIN` error. An element of a bound list that has already ended is
  `LIN001` (`doubleUse`), as a second use of any value is. A food divided with `/` ends when its shares add up to
  the whole; the rest of one that does not is `LIN006` at the food's binding (decided on the audit of P6-4: at the
  end of Phase 5 `let half = pork / 2` and a step that uses `half` left the other half in silence). Before the retirements, a task of its own (P2-6) ends the
  values of the inputs whose subject is not the ending with the codemod's `discard` rewrite (after the binding
  statement), led by the `LIN005` and `LIN003` lines of each golden's expected output and by the diagnostics of
  `check --format json` for the samples; the goldens whose subject is the ending (`linear/unused-*`,
  `linear/leftover-part`, the parts and levels goldens that name the codes) keep them and change to `LIN006` in P2-7
  and P2-8. P2-6 records the count in §3.1. (2026-12-12, Q9:
  an unended value is an error; the list of endings and the treatment of the goldens decided by recommendation in the
  campaign, 2026-12-13: the list is §4.3 of the review, given to the forms the language has after plan 2; the task
  before the retirements and `LIN001` for a bound list decided on the audit: `discard(pork)` and then
  `let both = [onion, pork]` give no diagnostic at the range start, so the pork is ended twice and leaves the dish in
  silence (probe `dd` `b`).)

### D8. `minDoneness`, `RawEdible` and `Hazard` [decided]

- **Decision:** an ingredient has one `minDoneness`, a value of the axis `doneness`, written in `props`
  (`OZNI_FIELD("ingredient.props", "minDoneness", VALUE, "doneness", "")`); a part may write its own in its `props`
  (`OZNI_FIELD("part.props", "minDoneness", VALUE, "doneness", "")`), which is read before its ingredient's. A written
  `minDoneness` comes first, before every other source of the transition below. A food is served safely when each of its
  leaves has a `doneness` at least its `minDoneness`; a leaf below is `SAF001` (as at the range start, with the leaf
  and its doneness), at the plating and at the end of a recipe that ends a dish. An ingredient that writes none has
  `done` when it is `Hazard` and `raw` otherwise; until Phase 5 a written `safeDoneness` and then a written supertrait
  `RawEdible` (as `raw`) come before that default, so that every ingredient of the range start keeps its verdict. A
  food without the axis `doneness` takes `raw` only (`TYP013` for another value), and an ingredient written `Hazard`
  without the axis `doneness` and without `minDoneness: raw` is `TYP013` at its name (its default `done` cannot be
  reached; the golden `composite/convert-traits` gives its `Offal` the axis). An ingredient without the axis `doneness`
  that `contains:` an ingredient that must be cooked (its `minDoneness`, written or by default, above `raw`) and
  writes no `minDoneness: raw` is `TYP013` at its name in the same way (a `Tartare` that `contains: { Chicken }`; a
  `Mayo` that `contains: { Egg }` writes `minDoneness: raw`). `minDoneness` written twice in one `props` is
  `NAM014` (`duplicateArgument`) at the second: the registry has no code for a repeated field, and `NAM014` is the
  code of a value given twice (both decided on the audit of P6-4). A food whose `Hazard` is derived (the
  `contains:` of a `Hazard` ingredient, a conversion of several foods, the candidates of an alias) has no
  `minDoneness` of its own: each of its leaves keeps its own, and the check goes leaf by leaf as at the range start
  (a conversion's output without `doneness` is checked against the highest `minDoneness` of its inputs, reported with
  its lowest value, as today). The leaves of a mixture are told apart by their type, `doneness`, `minDoneness` (a
  part's and a conversion's included) and soil, so that each is checked whatever their order (decided on the audit of
  P6-4: `mix([akami, kama])` of a `Tuna` checked the first part only). `RawEdible` (the lang item) holds
  for a food exactly when its `minDoneness` is `raw`, and for a mixture when it holds for every leaf; the rules
  (`before RawEdible`) and requirements (`Food<RawEdible>`) read it so. `Hazard` is read by the core only for that
  default and for the dirt rules (`dirt rawMeat : Hazard`, `rule afterHazard`, the dirt a raw food leaves, the traits a
  mixture inherits); the checks of `SAF001` and `SAF006` never read it (`G-CORE-LEDGER`). In Phase 5 `safeDoneness` and a written `RawEdible` become `SYN018` (D24).
  (2026-12-12, §4.4 of the review and R16; the default and the order of the transition decided by recommendation in
  the campaign, 2026-12-13: the default copies the rule of the range start (`Hazard` and not `RawEdible` is checked
  against `done`), so that a user's `Hazard` ingredient is not left unchecked by the move — review plan34 proposed
  `raw` for every unwritten ingredient, which would let a user's raw scallop or oyster pass in silence; the error for a
  `Hazard` ingredient without `doneness` and the derived `Hazard` decided on the audit: at the range start an `Offal :
  Hazard` without `doneness` served raw gives nothing.)

### D9. The std's values of `minDoneness` [decided]

- **Decision:** every std ingredient writes `minDoneness` (`G-STD-STATIC` wants it on each). The values, with the
  general guideline behind each, are:

  | Ingredient | `doneness` axis | At the range start | `minDoneness` | Guideline |
  | --- | --- | --- | --- | --- |
  | `Pork` | yes | `Hazard`, checked against `done` | `done` | Japan forbids serving raw pork (MHLW, 2015: hepatitis E, *Salmonella*, parasites); heat the centre through |
  | `Chicken` | yes | `Hazard`, `done` | `done` | *Campylobacter* and *Salmonella*; MHLW's guidance heats the centre to 75 °C for 1 min |
  | `Beef` | yes | `Hazard`, `done` | `surface` | the bacteria of an intact block are on its surface, so heating the surface is enough (MHLW's standard for raw beef, 2011, heats the surface of a block; USDA allows whole cuts at 63 °C); the std does not tell minced beef from a block, which must be cooked through (§8) |
  | `Egg` | yes | `Hazard`, `safeDoneness: par` | `par` | *Salmonella*; Japan eats raw eggs only within a best-before date for raw eating, which the program does not know, so a raw egg stays `SAF001` and a `par` egg gets `SAF006` (D10), as at the range start |
  | `Buri` | yes | `Hazard`, `RawEdible` | `raw` | fish sold for sashimi is eaten raw; *Anisakis* is controlled by inspection and freezing before sale, outside the recipe |
  | `Rice` | yes | not checked | `done` | raw rice is not eaten; its starch is digestible only once cooked (design §4.4) |
  | `Potato` | yes | not checked | `par` | raw potato is not eaten (its starch is indigestible raw); `par` and not `done`, not from a pathogen guideline, so that a recipe of blanched potato can still be written (it gets `SAF006`, D10) |
  | `BeanSprouts` | yes | not checked | `done` | sprouts grow pathogens (EHEC, *Salmonella*) in warm, wet sprouting; MHLW and the makers advise heating them |
  | `SteamedNoodles`, `Naan`, `CurryRoux` | yes | not checked (start `done`) | `done` | sold cooked; the initial value meets it, so nothing changes |
  | `Onion`, `Carrot`, `Cabbage`, `Tomato` | yes | `Cabbage`, `Tomato` `RawEdible` | `raw` | eaten raw in salads; no pathogen guideline asks to cook them; soil is checked apart (D14) |
  | `Tofu`, `Milk`, `Dashi` | yes | `Tofu`, `Milk` `RawEdible` | `raw` | sold ready to eat or drink (milk pasteurised under Japan's milk ordinance); heating them is for taste |
  | `Lettuce`, `Cucumber`, `Wakame`, `Strawberry`, `Banana`, `Cornflakes`, `Cream`, `VanillaIce`, `ChocolateSauce`, `Dressing`, `Ice`, `Water` | no | `RawEdible` | `raw` | eaten as bought; a food without `doneness` takes `raw` only |
  | `Miso`, `Salt`, `Pepper`, `Oil`, `WorcesterSauce`, `Sugar` | no | not `RawEdible` | `raw` | seasonings eaten as bought |

  Served raw, rice, potato and bean sprouts are new `SAF001`s; beef served `surface` or `par` and a potato served `par`
  get `SAF006` (D10), where beef got `SAF001` at the range start; `Onion`, `Carrot`, `Dashi` and the six seasonings are
  newly `RawEdible`, which the rules `afterSoiled` and `afterSmelly` read. The values carry no `@source`:
  `G-STD-PROVENANCE` asks a source of quantities only, and the guidelines are general ones; §8 hands the table to the
  owner, and §9 repeats it at the end (R7.5). (Decided by recommendation in the campaign, 2026-12-13; reason: the
  values of the range start are kept wherever the std had one, and design §4.4 names rice and potato; review plan34's
  table is followed, with bean sprouts added from the guidance on sprouts; beef at `surface` and potato at `par`
  decided on the audit, 2026-12-13.)

### D10. The successor of `SAF005` [decided]

- **Decision:** `SAF006` (warning) is given for a leaf served whose `minDoneness` lies strictly between `raw` and
  `done` (`surface` or `par`) and whose `doneness` is at least that and below `done`; a leaf whose `minDoneness` is
  `raw` or `done` never gets it. `SAF005` is retired (D6). With D9 it is given for the egg, beef and potato.
  `SAF006` keeps its severity as the errors of `SAF` do: `allow`, `warn` and the options neither hide nor lower it,
  and one that tries gives `SAF002` (`fixedSeverity`), at the annotation, or at the start of the file for a flag or
  the options, which also holds for a flag that tries to lower an error of `SAF` (decided on the audit of P6-4).
  (2026-12-12, R7.3 P34-4.)

### D11. Capacity: the volume of a food, and where it is compared [decided]

- **Decision:** the volume of a food is the sum of its leaves' volumes, each from its amount (a count through
  `unitWeight`) and `density`; one function computes it, and `volume(x)` in a requirement, the vessel check and the
  schedule call it. A leaf whose volume is unknown gives `ASM011` (info) naming the leaf and the vessel or equipment;
  the sum of the known leaves is then a lower bound, judged in the three values of plan 2's D6: above the capacity it
  is the definite overflow (the code at its warning), not above it the overflow is possible (the code as an info, a
  warning with `--strict`). The volume of a food that absorbed another (D13) is the sum of the two volumes, not its
  mass divided by the subject's density. A vessel's `capacity` is compared in the check layer (`plate_capacity`), per
  serving (the servings of `-s` divide the food first), as at the range start; a `shared` plate is compared whole, a
  `perPerson` plate of a menu is divided by its `people` (or `-s`), and with `on A or B` each vessel the plate is given
  is compared (decided on the audit of P6-4); and `SCH001` becomes a code of the check layer
  (`OZNI_DIAG_CODE_LAYER(SCH001, CHECK)`, D23). A pot, a container, a frying pan and a rice cooker are compared in the
  schedule layer, where the unit of a step is chosen: the check computes the volume (or mass) of each step's food,
  records it on the step's request, and gives `ASM011` there when a leaf has none and the kitchen has a unit of the
  step's kind with a written `capacity`; among the units that can take a step, the schedule prefers one whose written
  `capacity` holds that food, and when the chosen one does not hold it the step gets `SCH013` (warning). A pot holds the whole step, so its comparison
  follows the servings. `volume(x)` in a `uses` requirement is the same lower bound: a requirement the known sum cannot
  decide is `KIT002` as a possible violation (an info, a warning with `--strict`) beside `ASM011`. The food compared is every food argument of the step (the subject, a medium, an absorbed food), but for
  a `RiceCooking` unit, whose capacity names the rice it cooks, the subject only. A `capacity` of a mass
  (`FryingPanSpec`) is compared with the mass, and a leaf whose mass is unknown gives `ASM011` there. A unit with no
  written `capacity` is not compared. A quantity in the arguments of a diagnostic whose decimal does not end is
  written to one decimal for the reader (`3600/7..800 ml` is `514.3..800 ml`); the IR keeps the exact fraction (decided
  on the audit of P6-4). The std's actions
  declare no capacity in `uses` (a `uses` requirement unmet is `KIT002`, an error, and an overflow stays a warning).
  (2026-12-12, R7.3 P34-2: vessels in the check, pots and rice cookers in the schedule, `ASM` info for a leaf without
  a density; the code, the preference, the rice cooker and the frying pan decided by recommendation in the campaign,
  2026-12-13: the sum is slightly large where foods dissolve, so an overflow is a warning (§4.3-4 of the review);
  rice cookers are sold by the rice they cook (`gou`); the lower bound and the volume after absorption decided on the
  audit, 2026-12-13.)

### D12. Media: the water of `boil` and the oil of `deepFry` [decided]

- **Decision:** an action declares a food parameter whose food it drains off and discards after the step with a body
  field `separates: NAME` (`OZNI_FIELD("action", "separates", NAMES, "Name", "")`); `NAME` must be a food parameter that
  is not the subject (`TYP028` otherwise). The separated food ends at the step (D7), and its amount is not part of the
  output. The medium is a parameter named by its liquid, written by position or by name: `in` stays a reserved word
  (probe 15c). The std's actions become:
  - `boil(x: Food, water: Water<temp: boiling>, time: Time in 0 s<..) -> x<doneness: done>` with `separates: water`;
  - `parboil(x: Food, water: Water<temp: boiling>, time: Time in 0 s<..) -> x<doneness: par>` with
    `separates: water`;
  - `boilFromCold(x: Food, water: Water, time: Time in 0 s<..) -> x<doneness: done>` with `separates: water`, new,
    for foods put in cold water (potatoes); its `uses` and `takes` are `boil`'s;
  - `deepFry` keeps `oil: Oil` and gains `separates: oil`;
  - `simmer` keeps its liquid: it is written in the list of foods (`simmer([carrot, dashi], …)`), as at the range start.
  Water that has not been boiled given to `boil` is `TYP006` at the water, whose `--fixes` suggest `boilWater`; a call
  without water is `NAM012`. The phrases `action-boil` and `action-parboil` name the water ("Boil {$x} in {$water}
  for {$time}"). D-3's comparison (`same_action`) compares `separates` and `absorbs` as it compares the marks. The
  shopping list keeps listing the water and the oil, as it lists any written ingredient at the range start. The
  codemod's `medium` rewrite moves the calls of `boil` and `parboil` (82 goldens, 2 renderer inputs and 6 inputs at the range start): `boil` of
  water alone becomes `boilWater` of that water (`boil(water, …)` and `simmer(water, …)` are `TYP027` at the range
  start, `audit4/tea`); `boil` of another liquid of the std alone (`dashi`) becomes `simmer`; any other call gets
  `boilWater(NAME)` of a new ingredient `boilingWater: Water 1 L` of its recipe (the type is written: an ingredient
  line without one names a type from the variable, `BoilingWater`, which is `NAM001`, `audit4/bw`). (2026-12-12, §4.3-2 of the review and Q11: the medium is an argument, the water
  of `boil` boils first, a cold start is another action; the name of the parameter, the field and the codemod decided
  by recommendation in the campaign, 2026-12-13, P34-9: `deepFry` already takes its oil as `oil`, so a parameter named
  by its liquid needs no new word and no rename, and the role is the one field the ledger reads; plan 2's `boilWater`
  gives the `Water<temp: boiling>` that the requirement reads (probe 15d).)

### D13. Absorption: the water of `cookRice` [decided]

- **Decision:** an action declares a food parameter whose food its subject takes in with a body field
  `absorbs: NAME` (`OZNI_FIELD("action", "absorbs", NAMES, "Name", "")`), `NAME` a food parameter that is not the
  subject (`TYP028` otherwise). The output keeps the subject's type and states; its amount is the subject's plus the
  absorbed food's, summed as a combination sums (by mass; `TYP002` where the dimensions differ and a density is
  missing). `cookRice(x: Rice<hydration: soaked>, water: Water) -> x<doneness: done>` gains `absorbs: water`; the
  codemod's `absorb` rewrite gives each of the 51 inputs that call it an ingredient `riceWater: Water AMOUNT`, the type
  written as in D12: 1.5 times the rice's
  written number in `ml` for an amount in `g` (the usual ratio by mass for white rice), 1.2 times in the same unit for
  a volume (the usual ratio by volume), `400 ml` otherwise. A food parameter
  beyond the subject that names neither field is consumed by the step as at the range start (`season`'s `with:`), and
  plan 4 decides it with concentration (D16). An absorbed food, and a consumed one (a food parameter as `separates`
  and `absorbs` name them, not an optional one), stays a leaf held by the output and is judged at its own doneness and
  with its own soil: its doneness is the value after the step's effect when that effect changes `doneness` (water
  cooked with the rice by `cookRice`), and the value it had when absorbed otherwise; it is `SAF001` below its
  `minDoneness` and follows D10 at or above it. A later step whose effect raises the output's doneness raises the held
  leaf's too, so `stuff(tofu, chicken) |> fry` passes. Each field may name several parameters, and each name is
  checked (`TYP028` for each) (decided on the audit of P6-4; the held leaf's own doneness decided by the owner after
  it, 2026-12-13: with the output's doneness, raw chicken soaked into cooked rice passed in silence). (2026-12-12, §4.3-3 of the review and R9: the water is an ingredient and
  its mass is added, without predicting how much is taken up; the field decided by recommendation in the campaign,
  2026-12-13: at the range start `cookRice([rice, water])` passes and keeps the water as a leaf of a mixture (probe 03b),
  which is not what cooking rice does.)

### D14. Soil [decided]

- **Decision:** a food whose ingredient `leaves: soil` starts with `surface has soil` (no data is added: the dirt that
  a food leaves and the soil on its surface are one fact). `wash` gives `surface lacks soil` beside `surface has wet`;
  `peel` gives `surface lacks soil` beside `skin: removed, shell: open`; no heating action removes it. A leaf served
  with `surface has soil` is `SAF007` (error), at the plating and at the end of a recipe that ends a dish, where
  `SAF001` is checked. A food leaves the dirt `soil` on what it touches only while its surface has soil, as a food
  leaves the dirt `rawMeat` only while it is raw. An ingredient that `leaves: soil` without the axis `surface` (as
  `Water`, whose only axis is `temp`) is `TYP013` at its name: its soil could never be washed off. (2026-12-12, §4.1 and §4.4 of the review; P34-11 decided by
  recommendation in the campaign, 2026-12-13: washing and peeling remove soil, heating does not, the check is
  `SAF001`'s; plan 2's `surface` and `skin` give the places, and `wash`'s effect is a set axis, so `lacks soil` sits
  beside `has wet`; the error without `surface` decided on the audit, 2026-12-13.) A conversion of several foods gives
  its output their soil, as it gives their `minDoneness` (D8): a paste ground from an unwashed carrot is `SAF007`
  naming the carrot (decided on the audit of P6-4).

### D15. Whole sizes [decided]

- **Decision:** an ingredient may write `size: RANGE` (a `Length`) in `props`
  (`OZNI_FIELD("ingredient.props", "size", QUANTITY, "Length", "")`), the longest dimension of the whole food (a
  carrot's length, not its width, so that a 40 mm roll cut of a 30 mm wide carrot is not reported). A step that gives
  a written size to a leaf whose `form` is not `pieces` (a whole food, or one already blended; `cut` or a user's action
  whose effect is `pieces(style, size)`) is compared with it in the three values of plan 2's D6: a
  written size whose lower end exceeds the upper end of the whole size gives `TYP040` (warning); one that exceeds it
  in part gives `TYP040` as a possible violation (info, a warning with `--strict`); the default size of `cut` and a
  food without `size` are not compared. The std writes `size` with `@source(provisional)` and a line of
  `spec/sources/search-log.yaml` for `Onion`, `Carrot`, `Potato`, `Cabbage`, `Tomato`, `Cucumber`, `Strawberry` and
  `Banana`, the std's produce that is cut whole. (2026-12-12, R7.3 P34-5: written sizes only; the severity and the
  list decided by recommendation in the campaign, 2026-12-13: the values are provisional, so a definite violation is a
  warning and not an error, and meats and fish are bought cut to no fixed size.) The field is read, and the comparison
  made, by functions of `core/src/ledger.c`, which `cut`'s effect calls: the literal rule of `G-CORE-STATE` covers
  `state.c` and `sema.c` only, where `size` names the value argument of `pieces`. The field `size` of an ingredient and
  the value argument `size` of `pieces(style, size)` do not meet: one is read from `props`, the other from a state, and
  no diagnostic names either by the other (decided on the audit, 2026-12-13).

### D16. Concentration (P34-12) [decided]

- **Decision:** plan 4. This plan gives it what the ledger owes: the IR keeps each leaf's amount, a separated medium
  leaves the output (D12), an absorbed food adds its mass to the subject's (D13); `season`'s seasoning is consumed
  without adding its mass, as at the range start, and plan 4 decides it with the definition of concentration.
  (Decided by recommendation in the campaign, 2026-12-13; reason: the definition belongs to `dish`, and whether a
  seasoning stays a leaf changes the printed type of every seasoned food, which plan 4 rewrites anyway.)

### D17. The serving temperature (P34-13) [decided]

- **Decision:** plan 4; this plan adds no `temp` requirement at the plating. (Decided by recommendation in the
  campaign, 2026-12-13; reason: it is a field of `dish`, and `@chilled`, `@frozen` and `piping` are annotations that
  `dish` reworks.)

### D18. The names a `dish`'s `check` reads (P34-14) [decided]

- **Decision:** plan 4. (Decided by recommendation in the campaign, 2026-12-13; reason: `dish` does not exist before
  plan 4.)

### D19. The lid (P56-Q6) [decided]

- **Decision:** the notation is an optional argument `lid: Lid = uncovered` of `simmer` and `boilFromCold`, with
  `enum Lid { uncovered, ajar, covered }`; plan 5 adds it with the model of evaporation that reads it, and this plan
  adds nothing. (Decided by recommendation in the campaign, 2026-12-13, as R7.3 gives P56-Q6 to plan 3; reason: an
  argument is chosen by the cook, which a variant chosen by the schedule is not; a value that no code reads is what
  `G-CORE-UNREAD-FIELDS` refuses; the values avoid `on` and `off`, whose phrase keys mean the options (plan 2's D25);
  `boil` and `parboil` are left out, since their water is drained.)

### D20. `refuse` [decided]

- **Decision:** not read in this plan; the two lines of `scripts/unread-fields.txt` (`ingredient.props refuse`,
  `part.props refuse`) name plan 4 (the dish's amounts of what is eaten). (Decided by recommendation in the campaign,
  2026-12-13; reason: C2 wrote "plan 3 reads the refuse", but the refuse is the share not eaten (an egg's shell, a
  wing's bones), which no check of this plan compares: capacity holds the whole food, and the std's eggs are counted
  in `pcs`, which a share of mass does not divide.)

### D21. The split of the ledger [decided]

- **Decision:** the checks of the ledger move from `core/src/sema.c` to `core/src/ledger.c` (check layer, a line of
  `scripts/layers.txt`): the end of a dish (`ozni_sema_finish_dish`), the check of edibility (`check_cooked`,
  `check_cooked_one`), the report of unended values and parts (`report_unused`, `report_left`), the checks of a plate
  (`plate_capacity` and the liquids of a vessel) and the volume of a food (`to_volume`). A lint goal `G-CORE-LEDGER`
  (`scripts/rules_core.py ledger`) keeps it: the functions of `scripts/ledger-functions.txt` are defined in
  `ledger.c` only; one function, marked `volume`, converts an amount to a volume; and no function the list marks
  `edibility` (the checks of `SAF001` and `SAF006`) names the lang item `Hazard`, which the function marked `default`
  (the default of `minDoneness`) reads. The goal judges as `G-CORE-STATE` does: it splits `ledger.c` and `sema.c`
  into function bodies with `function_bodies` of `scripts/rules_core.py`, and looks in each body for its definition,
  for `LANG(Hazard)` and, for the volume, for `density` beside `LANG(Volume)`; each rule has a self-test case that
  plants one violation (decided on the audit, 2026-12-13). (Decided by recommendation in the campaign, 2026-12-13; reason: Q21 splits the check's parts when plans 2
  and 3 rewrite them; the form of plan 2's `G-CORE-STATE`, which ended green; the rule on `Hazard` makes D8's "read
  only by the dirt rules" a check.)

### D22. The codemod [decided]

- **Decision:** `scripts/migrate-ledger.py [--only REWRITE[,REWRITE…]] FILE…` rewrites `.ozen` files; the rewrites are
  `names` (the retired names of D6 to `unended` and `lightlyCooked`), `discard` (`discard(NAME)` after the statement
  that binds each name a `LIN005` or `LIN003` line of the file's expected output names), `medium` (D12), `absorb`
  (D13), `min-doneness` (`safeDoneness:` to `minDoneness:`) and `raw-edible` (a supertrait `RawEdible` of an
  ingredient leaves the list and its `props` gain `minDoneness: raw`). Running it twice changes nothing. Its self-test
  `scripts/test-migrate-ledger.sh` has one case per rewrite, one for `--only`, one for a file it must leave alone and
  one for an empty input. It is written in Phase 1 and not applied; Phases 2, 4 and 5 apply it; Phase 6 removes it
  with its self-test line, and the release notes of 0.4.0 name the commit that holds it. (Decided by recommendation in
  the campaign, 2026-12-13; reason: plan 2's D22, which ended green with the same life.)

### D23. The layer exception of plan 3 [decided]

- **Decision:** `scripts/layer-exceptions.txt` has one line marked `P3` (`OZNI_D_SCH_vesselOverflow` at
  `core/src/sema.c`); `core/src/diag_layers.def` gains `OZNI_DIAG_CODE_LAYER(SCH001, CHECK)`, the line goes, and
  `scripts/check-layers.py` drops `P3` from `PLANS`, and the comment of `scripts/layer-exceptions.txt` names
  "(P4 to P5)"; the self-test case `exception-plan-p3` names `P4`, and a case
  `plan-p3-refused` is added. (Decided by recommendation in the campaign, 2026-12-13; reason: D11 keeps the vessel
  check in the check layer, so the code is that layer's, as plan 2's D18 did for `SCH002`; a mark of an ended plan
  would keep accepting new exceptions.)

### D24. The old forms that become `SYN018` [decided]

- **Decision:** rows of `core/src/removed.def`: `OZNI_REMOVED(SAFE_DONENESS, FIELD, "ingredient.props",
  "props.safeDoneness", "minDoneness")` and `OZNI_REMOVED(RAW_EDIBLE, TRAIT, "ingredient", "RawEdible",
  "minDoneness: raw")`, the second of a new kind `TRAIT` (a name in the supertrait list of an ingredient or of a
  `trait`, or in a part's `traits:`; the replacement is written in the ingredient's or the part's `props`). `RawEdible`
  in a requirement, a rule or `Food<…>` keeps working. The rows come in Phase 5, after every tracked `.ozen` file has
  moved (`G-CORE-CURRENT-SYNTAX`). (Decided by recommendation in the campaign, 2026-12-13; reason: D8 gives one place,
  and a second way to write it would be the U3 fault; plan 2's D15 did the same for its old forms.)

### D25. Documents and tests outside the goldens [decided]

- **Decision:** a task that changes the code or the behaviour also changes, in the same task, what repeats it: the
  documents `tools/refgen/refgen.py` writes (`reference/diagnostics.md`, `reference/std.md`, `reference/ai-guide.md`,
  regenerated, never edited by hand; `ai-guide.md` is made from the blocks of `reference/language.md`), the tables and
  the examples that run of `reference/language.md`, `site/index.html`, the renderer inputs, the CLI cases, the unit
  tests and the samples' `expect.yaml` that name what it changes (§7 lists them). Phase 6 writes prose only. A claim
  that no gate decides is not an S item: `reference/std.md` lists actions only (`gen_std`), so the table of D9 is
  prose of `stdlib/README.md` (P6-2), and the phrases checked are those `renderers/tools/phrases-check.mjs` wants (an
  action's, a diagnostic's), not the fields'. `G-SAMPLE-UNUSED` (`scripts/rules_docs.py unused`) looks for `unended`
  in the samples in place of `unusedValue`. (Decided on the audit, 2026-12-13; reason: `G-DOCS-REFERENCE` fails at the
  first commit whose generated documents are stale, and a task that leaves a CLI case or a renderer input behind fails
  its gate.)

---
## 3. Facts (2026-12-13, at the range start)

- The range start is `5b2ac2f7` (the end of plan 2, its file moved to the index). The probes of review plan34 rerun
  there with `build/core-gcc-release/ozen` (`p34now/*`, run in a scratch folder; the probes that write the
  vocabulary of the review's time were moved to plan 2's (`toss` to `mix`, `shape` to `form`) as probes 05b, 06b, 07b,
  15a and 15b). What changed since review plan34 (`aa9341d3`):
  - The bound list is done (C2's D6): `let both = [p, pork]` that ends a dish gives `SAF001` for `Pork` and no
    `LIN005` (probe 01d); a bound list left unused gives `LIN005` for each element (probe 01f).
  - `boilWater` gives `Water<temp: boiling>` (probe 02d), and `Water` has no `doneness`, so `boil(water, 3 min)` alone
    is `TYP027` (probe 04b `waterOnly`).
  - `Water<temp: boiling>` resolves, and a user's action whose parameter `medium: Water<temp: boiling>` takes water
    that was not boiled gives `TYP006` at the water (probe 15d); with `boilWater(water)` it passes (probe 15f `q`). A
    call without the medium is `NAM012` and `TYP015` (probe 15f `r`). A second food parameter consumes the water,
    which leaves the ledger with no diagnostic (probe 15e).
  - `cookRice([rice, water])` passes (it was `TYP006`): the water stays a leaf `Water` of a `Mixture` whose amount is
    the sum, `698.26..699.988 g` for 300 g of rice and 400 ml of water (probe 03b, plan 2's D-2); `cookRice(rice)`
    gives `Rice<doneness: done, surface has wet, hydration: soaked(1800 s)> 300 g`, the rice's mass only (probe 03c).
  - `chill` gives `temp: chilled` (probe 08c); the windows of waiting still report nothing (probes 08a, 08b).
  - Every run prints `SCH009` (C2's W6), and runs with a kitchen print `ASM007` for steps with provisional times.
  - What still reproduces as review plan34 wrote: an unused value is `LIN005` (warning, probes 01a, 01e) and an
    error only under `--deny unusedValue`; a part left is `LIN003` (info) and `guts` and `scales` (`discard: true`)
    give nothing (01c); `store` and `discard` end a value (01b); `boil(p, 10 min)` passes with no water (02a), and
    water written beside it is `LIN005` (02b) or stays in the dish as a leaf (02c, `EST002` on a flat plate); the
    same 300 ml of dashi overflows a 100 ml bowl alone (`SCH001`) and not with an onion (04a); a pot's and a rice
    cooker's `capacity` are not read (04b `soup`, 04c); a 300 mm dice of an onion and a 3 m slice of a carrot pass
    (05a), and `size` in `props` is `NAM023` (05b); raw rice, a raw potato and a raw potato in a salad pass, raw chicken
    gives `SAF001` alone or in a mixture or at the end of a recipe (06a, 06b, 06c); a parboiled scallop with
    `safeDoneness: par` gets "lightly cooked egg" (15a), an oyster with `safeDoneness: raw` served raw gets `SAF005`
    (15b); an unwashed carrot served raw or simmered gives nothing (07a); `in` is a reserved word (`SYN009`, 15c).
- `volume(x)` of a mixture is unknown, so `uses Container<capacity >= volume(x) * 1.2>` gives `KIT002` for 2 L of
  dashi in a 0.5 L pot and nothing for the same dashi with an onion (probe 04d; the golden
  `actions/capacity-from-amount` pins the case of one food).
- Goldens and samples: 1,493 golden inputs, 1,392 outputs, 67 sample `.ozen` files. The outputs that report a code
  (`git grep -lE '^(error|warning|info) CODE ' -- 'tests/golden/**/*.out' | wc -l`, so that the lists of the
  definitions do not count): `LIN005` 148, `LIN003` 14, `SAF005` 14 (every one for `Egg`), `SAF001` 43, `SCH001` 1.
  The inputs outside `stdlib/` that name a word (`git grep -lw WORD -- '*.ozen' | grep -vc '^stdlib/'`):
  `safeDoneness` 3 (none writes `raw`: `defs/fields-known` writes `done`, `defs/fields-sort` and `silent/props-enum`
  write wrong values), `RawEdible` 6, `Hazard` 11, `deepFry` 11, `cookRice` 51, `boilWater` 17; `unusedValue` 18,
  `leftoverPart` 14 and `lightlyCookedEgg` 1 (`git grep -l`), 4 of them in a `// args:` line and 1 in `@expect(...)`.
  The calls of `boil` (`git grep -lE '\bboil\(|\|> *boil\b' -- '*.ozen'`): 82 goldens, 2 renderer inputs
  (`renderers/test/inputs/eggs.ozen`, `record.ozen`), no sample; `parboil` 6, `simmer` 306, `capacity` 49, `carrot` or
  `potato` 165, `wash` 256 (all `git grep -l`, `stdlib/` included). `boil(dashi, …)` is the most common call of
  `boil` (plan 2's P4-1 heated dashi where it heated water).
- `stdlib/prelude.ozen` (855 lines): the axes at `:19`–`:26` (`surface : set { soil, wet, coated(with: Food) }`,
  `temp : level`), `trait RawEdible` `:52`, `trait Hazard` `:53`, `dirt soil : Soiled` `:262`, the rules `:270`–`:278`
  (`afterSoiled` and `afterSmelly` act `before RawEdible`), 36 ingredients of which 18 have the axis `doneness`; the
  `Hazard` ones are `Pork`, `Chicken`, `Beef`, `Egg` and `Buri`; 17 are `RawEdible` (`Buri` and 16 others);
  `safeDoneness` is written once (`Egg` `:385`, `par`); `leaves: soil` on `Carrot` (`:409`) and `Potato` (`:419`); the
  32 actions at `:619`–`:778` (`wash` `:619`, `peel` `:627`, `cookRice` `:663`, `simmer` `:685`, `deepFry` `:690` with
  `oil: Oil`, `boil` `:695`, `parboil` `:699`, `boilWater` `:703`, `season` `:736`); the kitchen's types at
  `:781`–`:829` (`ContainerSpec`, `RiceCookingSpec` and `VesselSpec` have `capacity: Volume?`, `FryingPanSpec`
  `capacity: Mass?`, `FridgeSpec` `capacity: Count?`). `Pot` is a `Container`, `RiceCooker` a `RiceCooking`.
- `core/src/sema.c` has 9,137 lines: `to_volume` `:1208`, `inherit_traits` `:1730` (a mixture inherits `Hazard`),
  `gather` `:1784` (a mixture is `RawEdible` when every leaf is), `combine` `:1807` (the mass of a mixture, `TYP002`
  when dimensions differ and a density is missing), `food_raw` `:3296` and `dirt_marks` `:3344` (a cooked food leaves
  no `Hazard` dirt), `amount_in` `:4782`, `volume` in an expression `:5053`, `plate_capacity` `:5885` (vessels only,
  one food's density), `check_cooked_one` `:6513` (the gate `Hazard` and not `RawEdible`, then `safeDoneness` or
  `done`; `lightlyCookedEgg` when the doneness is at least the safe one and below `done`), `check_cooked` `:6560`,
  `report_unused` `:6587` (`LIN005`), `report_left` `:6612` (`LIN003`, parts with `discard` skipped),
  `ozni_sema_finish_dish` `:6634`. `core/src/state.c:1595`–`:1607` (`same_action`, the comparison of D-3) compares the marks `waits`, `joins`,
  `combine` and `structural`, the output, the parameters, the place and the variants. `core/src/state.c:224` makes `Hazard` hold for a food with candidates when any
  candidate has it (every other trait: all).
- `core/src/fields.def:13` is `ingredient.props safeDoneness` (`VALUE`, `doneness`), `:14` and `:20` the two
  `refuse`; there is no `size`, `minDoneness`, `separates` or `absorbs`. `core/src/lang_items.def:14` is `Hazard`,
  `:16` `RawEdible` ("A hazardous food that may be served without cooking.").
- `core/src/diag_codes.def` has 158 rows ending at `TYP039`; `LIN003` `:56` (info), `LIN005` `:106` (warning),
  `SAF005` `:112` (warning), `SAF001` `:53`, `SCH001` `:70` (warning), `SCH005` `:93` (`capacityShortage`, error,
  a count of units); the last codes of the categories are `ASM010`, `LIN005`, `SAF005`, `SCH012` and `TYP039`.
  `core/tests/diag-retired.txt` lists 9 codes. `scripts/check-diag-registry.sh` fails on a retired code shown in a
  golden output, and `scripts/rules_core.py diag-registry` on a retired code named in the code.
- `core/src/plan.c` chooses the units of a step (`:700`–`:735`, `SCH005` when there are too few) and counts the
  holds of a fridge against a `capacity` of a count (`:1093`–`:1119`); no code reads a volume `capacity` of a unit.
- `scripts/layer-exceptions.txt` has one line, marked `P3`: `at core/src/sema.c OZNI_D_SCH_vesselOverflow`;
  `scripts/check-layers.py:20` is `PLANS = ("P3", "P4", "P5")`; `scripts/test-check-layers.sh` has the case
  `exception-plan-p3`. `core/src/diag_layers.def` maps `SCH` to the schedule and `ASM007`, `SCH002` by code.
- `scripts/unread-fields.txt:3`–`:4` say "plan 3 (the ledger of amounts) reads the refuse" of an ingredient and of a
  part; the std writes `refuse` through `fct(…)` on `Egg`, `Cabbage`, `BeanSprouts` and parts of `Chicken`.
- `core/src/removed.def` has 23 rows, of kinds `BLOCK`, `TOKEN`, `CLAUSE`, `FIELD`, `CALL`, `AXIS`, `ARGS`,
  `OUTPUT`, `STRING`; none for a name in a supertrait list.
- `core/src/lex.c:9` reserves `in` (it ends a range: `Time in 0 s<..`); `medium`, `water`, `separates` and
  `absorbs` are not reserved.
- `tools/stdcheck/provenance.py` asks a source of each quantity of the std (not of an enum value); `G-STD-SOURCES`
  wants a search log line for each provisional value.
- `reference/language.md:944` describes `safeDoneness` and `refuse`; `reference/diagnostics.md` is generated by
  `tools/refgen/refgen.py` with a section of retired codes.
- The not-run goals of `scripts/goals.sh --push-local` on this machine are the 11 lines of §9
  (`trials/campaign-r7/not-run-baseline.txt`).

- Found by the audit of the first draft (`audit4/*`, rerun here): the names of the 9 retired codes are accepted in
  silence (`@allow(softBeforeHard)` of `SCH004`, `audit4/ann`; the golden `removed/retired-select` and
  `tests/cli/lr-retired-select.sh` pin it); `boil(water, 3 min)` and `simmer(water, 3 min)` are `TYP027`
  (`audit4/tea`); an ingredient line without a type names one from its variable (`boilingWater: 1 L` is
  `NAM001 BoilingWater`, `audit4/bw`); a value discarded and then put in a bound list that ends a dish gives no
  diagnostic and the food leaves the dish (`p34now/dd` `b`; given to a step instead it is `LIN001`, `dd` `a`); the
  golden `composite/convert-traits` serves an `Offal : Hazard` without `doneness` raw with no diagnostic;
  `G-SAMPLE-UNUSED` wants no `unusedValue` in the samples, so the samples have no unused value, and `samples/T1`
  expects two `leftoverPart` and `samples/T2` one `lightlyCookedEgg`; `reference/std.md` lists the std's actions only;
  `ci/goals.tsv:101`, the row of `G-STD-STATIC`, names each count of `static.py` in its pattern; `G-API-EMIT-SAME`
  runs in `checks`; `core/tests/severity-examples.txt` names `lightlyCookedEgg` and `leftoverPart`;
  `tests/cli/lr-debug-fields.sh` names `ingredient.props safeDoneness doneness` and `lr-levels-unknown-flag.sh`
  `unusedValue`; `renderers/test/inputs/record.ozen`, `eggs.ozen` and `until.ozen` call `boil` or heat with it,
  `lr-choice.ozen` and `core/tests/unit/test_ir.c` call `cookRice`, `small.ozen` and `record.ozen` cut carrots;
  `core/src/lang_items.def:14`, `:16` describe `Hazard` and `RawEdible` by the rule of the range start.

### 3.1 To confirm at the start of a phase

- P1-1: the functions of D21 move without a cycle of `static` helpers between `sema.c` and `ledger.c`; a helper both
  need is declared in `sema_int.h` (external ones named `ozni_sema_*`, as `G-API-EXPORTS` wants). If
  `ozni_sema_finish_dish` holds work that is not the ledger's, only the ledger's part moves. The list of
  `scripts/ledger-functions.txt` names what moved, and this item records it. Recorded: `ozni_sema_finish_dish`,
  `check_cooked` (`ozni_sema_check_cooked`), `check_cooked_one`, `doneness_of`, `report_unused`, `report_left`
  (`ozni_sema_report_left`), `is_output`, `plate_capacity`, `liquid_diag`, `liquid_order`, `queue_flow`, the vessel
  loop of `eval_serve` (`ozni_sema_check_vessels`) and `to_volume` (`ozni_sema_to_volume`) moved; `food_prop` and
  `put_food_type` stay in `sema.c` as `ozni_sema_*`, and the `P3` exception followed `plate_capacity` to `ledger.c`
  until P1-3.
- P1-2: `to_mass` names `density` beside `LANG(Volume)` too (it converts a volume to a mass), so it moved to `ledger.c`
  as `ozni_sema_to_mass`, marked `mass`, and the rule `volume` lets the functions marked `volume` and `mass` alone name
  both.
- P1-6: `G-CORE-LIBC-CALLS` refuses a macro that no file defines, so `core/src/diag.c` compiles
  `diag_retired.def` into `ozni_diag_retired`, which no code calls until P2-1.
- P2-2: which goldens' verdicts change when the check reads `minDoneness` with D8's default (expected: none but those
  of the new rules, since no input writes `safeDoneness: raw` and the three that write `safeDoneness` test the field
  itself); the count is written here. Recorded: one golden, `composite/convert-traits` (its `Offal` gains the axis, so
  the raw offal is `SAF001`; its paste of buri and salt is no longer `SAF001`, since a conversion's output that writes
  nothing takes the highest `minDoneness` of its inputs, `raw` here, where the range start checked any derived `Hazard`
  against `done`); no sample. Decided while doing it: an output that writes its own value (or `RawEdible`) keeps it,
  as `SafePaste` of that golden did, and an ingredient with `contains:` that writes nothing takes the highest value of
  what it contains, so a raw `Aibiki` (`parts/aibiki-contains`) stays `SAF001`.
- P2-3 (found): 185 contexts of 183 goldens end a recipe with, or plate, raw rice (most by the CLI's and the goldens'
  `wash(rice)` recipe), a raw potato or raw bean sprouts, and gain `SAF001`; no sample does. The CLI cases whose recipe
  must pass (`tests/cli/lib.sh` and five others) simmer the washed rice, `reference/language.md`'s two lunch examples do
  too, and `people/unpicked-checked` simmers its rice and buys `CookedRice`, since `G-CORE-PROPS` (`monotonic`) refuses
  a `SAF001` that diners who pick another alternative remove.
- P2-4: how many schedules change when `RawEdible` follows `minDoneness` (`Onion`, `Carrot`, `Dashi`, the six
  seasonings and the user's ingredients that are neither `Hazard` nor written `RawEdible` become `RawEdible`); the
  count is written here. Recorded: the schedules of 3 contexts move (`samples/menuD` with and without `--options family`, which rinse
  the board before the carrot, and `sched/prefer-fewer-tools`); 183 other contexts only print `with RawEdible` on a
  mixture or list `RawEdible` among a task's targets. The goldens of the dirt pin the dirt with
  `check --format json --emit schedule`, whose tasks list the dirt they leave: `check --record` (§5.2) makes the input a
  record of a recipe, which only adds `REC` errors.
- P2-5 (found): the tasks append their codes in their own order, so `SAF006` (P2-5) is the row after `TYP039` and
  `LIN006` (P2-7) follows it; D6's list gives the codes, `G-CORE-DIAG-APPEND` wants only that each is appended.
- P2-6: how many goldens and samples end a value with the `discard` rewrite (D7), and how many keep `LIN006`.
  Recorded: the rewrite ends the values of 124 golden inputs and of `samples/T1` (the buri's head and skin, so its
  `expect.yaml` excludes `leftoverPart` in place of expecting it), and `api/sarif-mapping` discards its salt by hand
  (the codemod reads text outputs only); 4 `sched/prefer-*` goldens end their values in a bound list that is the
  recipe's result instead, since the discard steps moved the schedules they compare. 27 goldens keep the code: the
  10 that name it, `linear/unused-*`, `linear/leftover-part`, `linear/bound-list-edges`, `stages/made-lints-*`,
  `vessels/shared-leftover`, `record/unstated-unused`, and two whose subject an ending would change:
  `sched/veg-before-meat` (a discard or a store of the pork moves the schedule, and a bound list serves it raw) and
  `people/unpicked-checked-options` (its `base` is also an argument of the options no diner picks).
- P2-7 (found): `allow` hides `LIN006`, as it hides any diagnostic (`apply_level`), and `warn` lowers it to a
  warning; S37's "lowers" is read so (`levels/unended-name`). No golden discards a value and then binds it in a list
  (§4.12's count is 0); `linear/bound-list-ended` is the only output of S109. `renderers/test/inputs/small.ozen`
  discards its banana, since the settings tests want no error; `record.ozen` keeps seven `LIN006`, as its tests read
  no diagnostic of it and a discard in a record would need a position.
- P2-9 (found): no existing golden or sample plates a mixture or a food without a volume on a vessel with a
  `capacity`, or reads `volume(x)` of a mixture, so only the new goldens and the registry's lists change (§4.12's
  rows of P2-9 have no other line). A split keeps a mixture's leaves at their whole amounts, so the sum of the leaves'
  volumes is scaled by the mixture's mass over the leaves' masses where the two differ. `ASM011` from a requirement
  names the requirement's kind (`Container`), and from a plate the vessel; SCH001 shows the volume per serving.
- P2-10: how the schedule's choice of a unit (`core/src/plan.c`) prefers a unit whose capacity holds the food without
  changing the choice where no capacity is written (S47, S48), and which field of the step's request carries the
  volume the check computes (D11). Recorded: `ozni_ir_req` gains `volume` (every food argument), `subject` and `mass`,
  each a known sum with a flag for whether every leaf was known, filled by `ozni_sema_step_load` of `ledger.c`;
  `fitting_units` of `plan.c` keeps, of a group's candidate units, those whose written `capacity` holds the load or
  that write none, unless that would leave no more units than the step's equal requirements need; when none holds it,
  it keeps those of the largest capacity and gives `SCH013` once per request. A load with a leaf unknown holds when its
  known sum does not exceed the capacity (the check gave `ASM011`), so the schedule gives no possible `SCH013`. Two
  `ASM011` can meet at one call, one for the requirement's kind and one for the unit (`actions/capacity-mixture`). Of
  the inputs that write a `capacity`, only `control/kitchen-unwritten-field` (600 g of pork in a 250 g pan) changes.
- P3-2 (decided while doing it): a food that absorbs another records the sum of the two amounts and of the two
  volumes; `ozni_sema_to_volume` reads that sum before a mixture's leaves, scaled by the food's amount where a portion
  changed it, and the sum is unknown (`ASM011` where compared) when either volume is.
- P3-3 (found): `core/src/lang_items.def` has no item for `whole`, so a food is compared while its `form` is not
  `pieces`, and the written quantity is found by the dimension of the ingredient's `size`, not by its name.
- P3-4 (found): the core named neither the axis `surface` nor its item `soil`; two lang items name them now.
  `@allow(soilServed)` and `@warn(soilServed)` give `SAF002` beside `SAF007`, while `--allow soilServed` keeps the
  error without it, as for every `SAF` code (`core/src/levels.c` gives `SAF002` at an annotation only).
- P4-1: how many inputs the `medium` rewrite moves to `simmer` and how many get `boilingWater`, and the inputs it
  leaves to a hand edit (a subject it cannot read). Recorded: it moved 89 golden inputs and the renderer inputs
  `eggs.ozen` and `record.ozen` (no sample calls `boil`, and `until.ozen` heats with `simmer` and `fry` only): 56
  goldens and `eggs.ozen` gained `boilingWater`, 36 goldens and `record.ozen` boiled a liquid of the std alone and
  `simmer` it now (4 goldens both), and `state/boil-water` boiled water alone and calls `boilWater`; it left none to a
  hand edit. The fix of `TYP006` needed `fix_candidate` of `core/src/state.c` to take an action whose one required
  parameter names any type, not only `Food`, so that `boilWater(x: Water)` is found. Found while doing it: the renderer
  wrote the step that continues the water's step with the phrase `step-as-is`, which drops its food;
  `renderers/lib/recipe.mjs` now writes such a step with `step-add-to`, adding its subject to the water's step.
- P4-3 (found): the oil of `deepFry` already ended at the step and stayed out of the output's amount as a consumed
  food parameter (P3-1 gives a separated food the same ledger), so `separates: oil` changes the definitions only, and
  not the outputs of the 11 inputs that call `deepFry` (§4.12's row of P4-3); `deepfry/oil-separated` tells the two
  apart by `same_action`, as S117 does.
- P4-4 (found): the `absorb` rewrite moved 41 golden inputs, 8 samples (one `cookedRice.ozen` each) and
  `renderers/test/inputs/lr-choice.ozen`; `decl/action` declares its own `cookRice` and was left alone, and
  `renderers/test/inputs/record.ozen` fries its rice and calls no `cookRice`. The renderer chains a step into the
  previous one only when it has one input, so the cooked rice, which now takes its water, is a step of its own
  ("Cook rice with water"); `site/index.html` and the renderer's expected recipe of `samples/curryRice` show it so.
- P4-5: how many goldens and samples serve an unwashed carrot or potato, and which of them keep `SAF007` (their
  subject is soil) or gain a `wash`. Recorded: 113 goldens serve or end a recipe with an unwashed carrot or potato
  (118 contexts with `safety/soil-served`), and every one keeps `SAF007`: a `wash` or a `peel` would add a step and
  move the schedules, times and positions that most of them pin (`sched/preheat-*`, `estimates/order-*`,
  `serve/use-within-*`), while `SAF007` only adds its line and the error to the result (decided while doing it). No
  sample and no renderer input serves one: they peel or wash their carrots and potatoes. `reference/language.md`'s
  example of dice cuts cucumbers in place of carrots, so that its subject keeps its verdicts, and `site/index.html`
  peels the carrot of its set meal.
- P4-6 (found): a peeled carrot leaves no soil, so the schedule of `samples/menuD` and that of the example of
  `cli/README.md` cut the carrot before the onion and lose the rinse after the onion's odor.
- P4-7 (found): no golden or sample cuts the std's produce to a written size above its new `size`, so only the new
  golden and the definitions change. The search found a class of lengths for cucumbers only (Yamagata's shipping
  standard, 18..24 cm); the other sizes are provisional values that agree with each `unitWeight`.
- P5-1, P5-2 (found): the codemod moved 4 inputs with `safeDoneness` and 5 with a written `RawEdible` (the counts of
  §3 and `safety/min-doneness-transition`, whose transition is gone; it was moved and not removed, and keeps its
  verdicts on the written values). `spec/vocab/ingredients.yaml` still lists `RawEdible` among the traits of the
  vocabulary's foods, which is data of the vocabulary and not syntax, so it stays.
- P6-1 (found): a vessel divides the food plated on it by the run's servings (`-s` or the recipe's), so a menu's
  `plate perPerson` of 4 servings made by `make` compares all 1,600 ml with one bowl's `capacity`, as at the range
  start; the prose describes a recipe's plate only and leaves the menu as it is. A kitchen entry's field with a unit
  that does not exist (`capacity: 1 l`; `std` has `L`) is dropped in silence, as at the range start, so the pot is not
  compared; the example of `reference/language.md` writes `1 L`. Neither is changed by this plan.

---

## 4. Behaviour

### 4.1 Refresh (R, no output changes) and the tools

- **S1** The functions of `scripts/ledger-functions.txt` (D21) are defined in `core/src/ledger.c` and not in
  `core/src/sema.c` (`G-CORE-LEDGER`).
- **S2** `core/src/ledger.c` has a line in `scripts/layers.txt` with the layer `check`.
- **S3** One function, the one `scripts/ledger-functions.txt` marks `volume`, converts an amount to a volume; the
  vessel check, `volume(x)` and the estimates' request of a flow call it (`G-CORE-LEDGER`).
- **S4** Every output of the goldens and samples is the same at the end of Phase 1 as at the range start (`G-LS-SAME`
  with no `Changed output:` line).
- **S5** `scripts/layer-exceptions.txt` has no exception marked `P3`, and `scripts/check-layers.py` refuses the mark
  `P3`.
- **S6** `SCH001` is a code of the check layer in `core/src/diag_layers.def`.
- **S7** The codemod applied to its own output changes nothing.
- **S8** The codemod leaves a file without the old forms byte for byte unchanged, and an empty input gives an empty
  output.
- **S9** `--only REWRITE` applies the named rewrites and no other.
- **S10** The `names` rewrite replaces `unusedValue` and `leftoverPart` with `unended`, and `lightlyCookedEgg` with
  `lightlyCooked`, in option lists, annotations (`@expect(...)` included) and the `// args:` line of a golden, and
  leaves other names alone.
- **S11** The `discard` rewrite adds `discard(NAME)` after the statement that binds each name a `LIN005` or `LIN003`
  line of the file's expected output names, and only those.
- **S12** The `medium` rewrite gives `boil` and `parboil` of a food a boiled water from a new ingredient
  `boilingWater: Water 1 L` of its recipe, turns `boil` of water alone into `boilWater` of that water, and `boil` of
  another liquid of the std alone into `simmer`.
- **S13** The `absorb` rewrite gives `cookRice` a water from a new ingredient `riceWater: Water AMOUNT` (1.5 times
  the rice's mass in `ml`, 1.2 times a volume, `400 ml` otherwise).
- **S14** The `min-doneness` and `raw-edible` rewrites write `minDoneness` in place of `safeDoneness` and of a
  supertrait `RawEdible`.
- **S15** No line of `scripts/unread-fields.txt` names plan 3, and its lines for `refuse` name plan 4
  (`G-CORE-UNREAD-FIELDS` passes).

### 4.2 Edibility (`minDoneness`, `RawEdible`, `SAF006`)

- **S16** `minDoneness: VALUE` in `props` of an ingredient is accepted when the value is a value of `doneness`;
  another word is `TYP013`.
- **S17** A food without the axis `doneness` takes `minDoneness: raw` only; another value is `TYP013`.
- **S18** A leaf served whose `doneness` is below its `minDoneness` gives `SAF001` with the food and its doneness, at
  the plating and at the end of a recipe that ends a dish.
- **S19** `SAF001` reads `minDoneness` alone: an ingredient that is `Hazard` with `minDoneness: raw` served raw gives
  none, and one that is not `Hazard` with `minDoneness: done` served raw gives it.
- **S20** From Phase 5, an ingredient that writes no `minDoneness` has `done` when it is `Hazard` and `raw` otherwise.
- **S21** Until Phase 5, a written `safeDoneness` and then a written supertrait `RawEdible` (as `raw`) come before the
  default of S20, so that the ingredients of the range start keep their verdicts (a `Hazard` food with `RawEdible`
  served raw gives no `SAF001`).
- **S22** Each leaf of a mixture is checked against its own `minDoneness`: a raw potato in a salad gives `SAF001` for
  `Potato` (probe 06b).
- **S23** Every std ingredient that is not structural (`Mixture`, `Assembly`) writes `minDoneness`, with the value of
  D9 (`G-STD-STATIC`, whose row in `ci/goals.tsv` gains the count of ingredients without it).
- **S24** Raw rice, a raw potato and raw bean sprouts served give `SAF001` (probe 06a); an onion, a carrot and a
  cabbage served raw (washed) give none.
- **S25** A food is `RawEdible` exactly when its `minDoneness` is `raw`: an onion is (a rule `before RawEdible` acts
  before it), rice is not.
- **S26** A mixture is `RawEdible` when every leaf is, as at the range start.
- **S27** `Hazard` still decides the dirt rules: raw meat leaves `rawMeat` and cooked meat does not, as at the range
  start.
- **S28** No function that `scripts/ledger-functions.txt` marks `edibility` (the checks of `SAF001` and `SAF006`)
  names `Hazard` (`G-CORE-LEDGER`).
- **S29** A leaf served whose `minDoneness` lies strictly between `raw` and `done`, and whose `doneness` is at least
  that and below `done`, gives `SAF006` (warning) naming the food: a parboiled egg.
- **S30** No `SAF006` for a food whose `minDoneness` is `raw` or `done`: a parboiled scallop with `minDoneness: raw`
  gives nothing (probe 15a with `minDoneness: raw` in place of its `safeDoneness: par`, with which it gets `SAF006`), a raw oyster with `minDoneness: raw` gives nothing (probe 15b), a parboiled chicken gives
  `SAF001` only.
- **S31** A raw egg served gives `SAF001` (the std's `Egg` is `par`).

### 4.3 The ending of every value

- **S32** A value that does not end (D7) is `LIN006` (error) at its binding, with its name and type (probe 01a).
- **S33** A part that is neither used nor discarded is `LIN006` with its name and type (probe 01c), and a part with
  `discard: true` gives none.
- **S34** `store` and `discard` end a value: no `LIN006` (probe 01b).
- **S35** The result of a recipe, a value given to a step and the elements of a bound list that ends a dish end
  (C2's D6).
- **S36** A value of a menu that is neither served nor given to a step is `LIN006`.
- **S37** The name `unended` is taken by `--deny`, `--warn`, `--allow`, the options and the annotations, and `allow`
  lowers `LIN006` to a warning.
- **S38** `LIN005`, `LIN003` and `SAF005` are lines of `core/tests/diag-retired.txt`, no code of the core names them,
  and no golden output shows them (`G-CORE-DIAG-REGISTRY`).
- **S39** The names `unusedValue`, `leftoverPart` and `lightlyCookedEgg` in `allow`, `warn`, `deny` or an annotation
  are `NAM017`.
- **S40** Every sample keeps the status of its `expect.yaml` (`G-SAMPLE-CHECK`), its parts ended where it left them
  (D7), and no sample shows `unended` (`G-SAMPLE-UNUSED`).

### 4.4 Capacity

- **S41** The volume of a food of several leaves is the sum of its leaves' volumes, each from its amount (a count
  through `unitWeight`) and `density`.
- **S42** A mixture plated on a vessel whose `capacity` is below its volume per serving gives `SCH001` (probe 04a's
  `mixedSoup`).
- **S43** A leaf whose volume is unknown gives `ASM011` (info) naming it and the vessel or equipment, and the known
  leaves' sum is a lower bound (S99).
- **S44** `volume(x)` in a requirement of `uses` is the same sum: `stew([dashi, onion])` with 2 L of dashi and a pot of
  0.5 L gives `KIT002` (probe 04d).
- **S45** `SCH001` is reported from the check layer only (`G-CORE-LAYERS`).
- **S46** A step whose food's volume exceeds the written `capacity` of the unit the schedule gives it gives `SCH013`
  (warning) with the kind, the volume and the capacity (probe 04b's `soup`: 2 L in a 300 ml pot).
- **S47** A step that two units can take goes to one whose capacity holds its food; `SCH013` is given only when none
  does.
- **S48** A unit without a written `capacity` is not compared, and the choice of units where no capacity is written
  is as at the range start.
- **S49** A `RiceCooking` unit is compared with the volume of the rice the step cooks, not of the water it absorbs
  (probe 04c).
- **S50** A unit whose `capacity` is a mass (a frying pan) is compared with the mass of the step's food.
- **S51** `SCH013` is reported from the schedule layer, the same whatever `--emit` asks (`G-API-EMIT-SAME`).

### 4.5 Media and absorption

- **S52** `separates: NAME` in an action's body is accepted when `NAME` is a food parameter other than the subject;
  otherwise it is `TYP028`.
- **S53** A food given to a separated parameter ends at the step (no `LIN006`), and its amount is not part of the
  output.
- **S54** `absorbs: NAME` is accepted when `NAME` is a food parameter other than the subject; otherwise it is `TYP028`.
- **S55** The output of an absorbing step keeps the subject's type and states, and its amount is the sum of the
  subject's and the absorbed food's by mass.
- **S56** An absorbed food whose mass is unknown and whose dimension differs from the subject's gives `TYP002`, as a
  combination does.
- **S57** A food parameter beyond the subject that names neither field is consumed by the step as at the range start:
  `season(x, with: salt)` gives `x<surface has coated(Salt)>` with `x`'s amount.
- **S58** `boil(x, water, time)` with water that is `Water<temp: boiling>` gives `x<doneness: done>`, and the water
  ends at the step.
- **S59** `boil` with water that was not boiled is `TYP006` at the water, and with `--fixes` it suggests
  `boilWater(water)`, as `cut` of an unpeeled onion suggests `peel(onion)` (`diag/fix-suggestion`).
- **S60** `boil(x, time)` without water is `NAM012` (and `TYP015` for the time in the water's place, probe 15f).
- **S61** `parboil(x, water, time)` takes boiling water in the same way and gives `x<doneness: par>`.
- **S62** `boilFromCold(x, water, time)` takes water at any temperature and gives `x<doneness: done>`, and
  `debug std-check` gives no `TYP039` for it beside `boil`.
- **S63** `deepFry(x, oil, time)` separates the oil: the oil ends at the step and is not part of the output's
  amount.
- **S64** `simmer` keeps its liquid: `simmer([carrot, water], …)` gives a mixture that holds the water, as at the
  range start.
- **S65** `cookRice(x, water)` gives `Rice<doneness: done, …>` whose amount is the rice's plus the water's (300 g of
  rice and 450 ml of water give about 748..750 g).
- **S66** `cookRice(x)` without water is `NAM012`.
- **S67** The water given to `cookRice` ends at the step: no `LIN006` (probe 03a).
- **S68** The volume a pot holds for `boil` is the food's and the water's together (S46 with a `boil` step).

### 4.6 Soil

- **S69** A food whose ingredient `leaves: soil` starts with `surface has soil` (`Carrot`, `Potato`, and a user's
  ingredient that leaves soil).
- **S70** `wash` and `peel` give `surface lacks soil`; `simmer`, `boil` and `fry` do not.
- **S71** A leaf served with `surface has soil` gives `SAF007` (error) naming the food (probe 07a's `carrotSticks`
  and `potatoes`).
- **S72** A washed carrot served raw gives no `SAF007` (probe 07a's `washed`).
- **S73** Each leaf of a mixture is checked: an unwashed carrot in a salad gives `SAF007`.
- **S74** A food leaves the dirt `soil` on what it touches only while its surface has soil: a washed carrot cut on a
  board leaves no soil, and `afterSoiled` inserts no wash for it (probe 07b's `w`).
- **S75** An unwashed carrot leaves soil, and `afterSoiled` acts as at the range start (probe 07b's `r`).

### 4.7 Whole sizes

- **S76** `size: RANGE` in `props` of an ingredient is accepted when it is a `Length`; another dimension is `TYP001`.
- **S77** `cut` of a whole food with a written size whose lower end exceeds the upper end of the food's `size` gives
  `TYP040` (warning) with the food, the size and the whole size (probe 05a: a 300 mm dice of an onion).
- **S78** A written size above the upper end of `size` in part only gives `TYP040` as an info, and with `--strict` as
  a warning.
- **S79** The default size of `cut` is never compared, and a written size within `size` gives nothing.
- **S80** A food without `size`, or already in pieces, is not compared.
- **S81** The std's `Onion`, `Carrot`, `Potato`, `Cabbage`, `Tomato`, `Cucumber`, `Strawberry` and `Banana` have a
  `size` with a provisional source and a line of the search log each (`G-STD-SOURCES`, `G-STD-PROVENANCE`).

### 4.8 Removal

- **S82** `safeDoneness` in `props` is `SYN018` naming `minDoneness`.
- **S83** `RawEdible` in the supertrait list of an ingredient is `SYN018` naming `minDoneness: raw`; `RawEdible` in a
  requirement and in a rule keeps working.
- **S84** No tracked `.ozen` file outside `tests/golden/removed` and `tests/golden/silent` gives `SYN018`
  (`G-CORE-CURRENT-SYNTAX`).
- **S85** The std writes no `safeDoneness` and no supertrait `RawEdible`.

### 4.9 Documents and lists

- **S86** `reference/language.md` describes `minDoneness`, `separates`, `absorbs`, `size`, the ending of a value, soil
  and the capacities; its examples run (`G-DOCS-EXAMPLES`).
- **S87** `reference/std.md` gives the signatures of `boil`, `parboil`, `boilFromCold`, `deepFry` and `cookRice`, and
  `reference/diagnostics.md` describes the six codes of D6 and lists the three retired ones in its section of retired
  codes, as `tools/refgen/refgen.py` writes them (`G-DOCS-REFERENCE`, D25).
- **S88** `core/src/diag_codes.def` holds the six lines of D6, `core/tests/diag-names.txt` their names,
  `phrases/en.ftl` and `ja.ftl` a message for each, and `renderers/lib/names.mjs` their argument kinds.
- **S89** `boilFromCold` has its phrases (`G-STD-PHRASES`), and `spec/coverage/std-lists.yaml` lists it
  (`G-STD-LISTS`).
- **S90** `docs/concept.md` and the unescaped text of `site/index.html` name no `safeDoneness`, `unusedValue`,
  `leftoverPart`, `lightlyCookedEgg` or `SAF005`, and every declaration or call of `boil` or `cookRice` in them gives its
  water (`docs/concept.md:238`, `:344`, `:562`, `:1242`–`:1249`, `:1561` at the range start; `G-DOCS-SITE` runs the
  site's examples).

### 4.10 Boundaries

- **S91** `schemas/`, `bindings/`, `VERSION`, `stdlib/package.ozen` and `estimates/` do not change in the range.
- **S92** Every output that differs between the range start (on its inputs) and `HEAD` (on its inputs) is a
  `- Changed output:` line of §9, and every such line differs (`G-LS-SAME`).
- **S93** `build` of `samples/T1` and `check` of the golden input C2 timed take at most 1.5 times as long at `HEAD` as
  at the range start (`G-LS-TIME`).
- **S94** The estimates change only `ASM010`, the codes of `EST` and the times (`G-API-ESTIMATES-LAYER`), with the
  medium in the input of `boil`.

### 4.11 Found by the audit of the first draft

- **S95** A name of one of the 9 codes retired at the range start in `allow`, `warn`, `deny` or an annotation is
  `NAM017` (`audit4/ann`; the golden `removed/retired-select` and `tests/cli/lr-retired-select.sh` change).
- **S96** `core/src/diag_retired.def` lists exactly the codes of `core/tests/diag-retired.txt`
  (`G-CORE-DIAG-REGISTRY`).
- **S97** An ingredient written `Hazard` without the axis `doneness` and without `minDoneness: raw` is `TYP013` at its
  name.
- **S98** A food whose `Hazard` is derived is checked leaf by leaf as at the range start: a `Mayo` that `contains:`
  `Egg`, served, gives nothing; a paste made of raw chicken and salt gives `SAF001` for the paste.
- **S99** Where a leaf has no volume, the known leaves' sum above the capacity is the overflow at its warning; not
  above it, the overflow is possible: an info, a warning with `--strict`.
- **S100** The volume of a food that absorbed another is the sum of the two volumes, not its mass by the subject's
  density.
- **S101** `SAF007` checks every leaf, without merging the leaves of one ingredient: a mixture of a washed and an
  unwashed carrot gives `SAF007`.
- **S102** Bound a: a leaf whose `doneness` equals its `minDoneness` gives no `SAF001`.
- **S103** Bound b: a volume equal to the capacity is no overflow.
- **S104** Bound c: a written size equal to the upper end of `size` gives nothing.
- **S105** Bound d: a mixture of one leaf has that leaf's volume.
- **S106** Bound e: an ingredient never used is `LIN006` at its line of `ingredients`.
- **S107** Bound f: a leaf at `done` never gets `SAF006` (beef, whose `minDoneness` is `surface`, fried).
- **S108** `allow`, `warn` and `--allow soilServed` leave `SAF007` an error, with `SAF002` (`fixedSeverity`).
- **S109** An element of a bound list that has already ended (discarded, stored, given to a step) is `LIN001`
  (`p34now/dd` `b`).
- **S110** Beef served `surface` and a potato served `par` give `SAF006`; raw beef and a raw potato give `SAF001`.
- **S111** Bound (a): an ingredient that `leaves: soil` without the axis `surface` is `TYP013` at its name (no tracked
  input declares one at the range start).
- **S112** Bound (b): `RawEdible` in a part's `traits:` and as the supertrait of a `trait` are `SYN018` naming
  `minDoneness: raw` (in the part's `props`, or on the ingredients); a part's `minDoneness` is read before its
  ingredient's.
- **S113** Bound (c): until Phase 5, an ingredient that writes `minDoneness` and also `safeDoneness` or a supertrait
  `RawEdible` is judged by `minDoneness`.
- **S114** Bound (d): with `-s 4`, a vessel compares the volume of one serving and a pot the whole step's food, so a
  bowl's verdict does not change with the servings and a pot's does.
- **S115** Bound (e): `volume(x)` in a `uses` requirement where a leaf has no volume gives `ASM011`, and `KIT002` as a
  possible violation (an info, a warning with `--strict`) when the known sum does not decide it.
- **S116** Bound (f): `size` is the longest dimension of the whole food: a 40 mm `rollCut` of a carrot (`size`
  150..200 mm, about 30 mm across) gives nothing.
- **S117** Two actions that differ only in `separates` or `absorbs` are not `TYP039` (`same_action` compares them as
  it compares the marks).

### 4.12 The changed outputs (predicted; §9 holds the lines)

| Golden or context | Change | Phase | S items |
| --- | --- | --- | --- |
| every context of the definitions' paths (`check.emit-definitions`, `check.emit-all`, the masks, `debug.definitions`, `render`) and `check.emit-signatures` | the registry gains the six codes (the fields are not in these paths: `debug.fields` holds them); the std's ingredients gain `minDoneness` and `size`, `boil`, `parboil`, `deepFry`, `cookRice` their new signatures and fields, `boilFromCold` is new; then `safeDoneness` and the std's written `RawEdible` go | 2–5 | S16, S23, S52, S54, S76, S81, S85, S88 |
| `<global> \| debug.fields`, `<global> \| debug.embedded-std` | the new fields; the std's data and actions | 2–5 | S16, S23, S52, S54, S76 |
| goldens and samples that serve raw rice, potato or bean sprouts (counted at P2-3: 185 contexts of 183 goldens, no sample; `people/unpicked-checked` cooks its rice instead, §3.1) | `SAF001` | 2 | S24 |
| goldens with a kitchen whose schedule cuts or holds an onion, a carrot, dashi, a seasoning or a user's ingredient that becomes `RawEdible` after soil or a smell (counted at P2-4) | the rules `afterSoiled` and `afterSmelly` insert or move a wash (`SCH006`) | 2 | S25 |
| the 14 outputs that report `SAF005` (all `Egg`) | `SAF006` (none of them serves a raw egg) | 2 | S29–S31 |
| the 148 outputs that report `LIN005` and the 14 that report `LIN003` | `LIN006` (error) in their place and the counts of the summary; or, where the error would hide the subject, the input ends the value (`discard`) and the line goes | 2 | S32–S36 |
| goldens whose input writes `unusedValue`, `leftoverPart` or `lightlyCookedEgg` (18, 14 and 1 inputs) | the codemod writes the new names; positions move | 2 | S37, S39 |
| samples with an unended value | the input ends the value; positions and the schedule's steps change | 2 | S40 |
| goldens that plate a mixture on a vessel with a `capacity`, and the 1 that reports `SCH001` | `SCH001` for the mixture, `ASM011` for a leaf without a density | 2 | S41–S43 |
| goldens with a `uses` requirement on `volume(x)` of a mixture | `KIT002` where the sum does not fit | 2 | S44 |
| goldens whose kitchen writes a `capacity` of a pot, a pan or a rice cooker (49 inputs write `capacity`) | `SCH013`, `ASM011`, or another unit chosen | 2 | S46–S50 |
| new goldens of Phase 3 | one or more per new form (`separates`, `absorbs`, `size`, `SAF007` on a user's food) | 3 | S52–S57, S71, S76–S80 |
| the 82 goldens and 2 renderer inputs with `boil`, and 6 inputs with `parboil` | `simmer` where a liquid was boiled alone; elsewhere a `boilWater` step of a new ingredient `boilingWater`, the medium in the IR's step, the schedule's steps and times | 4 | S58–S61, S68 |
| the 11 inputs with `deepFry` | the oil leaves the output's amount | 4 | S63 |
| the 51 inputs with `cookRice` (11 samples) | a new ingredient `riceWater`; the cooked rice's amount includes the water | 4 | S65–S67 |
| the goldens and samples that serve or cook a carrot or a potato (165 inputs name one) | `surface has soil` in the printed states until washed or peeled; `SAF007` where served unwashed, or the input washes it (counted at P4-5) | 4 | S69–S73 |
| goldens with a kitchen that cut a washed carrot or potato | no `soil` left on the board; fewer washes inserted | 4 | S74 |
| goldens that cut a std produce with a written size above its `size` (counted at P4-7) | `TYP040` | 4 | S77, S78 |
| the 3 inputs with `safeDoneness` and the 6 with `RawEdible` (a part's `traits:` among them) | the codemod writes `minDoneness`; positions move | 5 | S82, S83 |
| `removed/*` goldens added for D24 | `SYN018` with the replacement | 5 | S82, S83 |
| `removed/retired-select` (and `tests/cli/lr-retired-select.sh`) and any input that writes a name of the 9 old retired codes | `NAM017` at the name | 2 | S95 |
| `composite/convert-traits` | its `Offal` gets the axis `doneness`: `SAF001` for the raw offal; the paste of buri and salt loses its `SAF001` (§3.1) | 2 | S97, S98 |
| goldens that serve beef seared or rare, or a parboiled potato (counted at P2-3: none but the new `safety/beef-potato`) | `SAF006` where beef had `SAF001`, or where a potato had nothing | 2 | S110 |
| goldens with a value discarded and then put in a bound list (counted at P2-7) | `LIN001` | 2 | S109 |

### 4.13 Found by the audit of P6-4

- **S118** Each leaf of a mixture is checked whatever the order of the leaves: two parts of one ingredient with
  different `minDoneness` (`mix([akami, kama])` and `mix([kama, akami])` of a `Tuna`), and two conversions to one
  type from a safe and a `Hazard` food, give `SAF001` for the leaf below in both orders.
- **S119** The result of a recipe that is a tuple is checked element by element for `SAF001` and `SAF007`; a part
  with `discard: true` is not.
- **S120** A food made by `make` and then changed by a step of the menu is checked at its plate (`SAF007` for a
  washed radish made dirty in the menu); one plated as made is not checked again.
- **S121** A food absorbed by a step (`absorbs:`) or consumed by it (a food parameter named by neither field) stays a
  leaf of the output for safety: tofu that took in raw chicken is `SAF001` for the chicken until it is fried, and one
  that took in an unwashed carrot is `SAF007` after frying.
- **S122** A conversion of several foods gives its output their soil: a paste ground from an unwashed carrot is
  `SAF007` naming `Carrot`, one ground from a washed carrot is not, and washing the paste does not remove it.
- **S123** `absorbs:` and `separates:` read every name written: two absorbed foods both add their amounts, and each
  name that is not a food parameter other than the subject is `TYP028`.
- **S124** A quantity written in a kitchen entry's field (`capacity`, `count`, `burners`, `maxTemp`, `soakTime`,
  `washTime`) with an unknown unit is `NAM011`.
- **S125** The rest of a food divided with `/` that nothing ends is `LIN006` at the food; one whose shares add up to
  the whole is not.
- **S126** A `shared` plate compares the whole food with the vessel's `capacity`; a `perPerson` plate of a menu
  divides it by the menu's `people` (and by `-s` when given).
- **S127** A plate `on A or B` compares each vessel it is given: a `SoupBowl` given in place of a `Bowl` is compared
  with its own `capacity`.
- **S128** A step whose unit has a `capacity` of a mass gives `ASM011` for a leaf whose mass is unknown.
- **S129** An ingredient without the axis `doneness` that `contains:` an ingredient that must be cooked, and writes
  no `minDoneness: raw`, is `TYP013` at its name.
- **S130** `minDoneness` written twice in one `props`, of an ingredient or of a part, is `NAM014` at the second.
- **S131** `--allow`, `@allow` and the options' `allow` of a `SAF` warning (`lightlyCooked`, `SAF`) leave it a warning
  and give `SAF002`; a flag that tries to lower a `SAF` error gives `SAF002` too.
- **S132** A quantity in the arguments of a diagnostic whose decimal does not end is written to one decimal
  (`514.3..800 ml`).
- **S133** A share of a mixture (`split` or `/`) plated on a vessel is compared by its own volume.
- **S134** A share of a food (`/` or `split`) given to an absorbing step adds the share's amount.
- **S135** A food whose `form` is not `pieces`, such as a blended one, given a written size larger than its whole size
  is `TYP040`, as a whole one is; a user's action whose effect is `pieces(style, size)` is compared as `cut` is.
- **S136** `ASM011` names each leaf of unknown volume or mass once per comparison: at a plate once for each vessel
  compared, at a step once, for the first entry of the kitchen with a written `capacity` that can take the step (the
  behaviour at the end of Phase 6, kept).
- **S137** `spec/coverage/std-relations.yaml` names the soil that `peel` and `wash` remove, the water `cookRice`
  absorbs and the media `boil`, `parboil`, `boilFromCold` and `deepFry` separate (`G-STD-LISTS`).
- **S138** The table of `minDoneness` in `stdlib/README.md` equals the values of `stdlib/prelude.ozen`, both ways
  (`G-STD-MIN-DONENESS-TABLE`).
- **S139** The text of `SAF006` fits a potato and beef as it fits an egg, and `ASM011` names a `Container` in Japanese
  and English (`renderers/test/ls-diag-kinds.test.mjs`).
- **S141** A held leaf is judged at its own doneness: raw chicken soaked into rice that was already simmered is
  `SAF001` for the chicken, and chicken absorbed by a step whose effect is `doneness: done` is not.
- **S140** Minced beef seared to `surface` gives `SAF006` only, as a seared block does (a fact for §8; golden
  `safety/minced-beef`).

---

## 5. Goals

`START` is the range start of §9. The commands run from the repository root, by hand, at the tasks and phase gates
of §6. The last run of `G-LS-SAME`, `G-LS-SURFACE` and `G-LS-TIME` is before the commit that moves this file out of
`plans/` (P6-5).

| ID | Command | Passes when |
| --- | --- | --- |
| `G-LS-LINT` | `scripts/goals.sh --lint` | exit 0, no `FAIL` line |
| `G-LS-PUSH` | `scripts/goals.sh --push-local` | `push-local: N goals, N passed, 0 failed, S not run`, and the `not run:` lines are the 11 of §9 |
| `G-LS-CI` | `scripts/check-ci-green.sh --sha "$(git rev-parse HEAD)" --ref refs/heads/main --wait 2400`, then `gh run list --workflow agents.yml --commit "$(git rev-parse HEAD)"` | both report success for the pushed SHA (for a push of `plans/` only, the `agents.yml` run alone) |
| `G-LS-SAME` | the block below | last line `compare: N contexts, M runs, 0 differ, K allowed, 0 stale` and no `removed` (S4, S92) |
| `G-LS-NO-P3` | `grep -cP '^[a-z]+\t\S+\t\S+\tP3\t' scripts/layer-exceptions.txt; grep -c '"P3"' scripts/check-layers.py` | `0` and `0` (S5) |
| `G-LS-SURFACE` | `git diff --stat START HEAD -- schemas bindings VERSION stdlib/package.ozen estimates` | empty (S91) |
| `G-LS-TIME` | the block below | `time: ok` (S93): both builds of `samples/T1` exit 0, both checks exit with the same status, and neither is slower than 1.5 times |

```bash
LS=plans/ozen-ledger-safety.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$LS")
w=$(mktemp -d)
scripts/build-plain.sh "$START" "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null
git worktree add --detach "$w/start" "$START" >/dev/null

# G-LS-SAME (S4, S92): the range start's build on its own inputs, HEAD's build on HEAD's inputs
sed -n 's/^- Changed output: //p' "$LS" > "$w/changed.txt"
python3 -B scripts/compare-outputs.py --base-inputs "$w/start" --changed "$w/changed.txt" \
  "$w/base/ozen" "$w/new/ozen" tests/golden samples | tail -n 1

# G-LS-TIME (S93): 5 runs each of build on samples/T1 and of check on the golden input C2 timed; best time of each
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

### 5.1 Standing goals this plan adds or changes

| Goal | Gate | What it checks after this plan |
| --- | --- | --- |
| `G-CORE-LEDGER` (new) | `lint` | S1, S3, S28, through `scripts/rules_core.py ledger` and its self-test cases (D21) |
| `G-CORE-GOLDEN` | `linux` | the goldens of §4.12 and of §5.2: S16–S83 and S95–S110 through their inputs |
| `G-STD-STATIC` | `checks` | S23: `tools/stdcheck/static.py` counts the std's ingredients without `minDoneness`, and the row of `ci/goals.tsv:101` wants that count 0 |
| `G-STD-CHECK` | `checks` | S62: no `TYP039` between `boil` and `boilFromCold`; S97 for the std |
| `G-CORE-CURRENT-SYNTAX` | `checks` | S84: the rows of D24 make every old form in a tracked file fail |
| `G-CORE-LAYERS` | `lint` | S2, S5, S6, S45, through `scripts/check-layers.py` and its self-test |
| `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, `G-REND-TESTS` | `lint`, `lint`, `checks` | S38, S88, S96: the six rows appended, the three retired, none shown or named, `core/src/diag_retired.def` equal to the list |
| `G-CORE-UNREAD-FIELDS` | `lint` | S15: the new fields are read; the `refuse` lines name plan 4 |
| `G-CORE-UNKNOWNS` | `lint` | S43, S56: a volume or an absorbed mass made unknown is reported |
| `G-CORE-TABLES` | `lint` | the rows of `removed.def` and `fields.def` against the tables of `reference/language.md`, changed in the same task (D25) |
| `G-API-EMIT-SAME` | `checks` | S51: `SCH013` and `ASM011` the same whatever `--emit` asks |
| `G-API-ESTIMATES-LAYER` | `checks` | S94 |
| `G-STD-PHRASES` | `checks` | S88, S89 |
| `G-STD-LISTS` | `checks` | S89 |
| `G-STD-SOURCES`, `G-STD-PROVENANCE` | `checks` | S81 |
| `G-SAMPLE-CHECK` | `checks` | S40 |
| `G-SAMPLE-UNUSED` | `checks` | S40: `scripts/rules_docs.py unused` looks for `unended` in place of `unusedValue` (D25) |
| `G-DOCS-EXAMPLES`, `G-DOCS-SITE`, `G-DOCS-REFERENCE` | `checks` | S86, S87, S90, at each task that changes what they show (D25) |
| `G-DOCS-STRUCTURE` | `lint` | `core/README.md` and `docs/gates.md` name `ledger.c` and `G-CORE-LEDGER` |
| `G-REPO-SELFTESTS`, `G-REPO-SELFTEST-COVERAGE` | `checks`, `lint` | the cases of `rules_core.py ledger` and `diag-registry`, the layer check, `tools/stdcheck/static.py` and, while it exists, the codemod |
| `G-CORE-STATE` | `lint` | H8 of the audit: no literal `"size"` in `state.c` or `sema.c`; the field `size` is read in `ledger.c` (D15) |
| `G-CORE-LANG-ITEMS` | `lint` | the descriptions of `Hazard` and `RawEdible` state D8's rule (P2-4) |
| `G-VOCAB-FROZEN` | `lint` | `spec/vocab` unchanged |

A failing test is not weakened; its cause is found, and a disagreement with §4 is fixed in §4 with its reason.

### 5.2 Self-tests and goldens

The goldens of the dirt (S27, S74, S75) run `debug schedule -k home` and `check -k home --record`, so the order of
the steps, the inserted wash (`SCH006`) and the record of the dirt are pinned, and each forces the order (the second
food is cut from the first one's result), so the schedule cannot avoid the dirt by reordering.

| Test | What it decides | Task |
| --- | --- | --- |
| `scripts/test-rules-core.sh` cases `ledger-defined-in-sema`, `ledger-two-volumes`, `ledger-hazard-in-edibility`, `ledger-clean` | S1, S3, S28 | P1-1, P1-2, P2-2 |
| `scripts/test-check-layers.sh` cases `plan-p3-refused`, `code-layer-sch001`, `exception-plan-p3` (now naming `P4`) | S5, S6 | P1-3 |
| `scripts/test-migrate-ledger.sh` cases `names`, `discard`, `medium`, `medium-liquid`, `medium-water`, `absorb`, `min-doneness`, `raw-edible`, `only`, `idempotent`, `untouched`, `empty-input` | S7–S14 | P1-4 |
| `G-CORE-UNREAD-FIELDS`; `grep -c 'plan 3' scripts/unread-fields.txt` is 0 | S15 | P1-5 |
| `scripts/test-rules-core.sh` cases `retired-def-missing`, `retired-def-extra` | S96 | P1-6 |
| golden `removed/retired-select` (existing, changed); `tests/cli/lr-retired-select.sh` (changed: each old name is `NAM017`) | S95 | P2-1 |
| goldens `safety/min-doneness-field`, `safety/min-doneness-no-axis`, `safety/min-doneness-served`, `safety/min-doneness-hazard-raw`, `safety/min-doneness-default`, `safety/min-doneness-transition`, `safety/min-doneness-mixture`, `safety/hazard-no-doneness`, `safety/derived-hazard`; `composite/convert-traits` (existing, changed) | S16–S22, S97, S98, S102 | P2-2 |
| `scripts/test-stdcheck.sh` case `min-doneness-missing`; goldens `safety/raw-rice-potato`, `safety/beef-potato` | S23, S24, S110 | P2-3 |
| goldens `safety/raw-edible-derived`, `safety/raw-edible-mixture` (existing), `safety/hazard-dirt-only` | S25–S27 | P2-4 |
| golden `safety/lightly-cooked`; renderer test `renderers/test/ls-diag-kinds.test.mjs` | S29–S31, S107, S88 | P2-5 |
| `G-SAMPLE-CHECK` and `G-CORE-GOLDEN` after the `discard` rewrite | S40 | P2-6 |
| goldens `linear/unended-value`, `linear/unended-ends`, `linear/unended-ingredient`, `linear/bound-list-ended`, `linear/store-discard-silent` (existing), `levels/unended-name`, `levels/retired-names`; `G-SAMPLE-UNUSED` | S32, S34–S37, S39, S40, S106, S109 | P2-7 |
| golden `parts/unended-part` | S33 | P2-8 |
| goldens `vessels/mixture-overflow`, `vessels/volume-unknown`, `vessels/volume-bounds`, `actions/capacity-mixture` | S41–S44, S99, S103, S105 | P2-9 |
| goldens `kitchen/pot-overflow`, `kitchen/pot-choice`, `kitchen/pot-no-capacity`, `kitchen/cooker-capacity`, `kitchen/pan-capacity` | S46–S50 | P2-10 |
| goldens `actiondef/separates-field`, `actiondef/separates-ends` | S52, S53 | P3-1 |
| goldens `actiondef/absorbs-field`, `actiondef/absorbs-amount`, `actiondef/absorbs-volume`, `actiondef/consumed-param` | S54–S57, S100 | P3-2 |
| goldens `state/whole-size-field`, `state/whole-size` (with and without `--strict`) | S76, S78–S80, S104 | P3-3 |
| golden `safety/soil-served` (a user's action that gives soil; a washed and an unwashed leaf of one ingredient; `--allow soilServed`) | S71, S73, S101, S108 | P3-4 |
| goldens `actions/boil-medium`, `actions/boil-cold-water`, `actions/boil-no-water`, `actions/parboil-medium`, `kitchen/pot-boil-volume` | S58–S61, S68 | P4-1 |
| golden `actions/boil-from-cold`; `G-STD-CHECK` | S62 | P4-2 |
| goldens `deepfry/oil-separated`, `actions/simmer-keeps-liquid` | S63, S64 | P4-3 |
| goldens `actions/cook-rice-water`, `actions/cook-rice-no-water` | S65–S67 | P4-4 |
| goldens `wash/soil-initial`, `wash/soil-removed`, `safety/soil-served` (the std's carrot, washed and not, in a salad) | S69–S73 | P4-5 |
| golden `wash/soil-dirt-follows` (probe 07b's `r` and `w`) | S74, S75 | P4-6 |
| golden `state/whole-size-std`; `G-STD-SOURCES`, `G-STD-PROVENANCE` | S77, S81 | P4-7 |
| goldens `removed/safe-doneness`, `removed/raw-edible` (an ingredient's, a trait's and a part's), `safety/raw-edible-rule` | S82, S83, S112 | P5-1, P5-2 |
| goldens `safety/min-doneness-part`, `safety/min-doneness-transition` (both written) | S112, S113 | P2-2 |
| golden `kitchen/servings-capacity` (`-s 1` and `-s 4`) | S114 | P2-10 |
| golden `wash/soil-no-surface` | S111 | P4-5 |
| golden `actiondef/separates-not-duplicate` | S117 | P3-1 |
| golden `diag/fix-suggestion` (a water not boiled, with `--fixes`) | S59 | P4-1 |
| goldens `safety/min-doneness-part-mixture`, `safety/tuple-result`, `safety/made-then-changed`, `actiondef/absorbs-safety`, `safety/soil-conversion`, `actiondef/absorbs-field` and `actiondef/separates-field` (two names), `kitchen/capacity-unknown-unit`, `linear/unended-divided`, `linear/unused-divided` (changed), `vessels/shared-capacity`, `vessels/menu-capacity`, `vessels/alternative-capacity`, `kitchen/pan-capacity` (a mass unknown), `safety/derived-hazard` (`Tartare`), `safety/min-doneness-field` (twice), `safety/lightly-cooked` (`--allow`), `vessels/mixture-overflow` (changed), `vessels/split-mixture`, `actiondef/absorbs-portion`, `state/whole-size-not-pieces`, `safety/minced-beef`, `parts/aibiki-contains` (`check`); `G-STD-LISTS`; `scripts/test-rules-docs.sh` cases `min-table-*`; `renderers/test/ls-diag-kinds.test.mjs` | S118–S140 | P6-4 |

The goldens that are green when added, because they pin a behaviour the plan keeps (S27's `hazard-dirt-only`, S35's
`unended-ends`, S48's `pot-no-capacity`, S57's `consumed-param`, S64's `simmer-keeps-liquid`), are lines of
`scripts/red-first-exceptions.txt` with their reasons (D4).

### 5.3 Coverage

| S | Aspect | Test or goal | Break it by | Task |
| --- | --- | --- | --- | --- |
| S1 | data | `G-CORE-LEDGER`; `test-rules-core.sh` `ledger-defined-in-sema` | leave `report_unused` in `sema.c` | P1-1 |
| S2 | data | `G-CORE-LAYERS` (a file of `core/src` without a line fails) | drop the line of `ledger.c` | P1-1 |
| S3 | data | `G-CORE-LEDGER`; `test-rules-core.sh` `ledger-two-volumes` | keep the density conversion of `plate_capacity` beside the volume function | P1-2 |
| S4 | path | `G-LS-SAME` with no line at the P1 gate | sum a mixture's volume in Phase 1 | P1-7 |
| S5 | data | `G-LS-NO-P3`; `test-check-layers.sh` `plan-p3-refused` | keep `P3` in `PLANS` | P1-3 |
| S6 | data | `test-check-layers.sh` `code-layer-sch001` | drop the row of `diag_layers.def` | P1-3 |
| S7 | normal | `test-migrate-ledger.sh` `idempotent` | add `riceWater` again when it is given | P1-4 |
| S8 | not applied, bounds | `test-migrate-ledger.sh` `untouched`, `empty-input` | rewrite whitespace of every file | P1-4 |
| S9 | not applied | `test-migrate-ledger.sh` `only` | ignore `--only` | P1-4 |
| S10 | normal | `test-migrate-ledger.sh` `names` (an option list, an annotation, a name left alone) | rename every name that starts with `unused` | P1-4 |
| S11 | normal, bounds | `test-migrate-ledger.sh` `discard` (a `let`, a part of a tuple, a name the output does not list) | add `discard` at the end of the body, which changes the result | P1-4 |
| S12 | normal | `test-migrate-ledger.sh` `medium`, `medium-liquid`, `medium-water` (a pipe and a call, two `boil`s in one recipe, `boil(dashi, …)`, `boil(water, …)`, the type `Water` on the new line) | give two calls one water; write the line without its type | P1-4 |
| S13 | normal | `test-migrate-ledger.sh` `absorb` (`g`, `gou`, a `per serving` amount, an amount it cannot read, the type `Water`) | write the rice's amount unchanged | P1-4 |
| S14 | normal | `test-migrate-ledger.sh` `min-doneness`, `raw-edible` (props present and absent) | drop `RawEdible` without writing `minDoneness` | P1-4 |
| S15 | data | `G-CORE-UNREAD-FIELDS`; the command of §5.2 | leave the line naming plan 3 | P1-5 |
| S16 | normal, not applied | golden `safety/min-doneness-field` (a value, a word that is not a value) | accept any word | P2-2 |
| S17 | not applied | golden `safety/min-doneness-no-axis` (`raw` accepted, `done` refused) | skip the check of the axis | P2-2 |
| S18 | path | golden `safety/min-doneness-served` (a plate, the end of a recipe) | check at the plating only | P2-2 |
| S19 | normal, not applied | golden `safety/min-doneness-hazard-raw` (a `Hazard` food with `raw`, a food without `Hazard` with `done`) | keep the gate on `Hazard` | P2-2 |
| S20 | normal | golden `safety/min-doneness-default` (a user's `Hazard` ingredient and another, without the field), as written in P2-2 and again after P5-2 | default every ingredient to `raw` | P2-2, P5-3 |
| S21 | order | golden `safety/min-doneness-transition` (`safeDoneness`, a written `RawEdible` on a `Hazard` food) | read the `Hazard` default before the written `RawEdible` | P2-2 |
| S22 | path | golden `safety/min-doneness-mixture` (probe 06b) | check the mixture's first leaf only | P2-2 |
| S23 | data | `G-STD-STATIC` (its row's pattern with the new count); `test-stdcheck.sh` `min-doneness-missing` (and a structural ingredient without it, which passes) | leave `minDoneness` off `Rice` | P2-3 |
| S24 | normal | golden `safety/raw-rice-potato` (probe 06a, with a washed carrot and a cabbage) | write `raw` for `Potato` | P2-3 |
| S25 | path | golden `safety/raw-edible-derived` (a kitchen, soil on the board, then an onion and then rice) | keep `RawEdible` the written trait | P2-4 |
| S26 | normal | golden `safety/raw-edible-mixture` (existing) | make a mixture `RawEdible` when any leaf is | P2-4 |
| S27 | side effects | golden `safety/hazard-dirt-only` (raw and fried pork on one board; `debug schedule` and `--record`, §5.2) | drop `Hazard` from the dirt marks | P2-4 |
| S28 | data | `G-CORE-LEDGER`; `test-rules-core.sh` `ledger-hazard-in-edibility` | read `Hazard` in `check_cooked_one` | P2-2 |
| S29 | normal | golden `safety/lightly-cooked` (a parboiled egg) | give `SAF001` for `par` | P2-5 |
| S30 | not applied | golden `safety/lightly-cooked` (probes 15a and 15b with `minDoneness: raw`, a parboiled chicken) | warn for every food below `done` | P2-5 |
| S31 | bounds | golden `safety/lightly-cooked` (a raw egg) | warn for a raw egg | P2-5 |
| S32 | normal | golden `linear/unended-value` (probe 01a) | keep the warning severity | P2-7 |
| S33 | normal, not applied | golden `parts/unended-part` (probe 01c: `guts` and `scales` silent) | report the parts with `discard: true` | P2-8 |
| S34 | not applied | golden `linear/store-discard-silent` (existing) | count `store` as no ending | P2-7 |
| S35 | not applied | golden `linear/unended-ends` (a result, an argument, a bound list that ends a dish) | report the result | P2-7 |
| S36 | path | golden `linear/unended-value` (a menu's value) | report in recipes only | P2-7 |
| S37 | path | golden `levels/unended-name` (`--deny`, `--allow`, an annotation) | leave the name out of the levels | P2-7 |
| S38 | data | `G-CORE-DIAG-REGISTRY` (retired but shown, named in the code) | emit `LIN005` again | P2-5, P2-7, P2-8 |
| S39 | not applied | golden `levels/retired-names` (the three names in options and an annotation) | map a retired name to its successor | P2-7 |
| S40 | path | `G-SAMPLE-CHECK`; `G-SAMPLE-UNUSED` (looking for `unended`) | leave one sample's part unended | P2-6, P2-7 |
| S41 | normal | golden `vessels/mixture-overflow` | take the first leaf's volume | P2-9 |
| S42 | path | golden `vessels/mixture-overflow` (probe 04a's two recipes) | compare one food only | P2-9 |
| S43 | not applied | golden `vessels/volume-unknown` (a cabbage soup in a bowl with a capacity) | leave out `ASM011` | P2-9 |
| S44 | path | golden `actions/capacity-mixture` (probe 04d) | keep `volume(x)` on one food | P2-9 |
| S45 | data | `G-CORE-LAYERS` | report `SCH001` from the schedule | P1-3, P2-9 |
| S46 | normal | golden `kitchen/pot-overflow` (probe 04b's `soup`) | compare the vessels only | P2-10 |
| S47 | normal, bounds | golden `kitchen/pot-choice` (two pots, 0.3 L and 3 L; then 5 L of food) | choose the first unit | P2-10 |
| S48 | not applied | golden `kitchen/pot-no-capacity` | compare a unit without a capacity as 0 | P2-10 |
| S49 | bounds | golden `kitchen/cooker-capacity` (3 gou of rice in a 3 gou cooker passes; probe 04c gives `SCH013`) | add the water | P2-10 |
| S50 | normal | golden `kitchen/pan-capacity` | convert the pan's mass to a volume | P2-10 |
| S51 | path | `G-API-EMIT-SAME` | report `SCH013` only for `--emit schedule` | P2-10 |
| S52 | normal, not applied | golden `actiondef/separates-field` (a food parameter, the subject, a time, an unknown name) | accept any name | P3-1 |
| S53 | side effects | golden `actiondef/separates-ends` (the medium ends, the output's amount) | add the medium to the output | P3-1 |
| S54 | normal, not applied | golden `actiondef/absorbs-field` | accept the subject | P3-2 |
| S55 | normal | golden `actiondef/absorbs-amount` (g and ml) | keep the subject's amount | P3-2 |
| S56 | not applied | golden `actiondef/absorbs-amount` (a food in `pcs` without a weight) | sum without converting | P3-2 |
| S57 | not applied | golden `actiondef/consumed-param` (`season`) | absorb every other food parameter | P3-2 |
| S58 | normal | golden `actions/boil-medium` | leave the water a leaf of the output | P4-1 |
| S59 | not applied | golden `actions/boil-cold-water` | drop the requirement on `temp` | P4-1 |
| S60 | not applied | golden `actions/boil-no-water` | make the water optional | P4-1 |
| S61 | normal | golden `actions/parboil-medium` | leave `parboil` without water | P4-1 |
| S62 | normal, data | golden `actions/boil-from-cold`; `G-STD-CHECK` | give `boilFromCold` `boil`'s requirement | P4-2 |
| S63 | side effects | golden `deepfry/oil-separated` | leave `deepFry` without `separates` | P4-3 |
| S64 | not applied | golden `actions/simmer-keeps-liquid` | give `simmer` a medium | P4-3 |
| S65 | normal | golden `actions/cook-rice-water` (300 g and 450 ml) | keep the rice's mass | P4-4 |
| S66 | not applied | golden `actions/cook-rice-no-water` | make the water optional | P4-4 |
| S67 | side effects | golden `actions/cook-rice-water` (probe 03a moved: no `LIN006`) | leave the water unended | P4-4 |
| S68 | path | golden `kitchen/pot-boil-volume` (a pasta and 3 L of water in a 2 L pot) | compare the subject only | P4-1 |
| S69 | normal | golden `wash/soil-initial` (a carrot, a potato, a user's ingredient that leaves soil, IR) | start without soil | P4-5 |
| S70 | normal, not applied | golden `wash/soil-removed` (`wash`, `peel`; `simmer` and `fry` keep it) | let `simmer` remove soil | P4-5 |
| S71 | normal | golden `safety/soil-served` (a user's action that gives soil in P3-4; probe 07a in P4-5) | check at the end of a recipe only | P3-4, P4-5 |
| S72 | not applied | golden `safety/soil-served` (a washed carrot) | keep soil after `wash` | P4-5 |
| S73 | path | golden `safety/soil-served` (a salad with an unwashed carrot) | check the mixture's first leaf only | P3-4, P4-5 |
| S74 | side effects | golden `wash/soil-dirt-follows` (probe 07b's `w`, the order forced; `debug schedule` and `--record`) | leave the dirt by `leaves:` alone | P4-6 |
| S75 | not applied | golden `wash/soil-dirt-follows` (probe 07b's `r`, the order forced; `debug schedule` and `--record`) | drop the soil of an unwashed food | P4-6 |
| S76 | normal, not applied | golden `state/whole-size-field` (`150..200 mm`, `150 g`) | accept any dimension | P3-3 |
| S77 | normal | golden `state/whole-size`; golden `state/whole-size-std` (probe 05a) | compare the default size | P3-3, P4-7 |
| S78 | bounds, path | golden `state/whole-size` (a size across the upper end, with and without `--strict`) | report a part overlap as a warning | P3-3 |
| S79 | not applied | golden `state/whole-size` (no size written; a size inside) | compare the default `3 mm` | P3-3 |
| S80 | not applied | golden `state/whole-size` (a food without `size`; a food in pieces) | compare pieces with the whole size | P3-3 |
| S81 | data | `G-STD-SOURCES`, `G-STD-PROVENANCE` | leave a size without its line of the search log | P4-7 |
| S82 | normal | golden `removed/safe-doneness` | drop the row | P5-1 |
| S83 | normal, not applied | golden `removed/raw-edible`; golden `safety/raw-edible-rule` (`Food<RawEdible>` and `before RawEdible` still work) | refuse `RawEdible` in a requirement | P5-2 |
| S84 | data | `G-CORE-CURRENT-SYNTAX` | leave one `RawEdible` in a sample | P5-2 |
| S85 | data | `git grep -c 'safeDoneness\|, RawEdible\|: RawEdible' -- stdlib` gives nothing | keep `RawEdible` on `Buri` | P5-2 |
| S86 | docs | `G-DOCS-EXAMPLES`; `grep -c` of `minDoneness`, `separates`, `absorbs`, `unended`, `soilServed`, `cutLarger` in `reference/language.md` is at least 1 each | drop a section | P6-1 |
| S87 | docs | `G-DOCS-REFERENCE` (`refgen.py --check`, `rules_docs.py reference`) at each task that changes a signature or a code | leave a retired code live | P2-5, P2-7, P2-8, P4-1–P4-4 |
| S88 | data | `G-CORE-DIAG-REGISTRY`, `G-STD-PHRASES`, `renderers/test/ls-diag-kinds.test.mjs`; `grep -cxF` of each line of D6 in `core/src/diag_codes.def` is 1 | leave a name out of `ARG_KINDS` | P2-5, P2-7, P2-9, P2-10, P3-3, P3-4 |
| S89 | data | `G-STD-PHRASES`, `G-STD-LISTS` | leave `boilFromCold` without its phrase | P4-2 |
| S90 | docs | `G-DOCS-SITE`; `git grep -n 'safeDoneness' -- docs reference/ai-guide.md site` gives nothing | leave `safeDoneness` in `docs/concept.md` | P4-8 |
| S91 | not applied | `G-LS-SURFACE` | change a schema | P6-5 |
| S92 | data, order | `G-LS-SAME`, run before the plan file moves | add an unlisted change | every phase gate |
| S93 | cost | `G-LS-TIME` | sum every leaf's volume at every step | P2-11, P6-5 |
| S94 | not applied | `G-API-ESTIMATES-LAYER` | let the estimates change a `SAF` code | P4-1 |
| S95 | not applied | golden `removed/retired-select` (the 9 old names by flag and annotation); `tests/cli/lr-retired-select.sh` | keep accepting a retired name | P2-1 |
| S96 | data | `G-CORE-DIAG-REGISTRY`; `test-rules-core.sh` `retired-def-missing`, `retired-def-extra` | leave `LIN005` out of `diag_retired.def` | P1-6 |
| S97 | not applied | golden `safety/hazard-no-doneness` (with and without `minDoneness: raw`); `composite/convert-traits` | default a `Hazard` food without `doneness` to `raw` | P2-2 |
| S98 | path | golden `safety/derived-hazard` (`Mayo` with `contains: { Egg }`, a paste of raw chicken); `composite/convert-traits`; `parts/aibiki-contains` (`check`) | give a derived `Hazard` food the default `done` | P2-2 |
| S99 | bounds, path | golden `vessels/volume-bounds` (known sum above the capacity; known sum below it with a leaf unknown, with and without `--strict`) | report the possible overflow as a warning | P2-9 |
| S100 | normal | golden `actiondef/absorbs-volume` (rice and water in a bowl with a capacity) | divide the summed mass by the rice's density | P3-2 |
| S101 | path | golden `safety/soil-served` (a washed and an unwashed carrot in one mixture) | merge leaves of one ingredient and doneness, as `SAF001` does | P3-4 |
| S102 | bounds | golden `safety/min-doneness-served` (a leaf exactly at its `minDoneness`) | compare with `<=` | P2-2 |
| S103 | bounds | golden `vessels/volume-bounds` (a volume equal to the capacity) | compare with `>=` | P2-9 |
| S104 | bounds | golden `state/whole-size` (a size equal to the upper end) | compare with `>=` | P3-3 |
| S105 | bounds | golden `vessels/volume-bounds` (a mixture of one leaf, as the leaf alone) | count a mixture's leaves twice | P2-9 |
| S106 | bounds | golden `linear/unended-ingredient` | report only `let` values | P2-7 |
| S107 | bounds | golden `safety/lightly-cooked` (beef fried to `done`) | warn below or at `done` | P2-5 |
| S108 | not applied | golden `safety/soil-served` with `--allow soilServed` | let `allow` lower `SAF007` | P3-4 |
| S109 | normal | golden `linear/bound-list-ended` (`p34now/dd` `b`; a stored value in a bound list) | skip the bound list's elements in the count of uses | P2-7 |
| S110 | normal | golden `safety/beef-potato` (beef seared, beef raw, a potato parboiled, a potato raw) | write `done` for `Beef` | P2-3 |
| S111 | not applied | golden `wash/soil-no-surface` (an ingredient that leaves soil with the axes `temp` only) | start such a food with soil it cannot lose | P4-5 |
| S112 | path, order | golden `safety/min-doneness-part` (a part with its own value); golden `removed/raw-edible` (a part's `traits:`, a `trait`'s supertrait) | read the ingredient's value before the part's; keep `RawEdible` in `traits:` | P2-2, P5-2 |
| S113 | order | golden `safety/min-doneness-transition` (`minDoneness: done` beside `RawEdible`) | read the written `RawEdible` first | P2-2 |
| S114 | bounds, path | golden `kitchen/servings-capacity` (`-s 1`, `-s 4`) | divide the pot's food by the servings | P2-10 |
| S115 | not applied | golden `actions/capacity-mixture` (a leaf without a density, a known sum below the capacity, with and without `--strict`) | report `KIT002` as an error | P2-9 |
| S116 | bounds | golden `state/whole-size-std` (a 40 mm roll cut of a carrot) | compare with the width | P4-7 |
| S117 | not applied | golden `actiondef/separates-not-duplicate` | leave `separates` out of `same_action` | P3-1 |
| S118 | order, path | golden `safety/min-doneness-part-mixture` (two orders of two parts; two orders of two conversions) | merge the leaves by type and doneness only | P6-4 |
| S119 | path | golden `safety/tuple-result` (a fillet's parts, a split carrot washed and not) | check a list result only | P6-4 |
| S120 | path, not applied | golden `safety/made-then-changed` (a made radish soiled in the menu; one plated as made) | skip every food that has a `made_node` | P6-4 |
| S121 | side effects | golden `actiondef/absorbs-safety` (absorbed and consumed chicken and carrot; fried afterwards) | leave the output's `minDoneness` to the subject | P6-4 |
| S122 | side effects, not applied | golden `safety/soil-conversion` (an unwashed, a washed carrot; the paste washed) | carry only `minDoneness` into a conversion | P6-4 |
| S123 | normal, not applied | goldens `actiondef/absorbs-field` (`absorbs: water, stock`, `absorbs: water, x`), `actiondef/separates-field` (`separates: water, oil`, `separates: water, time`) | read the first name only | P6-4 |
| S124 | not applied | golden `kitchen/capacity-unknown-unit` (each field of an entry) | accept a quantity that does not parse | P6-4 |
| S125 | normal, bounds | goldens `linear/unended-divided` (a half used, both halves used), `linear/unused-divided` | skip every divided food | P6-4 |
| S126 | bounds, path | goldens `vessels/shared-capacity` (`-s 1` and the default), `vessels/menu-capacity` (`people: 4`, `-s 2`) | divide a shared plate by the servings | P6-4 |
| S127 | path | golden `vessels/alternative-capacity` (a substituted `SoupBowl`; the `Bowl` alone) | compare the first vessel only | P6-4 |
| S128 | not applied | golden `kitchen/pan-capacity` (a food counted in `pcs` without a weight) | compare a mass capacity only when the mass is known | P6-4 |
| S129 | not applied | golden `safety/derived-hazard` (`Tartare` without, `Mayo` with `minDoneness: raw`) | read `Hazard` in the supertraits only | P6-4 |
| S130 | not applied | golden `safety/min-doneness-field` (an ingredient's and a part's `props`) | read the first and drop the second | P6-4 |
| S131 | not applied | golden `safety/lightly-cooked` (`--allow lightlyCooked`, `--allow SAF`); `egg/allow-par`; `safety/cli-allow-saf` | let `allow` hide a `SAF` warning | P6-4 |
| S132 | data | goldens `vessels/mixture-overflow`, `actions/capacity-mixture`, `vessels/split-mixture` | print the fraction | P6-4 |
| S133 | path | golden `vessels/split-mixture` (`split` and `/` of a soup with tofu) | compare the whole mixture | P6-4 |
| S134 | normal | golden `actiondef/absorbs-portion` (`water / 2` and a split water) | add the whole food's amount | P6-4 |
| S135 | path | golden `state/whole-size-not-pieces` (a user's `chop`, a blended onion, a sliced one) | compare `form: whole` only | P6-4 |
| S136 | path | goldens `vessels/volume-unknown`, `vessels/alternative-capacity`, `kitchen/cooker-capacity` | report a leaf once per kitchen entry | P6-4 |
| S137 | data | `G-STD-LISTS` (relations `actionSetEffect`, `actionMedium`) | drop `surface lacks soil` from `peel` | P6-4 |
| S138 | data | `G-STD-MIN-DONENESS-TABLE`; `scripts/test-rules-docs.sh` cases `min-table-clean`, `min-table-differs`, `min-table-missing-row`, `min-table-unknown-ingredient`, `min-table-empty-input` | write `done` for `Beef` in the table | P6-4 |
| S139 | data | `renderers/test/ls-diag-kinds.test.mjs` (`Potato`, `Container`) | keep the text about freshness | P6-4 |
| S140 | normal | golden `safety/minced-beef` | give minced beef `SAF001` | P6-4 |
| S141 | normal, path | golden `actiondef/absorbs-safety` (`absorbedChicken`, `cookedTogether`) | judge a held leaf by the output's doneness | P6-4 |

```bash
diff <(sed -n '/^## 4\./,/^## 5\./p' plans/ozen-ledger-safety.md | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' plans/ozen-ledger-safety.md | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)
sed -n '/^## 8\./,/^## 9\./p' plans/ozen-ledger-safety.md | grep '^- ' | grep -vc 'Reason a command cannot decide:'
```

The audit of the first draft (an independent subagent, 2026-12-13, probes in `audit4/`) gave 34 findings: 8 high
(H1–H8), 12 medium (M1–M12) and 14 low (L1–L14). 33 are taken and 1 is answered:

- The order of a retirement's commits (H1): D4, D6; the second red stretch is between the implementation and the
  update of the existing outputs.
- The `discard` rewrite before the retirements, led by the `LIN005` and `LIN003` lines and by the samples' JSON (H2):
  D7, P2-6.
- The generated documents, the tables and examples of `reference/language.md` and `site/index.html` in the task that
  changes their source, `reference/ai-guide.md` never by hand (H3, M3): D25, §6, §7.
- The renderer inputs, the CLI cases, `core/tests/unit/test_ir.c`, the samples' `expect.yaml`,
  `core/tests/severity-examples.txt` (L4) and the descriptions of `lang_items.def` (L5) in their tasks, and
  `G-SAMPLE-UNUSED` (H4, L4, L5): §3, §5.1, §7.
- The type of the codemod's new ingredients (H5): D12, D13, S12, S13, the self-test.
- Retired names as `NAM017` through a compiled list (H6): D6, S95, S96, P1-6, P2-1, §4.12.
- A `Hazard` ingredient without `doneness`, and derived `Hazard` (H7): D8, S97, S98, `composite/convert-traits`.
- The field `size` read by `ledger.c`, and its meeting with the value argument `size` stated as a fact (H8): D15, §8.
- `ci/goals.tsv:101`, the structural ingredients, `removed.def` against `reference/language.md`, the gate of
  `G-API-EMIT-SAME` (M1): S23, §5.1, D25, P5-1, P5-2.
- S87 and S89 without a deciding gate (M2): both narrowed to what `refgen.py --check`, `G-STD-PHRASES` and
  `G-STD-LISTS` decide, in the tasks that change their sources; the table of D9 is prose of `stdlib/README.md`.
- `boil(water, …)` in the codemod (M4): D12, S12, the case `medium-water`.
- The capacity in three values (M5) and the volume after absorption (M6): D11, D13, S43, S99, S100.
- `SAF007` without merging leaves (M7): S101.
- The bounds (a)–(f) (M8): S111–S116 (soil on a food without `surface`, `RawEdible` on a part or a trait, both
  forms written in the transition, the servings and the capacities, `volume(x)` with a leaf unknown, the longest
  dimension); D8, D11, D14, D15, D24. S102–S107 are six more bounds this revision had set before the text arrived (a
  doneness at its minimum, a volume at the capacity, a size at the upper end, a mixture of one leaf, an ingredient
  never used, `SAF006` at `done`), kept beside them.
- `allow` and `SAF007` (M9): S108.
- `G-LS-TIME` reads the exit statuses (M10): §5.
- The dirt pinned by the schedule's and the record's outputs with a forced order (M11): §5.2, S27, S74, S75.
- How `G-CORE-LEDGER` judges (M12): D21.
- Found while taking them: a value discarded and then put in a bound list that ends a dish leaves the dish in silence;
  S109 makes it `LIN001`.
- The counts of §3 counted the lists of the definitions (L1): §3 counts the outputs that report a code and the inputs
  outside `stdlib/`, with the commands; §4.12 follows.
- Line numbers (L2): `dirt_marks` `:3344`, `leaves: soil` `:409` and `:419`.
- `renderers/lib/schedule.mjs` in the task that retires `LIN003` (L3): P2-8.
- `docs/concept.md` outside S90's check (L6): S90 names the old codes and signatures and the lines.
- The comment "(P3 to P5)" of `scripts/layer-exceptions.txt` (L7): D23, P1-3.
- `same_action` does not compare `separates` and `absorbs` (L8): D12, S117, P3-1.
- `// args:` lines and `@expect(...)` in the `names` rewrite (L9): S10.
- The water and the oil in the shopping list, and the phrase of `boil` (L10): the phrase is taken (D12, P4-1); the
  list is answered: the shopping list lists every written ingredient, water included, as it does at the range start
  (`audit4/w`), and a separated medium is bought as any other, so leaving it out would be a rule of the renderer that
  no plan has decided.
- No input writes `safeDoneness: raw` (L11): §3.1 and §4.12 no longer predict a change from it.
- Probe 15a writes `safeDoneness: par` (L12): S30 names the change of value it makes.
- `--fixes` suggests `boilWater` (L13): S59, P4-1 (at the range start a user's medium gets no fix, `p34now/d-medium-temp`;
  `cut` of an onion gets `peel(onion)`).
- Boiled water that cools before `boil` (L14): out of scope, plan 5 (§1).

The audit of P6-4 (an independent subagent, 2026-12-13) gave 23 findings; 22 are taken, 1 is answered:

- The leaves of a mixture merged by type and doneness, so the order decided which part or conversion was checked:
  D8, S118.
- A tuple result not checked: S119.
- A made food changed in the menu not checked at its plate: S120.
- An absorbed or consumed food, and the soil of a conversion, lost for safety: D13, D14, S121, S122; after the
  audit, the owner decided that a held leaf is judged at its own doneness (S141).
- `absorbs:` and `separates:` read their first name only: D13, S123.
- A kitchen entry's quantity with an unknown unit accepted in silence: S124.
- The rest of a food divided with `/` left unended in silence: D7, S125.
- A `shared` plate divided by the servings, and a menu's plate not divided by its `people`: D11, S126.
- A plate `on A or B` compared with its first vessel only: D11, S127.
- A frying pan's capacity compared in silence when a mass is unknown: D11, S128.
- An ingredient that `contains:` one that must be cooked, without the axis `doneness`: D8, S129.
- `minDoneness` written twice accepted: D8, S130 (`NAM014`, the code of a value given twice).
- `allow` hid the warning `lightlyCooked`: D10, S131; minced beef seared to `surface` gives `SAF006` only, which §8
  states as a fact and leaves to the owner (S140).
- `parts/aibiki-contains` ran `debug steps` only: it runs `check` too (S98).
- No golden for a share of a mixture on a vessel or for an absorbed share: S133, S134.
- D15 said a `cut` of a whole food, where the check compares any food not in `pieces`: D15, S135.
- A fraction in a diagnostic's arguments (`3600/7..800 ml`): D11, S132.
- The text of `SAF006` spoke of freshness, which does not fit a potato, and `ASM011` gave `container` untranslated in
  Japanese: S139.
- `spec/coverage/std-relations.yaml` had no relation for the soil of `peel` and `wash` or for the media and the
  absorbed water: S137.
- No gate kept the table of D9 in `stdlib/README.md` equal to `stdlib/prelude.ozen`: S138, `G-STD-MIN-DONENESS-TABLE`.
- `ASM011` per compared unit: answered by stating the behaviour kept (S136); a plate now compares each vessel it is
  given, so a plate reports once per vessel, and a step once, as the schedule compares the unit it chooses.
- §8's first and third items mixed what a command decides with what the owner judges: §8 states the facts with their
  commands under each item.

---

## 6. Phases and tasks

Each phase gate runs `G-LS-PUSH`, `G-LS-SAME`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads `G-LS-CI` before
the next phase. Reports name each platform: "Linux: goals pass. macOS, iOS, Android, WebAssembly: in CI". A test's
mutation check (§5.3, "Break it by") is part of each task's done condition: the break makes the test fail and the
undo makes it pass, recorded as a self-test case or one line of the commit message. A task that changes outputs
writes their `- Changed output:` lines in §9 before its phase gate, and regenerates the documents of D25 in the same
task (`python3 -B tools/refgen/refgen.py`, then `G-DOCS-REFERENCE`). A task that retires a code makes the three
commits of D6.

### Phase 0 — start

| ID | Task | Done when |
| --- | --- | --- |
| P0-1 | Commit this file and the overview item (``- `plans/ozen-ledger-safety.md`: the ledger of amounts and safety (plan 3); goals `G-LS-*`. In progress.``, generated files included); record the range start and the 11 not-run goals in §9 | the range start equals `git rev-parse HEAD~1` at that commit; `grep -c 'ozen-ledger-safety.md' .rulesync/rules/overview.md` is 1; `G-LS-LINT` |
| P0-2 | Phase gate (push of the start) | `G-LS-CI` |

### Phase 1 — R: tools and refresh (no output change)

| ID | Task | Done when |
| --- | --- | --- |
| P1-1 | Move the ledger's functions to `core/src/ledger.c`; `scripts/ledger-functions.txt`; `G-CORE-LEDGER` with its rule of definitions, self-test cases first (D21, S1, S2) | its cases fail at the parent and pass; `G-CORE-LEDGER`; `G-CORE-LAYERS`; `G-LS-SAME` with no line |
| P1-2 | One function computes the volume of a food (still of one food); the rule `volume` of `G-CORE-LEDGER` (D11, D21, S3) | its case; `G-CORE-LEDGER`; `G-LS-SAME` with no line |
| P1-3 | `SCH001` a code of the check layer; the `P3` exception, `P3` of `PLANS` and the "P3" of the file's comment go; self-test cases first (D23, S5, S6) | its cases fail at the parent and pass; `G-LS-NO-P3`; `G-CORE-LAYERS`; `G-LS-SAME` with no line |
| P1-4 | The codemod and its self-test, not applied (D22, S7–S14) | its cases; `G-REPO-SELFTEST-COVERAGE` |
| P1-5 | The lines of `refuse` in `scripts/unread-fields.txt` name plan 4 (D20, S15) | `G-CORE-UNREAD-FIELDS`; the command of §5.2 |
| P1-6 | `core/src/diag_retired.def` with the 9 retired codes, not yet read; `scripts/rules_core.py diag-registry` wants it equal to `core/tests/diag-retired.txt`, self-test cases first (D6, S96) | its cases fail at the parent and pass; `G-CORE-DIAG-REGISTRY`; `G-LS-SAME` with no line |
| P1-7 | Phase gate | `G-LS-PUSH`, `G-LS-SAME` with no line, `G-LS-TIME`, `G-LS-CI` |

### Phase 2 — the rows that do not depend on plan 2: edibility, the ending, capacity

| ID | Task | Done when |
| --- | --- | --- |
| P2-1 | `core/src/levels.c` reads `diag_retired.def`: a retired name is `NAM017`; `removed/retired-select` and `tests/cli/lr-retired-select.sh` change (D6, S95) | its golden and CLI case; the line in §9 |
| P2-2 | `minDoneness` (the rows of `fields.def` for an ingredient and a part, the check of its value, the default and the transition of D8, `TYP013` for a `Hazard` ingredient without `doneness`, derived `Hazard` leaf by leaf); `SAF001` reads it alone; the rule `edibility` of `G-CORE-LEDGER`; `composite/convert-traits` gives `Offal` the axis; `reference/language.md`'s table of fields; `tests/cli/lr-debug-fields.sh` (S16–S22, S28, S97, S98, S102, S112, S113) | its goldens and case; `G-CORE-LEDGER`; `G-CORE-UNREAD-FIELDS`; `G-CORE-TABLES`; the changed goldens, their lines in §9 and the count in §3.1 |
| P2-3 | The std's table of D9; `tools/stdcheck/static.py` counts the std's ingredients without `minDoneness` (structural ones left out) and the row of `ci/goals.tsv:101` wants 0, its case first; `tests/cli/lr-formats-same.sh` if its counts move (S23, S24, S110) | its goldens and case; `G-STD-STATIC`; `G-STD-CHECK`; `G-SAMPLE-CHECK`; the lines in §9 |
| P2-4 | `RawEdible` follows `minDoneness`; the descriptions of `Hazard` and `RawEdible` in `core/src/lang_items.def` (S25–S27) | its goldens; `G-CORE-LANG-ITEMS`; the changed goldens, their lines in §9 and the count in §3.1 |
| P2-5 | `SAF006`; `SAF005` retired in the three commits of D6; `--only names` for `lightlyCookedEgg`; `samples/T2/expect.yaml`, `core/tests/severity-examples.txt`; the generated documents (D6, D10, S29–S31, S38, S87, S88, S107) | its golden and renderer test; `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, `G-STD-PHRASES`, `G-REND-TESTS`, `G-DOCS-REFERENCE`, `G-SAMPLE-CHECK`; the lines in §9 |
| P2-6 | `--only discard` on the goldens whose subject is not the ending (led by their `LIN005` and `LIN003` lines) and on the samples (led by `check --format json`) (D7, S40) | `G-CORE-GOLDEN`; `G-SAMPLE-CHECK`; the count in §3.1; the lines in §9 |
| P2-7 | `LIN006` for values; `LIN001` for an ended element of a bound list; `LIN005` retired in the three commits of D6; `--only names` for `unusedValue`; `G-SAMPLE-UNUSED` looks for `unended`; `tests/cli/lr-levels-unknown-flag.sh`; the generated documents (D6, D7, S32, S34–S37, S39, S40, S106, S109, S87, S88) | its goldens; `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, `G-STD-PHRASES`, `G-REND-TESTS`, `G-DOCS-REFERENCE`, `G-SAMPLE-UNUSED`; the lines in §9 |
| P2-8 | `LIN006` for parts; `LIN003` retired in the three commits of D6; `--only names` for `leftoverPart`; `samples/T1/expect.yaml`, `renderers/lib/schedule.mjs`, `core/tests/severity-examples.txt`; the generated documents (D6, D7, S33, S38, S87) | its golden; `G-CORE-DIAG-REGISTRY`; `G-REND-TESTS`; `G-SAMPLE-CHECK`; `G-DOCS-REFERENCE`; the lines in §9 |
| P2-9 | The volume of a food of several leaves, in three values; `ASM011`; `SCH001` for mixtures; `volume(x)` (D11, S41–S45, S88, S99, S103, S105, S115) | its goldens; `G-CORE-UNKNOWNS`; `G-CORE-LAYERS`; `G-DOCS-REFERENCE`; the lines in §9 |
| P2-10 | The capacity of a pot, a pan and a rice cooker in the schedule; `SCH013`; the preference of a unit that holds the food (D11, S46–S51, S88, S114) | its goldens; `G-API-EMIT-SAME`; `G-CORE-LAYERS`; `G-DOCS-REFERENCE`; the count in §3.1; the lines in §9 |
| P2-11 | Phase gate | `G-LS-PUSH`, `G-LS-SAME`, `G-LS-TIME`, `G-LS-CI` |

### Phase 3 — A: the forms that read plan 2's vocabulary, beside the old

| ID | Task | Done when |
| --- | --- | --- |
| P3-1 | `separates:` (the row of `fields.def`, its check, the ending; `reference/language.md`'s table); `same_action` compares `separates` and `absorbs` (D12, S52, S53, S117) | its goldens; `G-CORE-TABLES`; `G-CORE-UNREAD-FIELDS` |
| P3-2 | `absorbs:` (the row, its check, the sum of the amounts and of the volumes; the table) (D13, S54–S57, S100) | its goldens; `G-CORE-TABLES`; `G-CORE-UNKNOWNS` |
| P3-3 | `size` read by `core/src/ledger.c` and `TYP040` in three values; the table (D15, S76, S78–S80, S88, S104) | its goldens; `G-CORE-DIAG-REGISTRY`; `G-CORE-STATE`; `G-DOCS-REFERENCE` |
| P3-4 | `SAF007` at the plating and the end of a recipe, for every leaf with soil (no std food has it yet) (D14, S71, S73, S88, S101, S108) | its golden; `G-CORE-DIAG-REGISTRY`; `G-STD-PHRASES`; `G-DOCS-REFERENCE` |
| P3-5 | Phase gate | `G-LS-PUSH`, `G-LS-SAME`, `G-LS-CI` |

### Phase 4 — M: the std's actions and data, and the inputs, move

| ID | Task | Done when |
| --- | --- | --- |
| P4-1 | `boil` and `parboil` take `water: Water<temp: boiling>` with `separates: water`; `--only medium` on the goldens, samples and renderer inputs (`record.ozen`, `eggs.ozen`, `until.ozen`); the phrases `action-boil` and `action-parboil` name the water; the fix `boilWater` of `TYP006`; the examples of `reference/language.md` and `site/index.html`; the generated documents (D12, S58–S61, S68, S87, S94) | its goldens; `G-STD-CHECK`; `G-SAMPLE-CHECK`; `G-REND-TESTS`; `G-DOCS-EXAMPLES`; `G-DOCS-SITE`; `G-DOCS-REFERENCE`; `G-API-ESTIMATES-LAYER`; the count in §3.1; the lines in §9 |
| P4-2 | `boilFromCold`; its phrases and its line of `spec/coverage/std-lists.yaml`; the generated documents (D12, S62, S87, S89) | its golden; `G-STD-CHECK`; `G-STD-PHRASES`; `G-STD-LISTS`; `G-DOCS-REFERENCE` |
| P4-3 | `deepFry` gains `separates: oil`; `simmer` keeps its liquid; the generated documents (D12, S63, S64, S87) | its goldens; `G-DOCS-REFERENCE`; the lines in §9 |
| P4-4 | `cookRice` takes `water: Water` with `absorbs: water`; `--only absorb` on the goldens, samples, `renderers/test/inputs/lr-choice.ozen` and `record.ozen`; `core/tests/unit/test_ir.c`; the examples of `reference/language.md` and `site/index.html`; the generated documents (D13, S65–S67, S87) | its goldens; `G-STD-CHECK`; `G-SAMPLE-CHECK`; `G-REND-TESTS`; the unit tests (`scripts/run-unit.sh`); `G-DOCS-EXAMPLES`; `G-DOCS-SITE`; `G-DOCS-REFERENCE`; the lines in §9 |
| P4-5 | Soil: the initial `surface has soil` from `leaves: soil`, and `TYP013` for a food that leaves soil without `surface`; `wash` and `peel` give `surface lacks soil`; the inputs that serve an unwashed carrot or potato (`renderers/test/inputs/small.ozen`, `record.ozen` among them) wash it or keep `SAF007` (D14, S69–S73, S111) | its goldens; `G-STD-CHECK`; `G-SAMPLE-CHECK`; `G-REND-TESTS`; the count in §3.1; the lines in §9 |
| P4-6 | The dirt `soil` follows the surface (D14, S74, S75) | its golden; the lines in §9 |
| P4-7 | The std's whole sizes (the longest dimension) with their sources and search log lines (D15, S77, S81, S116) | its golden; `G-STD-SOURCES`; `G-STD-PROVENANCE`; the lines in §9 |
| P4-8 | The samples and `docs/concept.md` in the new forms (S90) | S90's commands; `G-DOCS-SITE`; `G-SAMPLE-CHECK` |
| P4-9 | Phase gate | `G-LS-PUSH`, `G-LS-SAME`, `G-LS-CI` |

### Phase 5 — M: remove the old forms

| ID | Task | Done when |
| --- | --- | --- |
| P5-1 | `safeDoneness` becomes `SYN018` (D24), with its row in `reference/language.md`'s table of removed forms; `--only min-doneness` on the inputs; `tests/cli/lr-debug-fields.sh` (S82) | its golden; `G-CORE-CURRENT-SYNTAX`; `G-CORE-TABLES`; the lines in §9 |
| P5-2 | `RawEdible` written on an ingredient, a `trait` or a part's `traits:` becomes `SYN018` (D24, a new kind `TRAIT`), with its row in the table; the std drops it; `--only raw-edible` on the inputs (S83–S85, S112) | its goldens; S85's command; `G-CORE-CURRENT-SYNTAX`; `G-CORE-TABLES`; `G-STD-CHECK`; the lines in §9 |
| P5-3 | Phase gate; the default of S20 alone | `safety/min-doneness-default`; `G-LS-PUSH`, `G-LS-SAME`, `G-LS-CI` |

### Phase 6 — prose and end

| ID | Task | Done when |
| --- | --- | --- |
| P6-1 | The prose of `reference/language.md` (minDoneness, separates, absorbs, size, the ending, soil, capacities), from which `reference/ai-guide.md` is regenerated (S86) | S86's command; `G-DOCS-EXAMPLES`; `G-DOCS-REFERENCE` |
| P6-2 | `stdlib/README.md` (the table of D9), `core/README.md` (Layers: `ledger.c`), `docs/gates.md` (`G-CORE-LEDGER`) | `G-DOCS-STRUCTURE`; `grep -c 'minDoneness' stdlib/README.md`, `grep -c 'ledger.c' core/README.md` and `grep -c 'G-CORE-LEDGER' docs/gates.md` are at least 1 |
| P6-3 | Remove the codemod and its self-test line (D22) | `test ! -e scripts/migrate-ledger.py`; `G-REPO-SELFTESTS`; `G-REPO-SELFTEST-COVERAGE` |
| P6-4 | Audit: a subagent reads §1, §4, §8, the registered lists and the tests written, and lists claims and aspects missing from §5.3 and items of §8 a command could decide; each is added or answered at the end of §5.3 | the two commands of §5.3 give nothing and 0 |
| P6-5 | Final gate, in this order: `G-LS-PUSH`, `G-LS-SAME`, `G-LS-SURFACE`, `G-LS-TIME`, `G-LS-NO-P3`; then the commit that records the end and the table of D9 in §9, moves the plan to a line of `plans/README.md` and removes the overview item; push | the five goals before the move; `G-LS-CI` after it |

---

## 7. Dependencies and files

| ID | Depends on | Files |
| --- | --- | --- |
| P0-1 | — | this file, `.rulesync/rules/overview.md`, the generated agent files |
| P0-2 | P0-1 | — (push) |
| P1-1 | P0-2 | `core/src/sema.c`, `core/src/ledger.c` (new), `core/src/sema_int.h`, `scripts/layers.txt`, `core/CMakeLists.txt`, `scripts/build-configs.sh`, `scripts/build-plain.sh`, `scripts/ledger-functions.txt` (new), `scripts/rules_core.py` (`ledger`), `scripts/test-rules-core.sh`, `ci/goals.tsv` |
| P1-2 | P1-1 | `core/src/ledger.c`, `core/src/sema.c`, `scripts/ledger-functions.txt`, `scripts/rules_core.py` (`ledger`), `scripts/test-rules-core.sh` |
| P1-3 | P0-2 | `core/src/diag_layers.def`, `scripts/layer-exceptions.txt`, `scripts/check-layers.py`, `scripts/test-check-layers.sh` |
| P1-4 | P0-2 | `scripts/migrate-ledger.py` (new), `scripts/test-migrate-ledger.sh` (new), `scripts/selftests.txt` |
| P1-5 | P0-2 | `scripts/unread-fields.txt` |
| P1-6 | P1-2 | `core/src/diag_retired.def` (new), `core/CMakeLists.txt`, `scripts/rules_core.py` (`diag-registry`), `scripts/test-rules-core.sh` |
| P1-7 | P1-1–P1-6 | — (push) |
| P2-1 | P1-7 | `core/src/levels.c`, `tests/golden/removed/retired-select.out`, `tests/cli/lr-retired-select.sh` |
| P2-2 | P2-1 | `core/src/fields.def`, `core/src/ledger.c`, `core/src/defcheck.c`, `core/src/sema_int.h`, `scripts/ledger-functions.txt`, `scripts/rules_core.py`, `scripts/test-rules-core.sh`, `phrases/*.ftl`, `reference/language.md` (tables), `tests/cli/lr-debug-fields.sh`, `tests/golden/safety`, `tests/golden/composite/convert-traits.*`, `tests/golden/**/*.out` |
| P2-3 | P2-2 | `stdlib/prelude.ozen`, `tools/stdcheck/static.py`, `scripts/test-stdcheck.sh`, `ci/goals.tsv`, `tests/cli/lr-formats-same.sh`, `tests/golden/safety`, `tests/golden/**/*.out`, `samples/*/expect.yaml` |
| P2-4 | P2-3 | `core/src/ledger.c`, `core/src/sema.c`, `core/src/state.c`, `core/src/lang_items.def`, `tests/golden/safety`, `tests/golden/**/*.out` |
| P2-5 | P2-4 | `core/src/ledger.c`, `core/src/diag_codes.def`, `core/src/diag_retired.def`, `core/tests/diag-names.txt`, `core/tests/diag-retired.txt`, `core/tests/severity-examples.txt`, `phrases/*.ftl`, `renderers/lib/names.mjs`, `renderers/test/ls-diag-kinds.test.mjs` (new), `reference/diagnostics.md`, `reference/ai-guide.md`, `samples/T2/expect.yaml`, `tests/golden/safety`, `tests/golden/**` |
| P2-6 | P2-5 | `tests/golden/**/*.ozen`, `tests/golden/**/*.out`, `samples/` |
| P2-7 | P2-6 | the files of P2-5, `scripts/rules_docs.py` (`unused`), `tests/cli/lr-levels-unknown-flag.sh`, `tests/golden/linear`, `tests/golden/levels` |
| P2-8 | P2-7 | the files of P2-5, `renderers/lib/schedule.mjs`, `samples/T1/expect.yaml`, `tests/golden/parts` |
| P2-9 | P2-8 | `core/src/ledger.c`, `core/src/sema.c`, `core/src/diag_codes.def`, `core/tests/diag-names.txt`, `phrases/*.ftl`, `renderers/lib/names.mjs`, `reference/diagnostics.md`, `reference/ai-guide.md`, `tests/golden/vessels`, `tests/golden/actions`, `tests/golden/**/*.out` |
| P2-10 | P2-9 | `core/src/plan.c`, `core/src/ledger.c`, `core/src/diag_codes.def`, `core/tests/diag-names.txt`, `phrases/*.ftl`, `renderers/lib/names.mjs`, `reference/diagnostics.md`, `reference/ai-guide.md`, `tests/golden/kitchen`, `tests/golden/**/*.out` |
| P2-11 | P2-1–P2-10 | — (push) |
| P3-1 | P2-11 | `core/src/fields.def`, `core/src/ledger.c`, `core/src/state.c`, `reference/language.md` (tables), `tests/golden/actiondef` |
| P3-2 | P3-1 | the same as P3-1, `core/src/sema.c` |
| P3-3 | P3-2 | `core/src/fields.def`, `core/src/ledger.c`, `core/src/state.c` (the call), `core/src/diag_codes.def`, `core/tests/diag-names.txt`, `phrases/*.ftl`, `renderers/lib/names.mjs`, `reference/language.md` (tables), `reference/diagnostics.md`, `reference/ai-guide.md`, `tests/golden/state` |
| P3-4 | P3-3 | `core/src/ledger.c`, `core/src/diag_codes.def`, `core/tests/diag-names.txt`, `phrases/*.ftl`, `renderers/lib/names.mjs`, `reference/diagnostics.md`, `reference/ai-guide.md`, `tests/golden/safety` |
| P3-5 | P3-1–P3-4 | — (push) |
| P4-1 | P3-5 | `stdlib/prelude.ozen`, `phrases/*.ftl`, `core/src/state.c` (the fix), `tests/golden/**`, `samples/`, `renderers/test/inputs/record.ozen`, `eggs.ozen`, `until.ozen`, `reference/language.md` (examples), `site/index.html`, `reference/std.md`, `reference/ai-guide.md` |
| P4-2 | P4-1 | `stdlib/prelude.ozen`, `phrases/*.ftl`, `spec/coverage/std-lists.yaml`, `spec/coverage/std-relations.yaml`, `reference/std.md`, `reference/ai-guide.md`, `tests/golden/actions`, `tests/golden/**/*.out` (definitions) |
| P4-3 | P4-2 | `stdlib/prelude.ozen`, `reference/std.md`, `reference/ai-guide.md`, `tests/golden/deepfry`, `tests/golden/actions`, `tests/golden/**/*.out` |
| P4-4 | P4-3 | `stdlib/prelude.ozen`, `tests/golden/**`, `samples/`, `renderers/test/inputs/lr-choice.ozen`, `record.ozen`, `core/tests/unit/test_ir.c`, `reference/language.md` (examples), `site/index.html`, `reference/std.md`, `reference/ai-guide.md` |
| P4-5 | P4-4 | `core/src/state.c`, `stdlib/prelude.ozen`, `renderers/test/inputs/small.ozen`, `record.ozen`, `reference/std.md`, `reference/ai-guide.md`, `tests/golden/wash`, `tests/golden/safety`, `tests/golden/**`, `samples/` |
| P4-6 | P4-5 | `core/src/sema.c`, `tests/golden/wash`, `tests/golden/**/*.out` |
| P4-7 | P4-6 | `stdlib/prelude.ozen`, `spec/sources/search-log.yaml`, `tests/golden/state`, `tests/golden/**/*.out` (definitions) |
| P4-8 | P4-7 | `samples/`, `docs/concept.md` |
| P4-9 | P4-1–P4-8 | — (push) |
| P5-1 | P4-9 | `core/src/removed.def`, `core/src/parse.c`, `core/src/ledger.c`, `core/src/fields.def`, `reference/language.md` (table of removed forms), `tests/cli/lr-debug-fields.sh`, `tests/golden/removed`, `tests/golden/**` |
| P5-2 | P5-1 | `core/src/removed.def`, `core/src/parse.c`, `core/src/defcheck.c`, `core/src/ledger.c`, `stdlib/prelude.ozen`, `reference/language.md` (table of removed forms), `tests/golden/removed`, `tests/golden/safety`, `tests/golden/**`, `samples/` |
| P5-3 | P5-1, P5-2 | `tests/golden/safety` (the default's golden), — (push) |
| P6-1 | P5-3 | `reference/language.md` (prose), `reference/ai-guide.md` (regenerated) |
| P6-2 | P6-1 | `stdlib/README.md`, `core/README.md`, `docs/gates.md` |
| P6-3 | P6-2 | `scripts/migrate-ledger.py`, `scripts/test-migrate-ledger.sh`, `scripts/selftests.txt` |
| P6-4 | P6-3 | this file |
| P6-5 | P6-4 | this file, `plans/README.md`, `.rulesync/rules/overview.md`, the generated agent files |

P1-1, P1-3, P1-4 and P1-5 touch different files and can run at the same time; P1-2 follows P1-1, and P1-6 follows
P1-2 (both touch `scripts/rules_core.py` and its self-test). From Phase 2 on, most tasks change `core/src/ledger.c`,
`stdlib/prelude.ozen`, the registry or the goldens, and run in order. Each task that adds a golden green at its
addition writes its line in `scripts/red-first-exceptions.txt` (D4).

---

## 8. Handed to the user

- Whether the values of `minDoneness` of D9 are the food safety the owner wants the std to enforce, before 0.4.0 is read by others: beef at `surface`, the egg at `par`, the potato at `par` (for edibility, not a pathogen), bean sprouts and rice at `done` — Reason a command cannot decide: whether a food may be served at a doneness is a judgement of food safety and of local practice (raw eggs in Japan), which the program takes from the std and cannot derive. The facts under it are decided by the commands named:
  - The std writes these values, and `stdlib/README.md` lists the same: `scripts/goals.sh G-STD-MIN-DONENESS-TABLE`.
  - Raw beef and a raw potato are `SAF001`, seared beef and a parboiled potato `SAF006` (golden `safety/beef-potato`); a raw egg is `SAF001`, a soft one `SAF006` (golden `safety/lightly-cooked`).
  - No `SAF` diagnostic is lowered or hidden by `allow`, `warn` or the options; one that tries gives `SAF002` (goldens `safety/allow-saf-stays-error`, `safety/cli-allow-saf`, `safety/lightly-cooked` with `--allow lightlyCooked` and `--allow SAF`), so a value set too high blocks a recipe that cannot be silenced.
  - The std does not tell minced beef from a block: beef cut to `pieces(mince)` and seared to `surface` gives `SAF006` only, as a seared block does (golden `safety/minced-beef`).
- Whether minced beef needs a rule of its own (a food of `minDoneness: surface` in `pieces(mince)` checked against `done`), and in which layer — Reason a command cannot decide: it is a judgement of food safety (the bacteria of a block's surface are spread through mince) and of the language's design, which no output can settle; the behaviour today is the fact above.
- Whether the names decided by recommendation read well to a person writing a recipe: the codes `unended`, `lightlyCooked`, `soilServed`, `volumeUnknown`, `equipmentOverflow` and `cutLarger`, the fields `minDoneness`, `separates`, `absorbs` and `size`, the action `boilFromCold`, the parameters `water` of `boil` and `cookRice`, and the notation of the lid for plan 5 (D19) — Reason a command cannot decide: it is a judgement of wording; whether names collide is decided by the goldens and stated in D15.
- Whether the whole sizes of the std's produce (D15) and the ratios of the codemod's `riceWater` (1.5 by mass, 1.2 by volume) are plausible values for the owner's kitchen — Reason a command cannot decide: they are provisional facts of produce and cooking, which a search log records but no check can confirm. The facts under it are decided by the commands named:
  - Every `size` of the std is written with `@source(provisional)` and a line of `spec/sources/search-log.yaml` (`scripts/goals.sh --local G-STD-SOURCES G-STD-PROVENANCE`).
  - The codemod wrote 1.5 times the rice's mass in `ml` and 1.2 times a volume (`git show 1e7102f104f584b630ab20c993cf1de6498f06e4:scripts/test-migrate-ledger.sh`, case `absorb`), and the inputs keep what it wrote (`git grep -n 'riceWater: Water' -- '*.ozen'`).

---

## 9. Record

- Range start: 5b2ac2f77fd4444cdee862efec6bb2080fcc1ef4
- Not run on this machine (`G-LS-PUSH`), the 11 goals of CI-only tools:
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
- Phase gate P0: push `91ad5d0f` (the start); ci.yml run 49086445852 and agents.yml run 49086445838 succeeded.
- Phase gate P1: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-LS-SAME` `compare: 2064 contexts, 60756 runs, 0 differ, 0 allowed, 0 stale`; `G-LS-TIME` `time: ok`; push `48e9c80e`; ci.yml run 49091353436 and agents.yml run 49091353442 succeeded.
- Phase gate P2: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-LS-SAME` `compare: 2116 contexts, 62340 runs, 0 differ, 22080 allowed, 0 stale`; `G-LS-TIME` `time: ok`; push `8f37ecd1` (after the push `8733d024` of P2-1 to P2-5: ci.yml run 49099343389 and agents.yml run 49099343445 succeeded); ci.yml run 49105001245 and agents.yml run 49105001246 succeeded.
- Phase gate P3: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-LS-SAME` `compare: 2128 contexts, 62803 runs, 0 differ, 22468 allowed, 0 stale`; push `5487adc3`; its ci.yml run 49111355145 was cancelled by the push of P4 before it ended, so the run of `d4f226d9` (which holds these commits) stands for it.
- Phase gate P4: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-LS-SAME` `compare: 2145 contexts, 63442 runs, 0 differ, 29556 allowed, 0 stale`; push `d4f226d9`; ci.yml run 49114234893 and agents.yml run 49114234934 succeeded.
- Phase gate P5: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-LS-SAME` `compare: 2149 contexts, 63568 runs, 0 differ, 29839 allowed, 0 stale`; push `af9655e7` (P6-1 to P6-3 included); ci.yml run 49121635835 and agents.yml run 49121635839 succeeded.
- Phase gate P6 (final): `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-LS-SAME` `compare: 2172 contexts, 64315 runs, 0 differ, 30674 allowed, 0 stale`, no `removed`; `G-LS-SURFACE` empty; `G-LS-TIME` `time: ok` (both builds of `samples/T1` exit 0); `G-LS-NO-P3` `0` and `0`; the CI of the push that moves this file is `G-LS-CI`, recorded in the line of `plans/README.md`.
- End (2026-12-14): every value ends (`LIN006`, which retires `LIN005` and `LIN003`); boiling and frying name their medium (`separates:`), rice absorbs its water (`absorbs:`); the volume of a food is the sum of its leaves, compared in three values with vessels (`SCH001`) and with pots, pans and rice cookers (`SCH013`, `ASM011`); a cut larger than the whole food is `TYP040`; every ingredient and part has a `minDoneness` (`SAF001`, and `SAF006` for a food served lightly cooked, which retires `SAF005`); soil on a served food is `SAF007`; a retired diagnostic name is `NAM017`; `safeDoneness` and a written `RawEdible` are `SYN018`. The std's `minDoneness` (D9, for the owner to review after the release): `done` for Pork, Chicken, Rice, BeanSprouts, SteamedNoodles, Naan and CurryRoux; `surface` for Beef (std does not tell minced beef from a block); `par` for Egg and Potato; `raw` for Buri, the vegetables Onion, Carrot, Cabbage and Tomato, Tofu, Milk, Dashi, the foods without `doneness` and the seasonings. The goals that keep a rule are rows: `G-CORE-LEDGER`, `G-STD-MIN-DONENESS-TABLE` and the gates the plan changed; `G-LS-*` ran by hand and leave with this file.
- Codemod: the last version of `scripts/migrate-ledger.py` and `scripts/test-migrate-ledger.sh` is in `1e7102f104f584b630ab20c993cf1de6498f06e4`, the parent of the commit that removes them (P6-3, D22); the notes of 0.4.0 name it.
- Changed output: tests/golden/removed/retired-select.ozen --allow parallelConsume --warn quotePlacement --deny whereUnsatisfied --warn untilTime | * | a name of a retired code in the options or an annotation is NAM017, and the input writes the two retired names it lacked, untilTime and softBeforeHard (S95)
- Changed output: tests/golden/removed/retired-select.ozen | * | the input writes the two retired names it lacked, untilTime and softBeforeHard (S95)
- Changed output: <global> | debug.fields | an ingredient's props and a part's props have the field minDoneness (S16, S112); then an action has the field separates (S52); then an action has the field absorbs (S54); then an ingredient's props have the field size (S76); then the field safeDoneness goes, which is removed syntax (S82)
- Changed output: tests/golden/composite/convert-traits.ozen | * | the input gives Offal the axis doneness, since a Hazard ingredient without it is TYP013 (S97), so the raw offal is SAF001; the paste of buri and salt takes the highest minDoneness of its inputs, raw, and is no longer SAF001 (S98); then the codemod writes minDoneness: raw in the props where the input wrote the supertrait RawEdible, which is removed syntax (S83); positions move
- Changed output: tests/golden/safety/min-doneness-field.ozen | * | new golden: minDoneness takes a value of doneness, another word is TYP013 (S16); then SAF006 (lightlyCooked) replaces SAF005 (lightlyCookedEgg), which is retired (S29, S38); then the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/safety/min-doneness-no-axis.ozen | * | new golden: a food without the axis doneness takes minDoneness: raw only, for the ingredient and its part (S17)
- Changed output: tests/golden/safety/min-doneness-served.ozen | * | new golden: a leaf below its minDoneness is SAF001 at the plating and at the end of a recipe, and one at it is not (S18, S102); then the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/safety/min-doneness-hazard-raw.ozen | * | new golden: SAF001 reads minDoneness alone, not Hazard (S19)
- Changed output: tests/golden/safety/min-doneness-transition.ozen | * | new golden: safeDoneness and a written RawEdible come before the default, and a written minDoneness before both (S21, S113); then the codemod writes minDoneness where the input wrote safeDoneness or the supertrait RawEdible, which are removed syntax, and the verdicts stay (S82, S83); positions move
- Changed output: tests/golden/safety/min-doneness-mixture.ozen | * | new golden: each leaf of a mixture is checked against its own minDoneness (S22)
- Changed output: tests/golden/safety/min-doneness-part.ozen | * | new golden: a part's minDoneness is read before its ingredient's (S112)
- Changed output: tests/golden/safety/hazard-no-doneness.ozen | * | new golden: a Hazard ingredient without the axis doneness and without minDoneness: raw is TYP013 at its name (S97)
- Changed output: * | check.emit-definitions | the std's ingredients write minDoneness by the table of D9, and Egg writes it in place of safeDoneness (S23); then the registry gains SAF006 (S88); then the registry gains LIN006 (S88); then the registry gains ASM011 (S88); then the registry gains SCH013 (S88); then the registry gains TYP040 (S88); then the registry gains SAF007 (S88); then boil and parboil take water: Water<temp: boiling> and separate it (D12, S58, S61); then the std gains boilFromCold, which takes water at any temperature and separates it (D12, S62); then deepFry separates its oil (D12, S63); then cookRice takes water: Water, which the rice absorbs (D13, S65); then wash and peel give surface lacks soil (D14, S70); then a food leaves the dirt soil only while its surface has soil, so a peeled or washed carrot or potato leaves none and the schedules of the samples and goldens that cut one move (D14, S74); then the std's Onion, Carrot, Potato, Cabbage, Tomato, Cucumber, Strawberry and Banana write a provisional size, the longest dimension of the whole food (D15, S81); then the std's ingredients no longer write the supertrait RawEdible, which is removed syntax and follows minDoneness (S85)
- Changed output: * | check.emit-all | the std's ingredients write minDoneness by the table of D9, and Egg writes it in place of safeDoneness (S23); then the registry gains SAF006 (S88); then the registry gains LIN006 (S88); then the registry gains ASM011 (S88); then the registry gains SCH013 (S88); then the registry gains TYP040 (S88); then the registry gains SAF007 (S88); then boil and parboil take water: Water<temp: boiling> and separate it (D12, S58, S61); then the std gains boilFromCold, which takes water at any temperature and separates it (D12, S62); then deepFry separates its oil (D12, S63); then cookRice takes water: Water, which the rice absorbs (D13, S65); then wash and peel give surface lacks soil (D14, S70); then a food leaves the dirt soil only while its surface has soil, so a peeled or washed carrot or potato leaves none and the schedules of the samples and goldens that cut one move (D14, S74); then the std's Onion, Carrot, Potato, Cabbage, Tomato, Cucumber, Strawberry and Banana write a provisional size, the longest dimension of the whole food (D15, S81); then the std's ingredients no longer write the supertrait RawEdible, which is removed syntax and follows minDoneness (S85)
- Changed output: * | check.mask-bindings | the std's ingredients write minDoneness by the table of D9, and Egg writes it in place of safeDoneness (S23); then the registry gains SAF006 (S88); then the registry gains LIN006 (S88); then the registry gains ASM011 (S88); then the registry gains SCH013 (S88); then the registry gains TYP040 (S88); then the registry gains SAF007 (S88); then boil and parboil take water: Water<temp: boiling> and separate it (D12, S58, S61); then the std gains boilFromCold, which takes water at any temperature and separates it (D12, S62); then deepFry separates its oil (D12, S63); then cookRice takes water: Water, which the rice absorbs (D13, S65); then wash and peel give surface lacks soil (D14, S70); then a food leaves the dirt soil only while its surface has soil, so a peeled or washed carrot or potato leaves none and the schedules of the samples and goldens that cut one move (D14, S74); then the std's Onion, Carrot, Potato, Cabbage, Tomato, Cucumber, Strawberry and Banana write a provisional size, the longest dimension of the whole food (D15, S81); then the std's ingredients no longer write the supertrait RawEdible, which is removed syntax and follows minDoneness (S85)
- Changed output: * | check.mask-bindings-types | the std's ingredients write minDoneness by the table of D9, and Egg writes it in place of safeDoneness (S23); then the registry gains SAF006 (S88); then the registry gains LIN006 (S88); then the registry gains ASM011 (S88); then the registry gains SCH013 (S88); then the registry gains TYP040 (S88); then the registry gains SAF007 (S88); then boil and parboil take water: Water<temp: boiling> and separate it (D12, S58, S61); then the std gains boilFromCold, which takes water at any temperature and separates it (D12, S62); then deepFry separates its oil (D12, S63); then cookRice takes water: Water, which the rice absorbs (D13, S65); then wash and peel give surface lacks soil (D14, S70); then a food leaves the dirt soil only while its surface has soil, so a peeled or washed carrot or potato leaves none and the schedules of the samples and goldens that cut one move (D14, S74); then the std's Onion, Carrot, Potato, Cabbage, Tomato, Cucumber, Strawberry and Banana write a provisional size, the longest dimension of the whole food (D15, S81); then the std's ingredients no longer write the supertrait RawEdible, which is removed syntax and follows minDoneness (S85)
- Changed output: * | check.mask-golden-json | the std's ingredients write minDoneness by the table of D9, and Egg writes it in place of safeDoneness (S23); then the registry gains SAF006 (S88); then the registry gains LIN006 (S88); then the registry gains ASM011 (S88); then the registry gains SCH013 (S88); then the registry gains TYP040 (S88); then the registry gains SAF007 (S88); then boil and parboil take water: Water<temp: boiling> and separate it (D12, S58, S61); then the std gains boilFromCold, which takes water at any temperature and separates it (D12, S62); then deepFry separates its oil (D12, S63); then cookRice takes water: Water, which the rice absorbs (D13, S65); then wash and peel give surface lacks soil (D14, S70); then a food leaves the dirt soil only while its surface has soil, so a peeled or washed carrot or potato leaves none and the schedules of the samples and goldens that cut one move (D14, S74); then the std's Onion, Carrot, Potato, Cabbage, Tomato, Cucumber, Strawberry and Banana write a provisional size, the longest dimension of the whole food (D15, S81); then the std's ingredients no longer write the supertrait RawEdible, which is removed syntax and follows minDoneness (S85)
- Changed output: * | debug.definitions | the std's ingredients write minDoneness by the table of D9, and Egg writes it in place of safeDoneness (S23); then the registry gains SAF006 (S88); then the registry gains LIN006 (S88); then the registry gains ASM011 (S88); then the registry gains SCH013 (S88); then the registry gains TYP040 (S88); then the registry gains SAF007 (S88); then boil and parboil take water: Water<temp: boiling> and separate it (D12, S58, S61); then the std gains boilFromCold, which takes water at any temperature and separates it (D12, S62); then deepFry separates its oil (D12, S63); then cookRice takes water: Water, which the rice absorbs (D13, S65); then wash and peel give surface lacks soil (D14, S70); then the std's Onion, Carrot, Potato, Cabbage, Tomato, Cucumber, Strawberry and Banana write a provisional size, the longest dimension of the whole food (D15, S81); then the std's ingredients no longer write the supertrait RawEdible, which is removed syntax and follows minDoneness (S85)
- Changed output: * | render | the std's ingredients write minDoneness by the table of D9, and Egg writes it in place of safeDoneness (S23); then the registry gains SAF006 (S88); then the registry gains LIN006 (S88); then the registry gains ASM011 (S88); then the registry gains SCH013 (S88); then the registry gains TYP040 (S88); then the registry gains SAF007 (S88); then boil and parboil take water: Water<temp: boiling> and separate it (D12, S58, S61); then the std gains boilFromCold, which takes water at any temperature and separates it (D12, S62); then deepFry separates its oil (D12, S63); then cookRice takes water: Water, which the rice absorbs (D13, S65); then wash and peel give surface lacks soil (D14, S70); then a food leaves the dirt soil only while its surface has soil, so a peeled or washed carrot or potato leaves none and the schedules of the samples and goldens that cut one move (D14, S74); then the std's Onion, Carrot, Potato, Cabbage, Tomato, Cucumber, Strawberry and Banana write a provisional size, the longest dimension of the whole food (D15, S81); then the std's ingredients no longer write the supertrait RawEdible, which is removed syntax and follows minDoneness (S85)
- Changed output: <global> | debug.embedded-std | the std's ingredients write minDoneness by the table of D9, and Egg writes it in place of safeDoneness (S23); then boil and parboil take water: Water<temp: boiling> and separate it (D12, S58, S61); then the std gains boilFromCold, which takes water at any temperature and separates it (D12, S62); then deepFry separates its oil (D12, S63); then cookRice takes water: Water, which the rice absorbs (D13, S65); then wash and peel give surface lacks soil (D14, S70); then the std's Onion, Carrot, Potato, Cabbage, Tomato, Cucumber, Strawberry and Banana write a provisional size, the longest dimension of the whole food (D15, S81); then the std's ingredients no longer write the supertrait RawEdible, which is removed syntax and follows minDoneness (S85)
- Changed output: tests/golden/actiondef/signature-until.ozen | as-written: debug definitions | the std's ingredients write minDoneness by the table of D9, and Egg writes it in place of safeDoneness (S23); then the registry gains SAF006 (S88); then the registry gains LIN006 (S88); then the registry gains ASM011 (S88); then the registry gains SCH013 (S88); then the registry gains TYP040 (S88); then the registry gains SAF007 (S88); then boil and parboil take water: Water<temp: boiling> and separate it (D12, S58, S61); then the std gains boilFromCold, which takes water at any temperature and separates it (D12, S62); then deepFry separates its oil (D12, S63); then cookRice takes water: Water, which the rice absorbs (D13, S65); then wash and peel give surface lacks soil (D14, S70); then the std's Onion, Carrot, Potato, Cabbage, Tomato, Cucumber, Strawberry and Banana write a provisional size, the longest dimension of the whole food (D15, S81); then the std's ingredients no longer write the supertrait RawEdible, which is removed syntax and follows minDoneness (S85)
- Changed output: tests/golden/estimates/definitions-section.ozen | as-written: debug definitions | the std's ingredients write minDoneness by the table of D9, and Egg writes it in place of safeDoneness (S23); then the registry gains SAF006 (S88); then the registry gains LIN006 (S88); then the registry gains ASM011 (S88); then the registry gains SCH013 (S88); then the registry gains TYP040 (S88); then the registry gains SAF007 (S88); then boil and parboil take water: Water<temp: boiling> and separate it (D12, S58, S61); then the std gains boilFromCold, which takes water at any temperature and separates it (D12, S62); then deepFry separates its oil (D12, S63); then cookRice takes water: Water, which the rice absorbs (D13, S65); then wash and peel give surface lacks soil (D14, S70); then the std's Onion, Carrot, Potato, Cabbage, Tomato, Cucumber, Strawberry and Banana write a provisional size, the longest dimension of the whole food (D15, S81); then the std's ingredients no longer write the supertrait RawEdible, which is removed syntax and follows minDoneness (S85)
- Changed output: tests/golden/actiondef/duplicate.ozen | * | the std's lines move by the table of D9, so the TYP039 that points at mix in std/prelude.ozen moves (S23); then the std's lines move as boil and parboil gain their water, so the TYP039 that points at mix in std/prelude.ozen moves (D12); then the std's lines move as boilFromCold joins it, so the TYP039 that points at mix in std/prelude.ozen moves (D12); then the std's lines move as deepFry gains separates, so the TYP039 that points at mix in std/prelude.ozen moves (D12); then the std's lines move as cookRice gains absorbs, so the TYP039 that points at mix in std/prelude.ozen moves (D13); then the std's lines move as its produce writes size, so the TYP039 that points at mix in std/prelude.ozen moves (D15)
- Changed output: tests/golden/people/unpicked-checked.ozen | * | the input simmers the rice of side and buys CookedRice: a raw rice plated only where no diner picks it would be SAF001 without the options and not with them, which G-CORE-PROPS refuses (S24); the critical paths and a position move
- Changed output: tests/golden/safety/raw-rice-potato.ozen | * | new golden: raw rice, a raw potato and raw bean sprouts served, and a raw potato in a salad, are SAF001, and a washed carrot and a cabbage are not (S24); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/safety/beef-potato.ozen | * | new golden: beef seared and a parboiled potato are lightly cooked, raw beef and a raw potato SAF001 (S110); then SAF006 (lightlyCooked) replaces SAF005 (lightlyCookedEgg), which is retired (S29, S38); then the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/modules/import-shadows-axis | * | the std writes minDoneness by D9 (done for Rice), so the raw rice the recipe ends with is SAF001 and the bundle is refused (S24)
- Changed output: tests/golden/actiondef/effect-parameter-value.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/actiondef/ingredient-param.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the codemod writes unended where the input named unusedValue, which is retired (S37, S39); LIN006, an error, replaces LIN005 where it was shown (S32)
- Changed output: tests/golden/actiondef/source-takes.ozen --entry gohan | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/actiondef/source-uses.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/actiondef/takes-call.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/actiondef/takes-missing-variant.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/actiondef/takes-not-needed.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/actiondef/takes-parameter.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/actiondef/takes-range.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/actiondef/takes-zero.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/actiondef/time-name.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/actiondef/unattended-action.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/actiondef/unattended-takes.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/actiondef/unattended-uses.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/actiondef/unattended-variant.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/api/local-not-listed.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the registry gains LIN006 (S88); then the registry gains ASM011 (S88); then the registry gains SCH013 (S88); then the registry gains TYP040 (S88); then the registry gains SAF007 (S88); then boil and parboil take water: Water<temp: boiling> and separate it (D12, S58, S61); then the std gains boilFromCold, which takes water at any temperature and separates it (D12, S62); then deepFry separates its oil (D12, S63); then cookRice takes water: Water, which the rice absorbs (D13, S65); then wash and peel give surface lacks soil (D14, S70); then the std's Onion, Carrot, Potato, Cabbage, Tomato, Cucumber, Strawberry and Banana write a provisional size, the longest dimension of the whole food (D15, S81); then the std's ingredients no longer write the supertrait RawEdible, which is removed syntax and follows minDoneness (S85)
- Changed output: tests/golden/api/types-json.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/argcheck/builtin-forms.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/args/mass-for-length.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/bounds/soak-default.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/cleanup/food-wash-not-dishwasher.ozen --kitchen home --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/cleanup/store-to-fridge.ozen --kitchen home --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/composite/convert-several.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/composite/effect-each-axis.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/composite/part-exact.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/composite/part-forms.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/config/kitchen-reserved-name.ozen -k plate | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/config/level-flag-order-allow.ozen --deny TYP --allow vagueAmount | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/config/level-flag-order-deny.ozen --allow vagueAmount --deny TYP | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/config/level-flag-order-json.ozen --deny TYP --allow vagueAmount | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/config/level.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/config/lists-json.ozen --options today --deny unended | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the codemod writes unended where the input named unusedValue, which is retired (S37, S39); LIN006, an error, replaces LIN005 where it was shown (S32)
- Changed output: tests/golden/config/options-bad-field.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/config/options-bad-value.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/config/options-decl.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/config/options-kitchen-same-name.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/config/options-no-bind.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/config/options-recipe-people.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/config/options-sort-names.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the codemod writes unended where the input named unusedValue, which is retired (S37, S39); LIN006, an error, replaces LIN005 where it was shown (S32)
- Changed output: tests/golden/config/options-sort-scalars.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the codemod writes unended where the input named unusedValue, which is retired (S37, S39); LIN006, an error, replaces LIN005 where it was shown (S32)
- Changed output: tests/golden/config/severity-conflict.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the codemod writes unended where the input named leftoverPart, which is retired (S37, S39); LIN006, an error, with the part's type replaces LIN003 where it was shown (S33)
- Changed output: tests/golden/config/severity-flag-json.ozen --options today --warn vagueAmount | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/config/severity-same-list.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the codemod writes unended where the input named leftoverPart, which is retired (S37, S39); LIN006, an error, with the part's type replaces LIN003 where it was shown (S33)
- Changed output: tests/golden/config/typed-options-cooks-zero.ozen --entry gohan --options today -c 0 | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/config/typed-options-servings.ozen --entry gohan --options today -s 5 | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/control/if-else.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/control/kitchen-local-name.ozen --entry gohan | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/control/repeat-zero-body.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/control/skip-in-made.ozen --entry top | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/control/untaken-annotation.ozen --entry main | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/control/untaken-argument-name.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/control/untaken-arity.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/control/untaken-default-argument.ozen --entry main | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/control/untaken-dimension.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/control/untaken-refused.ozen --entry main | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/control/untaken-sort.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/control/untaken-undefined.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/decl/recipe.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then LIN006 (unended), an error, replaces LIN005 (unusedValue), which is retired, so the result and the exit status move to an error (S32, S38)
- Changed output: tests/golden/defs/check-no-code.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/defs/fields-false.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/defs/hands-builtin.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/defs/name-param-requirement-forms.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/defs/uses-args-inherited.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/diag/annotation-scope.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then LIN006 (unended), an error, replaces LIN005 (unusedValue), which is retired, so the result and the exit status move to an error (S32, S38); then the codemod writes unended where the input named leftoverPart, which is retired (S37, S39); LIN006, an error, with the part's type replaces LIN003 where it was shown (S33)
- Changed output: tests/golden/diag/expect-suppresses.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the codemod writes unended where the input named leftoverPart, which is retired (S37, S39); LIN006, an error, with the part's type replaces LIN003 where it was shown (S33)
- Changed output: tests/golden/diag/expect-unfulfilled.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the codemod writes unended where the input named leftoverPart, which is retired (S37, S39); LIN006, an error, with the part's type replaces LIN003 where it was shown (S33)
- Changed output: tests/golden/diag/nested-annotations.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then LIN006 (unended), an error, replaces LIN005 (unusedValue), which is retired, so the result and the exit status move to an error (S32, S38); then the codemod writes unended where the input named leftoverPart, which is retired (S37, S39); LIN006, an error, with the part's type replaces LIN003 where it was shown (S33)
- Changed output: tests/golden/diag/precedence.ozen --deny unended | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then LIN006 (unended), an error, replaces LIN005 (unusedValue), which is retired, so the result and the exit status move to an error (S32, S38); then the codemod writes unended where the input named leftoverPart, which is retired (S37, S39); LIN006, an error, with the part's type replaces LIN003 where it was shown (S33)
- Changed output: tests/golden/diag/select-by-name-prefix-group.ozen --warn LIN --deny strict | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/diag/severity-override.ozen --deny unended --allow vagueAmount | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then LIN006 (unended), an error, replaces LIN005 (unusedValue), which is retired, so the result and the exit status move to an error (S32, S38); then the codemod writes unended where the input named leftoverPart, which is retired (S37, S39); LIN006, an error, with the part's type replaces LIN003 where it was shown (S33)
- Changed output: tests/golden/dim/strict-group-extended.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the codemod writes unended where the input named leftoverPart, which is retired (S37, S39); LIN006, an error, with the part's type replaces LIN003 where it was shown (S33)
- Changed output: tests/golden/egg/ne-set.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/estimates/json-off.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/estimates/json-unused.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/estimates/options-field-type.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/estimates/options-flag-wins.ozen --options other | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/estimates/options-flag-wins.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/estimates/options-off.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/estimates/sarif.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/ir/servings-changes-ir.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/levels/check-stops.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/levels/level-1-human-only.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/levels/options-names.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the codemod writes unended where the input named unusedValue, which is retired (S37, S39); LIN006, an error, replaces LIN005 where it was shown (S32); then the codemod writes unended where the input named leftoverPart, which is retired (S37, S39); LIN006, an error, with the part's type replaces LIN003 where it was shown (S33)
- Changed output: tests/golden/levels/provisional-assumed.ozen --entry gohan | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/limits/internal-actionParams-exact.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/limits/internal-actionParams-over.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/limits/internal-actionVariants-exact.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/limits/internal-actionVariants-over.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/limits/internal-aliasDepth-exact.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/limits/internal-dimensions-exact.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/limits/internal-dimensions-over.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/limits/internal-recipeParams-exact.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/limits/internal-recipeParams-over.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/limits/internal-unitDepth-exact.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/limits/internal-unitDepth-over.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/limits/steps-exact.ozen --max-steps 47 | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/linear/bound-list-edges.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then LIN006 (unended), an error, replaces LIN005 (unusedValue), which is retired, so the result and the exit status move to an error (S32, S38); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/linear/bound-list.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/linear/double-use.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/linear/exact-amount.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/linear/leftover-part.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then LIN006 (unended), an error, with the part's type replaces LIN003 (leftoverPart), an info with its amount, which is retired, so the result and the exit status move to an error (S33, S38)
- Changed output: tests/golden/linear/store-discard-silent.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/linear/unused-allow.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the codemod writes unended where the input named unusedValue, which is retired (S37, S39); LIN006, an error, replaces LIN005 where it was shown (S32)
- Changed output: tests/golden/linear/unused-in-make-only.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/linear/unused-ingredient.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then LIN006 (unended), an error, replaces LIN005 (unusedValue), which is retired, so the result and the exit status move to an error (S32, S38)
- Changed output: tests/golden/linear/unused-non-food.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/linear/unused-part.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then LIN006 (unended), an error, with the part's type replaces LIN003 (leftoverPart), an info with its amount, which is retired, so the result and the exit status move to an error (S33, S38)
- Changed output: tests/golden/linear/unused-store-discard.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/menus/output-type-checked.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/mix/amount-sum.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/modules/ambiguous-unused-ok | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/modules/forward-reference.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/modules/import-shadows-axis --entry gohan | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/modules/prelude-implicit.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/modules/qualified-unit-unknown.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/modules/qualified-unit.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/names/let-rebind.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/people/allergy-choice.ozen --entry lunch --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/people/allergy-unmatched.ozen --entry lunch --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/people/choice-index-per-dish.ozen --entry lunch --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/people/choice-json.ozen --entry lunch --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/people/choice-use.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/people/choose-buy-amount.ozen --entry lunch --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/people/choose-servings.ozen --entry lunch --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/people/choose-zero.ozen --entry lunch --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/people/count-recipe.ozen --entry gohan --kitchen home | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/people/diner-without-picks.ozen --entry lunch --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/people/even-split-servings.ozen --entry lunch | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/people/make-for-the-diners.ozen --entry lunch --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/people/member-after-an-error.ozen --entry bowl | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/people/picks-buy.ozen --entry lunch --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/people/picks-make.ozen --entry lunch --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/people/picks-two.ozen --entry lunch --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/people/plate-default-vessel.ozen --entry dinner | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/people/plated-twice.ozen --entry lunch | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/people/recipe-entry.ozen --entry plainRice --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/people/servings-equal-to-people.ozen --entry lunch --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/people/unpicked-checked-options.ozen --options two | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then LIN006 (unended), an error, replaces LIN005 (unusedValue), which is retired, so the result and the exit status move to an error (S32, S38)
- Changed output: tests/golden/people/vessels-for-the-diners.ozen --entry lunch --options today --kitchen home | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/pipe/ast-rules.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/pipe/ast.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/record/continuation-ast.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/record/continuation-menu.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/record/continuation-one-line.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/record/continuation.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/record/cue-added-steps.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/record/servings-missing.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/removed/axis-prep.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/removed/conversion.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/result/label-kept.ozen --entry dinner | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/person-attributes.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/sched/priority-longest-path.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/sched/property-defaults.ozen --entry dinner --kitchen home --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/sched/property-override.ozen --entry dinner --kitchen home --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/sched/range-duration-upper.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/silent/choose-plate.ozen --entry lunch --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/silent/default-dim.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/silent/duration-name.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/silent/level-diners.ozen --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/silent/levels-unknown.ozen --allow QQQ | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the codemod writes unended where the input named unusedValue, which is retired (S37, S39); LIN006, an error, replaces LIN005 where it was shown (S32)
- Changed output: tests/golden/silent/menu-no-serve.ozen --entry dinner | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/silent/part-over.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/silent/picks-undefined.ozen --entry lunch --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/silent/picks-unmatched.ozen --entry lunch --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/silent/servings-mismatch.ozen --entry lunch --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/silent/takes-undefined.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/stages/definitions-first | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/stages/definitions-first --entry gohan | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/stages/entry-only.ozen --entry gohan | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/stages/made-lints-entry.ozen --entry dinner | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then LIN006 (unended), an error, replaces LIN005 (unusedValue), which is retired, so the result and the exit status move to an error (S32, S38)
- Changed output: tests/golden/stages/made-lints-no-entry.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then LIN006 (unended), an error, replaces LIN005 (unusedValue), which is retired, so the result and the exit status move to an error (S32, S38)
- Changed output: tests/golden/stages/no-entry-all.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/state/cooked-rice-alias.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move; then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/state/lacks-effect.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/state/prep-set-args.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/syntax/annotation-target.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/typeargs/compare-range.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/typeargs/compare-time.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/typeargs/requirement-args.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/vessels/missing-own-vessel.ozen --entry don | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/vessels/missing-vessel-of-an-alternative.ozen --entry dinner | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/vessels/missing-vessel-of-the-second-dish.ozen --entry dinner | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: tests/golden/wash/compat-rules.ozen --kitchen home --options today | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/wash/drain-twice.ozen | * | the std writes minDoneness by D9 (done for Rice and BeanSprouts, par for Potato), so a raw rice, potato or bean sprouts, or a food converted from one, served or ending a recipe is SAF001 (S24)
- Changed output: samples/T1 --kitchen home --entry buriDinner | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: samples/T2 --kitchen home --options family --entry dinner | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then SAF006 (lightlyCooked) replaces SAF005 (lightlyCookedEgg), which is retired (S29, S38); then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/T2 --kitchen home --options mixedUp --entry dinner | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then SAF006 (lightlyCooked) replaces SAF005 (lightlyCookedEgg), which is retired (S29, S38); then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/T3a --kitchen noCooker --entry curryRice | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/T3a --kitchen noCooker --entry dinner | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/T3b --kitchen withDishwasher --cleanup afterMeal --entry dinner | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/T3b --kitchen withDishwasher --entry curryRice --cleanup afterMeal | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/T3b --kitchen withDishwasher --entry dinner --cleanup afterMeal | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/T4 --kitchen home --entry karubiDon | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/curryRice --kitchen home --cooks 2 --entry curryRice | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/curryRice --kitchen home --entry curryRice | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/menuB --kitchen home --cooks 2 --entry curryRice | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/menuB --kitchen home --entry curryRice | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/menuC --kitchen home --cooks 2 --entry dinner | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/menuC --kitchen home --entry dinner | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/menuD --kitchen home --entry dinner | * | RawEdible follows minDoneness: the onion, carrot, dashi, sugar and other foods whose minDoneness is raw are RawEdible, so the rules afterSoiled and afterSmelly rinse or wash before them and the schedule moves (S25); then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70); then a food leaves the dirt soil only while its surface has soil, so a peeled or washed carrot or potato leaves none, and the schedule loses the rinse or wash that followed it (D14, S74)
- Changed output: samples/menuD --kitchen home --options family --entry dinner | * | RawEdible follows minDoneness: the onion, carrot, dashi, sugar and other foods whose minDoneness is raw are RawEdible, so the rules afterSoiled and afterSmelly rinse or wash before them and the schedule moves (S25); then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70); then a food leaves the dirt soil only while its surface has soil, so a peeled or washed carrot or potato leaves none, and the schedule loses the rinse or wash that followed it (D14, S74)
- Changed output: tests/golden/actiondef/list-param.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/api/schedule-diags-json.ozen --kitchen home --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/argcheck/list-for-food.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/bounds/amount-per-serving-zero.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/bounds/amount-positive.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/bounds/amount-range-negative.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/bounds/servings-flag-invalid-amounts.ozen -s 0 | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/bounds/servings-invalid-amounts.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/bundle/dep-partial | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/bundle/header-license-from | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/bundle/import-pruned | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/bundle/import-two-versions | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/bundle/local-closed | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/bundle/local-import-rejected.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/bundle/order-by-name | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/bundle/phrases-included | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/bundle/same-name | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/composite/assembly-order.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/composite/bound-equals-list.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/composite/coarser-once.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move; the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/composite/contains-leaves.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/composite/convert-allergens-each.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/composite/display.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/composite/effect-lost-mixture.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/composite/effect-none-declared.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/composite/effect-partial.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/composite/effect-raise.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/composite/empty-and-until.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/composite/leaf-without-axis-below.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/composite/leaf-without-axis-outputs.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/composite/leaf-without-axis.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/composite/list-as-whole.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move; the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/composite/reach-whip.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/composite/traits.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/composite/undefined-leaf.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/config/severity-order.ozen --options today --deny unended --deny vagueAmount | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod writes unended where the input named unusedValue, which is retired (S37, S39); LIN006, an error, replaces LIN005 where it was shown (S32); then the codemod writes unended where the input named leftoverPart, which is retired, and the options deny deprecated where they denied unended, since one list cannot allow and deny the same name: the CLI over the options, the annotations over both, and the options alone stay tested (S37, S39); LIN006 with the type replaces LIN003 (S33)
- Changed output: tests/golden/deepfry/after-simmer.ozen --kitchen home --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/defs/annotation-args.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/defs/annotation-targets.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod writes unended where the input named unusedValue, which is retired (S37, S39); LIN006, an error, replaces LIN005 where it was shown (S32)
- Changed output: tests/golden/defs/kind-follow-unit.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/defs/kind-follow-vessel.ozen --kitchen home | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/defs/kind-untyped-line.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/defs/meta-ignored-schedule.ozen --kitchen home --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/dim/count-unit-weight.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/dim/density-convert.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/dim/density-missing.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/dim/rational-quarter.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/egg/list-alt-mixed.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/egg/list-fail.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/egg/list-ok.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/egg/list-trait-fail.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/estimates/data-reversed.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/estimates/line-sorted.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/estimates/line-unsourced.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/estimates/liquid-all-liquid.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/estimates/liquid-contains.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/estimates/liquid-dry.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/estimates/liquid-equal.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/estimates/liquid-maybe-deny.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/estimates/liquid-maybe.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/estimates/liquid-off.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/estimates/liquid-order.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/estimates/liquid-soup-bowl.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/estimates/liquid-soup.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/estimates/liquid-substituted.ozen --kitchen home | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/estimates/liquid-unknown.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/estimates/order-deny-category.ozen --deny EST | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/estimates/order-deny-flag.ozen --deny unevenAddition | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/estimates/order-deny-options.ozen --options careful | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/estimates/order-deny.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/estimates/order-direct.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/estimates/order-leaves.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/estimates/order-medium.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/estimates/order-no-doneness.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/estimates/order-no-hardness.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/estimates/order-no-heat.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/estimates/order-off.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/estimates/order-soft-medium.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/estimates/schedule-kept.ozen --entry dinner --kitchen home --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/estimates/schedule-lowered-wash.ozen --kitchen home --options today --warn washInserted | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/estimates/schedule-lowered.ozen --entry dinner --kitchen home --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/estimates/section-inline.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/estimates/until-mixture-hull.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/estimates/until-nested.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/kitchen/default-places.ozen --kitchen tiny | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70); then a food leaves the dirt soil only while its surface has soil, so a peeled or washed carrot or potato leaves none, and the schedule loses the rinse or wash that followed it (D14, S74)
- Changed output: tests/golden/levels/options-file-names --options extra.ozen main.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/levels/options-unknown-name.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/levels/options-unknown-name.ozen --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/limits/internal-combineItems-exact.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/limits/internal-combineItems-over.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/limits/steps-unknown-time.ozen --entry dinner --kitchen home --options today --max-steps 100 | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/linear/unused-expr.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then LIN006 (unended), an error, replaces LIN005 (unusedValue), which is retired, so the result and the exit status move to an error (S32, S38)
- Changed output: tests/golden/linear/unused-if.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then LIN006 (unended), an error, replaces LIN005 (unusedValue), which is retired, so the result and the exit status move to an error (S32, S38); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/menus/output-contains.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/menus/output-properties.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/mix/contents-shown.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/mix/new-value.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/modules/options-names | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/modules/options-names --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/modules/qualified-call.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/quantity/fixed-amount.ozen -s 2 | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/amount-missing.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/category-allow-annotation.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/category-allow-record.ozen --allow REC | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/category-allow-warn.ozen --warn REC | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/category-allow.ozen --allow REC | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/coverage-json.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/coverage-shared.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/coverage.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/header-annotation-order.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/mark-problems | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/marks-off-record.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/marks-off.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/origin-amount.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/origin-ingredient.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/origin-mixture.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/position-missing.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/position-range.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/position-several.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/sum-two-units.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/supplied-amount-range.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/supplied-amount-unstated.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/supplied-bad-kind.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/supplied-no-reason.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/supplied-position.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/supplied-split-alone.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/supplied-twice.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/supplied-wrong-target.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/switch-off-bare.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/switch-off-marked.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/unstated-name.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/unstated-unused.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then LIN006 (unended), an error, replaces LIN005 (unusedValue), which is retired, so the result and the exit status move to an error (S32, S38)
- Changed output: tests/golden/record/vague-amount-quiet.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/record/vague-amount-strict.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/result/checked-in-make.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/safety/allergen-two.ozen --options both | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/safety/raw-edible-derived.ozen --kitchen home --options today | * | new golden: soil on the board is washed before an onion, whose minDoneness is raw, and rinsed before rice, whose minDoneness is done (S25); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/samepot/held.ozen --kitchen home --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/sched/hardness-order-warn.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/improvement.ozen --kitchen home --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/sched/prefer-fewer-tools.ozen --kitchen home --options today | * | RawEdible follows minDoneness: the onion, carrot, dashi, sugar and other foods whose minDoneness is raw are RawEdible, so the rules afterSoiled and afterSmelly rinse or wash before them and the schedule moves (S25); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/prefer-fewer-washes.ozen --kitchen home --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/prefer-less-waiting.ozen --kitchen home --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/prefer-pace-then-tools.ozen --kitchen home --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/sched/prefer-steady-pace.ozen --kitchen home --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/prefer-tools-then-pace.ozen --kitchen home --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/sched/unknown-time-certain.ozen --entry dinner --kitchen home | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/sched/unknown-time-expect.ozen --entry dinner --kitchen home --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/sched/unknown-time-far.ozen --entry dinner --kitchen home --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/sched/unknown-time-far.ozen --entry dinner --kitchen home --options today --deny washInserted | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/sched/unknown-time-long.ozen --entry dinner --kitchen home --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/sched/unknown-time-possible.ozen --entry dinner --kitchen home --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/sched/unknown-time-possible.ozen --entry dinner --kitchen home --options today --deny washInserted | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/serve/use-within-bad-arg.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/serve/use-within-expr.ozen --entry bananaCream --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/serve/use-within-kakiage.ozen --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/serve/use-within-missed-json.ozen --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/serve/use-within-missed-no-delay.ozen --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/serve/use-within-missed.ozen --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/serve/use-within-no-consumer.ozen --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/serve/use-within-on-alias.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/silent/mixture-effects.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/silent/std-replaced.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/stages/make-entry-only.ozen --entry dinner | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/stages/make-once.ozen --entry dinner | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/syntax/omit-parens.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/until/food-first-below.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/until/water-first.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/vessels/soup-flat-plate.ozen | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26); then the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/wash/reason.ozen --kitchen home --options today | * | RawEdible follows minDoneness: a food whose minDoneness is raw is RawEdible, so a mixture of such foods prints with RawEdible and a task on one targets RawEdible (S25, S26)
- Changed output: tests/golden/egg/allow-par.ozen | * | SAF006 (lightlyCooked) replaces SAF005 (lightlyCookedEgg), which is retired, and the codemod writes @allow(lightlyCooked) in the input (S29, S38, S39)
- Changed output: tests/golden/egg/mixture-chicken-par.ozen | * | SAF006 (lightlyCooked) replaces SAF005 (lightlyCookedEgg), which is retired (S29, S38)
- Changed output: tests/golden/egg/mixture-par.ozen | * | SAF006 (lightlyCooked) replaces SAF005 (lightlyCookedEgg), which is retired (S29, S38)
- Changed output: tests/golden/egg/parboil-par.ozen | * | SAF006 (lightlyCooked) replaces SAF005 (lightlyCookedEgg), which is retired (S29, S38); then the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/egg/served-par.ozen | * | SAF006 (lightlyCooked) replaces SAF005 (lightlyCookedEgg), which is retired (S29, S38)
- Changed output: tests/golden/estimates/until-stage-value.ozen | * | SAF006 (lightlyCooked) replaces SAF005 (lightlyCookedEgg), which is retired (S29, S38)
- Changed output: tests/golden/safety/lightly-cooked.ozen | * | new golden: a parboiled egg is SAF006, a raw egg and a parboiled chicken are SAF001, and a parboiled scallop and a raw oyster whose minDoneness is raw and beef fried to done give nothing (S29-S31, S107); then the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/until/attended.ozen --options today | * | SAF006 (lightlyCooked) replaces SAF005 (lightlyCookedEgg), which is retired (S29, S38)
- Changed output: tests/golden/until/composite-until.ozen | * | SAF006 (lightlyCooked) replaces SAF005 (lightlyCookedEgg), which is retired (S29, S38)
- Changed output: tests/golden/until/food-data-later.ozen | * | SAF006 (lightlyCooked) replaces SAF005 (lightlyCookedEgg), which is retired (S29, S38)
- Changed output: tests/golden/until/json-until.ozen | * | SAF006 (lightlyCooked) replaces SAF005 (lightlyCookedEgg), which is retired (S29, S38)
- Changed output: tests/golden/until/list-time-and-until.ozen | * | SAF006 (lightlyCooked) replaces SAF005 (lightlyCookedEgg), which is retired (S29, S38)
- Changed output: tests/golden/until/list-time.ozen | * | SAF006 (lightlyCooked) replaces SAF005 (lightlyCookedEgg), which is retired (S29, S38)
- Changed output: tests/golden/until/nested-list.ozen | * | SAF006 (lightlyCooked) replaces SAF005 (lightlyCookedEgg), which is retired (S29, S38)
- Changed output: tests/golden/until/pipe.ozen | * | SAF006 (lightlyCooked) replaces SAF005 (lightlyCookedEgg), which is retired (S29, S38)
- Changed output: tests/golden/until/schedule-range.ozen | * | SAF006 (lightlyCooked) replaces SAF005 (lightlyCookedEgg), which is retired (S29, S38)
- Changed output: tests/golden/until/simmer-par.ozen | * | SAF006 (lightlyCooked) replaces SAF005 (lightlyCookedEgg), which is retired (S29, S38)
- Changed output: tests/golden/until/syntax-ast.ozen | * | SAF006 (lightlyCooked) replaces SAF005 (lightlyCookedEgg), which is retired (S29, S38)
- Changed output: tests/golden/until/time-and-until.ozen | * | SAF006 (lightlyCooked) replaces SAF005 (lightlyCookedEgg), which is retired (S29, S38)
- Changed output: tests/golden/until/time-from-data.ozen | * | SAF006 (lightlyCooked) replaces SAF005 (lightlyCookedEgg), which is retired (S29, S38)
- Changed output: samples/T1 | * | the codemod's discard rewrite discards the head and the skin of the buri, which were leftover parts (LIN003), before they become the error LIN006 (D7, S40); the schedule gains the discard steps
- Changed output: samples/T1/buriDinner.ozen | * | the codemod's discard rewrite discards the head and the skin of the buri, which were leftover parts (LIN003), before they become the error LIN006 (D7, S40); the schedule gains the discard steps
- Changed output: tests/golden/args/range-reversed-amount.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/args/range-reversed-size.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/args/range-reversed-units.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/composite/convert-list.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/composite/effect-lost-forms.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move; then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/composite/trait-as-type.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/control/condition-on-an-error.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/control/condition-on-an-unknown-name.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/control/if-definition.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/control/kitchen-local-name.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/control/kitchen-no-entry.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/control/kitchen-no-entry.ozen --kitchen home | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/control/kitchen-unwritten-field.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/control/kitchen-unwritten-field.ozen --kitchen home | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the schedule compares the frying pan's capacity of 250 g with the 600 g of pork it fries: SCH013 (S46, S50)
- Changed output: tests/golden/control/kitchen-written-field.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/control/kitchen-written-field.ozen --entry main --kitchen home | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/control/repeat-count.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/control/repeat-pieces.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/control/servings-unknown-condition.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/control/servings-zero-condition.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/control/servings-zero-condition.ozen -s 0 | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/control/skip-make-after.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/control/skip-make-after.ozen --entry main | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/control/untaken-checks.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/control/untaken-refused.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/deepfry/after-simmer.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/deepfry/burner.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/deepfry/burner.ozen --kitchen home --options today | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/deepfry/oil-consumed.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/deepfry/same-temp.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/deepfry/same-temp.ozen --kitchen home --options today | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/diag/select-by-name-prefix-group.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/diag/unknown-diagnostic.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/dim/any-amount-strict.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/dim/any-amount-warn.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/dim/cup-jp.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/dim/cup-us.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/dim/deny-strict-annotation.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/dim/pinch-strict-ok.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/dim/unknown-unit.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/estimates/builtins-other.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/eval/runtime-value-in-if.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/ir/group-display-only.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/ir/text-dump-format.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/levels/assumptions-as-info.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/levels/assumptions-as-info.ozen --entry stew | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/levels/critical-path.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/levels/level-1-human-only.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/limits/internal-allergens-twice.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/menus/split-pass.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/modules/ambiguous-on-use | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/modules/ambiguous-on-use/main.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/names/axis-param-names.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/names/ingredient-type-omitted.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/names/method-call-chain.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/names/method-call.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/names/not-callable-ingredient.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/packages/dep-diag-suppressed | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/packages/dep-diag-suppressed/soup.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/packages/dep-saf-shown | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/packages/dep-saf-shown/soup.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/packages/deprecated-warning.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/packages/requires-ok | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/packages/requires-ok/soup.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/pan/backward-preheat.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/pan/backward-preheat.ozen --kitchen home --options today | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/pan/higher-heat.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/pan/higher-heat.ozen --kitchen home --options today | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/pan/lower-heat.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/pan/lower-heat.ozen --kitchen home --options today | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/pan/preheat-burner-two.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/pan/preheat-burner-two.ozen --kitchen home --options today | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/pan/preheat-burner.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/pan/preheat-burner.ozen --kitchen home --options today | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/pan/same-heat.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/pan/same-heat.ozen --kitchen home --options today | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/pan/unattended.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/pan/unattended.ozen --kitchen home --options today | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/parts/inherit-trait.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/parts/part-on-partless.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/quantity/ingredient-dimension-ok.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/quantity/undetermined-amount.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/quantity/undetermined-size.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/record/default-ranged.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/record/origin-step.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/record/position-nested-blocks.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/record/schedule-menu.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/record/schedule-menu.ozen --entry dinner | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/record/unstated-place-off.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/record/unstated-place.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/samepot/held.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/sched/backward-serve-at.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/sched/backward-serve-at.ozen --options today | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/sched/forward.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/sched/forward.ozen --options today | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/sched/heat-model.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/heat-thickness-by-cut.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/improvement.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/sched/oven-range-one-unit.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/sched/oven-range-one-unit.ozen --kitchen home --options today | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/person-attributes.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/sched/prefer-fewer-tools.ozen | * | the input ends its values in a bound list that is the recipe's result, in place of the codemod's discards, which would move the schedule this golden compares (D7, S40)
- Changed output: tests/golden/sched/prefer-fewer-washes.ozen | * | the input ends its values in a bound list that is the recipe's result, in place of the codemod's discards, which would move the schedule this golden compares (D7, S40)
- Changed output: tests/golden/sched/prefer-less-waiting.ozen | * | the input ends its values in a bound list that is the recipe's result, in place of the codemod's discards, which would move the schedule this golden compares (D7, S40)
- Changed output: tests/golden/sched/prefer-pace-then-tools.ozen | * | the input ends its values in a bound list that is the recipe's result, in place of the codemod's discards, which would move the schedule this golden compares (D7, S40)
- Changed output: tests/golden/sched/prefer-steady-pace.ozen | * | the input ends its values in a bound list that is the recipe's result, in place of the codemod's discards, which would move the schedule this golden compares (D7, S40)
- Changed output: tests/golden/sched/prefer-tools-then-pace.ozen | * | the input ends its values in a bound list that is the recipe's result, in place of the codemod's discards, which would move the schedule this golden compares (D7, S40)
- Changed output: tests/golden/sched/priority-longest-path.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/sched/shared-cutting.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/sched/shared-cutting.ozen --entry dinner --options today | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/sched/store-discard-in-schedule.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/sched/store-discard-in-schedule.ozen --options today | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/sched/tie-node-order.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/sched/tie-node-order.ozen --options today | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/sched/unattended-frees-hands.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/sched/unattended-frees-hands.ozen --options today | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/silent/if-enum.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/silent/repeat-kitchen-typo.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/silent/repeat-kitchen-typo.ozen --kitchen home | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/stages/make-no-result-food.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/stages/make-no-result-value.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/stages/make-no-result.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/state/axes-reached.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/state/coated-twice.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/state/identity-effects.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/state/lacks-requirement.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/state/level-compare.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/state/level-effect-lower.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/state/ordered-ge.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/state/temp-initial.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/state/user-axis.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/std/package | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/std/package/main.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/std/prelude-contents.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/typeargs/coated-food.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/typeargs/compare-enum.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/typeargs/effect-compare.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/typeargs/named-positional.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/typeargs/partly.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/typeargs/same-text.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/typeargs/value-arg-count.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/typeargs/value-arg-definition.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/until/level-axis.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/wash/dirt-from-leaves.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/wash/dirt-from-leaves.ozen --kitchen home --options today | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/wash/same-food-same-state.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/wash/same-food-same-state.ozen --kitchen home --options today | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/wash/uses-sink-hands.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/wash/uses-sink-hands.ozen --kitchen home --options today | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/wash/wait-or-wash.ozen | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/wash/wait-or-wash.ozen --kitchen home --options today | * | the codemod's discard rewrite ends the values its expected output reported as LIN005 or LIN003, before they become the error LIN006 (D7, S40); the discard steps, positions and times move
- Changed output: tests/golden/api/sarif-mapping.ozen --entry onionSalad | * | the input discards the salt its SARIF output reported as LIN005, by hand since the codemod reads only text outputs, before it becomes the error LIN006 (D7, S40); positions move
- Changed output: tests/golden/actiondef/no-typevar.ozen | * | the codemod writes unended where the input named unusedValue, which is retired (S37, S39); LIN006, an error, replaces LIN005 where it was shown (S32)
- Changed output: tests/golden/actiondef/out-tuple-part.ozen | * | the codemod writes unended where the input named unusedValue, which is retired (S37, S39); LIN006, an error, replaces LIN005 where it was shown (S32)
- Changed output: tests/golden/actiondef/signature-until.ozen | * | LIN006 (unended), an error, replaces LIN005 (unusedValue), which is retired, so the result and the exit status move to an error (S32, S38)
- Changed output: tests/golden/bundle/annotation-scope.ozen | * | LIN006 (unended), an error, replaces LIN005 (unusedValue), which is retired, so the result and the exit status move to an error (S32, S38); then the codemod writes unended where the input named leftoverPart, which is retired (S37, S39); LIN006, an error, with the part's type replaces LIN003 where it was shown (S33)
- Changed output: tests/golden/config/options-sort-lists.ozen | * | the codemod writes unended where the input named unusedValue, which is retired (S37, S39); LIN006, an error, replaces LIN005 where it was shown (S32)
- Changed output: tests/golden/config/options-sort-names.ozen | * | the codemod writes unended where the input named unusedValue, which is retired (S37, S39); LIN006, an error, replaces LIN005 where it was shown (S32)
- Changed output: tests/golden/config/options-sort-scalars.ozen | * | the codemod writes unended where the input named unusedValue, which is retired (S37, S39); LIN006, an error, replaces LIN005 where it was shown (S32)
- Changed output: tests/golden/config/severity-order.ozen | * | the codemod writes unended where the input named unusedValue, which is retired (S37, S39); LIN006, an error, replaces LIN005 where it was shown (S32); then the codemod writes unended where the input named leftoverPart, which is retired, and the options deny deprecated where they denied unended, since one list cannot allow and deny the same name: the CLI over the options, the annotations over both, and the options alone stay tested (S37, S39); LIN006 with the type replaces LIN003 (S33)
- Changed output: tests/golden/control/untaken-annotation.ozen | * | the codemod writes unended where the input named unusedValue, which is retired (S37, S39); LIN006, an error, replaces LIN005 where it was shown (S32)
- Changed output: tests/golden/defs/annotation-forms.ozen | * | the codemod writes unended where the input named unusedValue, which is retired (S37, S39); LIN006, an error, replaces LIN005 where it was shown (S32); then the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move; the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/defs/annotation-info.ozen | * | the codemod writes unended where the input named unusedValue, which is retired (S37, S39); LIN006, an error, replaces LIN005 where it was shown (S32); then the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/defs/kind-food-type.ozen | * | the codemod writes unended where the input named unusedValue, which is retired (S37, S39); LIN006, an error, replaces LIN005 where it was shown (S32)
- Changed output: tests/golden/estimates/definitions-section.ozen | * | LIN006 (unended), an error, replaces LIN005 (unusedValue), which is retired, so the result and the exit status move to an error (S32, S38)
- Changed output: tests/golden/levels/options-names.ozen | * | the codemod writes unended where the input named unusedValue, which is retired (S37, S39); LIN006, an error, replaces LIN005 where it was shown (S32); then the codemod writes unended where the input named leftoverPart, which is retired (S37, S39); LIN006, an error, with the part's type replaces LIN003 where it was shown (S33)
- Changed output: tests/golden/levels/retired-names.ozen --allow unusedValue --warn leftoverPart --deny lightlyCookedEgg | * | new golden: the names of retired codes in the options and an annotation are NAM017; unusedValue is retired here (S39); then leftoverPart is retired, so its name is NAM017 too (S39); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/levels/retired-names.ozen --options today | * | new golden: the names of retired codes in the options and an annotation are NAM017; unusedValue is retired here (S39); then leftoverPart is retired, so its name is NAM017 too (S39); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/levels/unended-name.ozen --allow unended | * | new golden: the name unended is taken by --deny, --allow, --warn and the annotations; allow hides LIN006 and warn lowers it to a warning (S37); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/levels/unended-name.ozen --deny unended | * | new golden: the name unended is taken by --deny, --allow, --warn and the annotations; allow hides LIN006 and warn lowers it to a warning (S37); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/levels/unended-name.ozen --warn unended | * | new golden: the name unended is taken by --deny, --allow, --warn and the annotations; allow hides LIN006 and warn lowers it to a warning (S37); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/levels/unended-name.ozen | * | new golden: the name unended is taken by --deny, --allow, --warn and the annotations; allow hides LIN006 and warn lowers it to a warning (S37); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/linear/bound-list-ended.ozen | * | new golden: an element of a bound list that a discard, a store or a step has already ended is LIN001 (S109)
- Changed output: tests/golden/linear/unended-ingredient.ozen | * | new golden: an ingredient never used is LIN006 at its line of ingredients (S106)
- Changed output: tests/golden/linear/unended-value.ozen --entry dinner | * | new golden: a value of a recipe and of a menu that nothing ends is LIN006 (unended), an error, with its name and type (S32, S36); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/linear/unused-alias.ozen | * | LIN006 (unended), an error, replaces LIN005 (unusedValue), which is retired, so the result and the exit status move to an error (S32, S38); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/linear/unused-in-make-alone.ozen --entry dinner | * | LIN006 (unended), an error, replaces LIN005 (unusedValue), which is retired, so the result and the exit status move to an error (S32, S38); then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/linear/unused-in-make.ozen | * | LIN006 (unended), an error, replaces LIN005 (unusedValue), which is retired, so the result and the exit status move to an error (S32, S38); then the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/linear/unused-let.ozen | * | LIN006 (unended), an error, replaces LIN005 (unusedValue), which is retired, so the result and the exit status move to an error (S32, S38); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/modules/name-from-path | * | LIN006 (unended), an error, replaces LIN005 (unusedValue), which is retired, so the result and the exit status move to an error (S32, S38)
- Changed output: tests/golden/removed/options-string.ozen | * | the codemod writes unended where the input named unusedValue, which is retired (S37, S39); LIN006, an error, replaces LIN005 where it was shown (S32)
- Changed output: tests/golden/sched/veg-before-meat.ozen --kitchen home --options today | * | LIN006 (unended), an error, replaces LIN005 (unusedValue), which is retired, so the result and the exit status move to an error (S32, S38)
- Changed output: tests/golden/silent/ingredient-type-kind.ozen | * | the codemod writes unended where the input named unusedValue, which is retired (S37, S39); LIN006, an error, replaces LIN005 where it was shown (S32)
- Changed output: tests/golden/silent/levels-unknown.ozen | * | the codemod writes unended where the input named unusedValue, which is retired (S37, S39); LIN006, an error, replaces LIN005 where it was shown (S32)
- Changed output: tests/golden/stages/made-lints-every-make.ozen --entry dinner | * | LIN006 (unended), an error, replaces LIN005 (unusedValue), which is retired, so the result and the exit status move to an error (S32, S38); then LIN006 (unended), an error, with the part's type replaces LIN003 (leftoverPart), an info with its amount, which is retired, so the result and the exit status move to an error (S33, S38)
- Changed output: tests/golden/api/sarif-mapping.ozen | * | the input discards the salt its SARIF output reported as LIN005, by hand since the codemod reads only text outputs, before it becomes the error LIN006 (D7, S40); positions move
- Changed output: tests/golden/config/severity-conflict.ozen | * | the codemod writes unended where the input named leftoverPart, which is retired (S37, S39); LIN006, an error, with the part's type replaces LIN003 where it was shown (S33)
- Changed output: tests/golden/config/severity-same-list.ozen | * | the codemod writes unended where the input named leftoverPart, which is retired (S37, S39); LIN006, an error, with the part's type replaces LIN003 where it was shown (S33)
- Changed output: tests/golden/diag/precedence.ozen | * | the codemod writes unended where the input named leftoverPart, which is retired (S37, S39); LIN006, an error, with the part's type replaces LIN003 where it was shown (S33)
- Changed output: tests/golden/langitems/non-definition-names.ozen --kitchen home | * | the codemod writes unended where the input named leftoverPart, which is retired (S37, S39); LIN006, an error, with the part's type replaces LIN003 where it was shown (S33)
- Changed output: tests/golden/langitems/non-definition-names.ozen | * | the codemod writes unended where the input named leftoverPart, which is retired (S37, S39); LIN006, an error, with the part's type replaces LIN003 where it was shown (S33)
- Changed output: tests/golden/langitems/reserved-each-kind.ozen | * | the codemod writes unended where the input named leftoverPart, which is retired (S37, S39); LIN006, an error, with the part's type replaces LIN003 where it was shown (S33)
- Changed output: tests/golden/parts/unended-part.ozen | * | new golden: a part of a fillet and the rest of a split that nothing ends are LIN006 with their names and types; the parts that a discard or a store ends and guts and scales give nothing (S33)
- Changed output: tests/golden/vessels/shared-leftover.ozen | * | LIN006 (unended), an error, with the part's type replaces LIN003 (leftoverPart), an info with its amount, which is retired, so the result and the exit status move to an error (S33, S38)
- Changed output: tests/golden/actions/capacity-mixture.ozen --kitchen home | * | new golden: volume(x) of a mixture in a requirement of uses is the sum of its leaves (KIT002 for 2 L of dashi with an onion in a 0.5 L pot), and a leaf without a volume gives ASM011 and KIT002 as a possible violation, an info, a warning with --strict, when the known sum cannot decide it (S44, S115); then the schedule compares the pot with the step's food: 2 L of dashi with an onion is SCH013 in the 0.5 L pot, and the cabbage without a volume gives ASM011 for the pot too (S46, S43)
- Changed output: tests/golden/vessels/mixture-overflow.ozen --kitchen home | * | new golden: a mixture plated on a vessel is compared by the sum of its leaves' volumes per serving, so 300 ml of dashi with an onion overflows a 100 ml bowl as the dashi alone does (S41, S42)
- Changed output: tests/golden/vessels/volume-bounds.ozen --kitchen home | * | new golden: with a leaf without a volume, a known sum above the capacity is SCH001 at its warning and one below it a possible SCH001, an info, a warning with --strict, beside ASM011; a volume equal to the capacity is no overflow; a mixture of one leaf has that leaf's volume (S99, S103, S105)
- Changed output: tests/golden/vessels/volume-unknown.ozen --kitchen home | * | new golden: a cabbage, whose volume is unknown, in a soup on a bowl with a capacity gives ASM011 and a possible SCH001 (S43)
- Changed output: tests/golden/kitchen/cooker-capacity.ozen --kitchen home | * | new golden: a rice cooker is compared with the rice alone, so 3 gou of rice with its water fits a 3 gou cooker and 5 gou is SCH013 (S49)
- Changed output: tests/golden/kitchen/pan-capacity.ozen --kitchen home | * | new golden: a frying pan's capacity of a mass is compared with the mass of the step's food: SCH013 for 600 g in a 300 g pan (S50)
- Changed output: tests/golden/kitchen/pot-choice.ozen --kitchen home --entry largeSoup | * | new golden: when no pot holds 5 L of dashi, the largest is chosen and the step is SCH013 with its capacity (S47)
- Changed output: tests/golden/kitchen/pot-choice.ozen --kitchen home --entry smallSoup | * | new golden: of a 0.3 L and a 3 L pot, 2 L of dashi goes to the one that holds it (S47)
- Changed output: tests/golden/kitchen/pot-overflow.ozen --kitchen home | * | new golden: 2 L of dashi simmered in a 300 ml pot is SCH013 with the kind, the volume and the capacity (S46)
- Changed output: tests/golden/kitchen/servings-capacity.ozen --kitchen home -s 4 | * | new golden: a pot holds the whole step, so 4 servings of 300 ml overflow a 1 L pot while the bowl, compared per serving, still holds one (S114)
- Changed output: tests/golden/actiondef/separates-field.ozen | * | new golden: separates names a food parameter other than the subject; the subject, a time and a name that is no parameter are TYP028, and a number is TYP015 (S52)
- Changed output: tests/golden/actiondef/separates-ends.ozen | * | new golden: the food given to a separated parameter ends at the step, so no LIN006 is given for it and a second use is LIN001, and its amount is not part of the output (S53)
- Changed output: tests/golden/actiondef/separates-not-duplicate.ozen | * | new golden: two actions that differ only in separates are not TYP039, and two that write the same separates are (S117)
- Changed output: tests/golden/actiondef/absorbs-field.ozen | * | new golden: absorbs names a food parameter other than the subject, the subject and a time are TYP028 (S54); two actions apart only by absorbs, or by absorbs and separates, are not TYP039, and two that write the same absorbs are (S117)
- Changed output: tests/golden/actiondef/absorbs-amount.ozen | * | new golden: the output of an absorbing step keeps the subject's type and states, and its amount is the subject's and the absorbed food's summed by mass, from g and from ml (S55); an absorbed food in pcs without a weight is TYP002 and leaves the amount unknown (S56)
- Changed output: tests/golden/actiondef/absorbs-volume.ozen --kitchen home | * | new golden: the volume of rice that absorbed water is the sum of the two volumes, so 360 ml of rice with 430 ml of water fits an 800 ml bowl and with 500 ml is SCH001 at 860 ml (S100)
- Changed output: tests/golden/state/whole-size-field.ozen | * | new golden: size in an ingredient's props takes a Length, and a mass is TYP001 (S76)
- Changed output: tests/golden/state/whole-size.ozen | * | new golden: a cut of the whole food to a written size above its size is TYP040, a warning; a written range across its upper end is TYP040 as an info, a warning with --strict; a size at the upper end or inside it, the default size of cut, a food without size and a food in pieces give nothing (S77, S78, S79, S80, S104)
- Changed output: tests/golden/safety/soil-served.ozen | * | new golden: a leaf with surface has soil is SAF007 at the end of a recipe and at the plating, a scrubbed one is not, each leaf of a mixture is checked without merging the leaves of one ingredient, and @allow(soilServed) and @warn(soilServed) leave it an error with SAF002 (S71, S73, S101, S108); then the input serves the std's carrot and potato: unwashed carrot sticks, potatoes plated unwashed and an unwashed carrot in a salad are SAF007, a washed carrot is not (S71, S72, S73)
- Changed output: tests/golden/safety/soil-served.ozen --allow soilServed | * | new golden: --allow soilServed leaves SAF007 an error, without SAF002, which only an annotation gets (S108); then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: <global> | option.short-kitchen | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move (the input tests/golden/bundle/contents/recipes/unused.ozen)
- Changed output: tests/golden/actions/boil-cold-water.ozen | * | new golden: boil of water that was not boiled is TYP006 at the water (S59)
- Changed output: tests/golden/actions/boil-medium.ozen | * | new golden: boil takes boiling water from boilWater, by position or by name, gives done, and the water ends at the step (S58)
- Changed output: tests/golden/actions/boil-no-water.ozen | * | new golden: boil without water is NAM012, and its time in the water's place TYP015 (S60)
- Changed output: tests/golden/actions/parboil-medium.ozen | * | new golden: parboil takes boiling water as boil does and gives par (S61); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/api/signatures-json.ozen | as-written: check --format json --emit signatures | boil and parboil take water: Water<temp: boiling> and separate it (D12, S58, S61); then the std gains boilFromCold, which takes water at any temperature and separates it (D12, S62); then cookRice takes water: Water, which the rice absorbs (D13, S65); then wash and peel give surface lacks soil (D14, S70)
- Changed output: tests/golden/argcheck/error-once.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/argcheck/make-sort.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/argcheck/too-many.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/args/make-arg-dimension.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/args/ok-units.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/args/recipe-default-once.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/bounds/issue2.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/bounds/make-arg-range.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/bounds/time-negative.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/bundle/build-standalone.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/bundle/contents | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/bundle/contents/recipes/unused.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/composite/assembly-type.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/composite/reach-place.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/composite/types-by-leaf.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/cue/state-unchanged.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/defs/annotation-property.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/defs/annotation-record-off.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/defs/kind-follow-vessel.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/diag/fix-suggestion.ozen | * | the input boils an egg in water that was not boiled: TYP006, whose fix with --fixes is boilWater(water) (S59)
- Changed output: tests/golden/egg/boil-in-shell.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/egg/boiled-peeled-cut.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/egg/crack-boiled.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/egg/no-shell-value.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/egg/peel-boiled.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/egg/served-done.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/estimates/expect-mixed.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/estimates/until-target.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move; the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/kitchen/pot-boil-volume.ozen --kitchen home | * | new golden: the pot of a boil holds the food and its water together, so 700 g of onions with 3 L of water overflow a 3.5 L pot that holds the water alone (S68)
- Changed output: tests/golden/limits/internal-allergens-exact.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/limits/internal-allergens-over.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/limits/internal-containsDepth-exact.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/limits/internal-containsDepth-over.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/limits/internal-makeDepth-exact.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/limits/internal-makeDepth-over.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/limits/internal-typeDepth-exact.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/limits/internal-typeDepth-over.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/menus/make-servings.ozen --entry dinner --kitchen home | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/menus/make-servings.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/menus/while-warm-strict-ok.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/names/unit-recipe-name.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/people/make-default.ozen --entry dinner | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/people/make-default.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/people/make-explicit.ozen --entry dinner | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/people/make-explicit.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/people/make-unfit.ozen --entry dinner | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/people/make-unfit.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/people/zero.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/record/buy-inline.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/record/unstated-servings-per.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/record/unstated-servings-scale.ozen -s 4 | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/record/unstated-servings-scale.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/removed/allergen-paren.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/removed/heating-bare.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/result/label-ir.ozen --entry dinner | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/result/label-ir.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/safety/allergen-angle.ozen --options wheatFree | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/safety/allergen-angle.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/safety/allergen-paren.ozen --options wheatFree | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/safety/allergen-paren.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/safety/trait-angle-other.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/silent/annotation-dim.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/silent/annotation-keepwarm-name.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/silent/annotation-target.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/silent/make-args.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/silent/make-not-recipe.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/state/boil-then-peel.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/state/boil-water.ozen | * | the codemod writes boilWater where boil heated water alone, which was TYP027 (D12, S12)
- Changed output: tests/golden/state/ordered-no-regress.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move; then the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/until/boil-egg-done.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/until/not-later.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/until/same-value.ozen | * | the codemod gives boil and parboil their boiling water, a boilWater step of a new ingredient boilingWater: Water 1 L that the step separates (D12, S12, S58, S61); positions, steps and times move
- Changed output: tests/golden/vessels/capacity-over-warn.ozen --kitchen home | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: tests/golden/vessels/capacity-over-warn.ozen | * | the codemod writes simmer where boil heated a liquid of the std alone, since boil takes its water now (D12, S12); positions move
- Changed output: * | check.emit-signatures | boil and parboil take water: Water<temp: boiling> and separate it (D12, S58, S61); then the std gains boilFromCold, which takes water at any temperature and separates it (D12, S62); then deepFry separates its oil (D12, S63); then cookRice takes water: Water, which the rice absorbs (D13, S65); then wash and peel give surface lacks soil (D14, S70); then a food leaves the dirt soil only while its surface has soil, so a peeled or washed carrot or potato leaves none and the schedules of the samples and goldens that cut one move (D14, S74); then the std's Onion, Carrot, Potato, Cabbage, Tomato, Cucumber, Strawberry and Banana write a provisional size, the longest dimension of the whole food (D15, S81)
- Changed output: tests/golden/actions/boil-from-cold.ozen | * | new golden: boilFromCold takes water at any temperature, cold or boiled, gives done and separates the water (S62); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/deepfry/oil-separated.ozen | * | new golden: deepFry separates its oil, so the oil ends at the step, stays out of the output's amount, and an action that consumes its oil without separates is not TYP039 against deepFry (S63, S117); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: samples/T2 | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/T2/cookedRice.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/T3a/cookedRice.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/T3b/cookedRice.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/T4 --entry karubiDon | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/T4 --entry rawKarubi | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/T4/cookedRice.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/curryRice --cooks 1 --entry curryRice | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/curryRice --cooks 2 --entry curryRice | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/curryRice --entry curryRice | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/curryRice | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/curryRice/cookedRice.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/menuB --entry curryRice | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/menuB | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/menuB/cookedRice.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/menuC | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/menuC/cookedRice.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/menuD | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: samples/menuD/cookedRice.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/actions/cook-rice-no-water.ozen | * | new golden: cookRice without water is NAM012 (S66)
- Changed output: tests/golden/actions/cook-rice-water.ozen | * | new golden: cookRice of 300 g of rice and 450 ml of water gives the cooked rice at 748.0425..749.9865 g, the sum by mass, and the water ends at the step (S65, S67)
- Changed output: tests/golden/actions/uses-capability.ozen --kitchen home | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/actions/uses-capability.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/argcheck/choose-word.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/bundle/new-syntax | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/bundle/new-syntax/recipes/gohan.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/composite/convert-state.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/ir/variants-as-choice.ozen --kitchen home | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/ir/variants-as-choice.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/kitchen/variant-filtered.ozen --kitchen home | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/kitchen/variant-filtered.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/levels/first-variant-assumed.ozen --entry rice | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/levels/first-variant-assumed.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/linear/unused-in-make-alone.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/menus/choose-breakdown.ozen --entry dinner --options today | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/menus/choose-breakdown.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/menus/choose-default-even.ozen --entry dinner | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/menus/choose-default-even.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/menus/make-servings-per-serving.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/modules/qualified-make --entry dinner | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/modules/qualified-make/pantry/house.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/pipe/bare-name.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/pipe/chain.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/pipe/precedence.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/pipe/unattended-builtin.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/pipe/unattended.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/quantity/count-options.ozen -s 2 | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/quantity/count-options.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/quantity/count-times-mass.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/quantity/count-with-pcs.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/quantity/ingredient-dimension.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/quantity/per-serving-json.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/quantity/per-serving-options.ozen -s 2 | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/quantity/per-serving-options.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/quantity/per-serving.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/quantity/servings-unknown.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/record/origin-choose.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/result/label-kept.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/result/shape.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/sched/variant-earliest.ozen --kitchen home --options today | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/sched/variant-earliest.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/sched/variant-info.ozen --kitchen home --options today | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/sched/variant-info.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/silent/result-typo.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/wash/soak-drain.ozen | * | the codemod gives cookRice a new ingredient riceWater: Water, 1.5 times the rice's mass in ml, 1.2 times a volume, 400 ml otherwise, which the rice absorbs, so the cooked rice's amount includes the water (D13, S13, S65, S67); positions, the IR and the steps move
- Changed output: tests/golden/actions/simmer-keeps-liquid.ozen | * | new golden: simmer of a carrot and water written in the list of foods gives a mixture that holds the water, as at the range start (S64); the mixture prints with RawEdible, since RawEdible follows minDoneness (S25); then the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/actiondef/food-param.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/actiondef/marks-field.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/argcheck/enum-other-enum.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/argcheck/refused-use.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/argcheck/sorts.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/config/calibration-known.ozen --kitchen home --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/cue/attended.ozen --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/deepfry/preheat-oil.ozen --kitchen home --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/defs/meta-ignored.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/defs/param-angle-ok.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/estimates/order-equal.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/estimates/order-once.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/estimates/order-second.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/record/default-composite.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/record/default-every-dimension.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/record/origin-composite-call.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/result/alias-type.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/sched/calibration.ozen --kitchen home --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/capacity-impossible.ozen --kitchen home | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/objective-order.ozen --entry dinner --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/preheat-arg-temp.ozen --kitchen home --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/preheat-backward.ozen --kitchen home --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/preheat-basic.ozen --kitchen home --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/preheat-cooled.ozen --kitchen home --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/preheat-hotter-backward.ozen --kitchen home --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/preheat-hotter.ozen --kitchen home --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/preheat-ir.ozen --kitchen home | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/preheat-json.ozen --kitchen home --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/preheat-lookahead.ozen --kitchen home --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/preheat-max-temp-equal.ozen --kitchen home | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/preheat-max-temp-mixed.ozen --kitchen home --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/preheat-max-temp.ozen --kitchen home | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/preheat-no-max-temp.ozen --kitchen home | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/preheat-no-preheat-time.ozen --kitchen home --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/preheat-occupies.ozen --kitchen home --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/preheat-reuse-backward.ozen --kitchen home --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/preheat-reuse.ozen --kitchen home --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/preheat-same-temp.ozen --kitchen home --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/preheat-short-prep.ozen --kitchen home --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/preheat-unattended.ozen --kitchen home --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/sched/variant-tie-order.ozen --kitchen home --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/serve/use-within-backward.ozen --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/serve/use-within-basic.ozen --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/serve/use-within-ir.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/serve/use-within-json.ozen --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/serve/use-within-on-ingredient.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/serve/use-within-range.ozen --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/serve/use-within-two-consumers.ozen --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/silent/effect-axis.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/silent/effect-form.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/silent/effect-value.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/state/cut-coarser.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/state/cut-finer.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/state/lacks-not-set.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/state/skin-edible-cut.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/state/unwritten-axis-inherit.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/typeargs/contained.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/typeargs/value-arg-alias.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/typeargs/value-arg-dimension.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/typeargs/value-arg-name.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so one served or ending the recipe unwashed is SAF007, an error, and the printed states show the soil (D14, S69, S71)
- Changed output: tests/golden/until/unordered-axis.ozen | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/wash/rule-override.ozen --kitchen home --options today | * | the std's carrot and potato start with surface has soil, which wash and peel remove, so the printed states show the soil until then (D14, S69, S70)
- Changed output: tests/golden/wash/soil-initial.ozen | * | new golden: a carrot, a potato and a user's ingredient that leaves soil start with surface has soil, and simmer keeps it (S69, S70)
- Changed output: tests/golden/wash/soil-no-surface.ozen | * | new golden: an ingredient that leaves soil without the axis surface is TYP013 at its name (S111)
- Changed output: tests/golden/wash/soil-removed.ozen | * | new golden: wash and peel remove the soil of a carrot and a potato, simmer and fry do not (S70)
- Changed output: tests/golden/wash/soil-dirt-follows.ozen --kitchen home --options today | * | new golden: an unwashed carrot leaves soil on the board, which afterSoiled washes before a cucumber, and a washed carrot leaves none (S74, S75)
- Changed output: tests/golden/state/whole-size-std.ozen | * | new golden: a 300 mm dice of the std's onion and a 300 cm slice of its carrot are TYP040, and a 40 mm roll cut of the carrot, wider than it is across but within its length, gives nothing (S77, S116)
- Changed output: tests/golden/defs/fields-known.ozen | * | the codemod writes minDoneness where the input wrote safeDoneness, which is removed syntax (S82); positions move
- Changed output: tests/golden/defs/fields-sort.ozen | * | the codemod writes minDoneness where the input wrote safeDoneness, which is removed syntax (S82); positions move
- Changed output: tests/golden/silent/props-enum.ozen | * | the codemod writes minDoneness where the input wrote safeDoneness, which is removed syntax (S82); positions move
- Changed output: tests/golden/removed/safe-doneness.ozen | * | new golden: safeDoneness in an ingredient's props is SYN018 naming minDoneness (S82)
- Changed output: tests/golden/defs/kind-ingredient-parent.ozen | * | the codemod writes minDoneness: raw in the props where the input wrote the supertrait RawEdible, which is removed syntax (S83); positions move
- Changed output: tests/golden/defs/kind-part-traits.ozen | * | the codemod writes minDoneness: raw in the part's props where its traits: wrote RawEdible, which is removed syntax (S112); positions move
- Changed output: tests/golden/parts/fillet-yield.ozen | * | the codemod writes minDoneness: raw in the props where the input wrote the supertrait RawEdible, which is removed syntax (S83); positions move
- Changed output: tests/golden/removed/raw-edible.ozen | * | new golden: RawEdible written as the supertrait of an ingredient or of a trait, or in a part's traits:, is SYN018 naming minDoneness: raw (S83, S112)
- Changed output: tests/golden/safety/raw-edible-rule.ozen --kitchen home --options today | * | new golden: Food<RawEdible> and a rule's before RawEdible read RawEdible from minDoneness (S83)
- Changed output: tests/golden/actiondef/absorbs-field.ozen | * | the input adds an action that absorbs two foods, whose amounts both join the rice, and one that names the subject second, which is TYP028, and a run of debug ir (S123); positions move
- Changed output: tests/golden/actiondef/separates-field.ozen | * | the input adds an action that separates two foods and one that names a time second, which is TYP028 (S123); positions move
- Changed output: tests/golden/actiondef/absorbs-safety.ozen | * | new golden: a food absorbed or consumed by a step stays a leaf of the output, judged at its own doneness and with its own soil (S121, S141)
- Changed output: tests/golden/actions/capacity-mixture.ozen --kitchen home | * | a quantity of a diagnostic's arguments whose decimal does not end is written to one decimal (S132)
- Changed output: tests/golden/composite/convert-traits.ozen | * | its Mayo, without the axis doneness, contains Egg, which must be cooked, and writes no minDoneness: raw, so it is TYP013 at its name (S129)
- Changed output: tests/golden/composite/part-exact.ozen | * | a recipe whose result is a tuple is checked element by element, so the raw rice that split leaves is SAF001 (S119)
- Changed output: tests/golden/composite/part-forms.ozen | * | a recipe whose result is a tuple is checked element by element, so the raw rice that split leaves is SAF001 (S119)
- Changed output: tests/golden/composite/part-forms.ozen | * | the rest of rice / 2 that nothing ends is LIN006 (S125)
- Changed output: tests/golden/config/severity-saf-block.ozen --options lax | * | the options' allow of SAF gives SAF002 at the start of the file (S131)
- Changed output: tests/golden/decl/axis-shape-user.ozen | * | the folder's Aibiki, without the axis doneness, contains Beef and Pork, which must be cooked, so it is TYP013 at its name (S129)
- Changed output: tests/golden/decl/ingredient.ozen | * | its Aibiki, without the axis doneness, contains Beef and Pork, which must be cooked, so it is TYP013 at its name (S129)
- Changed output: tests/golden/decl/menu.ozen | * | the folder's Aibiki, without the axis doneness, contains Beef and Pork, which must be cooked, so it is TYP013 at its name (S129)
- Changed output: tests/golden/decl/recipe.ozen | * | the folder's Aibiki, without the axis doneness, contains Beef and Pork, which must be cooked, so it is TYP013 at its name (S129)
- Changed output: tests/golden/egg/allow-par.ozen | * | @allow(lightlyCooked) leaves SAF006 a warning and gives SAF002 (S131)
- Changed output: tests/golden/kitchen/capacity-unknown-unit.ozen --kitchen home | * | new golden: a quantity of a kitchen entry's field with an unknown unit is NAM011 (S124)
- Changed output: tests/golden/kitchen/pan-capacity.ozen --kitchen home | * | the input adds a food counted in pcs without a weight, whose mass the frying pan cannot compare, which is ASM011 (S128); positions move
- Changed output: tests/golden/linear/unended-divided.ozen | * | new golden: the rest of a food divided with / that nothing ends is LIN006 at the food (S125)
- Changed output: tests/golden/linear/unused-divided.ozen | * | the third of the pork that nothing ends is LIN006 (S125)
- Changed output: tests/golden/parts/aibiki-contains.ozen | * | the input runs check as well as debug steps (S98); positions move
- Changed output: tests/golden/safety/cli-allow-saf.ozen --allow SAF --warn SAF | * | a flag that tries to lower a SAF error gives SAF002 at the start of the file (S131)
- Changed output: tests/golden/safety/derived-hazard.ozen | * | its Mayo writes minDoneness: raw, and a Tartare without the axis doneness that contains Chicken is TYP013 at its name (S129); positions move
- Changed output: tests/golden/safety/lightly-cooked.ozen | * | the input runs check with --allow lightlyCooked and --allow SAF as well (S131); positions move
- Changed output: tests/golden/safety/lightly-cooked.ozen --allow SAF | * | new run: SAF006 stays a warning, and the flag gives SAF002 (S131)
- Changed output: tests/golden/safety/lightly-cooked.ozen --allow lightlyCooked | * | new run: SAF006 stays a warning, and the flag gives SAF002 (S131)
- Changed output: tests/golden/safety/made-then-changed.ozen | * | new golden: a made food changed by a step of the menu is checked at its plate (S120)
- Changed output: tests/golden/safety/min-doneness-field.ozen | * | the input adds an Oyster that writes minDoneness twice in its props and in its part's, which is NAM014 (S130); positions move
- Changed output: tests/golden/safety/min-doneness-part-mixture.ozen | * | new golden: each leaf of a mixture is checked whatever the order, parts and conversions included (S118)
- Changed output: tests/golden/safety/soil-conversion.ozen | * | new golden: a conversion of several foods gives its output their soil (S122)
- Changed output: tests/golden/safety/soil-served.ozen --allow soilServed | * | a flag that tries to lower a SAF error gives SAF002 at the start of the file (S131)
- Changed output: tests/golden/safety/tuple-result.ozen | * | new golden: a recipe whose result is a tuple is checked element by element (S119)
- Changed output: tests/golden/sched/store-discard-in-schedule.ozen --options today | * | a recipe whose result is a tuple is checked element by element, so the carrot left unwashed is SAF007 (S119)
- Changed output: tests/golden/vessels/alternative-capacity.ozen --kitchen home | * | new golden: a plate on A or B compares each vessel it is given (S127)
- Changed output: tests/golden/vessels/menu-capacity.ozen --kitchen home | * | new golden: a perPerson plate of a menu divides the food by its people (S126)
- Changed output: tests/golden/vessels/menu-capacity.ozen --kitchen home -s 2 | * | new golden: a perPerson plate of a menu divides the food by its people, as -s gives them (S126)
- Changed output: tests/golden/vessels/mixture-overflow.ozen --kitchen home | * | a quantity of a diagnostic's arguments whose decimal does not end is written to one decimal (S132)
- Changed output: tests/golden/vessels/shared-capacity.ozen --kitchen home | * | new golden: a shared plate compares the whole food with the vessel (S126)
- Changed output: tests/golden/vessels/split-mixture.ozen --kitchen home | * | new golden: a share of a mixture on a vessel is compared by its own volume, written to one decimal (S132, S133)
- Changed output: tests/golden/actiondef/absorbs-portion.ozen | * | new golden: a share of water given to an absorbing step adds the share's amount (S134)
- Changed output: tests/golden/state/whole-size-not-pieces.ozen | * | new golden: a food whose form is not pieces is compared with its whole size, by cut and by a user's action (S135)
- Changed output: tests/golden/safety/minced-beef.ozen | * | new golden: minced beef seared to surface gives SAF006 only, as a seared block does (S140)

---

## 10. Risks

- **R1. Hundreds of goldens change in Phases 2 and 4.** Each task lists its own lines in §9 before the gate; a line
  names one reason, so a change with two reasons is two lines. `G-LS-SAME` fails on any change not listed.
- **R2. `LIN006` as an error hides a golden's subject.** P2-6 ends the values of the goldens whose subject is not the
  ending before any code is retired, led by their `LIN005` and `LIN003` lines, with `discard` after the binding (never
  at the end of the body, which would change the result); the count is in §3.1.
- **R3. The codemod rewrites a test's intent.** Its self-test has one case per rewrite, one untouched file and one
  empty input; `--only` keeps each task's rewrite apart; a golden whose diagnostics change beyond the predicted ones of
  §4.12 is read by hand before its line is written. The `medium` rewrite leaves a subject it cannot read to a hand edit
  (§3.1, P4-1).
- **R4. Deriving `RawEdible` moves washes in many schedules.** `Onion`, `Carrot`, `Dashi`, the seasonings and the
  user's plain ingredients become `RawEdible`, which `afterSoiled` and `afterSmelly` read; P2-4 counts the schedules
  that change, and each is a line of §9 with the reason.
- **R5. A user's `Hazard` ingredient left unchecked.** D8's default keeps it checked against `done`; the golden
  `safety/min-doneness-default` pins it before and after Phase 5.
- **R6. The schedule's choice of units changes where it should not.** S48's golden pins the choice where no capacity
  is written; `G-LS-SAME` shows every other schedule that moves.
- **R7. The new errors (`LIN006`, `SAF001` for raw rice, potato and sprouts, `SAF007`, the missing water of `boil` and
  `cookRice`, the `SYN018` rows) break user files that were accepted.** Each message names the fix; the changes ship in
  0.4.0 with notes that name the commit of the codemod (D22).
- **R8. Food-safety values decided by recommendation ship in 0.4.0 before the owner reads them** (R7.2 10 and R7.5).
  §8 hands them over, and §9 repeats the table of D9 at the end.
