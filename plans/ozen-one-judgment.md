# One judgment: units, people, built-ins, definitions and limits decided in one place (plan E)

- Written: 2026-12-17
- Source: plan E of the owner's eighth revision of the structure review, decided on 2026-12-17 (its questions Q1
  to Q14, all as recommended): the criterion U3 (one fact and one judgment in one place) applied to the places where
  the core decides one question twice and the two answers differ, and U5 (nothing written is dropped in silence)
  applied to the limits that change a value without a word. Facts of the review outside the repository are cited as
  "findings" by their identifiers (I8-2, I8-3, I8-6 to I8-9 for the implementation; L3, L6 and L8 for the language's
  list); probes written for this plan are cited as "probe `oj/NAME`", kept in a scratch folder, not in the repository.
- Repository: `atsuki-seo/Ozen`, on `main`. The plan runs after plan D (`plans/ozen-core-split.md`) and before plan F
  (`plans/ozen-estimates-boundary.md`), in the chain A, G, B1, B2, `0.9.0`, C, D, E, F, `0.10.0` (Q8, Q14). It is
  written against plan D's files and parts (D's §4.3 and §4.4): `units.c`, `food.c`, `call.c`, `eval.c`, `serve.c`,
  `dish.c`, `config.c`, `require.c`, `decl.c` and the parts `unitset`, `eval`, `config` of `struct sema`.
- Rules: `.rulesync/rules/overview.md` (language, layers, "every new check runs at a gate", plans, publishing),
  `docs/gates.md` (goals, tiers, the comparison of outputs, the layers of the core), `core/README.md` (the layers).
  The standing goals of the earlier plans are prerequisites and are not redefined here.

## 0. How to read this plan

- This plan changes outputs. Every output that differs between the range start and `HEAD` is a `- Changed output:`
  line of §9 with its reason, and nothing else differs (`G-OJ-SAME`); the folders the plan does not touch are listed
  in `G-OJ-SURFACE`. No version changes (D2).
- It has four parts, ordered by what they depend on (D4). **The definitions** (Phase 1): one table of units that the
  definition checks, the estimates' data check and the recipes' check all read, so that a unit written without a
  dimension is no longer a unit of no dimension to one of them (I8-2); one rule of `minDoneness` (I8-7); one check of
  a default (I8-8); a cycle of kinds named (L3). **People and the built-ins** (Phase 2): one count of an entry's
  people with its limit (I8-3), and one table of the built-in functions that types a `takes` as it types a call (I8-6,
  L6). **The limits** (Phase 3): a count read from a quantity reaches its limit with `MAC005` or an error, never a
  smaller number; a name is composed with no fixed buffer; an array of the core is bounded by a limit row or grows
  (I8-9, L3, plan D's §4.9), and a 65th level name of the command line keeps its `SAF002` (plan C's §9). **The outputs
  and the std** (Phase 4): one writer of a JSON string (plan D's §4.9), the std's heating steps declare the temperature
  they leave (L8), and the steps' limit is checked by the schedule (plan D's §4.9). Phase 5 audits and ends.
- Each task ends in a command whose result decides it. The goals `G-OJ-*` (§5) check only what the plan reaches; they
  run by hand and leave with this file. A rule that outlives the plan is a row of `ci/goals.tsv` (§5.1): the
  deciders of `scripts/deciders.txt` (`G-CORE-LAYERS`), the built-ins' cases (`G-CORE-TABLES`), the arrays' bounds
  (`G-CORE-BOUNDS`, D18), the heating steps' temperature (`G-STD-HEAT-TEMP`, D20), the one writer (`G-CORE-WRITERS`)
  and the limits' pairs (`G-CORE-LIMIT-PAIRS`).
- Every decision of §2 is `[decided]`. The five that only the owner's preference settled (D13, D15, D16, D18, D20) were
  decided by the owner on 2026-12-17, all as recommended, with no question asked one by one; each keeps its reason and
  the alternative not taken, and P0-1 checks them again against the facts at the range start. The others are settled
  by the rule or fact each names. The tasks a decision changes are named in §7. This file assumes the recommendations
  of the earlier plans' open decisions (plan B2's `MAC005` fixed, plan D's parts and files); P0-1 takes them again where they were decided otherwise (§3.1).
- A mutation check is kept as a self-test case, or as one line of the commit message when it breaks the
  implementation. §9 holds only the range start, the phase gates, the changed outputs and the end.
- Words: a **judgment** is a question the check answers about a written program (the dimension of a unit, an entry's
  number of people, a built-in's arity, a food's lowest doneness, whether a default fits); a **decider** is the one
  function that answers a judgment, listed with the number of its callers in `scripts/deciders.txt`; a **silent
  limit** is a fixed size or a bound past which the core changes a value, drops a name or answers "no" without a
  diagnostic; a **count** is a whole number of things read from a quantity (a tool's `count`, a kitchen's `burners`,
  an options block's `cooks`, an entry's `people`).

---

## 1. Goal and scope

**Goal.** Each judgment the core makes about a written program has one decider, so that the definition checks, the
estimates' data check, the recipes' check and the outputs give the same answer to the same question (U2, U3). A value
that passes a limit of the core is reported, never changed or dropped in silence (U5, U6). The std's heating steps
say that they leave a food hot, as `chill` says that it leaves it chilled (L8). The plan raises no version; `0.10.0`
is released at the end of plan F (Q7).

### In scope

- **One unit table** (I8-2): the units are resolved once, and the definition checks (`defcheck.c:890`–`:1038` at the
  range start), the estimates' data check (`estimate_check.c:127`, `:344`) and the recipes' check read their dimension
  from that one table (D6); the estimates' data written in a derived unit of the wrong dimension is `EST004` and is not
  used (D7).
- **One count of people** (I8-3): one function gives an entry's number of people to the plates, the shares and the
  even split of a choice, with a row of `core/src/limits.def` (D9, D15).
- **One table of built-ins** (I8-6, L6): `core/src/builtins.def` gives the arity, the sorts and the result of each
  built-in to both the call's check and the typing of a `takes` (D10).
- **One rule of `minDoneness`** (I8-7) and **one check of a default** (I8-8), the parts plan D left because they change
  outputs (D11, D12), and the defaults of an options type's fields (D13).
- **The limits** (I8-9, L3): the counts read from a quantity (D15, D16), the names and keys composed in fixed
  buffers, the 512 and 256 bytes plan D kept (D14), a cycle of kinds named (D17), the arrays of the core bounded by
  a literal (D18), and the 64-bit mask of `SAF002` for the command line's levels that plan C handed on (D21).
- **One JSON string writer** (plan D's §4.9, D19).
- **The heating steps' temperature** (L8, D20).
- **The gate of one judgment** (R8.4.3; D8): the deciders of `scripts/deciders.txt`, the built-ins' cases, the
  limits' pairs.
- **What plans C and D left for plan E** (D21), the call of `ozni_limit_steps` moved to the schedule among them.

### Out of scope (why)

- **The estimates' requests and the choice of a model** (I8-4): plan F. This plan changes no request the check builds
  (`state.c`'s requests, D's part `asks`) and no model; it changes only how `estimate_check.c` reads a quantity's
  dimension (D7). F runs after E and may touch the same files (R3).
- **The estimates' data and the std's other data** (`estimates/`, `stdlib/` other than the heating actions'
  outputs): plans F and B2.
- **A version or a release** (D2).
- **The entries' cap of 64 and `level_names[64]`**: plan C lifted them (C's S37, S66).
- **The allergens' text buffers** (I8-1: `sema.c:3627`, `plan.c:188` at writing): plan B2 (its D14), which removed
  them.
- **`repeat`'s count above 100,000 and `repeat 2.5`**: they are reported (`TYP015 type ["Count", "Range"]`, probe
  `oj/rep`), not changed in silence; the argument `Range` is a poor word, named in §8.
- **`serve: hot`**: whether a dish is still hot when it is served needs a model of cooling, which belongs to the
  estimates (`docs/concept.md:279`); this plan makes the heating steps declare the temperature they leave and adds no
  serving temperature (D20).
- **The record's coverage past line 10,000 and the scheduler's bound for an unknown time** (`record_out.c:105`, `:326`;
  `plan.c:1474`, `10^7 s`): the first is a cap of an output, not of a judgment, named in §8; the second is the
  scheduler's stand-in for "unbounded" by design (its comment, `plan.c:1469`–`:1471`). The record's `anns[16]` is an
  array of D18's inventory.
- **A project's own heating actions**: the language infers no temperature from `uses HeatSource`; a project's action
  says `temp` in its output or leaves it (D20).
- **Unit tests for the deciders** (I8-15): the goldens and the harnesses pin them; a unit test framework for `sema`
  is not part of a plan about judgments.
- **The human judgements** of plan 6's §8 and the readability candidates of `plans/ozen-authoring-support.md`.

---

## 2. Decisions

### D1. Where to work, commits and pushing [decided]

- **Decision:** on `main`, as `.rulesync/rules/overview.md` says. Each phase ends with a gate that runs
  `scripts/goals.sh --push-local`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads the CI runs of the push before
  the next phase; the first gate is the push of the start (P0-2). Expected outputs and the code that produces them
  are separate commits (`G-REPO-SEPARATION`); a new golden fails at the parent of the commit that makes it pass
  (`G-REPO-RED-FIRST`); a golden that is green when added (a pin of an output this plan keeps) is a commit of its own,
  named in `scripts/red-first-exceptions.txt` with the sentence of plan A's form (Q11): "a pin of an output the plan
  keeps holds at its parent". A self-test case of a new rule fails at the parent's rule. (Settled by the repository's
  rules and plans 7, 8 and D.)

### D2. Version and release [decided]

- **Decision:** no version changes: `VERSION`, `stdlib/package.ozen` and `estimates/package.ozen` stay as plan D leaves
  them, and `G-OJ-SURFACE` holds them. The std's heating actions change (D20), and the release that carries the change
  is `0.10.0` at the end of plan F, whose release commit runs `scripts/bump-version.sh`. (Settled by Q7: `0.10.0` after
  C, E and F, at the end of F; R8.6's row of plan E, which puts its changes in `0.10.0`.)

### D3. Goal prefix, range start, the comparison and the form of the goals [decided]

- **Decision:** the goals are `G-OJ-*`; the range start is the `HEAD` of `origin/main` just before the commit that
  starts this plan, recorded in §9. `G-OJ-SAME` compares the range start's build on the inputs of a worktree of the
  range start with `HEAD`'s build on `HEAD`'s inputs, over `tests/golden`, `samples` and `renderers/test/inputs`
  (`scripts/compare-outputs.py --base-inputs`), with the `- Changed output:` lines of §9 as its `--changed` file. A
  line of every context (`* | PATH`) uses a rule of plan A's (`except REGEX:`, `mask REGEX:`, `same-diff:`,
  `info-only`), as plan A made the comparison refuse a plain one (A's D12); a new golden gets `CONTEXT | * | REASON`.
  An `except` pattern holds no `: ` (the reason begins after the first colon followed by a space), so a type's state
  is written `temp:[ ]hot`. The time and the public paths are plan A's standing goals (`G-CORE-SPEED`, CI `gate`;
  `G-REPO-PUBLIC`, lint), not goals of this plan. The plan's goals run by hand at the tasks and the phase gates; its
  new lints are rows of `ci/goals.tsv` with the gate `plan:plans/ozen-one-judgment.md` from the task that writes them
  and the gate `lint` once every row holds. (Settled by the overview's Plans and the form of plans 7, 8 and D; plan
  A's standing goals replace the plan-local time and public goals.)
- Re-decided at P0-1 (2026-12-19): the time is `scripts/goals.sh --local G-CORE-SPEED` and the public paths are
  `OZEN_PUSH_RANGE="$START..HEAD" scripts/goals.sh G-REPO-PUBLIC`, as plans C and D ran them (§5; over an empty range
  `G-REPO-PUBLIC` fails with "examined nothing", so it runs from P0-2 on). Plan A left no standing comparison, so
  `G-OJ-SAME` keeps its block. The new lints are rows of `ci/goals.tsv` with the gate `lint` from the task that writes
  them, named `G-CORE-BOUNDS` and `G-STD-HEAT-TEMP` from the start (D18, D20), and the rules this plan adds to standing
  lints (`G-CORE-TABLES`' `builtins`, `G-CORE-WRITERS`' escapes, D10, D19) run at those lints' `lint` gate: a goal of
  a plan gate must carry the plan's prefix (`scripts/check-gates.py lists`: "does not start with `G-OJ-`"), which would
  mean a rename at the end, and each of these lints holds when its task ends (its done condition), so no row of this
  plan has a `plan:` gate and S68 holds from the start. Reason: one rule for time and for public paths, the standing
  goals', and no row renamed for a gate it does not need; plan D decided the same at its P0-1. `G-OJ-ONE`'s letter
  `i` reads the casts as plan D left them (`s->eval.servings`, and `count_cooks`' `q->`), so it counts the nine
  readers it counted at writing (§3, §5).

### D4. Order of the stages [decided]

- **Decision:** the definitions (Phase 1: D6, D7, D11, D12, D13, D17) → people and the built-ins (Phase 2: D9, D10) →
  the limits (Phase 3: D14, D15, D16, D18, and D21's mask of `SAF002`) → the outputs and the std (Phase 4: D19, D20, and
  D21's call of `ozni_limit_steps`) → the audit and the end (Phase 5: D22). The gate of one judgment (D8) grows with
  each task: each task adds its decider's line to `scripts/deciders.txt` in the commit that leaves one caller path.
  (Settled by the overview's rule "order the work by what it depends on": the unit table comes first because the
  definition checks, the defaults (D12) and the counts (D15, which read quantities) read it; the people's count (D9)
  comes before its limit row (D15); the bounds lint (D18) comes after every array it would refuse has been changed, so
  it is green on its first commit; the writers and the temperature change many outputs and nothing the other parts read,
  so they come last, where their lines of §9 do not hide a change of the earlier phases.)

### D5. What plan E does and leaves [decided]

- **Decision:** the plan does the items of §1's "In scope", each through its decider, and changes an output only where
  §4 says it does; an output that differs and is not predicted by §4 is a fault of the task, which finds its cause
  before it writes a §9 line. It changes no request to the estimates and no model (plan F), no file of `bindings/`,
  `schemas/`, `spec/`, `tools/`, `cli/` or `estimates/`, and of `stdlib/` only the outputs of the heating actions in
  `stdlib/prelude.ozen` (D20). (Settled by R8.6: plan E changes behaviour, F owns the estimates' boundary, and the
  brief's boundary: the core's units, people, built-ins, definition checks, limits and writers, `limits.def`,
  `builtins.def`, the std's heating actions and `tests/golden/`.)

### D6. Where the one unit table is built [decided]

- Measured at writing, and again at the range start (the lines are the range start's): the definition checks run when
  a project is loaded (`ozni_defcheck`, `resolve.c:1897` for a project, `check.c:73` for the std), before the recipes'
  check builds its unit table (`ozni_sema_build_units`, `units.c:480`, called at `run.c:137` and `:158`). `defcheck.c`
  therefore resolves a unit by itself: `unit_dimension` (`:936`–`:946`) takes the dimension from the unit's written
  `: Dimension` only, so `unit lump = 100 g` has none and `dimension_of` (`:948`–`:979`) gives up, and
  `ozni_defcheck_quantity` (`:996`) reports nothing (§3). The estimates' data check calls the same function
  (`estimate_check.c:127`, `:344`). `debug definitions` and `debug modules` load the project and print its
  diagnostics without running the recipes' check (`check.c:85`–`:93` runs it for `check` and the step outputs only;
  `:105`–`:108` print the modules and the definitions), and plan D kept `ozni_defcheck` in the load for that reason
  (D's D19).
- **Decision:** the unit table is built once when a project is loaded, by a function of `units.c`
  (`ozni_units_build(ozni_project *)`), called by `ozni_project_load` before `ozni_defcheck` and by the std's path
  before `ozni_defcheck(&pr, true)`; the table (dimensions, base units, units with their factor and dimension vector)
  belongs to the project, and `struct sema`'s part `unitset` (`sema_units`, `sema_int.h:247`–`:254`: `dims`,
  `base_unit`, `units`, and the walk's `unit_stack`, `unit_depth` and `deprecated_unit`) reads it instead of building
  it. `defcheck.c`'s `dimension` type, `power_of`, `dimension_same`, `unit_named`, `unit_dimension`, `dimension_of` and
  `dimension_text` are removed, and `ozni_defcheck_quantity` compares the quantity's dimension vector from the table
  with the wanted type's, and names a dimension in a diagnostic as the recipes' check does (`dim_name_text`, the order
  of the dimensions' table). The definitions' output (`defs.c:423`–`:430`), which prints a unit's `"dimension"` only
  when the unit writes `: Dimension`, prints it from the table, so `unit lump = 100 g` prints `"dimension": "Mass"`. The
  diagnostics of a unit's own definition (`TYP004 unitCycle`, `TYP001` of its value, `TYP005 baseUnitChanged`) are
  reported by the build, once per run. A project whose unit has an error is then refused by every command that reads the
  load's errors: `bundle` (`bundle.c:552`–`:553`), `debug definitions`, `debug modules` and `debug entry` (changed
  outputs, §4.11). (Settled by U2 and U5: the other place, moving the definitions' quantity checks into `decl.c` after
  `ozni_sema_build_units`, would make `debug definitions` and `debug modules` print the definitions of a project whose
  declaration has a dimension error, an error they report at the range start, and `bundle` would pack it; one table read
  by every checker at the load is the form U3 names, and the recipes' check stops resolving units a second time. The
  independent audit of the draft found the alternative's breach.)

### D7. The estimates' data checked by the one unit table (EST004) [decided]

- **Decision:** the estimates' data check (`ozni_estimate_check`) reads a value's dimension from the one table (D6), in
  the std's path and in the project's, so a value written in a derived unit of the wrong dimension is `EST004
  estimatesFieldType [FIELD, WANTED, FOUND]`, as one written in a base unit of the wrong dimension is at writing (`2..4
  g` gives `EST004 ["heatUp", "Time", "Mass"]`, probe `oj/i03`); the check runs after the table is built in both paths.
  A refused value is not used: a section of data with a refused value is marked unusable (`report` sets `e->bad`,
  `estimate_check.c:65`–`:66`; `mark_unusable`, `:216`, called at `:233`–`:234`), and the models do not read an unusable
  section, so `heating_model` (`estimate.c:187`, which reads `heatUp`, `at` and `soften` through `field_qty`, `:146`) no
  longer adds 200..400 g as seconds (the findings' `i03`: `ASM010 ["simmer", "260..520 s", "heating"]` at writing; at
  the range start probe `oj/i03` gives `ASM010 ["stewAlone", "680..1120 s", "heating"]` for `2..4 lump` where `2..4 min`
  gives `600..960 s`). The models keep no dimension check of their own. With the estimates off, the project's data check
  does not run (`run.c:163`–`:164`), as at the range start. (Settled by the brief's scope, which asks for the dimension
  of the estimates' data values to be checked with `EST004`, the existing code `EST004`, and the existing marking of an
  unusable section.)

### D8. The gate of one judgment [decided]

- **Decision:** yes, a lint holds it, with the tool the repository already has. `scripts/deciders.txt` (read by
  `G-CORE-LAYERS`' rule `calls`, which counts the callers of a function and fails on another number) gains one line
  per decider of this plan: `ozni_project_find_unit` with 1 caller (the unit table's build; a second resolver must
  call it), the built-ins' lookup with 2 (the call's check and the `takes` typing), the people's count with the number
  of its callers at the end of P2-2, the declarations' minimum doneness with 2 (the definition check and the ledger),
  the check of a default's fit with 2 (the definition check and the binding of a parameter's default, D12), and the
  count function of D15 with its callers' number. The `calls` rule counts
  a call inside the function's own body too, so a decider that recurses does it through a `static` helper. Each line's
  reason says which question it decides. A second way that would not
  call the decider is held by the forms §5 checks: `G-OJ-ONE` while the plan runs, and after it the built-ins' names
  compared as text (`str_is(name, "ceil")`), which `G-CORE-TABLES`' rule `builtins` refuses in `core/src` outside the
  table's reader (D10), and the bounds written as numbers, which `G-CORE-BOUNDS` refuses (D18). (Settled by the
  brief, which asks §2 to decide whether such a lint can be made; R8.4.3's gates, the pair goldens of a limit and the lint of a
  registry against its goldens; the existing `calls` rule, which needs no new tool.)

### D9. One count of people [decided]

- **Decision:** one function of `serve.c`, `ozni_sema_people(sema *s, ozni_qty *out)`, gives an entry's number of
  people, in the order of `plate_people` (`serve.c:103`–`:121` at the range start, `sema.c:6352`–`:6369` at writing):
  the entry's `people`, then its `servings`, then the options block's `servings`, then the length of `diners`; with
  none, the number is unknown. The count of plates (`plate_people`), the share of a plate (`plate_share`,
  `serve.c:404`–`:413`, which reads only `people` and `servings`) and the even split of a choice
  (`ozni_sema_eval_choose`, `dish.c:915`–`:920`, which reads only `people`, with its own bound `< 100000`) call it, and
  so do the check of the diners against the written number (`ozni_sema_check_diners`, `serve.c:717`–`:739`, which calls
  `ozni_sema_people_differ` at `:736`) and the servings a `make` passes from `people` (`serve_everyone`,
  `dish.c:463`–`:490`); their own lookups and bounds are removed, and `plate_people` becomes the plates' call of it. The
  count is read through the count function of D15 with the row `people`, so `people: 10000` is `MAC005 internalLimit
  ["people", "9999"]` (not relaxable, plan B2), not one person (the findings' `i06`: `KIT003` for 9,999 people, nothing
  for 10,000). `MAC005` of a row does not stop the run (`ozni_limit_hit`, `limits.c:19`–`:30`, adds the diagnostic and
  marks the row; only the fuel, depth and node limits set `limit_hit`, §3): past the row the number of people is
  unknown, so no plate is counted (no `KIT003`), a share is unknown, a choice is not split and a `make` gets no servings
  from `people`, as for an entry that writes no number. The choice's bound falls from 99,999 to 9,999 with the plates'.
  A share of a `shared` plate stays the whole. (Settled by the brief's scope, one function whose limit is a row of
  `limits.def` with `MAC005`, and U2: the plates and the shares of one plate read the same number; the order of
  `plate_people` is the one that reads every source the other two read.)

### D10. One table of the built-ins [decided]

- **Decision:** `core/src/builtins.def` gains a column `RESULT`, the rule of the result's dimension (`SAME` for `ceil`
  and `floor`, `BOTH` for `min` and `max`, `DIMENSIONLESS` for `len`, `VOLUME` for `volume`, `FOOD` for `split`), and
  each row gives its identifier (`OZNI_BI_ceil`, …). One lookup, `ozni_builtin_find(ozni_str name)`, returns the row;
  the call's check (`eval_builtin`, `eval.c:426`; `sema.c:5349` at writing) and the typing of a `takes`
  (`takes_type_of`, `decl.c:28`; `sema.c:8688` at writing) both call it, check the arity, the named arguments and the
  sorts from the row, and take the result's dimension from `RESULT`. No code of `core/src` compares a built-in's name as
  text (`str_is(name, "split")`, `str_is(fn, "ceil")`, 11 lines at writing and at the range start, 7 of `eval.c` and 4
  of `decl.c`): it compares the row's identifier. The typing of a `takes` reports what the call's check reports, at the
  same places: `takes ceil(wait, wait, wait)` is `NAM012 arity ["ceil"]` at the first argument too many (the findings'
  `i07`: nothing at writing), `takes 1 min * ceil(2.5, foo: 1)` is `NAM013 unknownArgument ["ceil", "foo"]` (L6, probe
  `oj/p06`: nothing at writing), and `takes max(wait)` is `NAM012 arity ["max"]` at the call (`TYP001 dimension
  ["max(wait)", "Time"]` at writing). The evaluation of a declaration's body stays silent (`s->eval.in_decl`,
  `eval.c:448`), so each fault is reported once, by the typing. An arity fault makes the result unknown, as in a call,
  so no `TYP001` of the result follows it (the findings' probe gives `TYP001` for `takes split(x, wait)` and `takes
  volume(x)` at writing). The resolver's `is_builtin` (`resolve.c:968`–`:980`) reads `builtins.def` with an X macro of
  four arguments and gains the new columns; it decides only whether a name is a built-in and stays its own reader.
  `G-CORE-TABLES` gains a rule `builtins`: each row of `builtins.def` has a golden of a recipe's call and one of a
  `takes` with one argument too many (`tests/golden/builtins/NAME-arity.ozen`, whose `.out` holds the two `NAM012 arity
  ["NAME"]`), and no `str_is` or `str_eq` compares the name of a call (the variables `name` and `fn` of the two readers,
  or the text of a call's callee) with a built-in's name; a word that is also a built-in's name in another sense
  (`keepWarm`'s option `max`, `serve.c:82`; the property word `volume`, `dish.c:96`) is not such a comparison. The pass
  line of `G-CORE-TABLES` in `ci/goals.tsv` (`^tables: 12 tables, ([1-9][0-9]*) rows, 0 differences$` at the range
  start; `10 tables` at writing) follows the new count. (Settled by the brief's scope, both typings made from
  `builtins.def`, and U2.)

### D11. One rule of `minDoneness` [decided]

- **Decision:** one function decides the lowest doneness a declaration requires: `ozni_decl_min_doneness`, over the
  project's declarations (it needs no state of the recipes' check), in `ledger.c`, where `scripts/ledger-functions.txt`
  wants the one function that reads `Hazard` for `minDoneness`'s default (its role `default`, held by
  `cand_min_doneness` at writing, `G-CORE-LEDGER`); the line names the new function. It is given an ingredient, an
  optional part and a depth, and recurses through a `static` helper (D8). It reads the written `minDoneness` (the part's
  first, then the declaration's), then `Hazard` (as a trait of the declaration or of the part), then the highest of its
  `contains`. The definition check's rule (an ingredient without the axis `doneness` that requires more than the lowest
  value is `TYP013 axisValue`, `min_doneness`, `defcheck.c:1681`–`:1708` at the range start) and the ledger's rank
  (`cand_min_doneness`, `ledger.c:814`–`:842`) both call it; `defcheck.c`'s `cooked_only` and `contains_cooked`
  (`:1651`–`:1679`) and `written_doneness` (`:1625`) are removed. At the limit the function answers as the ledger does
  at writing and at the range start (`ledger.c:820`–`:827`): it reads `Hazard` before it tests the depth, and a walk
  that passes `containsDepth` keeps the rank it has found and reports `MAC005 internalLimit ["containsDepth", "8"]`
  (`ozni_limit_hit`, once per run). The definition check thereby reports the limit where it answered "no" in silence at
  writing (probe `oj/contains10`, the same at the range start: `C10`, ten levels above a `Hazard` food, gets no `TYP013`
  and no `MAC005`, while `C1` to `C9` get `TYP013`); the ledger's ranks do not change. Since the load now reports a
  `MAC005`, `bundle` and the debug commands refuse a project whose declarations hold such a chain (§4.11). The recipes'
  check's `lowest_doneness` (`require.c:206`, the lowest doneness among a food's leaves) is renamed
  `lowest_leaf_doneness`, since the definition check's `lowest_doneness` (`defcheck.c:1611`, the first value of the
  axis) means another thing (I8-7). `NAM014` for a `minDoneness` written twice is plan B1's and stays. (Settled by the
  brief's scope, the parts of I8-7 and I8-8 that change an output, U2, U6: a limit is reported, not answered "no", and
  the rule of the fewest changes: the ledger's answer at the limit is the one the recipes' results already show.)

### D12. One check of a default [decided]

- **Decision:** a default is checked for two questions, each in one place. Whether its names exist is answered at the
  load by `defcheck.c`'s `defaults` (`:646`–`:663` at the range start), as at writing, for the defaults of quantity and
  food types of parameters and of type fields, so `bundle` and the debug commands keep refusing an undefined name in a
  default. Whether its value fits the declared type is answered by one function of `decl.c`, `ozni_decl_default`, for
  each default of a parameter (of an action, a recipe, a variant) and of a type's field; it replaces `default_fits`'s
  caller `check_defaults` (`decl.c:407`–`:413`, called by `ozni_decl_check` at `:566`; `sema.c:9101` at writing), which
  checks parameters only. A type's field `avoid: [AllergenKind] = [wheet]` is then `TYP013 axisValue ["AllergenKind",
  "wheet"]` at `wheet`, as a parameter's default is (probe `oj/avoid`; nothing at writing, the findings' `p24`). An
  undefined name in a default stays reported once, by the load (probe: `NAM001` once at writing). The independent audit
  of the draft showed that removing the load's resolution would let `bundle` pack such a project. (Settled by the
  brief's scope, the two checks of a default (`defcheck.c:646`, `decl.c:407`), and U3.)
- Re-decided at P0-1 (2026-12-19): the fit has a second caller, at writing (`sema.c:7035`) as at the range start:
  `ozni_sema_eval_param` (`serve.c:741`) asks `ozni_sema_default_fits` (`serve.c:678`–`:690`) quietly, at `:786`,
  whether an entry's parameter takes its default, and binds it only if it does. That is the same question, so
  `ozni_decl_default` is the function `ozni_sema_default_fits` becomes, moved to `decl.c`, with two callers: the
  definition check of every default and the binding of a parameter's default; its line of `scripts/deciders.txt` says
  2 (D8, S17). Reason: a decider whose line says 1 while a second place asks the same question would leave the second
  way D8 exists to refuse; the alternative, a second function for the binding, is that second way.

### D13. The defaults of an options type's fields [decided]

- **Decision:** an options block reads a field it does not write from the nearest type that gives the field a default
  (its own type, then that type's parents, then `Options`), through the one function that reads an options value
  (`options_value`, a `static inline` of `sema_int.h:1005` that reads a block through `ozni_sema_block_value`,
  `config.c:200`); `options home` below then gives the same `SAF004` as `homeWritten`, and the diners it reads count as
  people (D9: `ozni_sema_people_differ` and the plates see one diner). A count of a type's default (`cooks: Count =
  2.5`) is read by the count function of D15 and D16 like a written one, and its diagnostic is at the default. (Decided
  by the owner, as recommended, 2026-12-17.)
- Measured at writing (the findings' `p24`, probe `oj/avoid`): `type HomeOptions : Options { diners: [Diner] =
  [Diner { allergies: [wheat] }] }` and `options home : HomeOptions {}` give `result ok` for a toast of naan, where
  `options homeWritten : HomeOptions { diners: [Diner { allergies: [wheat] }] }` gives `SAF004 allergen ["wheat",
  "t"]`: the options block reads a field it does not write from `Options`' own defaults, not from its type's. Plan 7's
  §8 handed it to the owner. At the range start the same (probe `oj/avoid` with `make bananaMilk` and a milk
  allergy: `home` gives `result ok`, `homeWritten` `SAF004 allergen ["milk", "drink"]`).
- **Reason:** a default written in a type is written, and dropping it is U5's breach; a diner list dropped in silence
  hides an allergy (U6).
- **Alternative (not taken):** leave it; a type's field default is checked (D12) but not applied, and §8 keeps naming
  it. No output of an input that writes no such default changes, but the safety gap stays open.
- **Tasks it changes:** P1-3.
- **Decision, taken again after P1-3 (2026-12-19, recommended; the owner can overturn it):** a field of a type that
  extends `Options` whose type holds a diner (`Diner`, a list or an optional of it, a type that extends `Diner`, or a
  type with such a field) and whose name is not `diners` is `dinersUnread` (SAF009), a fixed error at the field,
  judged once by `ozni_sema_check_diner_fields` (`config.c`), which the definition check (`ozni_decl_check`,
  `decl.c`) calls for each type. Reason: the language reads only `diners` for the allergies, so with D13 a misspelt
  `diner: [Diner] = [...]` is a field of its own, `options home : HomeOptions {}` reads `Options`' empty `diners`,
  and the defaulted diner's `SAF004` is lost with no diagnostic (`G-CORE-SAFETY-SWEEP`, mutant
  `options-typo:diners 1` of `safety/options-type-default`, `--entry dinner` and `--entry party`). It closes the gap
  as `SAF008` closes a broken declaration (plan B2): what the safety checks cannot read is an error, not a silence.
  Alternative (not taken): a line of `scripts/safety-sweep-exceptions.txt`; the gap is inside the safety criterion,
  so it is refused.

### D14. Names and keys without a fixed length [decided]

- **Decision:** no name or key of the core is composed in a fixed buffer whose overflow changes a result. The composed
  names (at the range start: a capitalized implicit type, `eval.c:880` and `plan.c:27`; a qualified member, `food.c:51`;
  a `Spec` type, `config.c:13` and `defs.c:851`; a field name, `config.c:317`, `require.c:60`, `eval.c:385`; a
  sub-reference, `eval.c:178`, whose `'0' + k` also breaks at the tenth part (`:184`); a prefixed name, `serve.c:811`; a
  unit's label, `plan.c:49`; a dimension's name, `units.c:222`; a type's name, `defs.c:802`, `:827`; a module's path,
  `resolve.c:405`, `:571`; a capitalized item, `resolve.c:1377`; the diagnostic's English name, `render.c:185`; the
  phrases' language, `bundle.c:733`; the writing's places are §3's) are composed in an `ozni_buf` or interned from parts
  by one helper of `intern.c`, `ozni_intern_join`, with no length limit. The conditions plan D kept on its keys of
  values (a cut whose text key would hold 512 bytes or more gets no identity, `text_key_len`, `plan.c:352`, tested at
  `:381`; a wash mark whose `TYPE/STATE` passes 256 bytes is keyed by its type alone, `wash_food_of`,
  `require.c:224`–`:231`; D's D15) are removed, so its pins `sched/cut-key-long` and `wash/food-key-long` change
  (§4.11). The lexer's small buffer (`lex.c:136`, which falls back to the arena) allocates from the arena always.
  (Settled by U5 and the brief's scope, which names the name buffers, and plan D's §4.9, which left the 512 and 256
  bytes to this plan; the lexer has no limit on a name's length, `core/src/limits.def`.)

### D15. The counts read from a quantity and their rows [decided]

- **Decision:** one function, `ozni_sema_count(sema *s, ozni_qty q, ozni_limit_id row, uint32_t *out)`, reads every
  count, and four rows join `core/src/limits.def`: `people` 9999, `kitchenUnits` 99 (the units of one kitchen tool or
  place, `count` × `burners`), `tableware` 9999 (the count of one entry of `tableware`, `allocate_vessels`,
  `serve.c:188`, which plates for as many people as `people` allows) and `cooks` 99. Past its row a count is `MAC005
  internalLimit [ROW, LIMIT]` (not relaxable, plan B2), and the run goes on with the count unknown: an entry of a
  kitchen gives no unit (a step that needs it is `KIT002` as for a kitchen without it), a tableware entry no plate, and
  the cooks the default of `Options` (1). `MAC005` stops no run (`limits.c:19`–`:30`). (Decided by the owner, as
  recommended, 2026-12-17.)
- Measured at writing, and again at the range start (the lines are the range start's): a tool's `count` is cast to 32
  bits (`add_kitchen_units`, `plan.c:748`; `allocate_vessels`, `serve.c:188`), so `count: 4294967297` is one board
  (the findings' `i01b`; probe `oj/count` at the range start: one `board#1`); a kitchen entry gets at most 99 units
  (`u < 100`, `plan.c:752`) whatever `count` × `burners` (`:750`) says; `cooks` is cast the same way (`count_cooks`,
  `plan.c:767`: `cooks: 100` and `--cooks 100` schedule 100 cooks, `cooks: 4294967297` one); `people` passes only below
  10,000 for the plates and below 100,000 for a choice (D9). The std types `count: Count in 0.. = 1`, `burners: Count
  in 1.. = 1` and `cooks: Count in 1.. = 1` (`stdlib/prelude.ozen:844`, `:854`, `:902`) bound them below and not
  above. The context marks a row in one bit of a `uint32_t` (`limits.c:17`, `static_assert(OZNI_LI_COUNT <= 32)`), so
  the four rows make 16 of 32.
- **Reason:** the values keep the range start's effective bounds where one exists (9,999 people for the plates, 99
  units), so no input under them changes; `cooks` and tableware had none but the 32-bit cast, and 99 matches the
  units a kitchen can give the cooks work on, 9,999 the plates of the most people.
- **Alternative (not taken):** lift the bounds: units and cooks grow as tables, and only a value that does not fit 32
  bits is an error. No row to choose, but a written `count: 100000` makes a schedule of 100,000 units, whose cost is
  the scheduler's fuel (`MAC001`) rather than a named limit.
- **Tasks it changes:** P2-2, P3-1.

### D16. A count that is not a whole number [decided]

- **Decision:** the count function of D15 refuses a value that is not a whole number with a new error,
  `TYP045 wholeCount [FIELD, VALUE]` ("FIELD counts things and takes a whole number, not VALUE"), at the value; the
  code is the next of `TYP` at the range start (`TYP044` if plan B2 adds `TYP043 foodArithmetic`, else `TYP043`),
  assigned at P0-1. (Decided by the owner, as recommended, 2026-12-17.)
- Re-decided at P0-1 (2026-12-19): plan B2 added `TYP043 foodArithmetic` (`core/src/diag_codes.def:174`, the last
  row of `TYP`; `core/src/diag_retired.def` retires no later `TYP`), and P1-4 appends D17's `kindCycle` before P3-1
  appends this code (D4), so `kindCycle` is `TYP044` and `wholeCount` `TYP045`. Reason: the registry is appended in
  the order of the commits (`G-CORE-DIAG-APPEND`), and numbering the codes in that order keeps the file's order the
  codes' order; the alternative, `TYP044` appended after `TYP045`, passes the lint but reads out of order in
  `reference/diagnostics.md`.
- Measured at writing (probe `oj/frac`), and again at the range start: `count: 1.5` is one board, `cooks: 2.5` and
  `--cooks 2.5` are one cook (`schedule … cooks=1`), and `people: 2.5` falls through to the diners or to one person,
  each with no diagnostic (`den == 1` tests, `plan.c:748`, `:767`, `serve.c:107`; `plan.c:637`, `:654`,
  `sema.c:6355` at writing).
- **Reason:** U5: a written 1.5 becomes 1 with no word; the types say `Count`, which is a dimension and takes 1.5, so
  the check of the type cannot say it.
- **Alternative (not taken):** leave fractions as they are and name them in §8. No new code, no change of an input
  that writes a whole number.
- **Tasks it changes:** P3-1.

### D17. A cycle of kinds named [decided]

- **Decision:** a cycle among the parents of traits, kinds and types (`trait A : B`, `trait B : A`; `trait A : A`; `kind
  KA : KB`, `kind KB : KA`; `type TA : TB`, `type TB : TA`; a cycle of three; a cycle across two modules or a package)
  is a new error, `TYP044 kindCycle [NAME, …, NAME]`, the names of the cycle from its first declaration by position (the
  file's order of the load, then the offset) and back to it, at that declaration, reported once per cycle by the load
  (as `TYP004 unitCycle` names a cycle of units, `report_cycle`, `units.c:389`–`:411`); the walks of the parents
  (`defcheck.c`'s two `descends`, `:767` and `:1593`, and `ozni_sema_decl_has_trait`, `food.c:790`) stop at a
  declaration of a cycle without `MAC005 typeDepth`. A chain of parents deeper than `typeDepth` (32) and with no cycle
  keeps its `MAC005` (`limits/internal-typeDepth-over` unchanged). The code was to follow D16's `wholeCount`; it is
  `TYP044`, the next of `TYP` at the range start, since P1-4 comes before P3-1 (re-decided at P0-1, D16). At writing a
  cycle is `MAC005 internalLimit ["typeDepth", "32"]` at `1:1` and nothing else (L3, probe `oj/typecycle`, the findings'
  `p04`; the audit's probe gives the same for kinds, types and a cycle of three); at the range start the same when a
  walk reaches the cycle (an ingredient of trait `A`), and a cycle that no declaration reaches gives nothing at all
  (`result ok`), so only a check at the load, not a walk, can name it; a cycle of ingredients is `TYP029
  declarationKind` already and stays so. (Settled by the brief's scope, a cycle named by a diagnostic of its own, and
  the form of `unitCycle`.)

### D18. Arrays bounded by a literal [decided]

- **Decision:** a standing lint `G-CORE-BOUNDS` (`scripts/rules_core.py bounds`, gate `lint`) refuses, in `core/src`,
  an array whose bound is a literal above 8, except the digits of a 64-bit integer, written with the constant
  `OZNI_U64_DIGITS` (20, `buf.h`); an array bounded by a row's constant (`OZNI_LV_actionParams`) passes. A parameter
  declared as an array counts too (plan D's `ozni_u64_digits(char out[20], …)` becomes `out[OZNI_U64_DIGITS]`). The
  lint ties an array to its row and no more: that each such array is guarded before it overflows is P3-3's review of
  each array, with a golden where an input can reach the row (`G-CORE-LIMIT-PAIRS` proves one `MAC005` per row, not
  every array's guard). Every array of the inventory is changed by P3-3 to one of the three forms (a row's constant,
  the digits constant, or a table that grows), with no file of exceptions. (Decided by the owner, as recommended,
  2026-12-17.)
- Measured at writing (probe `oj/arrays`): 128 arrays of `core/src` have a literal bound above 8 (`char buf[256]`,
  `ozni_ival frac[16]`, `position ps[64]`, `ozni_str args[32]`, …); some are guarded by a row of `limits.def` written
  as a number (`value params[32]` beside `actionParams` 32), some fall back in silence (`frac[16]`: a `contains` of 17
  items has no property, `sema.c:1101`; `args[32]`: a cycle of 33 units is named by its first 32), and some are digit
  buffers (`char num[24]`). At the range start the same pattern finds 116 (P3-3 takes the inventory again with the
  lint's first run): plan D's `ozni_u64_digits` made the digit buffers `char num[20]` and `char out[20]` (18 lines with
  `[20]`, `buf.h:21` among them); `frac[16]` is `contains_prop`'s (`food.c:448`, the test `n == 16` at `:458`);
  `args[32]` is `report_cycle`'s in `units.c:400` and in `resolve.c:748`; and the part `unitset` holds
  `unit_stack[256]` (`sema_int.h:251`) beside the row `unitDepth` 256.
- **Reason:** a literal bound is the form every silent limit of the findings took; a rule on the form, not on a list,
  holds the next one.
- **Alternative (not taken):** change only the arrays the findings name (`frac[16]`, `args[32]` of the unit cycle, the
  name buffers of D14) and add no lint; fewer edits, but a new literal bound passes unseen.
- **Tasks it changes:** P3-3.

### D19. One writer of a JSON string [decided]

- **Decision:** `ozni_buf_json` (`core/src/buf.c:67` at the range start, `:63` at writing: `\"`, `\\`, and every other
  character below U+0020 as `\u00XX`) is the one writer of a JSON string: `jstr` (`defs.c:16`, which writes `\n` and
  `\t` as two-character escapes) and `put_json_str` (`plan_out.c:28`, which escapes nothing) are removed and their
  callers call it, and the text diagnostics' `args=[…]` and `fixes=[…]` (`render.c:161`, `:179`, which use
  `ozni_buf_quoted`) are written by it, since they are JSON arrays: `scripts/check-format-same.py:102`–`:104` decodes
  them with `json.JSONDecoder`. `ozni_buf_quoted` (`buf.c:52`, `\"`, `\\` and `\n`) stays for the jobs it is right for,
  an Ozen string literal: the one `bundle` writes into a source (`bundle.c:331`, `:493`–`:518`, `:661`–`:684`) and the
  one `debug ast` prints for a string node and a bundle's `from` (`render.c:354`, `:371`; the goldens
  `syntax/multiline-string` and `decl/phrases` print through it and do not change); it is renamed
  `ozni_buf_ozen_string`. `G-CORE-WRITERS` (plan D) gains a rule: no function of `core/src` outside `buf.c` writes the
  escape of a quote or of a control character, in a string (`"\\\""`, `"\\u00`) or in a character array (`{'\\', 'u'`,
  `{'\\', ch}`, `'\\', (char)`). (Settled by plan D's §4.9, which left the four writers to this plan, and U2: one string
  prints the same in every output; `ozni_buf_json`'s form is the one most JSON outputs already print (the IR, the record
  and the schedule's names), so it changes the fewest outputs; P4-1 counts the outputs each form would change and writes
  the numbers in its commit message.)
- Re-decided at P4-1 (2026-12-19): the one writer `ozni_buf_json` writes `\"`, `\\`, a line break as `\n`, a tab as
  `\t` and every other character below U+0020 as `\u00XX` (the form `jstr` wrote), not a line break and a tab as
  `\u000a` and `\u0009`. Reason: D19's own measure, the form that changes the fewest outputs. Over `G-OJ-SAME`'s
  89,881 runs with the earlier tasks' lines of §9, the `\u00XX` form changed 2,309 runs of 1,992 existing contexts
  (every `--emit types` run, since the std's kitchen `places` type spans four lines, and the definitions of written
  text with a line break or a tab), and this form changes no existing run, only the runs of P4-1's new goldens: no IR,
  record or schedule output of the comparison holds a line break or a tab, so the form those outputs printed with
  `ozni_buf_json` never showed, while the definitions and the types printed `jstr`'s. Both forms are JSON, and the text
  diagnostics' `args=[…]` decode with `json.JSONDecoder` in either. S50 and S51 are unchanged in intent (the text
  output writes a tab `\t` where it wrote it raw); S52 becomes a pin of the definitions' `\n` and `\t`, which the one
  writer keeps (golden `decl/annotation-escapes`).

### D20. The heating steps declare the temperature they leave (L8) [decided]

- **Decision:** the std's actions that cook a food over a heat source, the seven whose output sets `doneness` and
  whose `uses` (the action's own or one of its variants') names `HeatSource` (`simmer`, `boil`, `boilFromCold`,
  `parboil`, `fry`, `deepFry`, `cookRice`; `cookRice` writes `uses` in its variants, and its variant `cooker` uses
  `RiceCooking`, but its one output line is the action's), add `temp: hot` to their output; `boilWater` keeps `temp:
  boiling`, `warm` keeps `temp: warm`, and `dissolve` (which sets no `doneness`) is unchanged. A standing lint
  `G-STD-HEAT-TEMP` (`scripts/rules_docs.py heat-temp`, gate `lint`, no build) refuses an action of
  `stdlib/prelude.ozen` whose output sets `doneness` and whose `uses`, or one of whose variants' `uses`, names
  `HeatSource`, but whose output does not set `temp`. `reference/language.md` (the table of `temp`'s actions and the paragraph of
  `serve:`) and `docs/concept.md` (the reason of `serve:`) say it. (Decided by the owner, as recommended, 2026-12-17.)
- Re-checked at P0-1 (2026-12-19): plan G moved the paragraphs (the table of the axes, `reference/language.md:414`,
  names `temp`'s actions `chill`, `freeze`, `warm` and `boilWater`; the sentence on the cooking steps is `:910`; the
  reason of `serve:` is `docs/concept.md:279`, in "A dish is a type"). `reference/std.md`, which
  `tools/refgen/refgen.py` generates from `debug definitions` (at writing too), prints each action's signature with
  its output (`## \`simmer\``, `:496`–`:499`), so the change also generates it again (`G-DOCS-REFERENCE`,
  `refgen.py --check`), which the decision did not name. The decision holds: the seven actions and their outputs are
  the writing's (`stdlib/prelude.ozen:709`–`:757`).
- Measured at writing (the findings' `p08`, probe `oj/temp`): `simmer([water, sliced], 15 min)` leaves `Water` with no
  `temp` and the onion `doneness: done` only; `reference/language.md:589` (`:910` at the range start) says "`simmer`,
  `fry` and the other steps that cook a food do not change its `temp`". A project's action whose output is `x<doneness:
  done, temp: hot>` already sets `temp: hot` on every leaf that has the axis (`Mixture<contains Water<temp: hot>,
  contains Onion<…, temp: hot>>`), so the change needs no core code.
- **Reason:** it is a declared result, as `chill` declares `chilled`, in the ledger and not a prediction (the layer
  rule); every leaf of a heated pot is hot, so the axis is set on every leaf that has it, liquids included; the value
  `hot` is the one level the std has between `warm` and `boiling`.
- **Alternatives (not taken):** the liquids only (a heated solid keeps its `temp`): the output of an action cannot name
  the leaves of one trait, so it needs a new form of the language, outside this plan's boundary. `boiling` for the
  actions in water (`boil`, `boilFromCold`, `parboil`, `simmer`) and `hot` for the others: closer for a pot at a boil,
  but `simmer` is below a boil and `boil` drains its water (`separates: water`), so the food left is hot, not boiling.
- **Tasks it changes:** P4-2.
- **Re-decided at P4-2 (2026-12-19, recommended; the owner can overturn it): not carried out.** Declaring `temp: hot` in the seven heating actions makes every heating step reach every food that has the axis `temp`, which is almost every food of the std, so judgments change that §4 did not predict, some of them wrong for a cook: a heating step's `TYP027 effectLost` all but goes (`fry` of lettuce, salt or oil; `simmer` of water), and since a step's requirement is checked on every ingredient its effects reach, `cookRice([soaked, salt], water)` asks for soaked salt (`TYP006`); the `crack` fix of `fry(combine([egg, oil]))` goes; a declared `contains Water<temp: boiling>` after a simmer is `TYP026`. A scratch branch made P4-2 in full (141 goldens' outputs, the lint `G-STD-HEAT-TEMP`, the breaks S56–S62, `G-OJ-SAME` at 0 differ with 843 lines of §9) and is not taken. The language keeps the range start's rule (a heating step leaves `temp` as it was, `reference/language.md`), and the ways to have heated foods hot without the wrong judgments (the reach, `effectLost` and the requirements' targets counting no `temp`; a heated `temp` written as a side effect; liquids only) are §8's item for the owner. S56–S62 and `G-STD-HEAT-TEMP` are not built.

### D21. What plan D left for plan E [decided]

- **Decision:** P0-1 reads plan D's §4.9 at plan D's end (`git show END^:plans/ozen-core-split.md`, `END` the commit
  that moved D's file to `plans/README.md`) and each item it names for plan E is in this plan's scope or named in §1's
  "Out of scope" with its reason. At writing D's §4.9 names: the four string writers (D19), the definition checks the
  two checkers make twice (D11, D12), the move of `ozni_defcheck` out of `ozni_project_load` (D6: the recommended form
  keeps it in the load and moves the units there instead), and the 512 and 256 bytes of its keys (D14); and the calls
  of `eval_entry` that D's P3-4 left out of the layers' order, if any, which P0-1 adds to Phase 4 as tasks of their
  own when they change an output and to §1's "Out of scope" otherwise. (Settled by the brief, which puts in plan E's scope every item plan D's §4.9
  leaves to E because it changes an output.)
- Re-decided at P0-1 (2026-12-19), from plan D's §4.9 as its last commit of code leaves it (`3e7433d5`; D's end commit
  moves the file and changes no code) and plan C's §9 (`git show d617d995^:plans/ozen-cli-entries.md`):
  - The four writers (D19), the two definition checks of `minDoneness` (`defcheck.c:1611`–`:1708`,
    `ledger.c:770`–`:864`; D11) and of the defaults (`defcheck.c:646`, `decl.c:407`; D12), `ozni_defcheck` in
    `ozni_project_load` (D6), and the 512 and 256 bytes (`text_key_len`, `wash_food_of`; D14) are in scope as written.
  - D's P3-4 left one call of `eval_entry` out of the layers' order: `ozni_limit_steps` (`run.c:95`), after
    `ozni_sema_schedule_entry` (`run.c:92`, `plan.c:1528`), whose own work counts in the steps; called at the end of
    `ozni_sema_schedule_entry` the outputs are the same (D measured `0 differ`). It changes no output, so the rule
    above would put it out of scope; it is P4-3, a task of its own, instead. Reason: D left it to this plan by name,
    the move is one call in `plan.c` and one in `run.c`, and out of scope it would keep `eval_entry`'s one late call
    with no plan to move it; the task's done condition is `G-OJ-SAME` with no line of §9 for it.
  - Plan C handed on `core/src/levels.c`'s 64-bit mask of the command line's fixed levels (`fixed_levels`,
    `:462`–`:466`, `by < 64`): a SAF selector given as the 65th or a later level name keeps SAF's severity but prints
    no `SAF002 fixedSeverity` line, a silent drop of U5. It is in scope: S80 and P3-3, where the mask becomes a table
    that grows with the level names (D18's third form). Reason: it is the one silent limit an earlier plan handed to
    this plan's judgment of limits; the alternative, a row of `limits.def` for the level names, would refuse a command
    line that plan C accepts (C's S66).

### D22. The end [decided]

- **Decision:** the end commit records the result in §9, moves this file to a line of `plans/README.md` and removes the
  overview item; the plan has no `plan:` row (D3, re-decided at P0-1: `G-CORE-BOUNDS` of D18 and `G-STD-HEAT-TEMP`
  of D20 are `lint` rows from their tasks); the `G-OJ-*` goals leave with the file. (Settled by the overview's Plans.)

---
## 3. Facts (2026-12-17, at writing, `HEAD` `7afe2769`; taken again by P0-1 at the range start, 2026-12-19)

- **At the range start** (P0-1, 2026-12-19, taken at `3e7433d5`, plan D's last commit of code; D's end commit, which
  records it and moves its file, changes no code, and the range start of §9 has the same code): plans A, G, B1, B2, C
  and D have ended and `v0.9.0` is the newest tag (`ozen 0.9.0`, the std `0.9.0`, the estimates `0.5.0`). The facts
  below are the range start's, taken with `scripts/build-core.sh` (the four configurations build: `core-build: 4
  configs of 4 listed, 0 failed`) on copies of the inputs in a scratch folder; where a number moved, the writing's
  (`7afe2769`, `ozen 0.8.0`, the estimates `0.4.0`) follows it. The line numbers of §2, §3, §4 and §6 are the range
  start's but where a sentence says "at writing", and each task finds a place by its name. Every probe of the writing
  that §2 and §4 rely on gives the same at the range start but one (`oj/typecycle`, below); the outputs of a probe
  whose input changed are the range start's. What moved since the writing: plan D split `sema.c` into the files of its
  §4.3 (`units.c`, `food.c`, `ir_record.c`, `ledger.c`, `allergen.c`, `config.c`, `require.c`, `call.c`, `eval.c`,
  `serve.c`, `dish.c`, `record.c`, `decl.c`, `entry.c`, `sema.c`) and `struct sema` into the parts of its §4.4
  (`eval`, `unitset`, `config`, `irb`, `recs`, `asks`, `plates`, `washing`, `settled`, `sched`, `outputs`,
  `narration`), so `s->in_decl` is `s->eval.in_decl` and `s->servings` `s->eval.servings`; it made the definition
  checks that need the check's state one entry, `ozni_decl_check` (a line of `scripts/deciders.txt`), the field names
  identifiers (`OZNI_F_*`, `fields.def`'s seventh column, `ozni_field_id`), the decimal digits one function
  (`ozni_u64_digits(char out[20], …)`, `buf.c`) and the JSON names one (`ozni_out_json_name`, `ir_out.c`), and it left
  the standing lints `G-CORE-WRITERS`, `G-CORE-FIELD-NAMES`, `G-CORE-SIZE`, `G-CORE-INCLUDES` and `G-CORE-LAYERS`' part
  rules (`reach`, `write`); plan B2 added `TYP043 foodArithmetic` and removed the allergens' text buffers; plan C made
  the command's flags one registry (`cli/src/flags.def`, `G-CLI-FLAGS`) and handed on `levels.c`'s 64-bit mask (D21);
  plan G moved the paragraphs of the documents D20 changes. Plan A's goals this plan uses (D3): `G-CORE-SPEED`,
  `G-REPO-PUBLIC`, the comparison's summary line `compare: N contexts, M runs, D differ, K allowed, S stale, P% allowed`
  with its refusal of a `--changed` line of every context that has no rule, and a line of
  `scripts/red-first-exceptions.txt` as `SHA cannot fail first because REASON`; a goal of a plan gate carries the
  plan's prefix (`scripts/check-gates.py lists`).
- **Units, two resolutions** (I8-2): the recipes' check resolves a unit to a factor and a vector of dimensions
  (`unit_path`, `units.c:271`–`:312`; `unit_resolve`, `:413`–`:478`; the table built by `ozni_sema_build_units`,
  `:480`–`:532`, at `run.c:137` for the std and `:158` for a project, after the definition checks), into the part
  `unitset` (`sema_units`, `sema_int.h:247`–`:254`). The definition checks resolve it again (`defcheck.c:890`–`:994`):
  a `dimension` of at most 8 names (`:890`–`:894`; a ninth is dropped, `:970`), and a unit's dimension taken from its
  written `: Dimension` only (`unit_dimension`, `:936`–`:946`). `ozni_project_find_unit` (`resolve.c:1986`) has two
  callers, `units.c:260` (`unit_lookup`) and `defcheck.c:928` (`unit_named`). `ozni_defcheck_quantity`
  (`defcheck.c:996`) is called by the definition checks through `quantity` (`:1024`; called at `:578`, `:1113`,
  `:1349`, `:1779`) and by the estimates' data check (`estimate_check.c:127`, `:344`). The estimates' data check runs
  in the std's path at `check.c:74` (after `ozni_defcheck` at `:73`, before `ozni_sema_std` at `:75`) and in a
  project's at `run.c:164` (after the table, only with the estimates on, `:163`); a project's `ozni_defcheck` runs at
  the end of `ozni_project_load` (`resolve.c:1897`).
- **The effect** (probes `oj/i03`, `oj/propunit`, at the range start): with `unit lump = 100 g`, a `heatUp: 2..4 lump`
  passes the data check and the step gets `info ASM010 estimatedDuration ["stewAlone", "680..1120 s", "heating"]`
  where `heatUp: 2..4 min` gives `600..960 s` (200..400 g added as seconds; the writing's input gave `["simmer",
  "260..520 s", "heating"]`), while `heatUp: 2..4 g` gets `warning EST004 estimatesFieldType ["heatUp", "Time",
  "Mass"]` and the step `SCH012 durationUnknown`; with `unit stick = 1 min`, an ingredient's `props { unitWeight: 2
  stick }` passes, while with `unit tick : Time = 1 min` `unitWeight: 2 tick` gets `TYP001 dimension ["Time",
  "Mass/Count"]`. The recipes' check knows `stick`'s dimension: a pot's `capacity: 3 stick` with `unit stick = 100 g`
  is `TYP001 ["Mass", "Volume"]` (the findings' `i02`). `heating_model` (`estimate.c:187`–`:203`) adds `heatUp`
  scaled and `soften` with no dimension test; the values the models read pass `ozni_estimate_value`, a decider of
  `scripts/deciders.txt` (3 callers).
- **People, three counts** (I8-3): `plate_people` (`serve.c:103`–`:121`) reads `people`, the entry's `servings`, the
  options' `servings` and the diners, each only when it is a whole number above 0 and below 10,000, and else 1;
  `plate_share` (`serve.c:404`–`:413`) reads `people` or `servings` with no bound; a choice's even split
  (`ozni_sema_eval_choose`, `dish.c:915`–`:920`) reads `people` below 100,000, else 1. Probe `oj/ppl` at the range
  start (`menu dinner(people: N)` with two soup bowls): `people: 9999` gives `KIT003 vesselShortage ["SoupBowl",
  "9999", "2"]`; `people: 10000` gives nothing (the findings' `i06`); `people: 2.5` gives nothing. The literal
  `"people"` is in the core 7 times (`serve.c` 5, `dish.c` 2; 5 of them `ozni_sema_intern(s, "people", 6)`), as in the
  writing's `sema.c`.
- **Built-ins, two typings** (I8-6, L6): `builtins.def` has 7 rows (`ceil`, `floor`, `min`, `max`, `len`, `volume`,
  `split`) with a count and two sorts; `builtin_named` (`eval.c:412`–`:424`, over the `static` table of the type
  `builtin`, `:406`–`:410`) reads it for the call's check (`eval_builtin`, `:426`–`:536`), which reports `NAM012` and
  `NAM013` except inside a declaration (`if (s->eval.in_decl) continue;`, `:448`). The typing of a `takes`
  (`takes_type_of`, `decl.c:28`–`:84`) names the built-ins as text (`str_is(fn, "min")`, …) and checks no arity. Probe
  `oj/p06` at the range start: `takes ceil(wait, wait, wait)` gives nothing, while `ceil(2 min, 3 min)` in a recipe is
  `NAM012 arity ["ceil"]` at the second argument (the findings' `i07`); `takes 1 min * ceil(2.5, foo: 1)` gives
  nothing and the recipe's `ceil(2.5, foo: 1)` `NAM013 ["ceil", "foo"]`; `takes max(wait)` gives `TYP001 dimension
  ["max(wait)", "Time"]` (the findings' `p06`). 11 lines of `core/src` compare a built-in's name as text
  (`str_is(name|fn, "…")`: `eval.c` 7, `decl.c` 4).
- **`minDoneness`, two rules** (I8-7): the definition check (`defcheck.c:1611`–`:1708`: `lowest_doneness`,
  `written_doneness`, `cooked_only`, `contains_cooked`, `min_doneness`) and the ledger (`ledger.c:770`–`:864`:
  `doneness_rank`, `cand_written_min`, `cand_min_doneness`, `ozni_sema_min_doneness`). At a `contains` deeper than
  `containsDepth` (8) the first answers "no" (`:1665`–`:1667`) and the second reports `MAC005` (`:824`–`:826`). Probe
  `oj/contains10` at the range start (`C0` a `Hazard` meat, `C1` to `C10` each containing the one below, none with
  `doneness`): `TYP013 axisValue ["doneness", "done"]` at `C1` to `C9` and none at `C10`, under `check` and `debug
  definitions`, and no `MAC005` when no recipe uses `C10`. A second `lowest_doneness` (`require.c:206`–`:220`) gives
  the lowest doneness among a food's leaves.
- **Defaults, two checks** (I8-8): `defcheck.c`'s `defaults` (`:646`–`:663`) resolves the names of the defaults of
  parameters and type fields whose type is a quantity or a food; `check_defaults` (`decl.c:407`–`:413`, called by
  `ozni_decl_check` at `:566`) calls `ozni_sema_default_fits` (`serve.c:678`–`:690`) for parameters only, and
  `ozni_sema_eval_param` (`serve.c:741`) calls it again, quietly, at `:786`, to decide whether an entry's parameter
  takes its default (D12). Probe `oj/avoid` at the range start: an action's `n: AllergenKind = wheet` is `TYP013
  axisValue ["AllergenKind", "wheet"]`; a type's field `avoid: [AllergenKind] = [wheet]` gives nothing; an options
  block of a type whose `diners` has a default reads `Options`' default instead (`home` `result ok`, `homeWritten`
  `SAF004 allergen ["milk", "drink"]`; the findings' `p24`). The options' values are read by `options_value`
  (`sema_int.h:1005`, `static inline`) through `ozni_sema_block_value` (`config.c:200`), and the diners by
  `ozni_sema_diners_list` (`config.c:237`).
- **Limits** (I8-9, L3): `limits.def` has 12 rows; `G-CORE-LIMIT-PAIRS` (`scripts/check-limit-pairs.py`, CI `checks`)
  wants `tests/golden/limits/internal-ROW-exact.ozen` and `-over.ozen` for each row not bound by an enum of
  `scripts/limit-bounds.txt` (`allergens` is), the `-over` run with `MAC005 internalLimit ["ROW"` and the `-exact` run
  without it, so a new row needs its pair and nothing else (`limit-pairs: 20 pairs, 1 excused, 0 not exact, 0 stale`).
  `ozni_limit_hit` (`limits.c:19`–`:30`) reports a row once per run at `1:1` and marks it in one bit of a `uint32_t`
  (`static_assert(OZNI_LI_COUNT <= 32)`, `:17`). A tool's `count` is cast to 32 bits (`plan.c:748`, `serve.c:188`) and a
  kitchen entry gives at most 99 units (`u < 100`, `plan.c:752`): probe `oj/count` at the range start, `count:
  4294967297` is one board (the findings' `i01b`), and `count: 1.5` one board (probe `oj/frac`); `cooks` is cast at
  `plan.c:767` (`count_cooks`), and `cooks: 2.5` and `--cooks 2.5` schedule one cook, `cooks: 100` and `--cooks 100` 100
  cooks, `cooks: 4294967297` one. The pattern of probe `oj/arrays` over the declarations finds 116 arrays of `core/src`
  with a literal bound above 8 (128 at writing with the same pattern), 20 of them `char` buffers named `buf`, `name`,
  `tmp`, `small` or `mid` of 32 bytes or more that compose a name and give up in silence when it does not fit
  (`eval.c:178`, `:385`, `:880`; `food.c:51`; `config.c:13`, `:317`; `require.c:60`; `serve.c:811`; `units.c:222`;
  `plan.c:27`, `:49`; `defs.c:802`, `:827`, `:851`; `resolve.c:405`, `:571`, `:1377`; `render.c:185`; `bundle.c:733`;
  `lex.c:136`); the four of the writing that plans B2 and D replaced (`plan.c:188`, `:334`, `sema.c:3588`, `:3627`) are
  gone. A `contains` of more than 16 items has no property (`frac[16]`, `contains_prop`, `food.c:448`–`:458`); a unit
  cycle is named by at most 32 names (`args[32]`, `units.c:400`). A trait cycle that a walk reaches (an ingredient of
  the trait) is `MAC005 internalLimit ["typeDepth", "32"]` at `1:1` and nothing more (probe `oj/typecycle`; the
  findings' `p04`), and at the range start a cycle that no declaration reaches gives nothing at all (`result ok`); a
  cycle of ingredients is `TYP029 declarationKind` already, since an ingredient is not a parent (probe `oj/kindcycle`,
  at writing). `repeat 100001` and `repeat 2.5` are `TYP015 type ["Count", "Range"]` (probe `oj/rep`, at writing; the
  bound is `count_of`'s, `eval.c:1143`–`:1155`). `levels.c:462`–`:466` marks the command line's fixed levels in a
  `uint64_t` (`by < 64`), so a 65th level name gets no `SAF002` (plan C, D21). Walks of the syntax tree stop at a depth
  of 256 or 512 with no diagnostic (`decl.c:369`, `:402`, `:460`, `:504`; `defcheck.c:514`, `:1540`; `entry.c:19`;
  `state.c:2061`, `:2068`); the parser refuses a nesting deeper than `--max-depth` (256 by default, `ctx.c:5`;
  `parse.c:182`–`:187`), so only a larger `--max-depth` reaches them, and they are not arrays, which D18 covers.
- **Writers** (plan D's §4.9): `ozni_buf_json` (`buf.c:67`) writes `\"`, `\\` and other controls as `\u00XX`;
  `ozni_buf_quoted` (`buf.c:52`) writes `\"`, `\\` and `\n` and leaves other controls raw, and is used by the text
  diagnostics (`render.c:161`, `:179`), by `debug ast` for a string node and a bundle's `from` (`:354`, `:371`) and by
  `bundle` (8 calls, Ozen source: `bundle.c:331`, `:493`–`:518`, `:661`–`:684`); `jstr` (`defs.c:16`–`:42`) writes
  `\n` and `\t` short; `put_json_str` (`plan_out.c:28`) escapes nothing (33 calls of the two: `defs.c` 10,
  `plan_out.c` 23; 35 at writing). The lexer reads `\"`, `\\` and `\n` in a string and a raw tab, and a `"""` string
  holds raw line breaks (`lex.c:150`–`:199`); the goldens `syntax/multiline-string` and `decl/phrases` hold such
  strings and run `debug ast`. `scripts/check-format-same.py:102`–`:104` decodes the text diagnostics' `args=[…]` as
  JSON. `G-CORE-WRITERS` (plan D, `scripts/rules_core.py writers`, gate `lint`) compares each function of the output
  layer with `ozni_out_json_name` and refuses a digit loop outside `buf.c` (`writers: 163 items, 0 failed`); D19's
  escape rule joins it.
- **Temperature** (L8): the std's `axis temp : level { frozen, chilled, room, warm, hot, boiling }`
  (`stdlib/prelude.ozen:28`); the actions that set `temp` are `boilWater` (`boiling`, `:758`), `warm` (`:767`),
  `chill` (`:802`) and `freeze` (`:806`); the seven that set `doneness` over a heat source are `cookRice` (`:709`),
  `fry` (`:727`), `simmer` (`:732`), `deepFry` (`:737`), `boil` (`:743`), `boilFromCold` (`:748`) and `parboil`
  (`:753`). 734 of the 2,061 tracked inputs of `tests/golden` and `samples` call one of the seven (`\b(NAME)\(` over the
  `.ozen` files; 725 of 1,894 at writing with the same pattern, given as 735 there). `reference/language.md:414`
  lists the actions that change `temp`, `:910` says the cooking steps do not, and `docs/concept.md:279` (in "A dish
  is a type") gives the reason `serve:` takes only `chilled` and `frozen`; `reference/std.md`, generated by
  `tools/refgen/refgen.py` from `debug definitions` (`G-DOCS-REFERENCE`), prints each action's output (`:496`–`:499`
  for `simmer`). `debug steps` and `debug ir` print the states of a step's types; the JSON IR (`--emit ir,types`) and
  the record print a type without its states (probe `oj/temp` and the audit's probe, at writing). Of the golden
  outputs, 64 hold a line of a heating step with `doneness: done` or `par`, and 153 hold `doneness: done` or `par`
  (152 at writing).
- **The readers of a count and of people**: `count` of a tool or place (`plan.c:748`, `add_kitchen_units`) and of
  tableware (`serve.c:188`, `allocate_vessels`), `burners` (`plan.c:750`), `cooks` (`plan.c:767`), `people`
  (`serve.c:106`, `:409`, `:726`; `dish.c:471`, `:916`). The command's `--cooks N` and `-s N`
  (`cli/src/flags.def:57`–`:58`) make an options block with `cooks: N` or `servings: N` (printed as `<options>`).
  `MAC005` of a row does not stop the run: `ozni_limit_hit` (`limits.c:19`–`:30`) adds the diagnostic and marks the row;
  `c->limit_hit`, which `check.c:72` and `:79` read, is set only by the fuel, depth and node limits (`limits.c:40`,
  `sema.c:82`, `resolve.c:1058`, `:1298`, `parse.c:69`).
- **The load's readers**: `bundle` runs `ozni_project_load` and packs a project only when the load has no error
  (`bundle.c:552`–`:553`); `debug definitions`, `debug modules` and `debug entry` print the load's diagnostics
  (`check.c:105`–`:110`).
- **The definitions' output**: `defs.c:423`–`:430` prints a unit's `"dimension"` only when the unit writes `:
  Dimension`. `scripts/ledger-functions.txt` wants `cand_min_doneness` in `ledger.c` with the role `default` (the one
  reader of `Hazard` for `minDoneness`'s default), defined in no other file of the check that includes `sema_int.h`,
  which `G-CORE-LEDGER` counts. `resolve.c:968`–`:980` reads `builtins.def` with an X macro of four arguments
  (`is_builtin`). `G-CORE-TABLES`' pass line is `^tables: 12 tables, ([1-9][0-9]*) rows, 0 differences$` (`tables: 12
  tables, 199 rows, 0 differences`; `10 tables` at writing).
- **The registry of a new code**: `core/src/diag_codes.def` (append after the category's last; `TYP043
  foodArithmetic`, which plan B2 added, and `NAM024` are the last at the range start), `core/tests/diag-names.txt`,
  `phrases/en.ftl`, `phrases/ja.ftl`, `renderers/lib/names.mjs` and the generated `reference/diagnostics.md` and
  `reference/ai-guide.md`, which `G-CORE-DIAG-REGISTRY` and `G-CORE-DIAG-APPEND` check; `G-CORE-DIAG-APPEND` refuses a
  code inserted before a later code of its category, so the codes are numbered in the order of their tasks (D16).
- **The gate's tools**: `scripts/deciders.txt` has two lines (`ozni_estimate_value 3`, and `ozni_decl_check 2`, which
  plan D added), read by `G-CORE-LAYERS`' rule `calls` (`scripts/check-layers.py:306`–`:322`; `layers: 94 files, 4616
  edges, 0 findings, 0 malformed`), which counts the calls in the `.c` files with the preprocessor's lines removed;
  `scripts/check-tables.py` (`G-CORE-TABLES`) reads the core's tables; `scripts/rules_core.py` and
  `scripts/rules_docs.py` hold the lints with their self-tests in `scripts/test-rules-core.sh` and
  `scripts/test-rules-docs.sh`. A new function reads a field of `fields.def` by its identifier (`OZNI_F_*`,
  `FIELD(ID)`), since `G-CORE-FIELD-NAMES` refuses a field's name as a literal given to an accessor; `G-CORE-SIZE`
  caps a `.c` file at 2,500 lines (the longest: `parse.c` 2,442, `resolve.c` 2,264, `state.c` 2,087, `defcheck.c`
  1,949). `scripts/goals.sh --lint` runs 55 goals in about 7.9 s at a load average near 6 (`lint: 55 goals, 7918
  ms`; Q12's budget is 10 s, which plan D measured passed under a heavy load).
- **The plan's goals at the range start** (§5's blocks with `START` set to `HEAD`, the comparisons against
  themselves): `G-OJ-ONE` `one: 7 11 5 1 6 33 20 2 9` (at writing, on `7afe2769`, `one: 7 11 5 1 6 35 24 2 9`: `f`
  has two calls of `put_json_str` fewer after plan D's P4-1, `g` four buffers fewer after plans B2 and D, and `i`
  counts the same nine readers with the pattern re-read for plan D's names, D3; the writing's pattern gives 7);
  `G-OJ-SURFACE` `surface: 0 0 0 0`; `G-OJ-SAME` `compare: 2922 contexts, 87271 runs, 0 differ, 0 allowed, 0 stale,
  0.0% allowed`; `G-OJ-LINT` exit 0 with no `FAIL` line; `G-OJ-LINT-TIME` `lint-time: ok`; `G-CORE-SPEED` `goal
  G-CORE-SPEED: pass` (`speed: 3 items, 0 failed`). `G-OJ-CI` and `G-REPO-PUBLIC` run from P0-2: the range start's code
  was not pushed when P0-1 took these, and `G-REPO-PUBLIC` over an empty range fails ("examined nothing").
- **Found by P1-1.**
  - §3.1's confirmation for P1-1: at the range start the unit diagnostics (`TYP004 unitCycle`, `TYP005 baseUnitChanged`,
    `TYP001` of a unit's value, and `MAC005 internalLimit` of `dimensions` and `unitDepth`) were reported only by the
    recipes' check (`ozni_sema_build_units`, called at `run.c:137` for the std and `:158` for a project), so `debug
    definitions`, `debug entry` and `render` of an input with such an error printed the definitions, the entry or
    `NAM010 noEntry`. The goldens whose outputs changed under those commands: `dim/unit-cycle`, `dim/base-unit-redefine`,
    `decl/unit` (its own `g = base` is `TYP005`), `defs/kind-follow-unit` (`TYP001` of `scoop`), `silent/unit-dim`
    (`TYP001` of `k4` beside its `TYP029`), `limits/internal-dimensions-over`, `limits/internal-unitDepth-over`. No golden
    runs `debug modules` on a package with a unit error but the new `bundle/unit-error`. The definitions' output changed
    for `decl/unit` (`tbsp`, `gPerMl`), `defs/kind-unit-dimension` (`sprig`, `glug`) and `silent/unit-dim` (`weird`,
    whose written `Onion` is no dimension, loses its `"dimension"`). No input of the comparison writes estimates' data in
    a derived unit (D7: none but the new goldens). The std's units all write their dimension, so no std output changed
    (`debug std-check`, `debug embedded-std`, `G-STD-CHECK` 268 items).
  - S70's premise is not the range start's: `bundle` of a project whose unit has an error was refused at the range start
    too, by the recipes' check that `bundle` runs once the load has no error (`bundle.c:552`–`:555`), with that check's
    infos (`ASM002`, `ASM004`, `SCH009`) beside the unit's error. After P1-1 the load refuses it with the unit's error
    alone (golden `bundle/unit-error`).
  - Where the table is: `ozni_units` (`sema.h`: `dims`, `base_unit`, `units`) in `ozni_project`'s new member `units`,
    built by `ozni_units_build` (`units.c`), which `ozni_project_load` calls right before `ozni_defcheck` (`resolve.c`);
    the std's path is the same load (check.c's `debug std-check` loads first), so the estimates' data check runs after
    the table in both paths with no change of `check.c` or `run.c` but the removal of the two `ozni_sema_build_units`
    calls. The part `unitset` now holds only `const ozni_units *table`; the walk's `unit_stack[256]` and `unit_depth`
    became the build's local `ozni_index stack[OZNI_LV_unitDepth]` (an array bounded by a limit row, for D18's
    inventory) and `deprecated_unit` an out parameter of `ozni_units_path`. `unit_info` moved from `sema_int.h` into
    `units.c` with a new member `written` (the unit writes a dimension). The readers: `ozni_units_path` (a unit path's
    factor and dimension; the recipes' check's `ozni_sema_qty_of`, the definition checks and the estimates' data check),
    `ozni_units_type` (a dimension type written as text, `Mass/Count`), `ozni_units_dim_name` (the dimensions' table
    order, which `ozni_sema_dim_name_text` now calls), `ozni_units_dimension` (the definitions' output). One loop reads a
    quantity literal's parts (`qty_parts`) for the recipes' check, which reports through the sema, and for a unit's value
    in the build, which reports nothing.
  - `ozni_defcheck_quantity` lost its `ozni_buf *` parameter (the found dimension's name is interned); its callers are
    `defcheck.c`'s `quantity` and `estimate_check.c`'s two.
  - A unit whose value names an unknown unit (`unit x : Mass = 2 zork`) is reported by no check, at the range start as
    after P1-1: the build resolves a unit's value without reporting, so the unit is unresolved in silence. Out of D6's
    scope; a candidate for P5-1's audit (U5).
  - S6's break ("report the unit diagnostics in the build and in the recipes' check") cannot be seen in any output:
    `ozni_sema_report_once` (`entry.c:125`) drops a diagnostic equal to an earlier one at the end of a run. The break
    that can be seen, the diagnostics reported by the recipes' check only, is S7's and S70's.
  - `G-OJ-ONE` after P1-1: `one: 0 11 5 1 6 33 20 2 9` (a from 7 to 0).
- **Found by P1-2.**
  - `ozni_decl_min_doneness(checker *k, decl_ref ing, decl_ref part, bool *written)` (`ledger.c`, declared in
    `defcheck.h`) takes the definition checks' lookups (`ozni_defcheck_find_decl` through a `checker`) and declaration
    references with their module; the ledger's `cand_min_doneness` builds a `checker` of the project and takes each
    module from the node (`ozni_sema_mod_at_node`), where the old rank looked a name up from the file's module
    (`ozni_sema_find_from`). `*written` says a written value decided the rank, which the ledger's converted foods read
    (they return a written rank without the inputs' rank, as at the range start). The written value has one reader,
    `ozni_decl_written_doneness` (`ledger.c`), which the definition check's reachability test (`unreachable_doneness`)
    also calls for the ingredient and each part; D11's "`written_doneness` removed" is met by the move, since the
    reachability test needs the written node.
  - The trait walk of the rule is the ledger's (`has_trait`, which stops past `typeDepth`, `depth > 32`, as
    `ozni_sema_decl_has_trait` does), not the definition check's `descends` (`depth >= 32`): with `descends`,
    `limits/internal-typeDepth-exact` got `MAC005 ["typeDepth", "32"]` (the first build of P1-2). The definition check's
    Hazard test thereby allows the same 32 levels the ledger allows; no input of the comparison changed by it.
  - The part's Hazard is read as `ozni_sema_part_is` reads it (the part's own name, its `traits`, its `extends`), by
    `part_has_trait` and `part_named` of `ledger.c`; the definition check calls the rule with no part.
  - At the limit C9's walk reaches the limit as well: it reads C0's `Hazard` at depth 9 and then stops, so `MAC005` comes
    from C9's and C10's walks, once per run.
  - `scripts/ledger-functions.txt`: `doneness_rank`, `written_rank`, `cand_written`, `cand_written_min` and
    `cand_min_doneness default` became `decl_node`, `doneness_axis`, `doneness_rank`, `decl_child`,
    `ozni_decl_written_doneness`, `written_rank`, `part_named`, `has_trait`, `part_has_trait`, `min_rank`,
    `ozni_decl_min_doneness default` and `cand_min_doneness` (the ledger's call of the rule).
  - The golden §5.2 calls `bundle/contains-deep` is `bundle/min-doneness-deep`: `scripts/compare-outputs.py` runs the
    global `bundle -o out.ozen` and `check -k home` in the first package of the inputs (`package = next(...)`,
    `compare-outputs.py:217`), and `contains-deep` sorts before `bundle/contents`, so the global `bundle -o` would have
    packed a refused project instead of `bundle/contents` and lost what it covers (the harness's comparison showed
    `<global> | option.short-output` differ). The input holds C0 to C9 with the axis doneness and C10 without it, so the
    range start packs it and only `MAC005` refuses it; `defs/min-doneness-deep` holds the probe `oj/contains10` itself.
  - `G-OJ-ONE` after P1-2: `one: 0 11 5 0 0 33 20 2 9`; `G-OJ-SURFACE`: `surface: 0 0 0 0`.
  - `G-OJ-SAME` at the end of P1-2 with the lines of `e11-s9.txt`: `compare: 2936 contexts, 87665 runs, 0 differ, 278
    allowed, 0 stale, 0.3% allowed` (2922 contexts at the range start; the difference is the 9 new goldens).
- **Found by P1-3.**
  - `ozni_decl_default(sema *s, ozni_index file, ozni_index param, bool runnable)` (`decl.c`, declared in
    `sema_int.h`) is `serve.c`'s `ozni_sema_default_fits` moved with its one helper `literal_value`. Its two callers:
    `ozni_decl_check`'s loop over the children of an action, a recipe, a menu (each `OZNI_N_Param`) and a type (each
    `OZNI_N_TypeField`, `runnable` false), and `ozni_sema_eval_param` (`serve.c`), quietly, as before. `check_defaults`
    is gone. Line of `scripts/deciders.txt`: `ozni_decl_default 2`.
  - D12's "a parameter of a variant": a variant has no parameters (`parse.c`'s `variant` body holds `uses`, `takes`,
    `leaves`), so the fit covers the parameters of actions, recipes and menus and the fields of types.
  - "The load's resolution of names extended to type fields" needed no change: `defcheck.c`'s `defaults` already
    resolves the names of an `OZNI_N_TypeField`'s default (for a quantity or a food type), and `checks` calls it for a
    type. A default of an enum such as `AllergenKind` is not resolved by the load; `wheet` is reported by the fit as
    `TYP013 axisValue`, for a type's field as for a parameter.
  - The std's types are checked too (the std's `ozni_decl_check`); `G-STD-CHECK` unchanged.
  - D13: the `static inline options_value` of `sema_int.h` became `ozni_sema_options_value` (`config.c`), the one
    reader of an options value: the flags, then the block, then `type_default`, which walks the block's type, its
    parents, then `Options`, and returns the first field of that name that has a default. Reading `Options`' own
    defaults this way changed no output of the comparison (each caller's own fallback was `Options`' default already).
    `check_operand`'s own fallback to the nearest field's default is removed (it is the same read).
  - The diners are read in the file that holds them, `s->config.dfile` (new member of the part `config`, set by
    `ozni_sema_setup_configs`: the file of the diners value unless it comes from the flags). `diner_record`,
    `ozni_sema_diner_next`, `ozni_sema_diners_all_records`, `ozni_sema_diners_list`, `check_picks`, `diner_pick` and the
    three callers of `ozni_sema_person_allergic` read it, so a type's default in another module is read too. A
    diagnostic at a diner (`TYP030 peopleCount`, the picks' `NAM001` and `TYP013`) goes through
    `ozni_sema_diag_diners`: `ozni_sema_diag_options` for a node inside the block, else at the default in
    `s->config.dfile` (in `safety/options-type-default`, `TYP030` at `6:21-6:51`, the type's default list).
  - Not changed, a candidate for P5-1's audit (U5): `options_levels` (`config.c`) reads `allow`, `warn` and `deny`
    from the block and the flags with `ozni_sema_block_value`, not through `ozni_sema_options_value`, so an options
    type's default `deny: [...]` is not applied.
  - No existing output changed with P1-3 (`G-OJ-SAME` at the end of P1-3: only the contexts of the two new goldens
    differed, 0 stale).
  - S16's break as written ("resolve the default's names in `ozni_decl_default` too") cannot be seen: the second
    `NAM001` equals the load's and `ozni_sema_report_once` drops it. The break that can be seen, the load not resolving
    a default's names (left to `ozni_decl_default`), fails the pin `defs/default-undefined` (its `debug definitions`
    run loses the two `NAM001`).
  - `G-OJ-ONE` after P1-3: `one: 0 11 5 0 0 33 20 0 9` (h from 2 to 0).

  - The safety sweep after P1-3 found 2 silent mutants: `options-typo:diners 1` of `safety/options-type-default`
    (`--entry dinner --options home` and `--entry party --options home`). The mutant writes the type's field as
    `diner:`, which a type that extends `Options` may declare, so the block reads `Options`' empty `diners` and the
    defaulted diner's `SAF004` goes with no diagnostic. Fixed by `dinersUnread` (SAF009, the next free code of `SAF`,
    appended to `diag_codes.def` and `core/tests/diag-names.txt`; fixed by its category, as every `SAF` is
    (`levels.c:338`), so `diag_fixed.def` needs no line). The judgment is `ozni_sema_check_diner_fields`
    (`config.c`): `extends_options` walks the type's parents to the std's `Options`; `holds_diner` walks the field's
    type (lists, optionals, a type's parents and fields, each type once through a table of the types seen, so a type
    that names itself ends with no `MAC005`); the diagnostic is at the field's name. `ozni_decl_check` calls it for
    each `OZNI_N_Type`, so the error is a definition error and shows with no `--options` too.
  - The definitions output lists the registry's codes, so six goldens that print it gain SAF009 after TYP044
    (`actiondef/signature-until`, `api/local-not-listed`, `defs/value-slots`, `dim/derived-unit-definitions`,
    `dish/definitions`, `estimates/definitions-section`), and `reference/diagnostics.md`'s count (refgen) is 161.
  - `G-CORE-SAFETY-SWEEP --local` after the fix: `553 cases, 6318 mutants, 0 silent, 0 excused, 2693 closed`.
  - Breaking it (the call in `ozni_decl_check` removed): `safety/options-type-diners-name` fails, and the sweep gives
    `3 silent` (`safety/options-type-default` twice and the new `safety/options-type-other-fields` once).
  - `safety/options-type-other-fields` is green at its parent (it pins D13's read of a redeclared `diners` and the
    fields that hold no diner); its commit needs a line of `scripts/red-first-exceptions.txt`, added after the
    cherry-pick: "cannot fail first because it pins the fields of an options type that hold no diner, which the check
    of diner fields must keep".
- **Found by P1-4.**
  - `TYP044 kindCycle [NAME, …, NAME]` (`diag_codes.def` after `TYP043`, not fixed), phrases `diag-kind-cycle` in both
    languages (the cycle's length varies, so the message names `{ $arg1 }` only), `kindCycle: []` in
    `renderers/lib/names.mjs` (as `unitCycle: []`), `core/tests/diag-names.txt`, and `reference/diagnostics.md` and
    `reference/ai-guide.md` generated by `tools/refgen/refgen.py`.
  - The finder is `kind_cycles` (`defcheck.c`), the first step of `ozni_defcheck(pr, std)`, before any walk of the
    definition checks: the nodes are the definitions of traits, kinds, vessels, dirts and types of the modules with
    `is_std == std`, the edges their `TypeRef` children resolved by `ozni_project_find` to such a definition of such a
    module; a depth-first walk with arena arrays sized by the number of definitions (no recursion and no limit, so a
    chain deeper than `typeDepth` adds no `MAC005`). Each back edge is one cycle, reported at the whole declaration of
    its first member by (file, offset), as `TYP004 unitCycle` is. Mixed cycles (a kind and a trait) are named too, since
    `ozni_sema_kind_is` and `is_tool` follow both kinds. The members are recorded in `ozni_project`'s new
    `ozni_table *cyclic` (pairs of file and node), read by `ozni_project_cyclic` (`resolve.c`).
  - A walk of the parents reads a declaration of a cycle and follows none of its parents. The walks gated (19):
    `decl_allergens` (`allergen.c`); `spec_search`, `run_checks`, `type_default` (`config.c`); `has_part`,
    `know_fields`, `is_tool`, both callers of `descends` through `descends` (`defcheck.c`); `ozni_sema_kind_is`
    (`dish.c`); `broken_walk` (`eval.c`); `kind_prop` (`plan.c`); `part_named`, `has_trait` (`ledger.c`);
    `ozni_sema_part_lookup`, `collect_parts`, `ozni_sema_decl_has_trait`, `ozni_sema_type_field`, `ozni_sema_kind_has`
    (`food.c`). `defs.c`'s `type_fields`, `kind_has_super` and `spec_of` (the output layer, bounded at 8 and 16 with no
    diagnostic) are not gated.
  - A food whose trait is on a cycle gets `SAF008 safetyUnknown [FOOD, "TYP044"]`: `broken_walk` reaches the trait and
    takes the `TYP044` in its span (goldens `defs/trait-cycle`, `modules/kind-cycle`, and `levels/stops-fixed`).
  - Correction of §4.11 ("D17: none but its goldens (no input has a cycle…)"): `tests/golden/levels/stops-fixed`'s
    `cycle.ozen` holds `trait Husk : Chaff`, `trait Chaff : Husk`, and used the cycle's `MAC005 typeDepth` to show that
    `--allow internalLimit` and `--allow MAC` keep a limit an error (`SAF002 fixedSeverity`). It now gives `TYP044` and
    `SAF008` and no `SAF002`. To keep that case, the golden gains `deep.ozen` (33 traits in a chain, no cycle) and two
    `args` lines, `check --allow internalLimit deep.ozen` and `check --allow MAC deep.ozen`, which give the range start's
    `MAC005` with `SAF002` (pins: the same output at the range start; `compare-outputs.py` overlays the range start's
    inputs on a copy of `HEAD`'s, so a new file of an existing folder is run by both builds and needs no line).
  - The definitions output lists the diagnostic names (`{"code":"TYP044","name":"kindCycle"}` after `TYP043`), so the
    definitions of every input differ in `check.emit-definitions`, `check.emit-all`, `check.mask-bindings`,
    `check.mask-bindings-types`, `check.mask-golden-json`, `debug.definitions`, `render` and the as-written
    `debug definitions` and `check --format json --emit definitions`: one `* | PATH | same-diff:` line each. Six
    goldens print the definitions and changed by that line (`actiondef/signature-until`, `api/local-not-listed`,
    `defs/value-slots`, `dim/derived-unit-definitions`, `dish/definitions`, `estimates/definitions-section`).
  - `scripts/compare-outputs.py` takes a run's line in the order (CONTEXT, PATH), (*, PATH), (CONTEXT, *), (*, *)
    (`:640`), so a `* | PATH` line takes a run before the context's own `CONTEXT | *` line. Every context with a line of
    its own that differs on a definitions path therefore needs a `CONTEXT | PATH` line for it: 107 lines for 17
    contexts, P1-1's and P1-2's new goldens among them (generated from the comparison's `differ:` lines).
  - A cycle across two modules needs each to import the other, which the load refuses (`PKG001 importCycle`, probe:
    `a.ozen` `import b` and `trait A : b.B`, `b.ozen` `import a` and `trait B : a.A` give `PKG001` and `NAM010` and no
    definition check); a qualified parent without the import is `NAM001`. So `modules/kind-cycle` holds a cycle in an
    imported module that the importing module's walk reaches, and no input can tell an order by offset from an order by
    (file, offset): S76's second break ("order by offset alone") passes every golden.
  - S46's break "treat a long chain as a cycle" inside the finder cannot be seen either: a chain declared from its root
    down is walked from each declaration to a parent already done. The break that can be seen, a walk that passes
    `typeDepth` stopping as at a cycle (no `MAC005`), fails `limits/internal-typeDepth-over`.
  - S65's break (the `ja.ftl` key removed) is caught by `G-STD-PHRASES` (`phrases: 347 keys, 1 missing in ja`), not by
    `G-CORE-DIAG-REGISTRY` (`diag-registry: 373 items, 0 failed` with the key removed); §5.3's row and §5.1's table name
    the wrong goal.
  - `core/src/defcheck.c` is 1,939 lines (`G-CORE-SIZE` caps 2,500).
  - `G-OJ-ONE` after P1-4: `one: 0 11 5 0 0 33 20 0 9`; `G-OJ-SURFACE`: `surface: 0 0 0 0`.
- **Found by P2-1.**
  - The row and its readers: `builtins.def` is `OZNI_BUILTIN(NAME, COUNT, FIRST, SECOND, RESULT)`; the identifier is
    `OZNI_BI_NAME`, made from the name column by the X macro (`ozni_builtin_id`, `sema_int.h`), so the row gives it with
    no column of its own (a second column would hold the same word). The types `ozni_builtin`, `builtin_result`
    (`RESULT_SAME`, `RESULT_BOTH`, `RESULT_DIMENSIONLESS`, `RESULT_VOLUME`, `RESULT_FOOD`), `builtin_use` and
    `builtin_args` and the two functions are declared in `sema_int.h` under `/* eval.c */`, the one header both readers
    include (a header of its own would need a line of `scripts/layers.txt`).
  - `ozni_builtin_find(ozni_str name)` (`eval.c`) returns the row; its callers are the call's check (`ozni_sema_eval`'s
    call branch) and the typing of a `takes` (`takes_type_of`, `decl.c`). `ozni_builtin_args(s, file, call, b, report,
    use)` (`eval.c`) walks the arguments once for both: a positional argument up to the row's count is handed to
    `use->take` (the call's check evaluates it; the typing passes none), each argument past the count or named is
    handed to `use->take` as `OZNI_BUILTIN_EXTRA` and, when `report`, is `NAM012` or `NAM013`; when `report`, each
    positional argument's sort is decided by `use->fits`; too few arguments are `NAM012` at the call when every sort
    fits. The call's check passes `report = !s->eval.in_decl`, so the evaluation of a declaration's body stays silent as
    at the range start; the typing passes `true`.
  - The sorts a `takes` knows: a quantity or a number is `Quantity`; a parameter whose type is a list is `List`, and one
    whose type is a food (`ozni_sema_type_sort` gives `SORT_FOOD`) is `Food`; anything else is unknown and fits, as an
    unknown value fits in a call. A sort that does not fit is `TYP015 type [WANT, FOUND]` through `ozni_sema_sort_error`,
    the call's own reporter.
  - S21: a call reports `NAM012` at each argument too many, so `takes ceil(wait, wait, wait)` is `NAM012` at the second
    and at the third `wait` (golden `builtins/ceil-arity`), as the recipe's `ceil(2 min, 3 min, 4 min)` is at `3 min`
    and `4 min`; D10's "at the first argument too many" is the first of the two.
  - The range start's outputs of the new goldens' `takes` lines (the parent's build): `ceil-arity`, `ceil-named`,
    `floor-arity`, `min-arity`, `volume-arity` nothing; `max-arity` `TYP001 dimension ["max(wait)", "Time"]` and nothing
    for `max(wait, more, wait)`; `len-arity` `TYP001 dimension ["Dimensionless", "Time"]` for `len(wait)` and nothing
    for `wait * len(xs, xs)`; `split-arity` `TYP001 dimension ["split(x, 100 g, wait)", "Time"]`. The recipes' lines
    gave at the range start what the goldens hold.
  - `builtins/len-arity` takes its list as `xs: [Time]`: a parameter `[Food]` of an action without `combine: true` is
    `TYP028 effectForm`.
  - `check-tables.py`'s table `builtins` reads the rows' names (7 rows): each has `tests/golden/builtins/NAME-arity.ozen`
    and `.out`, whose `.out` holds a `NAM012 arity … args=["NAME"]` on a line of the `.ozen` that begins with `takes`
    and one on another line; and no `str_is` or `str_eq` of `core/src/*.c` compares `name`, `fn` or an argument that
    holds `callee` (one level of parentheses, as `S(s, callee->text)`) with a row's name. `G-CORE-TABLES` after P2-1:
    `tables: 13 tables, 206 rows, 0 differences`. At the range start's code the table lists the 18 comparisons of the
    11 lines (`decl.c` 6, `eval.c` 12, one per name).
  - `scripts/lang-items-allow.txt`'s line `min` ("the built-in function min") was stale once `eval.c` and `decl.c`
    compare no `"min"` (`G-CORE-LANG-ITEMS`: "1 stale"); P2-1 removed it.
  - A difference of the two typings that P2-1 leaves: `min` or `max` of two dimensions is `TYP001 dimension` at the
    second argument in both, but a recipe's call gives `[SECOND, FIRST]` (`min(2 min, 2 g)`: `["Mass", "Time"]`) and a
    `takes` `[FIRST, SECOND]` (`takes min(wait, 2 g)`: `["Time", "Mass"]`), the order of `takes`' `+`, `-` and ranges,
    whose function the `takes`' `min` and `max` share (`takes_both`). As at the range start; D10 names the arity, the
    named arguments and the sorts. A candidate for P5-1's audit (U3).
  - `G-OJ-ONE` after P2-1: b is 0.
- **Found by P2-2.**
  - `ozni_sema_people(sema *s, ozni_qty *out, uint32_t *count)` (`serve.c`, declared in `sema_int.h` under
    `/* serve.c */` with `people_source`: `PEOPLE_NONE`, `PEOPLE_STATED`, `PEOPLE_DINERS`) reads the first known of the
    entry's `people` (a local bound to a known quantity), its `servings` (`s->eval.servings`), the options' `servings`
    (`options_servings`, a static helper that reads `ozni_sema_options_value`) and the number of diners
    (`ozni_sema_diners_list`). A known number whose upper end is above the row `people` (9999) is
    `ozni_limit_hit(s->c, OZNI_LI_people)` and is returned unknown; the return says where the number was found, so a
    caller can tell no number from an unknown one. `*count` is what a count reads: the lower end when it is a whole
    number above 0, 0 when the number is unknown (past the row), else 1 (no number, or one that is not a whole number
    above 0, as the range start's plates and choice read it until D16's `TYP045`).
  - Its five callers (`scripts/deciders.txt`: `ozni_sema_people 5`): the plates of a `plate perPerson`
    (`allocate_vessels`, which counts no plate when `*count` is 0), the share of a plate (inlined in
    `ozni_sema_eval_serve`; `plate_share` had that one caller and is gone with `plate_people`), the even split of a
    choice with no diners (`ozni_sema_eval_choose`, which splits nothing and prints no `ASM001 evenChoice` when
    `*count` is 0), the check of the diners against the written number (`ozni_sema_check_diners`, which compares only a
    number of `PEOPLE_STATED`), and the servings a `make` takes from people (`serve_everyone`, which takes a known
    number of any source). `ozni_sema_people` takes the literal `"people"` once; the core holds it twice more
    (`serve.c`'s `ozni_sema_eval_param`, the parameter's binding, and `decl.c`'s `ozni_decl_default`), where it held it
    7 times.
  - The MAC005 of the row is at `1:1` of the entry's file with no span, as every row's (`ozni_limit_hit` adds the
    diagnostic with the span `{0, 0, 0}`); it is printed first.
  - The harness (a scratch build holding the range start's three counts beside the new one, at each of the five places,
    run by `scripts/compare-outputs.py` over `tests/golden`, `samples` and `renderers/test/inputs`, 2971 contexts and
    88,672 runs, logging each place where an old count and the new one differ and each place where the three old counts
    disagree) found:
    - The three old counts disagree on 9 existing inputs, none of which changes an output: on 8 a recipe entry's `servings`
      (2 or 4) counted the plates and the share and a choice would have split for 1 person (`vessels/alternative-capacity`,
      `vessels/capacity-over-warn`, `vessels/shared-capacity`, `people/count-recipe`, `menus/make-servings`,
      `defs/meta-ignored-schedule`, `kitchen/servings-capacity`, `samples/menuA/yakisoba`; none holds a choice), and on
      `people/vessels-for-the-diners` the diners (3) counted the plates where the share was unknown and a choice would
      have split for 1; and on the new goldens `limits/internal-people-over` and `people/choose-people-over` (plates 1,
      share and choice 10000).
    - The new count differs from an old one at a place on these inputs only: the share of a plate is now the diners'
      number or the options' `servings` where it was unknown, the whole dish, on 7 inputs (`people/choice-index-per-dish`
      2, `silent/convert-allergen` 2, `people/make-for-the-diners` 3, `safety/unknown-redeclared` 1,
      `people/unpicked-checked-options` 2, `people/vessels-for-the-diners` 3, `state/whipped-alias` 1), none of which
      checks a plate's capacity, so no output changes; and the new goldens (`limits/internal-people-over`: plates 1 and
      share 10000 become unknown; `people/cli-servings-over`: plates 1 become unknown; `people/choose-people-over`: a
      split of 10000 becomes none; `people/make-people-over`: the make's 10000 servings become none). No input changed
      the diners' check (`TYP030 peopleCount`) or the servings a `make` takes, but the new goldens.
  - `G-OJ-ONE` after P2-2: `one: 0 0 0 0 0 33 20 0 6` (c from 5 to 0; i from 9 to 6: the four casts of `plate_people`
    and the choice are gone and `ozni_sema_people`'s `*count` holds one, which P3-1's `ozni_sema_count` replaces).
  - `G-CORE-LIMIT-PAIRS` after P2-2: `limit-pairs: 21 pairs, 1 excused, 0 not exact, 0 stale` (20 at the parent; the
    row `people` adds one, S47).
  - S31's break "keep `plate_share`'s lookup" changes no output of the goldens (no input checks a plate's capacity with
    the diners or the options' servings and no `people`); `G-CORE-LAYERS`' rule `calls` catches it (`ozni_sema_people
    4 calls want 5`), as §5.3's row names.
  - S32's break as written ("change the order of the sources") passes the goldens when the options' `servings` is read
    before `people`: an options block's `servings` is bound to a menu's `people` by `ozni_sema_eval_param` already, so
    the two orders read the same number on every golden. The break that can be seen, the diners read before the written
    number, fails 7 goldens of `TYP030 peopleCount` (`people/count-once`, `diners-count-flag`, `diners-count`,
    `options-servings`, `recipe-entry`, `safety/options-type-default`, `silent/people-mismatch`), since the check of
    the diners compares only a written number.
  - `G-OJ-SAME` at the end of P2-2, with §9's lines, P2-2's lines and the 48 lines below for P2-1's goldens: `compare:
    2971 contexts, 88672 runs, 0 differ, 13141 allowed, 0 stale, 14.8% allowed`.
  - P2-1's lines of §9 lack the `CONTEXT | PATH` lines that P1-4's note asks for: each of the 8 goldens of
    `tests/golden/builtins/` differs on `check.emit-definitions`, `check.emit-all`, `check.mask-bindings`,
    `check.mask-bindings-types`, `check.mask-golden-json` and `render`, where the `* | PATH | same-diff:` line takes the
    run before the golden's `CONTEXT | *` line (the JSON and the renderer print the run's diagnostics beside the
    definitions, so the run's diff is not the TYP044 line alone). Without them `G-OJ-SAME` gives 48 differ (measured
    on P2-2's build; P2-2 changes none of those runs, so P2-1's HEAD gives them as well, inferred). The 48 lines are in `e22-p2-1-section9-missing.txt`.
- **Found by P3-1.**
  - `ozni_sema_count(sema *s, ozni_qty amount, ozni_limit_id row, count_at at, uint32_t *out)` (`serve.c`, declared
    in `sema_int.h` under `/* serve.c */`) takes the place of the value, `count_at` (`file`, `node`, `field`, a struct
    of `sema_int.h`), which D15's signature lacks: TYP045's arguments are the field's name and the value's text, and its
    span is the value's (through `ozni_sema_diag_options` when the value is inside the options block or the flags, as a
    diner's diagnostic is). It refuses, and leaves `*out` 0, a value that is unknown, one of a dimension other than
    none or `Count` (which the type's check reports: `config/options-bad-value`'s `cooks: 5 min`, `TYP001`, was 300
    cooks), one that is not a whole number at either end (`TYP045 wholeCount` when the place is known) and one whose
    upper end passes the row (`ozni_limit_hit`); a negative whole number reads as 0, since its range is the type's
    check (`kitchen/negative-count`'s `TYP012`; the range start cast `count: -1` to 99 units). The row's value is read
    by a new `ozni_limit_value(id)` (`limits.c`, declared in `limit.h`).
  - Its callers (`scripts/deciders.txt`: `ozni_sema_count 4`): `entry_count` (`config.c`, an entry's `count` or
    `burners`, written or its type's default), the product of `count` and `burners` (`ozni_sema_entry_units`), the
    options' `cooks` (`count_cooks`, `plan.c`, flags, block or the options type's default through
    `ozni_sema_options_value`) and `ozni_sema_people`.
  - `ozni_sema_entry_units(sema *s, const kentry *e)` (`config.c`) is the one count of the units an entry gives, a
    decider of its own (`scripts/deciders.txt`: `ozni_sema_entry_units 4`; §4.10 names only `ozni_sema_count`): a
    vessel's `count` with the row `tableware`, any other entry's `count` × `burners` with the row `kitchenUnits`, 0
    when a count is refused. Its callers: the schedule's units (`add_kitchen_units`, `plan.c`), the plates
    (`allocate_vessels`, `serve.c`), the check of a requirement (`ozni_sema_req_met`, `require.c`, which tested
    `count <= 0` itself) and a recipe's read of the kitchen (`eval.c`, the same test). The last two were readers of a
    count that §3 did not list; through the one count, an entry whose count is refused gives the requirement nothing,
    so the step is `KIT002 requiresUnmet` (D15's "a step that needs it is KIT002").
  - A tableware entry gives the schedule the units its plates read, with the row `tableware`, where the range start's
    schedule cut every entry at 99 units (`u < 100`): the pin `limits/internal-tableware-exact` keeps its own output
    (`check`), but its schedule's resources (`check.emit-schedule`, `debug.schedule.json`, `render`, `build` and the
    JSON paths) list 9,999 plates where they listed 99; no other input of the comparison has a tableware entry above
    99 (one `CONTEXT | *` line of §9 with the definitions paths' lines). The alternative, the row `kitchenUnits` for
    the schedule's units of a vessel, would make a kitchen of 100 plates `MAC005` (decided with the recommendation; the
    owner can overturn it).
  - The place of the people: `s->eval.people_at` and `s->eval.servings_at` (part `eval`, saved and restored in
    `saved_entry`, reset where `servings` is) are set by `ozni_sema_eval_param` when it binds a parameter `people` or
    `servings` from its default or from the options' `servings` (then the field is `servings`); the options' own
    `servings` carries its place from `options_servings`. Not changed, a candidate for P5-1's audit (U5): a `people` or
    `servings` bound by a `make`'s argument (`dish.c`'s binding of the make's values) has no place, so a value there
    that is not whole is refused with no `TYP045`; no input of the comparison reaches it.
  - `ozni_sema_people` passes its number through the count once, so a number that is not whole is unknown for all five
    callers (the plates, the share, the choice, the diners' check, a `make`'s servings), as P2-2 made a number past the
    row; no input of the comparison but the new golden has such a number.
  - S33's golden: a schedule of one step uses `board#1` whatever the count, and the scheduler reuses a free unit, so
    "whose schedule uses `board#99`" is shown by a second run, `check --format json --emit schedule`, whose resources
    list `board#1` to `board#99` (and, in `-over`, none); `G-CORE-LIMIT-PAIRS` reads the first `// args:` line only.
    `kitchen/count-burners` shows its 98 units the same way (`--kitchen fits`), and its `--kitchen big` is the `MAC005`.
    The pins `limits/internal-kitchenUnits-exact` and `-cooks-exact` and `kitchen/count-burners --kitchen fits` give
    the range start's output on every path of the comparison.
  - `kitchen/count-not-whole` has three runs: the block `today` (`cooks: 2.5`), `--cooks 2.5` (`TYP045` at
    `<options>:2:10-2:13`) and `options typed : TypedOptions {}` whose type writes `cooks: Count = 2.5` (`TYP045` at the
    default, D13); a floor of capacity 4 keeps `SCH101 tooManyCooks` out of the three. At the range start the three
    runs give `result ok` with the `ASM007` alone.
  - `G-OJ-ONE` after P3-1: `one: 0 0 0 0 0 33 20 0 0` (i from 6 to 0); `G-OJ-SURFACE`: `surface: 0 0 0 0`.
  - `G-CORE-LIMIT-PAIRS` after P3-1: `limit-pairs: 24 pairs, 1 excused, 0 not exact, 0 stale` (21 at the parent).
  - `G-OJ-SAME` at the end of P3-1, with §9's lines and the drafts of `e31-section9.md`: `compare: 3003 contexts, 89454
    runs, 0 differ, 13724 allowed, 0 stale, 15.3% allowed`.
  - The definitions output lists the codes, so the six goldens that print it gain `TYP045` after `SAF009`
    (`actiondef/signature-until`, `api/local-not-listed`, `defs/value-slots`, `dim/derived-unit-definitions`,
    `dish/definitions`, `estimates/definitions-section`), and `reference/diagnostics.md`'s count (refgen) is 162.
  - `reference/language.md` gains a paragraph in "Planning the schedule" on the counts, their bounds and `wholeCount`.

- §5.3's rows of P3-1, as run (breaks in a copy of the tree, built with `core-gcc-release`): see the report.
- **Found by P3-2.**
  - `ozni_intern_join(ozni_intern *in, const ozni_str *parts, uint32_t n, ozni_index *id)` (`intern.c`, declared in
    `intern.h`) hashes and compares the parts in place and copies them once when the name is new;
    `ozni_intern_put` calls it with one part. `ozni_intern_capital(in, name, id)` interns a name with its first
    letter made a capital (the implicit ingredient's type). The sema reads them through `ozni_sema_intern_join` and
    `ozni_sema_capitalized` (`sema.c`, declared in `sema_int.h` under `/* sema.c */`).
  - What became of §3's 20 buffers. Joined from parts: `config.c`'s `spec_search` (NAME `Spec`), `defs.c`'s
    `spec_of`, `eval.c`'s `ozni_sema_sub_ref` (REF `.` K with `ozni_u64_digits`, so the tenth part is `.10`),
    `food.c`'s `ozni_sema_callee_name` (Q `.` M), `plan.c`'s `unit_label` (ENTRY `#` N), `resolve.c`'s
    `resolve_module_name` (PACKAGE `.` Q) and `serve.c`'s `ozni_sema_prefixed`. A capital: `eval.c`'s implicit
    ingredient, `plan.c`'s wash marks (its `capitalized` is gone) and `resolve.c`'s implicit ingredient. The
    interned name read as it is: the kitchen field of `config.c`'s `check_operand`, `eval.c`'s `kitchen.ENTRY.FIELD`
    and `require.c`'s state argument (a new `ozni_sema_entry_field_named(s, e, name, out)`, which
    `ozni_sema_entry_field` calls with a C string), `defs.c`'s `type_fields` and `kind_has_super` (`find_decl_named`
    takes the interned name) and `render.c`'s English name (`put_english` takes an `ozni_str`, so a diagnostic's
    name past 127 letters is no longer cut). An `ozni_buf`: `resolve.c`'s `module_name_for` (the path's `/` written
    `.`), `units.c`'s `ozni_units_dim_name` and `bundle.c`'s `phrases/LANG`; `bundle`'s error "a phrases language
    name is too long" is gone (no test reached it). The lexer's `push_buffer` allocates its text from the arena
    always.
  - Plan D's two conditions are gone: `plan.c`'s `text_key_len` with its comment, and `wash_food_of`'s 256 bytes
    (`require.c`). The schedule's food key is always `TYPE/STATE`, so `plan_out.c`'s `put_json_food` lost its branch
    for a key of the type alone.
  - `contains_prop`'s `frac[16]`, `val[16]`, `w[16]` and `used[16]` are one table of `share` (`food.c`), sized by the
    record's items, its bound computed by `share_bound`; the two `report_cycle`s (`units.c`'s units, `resolve.c`'s
    imports) name every member from an arena array of the cycle's length plus one.
  - S75's ten outputs needed more than `'0' + k`: `ozni_sema_butcher`'s `outs[9]` (`require.c`) is an arena array of
    the output's items, `dish.c`'s `made_list` gave a list's items past the ninth the plain reference (`k < 9 ?`), and
    `made_portions` cut a recipe's tuple at nine with no diagnostic; the tuple is now bounded by the row
    `combineItems` with its `MAC005`, as the list was. No input of the comparison reaches any of them but the new
    golden.
  - The range start's outputs of S75's goldens (probes on the parent's build): in `names/long-field` the 64-letter
    requirement `Tray<FIELD >= 100 g>` was met in silence (no `KIT002`, where the 63-letter one is `KIT002
    requiresUnmet`) and the recipe's `kitchen.tray.FIELD` was unknown (no `TYP001 dimension`); in `names/ten-outputs`
    the tuple of `cut10` held nine parts, the tenth binding was `store(?)` and the `let` was `TYP015 type ["9",
    "10"]`.
  - `names/long-member` is a folder golden (a module of 70 letters and a recipe of 70); `make` is written without
    empty parentheses and no binding has one letter, since `G-REPO-TEST-NAMES` refuses both in a golden.
  - `G-OJ-ONE` after P3-2: `one: 0 0 0 0 0 33 0 0 0` (g from 20 to 0); `G-OJ-SURFACE`: `surface: 0 0 0 0`.
  - `G-OJ-SAME` at the end of P3-2, with §9's lines and P3-2's drafts: `compare: 3014 contexts, 89716 runs, 0 differ,
    13968 allowed, 0 stale, 15.6% allowed`; the drafts cover only the six new goldens and plan D's two pins.
  - `G-CORE-OOM` after P3-2: `goal G-CORE-OOM: pass` (`oom: 2059 items, 0 failed`, 9 min 53 s on this machine).
- **Found by P3-3.**
  - §3.1's confirmation for P3-3. The inventory: the lint's declarator pattern finds 133 arrays of `core/src` with a
    literal bound above 8 at P3-1's end (§3's line pattern found 116 at the range start; the lint reads each
    declarator, a parameter's and a second declarator's included), 101 at the start of P3-3 once P3-2's buffers are
    gone, and one more, `sched.c`'s `ozni_rat *serves = pol->serves, fresh[64]`, once the lint reads a declarator
    after a plain one (its second version; cases `bounds-after-pointer`, `bounds-after-initializer`). Of the 102, 28
    take a row's constant (an action's or a recipe's parameters and variants, whose guards report the row's
    `MAC005`), 21 `OZNI_U64_DIGITS` and 53 are tables; the list with each array's form is
    `e32-p33-inventory.txt`. At the end the lint examines 356 arrays: `bounds: 356 items, 0 failed`.
  - The readers of `fixed_levels`: `ozni_apply_levels` alone (`levels.c`); the marks are a `bool` table of
    `set->nlevels` entries.
  - The pass line of `G-CORE-BOUNDS` is the lints' form of `scripts/rulelib.py`, `bounds: N items, 0 failed`, as
    `writers` and `size` print theirs, not §4's and §6's `bounds: N items, 0 failed`; the `ok` line names the
    arrays: `arrays of core/src bounded by a literal above 8, the digits written OZNI_U64_DIGITS: 0 of N`.
  - The lint passes a bound that holds no literal above 8, so a named constant above 8 passes: `ANNOTATION_TARGETS`
    10 (`defcheck.c`, a `constexpr` of the annotations' table), `OZNI_MAX_DIMS` 16 (`sema.h`, equal to the row
    `dimensions` but not tied to it), `OZNI_TABLE_BLOCKS` 26 (`arena.c`) and the counts of enums (`OZNI_R_COUNT`,
    `OZNI_L_COUNT`, `OZNI_PREFER_COUNT`). A candidate for P5-1's audit: tie `OZNI_MAX_DIMS` to `OZNI_LV_dimensions`.
  - A silent limit at 8, which the lint does not refuse: `estimate.c:126` keeps at most `OZNI_EST_SOURCES` (8) names
    of the estimates' sources and drops a ninth with no diagnostic. A candidate for P5-1's audit (U5).
  - `ozni_sema_array(s, n, size)` (`sema.c`) gives a zeroed arena array of n + 1 items and sets `oom` when it fails;
    the tables of P3-3 use it, an `ozni_table` where items are pushed (a served food's soils, a plate's vessel names)
    or a list that doubles (`food.c`'s `cand_list`, `serve.c`'s `plating`). A function a caller sizes a table by
    returns its count in full and writes at most its cap: `ozni_project_candidates`, `collect_parts`,
    `ozni_sema_positions_of`, `ozni_sema_not_recorded_at`, `effect_axes`.
  - The silent limits the tables lift (none reached by an input of the comparison): a choice's options past 16, a
    plate's items past 16 (with their holds, which the schedule reads), an assembly's items past 16, a printed type's
    contents past 64 (a repeated one printed again) and its traits past 32, a food's candidates past 64, an
    ingredient's parts past 64, the requirements of `debug steps` past 64, the plate capacities' entries past 16, a
    served food's soils past 64 (`SAF soilServed`), the schedule's waves past 64 and its blocks, the record's
    `@source` positions past 64, its notRecorded annotations past 16 and its cover lines past 512, an action's extends
    past 16 (or 64 packages), a trait's parameters past 32 (the taken parameters were bits of a `uint32_t`), the
    finer forms' walk past 64, an action's effect axes past 16, the unbundler's froms past 64 and the bundle's
    languages past 16.
  - A plate's vessel names walked `vesselOrder` properties until 16 names, which also ended a property that names
    itself; the walk now stops past `typeDepth` with `MAC005 internalLimit ["typeDepth", "32"]`.
  - `ozni_sema_duration_params`' mask of parameters is a `uint32_t`; `static_assert(OZNI_LV_actionParams <= 32)` ties
    it to the row.
  - A cover line holds its positions (`cover_line`'s `ps`, `nps`), so `ozni_sema_line_refs` reads them and lost its
    `sema` parameter; the positions of a line were read again at each of its up to 10,000 lines before.
  - `cli/src/main.c`'s `build_one` (`char dir[4096], rel[2048]`, `char path[8192]`) writes with `snprintf` and does
    not test the result, so a module whose name passes 2,047 bytes is built into a cut folder (read, not run). Out of
    D5's scope (no file of `cli/`) and of `G-CORE-BOUNDS` (`core/src` only); a candidate for P5-1's audit or plan F.
  - `G-CORE-OOM` after the tables found two faults, mended by commits of their own: `settle` (`sched.c`) read
    `serves[0]` when a failed allocation had left the waves' table null (six of 16 processes stopped at a load of a
    null pointer; with no wave the first serving time is 0), and `estimate.c`'s `sorted_sources` gave no names when
    its arena allocation failed, so the estimates line printed `sources=` with no `MAC004` (a fault of the range
    start's code, which the tables reached by moving the allocations: `tests/golden/until/same-value.ozen`,
    failing allocation 44 of 45); its failure now marks the output buffer failed. After both: `goal G-CORE-OOM:
    pass` (`oom: 2060 items, 0 failed`).
  - S78's grep at P3-3 is 1 (`G-CORE-BOUNDS`); `G-STD-HEAT-TEMP` comes with P4-2.
  - `G-OJ-ONE` after P3-3: `one: 0 0 0 0 0 33 0 0 0`; `G-OJ-SURFACE`: `surface: 0 0 0 0`.
  - `G-OJ-SAME` at the end of P3-3, with §9's lines and the drafts of `e32-section9.md`: `compare: 3017 contexts,
    89797 runs, 0 differ, 14012 allowed, 0 stale, 15.6% allowed` (the second build is HEAD's `core-gcc-release`, not
    §5's `build-plain.sh HEAD`). `G-CORE-BOUNDS` `bounds: 356 items, 0 failed`; `G-OJ-LINT-TIME` `lint-time: ok`
    (the lint 8.11 s, `bounds` 0.15 s).
  Corrections of §4, §5.2 and §6 found there:
  - §4 S48 and §6 P3-3's done condition: the pass line is `bounds: N items, 0 failed` (above).
  - §5.2's row of P3-3: the cases are `bounds-ok`, `bounds-literal`, `bounds-header`, `bounds-param`,
    `bounds-second-declarator`, `bounds-expression`, `bounds-row-ok`, `bounds-eight-ok`, `bounds-digits-ok`,
    `bounds-after-pointer`, `bounds-after-initializer`, `bounds-other-folder-ok`, `bounds-empty-input` (with the
    `-shown` lines of the failing ones).
  - §4 S80's golden: the 64 other names are `--deny` of the first 64 names of `SYN`, `PKG`, `NAM` and `TYP` in
    `diag_codes.def` that the command line knows (six names of those
    categories are refused as `NAM017 unknownDiagnostic`: `macroBody`, `quotePlacement`, `spliceNotName`, `spliceOutsideQuote`, `undefinedInMacro`,
    `whereUnsatisfied`). Its second `// args:` line (63 names) gives the range start's output, so only the first
    context has §9 lines.
- **Found by P4-1.**
  - The inputs of S50 and S52. No diagnostic of the current syntax takes as its argument a string's text with its
    escapes read: the one that does, an options block's `deny: ["a\"b\\c\nd<TAB>e"]` (`NAM017` with the argument
    `a"b\c<LF>d<TAB>e`), is `SYN018 removedSyntax` (a string in `allow`, `warn`, `deny`), which
    `G-CORE-CURRENT-SYNTAX` refuses outside `tests/golden/removed` and `silent`. A level name in a recipe's annotation
    written as a `"""` string gives the source text, quotes included, with a raw line break and tab:
    `recipe soup @allow("""a"b\c<LF>d<TAB>e""")` is `NAM017 unknownDiagnostic` with the argument
    `"""a"b\c<LF>d<TAB>e"""`, which the range start printed as `args=["\"\"\"a\"b\\c\nd<TAB>e\"\"\""]`, a raw tab
    that `json.JSONDecoder` refuses, and P4-1 prints as `args=["\"\"\"a\"b\\c\nd\te\"\"\""]` (D19 as re-decided at P4-1). That is golden
    `diag/escapes-text` (`check`).
  - The definitions output prints no phrases: `jstr` wrote the written text of declarations (a value, a type, a
    default, an annotation's argument) and of the types (`--emit types`). S52's golden is therefore an annotation's
    argument, `ingredient Kelpy : Grain @allow("""a"b\c<LF>d<TAB>e""")`, named `decl/annotation-escapes` (§5.2 said
    `decl/phrases-escapes`). With D19 re-decided at P4-1 its `debug definitions` writes `\n` and `\t`, as the range
    start did, so it is a pin (a commit of its own, a line of `scripts/red-first-exceptions.txt`); its `check` runs in
    the comparison (the `NAM017` of the unknown name) change as S50's do. Its `.out` prints the std's definitions, so P4-2's change of the std's heating actions changes it too.
  - S53 has no input: a label of the schedule's JSON is an identifier (a kitchen entry's name with `#N`, an action's
    name, `shared` or `perPerson`, a type's name, an ordered enum's value for a heat level, a dirt's or an allergy's
    name), and an identifier holds only ASCII letters and digits (`lex_word`; a byte above 0x7f is
    `SYN002 nonAsciiIdent`); a kitchen entry written as a string is `SYN003 unexpectedToken`. So no golden
    `sched/label-quote-json`; `put_json_str`'s removal is shown by `G-OJ-ONE` f and changes no output.
  - The callers of `put_json_str` that wrote an interned name call `ozni_out_json_name` (17), the one writer of a name
    as JSON, which writes `null` for the name 0; none of them is 0, as `G-OJ-SAME` shows (no schedule output changed).
    The other six (a dirt's and a target's text, the rules' `when`) write their text with `ozni_buf_json`.
    `put_json_food` (`TYPE/STATE`, two names joined by `/`) still writes its parts raw between quotes; both are
    identifiers. A candidate for P5-1's audit (U2): write it with `ozni_buf_json` from a joined name.
  - The outputs that change: only the runs of the two new goldens (their diagnostics' tab, raw in the text output and
    `\u0009` in the JSON at the range start, and their line break, `\u000a` in the JSON at the range start). No existing
    golden's `.out` changes and no existing run of the comparison differs. `debug ast` is unchanged (S77).
  - The count D19 asks for (G-OJ-SAME's 89,881 runs with the earlier tasks' lines of §9, measured with the first input
    of `diag/escapes-text`, an options block's `deny`): `ozni_buf_json`'s form changes 2,309 runs of 1,992 existing
    contexts (every `--emit types` run, through the std's kitchen `places` type, and the definitions of written text
    with a line break or a tab) beside the runs of the two new goldens; `jstr`'s form (`\n` and `\t` short, other
    controls `\u00XX`) as the one writer changes no existing run and only the 67 runs of the two new goldens (a
    scratch build of P4-1 with that form). No IR, record or schedule output of the comparison holds a line break or a
    tab. D19 was re-decided at P4-1 to `jstr`'s form by its own measure (`e41-d19-redecided.md`).
  - `G-CORE-WRITERS`' escape rule is part of the digits' check (one `r.none`, "integers written as decimal digits or
    string escapes by hand outside core/src/buf.c"), so the counts of the existing `writers-*` cases do not change. It
    reads each string literal's escapes (an escaped backslash followed by `\"`, `\\` or one of `n r t b f u`) and each
    character `'\\'` that no `==`, `!=` or `case` precedes. Cases: `writers-escape-copy`, `writers-escape-array` (with
    `-shown` lines), `writers-escape-read-ok` (the lexer's comparisons, added beside §5.2's three) and
    `writers-buf-escape-ok`.
  - S54's pin writes the escapes in a package's `license` (the strings `bundle` writes are the versions, `std`,
    `estimates` and `license`); the pin's license holds a tab as well, which an Ozen string holds raw, so writing the
    bundle with `ozni_buf_json` gives `\t`, which the lexer refuses (`SYN007 badEscape`), so the pin fails.
- **Found by P4-3.**
  - `ozni_sema_schedule_entry` reads the entry from `s->eval.entry_file` and `s->eval.entry_node` (set by
    `ozni_sema_begin_entry`), as `ozni_sema_small_tools_assumed` and `ozni_sema_level_assumptions` do; `run.c` no
    longer includes `limit.h` (`sema_int.h` does).

Corrections of §4, §5.2 and §6:

- §4 S50: the golden's input is a recipe's `@allow("""…""")` (above), not a `NAM001` of a `@label("…")`, and its
  argument is the source text with the triple quotes: `args=["\"\"\"a\"b\\c\nd\te\"\"\""]` (D19 re-decided).
- §4 S52 and §5.2: the golden is `decl/annotation-escapes`, an annotation's argument (no phrases are printed), and it
  is a pin: `debug definitions` writes `\n` and `\t` as at the range start. §5.3's break of S52 ("keep `jstr`") is
  caught by `G-OJ-ONE` f and `G-CORE-WRITERS`; the break the golden catches is a line break written `\u000a`.
- §4 S77: `ozni_buf_ozen_string` and `ozni_buf_json` now write a quote, a backslash and a line break alike, so §5.3's
  break of S77 ("write `debug ast`'s strings with `ozni_buf_json`") changes only a string with a tab or another
  control, which `syntax/multiline-string` and `decl/phrases` do not hold (see the report of the breaks).
- §4.11 D19: none but the new goldens.
- §4 S53, §5.2 and §5.3: no input can give a label with a quote; S53's row is `G-OJ-ONE` f ("keep `put_json_str`": f is
  1 or more).
- **Found by P4-2.** The prelude's change needs no core code and gives S56's type, but `temp` is on almost every std food, so a heating step's effects reach every ingredient (§2 D20's re-decision): `TYP027 effectLost` goes from `silent/lettuce-fry`, `composite/effect-lost-forms`, `composite/effect-lost-mixture`, `composite/empty-and-until`, `duplicates/calls`, `record/continuation-blank-comment` and `renderers/test/inputs/dims.ozen`, `composite/reach-whip` gains `TYP006 stateRequired ["cookRice", "x", "salt"]`, `silent/mixture-shell` loses its `crack` fix, `result/dissolve-declared` gains `TYP026`; 141 goldens' outputs change (§4.11 said about 64). Not taken; the branch `e42-work` (local, not pushed) keeps the work for the owner's decision.

### 3.1 To confirm at the start of a phase

- P0-1: that plan D has ended and the range start is `HEAD~1` of the commit that starts this plan; the map of §3 taken
  again at the range start (the functions of each judgment and their files after plan D, the members of the part
  `unitset`, the callers of `ozni_project_find_unit`, the arrays of the inventory with B2's, C's and D's changes,
  `G-OJ-ONE`'s numbers), with §3, §4 and D6 to D19 corrected where they moved; D13, D15, D16, D18 and D20 (decided on
  2026-12-17) checked again against the facts at the range start; plan D's §4.9 at its end (D21); which
  of the earlier plans' open decisions were decided otherwise than this file assumes (B2's fixed `MAC005`, D's parts
  and files, A's comparison rules and standing goals) and the tasks they change; the next free codes of `TYP` (D16,
  D17).
- P1-1: where each unit diagnostic is reported today (the std's path and a project's) and which goldens print them
  under `debug definitions` and `debug modules`, for D6's lines of §9.
- P2-2: the inputs of the comparison on which the three people counts of §3 disagree (the harness of P2-2), each named
  in §9.
- P3-3: the inventory of arrays at the start of the task (`G-CORE-BOUNDS`' first run lists them; 116 by §3's pattern
  at the range start), and the readers of `levels.c`'s `fixed_levels` (D21, S80).
- P4-2: whether plan G moved the paragraphs of `reference/language.md` and `docs/concept.md` that D20 changes (it
  did; P0-1 wrote the places of the range start in D20, with `reference/std.md`), and the places again at the task's
  start.

---

## 4. Behaviour

Each claim names its golden or goal. A new golden's expected output is written by hand from this section (and checked
against the range start's output where the section says it is unchanged), never copied from the new build. An
existing golden whose output changes is updated as §6 says: its new `.out` is the new build's, committed before the
code, and each of its differences from the old `.out` is one that a line of §9 accepts (the comparison is the oracle).

### 4.1 One unit table (D6, D7)

- **S1** A project's `unit lump = 100 g` and an ingredient's `estimates { heating { simmer { heatUp: 2..4 lump … } } }`
  give `warning EST004 estimatesFieldType ["heatUp", "Time", "Mass"]` at `2..4 lump`, as `2..4 g` does at the range
  start (golden `estimates/unit-derived-dimension`; the comparison's `build` path of the same input gives it too).
- **S2** The step of S1's food gets no `ASM010` from the refused value; it is timed as the same food with `2..4 g` is
  (`SCH012 durationUnknown`), not `260..520 s`.
- **S3** With `unit stick = 1 min`, an ingredient's `props { unitWeight: 2 stick }` is `TYP001 dimension ["Time",
  "Mass/Count"]` at `2 stick`, as `unit tick : Time = 1 min` gives at the range start (golden `dim/derived-unit-field`).
- **S4** A unit defined through another derived unit (`unit lump = 100 g`, `unit heap = 3 lump`) has the dimension
  `Mass` for the definition checks, the estimates' data check and the recipes' check alike: `heatUp: 1 heap`,
  `unitWeight: 1 heap` and a pot's `capacity: 1 heap` each get their dimension error naming `Mass` (golden
  `dim/derived-unit-chain`).
- **S5** `core/src/defcheck.c` defines no dimension type and resolves no unit (`G-OJ-ONE` a = 0), and
  `ozni_project_find_unit` has one caller, the table's build (`scripts/deciders.txt`, `G-CORE-LAYERS` rule `calls`).
- **S6** A unit's own definition errors (`TYP004 unitCycle`, `TYP005 baseUnitChanged`, `TYP001` of a unit's value) are
  reported once in `check` of the goldens that hold them (`dim/unit-cycle`, `dim/base-unit-redefine`), with the same
  arguments and places as at the range start (`G-OJ-SAME`: no line for `check` of them).
- **S7** `debug definitions` and `debug modules` of an input whose unit definition has an error print that error, as
  they print a declaration's error at the range start (lines of §9 for those contexts; golden
  `dim/unit-cycle-definitions`, `// args: debug definitions`).
- **S70** `bundle` of a project whose unit definition has an error is refused with that error, as a project with a
  declaration's error is (golden `bundle/unit-error`, a folder golden with `args` `bundle`); at the range start it is
  packed.
- **S71** `debug definitions` prints `"dimension": "Mass"` for `unit lump = 100 g`, as for `unit cupful : Mass = 100 g`
  (golden `dim/derived-unit-definitions`); at the range start the key is absent.
- **S79** A declaration's quantity of a compound dimension that does not fit (`props { density: 2 g/min }`) names the
  found dimension as the recipes' check names one (`dim_name_text`: the dimensions' table order), where the range
  start writes the written order; each output that changes is a line of §9 (golden `dim/compound-dimension-name`).
- **S8** The std and the estimates package give no new diagnostic: `debug std-check` exits 0 with the same output as
  at the range start (`G-STD-CHECK`, `G-OJ-SAME`).
- **S9** The estimates' data check runs after the unit table in the std's path and in a project's: an `EST004` of a
  derived unit is reported by `check` and `build` (golden `estimates/unit-derived-dimension` and the comparison's
  `build` path), and with `--estimates off` neither `EST004` nor `ASM010` is printed (the comparison's
  `*.estimates-off` paths of the same input, as at the range start).

### 4.2 One rule of `minDoneness` (D11)

- **S10** Probe `oj/contains10` as a golden (`defs/min-doneness-deep`): `C1` to `C9` keep their `TYP013 axisValue
  ["doneness", "done"]` at the name (`C9` reaches the `Hazard` food at the depth of the limit); `C10`, whose walk
  passes `containsDepth` before it reaches it, gets no `TYP013`, and the run reports `MAC005 internalLimit
  ["containsDepth", "8"]` once. At the range start `C10` gets nothing and no `MAC005` is reported by the definitions.
- **S72** `bundle` of a project that holds S10's chain is refused with the `MAC005` (golden `bundle/contains-deep`).
- **S11** The same input under `debug definitions` reports the `MAC005` (the load runs the rule).
- **S12** `core/src/defcheck.c` has no walk of its own (`cooked_only`, `contains_cooked`: `G-OJ-ONE` e = 0), and
  `ozni_decl_min_doneness` has two callers (`scripts/deciders.txt`).
- **S13** On every input of the comparison but S10's, each `TYP013` of `minDoneness` and each `SAF001 undercooked` is
  as at the range start (`G-OJ-SAME`), and the old and the new rank agree on every food of every input (P1-2's harness:
  the two computed side by side in a scratch build that stops on a disagreement, 0 stops; one line of the commit
  message).
- **S14** No two `static` functions of `core/src` are named `lowest_doneness` (`G-OJ-ONE` d = 0): the recipes' check's
  is `lowest_leaf_doneness`.

### 4.3 One check of a default (D12, D13)

- **S15** A type's field `avoid: [AllergenKind] = [wheet]` is `TYP013 axisValue ["AllergenKind", "wheet"]` at `wheet`
  (golden `defs/type-field-default`), as an action's parameter `n: AllergenKind = wheet` is at the range start.
- **S16** A default naming an undefined name (`n: Time = later`) is `NAM001 undefined ["later"]` once, at `later`, from
  the load, in `check` and in `debug definitions` (golden `defs/default-undefined`, a pin: the range start gives the
  same).
- **S17** `check_defaults` is gone, the fit of every default is checked by `ozni_decl_default`, which has two callers,
  the definition check and the binding of a parameter's default (`scripts/deciders.txt`; `G-OJ-ONE` h = 0).
- **S18** On every input of the comparison, the diagnostics of the defaults of parameters are as at the range start in
  every command (`G-OJ-SAME`: no line for them).
- **S19** (D13) `options home : HomeOptions {}`, whose type's `diners` default holds a diner allergic to
  wheat, gives `SAF004 allergen ["wheat", "t"]` for a toast of naan, as `homeWritten` gives at the range start, and
  its one diner counts as the menu's people (`people: 2` beside it is `TYP030 peopleCount`) (golden
  `safety/options-type-default`).
- **S20** (D13) A field written in the block wins over its type's default: `options light : HomeOptions {
  diners: [Diner {}] }` gives no `SAF004` (same golden).

### 4.4 One table of the built-ins (D10)

- **S21** `takes ceil(wait, wait, wait)` is `NAM012 arity ["ceil"]` at the second `wait` (golden `builtins/ceil-arity`,
  beside the recipe's `ceil(2 min, 3 min)`, `NAM012` at `3 min`, as at the range start).
- **S22** `takes 1 min * ceil(2.5, foo: 1)` is `NAM013 unknownArgument ["ceil", "foo"]` at `foo: 1` (golden
  `builtins/ceil-named`).
- **S23** `takes max(wait)` is `NAM012 arity ["max"]` at `max(wait)`, and no `TYP001` (golden `builtins/max-arity`).
- **S24** An argument of the wrong sort in a `takes` (`takes len(wait)`, a time where a list is taken) gets the
  diagnostic a recipe's call gets for it at the same place (`len(2 min)` in a recipe), and no `TYP001` of the result
  (golden `builtins/len-arity`, whose expected output for the `takes` is the recipe form's diagnostic at the range
  start, moved to the `takes`' place).
- **S25** Each row of `builtins.def` has a golden `tests/golden/builtins/NAME-arity.ozen` that holds a recipe's call and
  a `takes` with one argument too many, and its `.out` holds two `NAM012 arity ["NAME"]` (`G-CORE-TABLES` rule
  `builtins`; self-tests `builtin-no-golden`, `builtin-one-form`).
- **S26** No line of `core/src` compares a built-in's name as text (`str_is` or `str_eq` with a name of
  `builtins.def`; `G-CORE-TABLES` rule `builtins`, self-test `builtin-text-compare`; `G-OJ-ONE` b = 0), and
  `ozni_builtin_find` has two callers (`scripts/deciders.txt`).
- **S27** Every valid use of a built-in in the comparison's inputs (in recipes, conditions, `repeat` and `takes`) gives
  the same output as at the range start (`G-OJ-SAME`: no line for them).

### 4.5 One count of people (D9)

- **S28** `menu dinner(people: 9999)` with two flat plates gives `KIT003 vesselShortage ["FlatPlate", "9999", "2"]`,
  and no `MAC005` (golden `limits/internal-people-exact`, a pin: the range start gives the same).
- **S29** `people: 10000` gives `MAC005 internalLimit ["people", "9999"]` and no `KIT003`: the plates are not counted
  (golden `limits/internal-people-over`).
- **S30** A choice's even split with `people: 10000` gives the same `MAC005` and no split (golden
  `people/choose-people-over`); at the range start a choice splits up to 99,999 people.
- **S31** One function gives the number of people to the count of plates, the share of a plate, the split of a choice,
  the check of the diners against it and the servings a `make` takes from it (`scripts/deciders.txt`: `ozni_sema_people`
  with its callers' number), and no bound of people is written as a number (`G-OJ-ONE` c = 0).
- **S73** A `make soup` in a menu of `people: 10000` gets no servings from `people` (its amounts are as with no number
  of people), and `-s 10000` on a menu that writes no `people` gives the same `MAC005` (goldens
  `people/make-people-over`, `people/cli-servings-over` with `// args: check -s 10000 …`).
- **S32** On every input of the comparison, the counts of plates, the shares and the splits are as at the range start
  but on the inputs where the three old counts disagreed, which P2-2's harness lists (the old three and the new one
  computed side by side over the comparison's inputs; one line of the commit message) and §9 names.

### 4.6 The limits (D14 to D18)

- **S33** `count: 99` of a cutting board gives 99 units and no `MAC005` (golden `limits/internal-kitchenUnits-exact`,
  `// args: debug schedule …`, whose schedule uses `board#99`); `count: 100` gives `MAC005 internalLimit
  ["kitchenUnits", "99"]` (`limits/internal-kitchenUnits-over`).
- **S34** `count: 4294967297` (the findings' `i01b`) gives `MAC005 ["kitchenUnits", "99"]`, not one board (golden
  `kitchen/count-huge`).
- **S35** `count: 50` × `burners: 2` gives `MAC005 ["kitchenUnits", "99"]`; `count: 49` × `burners: 2` gives 98 units
  (golden `kitchen/count-burners`).
- **S36** `cooks: 99` gives no `MAC005` and `cooks: 100` gives `MAC005 ["cooks", "99"]` (goldens
  `limits/internal-cooks-exact`, a pin, and `-over`); `cooks: 4294967297` the same `MAC005` (golden
  `kitchen/cooks-huge`); `--cooks 100` the same (golden `kitchen/cli-cooks-over`, `// args: check --cooks 100 …`).
- **S74** A tableware entry `FlatPlate { count: 9999 }` gives no `MAC005` and `count: 10000` gives `MAC005 ["tableware",
  "9999"]` (goldens `limits/internal-tableware-exact`, a pin, and `-over`).
- **S37** (D16) `count: 1.5`, `burners: 1.5`, `cooks: 2.5`, `people: 2.5` and `--cooks 2.5` are each
  `TYP045 wholeCount [FIELD, VALUE]` at the value (golden `kitchen/count-not-whole`), and an options type's default
  `cooks: Count = 2.5` read by a block that does not write `cooks` gives it at the default (D13); a whole count is
  unchanged.
- **S38** `ozni_sema_count` is the only reader of a count (`scripts/deciders.txt` with its callers' number), and no
  count is cast from a quantity elsewhere (`G-OJ-ONE` i = 0).
- **S39** A recipe whose implicit ingredient's name is 300 letters long gets its type by the name's capital, as one of
  250 letters does (golden `names/long-implicit-type`; at the range start the long one has no type).
- **S40** A member written as `dish.field` where the two names hold 140 letters is read, as a short one is (golden
  `names/long-member`).
- **S41** No `char` array of a name (`buf`, `name`, `tmp`, `small`, `mid`) with a literal bound of 32 or more is in
  `core/src` (`G-OJ-ONE` g = 0); the names are interned through `ozni_intern_join`.
- **S75** A kitchen entry's field whose name has 64 letters is read, as one of 63 is (golden `names/long-field`; the
  buffers of 64 bytes at `config.c:317`, `require.c:60`, `eval.c:385`; `sema.c:2927`, `:3368`, `:5309` at writing), and
  a project's action of ten outputs gives each output its reference `.1` to `.10`, as one of nine does (golden
  `names/ten-outputs`; `ozni_sema_sub_ref`'s `'0' + k`, `eval.c:184`, and `outs[9]` of `ozni_sema_butcher`,
  `require.c:457`); P3-2 records the range start's output of both in §3.
- **S42** Plan D's pins change as D14 says: in `sched/cut-key-long` the two identical cuts whose text key holds 512
  bytes are one task, like the two of 511 bytes; in `wash/food-key-long` the wash mark whose `TYPE/STATE` holds 257
  bytes is keyed by its type and state, like the one of 256 (two lines of §9).
- **S43** A `contains` of 17 items gives the food its property from the 17, as one of 16 does (golden
  `quantity/contains-many`; at the range start the property is unknown).
- **S44** A cycle of 33 units is `TYP004 unitCycle` with the 33 names and the first again (golden `dim/unit-cycle-long`;
  at the range start the first 32).
- **S45** `trait A : B` and `trait B : A` give `TYP044 kindCycle ["A", "B", "A"]` at `A`, and no `MAC005` (golden
  `defs/trait-cycle`); `trait A : A` gives `kindCycle ["A", "A"]`; a cycle of three traits names the three; two
  cycles in one file give one `kindCycle` each (same golden).
- **S76** `kind KA : KB`, `kind KB : KA` and `type TA : TB`, `type TB : TA` each give `kindCycle` (golden
  `defs/kind-type-cycle`), and a cycle across a module and its import is named from the first declaration in the
  load's order (golden `modules/kind-cycle`, a folder golden).
- **S46** A chain of traits 33 deep with no cycle keeps `MAC005 ["typeDepth", "32"]` (`limits/internal-typeDepth-over`
  unchanged; `G-OJ-SAME`).
- **S47** Each row of `limits.def` added by this plan has its pair of goldens: `G-CORE-LIMIT-PAIRS` prints `N pairs, 0
  not exact` with `N` the range start's plus the new rows.
- **S48** (D18) `G-CORE-BOUNDS` prints `bounds: N items, 0 failed`: no array of `core/src` has a literal
  bound above 8 but the digits constant; a literal bound of 16 in a `.c` file fails it, one in a header fails it, one
  in a parameter (`char out[20]`) fails it, one of 8 passes, a row's constant passes and `OZNI_U64_DIGITS` passes
  (self-tests `bounds-literal`, `bounds-header`, `bounds-param`, `bounds-eight-ok`, `bounds-row-ok`,
  `bounds-digits-ok`).
- **S49** Every array an earlier claim does not name keeps its behaviour on every input of the comparison: an array
  whose bound became a row's constant reports that row's `MAC005` past it, and a table grows (`G-OJ-SAME`, no line for
  them; `G-CORE-OOM` over the new tables, and the fuzz job, which runs on CI's schedule, by `gh workflow run` at
  P3-4).
- **S80** (D21) A SAF selector given on the command line as the 65th level name prints `info SAF002 fixedSeverity
  ["undercooked"]` at `1:1`, as one given as the 64th does (golden `levels/saf-fixed-65` over a recipe with a
  `SAF001`, `// args: check` with 64 other `--deny NAME` before `--allow undercooked`, and a second `// args:` line with
  63); at the range start the 65th prints none and the 64th prints it (probe `oj/saf65`; plan C's §9).

### 4.7 One writer of a JSON string (D19)

- **S50** A recipe whose diagnostic argument holds `"`, `\`, a line break (`\n` in the literal) and a tab (golden
  `diag/escapes-text`, a `NAM001` of a name written in a `@label("…")` or the like that §3.1's P4-1 picks) prints, in the
  text output, `args=["a\"b\\c\u000ad\u0009e"]`, which decodes as JSON to the written text.
- **S51** The same golden under `--format json`, `--format sarif` and each `--emit` gives the same JSON string for the
  argument (`G-API-FORMATS`, `G-API-EMIT-SAME`; at the range start `G-API-FORMATS` fails on this golden, since the text
  holds a raw tab).
- **S52** `debug definitions` of a declaration whose phrase holds a line break and a tab writes them `\u000a` and
  `\u0009` (golden `decl/phrases-escapes`, `// args: debug definitions`; at the range start `\n` and `\t`).
- **S77** `debug ast` of a string with `"`, `\` and a line break prints the Ozen literal as at the range start
  (`syntax/multiline-string` and `decl/phrases` unchanged; `G-OJ-SAME`).
- **S53** The schedule's JSON writes a label holding a quote as `\"` (golden `sched/label-quote-json`; at the range
  start the quote is raw and the JSON does not parse).
- **S54** `bundle` of a project whose string holds `"`, `\` and a line break writes an Ozen literal that `unbundle`
  reads back to the same text, and `check` of the unbundled project gives the same output as of the project
  (`tests/cli/bundle-string-escapes.sh`, `G-CLI-TESTS`; it passes at the range start too, a pin of an output kept).
- **S55** Only `buf.c` writes a string's escapes: `jstr` and `put_json_str` are gone (`G-OJ-ONE` f = 0), and a function
  outside `buf.c` that writes `"\\\""` or `"\\u00`, or the same escapes as a character array (`{'\\', 'u', '0', '0'`,
  `{'\\', ch}`), fails `G-CORE-WRITERS` (self-tests `writers-escape-copy`, `writers-escape-array`,
  `writers-buf-escape-ok`).

### 4.8 The heating steps' temperature (D20)

- **S56** `simmer([water, sliced], 15 min)` gives `Mixture<contains Water<temp: hot>, contains Onion<doneness: done,
  form: pieces(slice, 3 mm), skin: removed, temp: hot>>` in `debug steps` and `debug ir` (golden `state/heat-temp`);
  the JSON IR and the record, which print no states, are unchanged (`G-OJ-SAME`: no line for them).
- **S57** Each of `simmer`, `boil`, `boilFromCold`, `parboil`, `fry`, `deepFry` and `cookRice` (in each of its three
  variants) leaves its food `temp: hot`; `boilWater` leaves `boiling`, `warm` `warm`, `chill` `chilled`, `freeze` `frozen`, and `dissolve`
  does not change `temp` (golden `state/heat-temp-actions`).
- **S58** A dish served `chilled` whose last step heats it gives `TYP042 serveTemperature [PLATED, "chilled", "hot",
  "food"]` at the plated value, `PLATED` the plated value's text, where the range start gives `"room"` as the third
  argument; the same dish chilled after the heating gives none (golden `dish/serve-chilled-heated`).
- **S59** A food that starts `frozen` and is simmered is no longer frozen, and a liquid of it is `Liquid` after the step
  (golden `state/heat-thaws`).
- **S60** A project's action that sets `doneness` over a heat source and says no `temp` leaves `temp` as it was (golden
  `state/heat-temp-project`; the language infers nothing).
- **S61** `G-STD-HEAT-TEMP` fails on an action of the std that sets `doneness` and uses `HeatSource` without setting
  `temp`, and passes on `warm` (no `doneness`) and on `dissolve` (self-tests `heat-temp-missing`, `heat-temp-warm-ok`,
  `heat-temp-no-heat-ok`).
- **S62** `reference/language.md` lists the seven actions with `temp: hot` in its table of `temp` and no longer says the
  cooking steps leave `temp`, and `docs/concept.md` gives the reason of `serve:` as the cooling model the language does
  not have; `G-DOCS-EXAMPLES` passes on the changed examples, and `grep -c 'do not change its .temp.'
  reference/language.md` is 0.
- **S78** `docs/gates.md` names the deciders of this plan, `G-CORE-BOUNDS` and `G-STD-HEAT-TEMP` (`grep -cE
  'G-CORE-BOUNDS|G-STD-HEAT-TEMP' docs/gates.md` is at least 2), and `reference/language.md` says that a built-in in
  `takes` is checked as a call is (`grep -c 'checked as a call' reference/language.md` is at least 1).

### 4.9 The surface and the gates

- **S63** Every output that differs between the range start and `HEAD` is a line of §9, and every line of §9 is taken
  by a run (`G-OJ-SAME`: `0 differ`, `0 stale`).
- **S64** No file of `bindings/`, `schemas/`, `spec/`, `tools/`, `cli/` or `estimates/` changes, nor `VERSION` or
  `stdlib/package.ozen`; of `stdlib/`, only `prelude.ozen`'s outputs of the seven actions and `README.md`; of
  `renderers/`, only `lib/names.mjs` (`G-OJ-SURFACE`).
- **S65** Each new code of this plan (`kindCycle` of D17 and `wholeCount` of D16) is appended to its category with its phrases in
  both languages, its line of `core/tests/diag-names.txt`, its name in `renderers/lib/names.mjs` and its generated
  reference (`G-CORE-DIAG-REGISTRY`, `G-CORE-DIAG-APPEND`).
- **S66** The lints of this plan each run in under 1 s, and `scripts/goals.sh --lint` stays under 10 s
  (`G-OJ-LINT-TIME`).
- **S67** Plan B2's safety sweep finds no safety judgment lost in silence (`G-CORE-SAFETY-SWEEP`), and plan A's speed
  goal holds (`G-CORE-SPEED`).
- **S68** At the end, the plan's new lints are rows of `ci/goals.tsv` with the gate `lint`, and no row names
  `plan:plans/ozen-one-judgment.md`.

### 4.10 Registered and changed things

| Kind | IDs and paths |
| --- | --- |
| Diagnostic codes | `TYP044 kindCycle` (D17, P1-4); `TYP045 wholeCount` (D16, P3-1); assigned at P0-1 |
| Rows of `core/src/limits.def` | `people` 9999, `kitchenUnits` 99, `tableware` 9999, `cooks` 99 (D15) |
| Columns of `core/src/builtins.def` | `RESULT` and the row's identifier (D10); its readers `eval.c`, `decl.c` and `resolve.c`'s `is_builtin` |
| Lines of `scripts/deciders.txt` | `ozni_project_find_unit` 1, `ozni_builtin_find` 2, `ozni_sema_people` K, `ozni_decl_min_doneness` 2, `ozni_decl_default` 2, `ozni_sema_count` K; `scripts/ledger-functions.txt`'s role `default` names `ozni_decl_min_doneness` |
| Lint rules | `check-tables.py builtins` (`G-CORE-TABLES`), `rules_core.py bounds` (`G-CORE-BOUNDS`, D18), `rules_docs.py heat-temp` (`G-STD-HEAT-TEMP`, D20), `rules_core.py writers`' escape rule (`G-CORE-WRITERS`) |
| Functions added | `ozni_units_build` (D6), `ozni_decl_min_doneness`, `ozni_decl_default`, `ozni_builtin_find`, `ozni_sema_people`, `ozni_sema_count`, `ozni_intern_join` |
| Functions removed | `defcheck.c`: `power_of`, `dimension_same`, `unit_named`, `unit_dimension`, `dimension_of`, `dimension_text`, `cooked_only`, `contains_cooked`, `written_doneness`; `sema.c` (D's files): `check_defaults`, the own lookups of `plate_people` and `plate_share`, `builtin_named`, `cand_min_doneness` (replaced), `capitalized`'s and `prefixed`'s buffers; `defs.c`: `jstr`; `plan_out.c`: `put_json_str` |
| Renamed | `lowest_doneness` of the recipes' check → `lowest_leaf_doneness`; `ozni_buf_quoted` → `ozni_buf_ozen_string` |
| The std | the outputs of `simmer`, `boil`, `boilFromCold`, `parboil`, `fry`, `deepFry`, `cookRice` (`stdlib/prelude.ozen`) |
| Documents | `reference/language.md` (`temp`, the built-ins in `takes`), `docs/concept.md` (`serve:`), `docs/gates.md` (the deciders, the bounds lint, the heat lint), `reference/diagnostics.md`, `reference/ai-guide.md` and `reference/std.md` (generated) |
| Phrases | the new codes' keys in `phrases/en.ftl` and `phrases/ja.ftl` |

### 4.11 The changed outputs (predicted; §9 holds the lines)

- The new goldens of §4 (one `CONTEXT | * | new golden: …` line each).
- D6: `debug definitions`, `debug modules` and `debug entry` of the inputs with a unit's definition error, and their
  `bundle` paths (now refused); the definitions' output of every input that declares a unit without `: Dimension`
  (`debug definitions`, `--emit definitions` and the renderer's definitions gain `"dimension"`; P1-1 lists them).
- D7: none in the repository's inputs unless one writes estimates' data in a derived unit (P1-1 searches).
- D11: the inputs with a `contains` deeper than 8 under the definitions, their `debug` and `bundle` paths
  (`limits/internal-containsDepth-*`; P1-2 confirms).
- D12, D13: inputs with a type field default that does not fit, and options blocks of a project's type that leave out a
  field the type defaults (P1-3 lists them).
- D9: the inputs where the people counts disagreed (P2-2), and those whose choice split between 10,000 and 99,999
  people.
- D10: inputs whose `takes` call a built-in wrongly (`G-OJ-SAME` shows them; P2-1 names each).
- D14: plan D's two pins (S42).
- D17: none but its goldens (no input has a cycle of traits, kinds or types; P1-4 confirms).
- D19: every input whose diagnostic argument or fix holds a control character, whose definition phrase holds a line
  break or a tab (`debug definitions`), or whose schedule label holds a quote (P4-1 lists them); `debug ast` does not
  change (S77).
- D20: the outputs that print a step's type with its states, `debug steps` and `debug ir`, of every input that calls
  one of the seven actions (about 64 golden outputs hold such a line), and the renderer's inputs that hold them. One
  line of every context per path, `* | debug.steps | except <temp:[ ]hot>|, temp:[ ]hot: the std's heating steps
  declare temp: hot (D20)` and the same for `debug.ir`, and an exact line for each run that differs otherwise (a `temp:
  boiling` made `hot`, a `TYP042` whose found temperature becomes `hot`, a `Liquid` that thaws), each with its reason;
  the std's definitions in `debug definitions`, `--emit definitions`, `--emit signatures`, `debug embedded-std` and the
  renderer's definitions (one `same-diff:` line each). P4-2 confirms the paths first with a scratch build whose
  prelude has the change, before it writes the lines. `reference/std.md` is generated again (not an output of the
  comparison; `G-DOCS-REFERENCE`).
- D21: S80's golden (one `new golden:` line); the move of `ozni_limit_steps` (P4-3) changes none.

### 4.12 Where the code goes

| Part | Files |
| --- | --- |
| D6, D7 | `core/src/units.c` (`ozni_units_build`), `core/src/resolve.c` (`ozni_project_load` calls it), `core/src/check.c` (the std's path), `core/src/defcheck.c`, `core/src/defs.c` (the unit's dimension), `core/src/estimate_check.c` (the quantity's dimension only), `core/src/run.c` (no second build), `core/src/sema_int.h` (`unitset` reads the project's table), `core/src/ozni.h` or `resolve.h` (the table in `ozni_project`), `scripts/deciders.txt`, goldens of `dim/`, `estimates/`, `bundle/` |
| D11 | `core/src/ledger.c` (`ozni_decl_min_doneness`), `core/src/defcheck.c`, the file of the leaves' helper (`lowest_leaf_doneness`), `scripts/ledger-functions.txt`, `scripts/deciders.txt`, goldens `defs/min-doneness-deep`, `bundle/contains-deep` |
| D12, D13 | `core/src/decl.c` (`ozni_decl_default`), `core/src/serve.c` (`ozni_sema_default_fits`, which becomes it, and its call in `ozni_sema_eval_param`), `core/src/defcheck.c` (type fields' names), `core/src/sema_int.h` (`options_value`) and `core/src/config.c` (`ozni_sema_block_value`, `ozni_sema_diners_list`), `scripts/deciders.txt`, goldens of `defs/`, `safety/` |
| D17 | `core/src/resolve.c` or `core/src/defcheck.c` (the cycle at load), `core/src/ledger.c`, `core/src/food.c` and `defcheck.c` (the walks stop), `core/src/diag_codes.def` and the registry of §3, goldens `defs/trait-cycle`, `defs/kind-type-cycle`, `modules/kind-cycle` |
| D10 | `core/src/builtins.def`, `core/src/eval.c`, `core/src/decl.c`, `core/src/resolve.c` (`is_builtin`), `scripts/check-tables.py`, `scripts/test-check-tables.sh`, `ci/goals.tsv` (`G-CORE-TABLES`' pass line), `scripts/deciders.txt`, `tests/golden/builtins/*` (new folder), `reference/language.md` (built-ins in `takes`) |
| D9 | `core/src/serve.c`, `core/src/dish.c`, `scripts/deciders.txt`, goldens of `people/`, `limits/` |
| D15, D16 | `core/src/limits.def`, `core/src/serve.c` (`ozni_sema_count`), `core/src/plan.c`, `core/src/config.c`, the registry of §3 (D16), goldens of `limits/`, `kitchen/` |
| D14 | `core/src/intern.c` and `intern.h` (`ozni_intern_join`), the files of §3's 20 buffers, `core/src/lex.c`, `core/src/plan.c` and `core/src/require.c` (plan D's keys), goldens of `names/`, `quantity/`, `dim/` |
| D18 | `scripts/rules_core.py` (`bounds`), `scripts/test-rules-core.sh`, `ci/goals.tsv`, `core/src/buf.h` (`OZNI_U64_DIGITS`), the files of the inventory, `docs/gates.md` |
| D19 | `core/src/buf.c`, `core/src/buf.h`, `core/src/defs.c`, `core/src/plan_out.c`, `core/src/render.c`, `core/src/bundle.c`, `scripts/rules_core.py` (`writers`), `scripts/test-rules-core.sh`, goldens of `diag/`, `decl/`, `sched/`, `tests/cli/bundle-string-escapes.sh` |
| D20 | `stdlib/prelude.ozen`, `scripts/rules_docs.py` (`heat-temp`), `scripts/test-rules-docs.sh`, `ci/goals.tsv`, `reference/language.md`, `docs/concept.md`, `docs/gates.md`, `reference/std.md` (generated by `tools/refgen/refgen.py`), `stdlib/README.md` if it lists the outputs, goldens of `state/`, `dish/`, the existing goldens and samples whose outputs change |
| D21 | `core/src/levels.c` (`fixed_levels`, S80), goldens `levels/saf-fixed-65`; `core/src/plan.c` and `core/src/run.c` (`ozni_limit_steps`, P4-3) |

---

## 5. Goals

`START` is the range start of §9. The commands run from the repository root, by hand, at the tasks and phase gates
of §6. `G-OJ-ONE` prints one number per second way of a judgment; a task's done condition names the letters it brings
to 0, and the last gate wants every number 0.

| ID | Command | Passes when |
| --- | --- | --- |
| `G-OJ-LINT` | `scripts/goals.sh --lint` | exit 0, no `FAIL` line |
| `G-OJ-PUSH` | `scripts/goals.sh --push-local` | `push-local: N goals, N passed, 0 failed, S not run`, and the `not run:` lines are those §9 records at P0-1 |
| `G-OJ-CI` | the third block below | `ci: ok`; for a push of `plans/` only (`ci.yml` ignores `plans/**`), the `agents.yml` run of `HEAD` and the `ci.yml` run of the last commit outside `plans/` |
| `G-OJ-SAME` | the first block below | exactly one line `compare: N contexts, M runs, 0 differ, K allowed, 0 stale, P% allowed` and no `removed:` or `stale:` line (S63 and every claim whose output is unchanged); `K` is 0 at P0-2 |
| `G-OJ-SURFACE` | the second block below | `surface: 0 0 0 0` (S64) |
| `G-OJ-ONE` | the second block below | `one: 0 0 0 0 0 0 0 0 0` at the last gate; each task names its letters (S5, S12, S14, S17, S26, S31, S38, S41, S55) |
| `G-OJ-LINT-TIME` | the third block below | `lint-time: ok` (S66) |
| `G-REPO-PUBLIC` | plan A's standing lint over the range, `OZEN_PUSH_RANGE="$START..HEAD" scripts/goals.sh G-REPO-PUBLIC`, from P0-2 | `goal G-REPO-PUBLIC: pass` (no personal path in a line the range adds) |
| `G-CORE-SPEED` | plan A's standing CI goal, `scripts/goals.sh --local G-CORE-SPEED` at the gates | `goal G-CORE-SPEED: pass` (S67) |

```bash
OJ=plans/ozen-one-judgment.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$OJ")
w=$(mktemp -d)
scripts/build-plain.sh "$START" "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null
git worktree add --detach "$w/start" "$START" >/dev/null

# G-OJ-SAME (S63): the range start's build on its own inputs, HEAD's build on HEAD's inputs; the lines of §9 allowed
sed -n 's/^- Changed output: //p' "$OJ" > "$w/changed.txt"
python3 -B scripts/compare-outputs.py --base-inputs "$w/start" --changed "$w/changed.txt" \
  "$w/base/ozen" "$w/new/ozen" tests/golden samples renderers/test/inputs | grep -E '^(removed|stale|differ|compare): '

git worktree remove --force "$w/start"
rm -rf "$w"
```

```bash
OJ=plans/ozen-one-judgment.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$OJ")
sum() { awk '{s += $1} END {print s + 0}'; }
# G-OJ-SURFACE (S64): a, the folders the plan does not touch and the versions; b, stdlib/ outside prelude.ozen;
# c, renderers/ outside lib/names.mjs; d, a line of stdlib/prelude.ozen changed that is not an action's signature line
a=$(git diff --name-only "$START" HEAD -- bindings schemas spec tools cli estimates VERSION stdlib/package.ozen | wc -l)
b=$(git diff --name-only "$START" HEAD -- stdlib ':!stdlib/prelude.ozen' ':!stdlib/README.md' | wc -l)
c=$(git diff --name-only "$START" HEAD -- renderers ':!renderers/lib/names.mjs' | wc -l)
d=$(git diff -U0 "$START" HEAD -- stdlib/prelude.ozen | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ' |
  grep -vcE '^[-+]action (simmer|boil|boilFromCold|parboil|fry|deepFry|cookRice)\(')
echo "surface: $a $b $c $d"

# G-OJ-ONE: a, a dimension or a unit lookup of defcheck.c's own (S5); b, a built-in's name compared as text (S26);
# c, a bound of people written as a number (S31); d, two static lowest_doneness (S14); e, the second walk of
# minDoneness (S12); f, a JSON string writer besides ozni_buf_json (S55); g, a name composed in a fixed char buffer of
# 32 bytes or more (S41); h, the check of parameters' defaults beside ozni_decl_default (S17); i, a count cast from a
# quantity or the units' bound outside ozni_sema_count (S38). Each counts lines.
a=$(git grep -hcE 'struct dimension|\bdimension_of\(|\bunit_named\(|ozni_project_find_unit' -- core/src/defcheck.c | sum)
b=$(git grep -hcE 'str_(is|eq)\((name|fn), "(ceil|floor|min|max|len|volume|split)"\)' -- 'core/src/*.c' | sum)
c=$(git grep -hcE '\b(num|diners) < 1000+\b' -- 'core/src/*.c' | sum)
d=$(( $(git grep -lE '^static [a-z_ ]*\blowest_doneness\(' -- 'core/src/*.c' | wc -l) > 1 ))
e=$(git grep -hcE '\b(cooked_only|contains_cooked)\(' -- core/src/defcheck.c | sum)
f=$(git grep -hcE '\b(jstr|put_json_str)\(' -- 'core/src/*.c' | sum)
g=$(git grep -hcE '^\s+char (buf|name|tmp|small|mid)\[([0-9]{3,}|[3-9][0-9])\];' -- 'core/src/*.c' | sum)
h=$(git grep -hcE '\bcheck_defaults\(' -- 'core/src/*.c' | sum)
i=$(git grep -hcE '\bu < 100\b|\(uint32_t\)(count|burners|q|pv\.q|s->eval\.servings)\.v\.lo\.num|\(uint32_t\)q->v\.lo\.num' -- 'core/src/*.c' | sum)
echo "one: $a $b $c $d $e $f $g $h $i"
```

```bash
# G-OJ-CI: the ci.yml run of the newest pushed commit with HEAD's files outside plans/, and the agents.yml run of HEAD
B=""; for c in $(gh run list --workflow ci.yml --branch main --event push -L 20 --json headSha -q '.[].headSha'); do
  git merge-base --is-ancestor "$c" HEAD 2>/dev/null && git diff --quiet "$c" HEAD -- ':!plans' && { B=$c; break; }; done
scripts/check-ci-green.sh --sha "$B" --ref refs/heads/main --wait 3000 >/dev/null && c1=ok || c1=failed
for _ in $(seq 100); do
  c2=$(gh run list --workflow agents.yml --commit "$(git rev-parse HEAD)" --json status,conclusion \
    -q '.[0] | if .status == "completed" then .conclusion else "" end')
  [ -n "$c2" ] && break; sleep 30; done
[ "$c1" = ok ] && [ "$c2" = success ] && echo "ci: ok" || echo "ci: ci.yml $c1, agents.yml $c2"

# G-OJ-LINT-TIME (S66): the commit-time lint within Q12's 10 s, and each lint the plan adds within 1 s and exit 0
# (best of 3); a lint not written yet is left out
python3 -B -c 'import re, subprocess, time
def best(cmd):
    runs = []
    for _ in range(3):
        s = time.perf_counter()
        r = subprocess.run(cmd, capture_output=True)
        runs.append((time.perf_counter() - s, r.returncode))
    return min(t for t, _ in runs), max(c for _, c in runs)
def keys(path):
    return set(re.findall(r"\"([\w-]+)\":", open(path).read()))
whole, _ = best(["scripts/goals.sh", "--lint"])
new = [best(["python3", "-B", "scripts/check-layers.py"]), best(["python3", "-B", "scripts/check-tables.py"]),
       best(["python3", "-B", "scripts/rules_core.py", "writers"])]
new += [best(["python3", "-B", "scripts/rules_core.py", "bounds"])] if "bounds" in keys("scripts/rules_core.py") else []
new += [best(["python3", "-B", "scripts/rules_docs.py", "heat-temp"])] if "heat-temp" in keys("scripts/rules_docs.py") else []
ok = whole <= 10 and all(t <= 1 and c == 0 for t, c in new)
print("lint-time: ok" if ok else "lint-time: %.2f s; new lints %s" % (whole, ["%.2f s exit %d" % x for x in new]))'
```

At writing (`7afe2769`), `G-OJ-ONE` prints `one: 7 11 5 1 6 35 24 2 9` and `G-OJ-SURFACE` against itself `surface: 0 0 0 0`.
At the range start (§3), `G-OJ-ONE` prints `one: 7 11 5 1 6 33 20 2 9` (letter `i` read for plan D's names, D3),
`G-OJ-SURFACE` `surface: 0 0 0 0`, `G-OJ-SAME` `compare: 2922 contexts, 87271 runs, 0 differ, 0 allowed, 0 stale, 0.0%
allowed` and `G-OJ-LINT-TIME` `lint-time: ok`.

### 5.1 Standing goals this plan adds or changes

| Goal | Gate | What it checks after this plan |
| --- | --- | --- |
| `G-CORE-LAYERS` | `lint` | S5, S12, S17, S26, S31, S38: the deciders' lines of `scripts/deciders.txt` and their callers' numbers |
| `G-CORE-TABLES` | `lint` | S25, S26: each row of `builtins.def` has its golden of both forms; no built-in compared as text |
| `G-CORE-BOUNDS` (new, D18) | `lint` | S48: no array of `core/src` bounded by a literal above 8 but the digits constant |
| `G-STD-HEAT-TEMP` (new, D20) | `lint` | S61: each std action that sets `doneness` over a heat source sets `temp` |
| `G-CORE-WRITERS` (plan D) | `lint` | S55: no string escapes written outside `buf.c` |
| `G-CORE-LIMIT-PAIRS` | `checks` | S28, S29, S33, S36, S47: the new rows' pairs |
| `G-CORE-DIAG-REGISTRY`, `G-CORE-DIAG-APPEND` | `lint` | S65: the new codes |
| `G-API-FORMATS`, `G-API-EMIT-SAME` | `checks` | S50, S51: one string in every format |
| `G-DOCS-EXAMPLES`, `G-STD-CHECK` | `checks` | S8, S62: the changed examples, the std with the new outputs |
| `G-CORE-SAFETY-SWEEP` (plan B2), `G-CORE-SPEED` (plan A) | `checks` / `gate` | S67 |
| `G-CORE-BUILD`, `G-CORE-UNIT`, `G-CORE-GOLDEN`, `G-CLI-TESTS`, `G-CORE-OOM` | `linux`, `oom-1`, `oom-2` | the goldens of §4, `tests/cli/bundle-string-escapes.sh` and the tables that replace fixed arrays (S49, S54) |
| `G-CORE-FUZZ`, `G-CORE-LEDGER` | `fuzz` (CI's schedule; started by `gh workflow run ci.yml` at P3-4), `lint` | the new tables under the fuzzer (S49); the role `default` of `scripts/ledger-functions.txt` (S12) |
| `G-REPO-SELFTESTS`, `G-REPO-SELFTEST-COVERAGE`, `G-REPO-RED-FIRST`, `G-REPO-SEPARATION` | `checks`, `lint` | the cases of §5.2; expected outputs before code |

A failing test is not weakened; its cause is found, and a difference from §4 is reported to the owner. An output that
`G-OJ-SAME` shows to differ and that §4 does not predict is a fault of the task until its cause is named.

### 5.2 Self-tests, goldens and harnesses

The goldens are written first, at the parent of the change they pin, each `.out` by hand from §4; a golden whose output
§4 says is unchanged is checked against the range start's build before it is committed, and is a pin (D1). A case of a
`scripts/test-*.sh` shows that it fails first by running the new test script against the parent's rule in a scratch
copy, written as one line of the commit message.

| Test | What it decides | Task |
| --- | --- | --- |
| goldens `estimates/unit-derived-dimension`, `dim/derived-unit-field`, `dim/derived-unit-chain`, `dim/unit-cycle-definitions`, `dim/derived-unit-definitions`, `dim/compound-dimension-name`, `bundle/unit-error`; the comparison's `build` and `*.estimates-off` paths of the first | S1–S4, S7, S9, S70, S71, S79 | P1-1 |
| the line `ozni_project_find_unit 1 …` of `scripts/deciders.txt`; `G-OJ-ONE` a | S5 | P1-1 |
| golden `defs/min-doneness-deep` (under `check` and `debug definitions`), `bundle/contains-deep`; the ranks' harness (old and new rank side by side over the comparison's inputs, 0 stops); the line `ozni_decl_min_doneness 2 …` and the role line of `scripts/ledger-functions.txt`; `G-OJ-ONE` d, e | S10–S14, S72 | P1-2 |
| goldens `defs/type-field-default`, `safety/options-type-default` (D13); the pin `defs/default-undefined`; the line `ozni_decl_default 2 …`; `G-OJ-ONE` h | S15–S20 | P1-3 |
| goldens `defs/trait-cycle`, `defs/kind-type-cycle`, `modules/kind-cycle`; the registry of the new code | S45, S46, S65, S76 | P1-4 |
| goldens `builtins/ceil-arity`, `builtins/ceil-named`, `builtins/max-arity`, `builtins/len-arity` and one `NAME-arity` per row; `scripts/test-check-tables.sh`: `builtin-no-golden`, `builtin-one-form`, `builtin-text-compare`, `builtin-other-word-ok` (`keepWarm`'s `max`, the property `volume`), `builtin-ok`; the line `ozni_builtin_find 2 …`; `G-OJ-ONE` b; S78's grep of `reference/language.md` | S21–S27, S78 | P2-1 |
| goldens `limits/internal-people-over`, `people/choose-people-over`, `people/make-people-over`, `people/cli-servings-over`; the pin `limits/internal-people-exact`; the people's harness (the old counts and the new one side by side, the disagreements listed); the line `ozni_sema_people K …`; `G-OJ-ONE` c | S28–S32, S73 | P2-2 |
| goldens `limits/internal-kitchenUnits-over`, `limits/internal-cooks-over`, `limits/internal-tableware-over`, `kitchen/count-huge`, `kitchen/count-burners`, `kitchen/cooks-huge`, `kitchen/cli-cooks-over`, `kitchen/count-not-whole` (D16); the pins `limits/internal-kitchenUnits-exact`, `-cooks-exact`, `-tableware-exact`; the line `ozni_sema_count K …`; `G-OJ-ONE` i | S33–S38, S47, S74 | P3-1 |
| goldens `names/long-implicit-type`, `names/long-member`, `names/long-field`, `names/ten-outputs`, `quantity/contains-many`, `dim/unit-cycle-long`; plan D's pins changed; `G-OJ-ONE` g | S39–S44, S75 | P3-2 |
| `scripts/test-rules-core.sh`: `bounds-literal`, `bounds-header`, `bounds-param`, `bounds-eight-ok`, `bounds-row-ok`, `bounds-digits-ok`; `G-CORE-BOUNDS`; S78's grep of `docs/gates.md`; golden `levels/saf-fixed-65` (D21) | S48, S49, S78, S80 | P3-3 |
| goldens `diag/escapes-text`, `decl/phrases-escapes`, `sched/label-quote-json`; `tests/cli/bundle-string-escapes.sh` (a pin); `scripts/test-rules-core.sh`: `writers-escape-copy`, `writers-escape-array`, `writers-buf-escape-ok`; `G-OJ-ONE` f | S50–S55, S77 | P4-1 |
| goldens `state/heat-temp`, `state/heat-temp-actions`, `dish/serve-chilled-heated`, `state/heat-thaws`, `state/heat-temp-project`; `scripts/test-rules-docs.sh`: `heat-temp-missing`, `heat-temp-warm-ok`, `heat-temp-no-heat-ok`; `G-DOCS-EXAMPLES` | S56–S62 | P4-2 |
| `G-OJ-SAME`, `G-OJ-SURFACE`, `G-REPO-PUBLIC`, `G-CORE-SPEED`, `G-CORE-SAFETY-SWEEP` at each gate; `G-OJ-LINT-TIME` from P3-4 | S63, S64, S66, S67 | every gate |

The new goldens add about 45 inputs to `tests/golden` (`G-CORE-GOLDEN`'s count grows by them). The machine checks
cover every claim of §4; §8 holds what a person reads: whether the messages of the new codes read well, the outputs'
caps out of scope, and whether the dishes P4-2's comparison lists are hot.

### 5.3 Coverage

| S | Aspect | Test or goal | Break it by | Task |
| --- | --- | --- | --- | --- |
| S1 | normal | golden `estimates/unit-derived-dimension` | read the dimension from the unit's written `: Dimension` again | P1-1 |
| S1 | real path | the comparison's `build` path of the golden (its line of §9) | run the estimates' data check before the table in the project's path | P1-1 |
| S2 | side effect | the same golden's `SCH012` and no `ASM010` | report `EST004` without marking the section unusable | P1-1 |
| S3 | normal | golden `dim/derived-unit-field` | keep `unit_dimension` in `defcheck.c` | P1-1 |
| S4 | data | golden `dim/derived-unit-chain` | resolve a unit one level only | P1-1 |
| S79 | data | golden `dim/compound-dimension-name` | keep `defcheck.c`'s `dimension_text` | P1-1 |
| S5 | structure | `G-OJ-ONE` a; `G-CORE-LAYERS` `calls` | call `ozni_project_find_unit` from `defcheck.c` again | P1-1 |
| S6 | unchanged | `G-OJ-SAME` on `dim/unit-cycle`, `dim/base-unit-redefine` | report the unit diagnostics in the build and in the recipes' check | P1-1 |
| S7 | real path | golden `dim/unit-cycle-definitions` (`debug definitions`) | build the table after `ozni_defcheck` | P1-1 |
| S8 | data | `G-STD-CHECK`; `G-OJ-SAME` on `debug std-check` | give the std's derived units no dimension | P1-1 |
| S9 | real path, estimates off | the golden and the comparison's `build` and `*.estimates-off` paths | run the data check with the estimates off | P1-1 |
| S70 | real path | golden `bundle/unit-error` | build the table after `bundle`'s test of the load's errors | P1-1 |
| S71 | data | golden `dim/derived-unit-definitions` | print `"dimension"` from the written `: Dimension` again | P1-1 |
| S10 | boundary | golden `defs/min-doneness-deep` (`C9` at the limit, `C10` past it) | return "no" at the limit in the definition check | P1-2 |
| S72 | real path | golden `bundle/contains-deep` | run the rule only from the ledger | P1-2 |
| S11 | real path | the same golden under `debug definitions` | call the rule only from the ledger | P1-2 |
| S12 | structure | `G-OJ-ONE` e; `G-CORE-LAYERS` `calls` | keep `contains_cooked` | P1-2 |
| S13 | unchanged | `G-OJ-SAME`; the ranks' harness | read the part's `minDoneness` after the declaration's | P1-2 |
| S14 | structure | `G-OJ-ONE` d | leave the recipes' check's `lowest_doneness` unrenamed | P1-2 |
| S15 | normal | golden `defs/type-field-default` | check parameters' defaults only | P1-3 |
| S16 | data | the pin `defs/default-undefined` (one `NAM001`, in `check` and `debug definitions`) | resolve the default's names in `ozni_decl_default` too | P1-3 |
| S17 | structure | `G-OJ-ONE` h; `G-CORE-LAYERS` `calls` | keep `check_defaults` beside `ozni_decl_default` | P1-3 |
| S18 | unchanged | `G-OJ-SAME` with P1-3's lines | change a parameter default's diagnostic place | P1-3 |
| S19 | normal (D13) | golden `safety/options-type-default` | read `Options`' default before the type's | P1-3 |
| S20 | no effect (D13) | the same golden's `light` | let the type's default win over a written field | P1-3 |
| S21 | normal | golden `builtins/ceil-arity` | skip the arity in the `takes` typing | P2-1 |
| S22 | normal | golden `builtins/ceil-named` | skip named arguments in the `takes` typing | P2-1 |
| S23 | boundary | golden `builtins/max-arity` (too few) | count only arguments too many | P2-1 |
| S24 | data | golden `builtins/len-arity` | skip the sort in the `takes` typing | P2-1 |
| S25 | data | `G-CORE-TABLES` `builtins`; cases `builtin-no-golden`, `builtin-one-form` | remove one row's golden | P2-1 |
| S26 | structure | `G-CORE-TABLES` `builtins`, case `builtin-text-compare`; `G-OJ-ONE` b | write `str_is(fn, "ceil")` in `decl.c` | P2-1 |
| S27 | unchanged | `G-OJ-SAME` | take the result of `min` from its first argument only | P2-1 |
| S28 | boundary | golden `limits/internal-people-exact` | set the row to 9998 | P2-2 |
| S29 | boundary | golden `limits/internal-people-over`; `G-CORE-LIMIT-PAIRS` | answer the row's value past the row (plates counted) | P2-2 |
| S30 | real path | golden `people/choose-people-over` | keep the choice's own lookup | P2-2 |
| S31 | structure | `G-CORE-LAYERS` `calls`; `G-OJ-ONE` c | keep `plate_share`'s lookup | P2-2 |
| S73 | real path | goldens `people/make-people-over`, `people/cli-servings-over` | pass `people` to `make` without the function | P2-2 |
| S32 | unchanged | `G-OJ-SAME`; the people's harness | change the order of the sources | P2-2 |
| S33 | boundary | goldens `limits/internal-kitchenUnits-exact`, `-over` | keep `u < 100` | P3-1 |
| S34 | boundary | golden `kitchen/count-huge` | cast the count to 32 bits | P3-1 |
| S35 | data | golden `kitchen/count-burners` | read `count` without `burners` | P3-1 |
| S36 | boundary | goldens `limits/internal-cooks-*`, `kitchen/cooks-huge` | cast `cooks` to 32 bits | P3-1 |
| S37 | data (D16) | golden `kitchen/count-not-whole` | accept `den != 1` as 1 | P3-1 |
| S38 | structure | `G-CORE-LAYERS` `calls`; `G-OJ-ONE` i | read `cooks` outside `ozni_sema_count` | P3-1 |
| S74 | boundary | the pin `limits/internal-tableware-exact` and `limits/internal-tableware-over` | give tableware the row `kitchenUnits` | P3-1 |
| S39 | boundary | golden `names/long-implicit-type` (250 and 300 letters) | keep `char buf[256]` | P3-2 |
| S40 | boundary | golden `names/long-member` | keep `char buf[128]` | P3-2 |
| S41 | structure | `G-OJ-ONE` g | keep one name buffer | P3-2 |
| S75 | boundary | goldens `names/long-field` (63 and 64 letters), `names/ten-outputs` (nine and ten) | keep `char buf[64]`; keep `'0' + k` | P3-2 |
| S42 | boundary | plan D's pins `sched/cut-key-long`, `wash/food-key-long` (two lines of §9) | keep the 512-byte condition | P3-2 |
| S43 | boundary | golden `quantity/contains-many` (16 and 17) | keep `frac[16]` | P3-2 |
| S44 | boundary | golden `dim/unit-cycle-long` | keep `args[32]` | P3-2 |
| S80 | boundary | golden `levels/saf-fixed-65` (the 64th and the 65th name) | keep `by < 64` in `levels.c` | P3-3 |
| S45 | normal | golden `defs/trait-cycle` | report the cycle with `MAC005` | P1-4 |
| S76 | data, order | goldens `defs/kind-type-cycle`, `modules/kind-cycle` | look for cycles among traits only; order by offset alone | P1-4 |
| S46 | unchanged | `G-OJ-SAME` on `limits/internal-typeDepth-*` | treat a long chain as a cycle | P1-4 |
| S47 | data | `G-CORE-LIMIT-PAIRS` | remove one new row's `-exact` golden | P2-2, P3-1 |
| S48 | structure | `G-CORE-BOUNDS` and its cases | leave one literal bound of 16; skip parameters | P3-3 |
| S49 | unchanged | `G-OJ-SAME`; `G-CORE-FUZZ` and `G-CORE-OOM` in CI | turn a table back into an array of 8 | P3-3 |
| S50 | normal | golden `diag/escapes-text` | keep `ozni_buf_quoted` in `render.c` | P4-1 |
| S51 | real path | `G-API-FORMATS`, `G-API-EMIT-SAME` on the golden | write a raw tab in the text | P4-1 |
| S52 | data | golden `decl/phrases-escapes` | keep `jstr` | P4-1 |
| S77 | unchanged | `G-OJ-SAME` on `syntax/multiline-string`, `decl/phrases` | write `debug ast`'s strings with `ozni_buf_json` | P4-1 |
| S53 | data | golden `sched/label-quote-json` | keep `put_json_str` | P4-1 |
| S54 | persistence | `tests/cli/bundle-string-escapes.sh` (bundle, unbundle, check) | write the bundle with `ozni_buf_json` | P4-1 |
| S55 | structure | `G-OJ-ONE` f; `G-CORE-WRITERS` cases | add an escape loop in `plan_out.c` | P4-1 |
| S56 | normal | golden `state/heat-temp` | drop `temp: hot` from `simmer` | P4-2 |
| S57 | data | golden `state/heat-temp-actions` (each of the seven, `cookRice` in its three variants, and the four that keep their values) | drop it from `cookRice`'s output | P4-2 |
| S58 | side effect | golden `dish/serve-chilled-heated` | leave `fry` without `temp` | P4-2 |
| S59 | order | golden `state/heat-thaws` | set `temp: warm` | P4-2 |
| S60 | no effect | golden `state/heat-temp-project` | infer `temp` from `uses HeatSource` | P4-2 |
| S61 | data | `G-STD-HEAT-TEMP` and its cases | remove `temp: hot` from `boil` | P4-2 |
| S62 | documents | `G-DOCS-EXAMPLES`; S62's grep | leave `reference/language.md`'s `boil` example as at the range start | P4-2 |
| S78 | documents | S78's greps of `docs/gates.md` and `reference/language.md` | leave `docs/gates.md` without the new lints | P2-1, P3-3 |
| S63 | real path | `G-OJ-SAME` at each gate | change an output no line names | every gate |
| S64 | surface | `G-OJ-SURFACE` | change `estimates/prelude.ozen` | every gate |
| S65 | data | `G-CORE-DIAG-REGISTRY`, `G-CORE-DIAG-APPEND`, `G-STD-PHRASES` | remove the new code's `ja.ftl` key | P1-4, P3-1 |
| S66 | cost | `G-OJ-LINT-TIME` | make `bounds` read each file 100 times | P3-4, P5-2 |
| S67 | safety, cost | `G-CORE-SAFETY-SWEEP`, `G-CORE-SPEED` | make the people's count read the diners first | every gate |
| S68 | end | the end commit's `grep -c 'plan:plans/ozen-one-judgment.md' ci/goals.tsv` is 0 | leave a `plan:` row | P5-3 |

The independent audit of the draft (40 findings) found, among others: that `MAC005` of a row does not stop the run (D9,
D15, R9), that the estimates' refused data is dropped by `mark_unusable` and not by `ozni_estimate_value` (D7), that
the ledger answers at the depth limit with the rank found so far (D11, S10), that `render.c:354` and `:371` are `debug
ast`'s (D19, S77), that `TYP042`'s first argument is the plated text (S58), that about 64 existing outputs change with
D20 and need an order of commits (§6), that `cookRice` writes `uses` in its variants (D20, S57), that the JSON IR and
the record print no states (§4.11), that `bundle` reads the load's errors (D6, D12, S70, S72), that the definitions'
output has a third reading of a unit's dimension (D6, S71), the other readers of people and of counts (D9, D15, S73,
S74, `--cooks`, `-s`), the estimates off (S9), the cycles of kinds and types (S76), the buffers of 32 and 64 bytes
(S75), the forms of `G-OJ-ONE` and of the lints (letters g, h, i; `builtins`' other words; the escapes as character
arrays; parameters as arrays), `is_builtin`, `G-CORE-TABLES`' pass line, `scripts/ledger-functions.txt`, a recursing
decider, the pins, the `build` and `bundle` paths of goldens, the fuzz job's schedule, `G-OJ-CI`'s wait, the
documents' claims (S78), the compound dimension's name (S79), and that D6's alternative breaches U5, so D6 is decided.
Each is taken into §2 to §10 as named. Two are answered without a change: the harnesses of P1-2 and P2-2 stay scratch
builds whose result is one line of the commit message, as plan D's harnesses are, since a harness compares the old
code with the new and cannot outlive the task that deletes the old; and the record's cap of 10,000 lines and the
scheduler's bound for an unknown time stay out of scope with their reasons (§1, §8).

Aspects that do not apply: platforms (no code of this plan is per platform; the `wasm` and platform jobs run the
goldens, `G-OJ-CI`); time and order beyond S59 (no claim is about the order of steps or the time of a schedule but
the units of S33, which the schedule prints); persistence beyond S54 (nothing else is saved).

P5-1's audit (2026-12-19), of §1, §4 with §4.10, §8, §3's "Found by" paragraphs, §2's re-decisions and the goldens and
cases the range adds. Each item is fixed with its test first, added, answered or put out of scope:

| Item | What was missing | Test, answer or place | Break it by |
| --- | --- | --- | --- |
| An options type's default levels (D12, D13) | a fault of P1-3: `ozni_decl_default` checked a default of `allow`, `warn` or `deny`, a list of `DiagnosticName`, as a record and refused every name with `TYP015 type ["Record", "Value"]` (the range start gave none), and `options_levels` read the block and the flags only, not the type's default (P1-3's candidate) | golden `levels/options-type-default` (red at its parent): the default is read by a block that does not write the field, a written list wins, an unknown name in the default is `NAM017`; `ozni_sema_check_levels` with its line of `scripts/deciders.txt` (2) | check the default as a record again; read the block's lists only |
| A unit's value naming an unknown unit (D6, U5) | `unit lump : Mass = 2 zork` and `unit mixed = 1 g 2 min` were unresolved with no diagnostic (P1-1's candidate) | golden `dim/unit-unknown-value` (red at its parent): `NAM011 unknownUnit` and `TYP001 dimension` at the value, from the build | let the build's `qty_parts` report nothing |
| A make's servings that is not whole (D16) | `make salad(servings: 2.5)` bound the value with no place, so the made recipe's count of plates refused it with no `TYP045` (P3-1's candidate) | golden `people/make-servings-not-whole` (red at its parent): `TYP045` at the make's argument, named or positional, with the trail of the make's frame (`count_at`'s `trail`); a whole `3` still counts three plates | reset `servings_at` where `ozni_sema_eval_param` reads a bound `servings` |
| `min` and `max` of two dimensions in a `takes` (D10, U3) | the `takes` named `[FIRST, SECOND]` where the call names `[SECOND, FIRST]`, the found dimension first (P2-1's candidate) | golden `builtins/min-max-dimension` (red at its parent) | report the built-ins' mismatch through `takes_both` |
| S77's break | no golden held a string that `ozni_buf_json` and `ozni_buf_ozen_string` write apart (P4-1's correction) | the pin `syntax/multiline-string-tab` (`debug ast` of a `"""` string with a quote, a backslash and a tab; green at its parent and at the range start) | `render.c:347` written with `ozni_buf_json` fails it alone (measured) |
| `put_json_food` (D19, U2) | the schedule's `TYPE/STATE` was written between quotes with no escape (P4-1's candidate) | written with `ozni_out_json_name` of the joined name; no input can fail first, since both names are identifiers (`lex_word`), so `G-OJ-SAME` with no line of §9 is the test. The other words `defs.c` and `record_out.c` write between quotes are the core's own constants (a keyword of the grammar, a slot's origin), not written text | — |
| Named bounds above 8 (D18) | `G-CORE-BOUNDS` passes a named constant (P3-3's candidate) | `OZNI_MAX_DIMS` is tied to the row `dimensions` by a `static_assert` in `units.c` (15 stops the build, measured). `ANNOTATION_TARGETS` (10), `OZNI_TABLE_BLOCKS` (26) and the counts of enums size tables of the core itself, which no written program can pass: answered, no change | — |
| A cycle of `vesselOrder` properties | P3-3 made the walk of a plate's vessel names stop past `typeDepth`; no golden held a property that names itself, on which the range start's build stops with a segmentation fault | the pin `vessels/order-cycle` (`MAC005 ["typeDepth", "32"]`; green at its parent). Naming the cycle as `TYP044` names a cycle of kinds is not D17's (properties are not kinds): a candidate for a later plan | — |
| The `dinersUnread` check (D13, re-decided after P1-3) | no claim of §4 and no row above | goldens `safety/options-type-diners-name`, `safety/options-type-other-fields`; `G-CORE-SAFETY-SWEEP` (§3, "Found by P1-3") | remove the call in `ozni_decl_check`: the golden fails and the sweep gives 3 silent |
| `ozni_sema_entry_units` (P3-1) | a decider §4.10 does not name | its line of `scripts/deciders.txt` (4), `G-CORE-LAYERS` rule `calls` | read an entry's `count` outside it |
| S65's break | the removed `ja.ftl` key is caught by `G-STD-PHRASES`, not by `G-CORE-DIAG-REGISTRY` (P1-4) | S65's row above names `G-STD-PHRASES` | as the row |
| Breaks no output can show | S6, S16, S31, S32, S46 and S76's second break, as written, change no golden (§3 for each); S52's and S53's breaks are `G-OJ-ONE` f and `G-CORE-WRITERS` (P4-1's corrections) | the break each paragraph of §3 names instead: S7 and S70 for S6, the load not resolving a default's names for S16, `calls` for S31, the diners read first for S32, a walk past `typeDepth` stopping as at a cycle for S46; no input can tell S76's two orders apart (answered) | as §3 names |
| D20 not carried out | S56–S62 and S78's `G-STD-HEAT-TEMP` have no golden, lint or case on `main`: their rows describe the branch `e42-work` | answered by D20's re-decision; at `HEAD` S62's grep gives 1 and S78's grep of `docs/gates.md` 1 (measured), as the range start's rule of `temp` stays | — |
| §4.10's table | it lacks what the tasks added | codes: `SAF009 dinersUnread`; functions: `ozni_sema_entry_units`, `ozni_sema_check_diner_fields`, `ozni_limit_value`, `ozni_intern_capital`, `ozni_sema_array`, `ozni_sema_check_levels`, `ozni_sema_levels_type`; the built-ins' identifier comes from the X macro, not a column (P2-1); the item `DiagnosticName` of `lang_items.def` (P5-1) | — |
| The silent limits P3-3's tables lift | no golden past each old bound (a choice's 16 options, a plate's 16 items, …) | answered: §4 claims them unchanged (S49), `G-CORE-BOUNDS` holds the form and `G-CORE-OOM` the allocations; a golden per old bound would pin a size no input of the comparison reaches | — |
| `made_portions`' tuple past `combineItems` (P3-2) | no golden | not reached: a recipe whose result is a tuple of 65 parts could not be written in a probe (the body's last call of an action of 65 outputs gives the make no tuple); the row's `MAC005` is shown for a list by `limits/internal-combineItems-over`. Left named | — |
| P3-3's two faults under `G-CORE-OOM` | no claim | `G-CORE-OOM` (`until/same-value`, allocation 44 of 45; `settle`'s waves) | — |
| The estimates' ninth source | `estimate.c:126` keeps 8 names of sources and drops the ninth with no diagnostic (P3-3's candidate; probe: ten sources on one `simmer` print `sources=s1,…,s8`, and the JSON's `estimates.sources` the same) | out of scope: the sources are collected by the estimates' models (`reading`'s `used`), plan F's part (§1) | — |
| `build_one`'s buffers (`cli/src/main.c`) | a module name past 2,047 bytes is built into a cut folder | out of scope: no file of `cli/` changes (D5, `G-OJ-SURFACE`) | — |

The items of §8 were read for a command that could decide them: none can, and the last item concerns the branch
`e42-work`, since D20 was not carried out on `main`.

---

## 6. Phases and tasks

Each phase gate runs `G-OJ-PUSH`, `G-OJ-SAME`, `G-OJ-SURFACE`, `G-REPO-PUBLIC`, `scripts/goals.sh --local
G-CORE-SPEED`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads `G-OJ-CI` before the next phase. Reports name each
platform: "Linux: goals pass. macOS, iOS, Android, WebAssembly: in CI". A test's mutation check (§5.3, "Break it by")
is part of each task's done condition: the break makes the test fail and the undo makes it pass, recorded as a
self-test case or one line of the commit message. A task that changes an output writes its `- Changed output:` lines
in §9 in the commit that changes it, each with the claim of §4 it comes from. A task's commits go in this order: the
new goldens and cases (red at their parent); the pins, a commit of their own named in
`scripts/red-first-exceptions.txt` (D1); the existing goldens' and samples' expected outputs that the task changes,
made by the task's build in a scratch copy and committed before the code, each difference read against the §9 line
that accepts it (`G-OJ-SAME` run on the scratch build first, with 0 differ); then the code (`G-REPO-SEPARATION`).

### Phase 0 — start

| ID | Task | Done when |
| --- | --- | --- |
| P0-1 | With every decision of §2 decided (D13, D15, D16, D18 and D20 by the owner on 2026-12-17, as recommended; this task checks them again against the facts at the range start, and a fact that has moved is corrected in §2 and in the tasks of §7 that depend on it): commit this file and the overview item (``- `plans/ozen-one-judgment.md`: one decider for each judgment of units, people, built-ins, definitions and limits, with the outputs that change listed (plan E); goals `G-OJ-*`. In progress.``, generated files included); record the range start and the not-run goals in §9; the confirmation of §3.1 for P0-1, with §3, §4 and §2 corrected, and D21's reading of plan D's §4.9 | `grep -c '^### D[0-9]*\. .*\[decided\]' plans/ozen-one-judgment.md` is 22, `grep -c '^### D[0-9]*\. .*\[open\]' plans/ozen-one-judgment.md` is 0, `grep -c '^- \*\*Decision:\*\*' plans/ozen-one-judgment.md` is 22; the range start equals `git rev-parse HEAD~1` at that commit; the two commands of §5.3's check give nothing and 0; `G-OJ-LINT` |
| P0-2 | Phase gate (push of the start) | `G-OJ-SAME` (`0 differ, 0 allowed` against itself); `G-OJ-CI` |

### Phase 1 — the definitions

| ID | Task | Done when |
| --- | --- | --- |
| P1-1 | D6, D7: the confirmation of §3.1 for P1-1; the goldens of S1–S4, S7, S9, S70, S71, S79 first (a commit, red at its parent); the one unit table (`ozni_units_build` and its callers in the order of D6), `defcheck.c`'s dimension code removed, the estimates' data check after the table, the recipes' check reading the table; the line of `scripts/deciders.txt`; the lines of §9 for S7 and for any input P1-1 finds (S1–S9) | the goldens fail at the parent and pass; `G-OJ-ONE` a is 0; `G-CORE-LAYERS`; `G-STD-CHECK`; `G-CORE-UNIT`; `G-OJ-SAME` |
| P1-2 | D11: the goldens of S10, S11, S72 first; `ozni_decl_min_doneness` and its two callers, the walks of `defcheck.c` removed, `lowest_leaf_doneness`; the role line of `scripts/ledger-functions.txt`; the ranks' harness run before the old code is deleted in the same task; the line of `scripts/deciders.txt`; §9's lines (S10–S14) | the golden fails at the parent and passes; the harness's 0 stops (commit message); `G-OJ-ONE` d and e are 0; `G-CORE-LAYERS`; `G-OJ-SAME` |
| P1-3 | D12, D13: the goldens of S15, S19, S20 first and the pin of S16; `ozni_decl_default` for parameters and type fields, `check_defaults` removed, the load's resolution of names extended to type fields; the options' field defaults from the type (D13); the line of `scripts/deciders.txt`; §9's lines for `debug definitions` and the options (S15–S20) | the goldens fail at the parent and pass; `G-OJ-ONE` h is 0; `G-CORE-LAYERS`; `G-CORE-SAFETY-SWEEP`; `G-OJ-SAME` |
| P1-4 | D17: the goldens of S45 and S76 first; the code `kindCycle` with its registry (S65); the cycle found at load and the walks stopping at it (S45, S46) | the golden fails at the parent and passes; `G-CORE-DIAG-REGISTRY`; `G-CORE-DIAG-APPEND`; `G-OJ-SAME` |
| P1-5 | Phase gate | `G-OJ-PUSH`, `G-OJ-SAME`, `G-OJ-SURFACE`, `G-REPO-PUBLIC`, `G-CORE-SPEED`, `G-OJ-CI` |

### Phase 2 — the built-ins and people

| ID | Task | Done when |
| --- | --- | --- |
| P2-1 | D10: the goldens of S21–S24 and one per row, and the cases of `test-check-tables.sh`, first; the column `RESULT` and the identifiers of `builtins.def`, `ozni_builtin_find`, the call's check and the `takes` typing from the row; `check-tables.py builtins`; the line of `scripts/deciders.txt`; the paragraph of `reference/language.md` on built-ins in `takes`; §9's lines (S21–S27) | the goldens and cases fail at the parent and pass; `G-OJ-ONE` b is 0; `G-CORE-TABLES`; `G-CORE-LAYERS`; `G-DOCS-EXAMPLES`; `G-OJ-SAME` |
| P2-2 | D9, D15's row `people`: the goldens of S29, S30, S73 first and the pin of S28; `ozni_sema_people` and its callers, the old lookups and bounds removed; the row `people`; the people's harness run before the old code is deleted, its disagreements written in §9; the line of `scripts/deciders.txt` (S28–S32, S47) | the goldens fail at the parent and pass; the harness's list (commit message); `G-OJ-ONE` c is 0; `G-CORE-LIMIT-PAIRS`; `G-CORE-LAYERS`; `G-OJ-SAME` |
| P2-3 | Phase gate | `G-OJ-PUSH`, `G-OJ-SAME`, `G-OJ-SURFACE`, `G-REPO-PUBLIC`, `G-CORE-SPEED`, `G-OJ-CI` |

### Phase 3 — the limits

| ID | Task | Done when |
| --- | --- | --- |
| P3-1 | D15, D16: the goldens of S34–S37, S74 first and the pins of S33, S36, S74; `ozni_sema_count` and its callers (`count` of tools, places and tableware, `burners`, `cooks`, and `ozni_sema_people`), the rows `kitchenUnits`, `tableware` and `cooks`, the code `wholeCount` with its registry (D16); the line of `scripts/deciders.txt` (S33–S38, S47, S65) | the goldens fail at the parent and pass; `G-OJ-ONE` i is 0; `G-CORE-LIMIT-PAIRS`; `G-CORE-DIAG-REGISTRY`; `G-CORE-LAYERS`; `G-OJ-SAME` |
| P3-2 | D14: the goldens of S39, S40, S43, S44, S75 first; `ozni_intern_join` and the 20 buffers of §3 composed without a fixed length; the lexer's buffer; plan D's key conditions removed, its two pins' lines of §9; `frac[16]` and `args[32]` made tables (S39–S44) | the goldens fail at the parent and pass; `G-OJ-ONE` g is 0; `G-CORE-OOM` (`scripts/goals.sh --local G-CORE-OOM`); `G-OJ-SAME` |
| P3-3 | D18: the confirmation of §3.1 for P3-3; the cases of `bounds` first; each array of the inventory changed to a row's constant, `OZNI_U64_DIGITS` or a table; the golden of S80 first, then `levels.c`'s `fixed_levels` made a table of the level names' marks (D21); `rules_core.py bounds` and its row of `ci/goals.tsv` (gate `lint`, D3); the paragraph of `docs/gates.md` (S48, S49, S80) | the cases and the golden fail at the parent and pass; `G-CORE-BOUNDS` (`bounds: N items, 0 failed`); `G-CORE-OOM` (`scripts/goals.sh --local G-CORE-OOM`); `G-OJ-SAME` |
| P3-4 | Phase gate, with `G-OJ-LINT-TIME` and the fuzz job started by `gh workflow run ci.yml --ref main` | `G-OJ-PUSH`, `G-OJ-SAME`, `G-OJ-SURFACE`, `G-REPO-PUBLIC`, `G-CORE-SPEED`, `G-OJ-LINT-TIME`, `G-OJ-CI`; the started run's `fuzz` job succeeded (`gh run view RUN --json jobs`) |

### Phase 4 — the outputs and the std

| ID | Task | Done when |
| --- | --- | --- |
| P4-1 | D19: the goldens of S50, S52, S53 and the cases of `writers` first, and the pin of S54; `ozni_buf_json` as the one writer of a JSON string, `jstr` and `put_json_str` removed, the text diagnostics written by it, `ozni_buf_ozen_string` for `bundle`; the escape rule of `rules_core.py writers`; §9's lines for every input P4-1 finds (S50–S55) | the goldens and cases fail at the parent and pass; `G-OJ-ONE` f is 0; `G-API-FORMATS`; `G-API-EMIT-SAME`; `G-CORE-WRITERS`; `G-OJ-SAME` |
| P4-2 | D20: the confirmation of §3.1 for P4-2; the paths of §4.11's D20 confirmed with a scratch build of the changed prelude; the goldens of S56–S60 and the cases of `heat-temp` first; the existing goldens' and samples' outputs (about 64 `.out` files, and `samples/*/expect.yaml` where they print a heated type) before the code, as §6's order says; the seven actions' outputs; `rules_docs.py heat-temp` and its row (gate `lint`, D3); `reference/language.md`, `docs/concept.md` (and `stdlib/README.md` if it lists the outputs); `reference/std.md` generated again (`python3 -B tools/refgen/refgen.py`); §9's lines of §4.11 for D20 (S56–S62) | the goldens and cases fail at the parent and pass; `G-STD-HEAT-TEMP`; `G-STD-CHECK`; `G-DOCS-EXAMPLES`; `G-DOCS-REFERENCE`; `G-OJ-SURFACE`; `G-OJ-SAME` |
| P4-3 | D21: `ozni_limit_steps` called at the end of `ozni_sema_schedule_entry` (`plan.c`) instead of after it in `eval_entry` (`run.c:95`), with the entry's name span the call has now; no output changes | `git grep -c ozni_limit_steps -- core/src/run.c` is 0; `tests/golden/limits/steps-unknown-time` keeps its `MAC001`; `G-CORE-LAYERS`; `G-OJ-SAME` with no line of §9 for it |
| P4-4 | Phase gate | `G-OJ-PUSH`, `G-OJ-SAME`, `G-OJ-SURFACE`, `G-REPO-PUBLIC`, `G-CORE-SPEED`, `G-OJ-LINT-TIME`, `G-OJ-CI` |

### Phase 5 — audit and end

| ID | Task | Done when |
| --- | --- | --- |
| P5-1 | Audit: a subagent reads §1, §4, §8, the table of §4.10, the goldens and cases written, and lists claims and aspects missing from §5.3 and items of §8 a command could decide; each is added or answered at the end of §5.3, and a fault it finds is fixed with its test first | the two commands of §5.3's check give nothing and 0; the goals of each fix |
| P5-2 | Last gate | `G-OJ-PUSH`, `G-OJ-SAME`, `G-OJ-SURFACE`, `G-OJ-ONE` all 0, `G-REPO-PUBLIC`, `G-CORE-SPEED`, `G-OJ-LINT-TIME`, `G-CORE-SAFETY-SWEEP`, `G-OJ-CI` |
| P5-3 | The commit that records the end in §9, moves this file to a line of `plans/README.md` and removes the overview item; push (D22, S68) | after it, `test ! -e plans/ozen-one-judgment.md`, `grep -c 'ozen-one-judgment' .rulesync/rules/overview.md` is 0, `grep -c 'ozen-one-judgment.md' plans/README.md` is 1, `grep -c 'plan:plans/ozen-one-judgment.md' ci/goals.tsv` is 0, `G-OJ-LINT`, `G-REPO-PUBLIC`, and `G-OJ-CI` |

§5.3's check (the plan's own consistency, run at P0-1 and P5-1):

```bash
diff <(sed -n '/^## 4\./,/^## 5\./p' plans/ozen-one-judgment.md | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' plans/ozen-one-judgment.md | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)
sed -n '/^## 8\./,/^## 9\./p' plans/ozen-one-judgment.md | grep '^- ' | grep -vc 'Reason a command cannot decide:'
```

---

## 7. Dependencies and files

| ID | Depends on | Files |
| --- | --- | --- |
| P0-1 | — | this file, `.rulesync/rules/overview.md`, the generated agent files |
| P0-2 | P0-1 | — (push) |
| P1-1 | P0-2 | `core/src/units.c`, `core/src/resolve.c`, `core/src/resolve.h`, `core/src/ozni.h`, `core/src/check.c`, `core/src/defcheck.c`, `core/src/defs.c`, `tests/golden/bundle/unit-error/`, `core/src/estimate_check.c`, `core/src/run.c`, `core/src/sema_int.h`, `scripts/deciders.txt`, `tests/golden/dim/*` (new), `tests/golden/estimates/unit-derived-dimension*`, this file (§9) |
| P1-2 | P1-1 | `core/src/ledger.c`, `core/src/defcheck.c`, the file of `lowest_leaf_doneness` and its callers, `scripts/ledger-functions.txt`, `scripts/deciders.txt`, `tests/golden/defs/min-doneness-deep.*`, `tests/golden/bundle/contains-deep/`, `scripts/red-first-exceptions.txt`, this file (§9) |
| P1-3 | P1-2; D13 | `core/src/decl.c`, `core/src/defcheck.c`, `core/src/config.c`, `scripts/deciders.txt`, `scripts/red-first-exceptions.txt`, `tests/golden/defs/type-field-default.*`, `defs/default-undefined.*`, `safety/options-type-default.*`, this file (§9) |
| P1-4 | P1-3 | `core/src/resolve.c` or `core/src/defcheck.c`, `core/src/food.c`, `core/src/diag_codes.def`, `core/tests/diag-names.txt`, `phrases/en.ftl`, `phrases/ja.ftl`, `renderers/lib/names.mjs`, `reference/diagnostics.md`, `reference/ai-guide.md`, `tests/golden/defs/trait-cycle.*`, `defs/kind-type-cycle.*`, `tests/golden/modules/kind-cycle/`, this file (§9) |
| P1-5 | P1-4 | this file (§9) |
| P2-1 | P1-5 | `core/src/builtins.def`, `core/src/eval.c`, `core/src/decl.c`, `core/src/resolve.c` (`is_builtin`), `ci/goals.tsv`, `scripts/check-tables.py`, `scripts/test-check-tables.sh`, `scripts/deciders.txt`, `tests/golden/builtins/*` (new), `reference/language.md`, this file (§9) |
| P2-2 | P1-5 | `core/src/serve.c`, `core/src/dish.c`, `core/src/limits.def`, `tests/golden/limits/internal-people-*`, `tests/golden/people/choose-people-over.*`, `make-people-over.*`, `cli-servings-over.*`, `scripts/red-first-exceptions.txt`, `scripts/deciders.txt`, this file (§9) |
| P2-3 | P2-1, P2-2 | this file (§9) |
| P3-1 | P2-3; D15, D16 | `core/src/serve.c`, `core/src/plan.c`, `core/src/config.c`, `core/src/limits.def`, the registry of §3 (D16), `tests/golden/limits/internal-kitchenUnits-*`, `internal-cooks-*`, `internal-tableware-*`, the new goldens of `tests/golden/kitchen/`, `scripts/red-first-exceptions.txt`, `scripts/deciders.txt`, this file (§9) |
| P3-2 | P3-1 | `core/src/intern.c`, `core/src/intern.h`, the files of §3's name buffers, `core/src/lex.c`, `core/src/plan.c`, `core/src/require.c`, `core/src/food.c` (`frac`), `core/src/units.c` (`args`), `core/src/eval.c` (`sub_ref`), `tests/golden/names/*`, `quantity/contains-many.*`, `dim/unit-cycle-long.*`, this file (§9) |
| P3-3 | P3-2; D18, D21 | `scripts/rules_core.py`, `scripts/test-rules-core.sh`, `ci/goals.tsv`, `core/src/buf.h`, the files of the inventory, `core/src/levels.c`, `tests/golden/levels/saf-fixed-65.*`, `docs/gates.md`, this file (§9) |
| P3-4 | P3-3 | this file (§9) |
| P4-1 | P3-4 | `core/src/buf.c`, `core/src/buf.h`, `core/src/defs.c`, `core/src/plan_out.c`, `core/src/render.c`, `core/src/bundle.c`, `scripts/rules_core.py` (`writers`), `scripts/test-rules-core.sh`, `tests/golden/diag/escapes-text.*`, `decl/phrases-escapes.*`, `sched/label-quote-json.*`, `tests/cli/bundle-string-escapes.sh`, `scripts/red-first-exceptions.txt`, the existing goldens whose outputs change, this file (§9) |
| P4-2 | P3-4; D20 | `stdlib/prelude.ozen`, `stdlib/README.md`, `scripts/rules_docs.py`, `scripts/test-rules-docs.sh`, `ci/goals.tsv`, `reference/language.md`, `docs/concept.md`, `docs/gates.md`, `reference/std.md`, `tests/golden/state/heat-*`, `dish/serve-chilled-heated.*`, the existing goldens' `.out` and samples' `expect.yaml` that change, this file (§9) |
| P4-3 | P4-2; D21 | `core/src/plan.c`, `core/src/run.c` |
| P4-4 | P4-1, P4-2, P4-3 | this file (§9) |
| P5-1 | P4-4 | this file; for its findings, the files of the part they concern |
| P5-2 | P5-1 | this file (§9) |
| P5-3 | P5-2 | this file, `plans/README.md`, `.rulesync/rules/overview.md`, the generated agent files, `ci/goals.tsv` |

Phase 1 runs in order: its four tasks all edit `core/src/defcheck.c`, and P1-4's walks are the ones P1-2 made. P2-1
and P2-2 touch no file in common but `scripts/deciders.txt` (one line each) and `this file`'s §9 (lines of their own)
and run beside each other, each in its own worktree; the second to finish rebases. Phase 3 runs in order: P3-1's
count function is what P3-3's inventory bounds, and P3-2 and P3-3 edit the same arrays. P4-1 and P4-2 both change
existing goldens' outputs and run in order, P4-1 first, so that P4-2's expected outputs are made by a build with
P4-1's writer; P4-3 changes no output and follows them.

---

## 8. Handed to the user

- D20 (the heating steps' `temp`), not carried out at P4-2: whether heated foods should be `hot`, and by which rule, given that the plain declaration changes the reach of every heating step (§2 D20, §3 "Found by P4-2") — Reason a command cannot decide: the comparison lists every judgment that would change; whether salt cooked with rice should need soaking, or frying lettuce should stay `effectLost`, is a cook's reading and a design of the language.
- Whether the messages of the new codes (`kindCycle`, `wholeCount`) and of `MAC005` for the new rows read well in both languages — Reason a command cannot decide: the checks prove the phrases exist and are used; whether a sentence is clear to a cook is a reading.
- The record's coverage, which stops at line 10,000 of a file (§1) — Reason a command cannot decide: it is a cap of an output, which no golden reaches; whether a longer file is worth a change of the record's form is the owner's choice.
- `repeat`'s argument `Range` in `TYP015 type ["Count", "Range"]` for `repeat 2.5` and `repeat 100001` (§1, out of scope) — Reason a command cannot decide: it reports and changes nothing; whether a better word is worth a change of that diagnostic's arguments is the owner's choice.
- On the branch `e42-work` (D20 is not carried out on `main`), for the inputs that P4-2's comparison lists as gaining a `TYP042`, a thawed `Liquid` or another diagnostic from `temp: hot` (the exact lines of §9, which the comparison enumerates), whether the new judgment is the right one for that dish (D20 sets `temp` on every leaf of a heated pot) — Reason a command cannot decide: the comparison lists the inputs whose judgment changed; whether a cook would call that dish hot is a reading of the dish.

---

## 9. Record

Only four kinds of line: the range start (`- Range start: SHA`, the 40 hex digits `G-OJ-SAME` reads, followed by the
goals `G-OJ-PUSH` does not run on this machine, as plan 8's §9 lists them), the phase gates, the changed outputs (`-
Changed output: CONTEXT | PATH | REASON`, the order `scripts/compare-outputs.py` reads, written by the task that changes
them) and the end. Facts found
while working change §3, §4 and §5 directly.

- Range start: e4bdf2fdb27a2ec7c3dfd1de2054f2076c92b1fe
- Not run on this machine (`G-OJ-PUSH`), the 11 goals of CI-only tools:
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
- Phase gate P0-2: `G-OJ-SAME` against itself `compare: 2922 contexts, 87271 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; `G-OJ-SURFACE` `surface: 0 0 0 0`; `G-OJ-ONE` `one: 7 11 5 1 6 33 20 2 9`; push `b44f4bec` (the start); ci.yml run 50408572796 and agents.yml run 50408572775 succeeded.
- Phase gate P1-5 and P2-3 (taken together after P1-1 to P2-2): `push-local: 53 goals, 53 passed, 0 failed, 11 not run`; `G-OJ-SAME` `compare: 2978 contexts, 88873 runs, 0 differ, 13300 allowed, 0 stale, 15.0% allowed`; `G-OJ-SURFACE` `surface: 0 0 0 0`; `G-OJ-ONE` `one: 0 0 0 0 0 33 20 0 6`; `G-CORE-SPEED` and `G-REPO-PUBLIC` pass; push `1ec34372`; ci.yml run 50433328207 and agents.yml run 50433328211 succeeded. Between them: the push of P1-1 and P1-2 (`5e6aaced`, ci.yml run 50414155019) failed `G-CORE-PROPS` (`bundle_roundtrip.py` did not skip a project with errors and no entry named; mended by `613cced7`, `CI-Fix: 50414155019`), and its next run (50426220355) failed `G-CORE-SAFETY-SWEEP` with P1-3's 2 silent mutants (mended by `SAF009 dinersUnread`, `CI-Fix: 50426220355`); ci.yml run 50430060772 of `ed044565` succeeded.
- Phase gate P3-4 and P4-4 (taken together after P3-1 to P4-3; P4-2 not carried out, §2 D20): `push-local: 53 goals, 53 passed, 0 failed, 11 not run` (two earlier runs failed for this machine's reasons: the tmpfs `/tmp` ran out of space and a run's temporary worktree went with it, and with `TMPDIR` inside the checkout `test-check-clean-tree.sh`'s `empty-input` fails; they were run again with `TMPDIR` in the session's scratch folder); `G-OJ-SAME` `compare: 3019 contexts, 89881 runs, 0 differ, 14082 allowed, 0 stale, 15.7% allowed`; `G-OJ-SURFACE` `surface: 0 0 0 0`; `G-OJ-ONE` `one: 0 0 0 0 0 0 0 0 0`; `G-OJ-LINT-TIME` `lint-time: ok`; `G-CORE-SPEED` and `G-REPO-PUBLIC` pass; push `337e2db8`; ci.yml run 50463183526 and agents.yml run 50463183539 succeeded, and the started ci.yml run 50463212394 (`gh workflow run ci.yml --ref main`) succeeded with its `fuzz` job.
- Last gate P5-2 (after the audit P5-1): `push-local: 53 goals, 53 passed, 0 failed, 11 not run`; `G-OJ-SAME` `compare: 3032 contexts, 90289 runs, 0 differ, 14400 allowed, 0 stale, 15.9% allowed`; `G-OJ-SURFACE` `surface: 0 0 0 0`; `G-OJ-ONE` `one: 0 0 0 0 0 0 0 0 0`; `G-OJ-LINT-TIME` `lint-time: ok`; `G-CORE-SAFETY-SWEEP`, `G-CORE-SPEED` and `G-REPO-PUBLIC` pass; push `4e45c7fb`; ci.yml run 50469453643 and agents.yml run 50469453683 succeeded.
- End (2026-12-19): units are resolved once at the load into one table every checker reads; one rule gives a declaration's lowest doneness; one check gives a default's fit, for parameters, type fields and an options type's fields and levels; a cycle of kinds is `TYP044 kindCycle` at the load; an options type's field that holds diners under another name is the fixed `SAF009 dinersUnread`; one table gives the built-ins, checked alike in a call and a `takes`; one function counts an entry's people and one every count, each with its row of limits and `TYP045 wholeCount`; names are composed with no fixed length and every array of the core is bounded by a row, the digits or a table that grows (`G-CORE-BOUNDS`); `levels.c` marks the fixed levels in a table of the level names; one function writes a JSON string (the form `jstr` wrote, D19 re-decided); `ozni_limit_steps` runs at the end of the entry's schedule. D20 (the heating steps' `temp`) was not carried out (§2, §8). The changed outputs are the lines above.
- Changed output: tests/golden/estimates/unit-derived-dimension.ozen | * | new golden: heatUp written in a unit with no written dimension is EST004 with the dimension the unit table gives, Mass, and its section is not used, so the step is SCH012 and gets no ASM010; with the estimates off neither is printed (S1, S2, S9)
- Changed output: tests/golden/dim/derived-unit-field.ozen | * | new golden: unitWeight in a unit with no written dimension is TYP001 with the dimension of its value, as with a written one (S3)
- Changed output: tests/golden/dim/derived-unit-chain.ozen --kitchen home | * | new golden: a unit made of another derived unit is Mass for the definition checks, the estimates' data check and the recipes' check alike (S4)
- Changed output: tests/golden/dim/compound-dimension-name.ozen | * | new golden: a declaration's quantity of a compound dimension names the found dimension in the order of the dimensions' table, as the recipes' check does (S79)
- Changed output: tests/golden/dim/unit-cycle-definitions.ozen | * | new golden: debug definitions prints a unit's own errors, which the load now reports (S7)
- Changed output: tests/golden/bundle/unit-error | * | new golden: bundle refuses a project whose unit has an error with the load's error, before the recipes' check runs (S70)
- Changed output: tests/golden/decl/unit.ozen | check.emit-definitions | the definitions print the dimension of tbsp and gPerMl from the unit table, Volume and Mass/Volume (D6, S71)
- Changed output: tests/golden/decl/unit.ozen | check.emit-all | the definitions print the dimension of tbsp and gPerMl from the unit table, Volume and Mass/Volume (D6, S71)
- Changed output: tests/golden/decl/unit.ozen | check.mask-bindings | the definitions print the dimension of tbsp and gPerMl from the unit table, Volume and Mass/Volume (D6, S71)
- Changed output: tests/golden/decl/unit.ozen | check.mask-bindings-types | the definitions print the dimension of tbsp and gPerMl from the unit table, Volume and Mass/Volume (D6, S71)
- Changed output: tests/golden/decl/unit.ozen | check.mask-golden-json | the definitions print the dimension of tbsp and gPerMl from the unit table, Volume and Mass/Volume (D6, S71)
- Changed output: tests/golden/decl/unit.ozen | debug.definitions | the load reports TYP005 baseUnitChanged of the file's own g, so debug definitions prints it and no definitions (D6, S7)
- Changed output: tests/golden/decl/unit.ozen | debug.entry | the load reports TYP005 baseUnitChanged of the file's own g, so debug entry prints it where it printed NAM010 noEntry (D6, S7)
- Changed output: tests/golden/decl/unit.ozen | render | the load reports TYP005 baseUnitChanged of the file's own g, so render prints it where it printed NAM010 noEntry (D6, S7)
- Changed output: tests/golden/defs/kind-unit-dimension.ozen | check.emit-definitions | the definitions print the dimension of sprig and glug from the unit table, Count and Volume (D6, S71)
- Changed output: tests/golden/defs/kind-unit-dimension.ozen | check.emit-all | the definitions print the dimension of sprig and glug from the unit table, Count and Volume (D6, S71)
- Changed output: tests/golden/defs/kind-unit-dimension.ozen | check.mask-bindings | the definitions print the dimension of sprig and glug from the unit table, Count and Volume (D6, S71)
- Changed output: tests/golden/defs/kind-unit-dimension.ozen | check.mask-bindings-types | the definitions print the dimension of sprig and glug from the unit table, Count and Volume (D6, S71)
- Changed output: tests/golden/defs/kind-unit-dimension.ozen | check.mask-golden-json | the definitions print the dimension of sprig and glug from the unit table, Count and Volume (D6, S71)
- Changed output: tests/golden/defs/kind-follow-unit.ozen | debug.definitions | the load reports TYP001 of the value of the unit scoop, so debug definitions prints it and no definitions (D6, S7)
- Changed output: tests/golden/defs/kind-follow-unit.ozen | debug.entry | the load reports TYP001 of the value of the unit scoop, so debug entry prints it and no entry (D6, S7)
- Changed output: tests/golden/defs/kind-follow-unit.ozen | render | the load reports TYP001 of the value of the unit scoop, so render prints it and does not run the recipes' check (D6, S7)
- Changed output: tests/golden/dim/base-unit-redefine.ozen | debug.definitions | the load reports TYP005 baseUnitChanged, so debug definitions prints it and no definitions (D6, S7)
- Changed output: tests/golden/dim/base-unit-redefine.ozen | debug.entry | the load reports TYP005 baseUnitChanged, so debug entry prints it where it printed NAM010 noEntry (D6, S7)
- Changed output: tests/golden/dim/base-unit-redefine.ozen | render | the load reports TYP005 baseUnitChanged, so render prints it where it printed NAM010 noEntry (D6, S7)
- Changed output: tests/golden/dim/unit-cycle.ozen | debug.definitions | the load reports TYP004 unitCycle, so debug definitions prints it and no definitions (D6, S7)
- Changed output: tests/golden/dim/unit-cycle.ozen | debug.entry | the load reports TYP004 unitCycle, so debug entry prints it where it printed NAM010 noEntry (D6, S7)
- Changed output: tests/golden/dim/unit-cycle.ozen | render | the load reports TYP004 unitCycle, so render prints it where it printed NAM010 noEntry (D6, S7)
- Changed output: tests/golden/limits/internal-dimensions-over.ozen | debug.definitions | the unit table's MAC005 internalLimit of dimensions is reported by the load, so debug definitions prints it and no definitions (D6, S7)
- Changed output: tests/golden/limits/internal-dimensions-over.ozen | debug.entry | the unit table's MAC005 internalLimit of dimensions is reported by the load, so debug entry prints it and no entry (D6, S7)
- Changed output: tests/golden/limits/internal-dimensions-over.ozen | render | the unit table's MAC005 internalLimit of dimensions is reported by the load, so render prints it and does not run the recipes' check (D6, S7)
- Changed output: tests/golden/limits/internal-unitDepth-over.ozen | debug.definitions | the unit table's MAC005 internalLimit of unitDepth is reported by the load, so debug definitions prints it and no definitions (D6, S7)
- Changed output: tests/golden/limits/internal-unitDepth-over.ozen | debug.entry | the unit table's MAC005 internalLimit of unitDepth is reported by the load, so debug entry prints it and no entry (D6, S7)
- Changed output: tests/golden/limits/internal-unitDepth-over.ozen | render | the unit table's MAC005 internalLimit of unitDepth is reported by the load, so render prints it and does not run the recipes' check (D6, S7)
- Changed output: tests/golden/silent/unit-dim.ozen | check.emit-definitions | the definitions print no dimension for the unit weird, whose written Onion is not a dimension, since the unit table gives it none (D6, S71)
- Changed output: tests/golden/silent/unit-dim.ozen | check.emit-all | the definitions print no dimension for the unit weird, whose written Onion is not a dimension, since the unit table gives it none (D6, S71)
- Changed output: tests/golden/silent/unit-dim.ozen | check.mask-bindings | the definitions print no dimension for the unit weird, whose written Onion is not a dimension, since the unit table gives it none (D6, S71)
- Changed output: tests/golden/silent/unit-dim.ozen | check.mask-bindings-types | the definitions print no dimension for the unit weird, whose written Onion is not a dimension, since the unit table gives it none (D6, S71)
- Changed output: tests/golden/silent/unit-dim.ozen | check.mask-golden-json | the definitions print no dimension for the unit weird, whose written Onion is not a dimension, since the unit table gives it none (D6, S71)
- Changed output: tests/golden/silent/unit-dim.ozen | debug.definitions | the load reports TYP001 of the value of the unit k4 beside the TYP029 it reported (D6, S7)
- Changed output: tests/golden/silent/unit-dim.ozen | debug.entry | the load reports TYP001 of the value of the unit k4 beside the TYP029 it reported (D6, S7)
- Changed output: tests/golden/silent/unit-dim.ozen | render | the load reports TYP001 of the value of the unit k4 beside the TYP029 it reported (D6, S7)
- Changed output: tests/golden/defs/min-doneness-deep.ozen | * | new golden: the definition check answers minDoneness through the ledger's rule, so C9 keeps TYP013 at the limit and C10, whose walk passes containsDepth, gets MAC005 internalLimit under check and debug definitions (S10, S11)
- Changed output: tests/golden/bundle/min-doneness-deep | * | new golden: bundle refuses a project whose declarations hold a contains chain deeper than containsDepth with the load's MAC005, where it packed it (S72)
- Changed output: tests/golden/defs/type-field-default.ozen | * | new golden: a type's field default that does not fit its type is TYP013 axisValue at the value, as a parameter's default is, by the one check of a default (S15, S17)
- Changed output: tests/golden/safety/options-type-default.ozen --entry dinner --options home | * | new golden: an options block that leaves out diners reads its type's default, so the defaulted diner's wheat allergy is SAF004 as in a block that writes it (S19)
- Changed output: tests/golden/safety/options-type-default.ozen --entry party --options home | * | new golden: the diner of the options type's default counts as the menu's people, so people: 2 beside it is TYP030 peopleCount at the default, with the SAF004 (S19)
- Changed output: tests/golden/defs/trait-cycle.ozen | * | new golden: a cycle of traits, a trait that is its own parent and a cycle of three are TYP044 kindCycle once each, named from the first declaration, and the walks that reach them stop with no MAC005 typeDepth; the food of a trait on a cycle has its safety unknown by the TYP044 (S45)
- Changed output: tests/golden/defs/kind-type-cycle.ozen --options home | * | new golden: a cycle of kinds and a cycle of types are TYP044 kindCycle, and the options block of a type on the cycle stops its walks with no MAC005 typeDepth (S76)
- Changed output: tests/golden/modules/kind-cycle | * | new golden: a cycle of traits in an imported module is TYP044 kindCycle at its first declaration, and the importing module's walk that reaches it stops with no MAC005 typeDepth (S76)
- Changed output: tests/golden/levels/stops-fixed --allow internalLimit cycle.ozen | * | the trait cycle Husk, Chaff is TYP044 kindCycle at the load and its walks stop, so no MAC005 typeDepth is reported and none is held at its fixed severity (no SAF002); Spelt's safety is unknown by the TYP044 (D17, S45)
- Changed output: tests/golden/levels/stops-fixed --allow MAC cycle.ozen | * | the trait cycle Husk, Chaff is TYP044 kindCycle at the load and its walks stop, so no MAC005 typeDepth is reported and none is held at its fixed severity (no SAF002); Spelt's safety is unknown by the TYP044 (D17, S45)
- Changed output: * | check.emit-definitions | same-diff: the definitions list the diagnostic names, which gain TYP044 kindCycle (D17, S65) SAF009 dinersUnread (D13) and TYP045 wholeCount (D16, S65)
- Changed output: * | check.emit-all | same-diff: the definitions list the diagnostic names, which gain TYP044 kindCycle (D17, S65) SAF009 dinersUnread (D13) and TYP045 wholeCount (D16, S65)
- Changed output: * | check.mask-bindings | same-diff: the definitions list the diagnostic names, which gain TYP044 kindCycle (D17, S65) SAF009 dinersUnread (D13) and TYP045 wholeCount (D16, S65)
- Changed output: * | check.mask-bindings-types | same-diff: the definitions list the diagnostic names, which gain TYP044 kindCycle (D17, S65) SAF009 dinersUnread (D13) and TYP045 wholeCount (D16, S65)
- Changed output: * | check.mask-golden-json | same-diff: the definitions list the diagnostic names, which gain TYP044 kindCycle (D17, S65) SAF009 dinersUnread (D13) and TYP045 wholeCount (D16, S65)
- Changed output: * | debug.definitions | same-diff: the definitions list the diagnostic names, which gain TYP044 kindCycle (D17, S65) SAF009 dinersUnread (D13) and TYP045 wholeCount (D16, S65)
- Changed output: * | render | same-diff: the renderer's definitions list the diagnostic names, which gain TYP044 kindCycle (D17, S65) SAF009 dinersUnread (D13) and TYP045 wholeCount (D16, S65)
- Changed output: * | as-written: debug definitions | same-diff: the definitions list the diagnostic names, which gain TYP044 kindCycle (D17, S65) SAF009 dinersUnread (D13) and TYP045 wholeCount (D16, S65)
- Changed output: * | as-written: check --format json --emit definitions | same-diff: the definitions list the diagnostic names, which gain TYP044 kindCycle (D17, S65) SAF009 dinersUnread (D13) and TYP045 wholeCount (D16, S65)
- Changed output: tests/golden/bundle/min-doneness-deep | check.emit-definitions | new golden: bundle refuses a project whose declarations hold a contains chain deeper than containsDepth with the load's MAC005, where it packed it (S72); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/bundle/min-doneness-deep | check.emit-all | new golden: bundle refuses a project whose declarations hold a contains chain deeper than containsDepth with the load's MAC005, where it packed it (S72); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/bundle/min-doneness-deep | check.mask-bindings | new golden: bundle refuses a project whose declarations hold a contains chain deeper than containsDepth with the load's MAC005, where it packed it (S72); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/bundle/min-doneness-deep | check.mask-bindings-types | new golden: bundle refuses a project whose declarations hold a contains chain deeper than containsDepth with the load's MAC005, where it packed it (S72); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/bundle/min-doneness-deep | check.mask-golden-json | new golden: bundle refuses a project whose declarations hold a contains chain deeper than containsDepth with the load's MAC005, where it packed it (S72); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/bundle/min-doneness-deep | debug.definitions | new golden: bundle refuses a project whose declarations hold a contains chain deeper than containsDepth with the load's MAC005, where it packed it (S72); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/bundle/min-doneness-deep | render | new golden: bundle refuses a project whose declarations hold a contains chain deeper than containsDepth with the load's MAC005, where it packed it (S72); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/bundle/unit-error | debug.definitions | new golden: bundle refuses a project whose unit has an error with the load's error, before the recipes' check runs (S70); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/bundle/unit-error | render | new golden: bundle refuses a project whose unit has an error with the load's error, before the recipes' check runs (S70); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/kind-type-cycle.ozen --options home | check.emit-definitions | new golden: a cycle of kinds and a cycle of types are TYP044 kindCycle, and the options block of a type on the cycle stops its walks with no MAC005 typeDepth (S76); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/kind-type-cycle.ozen --options home | check.emit-all | new golden: a cycle of kinds and a cycle of types are TYP044 kindCycle, and the options block of a type on the cycle stops its walks with no MAC005 typeDepth (S76); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/kind-type-cycle.ozen --options home | check.mask-bindings | new golden: a cycle of kinds and a cycle of types are TYP044 kindCycle, and the options block of a type on the cycle stops its walks with no MAC005 typeDepth (S76); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/kind-type-cycle.ozen --options home | check.mask-bindings-types | new golden: a cycle of kinds and a cycle of types are TYP044 kindCycle, and the options block of a type on the cycle stops its walks with no MAC005 typeDepth (S76); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/kind-type-cycle.ozen --options home | check.mask-golden-json | new golden: a cycle of kinds and a cycle of types are TYP044 kindCycle, and the options block of a type on the cycle stops its walks with no MAC005 typeDepth (S76); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/kind-type-cycle.ozen --options home | debug.definitions | new golden: a cycle of kinds and a cycle of types are TYP044 kindCycle, and the options block of a type on the cycle stops its walks with no MAC005 typeDepth (S76); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/kind-type-cycle.ozen --options home | render | new golden: a cycle of kinds and a cycle of types are TYP044 kindCycle, and the options block of a type on the cycle stops its walks with no MAC005 typeDepth (S76); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/min-doneness-deep.ozen | check.emit-definitions | new golden: the definition check answers minDoneness through the ledger's rule, so C9 keeps TYP013 at the limit and C10, whose walk passes containsDepth, gets MAC005 internalLimit under check and debug definitions (S10, S11); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/min-doneness-deep.ozen | check.emit-all | new golden: the definition check answers minDoneness through the ledger's rule, so C9 keeps TYP013 at the limit and C10, whose walk passes containsDepth, gets MAC005 internalLimit under check and debug definitions (S10, S11); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/min-doneness-deep.ozen | check.mask-bindings | new golden: the definition check answers minDoneness through the ledger's rule, so C9 keeps TYP013 at the limit and C10, whose walk passes containsDepth, gets MAC005 internalLimit under check and debug definitions (S10, S11); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/min-doneness-deep.ozen | check.mask-bindings-types | new golden: the definition check answers minDoneness through the ledger's rule, so C9 keeps TYP013 at the limit and C10, whose walk passes containsDepth, gets MAC005 internalLimit under check and debug definitions (S10, S11); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/min-doneness-deep.ozen | check.mask-golden-json | new golden: the definition check answers minDoneness through the ledger's rule, so C9 keeps TYP013 at the limit and C10, whose walk passes containsDepth, gets MAC005 internalLimit under check and debug definitions (S10, S11); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/min-doneness-deep.ozen | debug.definitions | new golden: the definition check answers minDoneness through the ledger's rule, so C9 keeps TYP013 at the limit and C10, whose walk passes containsDepth, gets MAC005 internalLimit under check and debug definitions (S10, S11); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/min-doneness-deep.ozen | render | new golden: the definition check answers minDoneness through the ledger's rule, so C9 keeps TYP013 at the limit and C10, whose walk passes containsDepth, gets MAC005 internalLimit under check and debug definitions (S10, S11); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/min-doneness-deep.ozen | as-written: debug definitions | new golden: the definition check answers minDoneness through the ledger's rule, so C9 keeps TYP013 at the limit and C10, whose walk passes containsDepth, gets MAC005 internalLimit under check and debug definitions (S10, S11); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/trait-cycle.ozen | check.emit-definitions | new golden: a cycle of traits, a trait that is its own parent and a cycle of three are TYP044 kindCycle once each, named from the first declaration, and the walks that reach them stop with no MAC005 typeDepth; the food of a trait on a cycle has its safety unknown by the TYP044 (S45); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/trait-cycle.ozen | check.emit-all | new golden: a cycle of traits, a trait that is its own parent and a cycle of three are TYP044 kindCycle once each, named from the first declaration, and the walks that reach them stop with no MAC005 typeDepth; the food of a trait on a cycle has its safety unknown by the TYP044 (S45); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/trait-cycle.ozen | check.mask-bindings | new golden: a cycle of traits, a trait that is its own parent and a cycle of three are TYP044 kindCycle once each, named from the first declaration, and the walks that reach them stop with no MAC005 typeDepth; the food of a trait on a cycle has its safety unknown by the TYP044 (S45); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/trait-cycle.ozen | check.mask-bindings-types | new golden: a cycle of traits, a trait that is its own parent and a cycle of three are TYP044 kindCycle once each, named from the first declaration, and the walks that reach them stop with no MAC005 typeDepth; the food of a trait on a cycle has its safety unknown by the TYP044 (S45); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/trait-cycle.ozen | check.mask-golden-json | new golden: a cycle of traits, a trait that is its own parent and a cycle of three are TYP044 kindCycle once each, named from the first declaration, and the walks that reach them stop with no MAC005 typeDepth; the food of a trait on a cycle has its safety unknown by the TYP044 (S45); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/trait-cycle.ozen | debug.definitions | new golden: a cycle of traits, a trait that is its own parent and a cycle of three are TYP044 kindCycle once each, named from the first declaration, and the walks that reach them stop with no MAC005 typeDepth; the food of a trait on a cycle has its safety unknown by the TYP044 (S45); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/trait-cycle.ozen | render | new golden: a cycle of traits, a trait that is its own parent and a cycle of three are TYP044 kindCycle once each, named from the first declaration, and the walks that reach them stop with no MAC005 typeDepth; the food of a trait on a cycle has its safety unknown by the TYP044 (S45); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/type-field-default.ozen | check.emit-definitions | new golden: a type's field default that does not fit its type is TYP013 axisValue at the value, as a parameter's default is, by the one check of a default (S15, S17); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/type-field-default.ozen | check.emit-all | new golden: a type's field default that does not fit its type is TYP013 axisValue at the value, as a parameter's default is, by the one check of a default (S15, S17); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/type-field-default.ozen | check.mask-bindings | new golden: a type's field default that does not fit its type is TYP013 axisValue at the value, as a parameter's default is, by the one check of a default (S15, S17); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/type-field-default.ozen | check.mask-bindings-types | new golden: a type's field default that does not fit its type is TYP013 axisValue at the value, as a parameter's default is, by the one check of a default (S15, S17); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/defs/type-field-default.ozen | check.mask-golden-json | new golden: a type's field default that does not fit its type is TYP013 axisValue at the value, as a parameter's default is, by the one check of a default (S15, S17); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/compound-dimension-name.ozen | check.emit-definitions | new golden: a declaration's quantity of a compound dimension names the found dimension in the order of the dimensions' table, as the recipes' check does (S79); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/compound-dimension-name.ozen | check.emit-all | new golden: a declaration's quantity of a compound dimension names the found dimension in the order of the dimensions' table, as the recipes' check does (S79); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/compound-dimension-name.ozen | check.mask-bindings | new golden: a declaration's quantity of a compound dimension names the found dimension in the order of the dimensions' table, as the recipes' check does (S79); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/compound-dimension-name.ozen | check.mask-bindings-types | new golden: a declaration's quantity of a compound dimension names the found dimension in the order of the dimensions' table, as the recipes' check does (S79); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/compound-dimension-name.ozen | check.mask-golden-json | new golden: a declaration's quantity of a compound dimension names the found dimension in the order of the dimensions' table, as the recipes' check does (S79); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/compound-dimension-name.ozen | debug.definitions | new golden: a declaration's quantity of a compound dimension names the found dimension in the order of the dimensions' table, as the recipes' check does (S79); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/compound-dimension-name.ozen | render | new golden: a declaration's quantity of a compound dimension names the found dimension in the order of the dimensions' table, as the recipes' check does (S79); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/derived-unit-chain.ozen --kitchen home | check.emit-definitions | new golden: a unit made of another derived unit is Mass for the definition checks, the estimates' data check and the recipes' check alike (S4); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/derived-unit-chain.ozen --kitchen home | check.emit-all | new golden: a unit made of another derived unit is Mass for the definition checks, the estimates' data check and the recipes' check alike (S4); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/derived-unit-chain.ozen --kitchen home | check.mask-bindings | new golden: a unit made of another derived unit is Mass for the definition checks, the estimates' data check and the recipes' check alike (S4); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/derived-unit-chain.ozen --kitchen home | check.mask-bindings-types | new golden: a unit made of another derived unit is Mass for the definition checks, the estimates' data check and the recipes' check alike (S4); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/derived-unit-chain.ozen --kitchen home | check.mask-golden-json | new golden: a unit made of another derived unit is Mass for the definition checks, the estimates' data check and the recipes' check alike (S4); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/derived-unit-chain.ozen --kitchen home | debug.definitions | new golden: a unit made of another derived unit is Mass for the definition checks, the estimates' data check and the recipes' check alike (S4); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/derived-unit-chain.ozen --kitchen home | render | new golden: a unit made of another derived unit is Mass for the definition checks, the estimates' data check and the recipes' check alike (S4); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/derived-unit-definitions.ozen | check.emit-definitions | new golden: the definitions print each unit's dimension from the unit table, a written one or its value's (S71); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/derived-unit-definitions.ozen | check.emit-all | new golden: the definitions print each unit's dimension from the unit table, a written one or its value's (S71); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/derived-unit-definitions.ozen | check.mask-bindings | new golden: the definitions print each unit's dimension from the unit table, a written one or its value's (S71); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/derived-unit-definitions.ozen | check.mask-bindings-types | new golden: the definitions print each unit's dimension from the unit table, a written one or its value's (S71); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/derived-unit-definitions.ozen | check.mask-golden-json | new golden: the definitions print each unit's dimension from the unit table, a written one or its value's (S71); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/derived-unit-definitions.ozen | debug.definitions | new golden: the definitions print each unit's dimension from the unit table, a written one or its value's (S71); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/derived-unit-definitions.ozen | as-written: debug definitions | new golden: the definitions print each unit's dimension from the unit table, a written one or its value's (S71); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/derived-unit-field.ozen | check.emit-definitions | new golden: unitWeight in a unit with no written dimension is TYP001 with the dimension of its value, as with a written one (S3); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/derived-unit-field.ozen | check.emit-all | new golden: unitWeight in a unit with no written dimension is TYP001 with the dimension of its value, as with a written one (S3); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/derived-unit-field.ozen | check.mask-bindings | new golden: unitWeight in a unit with no written dimension is TYP001 with the dimension of its value, as with a written one (S3); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/derived-unit-field.ozen | check.mask-bindings-types | new golden: unitWeight in a unit with no written dimension is TYP001 with the dimension of its value, as with a written one (S3); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/derived-unit-field.ozen | check.mask-golden-json | new golden: unitWeight in a unit with no written dimension is TYP001 with the dimension of its value, as with a written one (S3); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/derived-unit-field.ozen | debug.definitions | new golden: unitWeight in a unit with no written dimension is TYP001 with the dimension of its value, as with a written one (S3); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/derived-unit-field.ozen | render | new golden: unitWeight in a unit with no written dimension is TYP001 with the dimension of its value, as with a written one (S3); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/unit-cycle-definitions.ozen | debug.definitions | new golden: debug definitions prints a unit's own errors, which the load now reports (S7); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/unit-cycle-definitions.ozen | render | new golden: debug definitions prints a unit's own errors, which the load now reports (S7); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/dim/unit-cycle-definitions.ozen | as-written: debug definitions | new golden: debug definitions prints a unit's own errors, which the load now reports (S7); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/estimates/unit-derived-dimension.ozen | check.emit-definitions | new golden: heatUp written in a unit with no written dimension is EST004 with the dimension the unit table gives, Mass, and its section is not used, so the step is SCH012 and gets no ASM010; with the estimates off neither is printed (S1, S2, S9); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/estimates/unit-derived-dimension.ozen | check.emit-all | new golden: heatUp written in a unit with no written dimension is EST004 with the dimension the unit table gives, Mass, and its section is not used, so the step is SCH012 and gets no ASM010; with the estimates off neither is printed (S1, S2, S9); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/estimates/unit-derived-dimension.ozen | check.mask-bindings | new golden: heatUp written in a unit with no written dimension is EST004 with the dimension the unit table gives, Mass, and its section is not used, so the step is SCH012 and gets no ASM010; with the estimates off neither is printed (S1, S2, S9); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/estimates/unit-derived-dimension.ozen | check.mask-bindings-types | new golden: heatUp written in a unit with no written dimension is EST004 with the dimension the unit table gives, Mass, and its section is not used, so the step is SCH012 and gets no ASM010; with the estimates off neither is printed (S1, S2, S9); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/estimates/unit-derived-dimension.ozen | check.mask-golden-json | new golden: heatUp written in a unit with no written dimension is EST004 with the dimension the unit table gives, Mass, and its section is not used, so the step is SCH012 and gets no ASM010; with the estimates off neither is printed (S1, S2, S9); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/estimates/unit-derived-dimension.ozen | debug.definitions | new golden: heatUp written in a unit with no written dimension is EST004 with the dimension the unit table gives, Mass, and its section is not used, so the step is SCH012 and gets no ASM010; with the estimates off neither is printed (S1, S2, S9); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/estimates/unit-derived-dimension.ozen | render | new golden: heatUp written in a unit with no written dimension is EST004 with the dimension the unit table gives, Mass, and its section is not used, so the step is SCH012 and gets no ASM010; with the estimates off neither is printed (S1, S2, S9); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/levels/stops-fixed --allow internalLimit cycle.ozen | check.emit-definitions | the trait cycle Husk, Chaff is TYP044 kindCycle at the load and its walks stop, so no MAC005 typeDepth is reported and none is held at its fixed severity (no SAF002); Spelt's safety is unknown by the TYP044 (D17, S45); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/levels/stops-fixed --allow internalLimit cycle.ozen | check.emit-all | the trait cycle Husk, Chaff is TYP044 kindCycle at the load and its walks stop, so no MAC005 typeDepth is reported and none is held at its fixed severity (no SAF002); Spelt's safety is unknown by the TYP044 (D17, S45); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/levels/stops-fixed --allow internalLimit cycle.ozen | check.mask-bindings | the trait cycle Husk, Chaff is TYP044 kindCycle at the load and its walks stop, so no MAC005 typeDepth is reported and none is held at its fixed severity (no SAF002); Spelt's safety is unknown by the TYP044 (D17, S45); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/levels/stops-fixed --allow internalLimit cycle.ozen | check.mask-bindings-types | the trait cycle Husk, Chaff is TYP044 kindCycle at the load and its walks stop, so no MAC005 typeDepth is reported and none is held at its fixed severity (no SAF002); Spelt's safety is unknown by the TYP044 (D17, S45); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/levels/stops-fixed --allow internalLimit cycle.ozen | check.mask-golden-json | the trait cycle Husk, Chaff is TYP044 kindCycle at the load and its walks stop, so no MAC005 typeDepth is reported and none is held at its fixed severity (no SAF002); Spelt's safety is unknown by the TYP044 (D17, S45); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/levels/stops-fixed --allow internalLimit cycle.ozen | debug.definitions | the trait cycle Husk, Chaff is TYP044 kindCycle at the load and its walks stop, so no MAC005 typeDepth is reported and none is held at its fixed severity (no SAF002); Spelt's safety is unknown by the TYP044 (D17, S45); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/levels/stops-fixed --allow internalLimit cycle.ozen | render | the trait cycle Husk, Chaff is TYP044 kindCycle at the load and its walks stop, so no MAC005 typeDepth is reported and none is held at its fixed severity (no SAF002); Spelt's safety is unknown by the TYP044 (D17, S45); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/levels/stops-fixed --allow MAC cycle.ozen | check.emit-definitions | the trait cycle Husk, Chaff is TYP044 kindCycle at the load and its walks stop, so no MAC005 typeDepth is reported and none is held at its fixed severity (no SAF002); Spelt's safety is unknown by the TYP044 (D17, S45); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/levels/stops-fixed --allow MAC cycle.ozen | check.emit-all | the trait cycle Husk, Chaff is TYP044 kindCycle at the load and its walks stop, so no MAC005 typeDepth is reported and none is held at its fixed severity (no SAF002); Spelt's safety is unknown by the TYP044 (D17, S45); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/levels/stops-fixed --allow MAC cycle.ozen | check.mask-bindings | the trait cycle Husk, Chaff is TYP044 kindCycle at the load and its walks stop, so no MAC005 typeDepth is reported and none is held at its fixed severity (no SAF002); Spelt's safety is unknown by the TYP044 (D17, S45); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/levels/stops-fixed --allow MAC cycle.ozen | check.mask-bindings-types | the trait cycle Husk, Chaff is TYP044 kindCycle at the load and its walks stop, so no MAC005 typeDepth is reported and none is held at its fixed severity (no SAF002); Spelt's safety is unknown by the TYP044 (D17, S45); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/levels/stops-fixed --allow MAC cycle.ozen | check.mask-golden-json | the trait cycle Husk, Chaff is TYP044 kindCycle at the load and its walks stop, so no MAC005 typeDepth is reported and none is held at its fixed severity (no SAF002); Spelt's safety is unknown by the TYP044 (D17, S45); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/levels/stops-fixed --allow MAC cycle.ozen | debug.definitions | the trait cycle Husk, Chaff is TYP044 kindCycle at the load and its walks stop, so no MAC005 typeDepth is reported and none is held at its fixed severity (no SAF002); Spelt's safety is unknown by the TYP044 (D17, S45); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/levels/stops-fixed --allow MAC cycle.ozen | render | the trait cycle Husk, Chaff is TYP044 kindCycle at the load and its walks stop, so no MAC005 typeDepth is reported and none is held at its fixed severity (no SAF002); Spelt's safety is unknown by the TYP044 (D17, S45); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/modules/kind-cycle | check.emit-definitions | new golden: a cycle of traits in an imported module is TYP044 kindCycle at its first declaration, and the importing module's walk that reaches it stops with no MAC005 typeDepth (S76); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/modules/kind-cycle | check.emit-all | new golden: a cycle of traits in an imported module is TYP044 kindCycle at its first declaration, and the importing module's walk that reaches it stops with no MAC005 typeDepth (S76); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/modules/kind-cycle | check.mask-bindings | new golden: a cycle of traits in an imported module is TYP044 kindCycle at its first declaration, and the importing module's walk that reaches it stops with no MAC005 typeDepth (S76); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/modules/kind-cycle | check.mask-bindings-types | new golden: a cycle of traits in an imported module is TYP044 kindCycle at its first declaration, and the importing module's walk that reaches it stops with no MAC005 typeDepth (S76); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/modules/kind-cycle | check.mask-golden-json | new golden: a cycle of traits in an imported module is TYP044 kindCycle at its first declaration, and the importing module's walk that reaches it stops with no MAC005 typeDepth (S76); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/modules/kind-cycle | debug.definitions | new golden: a cycle of traits in an imported module is TYP044 kindCycle at its first declaration, and the importing module's walk that reaches it stops with no MAC005 typeDepth (S76); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/modules/kind-cycle | render | new golden: a cycle of traits in an imported module is TYP044 kindCycle at its first declaration, and the importing module's walk that reaches it stops with no MAC005 typeDepth (S76); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/safety/options-type-default.ozen --entry dinner --options home | check.emit-definitions | new golden: an options block that leaves out diners reads its type's default, so the defaulted diner's wheat allergy is SAF004 as in a block that writes it (S19); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/safety/options-type-default.ozen --entry dinner --options home | check.emit-all | new golden: an options block that leaves out diners reads its type's default, so the defaulted diner's wheat allergy is SAF004 as in a block that writes it (S19); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/safety/options-type-default.ozen --entry dinner --options home | check.mask-bindings | new golden: an options block that leaves out diners reads its type's default, so the defaulted diner's wheat allergy is SAF004 as in a block that writes it (S19); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/safety/options-type-default.ozen --entry dinner --options home | check.mask-bindings-types | new golden: an options block that leaves out diners reads its type's default, so the defaulted diner's wheat allergy is SAF004 as in a block that writes it (S19); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/safety/options-type-default.ozen --entry dinner --options home | check.mask-golden-json | new golden: an options block that leaves out diners reads its type's default, so the defaulted diner's wheat allergy is SAF004 as in a block that writes it (S19); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/safety/options-type-default.ozen --entry dinner --options home | render | new golden: an options block that leaves out diners reads its type's default, so the defaulted diner's wheat allergy is SAF004 as in a block that writes it (S19); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/safety/options-type-default.ozen --entry party --options home | check.emit-definitions | new golden: the diner of the options type's default counts as the menu's people, so people: 2 beside it is TYP030 peopleCount at the default, with the SAF004 (S19); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/safety/options-type-default.ozen --entry party --options home | check.emit-all | new golden: the diner of the options type's default counts as the menu's people, so people: 2 beside it is TYP030 peopleCount at the default, with the SAF004 (S19); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/safety/options-type-default.ozen --entry party --options home | check.mask-bindings | new golden: the diner of the options type's default counts as the menu's people, so people: 2 beside it is TYP030 peopleCount at the default, with the SAF004 (S19); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/safety/options-type-default.ozen --entry party --options home | check.mask-bindings-types | new golden: the diner of the options type's default counts as the menu's people, so people: 2 beside it is TYP030 peopleCount at the default, with the SAF004 (S19); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/safety/options-type-default.ozen --entry party --options home | check.mask-golden-json | new golden: the diner of the options type's default counts as the menu's people, so people: 2 beside it is TYP030 peopleCount at the default, with the SAF004 (S19); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/safety/options-type-default.ozen --entry party --options home | render | new golden: the diner of the options type's default counts as the menu's people, so people: 2 beside it is TYP030 peopleCount at the default, with the SAF004 (S19); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/builtins/ceil-arity.ozen | * | new golden: a takes of ceil with arguments too many is NAM012 arity at each, as the recipe's call is (S21, S25)
- Changed output: tests/golden/builtins/ceil-arity.ozen | check.emit-definitions | new golden: a takes of ceil with arguments too many is NAM012 arity at each, as the recipe's call is (S21, S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/ceil-arity.ozen | check.emit-all | new golden: a takes of ceil with arguments too many is NAM012 arity at each, as the recipe's call is (S21, S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/ceil-arity.ozen | check.mask-bindings | new golden: a takes of ceil with arguments too many is NAM012 arity at each, as the recipe's call is (S21, S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/ceil-arity.ozen | check.mask-bindings-types | new golden: a takes of ceil with arguments too many is NAM012 arity at each, as the recipe's call is (S21, S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/ceil-arity.ozen | check.mask-golden-json | new golden: a takes of ceil with arguments too many is NAM012 arity at each, as the recipe's call is (S21, S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/ceil-arity.ozen | render | new golden: a takes of ceil with arguments too many is NAM012 arity at each, as the recipe's call is (S21, S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/ceil-named.ozen | * | new golden: a named argument of ceil in a takes is NAM013 unknownArgument, as in the recipe's call, and no TYP001 of the takes follows (S22)
- Changed output: tests/golden/builtins/ceil-named.ozen | check.emit-definitions | new golden: a named argument of ceil in a takes is NAM013 unknownArgument, as in the recipe's call, and no TYP001 of the takes follows (S22); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/ceil-named.ozen | check.emit-all | new golden: a named argument of ceil in a takes is NAM013 unknownArgument, as in the recipe's call, and no TYP001 of the takes follows (S22); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/ceil-named.ozen | check.mask-bindings | new golden: a named argument of ceil in a takes is NAM013 unknownArgument, as in the recipe's call, and no TYP001 of the takes follows (S22); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/ceil-named.ozen | check.mask-bindings-types | new golden: a named argument of ceil in a takes is NAM013 unknownArgument, as in the recipe's call, and no TYP001 of the takes follows (S22); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/ceil-named.ozen | check.mask-golden-json | new golden: a named argument of ceil in a takes is NAM013 unknownArgument, as in the recipe's call, and no TYP001 of the takes follows (S22); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/ceil-named.ozen | render | new golden: a named argument of ceil in a takes is NAM013 unknownArgument, as in the recipe's call, and no TYP001 of the takes follows (S22); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/floor-arity.ozen | * | new golden: a takes of floor with an argument too many is NAM012 arity, as the recipe's call is (S25)
- Changed output: tests/golden/builtins/floor-arity.ozen | check.emit-definitions | new golden: a takes of floor with an argument too many is NAM012 arity, as the recipe's call is (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/floor-arity.ozen | check.emit-all | new golden: a takes of floor with an argument too many is NAM012 arity, as the recipe's call is (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/floor-arity.ozen | check.mask-bindings | new golden: a takes of floor with an argument too many is NAM012 arity, as the recipe's call is (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/floor-arity.ozen | check.mask-bindings-types | new golden: a takes of floor with an argument too many is NAM012 arity, as the recipe's call is (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/floor-arity.ozen | check.mask-golden-json | new golden: a takes of floor with an argument too many is NAM012 arity, as the recipe's call is (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/floor-arity.ozen | render | new golden: a takes of floor with an argument too many is NAM012 arity, as the recipe's call is (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/min-arity.ozen | * | new golden: a takes of min with an argument too many is NAM012 arity, as the recipe's call is (S25)
- Changed output: tests/golden/builtins/min-arity.ozen | check.emit-definitions | new golden: a takes of min with an argument too many is NAM012 arity, as the recipe's call is (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/min-arity.ozen | check.emit-all | new golden: a takes of min with an argument too many is NAM012 arity, as the recipe's call is (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/min-arity.ozen | check.mask-bindings | new golden: a takes of min with an argument too many is NAM012 arity, as the recipe's call is (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/min-arity.ozen | check.mask-bindings-types | new golden: a takes of min with an argument too many is NAM012 arity, as the recipe's call is (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/min-arity.ozen | check.mask-golden-json | new golden: a takes of min with an argument too many is NAM012 arity, as the recipe's call is (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/min-arity.ozen | render | new golden: a takes of min with an argument too many is NAM012 arity, as the recipe's call is (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/max-arity.ozen | * | new golden: takes max(wait) is NAM012 arity at the call and no TYP001, and a takes of max with an argument too many is NAM012, as the recipe's calls are (S23, S25)
- Changed output: tests/golden/builtins/max-arity.ozen | check.emit-definitions | new golden: takes max(wait) is NAM012 arity at the call and no TYP001, and a takes of max with an argument too many is NAM012, as the recipe's calls are (S23, S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/max-arity.ozen | check.emit-all | new golden: takes max(wait) is NAM012 arity at the call and no TYP001, and a takes of max with an argument too many is NAM012, as the recipe's calls are (S23, S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/max-arity.ozen | check.mask-bindings | new golden: takes max(wait) is NAM012 arity at the call and no TYP001, and a takes of max with an argument too many is NAM012, as the recipe's calls are (S23, S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/max-arity.ozen | check.mask-bindings-types | new golden: takes max(wait) is NAM012 arity at the call and no TYP001, and a takes of max with an argument too many is NAM012, as the recipe's calls are (S23, S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/max-arity.ozen | check.mask-golden-json | new golden: takes max(wait) is NAM012 arity at the call and no TYP001, and a takes of max with an argument too many is NAM012, as the recipe's calls are (S23, S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/max-arity.ozen | render | new golden: takes max(wait) is NAM012 arity at the call and no TYP001, and a takes of max with an argument too many is NAM012, as the recipe's calls are (S23, S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/len-arity.ozen | * | new golden: takes len(wait) is TYP015 type at wait, the recipe's len(2 min) diagnostic, and no TYP001; a takes of len with an argument too many is NAM012 (S24, S25)
- Changed output: tests/golden/builtins/len-arity.ozen | check.emit-definitions | new golden: takes len(wait) is TYP015 type at wait, the recipe's len(2 min) diagnostic, and no TYP001; a takes of len with an argument too many is NAM012 (S24, S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/len-arity.ozen | check.emit-all | new golden: takes len(wait) is TYP015 type at wait, the recipe's len(2 min) diagnostic, and no TYP001; a takes of len with an argument too many is NAM012 (S24, S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/len-arity.ozen | check.mask-bindings | new golden: takes len(wait) is TYP015 type at wait, the recipe's len(2 min) diagnostic, and no TYP001; a takes of len with an argument too many is NAM012 (S24, S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/len-arity.ozen | check.mask-bindings-types | new golden: takes len(wait) is TYP015 type at wait, the recipe's len(2 min) diagnostic, and no TYP001; a takes of len with an argument too many is NAM012 (S24, S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/len-arity.ozen | check.mask-golden-json | new golden: takes len(wait) is TYP015 type at wait, the recipe's len(2 min) diagnostic, and no TYP001; a takes of len with an argument too many is NAM012 (S24, S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/len-arity.ozen | render | new golden: takes len(wait) is TYP015 type at wait, the recipe's len(2 min) diagnostic, and no TYP001; a takes of len with an argument too many is NAM012 (S24, S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/volume-arity.ozen | * | new golden: a takes of volume with an argument too many is NAM012 arity, as the recipe's call is (S25)
- Changed output: tests/golden/builtins/volume-arity.ozen | check.emit-definitions | new golden: a takes of volume with an argument too many is NAM012 arity, as the recipe's call is (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/volume-arity.ozen | check.emit-all | new golden: a takes of volume with an argument too many is NAM012 arity, as the recipe's call is (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/volume-arity.ozen | check.mask-bindings | new golden: a takes of volume with an argument too many is NAM012 arity, as the recipe's call is (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/volume-arity.ozen | check.mask-bindings-types | new golden: a takes of volume with an argument too many is NAM012 arity, as the recipe's call is (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/volume-arity.ozen | check.mask-golden-json | new golden: a takes of volume with an argument too many is NAM012 arity, as the recipe's call is (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/volume-arity.ozen | render | new golden: a takes of volume with an argument too many is NAM012 arity, as the recipe's call is (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/split-arity.ozen | * | new golden: a takes of split with an argument too many is NAM012 arity and no TYP001, as the recipe's call is NAM012 (S25)
- Changed output: tests/golden/builtins/split-arity.ozen | check.emit-definitions | new golden: a takes of split with an argument too many is NAM012 arity and no TYP001, as the recipe's call is NAM012 (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/split-arity.ozen | check.emit-all | new golden: a takes of split with an argument too many is NAM012 arity and no TYP001, as the recipe's call is NAM012 (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/split-arity.ozen | check.mask-bindings | new golden: a takes of split with an argument too many is NAM012 arity and no TYP001, as the recipe's call is NAM012 (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/split-arity.ozen | check.mask-bindings-types | new golden: a takes of split with an argument too many is NAM012 arity and no TYP001, as the recipe's call is NAM012 (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/split-arity.ozen | check.mask-golden-json | new golden: a takes of split with an argument too many is NAM012 arity and no TYP001, as the recipe's call is NAM012 (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/builtins/split-arity.ozen | render | new golden: a takes of split with an argument too many is NAM012 arity and no TYP001, as the recipe's call is NAM012 (S25); the definitions also list TYP044 kindCycle (P1-4)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner --options home --allow dinersUnread | * | new golden: SAF009 is fixed with its category SAF, so --allow dinersUnread gives SAF002 fixedSeverity and the errors stay (D13)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner --options home --allow dinersUnread | check.emit-all | new golden: SAF009 is fixed with its category SAF, so --allow dinersUnread gives SAF002 fixedSeverity and the errors stay; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner --options home --allow dinersUnread | check.emit-definitions | new golden: SAF009 is fixed with its category SAF, so --allow dinersUnread gives SAF002 fixedSeverity and the errors stay; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner --options home --allow dinersUnread | check.mask-bindings | new golden: SAF009 is fixed with its category SAF, so --allow dinersUnread gives SAF002 fixedSeverity and the errors stay; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner --options home --allow dinersUnread | check.mask-bindings-types | new golden: SAF009 is fixed with its category SAF, so --allow dinersUnread gives SAF002 fixedSeverity and the errors stay; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner --options home --allow dinersUnread | check.mask-golden-json | new golden: SAF009 is fixed with its category SAF, so --allow dinersUnread gives SAF002 fixedSeverity and the errors stay; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner --options home --allow dinersUnread | render | new golden: SAF009 is fixed with its category SAF, so --allow dinersUnread gives SAF002 fixedSeverity and the errors stay; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner --options home | * | new golden: a field of an options type that holds a diner and is not diners (diner: [Diner], host: Diner?, table: Table whose seats are diners, and guests of a type that extends it) is SAF009 dinersUnread at the field, since its diners' allergies are read nowhere (D13)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner --options home | check.emit-all | new golden: a field of an options type that holds a diner and is not diners (diner: [Diner], host: Diner?, table: Table whose seats are diners, and guests of a type that extends it) is SAF009 dinersUnread at the field, since its diners' allergies are read nowhere; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner --options home | check.emit-definitions | new golden: a field of an options type that holds a diner and is not diners (diner: [Diner], host: Diner?, table: Table whose seats are diners, and guests of a type that extends it) is SAF009 dinersUnread at the field, since its diners' allergies are read nowhere; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner --options home | check.mask-bindings | new golden: a field of an options type that holds a diner and is not diners (diner: [Diner], host: Diner?, table: Table whose seats are diners, and guests of a type that extends it) is SAF009 dinersUnread at the field, since its diners' allergies are read nowhere; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner --options home | check.mask-bindings-types | new golden: a field of an options type that holds a diner and is not diners (diner: [Diner], host: Diner?, table: Table whose seats are diners, and guests of a type that extends it) is SAF009 dinersUnread at the field, since its diners' allergies are read nowhere; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner --options home | check.mask-golden-json | new golden: a field of an options type that holds a diner and is not diners (diner: [Diner], host: Diner?, table: Table whose seats are diners, and guests of a type that extends it) is SAF009 dinersUnread at the field, since its diners' allergies are read nowhere; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner --options home | render | new golden: a field of an options type that holds a diner and is not diners (diner: [Diner], host: Diner?, table: Table whose seats are diners, and guests of a type that extends it) is SAF009 dinersUnread at the field, since its diners' allergies are read nowhere; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner | * | new golden: SAF009 dinersUnread is a definition error, so it is reported with no options block selected too (D13)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner | check.emit-all | new golden: SAF009 dinersUnread is a definition error, so it is reported with no options block selected too; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner | check.emit-definitions | new golden: SAF009 dinersUnread is a definition error, so it is reported with no options block selected too; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner | check.mask-bindings | new golden: SAF009 dinersUnread is a definition error, so it is reported with no options block selected too; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner | check.mask-bindings-types | new golden: SAF009 dinersUnread is a definition error, so it is reported with no options block selected too; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner | check.mask-golden-json | new golden: SAF009 dinersUnread is a definition error, so it is reported with no options block selected too; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner | render | new golden: SAF009 dinersUnread is a definition error, so it is reported with no options block selected too; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/safety/options-type-other-fields.ozen --entry dinner --options home | * | new golden: an options type that redeclares diners with a default, beside fields that hold no diner, gives no SAF009, and its defaulted diner's wheat is SAF004, as P1-3 reads the type's default (D13)
- Changed output: tests/golden/safety/options-type-other-fields.ozen --entry dinner --options home | check.emit-all | new golden: an options type that redeclares diners with a default, beside fields that hold no diner, gives no SAF009, and its defaulted diner's wheat is SAF004, as P1-3 reads the type's default; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/safety/options-type-other-fields.ozen --entry dinner --options home | check.emit-definitions | new golden: an options type that redeclares diners with a default, beside fields that hold no diner, gives no SAF009, and its defaulted diner's wheat is SAF004, as P1-3 reads the type's default; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/safety/options-type-other-fields.ozen --entry dinner --options home | check.mask-bindings | new golden: an options type that redeclares diners with a default, beside fields that hold no diner, gives no SAF009, and its defaulted diner's wheat is SAF004, as P1-3 reads the type's default; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/safety/options-type-other-fields.ozen --entry dinner --options home | check.mask-bindings-types | new golden: an options type that redeclares diners with a default, beside fields that hold no diner, gives no SAF009, and its defaulted diner's wheat is SAF004, as P1-3 reads the type's default; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/safety/options-type-other-fields.ozen --entry dinner --options home | check.mask-golden-json | new golden: an options type that redeclares diners with a default, beside fields that hold no diner, gives no SAF009, and its defaulted diner's wheat is SAF004, as P1-3 reads the type's default; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/safety/options-type-other-fields.ozen --entry dinner --options home | render | new golden: an options type that redeclares diners with a default, beside fields that hold no diner, gives no SAF009, and its defaulted diner's wheat is SAF004, as P1-3 reads the type's default; the definitions also list SAF009 dinersUnread (D13)
- Changed output: tests/golden/limits/internal-people-over.ozen --entry dinner --kitchen home | * | new golden: a menu of 10,000 people is past the row people, MAC005 internalLimit ["people", "9999"], and its number of people is unknown, so no plate is counted and no KIT003 follows (D9, S29)
- Changed output: tests/golden/limits/internal-people-over.ozen --entry dinner --kitchen home | check.emit-definitions | new golden: a menu of 10,000 people is past the row people, MAC005 internalLimit ["people", "9999"], and its number of people is unknown, so no plate is counted and no KIT003 follows (D9, S29); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/limits/internal-people-over.ozen --entry dinner --kitchen home | check.emit-all | new golden: a menu of 10,000 people is past the row people, MAC005 internalLimit ["people", "9999"], and its number of people is unknown, so no plate is counted and no KIT003 follows (D9, S29); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/limits/internal-people-over.ozen --entry dinner --kitchen home | check.mask-bindings | new golden: a menu of 10,000 people is past the row people, MAC005 internalLimit ["people", "9999"], and its number of people is unknown, so no plate is counted and no KIT003 follows (D9, S29); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/limits/internal-people-over.ozen --entry dinner --kitchen home | check.mask-bindings-types | new golden: a menu of 10,000 people is past the row people, MAC005 internalLimit ["people", "9999"], and its number of people is unknown, so no plate is counted and no KIT003 follows (D9, S29); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/limits/internal-people-over.ozen --entry dinner --kitchen home | check.mask-golden-json | new golden: a menu of 10,000 people is past the row people, MAC005 internalLimit ["people", "9999"], and its number of people is unknown, so no plate is counted and no KIT003 follows (D9, S29); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/limits/internal-people-over.ozen --entry dinner --kitchen home | render | new golden: a menu of 10,000 people is past the row people, MAC005 internalLimit ["people", "9999"], and its number of people is unknown, so no plate is counted and no KIT003 follows (D9, S29); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/people/choose-people-over.ozen --entry dinner | * | new golden: a choice in a menu of 10,000 people gets the row's MAC005 and is not split, with no ASM001 evenChoice, where it split for 10,000 (D9, S30)
- Changed output: tests/golden/people/choose-people-over.ozen --entry dinner | check.emit-definitions | new golden: a choice in a menu of 10,000 people gets the row's MAC005 and is not split, with no ASM001 evenChoice, where it split for 10,000 (D9, S30); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/people/choose-people-over.ozen --entry dinner | check.emit-all | new golden: a choice in a menu of 10,000 people gets the row's MAC005 and is not split, with no ASM001 evenChoice, where it split for 10,000 (D9, S30); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/people/choose-people-over.ozen --entry dinner | check.mask-bindings | new golden: a choice in a menu of 10,000 people gets the row's MAC005 and is not split, with no ASM001 evenChoice, where it split for 10,000 (D9, S30); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/people/choose-people-over.ozen --entry dinner | check.mask-bindings-types | new golden: a choice in a menu of 10,000 people gets the row's MAC005 and is not split, with no ASM001 evenChoice, where it split for 10,000 (D9, S30); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/people/choose-people-over.ozen --entry dinner | check.mask-golden-json | new golden: a choice in a menu of 10,000 people gets the row's MAC005 and is not split, with no ASM001 evenChoice, where it split for 10,000 (D9, S30); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/people/choose-people-over.ozen --entry dinner | render | new golden: a choice in a menu of 10,000 people gets the row's MAC005 and is not split, with no ASM001 evenChoice, where it split for 10,000 (D9, S30); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/people/make-people-over.ozen --entry dinner | * | new golden: a make in a menu of 10,000 people gets the row's MAC005 and no servings from people, so its amounts are the recipe's default 2 servings, where they were 10,000 (D9, S73)
- Changed output: tests/golden/people/make-people-over.ozen --entry dinner | check.emit-definitions | new golden: a make in a menu of 10,000 people gets the row's MAC005 and no servings from people, so its amounts are the recipe's default 2 servings, where they were 10,000 (D9, S73); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/people/make-people-over.ozen --entry dinner | check.emit-all | new golden: a make in a menu of 10,000 people gets the row's MAC005 and no servings from people, so its amounts are the recipe's default 2 servings, where they were 10,000 (D9, S73); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/people/make-people-over.ozen --entry dinner | check.mask-bindings | new golden: a make in a menu of 10,000 people gets the row's MAC005 and no servings from people, so its amounts are the recipe's default 2 servings, where they were 10,000 (D9, S73); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/people/make-people-over.ozen --entry dinner | check.mask-bindings-types | new golden: a make in a menu of 10,000 people gets the row's MAC005 and no servings from people, so its amounts are the recipe's default 2 servings, where they were 10,000 (D9, S73); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/people/make-people-over.ozen --entry dinner | check.mask-golden-json | new golden: a make in a menu of 10,000 people gets the row's MAC005 and no servings from people, so its amounts are the recipe's default 2 servings, where they were 10,000 (D9, S73); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/people/make-people-over.ozen --entry dinner | render | new golden: a make in a menu of 10,000 people gets the row's MAC005 and no servings from people, so its amounts are the recipe's default 2 servings, where they were 10,000 (D9, S73); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/people/cli-servings-over.ozen -s 10000 --entry dinner --kitchen home | * | new golden: -s 10000 on a menu that writes no people is the options' servings past the row people, MAC005, and no plate is counted (D9, S73)
- Changed output: tests/golden/people/cli-servings-over.ozen -s 10000 --entry dinner --kitchen home | check.emit-definitions | new golden: -s 10000 on a menu that writes no people is the options' servings past the row people, MAC005, and no plate is counted (D9, S73); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/people/cli-servings-over.ozen -s 10000 --entry dinner --kitchen home | check.emit-all | new golden: -s 10000 on a menu that writes no people is the options' servings past the row people, MAC005, and no plate is counted (D9, S73); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/people/cli-servings-over.ozen -s 10000 --entry dinner --kitchen home | check.mask-bindings | new golden: -s 10000 on a menu that writes no people is the options' servings past the row people, MAC005, and no plate is counted (D9, S73); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/people/cli-servings-over.ozen -s 10000 --entry dinner --kitchen home | check.mask-bindings-types | new golden: -s 10000 on a menu that writes no people is the options' servings past the row people, MAC005, and no plate is counted (D9, S73); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/people/cli-servings-over.ozen -s 10000 --entry dinner --kitchen home | check.mask-golden-json | new golden: -s 10000 on a menu that writes no people is the options' servings past the row people, MAC005, and no plate is counted (D9, S73); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/people/cli-servings-over.ozen -s 10000 --entry dinner --kitchen home | render | new golden: -s 10000 on a menu that writes no people is the options' servings past the row people, MAC005, and no plate is counted (D9, S73); the definitions also list TYP044 kindCycle (D17)
- Changed output: tests/golden/limits/internal-kitchenUnits-over.ozen --entry salad --kitchen home | * | new golden: a board of count: 100 is past the row kitchenUnits, MAC005 internalLimit ["kitchenUnits", "99"], and the entry gives no unit, so the trim is KIT002 requiresUnmet and its step has no board, where the schedule cut the entry at 99 boards in silence (D15, S33)
- Changed output: tests/golden/limits/internal-kitchenUnits-over.ozen --entry salad --kitchen home | check.emit-definitions | new golden: a board of count: 100 is past the row kitchenUnits, MAC005 internalLimit ["kitchenUnits", "99"], and the entry gives no unit, so the trim is KIT002 requiresUnmet and its step has no board, where the schedule cut the entry at 99 boards in silence (D15, S33); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/limits/internal-kitchenUnits-over.ozen --entry salad --kitchen home | check.emit-all | new golden: a board of count: 100 is past the row kitchenUnits, MAC005 internalLimit ["kitchenUnits", "99"], and the entry gives no unit, so the trim is KIT002 requiresUnmet and its step has no board, where the schedule cut the entry at 99 boards in silence (D15, S33); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/limits/internal-kitchenUnits-over.ozen --entry salad --kitchen home | check.mask-bindings | new golden: a board of count: 100 is past the row kitchenUnits, MAC005 internalLimit ["kitchenUnits", "99"], and the entry gives no unit, so the trim is KIT002 requiresUnmet and its step has no board, where the schedule cut the entry at 99 boards in silence (D15, S33); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/limits/internal-kitchenUnits-over.ozen --entry salad --kitchen home | check.mask-bindings-types | new golden: a board of count: 100 is past the row kitchenUnits, MAC005 internalLimit ["kitchenUnits", "99"], and the entry gives no unit, so the trim is KIT002 requiresUnmet and its step has no board, where the schedule cut the entry at 99 boards in silence (D15, S33); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/limits/internal-kitchenUnits-over.ozen --entry salad --kitchen home | check.mask-golden-json | new golden: a board of count: 100 is past the row kitchenUnits, MAC005 internalLimit ["kitchenUnits", "99"], and the entry gives no unit, so the trim is KIT002 requiresUnmet and its step has no board, where the schedule cut the entry at 99 boards in silence (D15, S33); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/limits/internal-kitchenUnits-over.ozen --entry salad --kitchen home | render | new golden: a board of count: 100 is past the row kitchenUnits, MAC005 internalLimit ["kitchenUnits", "99"], and the entry gives no unit, so the trim is KIT002 requiresUnmet and its step has no board, where the schedule cut the entry at 99 boards in silence (D15, S33); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/limits/internal-cooks-over.ozen --entry salad --kitchen home --options today | * | new golden: cooks: 100 is past the row cooks, MAC005 internalLimit ["cooks", "99"], and the schedule has the default 1 cook, where it had 100 (D15, S36)
- Changed output: tests/golden/limits/internal-cooks-over.ozen --entry salad --kitchen home --options today | check.emit-definitions | new golden: cooks: 100 is past the row cooks, MAC005 internalLimit ["cooks", "99"], and the schedule has the default 1 cook, where it had 100 (D15, S36); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/limits/internal-cooks-over.ozen --entry salad --kitchen home --options today | check.emit-all | new golden: cooks: 100 is past the row cooks, MAC005 internalLimit ["cooks", "99"], and the schedule has the default 1 cook, where it had 100 (D15, S36); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/limits/internal-cooks-over.ozen --entry salad --kitchen home --options today | check.mask-bindings | new golden: cooks: 100 is past the row cooks, MAC005 internalLimit ["cooks", "99"], and the schedule has the default 1 cook, where it had 100 (D15, S36); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/limits/internal-cooks-over.ozen --entry salad --kitchen home --options today | check.mask-bindings-types | new golden: cooks: 100 is past the row cooks, MAC005 internalLimit ["cooks", "99"], and the schedule has the default 1 cook, where it had 100 (D15, S36); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/limits/internal-cooks-over.ozen --entry salad --kitchen home --options today | check.mask-golden-json | new golden: cooks: 100 is past the row cooks, MAC005 internalLimit ["cooks", "99"], and the schedule has the default 1 cook, where it had 100 (D15, S36); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/limits/internal-cooks-over.ozen --entry salad --kitchen home --options today | render | new golden: cooks: 100 is past the row cooks, MAC005 internalLimit ["cooks", "99"], and the schedule has the default 1 cook, where it had 100 (D15, S36); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/limits/internal-tableware-over.ozen --entry dinner --kitchen home | * | new golden: a tableware entry of 10,000 plates is past the row tableware, MAC005 internalLimit ["tableware", "9999"], and gives no plate, so the plates are KIT003 vesselShortage with 0 (D15, S74)
- Changed output: tests/golden/limits/internal-tableware-over.ozen --entry dinner --kitchen home | check.emit-definitions | new golden: a tableware entry of 10,000 plates is past the row tableware, MAC005 internalLimit ["tableware", "9999"], and gives no plate, so the plates are KIT003 vesselShortage with 0 (D15, S74); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/limits/internal-tableware-over.ozen --entry dinner --kitchen home | check.emit-all | new golden: a tableware entry of 10,000 plates is past the row tableware, MAC005 internalLimit ["tableware", "9999"], and gives no plate, so the plates are KIT003 vesselShortage with 0 (D15, S74); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/limits/internal-tableware-over.ozen --entry dinner --kitchen home | check.mask-bindings | new golden: a tableware entry of 10,000 plates is past the row tableware, MAC005 internalLimit ["tableware", "9999"], and gives no plate, so the plates are KIT003 vesselShortage with 0 (D15, S74); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/limits/internal-tableware-over.ozen --entry dinner --kitchen home | check.mask-bindings-types | new golden: a tableware entry of 10,000 plates is past the row tableware, MAC005 internalLimit ["tableware", "9999"], and gives no plate, so the plates are KIT003 vesselShortage with 0 (D15, S74); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/limits/internal-tableware-over.ozen --entry dinner --kitchen home | check.mask-golden-json | new golden: a tableware entry of 10,000 plates is past the row tableware, MAC005 internalLimit ["tableware", "9999"], and gives no plate, so the plates are KIT003 vesselShortage with 0 (D15, S74); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/limits/internal-tableware-over.ozen --entry dinner --kitchen home | render | new golden: a tableware entry of 10,000 plates is past the row tableware, MAC005 internalLimit ["tableware", "9999"], and gives no plate, so the plates are KIT003 vesselShortage with 0 (D15, S74); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/limits/internal-tableware-exact.ozen --entry dinner --kitchen home | * | the pin of 9,999 plates: its schedule's resources hold the tableware entry's 9,999 plates, the count its plates read through the row tableware, where the schedule cut every entry at 99 units in silence; its diagnostics are the range start's (D15, S74)
- Changed output: tests/golden/limits/internal-tableware-exact.ozen --entry dinner --kitchen home | check.emit-all | the pin of 9,999 plates: its schedule's resources hold the tableware entry's 9,999 plates, the count its plates read through the row tableware, where the schedule cut every entry at 99 units in silence; its diagnostics are the range start's (D15, S74); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/limits/internal-tableware-exact.ozen --entry dinner --kitchen home | check.mask-bindings | the pin of 9,999 plates: its schedule's resources hold the tableware entry's 9,999 plates, the count its plates read through the row tableware, where the schedule cut every entry at 99 units in silence; its diagnostics are the range start's (D15, S74); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/limits/internal-tableware-exact.ozen --entry dinner --kitchen home | check.mask-bindings-types | the pin of 9,999 plates: its schedule's resources hold the tableware entry's 9,999 plates, the count its plates read through the row tableware, where the schedule cut every entry at 99 units in silence; its diagnostics are the range start's (D15, S74); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/limits/internal-tableware-exact.ozen --entry dinner --kitchen home | check.mask-golden-json | the pin of 9,999 plates: its schedule's resources hold the tableware entry's 9,999 plates, the count its plates read through the row tableware, where the schedule cut every entry at 99 units in silence; its diagnostics are the range start's (D15, S74); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/limits/internal-tableware-exact.ozen --entry dinner --kitchen home | render | the pin of 9,999 plates: its schedule's resources hold the tableware entry's 9,999 plates, the count its plates read through the row tableware, where the schedule cut every entry at 99 units in silence; its diagnostics are the range start's (D15, S74); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-huge.ozen --entry salad --kitchen home | * | new golden: a board of count: 4294967297 is MAC005 internalLimit ["kitchenUnits", "99"], not one board cast to 32 bits, so the trim is KIT002 requiresUnmet (D15, S34)
- Changed output: tests/golden/kitchen/count-huge.ozen --entry salad --kitchen home | check.emit-definitions | new golden: a board of count: 4294967297 is MAC005 internalLimit ["kitchenUnits", "99"], not one board cast to 32 bits, so the trim is KIT002 requiresUnmet (D15, S34); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-huge.ozen --entry salad --kitchen home | check.emit-all | new golden: a board of count: 4294967297 is MAC005 internalLimit ["kitchenUnits", "99"], not one board cast to 32 bits, so the trim is KIT002 requiresUnmet (D15, S34); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-huge.ozen --entry salad --kitchen home | check.mask-bindings | new golden: a board of count: 4294967297 is MAC005 internalLimit ["kitchenUnits", "99"], not one board cast to 32 bits, so the trim is KIT002 requiresUnmet (D15, S34); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-huge.ozen --entry salad --kitchen home | check.mask-bindings-types | new golden: a board of count: 4294967297 is MAC005 internalLimit ["kitchenUnits", "99"], not one board cast to 32 bits, so the trim is KIT002 requiresUnmet (D15, S34); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-huge.ozen --entry salad --kitchen home | check.mask-golden-json | new golden: a board of count: 4294967297 is MAC005 internalLimit ["kitchenUnits", "99"], not one board cast to 32 bits, so the trim is KIT002 requiresUnmet (D15, S34); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-huge.ozen --entry salad --kitchen home | render | new golden: a board of count: 4294967297 is MAC005 internalLimit ["kitchenUnits", "99"], not one board cast to 32 bits, so the trim is KIT002 requiresUnmet (D15, S34); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-burners.ozen --entry soup --kitchen big | * | new golden: a stove of count: 50 and burners: 2 gives 100 units, past the row kitchenUnits, MAC005, and no unit, so the heating is KIT002 requiresUnmet, where it gave 99 units in silence (D15, S35)
- Changed output: tests/golden/kitchen/count-burners.ozen --entry soup --kitchen big | check.emit-definitions | new golden: a stove of count: 50 and burners: 2 gives 100 units, past the row kitchenUnits, MAC005, and no unit, so the heating is KIT002 requiresUnmet, where it gave 99 units in silence (D15, S35); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-burners.ozen --entry soup --kitchen big | check.emit-all | new golden: a stove of count: 50 and burners: 2 gives 100 units, past the row kitchenUnits, MAC005, and no unit, so the heating is KIT002 requiresUnmet, where it gave 99 units in silence (D15, S35); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-burners.ozen --entry soup --kitchen big | check.mask-bindings | new golden: a stove of count: 50 and burners: 2 gives 100 units, past the row kitchenUnits, MAC005, and no unit, so the heating is KIT002 requiresUnmet, where it gave 99 units in silence (D15, S35); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-burners.ozen --entry soup --kitchen big | check.mask-bindings-types | new golden: a stove of count: 50 and burners: 2 gives 100 units, past the row kitchenUnits, MAC005, and no unit, so the heating is KIT002 requiresUnmet, where it gave 99 units in silence (D15, S35); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-burners.ozen --entry soup --kitchen big | check.mask-golden-json | new golden: a stove of count: 50 and burners: 2 gives 100 units, past the row kitchenUnits, MAC005, and no unit, so the heating is KIT002 requiresUnmet, where it gave 99 units in silence (D15, S35); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-burners.ozen --entry soup --kitchen big | render | new golden: a stove of count: 50 and burners: 2 gives 100 units, past the row kitchenUnits, MAC005, and no unit, so the heating is KIT002 requiresUnmet, where it gave 99 units in silence (D15, S35); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/cooks-huge.ozen --entry salad --kitchen home --options today | * | new golden: cooks: 4294967297 is MAC005 internalLimit ["cooks", "99"], not one cook cast to 32 bits (D15, S36)
- Changed output: tests/golden/kitchen/cooks-huge.ozen --entry salad --kitchen home --options today | check.emit-definitions | new golden: cooks: 4294967297 is MAC005 internalLimit ["cooks", "99"], not one cook cast to 32 bits (D15, S36); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/cooks-huge.ozen --entry salad --kitchen home --options today | check.emit-all | new golden: cooks: 4294967297 is MAC005 internalLimit ["cooks", "99"], not one cook cast to 32 bits (D15, S36); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/cooks-huge.ozen --entry salad --kitchen home --options today | check.mask-bindings | new golden: cooks: 4294967297 is MAC005 internalLimit ["cooks", "99"], not one cook cast to 32 bits (D15, S36); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/cooks-huge.ozen --entry salad --kitchen home --options today | check.mask-bindings-types | new golden: cooks: 4294967297 is MAC005 internalLimit ["cooks", "99"], not one cook cast to 32 bits (D15, S36); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/cooks-huge.ozen --entry salad --kitchen home --options today | check.mask-golden-json | new golden: cooks: 4294967297 is MAC005 internalLimit ["cooks", "99"], not one cook cast to 32 bits (D15, S36); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/cooks-huge.ozen --entry salad --kitchen home --options today | render | new golden: cooks: 4294967297 is MAC005 internalLimit ["cooks", "99"], not one cook cast to 32 bits (D15, S36); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/cli-cooks-over.ozen --cooks 100 --entry salad --kitchen home | * | new golden: --cooks 100 is MAC005 internalLimit ["cooks", "99"], and the schedule has 1 cook, where it had 100 (D15, S36)
- Changed output: tests/golden/kitchen/cli-cooks-over.ozen --cooks 100 --entry salad --kitchen home | check.emit-definitions | new golden: --cooks 100 is MAC005 internalLimit ["cooks", "99"], and the schedule has 1 cook, where it had 100 (D15, S36); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/cli-cooks-over.ozen --cooks 100 --entry salad --kitchen home | check.emit-all | new golden: --cooks 100 is MAC005 internalLimit ["cooks", "99"], and the schedule has 1 cook, where it had 100 (D15, S36); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/cli-cooks-over.ozen --cooks 100 --entry salad --kitchen home | check.mask-bindings | new golden: --cooks 100 is MAC005 internalLimit ["cooks", "99"], and the schedule has 1 cook, where it had 100 (D15, S36); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/cli-cooks-over.ozen --cooks 100 --entry salad --kitchen home | check.mask-bindings-types | new golden: --cooks 100 is MAC005 internalLimit ["cooks", "99"], and the schedule has 1 cook, where it had 100 (D15, S36); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/cli-cooks-over.ozen --cooks 100 --entry salad --kitchen home | check.mask-golden-json | new golden: --cooks 100 is MAC005 internalLimit ["cooks", "99"], and the schedule has 1 cook, where it had 100 (D15, S36); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/cli-cooks-over.ozen --cooks 100 --entry salad --kitchen home | render | new golden: --cooks 100 is MAC005 internalLimit ["cooks", "99"], and the schedule has 1 cook, where it had 100 (D15, S36); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --entry dinner --kitchen home --options today | * | new golden: count: 1.5, burners: 1.5, cooks: 2.5 and people: 2.5 are each TYP045 wholeCount at the value and are not read, so the board gives no unit (KIT002 requiresUnmet), no plate is counted and the schedule has 1 cook (D16, S37)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --entry dinner --kitchen home --options today | check.emit-definitions | new golden: count: 1.5, burners: 1.5, cooks: 2.5 and people: 2.5 are each TYP045 wholeCount at the value and are not read, so the board gives no unit (KIT002 requiresUnmet), no plate is counted and the schedule has 1 cook (D16, S37); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --entry dinner --kitchen home --options today | check.emit-all | new golden: count: 1.5, burners: 1.5, cooks: 2.5 and people: 2.5 are each TYP045 wholeCount at the value and are not read, so the board gives no unit (KIT002 requiresUnmet), no plate is counted and the schedule has 1 cook (D16, S37); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --entry dinner --kitchen home --options today | check.mask-bindings | new golden: count: 1.5, burners: 1.5, cooks: 2.5 and people: 2.5 are each TYP045 wholeCount at the value and are not read, so the board gives no unit (KIT002 requiresUnmet), no plate is counted and the schedule has 1 cook (D16, S37); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --entry dinner --kitchen home --options today | check.mask-bindings-types | new golden: count: 1.5, burners: 1.5, cooks: 2.5 and people: 2.5 are each TYP045 wholeCount at the value and are not read, so the board gives no unit (KIT002 requiresUnmet), no plate is counted and the schedule has 1 cook (D16, S37); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --entry dinner --kitchen home --options today | check.mask-golden-json | new golden: count: 1.5, burners: 1.5, cooks: 2.5 and people: 2.5 are each TYP045 wholeCount at the value and are not read, so the board gives no unit (KIT002 requiresUnmet), no plate is counted and the schedule has 1 cook (D16, S37); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --entry dinner --kitchen home --options today | render | new golden: count: 1.5, burners: 1.5, cooks: 2.5 and people: 2.5 are each TYP045 wholeCount at the value and are not read, so the board gives no unit (KIT002 requiresUnmet), no plate is counted and the schedule has 1 cook (D16, S37); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --cooks 2.5 --entry dinner --kitchen home | * | new golden: --cooks 2.5 is TYP045 wholeCount at the flag's value, beside the kitchen's and the menu's (D16, S37)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --cooks 2.5 --entry dinner --kitchen home | check.emit-definitions | new golden: --cooks 2.5 is TYP045 wholeCount at the flag's value, beside the kitchen's and the menu's (D16, S37); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --cooks 2.5 --entry dinner --kitchen home | check.emit-all | new golden: --cooks 2.5 is TYP045 wholeCount at the flag's value, beside the kitchen's and the menu's (D16, S37); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --cooks 2.5 --entry dinner --kitchen home | check.mask-bindings | new golden: --cooks 2.5 is TYP045 wholeCount at the flag's value, beside the kitchen's and the menu's (D16, S37); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --cooks 2.5 --entry dinner --kitchen home | check.mask-bindings-types | new golden: --cooks 2.5 is TYP045 wholeCount at the flag's value, beside the kitchen's and the menu's (D16, S37); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --cooks 2.5 --entry dinner --kitchen home | check.mask-golden-json | new golden: --cooks 2.5 is TYP045 wholeCount at the flag's value, beside the kitchen's and the menu's (D16, S37); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --cooks 2.5 --entry dinner --kitchen home | render | new golden: --cooks 2.5 is TYP045 wholeCount at the flag's value, beside the kitchen's and the menu's (D16, S37); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --entry dinner --kitchen home --options typed | * | new golden: an options type's default cooks: Count = 2.5, read by a block that does not write cooks, is TYP045 wholeCount at the default (D13, D16, S37)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --entry dinner --kitchen home --options typed | check.emit-definitions | new golden: an options type's default cooks: Count = 2.5, read by a block that does not write cooks, is TYP045 wholeCount at the default (D13, D16, S37); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --entry dinner --kitchen home --options typed | check.emit-all | new golden: an options type's default cooks: Count = 2.5, read by a block that does not write cooks, is TYP045 wholeCount at the default (D13, D16, S37); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --entry dinner --kitchen home --options typed | check.mask-bindings | new golden: an options type's default cooks: Count = 2.5, read by a block that does not write cooks, is TYP045 wholeCount at the default (D13, D16, S37); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --entry dinner --kitchen home --options typed | check.mask-bindings-types | new golden: an options type's default cooks: Count = 2.5, read by a block that does not write cooks, is TYP045 wholeCount at the default (D13, D16, S37); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --entry dinner --kitchen home --options typed | check.mask-golden-json | new golden: an options type's default cooks: Count = 2.5, read by a block that does not write cooks, is TYP045 wholeCount at the default (D13, D16, S37); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --entry dinner --kitchen home --options typed | render | new golden: an options type's default cooks: Count = 2.5, read by a block that does not write cooks, is TYP045 wholeCount at the default (D13, D16, S37); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/config/options-bad-value.ozen --options today | * | cooks: 5 min, which is TYP001 dimension, is not read as a count of cooks, so the schedule has the default 1 cook, where it had 300 (D15)
- Changed output: tests/golden/config/options-bad-value.ozen --options today | check.emit-all | cooks: 5 min, which is TYP001 dimension, is not read as a count of cooks, so the schedule has the default 1 cook, where it had 300 (D15); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/config/options-bad-value.ozen --options today | check.mask-bindings | cooks: 5 min, which is TYP001 dimension, is not read as a count of cooks, so the schedule has the default 1 cook, where it had 300 (D15); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/config/options-bad-value.ozen --options today | check.mask-bindings-types | cooks: 5 min, which is TYP001 dimension, is not read as a count of cooks, so the schedule has the default 1 cook, where it had 300 (D15); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/config/options-bad-value.ozen --options today | check.mask-golden-json | cooks: 5 min, which is TYP001 dimension, is not read as a count of cooks, so the schedule has the default 1 cook, where it had 300 (D15); the definitions also list TYP045 wholeCount (D16)
- Changed output: tests/golden/names/long-implicit-type.ozen | * | new golden: an implicit ingredient of 300 letters gets its type by the name's capital, as one of 250 letters does, where the range start gave it no food (D14, S39)
- Changed output: tests/golden/names/long-implicit-type.ozen | check.emit-all | new golden: an implicit ingredient of 300 letters gets its type by the name's capital, as one of 250 letters does, where the range start gave it no food (D14, S39)
- Changed output: tests/golden/names/long-implicit-type.ozen | check.mask-bindings | new golden: an implicit ingredient of 300 letters gets its type by the name's capital, as one of 250 letters does, where the range start gave it no food (D14, S39)
- Changed output: tests/golden/names/long-implicit-type.ozen | check.mask-bindings-types | new golden: an implicit ingredient of 300 letters gets its type by the name's capital, as one of 250 letters does, where the range start gave it no food (D14, S39)
- Changed output: tests/golden/names/long-implicit-type.ozen | check.mask-golden-json | new golden: an implicit ingredient of 300 letters gets its type by the name's capital, as one of 250 letters does, where the range start gave it no food (D14, S39)
- Changed output: tests/golden/names/long-implicit-type.ozen | render | new golden: an implicit ingredient of 300 letters gets its type by the name's capital, as one of 250 letters does, where the range start gave it no food (D14, S39)
- Changed output: tests/golden/names/long-member --entry dinner | * | new golden: a make of module.recipe whose two names hold 140 letters is made as a short one is, where the range start dropped it in silence (D14, S40)
- Changed output: tests/golden/names/long-member --entry dinner | check.emit-all | new golden: a make of module.recipe whose two names hold 140 letters is made as a short one is, where the range start dropped it in silence (D14, S40)
- Changed output: tests/golden/names/long-member --entry dinner | check.mask-bindings | new golden: a make of module.recipe whose two names hold 140 letters is made as a short one is, where the range start dropped it in silence (D14, S40)
- Changed output: tests/golden/names/long-member --entry dinner | check.mask-bindings-types | new golden: a make of module.recipe whose two names hold 140 letters is made as a short one is, where the range start dropped it in silence (D14, S40)
- Changed output: tests/golden/names/long-member --entry dinner | check.mask-golden-json | new golden: a make of module.recipe whose two names hold 140 letters is made as a short one is, where the range start dropped it in silence (D14, S40)
- Changed output: tests/golden/names/long-member --entry dinner | render | new golden: a make of module.recipe whose two names hold 140 letters is made as a short one is, where the range start dropped it in silence (D14, S40)
- Changed output: tests/golden/names/long-field.ozen --entry main --kitchen home | * | new golden: a kitchen field of 64 letters is read by a requirement (KIT002 requiresUnmet) and by a recipe (TYP001 dimension) as one of 63 letters is, where the range start skipped it in silence (D14, S75)
- Changed output: tests/golden/names/long-field.ozen --entry main --kitchen home | check.emit-definitions | new golden: a kitchen field of 64 letters is read by a requirement (KIT002 requiresUnmet) and by a recipe (TYP001 dimension) as one of 63 letters is, where the range start skipped it in silence (D14, S75)
- Changed output: tests/golden/names/long-field.ozen --entry main --kitchen home | check.emit-all | new golden: a kitchen field of 64 letters is read by a requirement (KIT002 requiresUnmet) and by a recipe (TYP001 dimension) as one of 63 letters is, where the range start skipped it in silence (D14, S75)
- Changed output: tests/golden/names/long-field.ozen --entry main --kitchen home | check.mask-bindings | new golden: a kitchen field of 64 letters is read by a requirement (KIT002 requiresUnmet) and by a recipe (TYP001 dimension) as one of 63 letters is, where the range start skipped it in silence (D14, S75)
- Changed output: tests/golden/names/long-field.ozen --entry main --kitchen home | check.mask-bindings-types | new golden: a kitchen field of 64 letters is read by a requirement (KIT002 requiresUnmet) and by a recipe (TYP001 dimension) as one of 63 letters is, where the range start skipped it in silence (D14, S75)
- Changed output: tests/golden/names/long-field.ozen --entry main --kitchen home | check.mask-golden-json | new golden: a kitchen field of 64 letters is read by a requirement (KIT002 requiresUnmet) and by a recipe (TYP001 dimension) as one of 63 letters is, where the range start skipped it in silence (D14, S75)
- Changed output: tests/golden/names/long-field.ozen --entry main --kitchen home | render | new golden: a kitchen field of 64 letters is read by a requirement (KIT002 requiresUnmet) and by a recipe (TYP001 dimension) as one of 63 letters is, where the range start skipped it in silence (D14, S75)
- Changed output: tests/golden/names/ten-outputs.ozen | * | new golden: an action of ten outputs gives them the references .1 to .10, as one of nine gives .1 to .9, where the range start kept nine outputs and refused the tuple of ten with TYP015 (D14, S75)
- Changed output: tests/golden/names/ten-outputs.ozen | check.emit-definitions | new golden: an action of ten outputs gives them the references .1 to .10, as one of nine gives .1 to .9, where the range start kept nine outputs and refused the tuple of ten with TYP015 (D14, S75)
- Changed output: tests/golden/names/ten-outputs.ozen | check.emit-all | new golden: an action of ten outputs gives them the references .1 to .10, as one of nine gives .1 to .9, where the range start kept nine outputs and refused the tuple of ten with TYP015 (D14, S75)
- Changed output: tests/golden/names/ten-outputs.ozen | check.mask-bindings | new golden: an action of ten outputs gives them the references .1 to .10, as one of nine gives .1 to .9, where the range start kept nine outputs and refused the tuple of ten with TYP015 (D14, S75)
- Changed output: tests/golden/names/ten-outputs.ozen | check.mask-bindings-types | new golden: an action of ten outputs gives them the references .1 to .10, as one of nine gives .1 to .9, where the range start kept nine outputs and refused the tuple of ten with TYP015 (D14, S75)
- Changed output: tests/golden/names/ten-outputs.ozen | check.mask-golden-json | new golden: an action of ten outputs gives them the references .1 to .10, as one of nine gives .1 to .9, where the range start kept nine outputs and refused the tuple of ten with TYP015 (D14, S75)
- Changed output: tests/golden/quantity/contains-many.ozen | * | new golden: a contains of 17 items gives the food its density from the 17, as one of 16 does, where the range start had none (TYP002 densityMissing) (D14, S43)
- Changed output: tests/golden/quantity/contains-many.ozen | check.emit-definitions | new golden: a contains of 17 items gives the food its density from the 17, as one of 16 does, where the range start had none (TYP002 densityMissing) (D14, S43)
- Changed output: tests/golden/quantity/contains-many.ozen | check.emit-all | new golden: a contains of 17 items gives the food its density from the 17, as one of 16 does, where the range start had none (TYP002 densityMissing) (D14, S43)
- Changed output: tests/golden/quantity/contains-many.ozen | check.mask-bindings | new golden: a contains of 17 items gives the food its density from the 17, as one of 16 does, where the range start had none (TYP002 densityMissing) (D14, S43)
- Changed output: tests/golden/quantity/contains-many.ozen | check.mask-bindings-types | new golden: a contains of 17 items gives the food its density from the 17, as one of 16 does, where the range start had none (TYP002 densityMissing) (D14, S43)
- Changed output: tests/golden/quantity/contains-many.ozen | check.mask-golden-json | new golden: a contains of 17 items gives the food its density from the 17, as one of 16 does, where the range start had none (TYP002 densityMissing) (D14, S43)
- Changed output: tests/golden/quantity/contains-many.ozen | render | new golden: a contains of 17 items gives the food its density from the 17, as one of 16 does, where the range start had none (TYP002 densityMissing) (D14, S43)
- Changed output: tests/golden/dim/unit-cycle-long.ozen | * | new golden: a cycle of 33 units is TYP004 unitCycle with the 33 names and the first again, where the range start named the first 32 (D14, S44)
- Changed output: tests/golden/dim/unit-cycle-long.ozen | check.emit-definitions | new golden: a cycle of 33 units is TYP004 unitCycle with the 33 names and the first again, where the range start named the first 32 (D14, S44)
- Changed output: tests/golden/dim/unit-cycle-long.ozen | check.emit-all | new golden: a cycle of 33 units is TYP004 unitCycle with the 33 names and the first again, where the range start named the first 32 (D14, S44)
- Changed output: tests/golden/dim/unit-cycle-long.ozen | check.mask-bindings | new golden: a cycle of 33 units is TYP004 unitCycle with the 33 names and the first again, where the range start named the first 32 (D14, S44)
- Changed output: tests/golden/dim/unit-cycle-long.ozen | check.mask-bindings-types | new golden: a cycle of 33 units is TYP004 unitCycle with the 33 names and the first again, where the range start named the first 32 (D14, S44)
- Changed output: tests/golden/dim/unit-cycle-long.ozen | check.mask-golden-json | new golden: a cycle of 33 units is TYP004 unitCycle with the 33 names and the first again, where the range start named the first 32 (D14, S44)
- Changed output: tests/golden/dim/unit-cycle-long.ozen | debug.definitions | new golden: a cycle of 33 units is TYP004 unitCycle with the 33 names and the first again, where the range start named the first 32 (D14, S44)
- Changed output: tests/golden/dim/unit-cycle-long.ozen | render | new golden: a cycle of 33 units is TYP004 unitCycle with the 33 names and the first again, where the range start named the first 32 (D14, S44)
- Changed output: tests/golden/sched/cut-key-long.ozen --entry dinnerLong --options today | * | plan D's pin of a cut's text key of 512 bytes: a key has no limit of length, so the two identical cuts are one task, as the two of 511 bytes are (D14, S42)
- Changed output: tests/golden/sched/cut-key-long.ozen --entry dinnerLong --options today | check.emit-all | plan D's pin of a cut's text key of 512 bytes: a key has no limit of length, so the two identical cuts are one task, as the two of 511 bytes are (D14, S42)
- Changed output: tests/golden/sched/cut-key-long.ozen --entry dinnerLong --options today | check.mask-bindings | plan D's pin of a cut's text key of 512 bytes: a key has no limit of length, so the two identical cuts are one task, as the two of 511 bytes are (D14, S42)
- Changed output: tests/golden/sched/cut-key-long.ozen --entry dinnerLong --options today | check.mask-bindings-types | plan D's pin of a cut's text key of 512 bytes: a key has no limit of length, so the two identical cuts are one task, as the two of 511 bytes are (D14, S42)
- Changed output: tests/golden/sched/cut-key-long.ozen --entry dinnerLong --options today | check.mask-golden-json | plan D's pin of a cut's text key of 512 bytes: a key has no limit of length, so the two identical cuts are one task, as the two of 511 bytes are (D14, S42)
- Changed output: tests/golden/sched/cut-key-long.ozen --entry dinnerLong --options today | render | plan D's pin of a cut's text key of 512 bytes: a key has no limit of length, so the two identical cuts are one task, as the two of 511 bytes are (D14, S42)
- Changed output: tests/golden/wash/food-key-long.ozen --entry boardLong --kitchen home --options today | * | plan D's pin of a wash mark's TYPE/STATE of 257 bytes: the mark keys the type and the state, as one of 256 bytes does, so the board is washed between the raw and the par food (SCH006 washInserted) (D14, S42)
- Changed output: tests/golden/wash/food-key-long.ozen --entry boardLong --kitchen home --options today | check.emit-definitions | plan D's pin of a wash mark's TYPE/STATE of 257 bytes: the mark keys the type and the state, as one of 256 bytes does, so the board is washed between the raw and the par food (SCH006 washInserted) (D14, S42)
- Changed output: tests/golden/wash/food-key-long.ozen --entry boardLong --kitchen home --options today | check.emit-all | plan D's pin of a wash mark's TYPE/STATE of 257 bytes: the mark keys the type and the state, as one of 256 bytes does, so the board is washed between the raw and the par food (SCH006 washInserted) (D14, S42)
- Changed output: tests/golden/wash/food-key-long.ozen --entry boardLong --kitchen home --options today | check.mask-bindings | plan D's pin of a wash mark's TYPE/STATE of 257 bytes: the mark keys the type and the state, as one of 256 bytes does, so the board is washed between the raw and the par food (SCH006 washInserted) (D14, S42)
- Changed output: tests/golden/wash/food-key-long.ozen --entry boardLong --kitchen home --options today | check.mask-bindings-types | plan D's pin of a wash mark's TYPE/STATE of 257 bytes: the mark keys the type and the state, as one of 256 bytes does, so the board is washed between the raw and the par food (SCH006 washInserted) (D14, S42)
- Changed output: tests/golden/wash/food-key-long.ozen --entry boardLong --kitchen home --options today | check.mask-golden-json | plan D's pin of a wash mark's TYPE/STATE of 257 bytes: the mark keys the type and the state, as one of 256 bytes does, so the board is washed between the raw and the par food (SCH006 washInserted) (D14, S42)
- Changed output: tests/golden/wash/food-key-long.ozen --entry boardLong --kitchen home --options today | render | plan D's pin of a wash mark's TYPE/STATE of 257 bytes: the mark keys the type and the state, as one of 256 bytes does, so the board is washed between the raw and the par food (SCH006 washInserted) (D14, S42)
- Changed output: tests/golden/levels/saf-fixed-65.ozen --deny invalidUtf8 --deny nonAsciiIdent --deny unexpectedToken --deny unexpectedCharacter --deny unterminatedString --deny unterminatedComment --deny badEscape --deny numberTooLarge --deny reservedWord --deny inputTooLarge --deny nestingTooDeep --deny importStar --deny memberPlacement --deny argumentOrder --deny undefined --deny ambiguous --deny rebind --deny duplicateDefinition --deny importLocal --deny localOverride --deny unknownModule --deny kitchenReference --deny ambiguousEntry --deny noEntry --deny importCycle --deny recipeImportsMenu --deny topFolderClash --deny unknownPackageField --deny stdReserved --deny requiresNewer --deny requiresIncompatible --deny requiresRange --deny twoVersions --deny badVersion --deny missingPackageField --deny dimension --deny densityMissing --deny vagueAmount --deny unitCycle --deny baseUnitChanged --deny unknownUnit --deny stateRequired --deny cutCoarser --deny axisDefinition --deny partless --deny aliasCandidates --deny arity --deny unknownArgument --deny duplicateArgument --deny partTraitClash --deny rangeViolation --deny axisValue --deny vesselLiquid --deny type --deny unknownDiagnostic --deny expectUnfulfilled --deny annotationTarget --deny deprecated --deny checkCodeRange --deny checkCodeDuplicate --deny optionLevel --deny outputMismatch --deny servingsUnknown --deny methodCall --allow undercooked | * | new golden: a SAF selector given as the 65th level name keeps SAF001 an error and prints info SAF002 fixedSeverity at 1:1, as one given as the 64th does, where the range start printed no SAF002 past the 64th (D21, S80)
- Changed output: tests/golden/levels/saf-fixed-65.ozen --deny invalidUtf8 --deny nonAsciiIdent --deny unexpectedToken --deny unexpectedCharacter --deny unterminatedString --deny unterminatedComment --deny badEscape --deny numberTooLarge --deny reservedWord --deny inputTooLarge --deny nestingTooDeep --deny importStar --deny memberPlacement --deny argumentOrder --deny undefined --deny ambiguous --deny rebind --deny duplicateDefinition --deny importLocal --deny localOverride --deny unknownModule --deny kitchenReference --deny ambiguousEntry --deny noEntry --deny importCycle --deny recipeImportsMenu --deny topFolderClash --deny unknownPackageField --deny stdReserved --deny requiresNewer --deny requiresIncompatible --deny requiresRange --deny twoVersions --deny badVersion --deny missingPackageField --deny dimension --deny densityMissing --deny vagueAmount --deny unitCycle --deny baseUnitChanged --deny unknownUnit --deny stateRequired --deny cutCoarser --deny axisDefinition --deny partless --deny aliasCandidates --deny arity --deny unknownArgument --deny duplicateArgument --deny partTraitClash --deny rangeViolation --deny axisValue --deny vesselLiquid --deny type --deny unknownDiagnostic --deny expectUnfulfilled --deny annotationTarget --deny deprecated --deny checkCodeRange --deny checkCodeDuplicate --deny optionLevel --deny outputMismatch --deny servingsUnknown --deny methodCall --allow undercooked | check.emit-definitions | new golden: a SAF selector given as the 65th level name keeps SAF001 an error and prints info SAF002 fixedSeverity at 1:1, as one given as the 64th does, where the range start printed no SAF002 past the 64th (D21, S80)
- Changed output: tests/golden/levels/saf-fixed-65.ozen --deny invalidUtf8 --deny nonAsciiIdent --deny unexpectedToken --deny unexpectedCharacter --deny unterminatedString --deny unterminatedComment --deny badEscape --deny numberTooLarge --deny reservedWord --deny inputTooLarge --deny nestingTooDeep --deny importStar --deny memberPlacement --deny argumentOrder --deny undefined --deny ambiguous --deny rebind --deny duplicateDefinition --deny importLocal --deny localOverride --deny unknownModule --deny kitchenReference --deny ambiguousEntry --deny noEntry --deny importCycle --deny recipeImportsMenu --deny topFolderClash --deny unknownPackageField --deny stdReserved --deny requiresNewer --deny requiresIncompatible --deny requiresRange --deny twoVersions --deny badVersion --deny missingPackageField --deny dimension --deny densityMissing --deny vagueAmount --deny unitCycle --deny baseUnitChanged --deny unknownUnit --deny stateRequired --deny cutCoarser --deny axisDefinition --deny partless --deny aliasCandidates --deny arity --deny unknownArgument --deny duplicateArgument --deny partTraitClash --deny rangeViolation --deny axisValue --deny vesselLiquid --deny type --deny unknownDiagnostic --deny expectUnfulfilled --deny annotationTarget --deny deprecated --deny checkCodeRange --deny checkCodeDuplicate --deny optionLevel --deny outputMismatch --deny servingsUnknown --deny methodCall --allow undercooked | check.emit-all | new golden: a SAF selector given as the 65th level name keeps SAF001 an error and prints info SAF002 fixedSeverity at 1:1, as one given as the 64th does, where the range start printed no SAF002 past the 64th (D21, S80)
- Changed output: tests/golden/levels/saf-fixed-65.ozen --deny invalidUtf8 --deny nonAsciiIdent --deny unexpectedToken --deny unexpectedCharacter --deny unterminatedString --deny unterminatedComment --deny badEscape --deny numberTooLarge --deny reservedWord --deny inputTooLarge --deny nestingTooDeep --deny importStar --deny memberPlacement --deny argumentOrder --deny undefined --deny ambiguous --deny rebind --deny duplicateDefinition --deny importLocal --deny localOverride --deny unknownModule --deny kitchenReference --deny ambiguousEntry --deny noEntry --deny importCycle --deny recipeImportsMenu --deny topFolderClash --deny unknownPackageField --deny stdReserved --deny requiresNewer --deny requiresIncompatible --deny requiresRange --deny twoVersions --deny badVersion --deny missingPackageField --deny dimension --deny densityMissing --deny vagueAmount --deny unitCycle --deny baseUnitChanged --deny unknownUnit --deny stateRequired --deny cutCoarser --deny axisDefinition --deny partless --deny aliasCandidates --deny arity --deny unknownArgument --deny duplicateArgument --deny partTraitClash --deny rangeViolation --deny axisValue --deny vesselLiquid --deny type --deny unknownDiagnostic --deny expectUnfulfilled --deny annotationTarget --deny deprecated --deny checkCodeRange --deny checkCodeDuplicate --deny optionLevel --deny outputMismatch --deny servingsUnknown --deny methodCall --allow undercooked | check.mask-bindings | new golden: a SAF selector given as the 65th level name keeps SAF001 an error and prints info SAF002 fixedSeverity at 1:1, as one given as the 64th does, where the range start printed no SAF002 past the 64th (D21, S80)
- Changed output: tests/golden/levels/saf-fixed-65.ozen --deny invalidUtf8 --deny nonAsciiIdent --deny unexpectedToken --deny unexpectedCharacter --deny unterminatedString --deny unterminatedComment --deny badEscape --deny numberTooLarge --deny reservedWord --deny inputTooLarge --deny nestingTooDeep --deny importStar --deny memberPlacement --deny argumentOrder --deny undefined --deny ambiguous --deny rebind --deny duplicateDefinition --deny importLocal --deny localOverride --deny unknownModule --deny kitchenReference --deny ambiguousEntry --deny noEntry --deny importCycle --deny recipeImportsMenu --deny topFolderClash --deny unknownPackageField --deny stdReserved --deny requiresNewer --deny requiresIncompatible --deny requiresRange --deny twoVersions --deny badVersion --deny missingPackageField --deny dimension --deny densityMissing --deny vagueAmount --deny unitCycle --deny baseUnitChanged --deny unknownUnit --deny stateRequired --deny cutCoarser --deny axisDefinition --deny partless --deny aliasCandidates --deny arity --deny unknownArgument --deny duplicateArgument --deny partTraitClash --deny rangeViolation --deny axisValue --deny vesselLiquid --deny type --deny unknownDiagnostic --deny expectUnfulfilled --deny annotationTarget --deny deprecated --deny checkCodeRange --deny checkCodeDuplicate --deny optionLevel --deny outputMismatch --deny servingsUnknown --deny methodCall --allow undercooked | check.mask-bindings-types | new golden: a SAF selector given as the 65th level name keeps SAF001 an error and prints info SAF002 fixedSeverity at 1:1, as one given as the 64th does, where the range start printed no SAF002 past the 64th (D21, S80)
- Changed output: tests/golden/levels/saf-fixed-65.ozen --deny invalidUtf8 --deny nonAsciiIdent --deny unexpectedToken --deny unexpectedCharacter --deny unterminatedString --deny unterminatedComment --deny badEscape --deny numberTooLarge --deny reservedWord --deny inputTooLarge --deny nestingTooDeep --deny importStar --deny memberPlacement --deny argumentOrder --deny undefined --deny ambiguous --deny rebind --deny duplicateDefinition --deny importLocal --deny localOverride --deny unknownModule --deny kitchenReference --deny ambiguousEntry --deny noEntry --deny importCycle --deny recipeImportsMenu --deny topFolderClash --deny unknownPackageField --deny stdReserved --deny requiresNewer --deny requiresIncompatible --deny requiresRange --deny twoVersions --deny badVersion --deny missingPackageField --deny dimension --deny densityMissing --deny vagueAmount --deny unitCycle --deny baseUnitChanged --deny unknownUnit --deny stateRequired --deny cutCoarser --deny axisDefinition --deny partless --deny aliasCandidates --deny arity --deny unknownArgument --deny duplicateArgument --deny partTraitClash --deny rangeViolation --deny axisValue --deny vesselLiquid --deny type --deny unknownDiagnostic --deny expectUnfulfilled --deny annotationTarget --deny deprecated --deny checkCodeRange --deny checkCodeDuplicate --deny optionLevel --deny outputMismatch --deny servingsUnknown --deny methodCall --allow undercooked | check.mask-golden-json | new golden: a SAF selector given as the 65th level name keeps SAF001 an error and prints info SAF002 fixedSeverity at 1:1, as one given as the 64th does, where the range start printed no SAF002 past the 64th (D21, S80)
- Changed output: tests/golden/levels/saf-fixed-65.ozen --deny invalidUtf8 --deny nonAsciiIdent --deny unexpectedToken --deny unexpectedCharacter --deny unterminatedString --deny unterminatedComment --deny badEscape --deny numberTooLarge --deny reservedWord --deny inputTooLarge --deny nestingTooDeep --deny importStar --deny memberPlacement --deny argumentOrder --deny undefined --deny ambiguous --deny rebind --deny duplicateDefinition --deny importLocal --deny localOverride --deny unknownModule --deny kitchenReference --deny ambiguousEntry --deny noEntry --deny importCycle --deny recipeImportsMenu --deny topFolderClash --deny unknownPackageField --deny stdReserved --deny requiresNewer --deny requiresIncompatible --deny requiresRange --deny twoVersions --deny badVersion --deny missingPackageField --deny dimension --deny densityMissing --deny vagueAmount --deny unitCycle --deny baseUnitChanged --deny unknownUnit --deny stateRequired --deny cutCoarser --deny axisDefinition --deny partless --deny aliasCandidates --deny arity --deny unknownArgument --deny duplicateArgument --deny partTraitClash --deny rangeViolation --deny axisValue --deny vesselLiquid --deny type --deny unknownDiagnostic --deny expectUnfulfilled --deny annotationTarget --deny deprecated --deny checkCodeRange --deny checkCodeDuplicate --deny optionLevel --deny outputMismatch --deny servingsUnknown --deny methodCall --allow undercooked | render | new golden: a SAF selector given as the 65th level name keeps SAF001 an error and prints info SAF002 fixedSeverity at 1:1, as one given as the 64th does, where the range start printed no SAF002 past the 64th (D21, S80)
- Changed output: tests/golden/diag/escapes-text.ozen | * | new golden: an unknown level name in a recipe's @allow, a """ string that holds a quote, a backslash, a line break and a tab, is written in the text diagnostics' args by the one JSON writer, ["\"\"\"a\"b\\c\u000ad\u0009e\"\"\""], as in the JSON output (D19, S50, S51)
- Changed output: tests/golden/diag/escapes-text.ozen | check.emit-definitions | new golden: an unknown level name in a recipe's @allow, a """ string that holds a quote, a backslash, a line break and a tab, is written in the text diagnostics' args by the one JSON writer, ["\"\"\"a\"b\\c\u000ad\u0009e\"\"\""], as in the JSON output (D19, S50, S51); the definitions also list the diagnostic names
- Changed output: tests/golden/diag/escapes-text.ozen | check.emit-all | new golden: an unknown level name in a recipe's @allow, a """ string that holds a quote, a backslash, a line break and a tab, is written in the text diagnostics' args by the one JSON writer, ["\"\"\"a\"b\\c\u000ad\u0009e\"\"\""], as in the JSON output (D19, S50, S51); the definitions also list the diagnostic names
- Changed output: tests/golden/diag/escapes-text.ozen | check.mask-bindings | new golden: an unknown level name in a recipe's @allow, a """ string that holds a quote, a backslash, a line break and a tab, is written in the text diagnostics' args by the one JSON writer, ["\"\"\"a\"b\\c\u000ad\u0009e\"\"\""], as in the JSON output (D19, S50, S51); the definitions also list the diagnostic names
- Changed output: tests/golden/diag/escapes-text.ozen | check.mask-bindings-types | new golden: an unknown level name in a recipe's @allow, a """ string that holds a quote, a backslash, a line break and a tab, is written in the text diagnostics' args by the one JSON writer, ["\"\"\"a\"b\\c\u000ad\u0009e\"\"\""], as in the JSON output (D19, S50, S51); the definitions also list the diagnostic names
- Changed output: tests/golden/diag/escapes-text.ozen | check.mask-golden-json | new golden: an unknown level name in a recipe's @allow, a """ string that holds a quote, a backslash, a line break and a tab, is written in the text diagnostics' args by the one JSON writer, ["\"\"\"a\"b\\c\u000ad\u0009e\"\"\""], as in the JSON output (D19, S50, S51); the definitions also list the diagnostic names
- Changed output: tests/golden/diag/escapes-text.ozen | debug.definitions | new golden: an unknown level name in a recipe's @allow, a """ string that holds a quote, a backslash, a line break and a tab, is written in the text diagnostics' args by the one JSON writer, ["\"\"\"a\"b\\c\u000ad\u0009e\"\"\""], as in the JSON output (D19, S50, S51); the definitions also list the diagnostic names
- Changed output: tests/golden/diag/escapes-text.ozen | render | new golden: an unknown level name in a recipe's @allow, a """ string that holds a quote, a backslash, a line break and a tab, is written in the text diagnostics' args by the one JSON writer, ["\"\"\"a\"b\\c\u000ad\u0009e\"\"\""], as in the JSON output (D19, S50, S51); the definitions also list the diagnostic names
- Changed output: tests/golden/decl/annotation-escapes.ozen | * | new golden: the definitions write an annotation's argument that holds a line break and a tab as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t (D19, S52)
- Changed output: tests/golden/actiondef/effect-kinds.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/effect-kinds.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/effect-kinds.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/effect-kinds.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/effect-kinds.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/effect-kinds.ozen | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/effect-kinds.ozen | render | the renderer's definitions and types write the line breaks of the written text as \u000a by the one JSON writer, where they wrote \n, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/joins-not-joining.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/joins-not-joining.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/joins-not-joining.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/joins-not-joining.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/joins-not-joining.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/joins-not-joining.ozen | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/not-duplicate-uses.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/not-duplicate-uses.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/not-duplicate-uses.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/not-duplicate-uses.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/not-duplicate-uses.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/not-duplicate-uses.ozen | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/not-duplicate-uses.ozen | render | the renderer's definitions and types write the line breaks of the written text as \u000a by the one JSON writer, where they wrote \n, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/takes-not-needed.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/takes-not-needed.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/takes-not-needed.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/takes-not-needed.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/takes-not-needed.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actiondef/takes-not-needed.ozen | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/composite-expand.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/composite-expand.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/composite-expand.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/composite-expand.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/composite-expand.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/composite-expand.ozen | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/composite-expand.ozen | render | the renderer's definitions and types write the line breaks of the written text as \u000a by the one JSON writer, where they wrote \n, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/composite-schedule.ozen --options today | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/composite-schedule.ozen --options today | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/composite-schedule.ozen --options today | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/composite-schedule.ozen --options today | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/composite-schedule.ozen --options today | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/composite-schedule.ozen --options today | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/composite-schedule.ozen --options today | render | the renderer's definitions and types write the line breaks of the written text as \u000a by the one JSON writer, where they wrote \n, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/composite-types.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/composite-types.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/composite-types.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/composite-types.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/composite-types.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/composite-types.ozen | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/uses-capability.ozen --kitchen home | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/uses-capability.ozen --kitchen home | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/uses-capability.ozen --kitchen home | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/actions/uses-capability.ozen --kitchen home | render | the renderer's definitions and types write the line breaks of the written text as \u000a by the one JSON writer, where they wrote \n, beside the codes the definitions list (D19)
- Changed output: tests/golden/argcheck/default-once.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/argcheck/default-once.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/argcheck/default-once.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/argcheck/default-once.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/argcheck/default-once.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/argcheck/default-once.ozen | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/args/composite.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/args/composite.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/args/composite.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/args/composite.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/args/composite.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/args/composite.ozen | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/args/default-unchecked.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/args/default-unchecked.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/args/default-unchecked.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/args/default-unchecked.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/args/default-unchecked.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/args/default-unchecked.ozen | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/bounds/composite-range.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/bounds/composite-range.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/bounds/composite-range.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/bounds/composite-range.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/bounds/composite-range.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/bounds/composite-range.ozen | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/bounds/exclusive-kitchen.ozen --kitchen home | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/bounds/exclusive-kitchen.ozen --kitchen home | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/bounds/exclusive-kitchen.ozen --kitchen home | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/bounds/optional-ranged.ozen --kitchen home | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/bounds/optional-ranged.ozen --kitchen home | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/bounds/optional-ranged.ozen --kitchen home | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/bounds/types-json-exclusive.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/bounds/types-json-exclusive.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/bounds/types-json-exclusive.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/builtins/ceil-arity.ozen | check.emit-types | new golden: a takes of ceil with arguments too many is NAM012 arity at each, as the recipe's call is (S21, S25)
- Changed output: tests/golden/builtins/ceil-named.ozen | check.emit-types | new golden: a named argument of ceil in a takes is NAM013 unknownArgument, as in the recipe's call, and no TYP001 of the takes follows (S22)
- Changed output: tests/golden/builtins/floor-arity.ozen | check.emit-types | new golden: a takes of floor with an argument too many is NAM012 arity, as the recipe's call is (S25)
- Changed output: tests/golden/builtins/len-arity.ozen | check.emit-types | new golden: takes len(wait) is TYP015 type at wait, the recipe's len(2 min) diagnostic, and no TYP001; a takes of len with an argument too many is NAM012 (S24, S25)
- Changed output: tests/golden/builtins/max-arity.ozen | check.emit-types | new golden: takes max(wait) is NAM012 arity at the call and no TYP001, and a takes of max with an argument too many is NAM012, as the recipe's calls are (S23, S25)
- Changed output: tests/golden/builtins/min-arity.ozen | check.emit-types | new golden: a takes of min with an argument too many is NAM012 arity, as the recipe's call is (S25)
- Changed output: tests/golden/builtins/split-arity.ozen | check.emit-types | new golden: a takes of split with an argument too many is NAM012 arity and no TYP001, as the recipe's call is NAM012 (S25)
- Changed output: tests/golden/builtins/volume-arity.ozen | check.emit-types | new golden: a takes of volume with an argument too many is NAM012 arity, as the recipe's call is (S25)
- Changed output: tests/golden/bundle/min-doneness-deep | check.emit-types | new golden: bundle refuses a project whose declarations hold a contains chain deeper than containsDepth with the load's MAC005, where it packed it (S72)
- Changed output: tests/golden/composite/effect-lost-forms.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/composite/effect-lost-forms.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/composite/effect-lost-forms.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/composite/effect-lost-forms.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/composite/effect-lost-forms.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/decl/annotation-escapes.ozen | check.emit-definitions | new golden: the definitions write an annotation's argument that holds a line break and a tab as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t (D19, S52)
- Changed output: tests/golden/decl/annotation-escapes.ozen | check.emit-all | new golden: the definitions write an annotation's argument that holds a line break and a tab as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t (D19, S52)
- Changed output: tests/golden/decl/annotation-escapes.ozen | check.mask-bindings | new golden: the definitions write an annotation's argument that holds a line break and a tab as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t (D19, S52)
- Changed output: tests/golden/decl/annotation-escapes.ozen | check.mask-bindings-types | new golden: the definitions write an annotation's argument that holds a line break and a tab as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t (D19, S52)
- Changed output: tests/golden/decl/annotation-escapes.ozen | check.mask-golden-json | new golden: the definitions write an annotation's argument that holds a line break and a tab as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t (D19, S52)
- Changed output: tests/golden/decl/annotation-escapes.ozen | debug.definitions | new golden: the definitions write an annotation's argument that holds a line break and a tab as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t (D19, S52)
- Changed output: tests/golden/decl/annotation-escapes.ozen | as-written: debug definitions | new golden: the definitions write an annotation's argument that holds a line break and a tab as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t (D19, S52)
- Changed output: tests/golden/decl/kind.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/decl/kind.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/decl/kind.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/decl/vessel.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/decl/vessel.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/decl/vessel.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/fields-forms.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/fields-forms.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/fields-forms.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/fields-known.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/fields-known.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/fields-known.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/fields-known.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/fields-known.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/fields-known.ozen | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/fields-unknown.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/fields-unknown.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/fields-unknown.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/kind-kind-parent.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/kind-kind-parent.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/kind-kind-parent.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/kind-type-cycle.ozen --options home | check.emit-types | new golden: a cycle of kinds and a cycle of types are TYP044 kindCycle, and the options block of a type on the cycle stops its walks with no MAC005 typeDepth (S76)
- Changed output: tests/golden/defs/kind-vessel-parent.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/kind-vessel-parent.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/kind-vessel-parent.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/meta-ignored-schedule.ozen --kitchen home --options today | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/meta-ignored-schedule.ozen --kitchen home --options today | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/meta-ignored-schedule.ozen --kitchen home --options today | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/meta-ignored.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/meta-ignored.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/meta-ignored.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/min-doneness-deep.ozen | check.emit-types | new golden: the definition check answers minDoneness through the ledger's rule, so C9 keeps TYP013 at the limit and C10, whose walk passes containsDepth, gets MAC005 internalLimit under check and debug definitions (S10, S11)
- Changed output: tests/golden/defs/name-builtins.ozen --kitchen home --options today | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/name-builtins.ozen --kitchen home --options today | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/name-builtins.ozen --kitchen home --options today | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/name-builtins.ozen --kitchen home --options today | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/name-builtins.ozen --kitchen home --options today | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/name-builtins.ozen --kitchen home --options today | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/name-parent.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/name-parent.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/name-parent.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/defs/trait-cycle.ozen | check.emit-types | new golden: a cycle of traits, a trait that is its own parent and a cycle of three are TYP044 kindCycle once each, named from the first declaration, and the walks that reach them stop with no MAC005 typeDepth; the food of a trait on a cycle has its safety unknown by the TYP044 (S45)
- Changed output: tests/golden/defs/type-field-default.ozen | check.emit-types | new golden: a type's field default that does not fit its type is TYP013 axisValue at the value, as a parameter's default is, by the one check of a default (S15, S17)
- Changed output: tests/golden/dim/compound-dimension-name.ozen | check.emit-types | new golden: a declaration's quantity of a compound dimension names the found dimension in the order of the dimensions' table, as the recipes' check does (S79)
- Changed output: tests/golden/dim/derived-unit-chain.ozen --kitchen home | check.emit-types | new golden: a unit made of another derived unit is Mass for the definition checks, the estimates' data check and the recipes' check alike (S4)
- Changed output: tests/golden/dim/derived-unit-field.ozen | check.emit-types | new golden: unitWeight in a unit with no written dimension is TYP001 with the dimension of its value, as with a written one (S3)
- Changed output: tests/golden/dim/unit-cycle-long.ozen | check.emit-types | new golden: a cycle of 33 units is TYP004 unitCycle with the 33 names and the first again, where the range start named the first 32 (D14, S44)
- Changed output: tests/golden/duplicates/fields-action.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/duplicates/fields-action.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/duplicates/fields-action.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/duplicates/fields-action.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/duplicates/fields-action.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/duplicates/fields-kind-props.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/duplicates/fields-kind-props.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/duplicates/fields-kind-props.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/duplicates/fields-kind.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/duplicates/fields-kind.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/duplicates/fields-kind.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/duplicates/fields-vessel.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/duplicates/fields-vessel.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/duplicates/fields-vessel.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/duplicates/set-lists.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/duplicates/set-lists.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/duplicates/set-lists.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/egg/composite-in-shell.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/egg/composite-in-shell.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/egg/composite-in-shell.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/egg/composite-in-shell.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/egg/composite-in-shell.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/egg/composite-in-shell.ozen | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/estimates/evaporation-composite.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/estimates/evaporation-composite.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/estimates/evaporation-composite.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/estimates/evaporation-composite.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/estimates/evaporation-composite.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/estimates/evaporation-composite.ozen | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/estimates/unit-derived-dimension.ozen | check.emit-types | new golden: heatUp written in a unit with no written dimension is EST004 with the dimension the unit table gives, Mass, and its section is not used, so the step is SCH012 and gets no ASM010; with the estimates off neither is printed (S1, S2, S9)
- Changed output: tests/golden/kitchen/cli-cooks-over.ozen --cooks 100 --entry salad --kitchen home | check.emit-types | new golden: --cooks 100 is MAC005 internalLimit ["cooks", "99"], and the schedule has 1 cook, where it had 100 (D15, S36)
- Changed output: tests/golden/kitchen/cooks-huge.ozen --entry salad --kitchen home --options today | check.emit-types | new golden: cooks: 4294967297 is MAC005 internalLimit ["cooks", "99"], not one cook cast to 32 bits (D15, S36)
- Changed output: tests/golden/kitchen/count-burners.ozen --entry soup --kitchen big | check.emit-types | new golden: a stove of count: 50 and burners: 2 gives 100 units, past the row kitchenUnits, MAC005, and no unit, so the heating is KIT002 requiresUnmet, where it gave 99 units in silence (D15, S35)
- Changed output: tests/golden/kitchen/count-huge.ozen --entry salad --kitchen home | check.emit-types | new golden: a board of count: 4294967297 is MAC005 internalLimit ["kitchenUnits", "99"], not one board cast to 32 bits, so the trim is KIT002 requiresUnmet (D15, S34)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --entry dinner --kitchen home --options today | check.emit-types | new golden: count: 1.5, burners: 1.5, cooks: 2.5 and people: 2.5 are each TYP045 wholeCount at the value and are not read, so the board gives no unit (KIT002 requiresUnmet), no plate is counted and the schedule has 1 cook (D16, S37)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --cooks 2.5 --entry dinner --kitchen home | check.emit-types | new golden: --cooks 2.5 is TYP045 wholeCount at the flag's value, beside the kitchen's and the menu's (D16, S37)
- Changed output: tests/golden/kitchen/count-not-whole.ozen --entry dinner --kitchen home --options typed | check.emit-types | new golden: an options type's default cooks: Count = 2.5, read by a block that does not write cooks, is TYP045 wholeCount at the default (D13, D16, S37)
- Changed output: tests/golden/kitchen/range-open-ended.ozen --kitchen home --options today | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/kitchen/range-open-ended.ozen --kitchen home --options today | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/kitchen/range-open-ended.ozen --kitchen home --options today | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/levels/saf-fixed-65.ozen --deny invalidUtf8 --deny nonAsciiIdent --deny unexpectedToken --deny unexpectedCharacter --deny unterminatedString --deny unterminatedComment --deny badEscape --deny numberTooLarge --deny reservedWord --deny inputTooLarge --deny nestingTooDeep --deny importStar --deny memberPlacement --deny argumentOrder --deny undefined --deny ambiguous --deny rebind --deny duplicateDefinition --deny importLocal --deny localOverride --deny unknownModule --deny kitchenReference --deny ambiguousEntry --deny noEntry --deny importCycle --deny recipeImportsMenu --deny topFolderClash --deny unknownPackageField --deny stdReserved --deny requiresNewer --deny requiresIncompatible --deny requiresRange --deny twoVersions --deny badVersion --deny missingPackageField --deny dimension --deny densityMissing --deny vagueAmount --deny unitCycle --deny baseUnitChanged --deny unknownUnit --deny stateRequired --deny cutCoarser --deny axisDefinition --deny partless --deny aliasCandidates --deny arity --deny unknownArgument --deny duplicateArgument --deny partTraitClash --deny rangeViolation --deny axisValue --deny vesselLiquid --deny type --deny unknownDiagnostic --deny expectUnfulfilled --deny annotationTarget --deny deprecated --deny checkCodeRange --deny checkCodeDuplicate --deny optionLevel --deny outputMismatch --deny servingsUnknown --deny methodCall --allow undercooked | check.emit-types | new golden: a SAF selector given as the 65th level name keeps SAF001 an error and prints info SAF002 fixedSeverity at 1:1, as one given as the 64th does, where the range start printed no SAF002 past the 64th (D21, S80)
- Changed output: tests/golden/levels/stops-fixed --allow internalLimit cycle.ozen | check.emit-types | the trait cycle Husk, Chaff is TYP044 kindCycle at the load and its walks stop, so no MAC005 typeDepth is reported and none is held at its fixed severity (no SAF002); Spelt's safety is unknown by the TYP044 (D17, S45)
- Changed output: tests/golden/levels/stops-fixed --allow MAC cycle.ozen | check.emit-types | the trait cycle Husk, Chaff is TYP044 kindCycle at the load and its walks stop, so no MAC005 typeDepth is reported and none is held at its fixed severity (no SAF002); Spelt's safety is unknown by the TYP044 (D17, S45)
- Changed output: tests/golden/limits/internal-cooks-over.ozen --entry salad --kitchen home --options today | check.emit-types | new golden: cooks: 100 is past the row cooks, MAC005 internalLimit ["cooks", "99"], and the schedule has the default 1 cook, where it had 100 (D15, S36)
- Changed output: tests/golden/limits/internal-kitchenUnits-over.ozen --entry salad --kitchen home | check.emit-types | new golden: a board of count: 100 is past the row kitchenUnits, MAC005 internalLimit ["kitchenUnits", "99"], and the entry gives no unit, so the trim is KIT002 requiresUnmet and its step has no board, where the schedule cut the entry at 99 boards in silence (D15, S33)
- Changed output: tests/golden/limits/internal-people-over.ozen --entry dinner --kitchen home | check.emit-types | new golden: a menu of 10,000 people is past the row people, MAC005 internalLimit ["people", "9999"], and its number of people is unknown, so no plate is counted and no KIT003 follows (D9, S29)
- Changed output: tests/golden/limits/internal-tableware-over.ozen --entry dinner --kitchen home | check.emit-types | new golden: a tableware entry of 10,000 plates is past the row tableware, MAC005 internalLimit ["tableware", "9999"], and gives no plate, so the plates are KIT003 vesselShortage with 0 (D15, S74)
- Changed output: tests/golden/linear/unused-composite.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/linear/unused-composite.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/linear/unused-composite.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/linear/unused-composite.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/linear/unused-composite.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/linear/unused-composite.ozen | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/linear/unused-composite.ozen | render | the renderer's definitions and types write the line breaks of the written text as \u000a by the one JSON writer, where they wrote \n, beside the codes the definitions list (D19)
- Changed output: tests/golden/menus/output-contains.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/menus/output-contains.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/menus/output-contains.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/menus/output-contains.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/menus/output-contains.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/modules/kind-cycle | check.emit-types | new golden: a cycle of traits in an imported module is TYP044 kindCycle at its first declaration, and the importing module's walk that reaches it stops with no MAC005 typeDepth (S76)
- Changed output: tests/golden/names/long-field.ozen --entry main --kitchen home | check.emit-types | new golden: a kitchen field of 64 letters is read by a requirement (KIT002 requiresUnmet) and by a recipe (TYP001 dimension) as one of 63 letters is, where the range start skipped it in silence (D14, S75)
- Changed output: tests/golden/names/ten-outputs.ozen | check.emit-types | new golden: an action of ten outputs gives them the references .1 to .10, as one of nine gives .1 to .9, where the range start kept nine outputs and refused the tuple of ten with TYP015 (D14, S75)
- Changed output: tests/golden/people/choose-people-over.ozen --entry dinner | check.emit-types | new golden: a choice in a menu of 10,000 people gets the row's MAC005 and is not split, with no ASM001 evenChoice, where it split for 10,000 (D9, S30)
- Changed output: tests/golden/people/choose-servings.ozen --entry lunch --options today | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/people/choose-servings.ozen --entry lunch --options today | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/people/choose-servings.ozen --entry lunch --options today | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/people/choose-servings.ozen --entry lunch --options today | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/people/choose-servings.ozen --entry lunch --options today | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/people/choose-servings.ozen --entry lunch --options today | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/people/cli-servings-over.ozen -s 10000 --entry dinner --kitchen home | check.emit-types | new golden: -s 10000 on a menu that writes no people is the options' servings past the row people, MAC005, and no plate is counted (D9, S73)
- Changed output: tests/golden/people/make-people-over.ozen --entry dinner | check.emit-types | new golden: a make in a menu of 10,000 people gets the row's MAC005 and no servings from people, so its amounts are the recipe's default 2 servings, where they were 10,000 (D9, S73)
- Changed output: tests/golden/quantity/contains-many.ozen | check.emit-types | new golden: a contains of 17 items gives the food its density from the 17, as one of 16 does, where the range start had none (TYP002 densityMissing) (D14, S43)
- Changed output: tests/golden/record/default-composite.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/default-composite.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/default-composite.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/default-composite.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/default-composite.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/default-composite.ozen | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/default-composite.ozen | render | the renderer's definitions and types write the line breaks of the written text as \u000a by the one JSON writer, where they wrote \n, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/origin-composite-call.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/origin-composite-call.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/origin-composite-call.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/origin-composite-call.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/origin-composite-call.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/origin-composite-call.ozen | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/origin-composite-call.ozen | render | the renderer's definitions and types write the line breaks of the written text as \u000a by the one JSON writer, where they wrote \n, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/origin-step.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/origin-step.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/origin-step.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/origin-step.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/origin-step.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/origin-step.ozen | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/origin-step.ozen | render | the renderer's definitions and types write the line breaks of the written text as \u000a by the one JSON writer, where they wrote \n, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/unstated-place-off.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/unstated-place-off.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/unstated-place-off.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/unstated-place-off.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/unstated-place-off.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/unstated-place-off.ozen | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/unstated-place.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/unstated-place.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/unstated-place.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/unstated-place.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/unstated-place.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/record/unstated-place.ozen | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/safety/allergen-kind-known.ozen --options allergic | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/safety/allergen-kind-known.ozen --options allergic | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/safety/allergen-kind-known.ozen --options allergic | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/safety/allergen-kind-known.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/safety/allergen-kind-known.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/safety/allergen-kind-known.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/safety/allergen-kind-known.ozen | render | the renderer's definitions and types write the line breaks of the written text as \u000a by the one JSON writer, where they wrote \n, beside the codes the definitions list (D19)
- Changed output: tests/golden/safety/options-type-default.ozen --entry dinner --options home | check.emit-types | new golden: an options block that leaves out diners reads its type's default, so the defaulted diner's wheat allergy is SAF004 as in a block that writes it (S19)
- Changed output: tests/golden/safety/options-type-default.ozen --entry party --options home | check.emit-types | new golden: the diner of the options type's default counts as the menu's people, so people: 2 beside it is TYP030 peopleCount at the default, with the SAF004 (S19)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner --options home | check.emit-types | new golden: a field of an options type that holds a diner and is not diners (diner: [Diner], host: Diner?, table: Table whose seats are diners, and guests of a type that extends it) is SAF009 dinersUnread at the field, since its diners' allergies are read nowhere (D13)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner | check.emit-types | new golden: SAF009 dinersUnread is a definition error, so it is reported with no options block selected too (D13)
- Changed output: tests/golden/safety/options-type-diners-name.ozen --entry dinner --options home --allow dinersUnread | check.emit-types | new golden: SAF009 is fixed with its category SAF, so --allow dinersUnread gives SAF002 fixedSeverity and the errors stay (D13)
- Changed output: tests/golden/safety/options-type-other-fields.ozen --entry dinner --options home | check.emit-types | new golden: an options type that redeclares diners with a default, beside fields that hold no diner, gives no SAF009, and its defaulted diner's wheat is SAF004, as P1-3 reads the type's default (D13)
- Changed output: tests/golden/samepot/user-holding.ozen --kitchen home --options today | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/samepot/user-holding.ozen --kitchen home --options today | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/samepot/user-holding.ozen --kitchen home --options today | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/samepot/user-holding.ozen --kitchen home --options today | render | the renderer's definitions and types write the line breaks of the written text as \u000a by the one JSON writer, where they wrote \n, beside the codes the definitions list (D19)
- Changed output: tests/golden/sched/preheat-no-preheat-time.ozen --kitchen home --options today | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/sched/preheat-no-preheat-time.ozen --kitchen home --options today | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/sched/preheat-no-preheat-time.ozen --kitchen home --options today | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/sched/pull-forward-fallback.ozen --kitchen home --options family --entry dinner | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/sched/pull-forward-fallback.ozen --kitchen home --options family --entry dinner | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/sched/pull-forward-fallback.ozen --kitchen home --options family --entry dinner | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/sched/pull-forward-fallback.ozen --kitchen home --options family --entry dinner | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/sched/pull-forward-fallback.ozen --kitchen home --options family --entry dinner | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/sched/pull-forward-fallback.ozen --kitchen home --options family --entry dinner | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/sched/pull-forward-fallback.ozen --kitchen home --options family --entry dinner | render | the renderer's definitions and types write the line breaks of the written text as \u000a by the one JSON writer, where they wrote \n, beside the codes the definitions list (D19)
- Changed output: tests/golden/silent/body-marker.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/silent/body-marker.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/silent/body-marker.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/silent/props-dim.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/silent/props-dim.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/silent/props-dim.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/silent/props-typo.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/silent/props-typo.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/silent/props-typo.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/syntax/paren-newline.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/syntax/paren-newline.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/syntax/paren-newline.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/syntax/paren-newline.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/syntax/paren-newline.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/syntax/paren-newline.ozen | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/until/composite-until.ozen | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/until/composite-until.ozen | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/until/composite-until.ozen | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/until/composite-until.ozen | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/until/composite-until.ozen | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/until/composite-until.ozen | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/until/composite-until.ozen | render | the renderer's definitions and types write the line breaks of the written text as \u000a by the one JSON writer, where they wrote \n, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry breadLunch --kitchen home --options wheatFree | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry breadLunch --kitchen home --options wheatFree | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry breadLunch --kitchen home --options wheatFree | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry breadLunch --kitchen home --options wheatFree | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry breadLunch --kitchen home --options wheatFree | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry breadLunch --kitchen home --options wheatFree | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry breadLunch --kitchen home --options wheatFree | render | the renderer's definitions and types write the line breaks of the written text as \u000a by the one JSON writer, where they wrote \n, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry glutenLunch --kitchen home --options wheatFree | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry glutenLunch --kitchen home --options wheatFree | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry glutenLunch --kitchen home --options wheatFree | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry glutenLunch --kitchen home --options wheatFree | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry glutenLunch --kitchen home --options wheatFree | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry glutenLunch --kitchen home --options wheatFree | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry glutenLunch --kitchen home --options wheatFree | render | the renderer's definitions and types write the line breaks of the written text as \u000a by the one JSON writer, where they wrote \n, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry crustLunch --kitchen home --options wheatFree | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry crustLunch --kitchen home --options wheatFree | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry crustLunch --kitchen home --options wheatFree | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry crustLunch --kitchen home --options wheatFree | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry crustLunch --kitchen home --options wheatFree | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry crustLunch --kitchen home --options wheatFree | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry crustLunch --kitchen home --options wheatFree | render | the renderer's definitions and types write the line breaks of the written text as \u000a by the one JSON writer, where they wrote \n, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry wrapLunch --kitchen home --options wheatFree | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry wrapLunch --kitchen home --options wheatFree | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry wrapLunch --kitchen home --options wheatFree | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry wrapLunch --kitchen home --options wheatFree | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry wrapLunch --kitchen home --options wheatFree | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry wrapLunch --kitchen home --options wheatFree | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry wrapLunch --kitchen home --options wheatFree | render | the renderer's definitions and types write the line breaks of the written text as \u000a by the one JSON writer, where they wrote \n, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry tofuLunch --kitchen home --options wheatFree | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry tofuLunch --kitchen home --options wheatFree | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry tofuLunch --kitchen home --options wheatFree | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry tofuLunch --kitchen home --options wheatFree | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry tofuLunch --kitchen home --options wheatFree | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry tofuLunch --kitchen home --options wheatFree | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry tofuLunch --kitchen home --options wheatFree | render | the renderer's definitions and types write the line breaks of the written text as \u000a by the one JSON writer, where they wrote \n, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchShort --kitchen home --options today | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchShort --kitchen home --options today | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchShort --kitchen home --options today | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchShort --kitchen home --options today | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchShort --kitchen home --options today | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchShort --kitchen home --options today | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchShort --kitchen home --options today | render | the renderer's definitions and types write the line breaks of the written text as \u000a by the one JSON writer, where they wrote \n, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchLong --kitchen home --options today | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchLong --kitchen home --options today | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchLong --kitchen home --options today | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchLong --kitchen home --options today | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchLong --kitchen home --options today | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchLong --kitchen home --options today | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchLong --kitchen home --options today | render | the renderer's definitions and types write the line breaks of the written text as \u000a by the one JSON writer, where they wrote \n, beside the codes the definitions list (D19)
- Changed output: tests/golden/wash/food-key-long.ozen --entry boardLong --kitchen home --options today | check.emit-types | plan D's pin of a wash mark's TYPE/STATE of 257 bytes: the mark keys the type and the state, as one of 256 bytes does, so the board is washed between the raw and the par food (SCH006 washInserted) (D14, S42)
- Changed output: samples/T2 --kitchen home --options family --entry dinner | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: samples/T2 --kitchen home --options family --entry dinner | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: samples/T2 --kitchen home --options family --entry dinner | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: samples/T2 --kitchen home --options family --entry dinner | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: samples/T2 --kitchen home --options family --entry dinner | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: samples/T2 --kitchen home --options family --entry dinner | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: samples/T2 --kitchen home --options family --entry dinner | render | the renderer's definitions and types write the line breaks of the written text as \u000a by the one JSON writer, where they wrote \n, beside the codes the definitions list (D19)
- Changed output: samples/T2 --kitchen home --options mixedUp --entry dinner | check.emit-definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: samples/T2 --kitchen home --options mixedUp --entry dinner | check.emit-all | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: samples/T2 --kitchen home --options mixedUp --entry dinner | check.mask-bindings | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: samples/T2 --kitchen home --options mixedUp --entry dinner | check.mask-bindings-types | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: samples/T2 --kitchen home --options mixedUp --entry dinner | check.mask-golden-json | the definitions and the types write the line breaks and tabs of the written text, the std's kitchen places type among them, as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: samples/T2 --kitchen home --options mixedUp --entry dinner | debug.definitions | the definitions write the line breaks and tabs of the written text as \u000a and \u0009 by the one JSON writer, where they wrote \n and \t, beside the codes the definitions list (D19)
- Changed output: tests/golden/diag/escapes-text.ozen | * | new golden: an unknown level name in a recipe's @allow, a """ string that holds a quote, a backslash, a line break and a tab, is written in the text diagnostics' args by the one JSON writer, ["\"\"\"a\"b\\c\nd\te\"\"\""], where the tab was raw, and in the JSON outputs as \n and \t, where they wrote \u000a and \u0009 (D19, S50, S51)
- Changed output: tests/golden/decl/annotation-escapes.ozen | * | new golden: the pin of the definitions of an annotation's argument with a line break and a tab, written \n and \t as at the range start (S52); its diagnostic NAM017 holds the argument, which the text output writes \n and \t where it wrote the tab raw, and the JSON outputs \n and \t where they wrote \u000a and \u0009 (D19, S50)
- Changed output: tests/golden/decl/annotation-escapes.ozen | check.emit-definitions | new golden: the pin of the definitions of an annotation's argument with a line break and a tab, written \n and \t as at the range start (S52); its diagnostic NAM017 holds the argument, which the text output writes \n and \t where it wrote the tab raw, and the JSON outputs \n and \t where they wrote \u000a and \u0009 (D19, S50)
- Changed output: tests/golden/decl/annotation-escapes.ozen | check.emit-all | new golden: the pin of the definitions of an annotation's argument with a line break and a tab, written \n and \t as at the range start (S52); its diagnostic NAM017 holds the argument, which the text output writes \n and \t where it wrote the tab raw, and the JSON outputs \n and \t where they wrote \u000a and \u0009 (D19, S50)
- Changed output: tests/golden/decl/annotation-escapes.ozen | check.mask-bindings | new golden: the pin of the definitions of an annotation's argument with a line break and a tab, written \n and \t as at the range start (S52); its diagnostic NAM017 holds the argument, which the text output writes \n and \t where it wrote the tab raw, and the JSON outputs \n and \t where they wrote \u000a and \u0009 (D19, S50)
- Changed output: tests/golden/decl/annotation-escapes.ozen | check.mask-bindings-types | new golden: the pin of the definitions of an annotation's argument with a line break and a tab, written \n and \t as at the range start (S52); its diagnostic NAM017 holds the argument, which the text output writes \n and \t where it wrote the tab raw, and the JSON outputs \n and \t where they wrote \u000a and \u0009 (D19, S50)
- Changed output: tests/golden/decl/annotation-escapes.ozen | check.mask-golden-json | new golden: the pin of the definitions of an annotation's argument with a line break and a tab, written \n and \t as at the range start (S52); its diagnostic NAM017 holds the argument, which the text output writes \n and \t where it wrote the tab raw, and the JSON outputs \n and \t where they wrote \u000a and \u0009 (D19, S50)
- Changed output: tests/golden/diag/escapes-text.ozen | check.emit-definitions | new golden: an unknown level name in a recipe's @allow, a """ string that holds a quote, a backslash, a line break and a tab, is written in the text diagnostics' args by the one JSON writer, ["\"\"\"a\"b\\c\nd\te\"\"\""], where the tab was raw, and in the JSON outputs as \n and \t, where they wrote \u000a and \u0009 (D19, S50, S51)
- Changed output: tests/golden/diag/escapes-text.ozen | check.emit-all | new golden: an unknown level name in a recipe's @allow, a """ string that holds a quote, a backslash, a line break and a tab, is written in the text diagnostics' args by the one JSON writer, ["\"\"\"a\"b\\c\nd\te\"\"\""], where the tab was raw, and in the JSON outputs as \n and \t, where they wrote \u000a and \u0009 (D19, S50, S51)
- Changed output: tests/golden/diag/escapes-text.ozen | check.mask-bindings | new golden: an unknown level name in a recipe's @allow, a """ string that holds a quote, a backslash, a line break and a tab, is written in the text diagnostics' args by the one JSON writer, ["\"\"\"a\"b\\c\nd\te\"\"\""], where the tab was raw, and in the JSON outputs as \n and \t, where they wrote \u000a and \u0009 (D19, S50, S51)
- Changed output: tests/golden/diag/escapes-text.ozen | check.mask-bindings-types | new golden: an unknown level name in a recipe's @allow, a """ string that holds a quote, a backslash, a line break and a tab, is written in the text diagnostics' args by the one JSON writer, ["\"\"\"a\"b\\c\nd\te\"\"\""], where the tab was raw, and in the JSON outputs as \n and \t, where they wrote \u000a and \u0009 (D19, S50, S51)
- Changed output: tests/golden/diag/escapes-text.ozen | check.mask-golden-json | new golden: an unknown level name in a recipe's @allow, a """ string that holds a quote, a backslash, a line break and a tab, is written in the text diagnostics' args by the one JSON writer, ["\"\"\"a\"b\\c\nd\te\"\"\""], where the tab was raw, and in the JSON outputs as \n and \t, where they wrote \u000a and \u0009 (D19, S50, S51)
- Changed output: tests/golden/diag/escapes-text.ozen | render | new golden: an unknown level name in a recipe's @allow, a """ string that holds a quote, a backslash, a line break and a tab, is written in the text diagnostics' args by the one JSON writer, ["\"\"\"a\"b\\c\nd\te\"\"\""], where the tab was raw, and in the JSON outputs as \n and \t, where they wrote \u000a and \u0009 (D19, S50, S51)
- Changed output: tests/golden/builtins/min-max-dimension.ozen | * | new golden: min and max of two dimensions in a takes are TYP001 dimension with the second argument's dimension first, where the first's is wanted, as the recipe's call names them (D10, P5-1)
- Changed output: tests/golden/builtins/min-max-dimension.ozen | check.emit-definitions | new golden: min and max of two dimensions in a takes are TYP001 dimension with the second argument's dimension first, where the first's is wanted, as the recipe's call names them (D10, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/builtins/min-max-dimension.ozen | check.emit-all | new golden: min and max of two dimensions in a takes are TYP001 dimension with the second argument's dimension first, where the first's is wanted, as the recipe's call names them (D10, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/builtins/min-max-dimension.ozen | check.mask-bindings | new golden: min and max of two dimensions in a takes are TYP001 dimension with the second argument's dimension first, where the first's is wanted, as the recipe's call names them (D10, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/builtins/min-max-dimension.ozen | check.mask-bindings-types | new golden: min and max of two dimensions in a takes are TYP001 dimension with the second argument's dimension first, where the first's is wanted, as the recipe's call names them (D10, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/builtins/min-max-dimension.ozen | check.mask-golden-json | new golden: min and max of two dimensions in a takes are TYP001 dimension with the second argument's dimension first, where the first's is wanted, as the recipe's call names them (D10, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/builtins/min-max-dimension.ozen | render | new golden: min and max of two dimensions in a takes are TYP001 dimension with the second argument's dimension first, where the first's is wanted, as the recipe's call names them (D10, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/dim/unit-unknown-value.ozen | * | new golden: a unit whose value names an unknown unit is NAM011 unknownUnit at the value and one whose parts hold two dimensions TYP001 dimension, reported by the unit table's build, so debug definitions and debug entry print them too (D6, P5-1)
- Changed output: tests/golden/dim/unit-unknown-value.ozen | check.emit-definitions | new golden: a unit whose value names an unknown unit is NAM011 unknownUnit at the value and one whose parts hold two dimensions TYP001 dimension, reported by the unit table's build, so debug definitions and debug entry print them too (D6, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/dim/unit-unknown-value.ozen | check.emit-all | new golden: a unit whose value names an unknown unit is NAM011 unknownUnit at the value and one whose parts hold two dimensions TYP001 dimension, reported by the unit table's build, so debug definitions and debug entry print them too (D6, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/dim/unit-unknown-value.ozen | check.mask-bindings | new golden: a unit whose value names an unknown unit is NAM011 unknownUnit at the value and one whose parts hold two dimensions TYP001 dimension, reported by the unit table's build, so debug definitions and debug entry print them too (D6, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/dim/unit-unknown-value.ozen | check.mask-bindings-types | new golden: a unit whose value names an unknown unit is NAM011 unknownUnit at the value and one whose parts hold two dimensions TYP001 dimension, reported by the unit table's build, so debug definitions and debug entry print them too (D6, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/dim/unit-unknown-value.ozen | check.mask-golden-json | new golden: a unit whose value names an unknown unit is NAM011 unknownUnit at the value and one whose parts hold two dimensions TYP001 dimension, reported by the unit table's build, so debug definitions and debug entry print them too (D6, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/dim/unit-unknown-value.ozen | debug.definitions | new golden: a unit whose value names an unknown unit is NAM011 unknownUnit at the value and one whose parts hold two dimensions TYP001 dimension, reported by the unit table's build, so debug definitions and debug entry print them too (D6, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/dim/unit-unknown-value.ozen | render | new golden: a unit whose value names an unknown unit is NAM011 unknownUnit at the value and one whose parts hold two dimensions TYP001 dimension, reported by the unit table's build, so debug definitions and debug entry print them too (D6, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/levels/options-type-default.ozen --options home | * | new golden: an options type's default deny and allow, lists of DiagnosticName, are read by a block that does not write the field and checked as a block's lists, so vagueAmount is an error under home and a warning under loose, and the unknown zork is NAM017 unknownDiagnostic (D12, D13, P5-1)
- Changed output: tests/golden/levels/options-type-default.ozen --options home | check.emit-definitions | new golden: an options type's default deny and allow, lists of DiagnosticName, are read by a block that does not write the field and checked as a block's lists, so vagueAmount is an error under home and a warning under loose, and the unknown zork is NAM017 unknownDiagnostic (D12, D13, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/levels/options-type-default.ozen --options home | check.emit-all | new golden: an options type's default deny and allow, lists of DiagnosticName, are read by a block that does not write the field and checked as a block's lists, so vagueAmount is an error under home and a warning under loose, and the unknown zork is NAM017 unknownDiagnostic (D12, D13, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/levels/options-type-default.ozen --options home | check.mask-bindings | new golden: an options type's default deny and allow, lists of DiagnosticName, are read by a block that does not write the field and checked as a block's lists, so vagueAmount is an error under home and a warning under loose, and the unknown zork is NAM017 unknownDiagnostic (D12, D13, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/levels/options-type-default.ozen --options home | check.mask-bindings-types | new golden: an options type's default deny and allow, lists of DiagnosticName, are read by a block that does not write the field and checked as a block's lists, so vagueAmount is an error under home and a warning under loose, and the unknown zork is NAM017 unknownDiagnostic (D12, D13, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/levels/options-type-default.ozen --options home | check.mask-golden-json | new golden: an options type's default deny and allow, lists of DiagnosticName, are read by a block that does not write the field and checked as a block's lists, so vagueAmount is an error under home and a warning under loose, and the unknown zork is NAM017 unknownDiagnostic (D12, D13, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/levels/options-type-default.ozen --options home | render | new golden: an options type's default deny and allow, lists of DiagnosticName, are read by a block that does not write the field and checked as a block's lists, so vagueAmount is an error under home and a warning under loose, and the unknown zork is NAM017 unknownDiagnostic (D12, D13, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/levels/options-type-default.ozen --options loose | * | new golden: an options type's default deny and allow, lists of DiagnosticName, are read by a block that does not write the field and checked as a block's lists, so vagueAmount is an error under home and a warning under loose, and the unknown zork is NAM017 unknownDiagnostic (D12, D13, P5-1)
- Changed output: tests/golden/levels/options-type-default.ozen --options loose | check.emit-definitions | new golden: an options type's default deny and allow, lists of DiagnosticName, are read by a block that does not write the field and checked as a block's lists, so vagueAmount is an error under home and a warning under loose, and the unknown zork is NAM017 unknownDiagnostic (D12, D13, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/levels/options-type-default.ozen --options loose | check.emit-all | new golden: an options type's default deny and allow, lists of DiagnosticName, are read by a block that does not write the field and checked as a block's lists, so vagueAmount is an error under home and a warning under loose, and the unknown zork is NAM017 unknownDiagnostic (D12, D13, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/levels/options-type-default.ozen --options loose | check.mask-bindings | new golden: an options type's default deny and allow, lists of DiagnosticName, are read by a block that does not write the field and checked as a block's lists, so vagueAmount is an error under home and a warning under loose, and the unknown zork is NAM017 unknownDiagnostic (D12, D13, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/levels/options-type-default.ozen --options loose | check.mask-bindings-types | new golden: an options type's default deny and allow, lists of DiagnosticName, are read by a block that does not write the field and checked as a block's lists, so vagueAmount is an error under home and a warning under loose, and the unknown zork is NAM017 unknownDiagnostic (D12, D13, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/levels/options-type-default.ozen --options loose | check.mask-golden-json | new golden: an options type's default deny and allow, lists of DiagnosticName, are read by a block that does not write the field and checked as a block's lists, so vagueAmount is an error under home and a warning under loose, and the unknown zork is NAM017 unknownDiagnostic (D12, D13, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/levels/options-type-default.ozen --options loose | render | new golden: an options type's default deny and allow, lists of DiagnosticName, are read by a block that does not write the field and checked as a block's lists, so vagueAmount is an error under home and a warning under loose, and the unknown zork is NAM017 unknownDiagnostic (D12, D13, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/people/make-servings-not-whole.ozen --entry dinner --kitchen home | * | new golden: a make's servings that is not a whole number is TYP045 wholeCount at the make's argument when the made recipe counts its plates (D16, P5-1)
- Changed output: tests/golden/people/make-servings-not-whole.ozen --entry dinner --kitchen home | check.emit-definitions | new golden: a make's servings that is not a whole number is TYP045 wholeCount at the make's argument when the made recipe counts its plates (D16, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/people/make-servings-not-whole.ozen --entry dinner --kitchen home | check.emit-all | new golden: a make's servings that is not a whole number is TYP045 wholeCount at the make's argument when the made recipe counts its plates (D16, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/people/make-servings-not-whole.ozen --entry dinner --kitchen home | check.mask-bindings | new golden: a make's servings that is not a whole number is TYP045 wholeCount at the make's argument when the made recipe counts its plates (D16, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/people/make-servings-not-whole.ozen --entry dinner --kitchen home | check.mask-bindings-types | new golden: a make's servings that is not a whole number is TYP045 wholeCount at the make's argument when the made recipe counts its plates (D16, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/people/make-servings-not-whole.ozen --entry dinner --kitchen home | check.mask-golden-json | new golden: a make's servings that is not a whole number is TYP045 wholeCount at the make's argument when the made recipe counts its plates (D16, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/people/make-servings-not-whole.ozen --entry dinner --kitchen home | render | new golden: a make's servings that is not a whole number is TYP045 wholeCount at the make's argument when the made recipe counts its plates (D16, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/people/make-servings-not-whole.ozen --entry lunch --kitchen home | * | new golden: a make's servings that is not a whole number is TYP045 wholeCount at the make's argument when the made recipe counts its plates (D16, P5-1)
- Changed output: tests/golden/people/make-servings-not-whole.ozen --entry lunch --kitchen home | check.emit-definitions | new golden: a make's servings that is not a whole number is TYP045 wholeCount at the make's argument when the made recipe counts its plates (D16, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/people/make-servings-not-whole.ozen --entry lunch --kitchen home | check.emit-all | new golden: a make's servings that is not a whole number is TYP045 wholeCount at the make's argument when the made recipe counts its plates (D16, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/people/make-servings-not-whole.ozen --entry lunch --kitchen home | check.mask-bindings | new golden: a make's servings that is not a whole number is TYP045 wholeCount at the make's argument when the made recipe counts its plates (D16, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/people/make-servings-not-whole.ozen --entry lunch --kitchen home | check.mask-bindings-types | new golden: a make's servings that is not a whole number is TYP045 wholeCount at the make's argument when the made recipe counts its plates (D16, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/people/make-servings-not-whole.ozen --entry lunch --kitchen home | check.mask-golden-json | new golden: a make's servings that is not a whole number is TYP045 wholeCount at the make's argument when the made recipe counts its plates (D16, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/people/make-servings-not-whole.ozen --entry lunch --kitchen home | render | new golden: a make's servings that is not a whole number is TYP045 wholeCount at the make's argument when the made recipe counts its plates (D16, P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/vessels/order-cycle.ozen --entry dinner --kitchen home | * | new golden: a plate on a vesselOrder property that names itself, or on two that name each other, is MAC005 internalLimit ["typeDepth", "32"], where the range start's build stopped with a segmentation fault (P3-3, pinned at P5-1)
- Changed output: tests/golden/vessels/order-cycle.ozen --entry dinner --kitchen home | check.emit-definitions | new golden: a plate on a vesselOrder property that names itself, or on two that name each other, is MAC005 internalLimit ["typeDepth", "32"], where the range start's build stopped with a segmentation fault (P3-3, pinned at P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/vessels/order-cycle.ozen --entry dinner --kitchen home | check.emit-all | new golden: a plate on a vesselOrder property that names itself, or on two that name each other, is MAC005 internalLimit ["typeDepth", "32"], where the range start's build stopped with a segmentation fault (P3-3, pinned at P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/vessels/order-cycle.ozen --entry dinner --kitchen home | check.mask-bindings | new golden: a plate on a vesselOrder property that names itself, or on two that name each other, is MAC005 internalLimit ["typeDepth", "32"], where the range start's build stopped with a segmentation fault (P3-3, pinned at P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/vessels/order-cycle.ozen --entry dinner --kitchen home | check.mask-bindings-types | new golden: a plate on a vesselOrder property that names itself, or on two that name each other, is MAC005 internalLimit ["typeDepth", "32"], where the range start's build stopped with a segmentation fault (P3-3, pinned at P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/vessels/order-cycle.ozen --entry dinner --kitchen home | check.mask-golden-json | new golden: a plate on a vesselOrder property that names itself, or on two that name each other, is MAC005 internalLimit ["typeDepth", "32"], where the range start's build stopped with a segmentation fault (P3-3, pinned at P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/vessels/order-cycle.ozen --entry dinner --kitchen home | render | new golden: a plate on a vesselOrder property that names itself, or on two that name each other, is MAC005 internalLimit ["typeDepth", "32"], where the range start's build stopped with a segmentation fault (P3-3, pinned at P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/vessels/order-cycle.ozen --entry lunch --kitchen home | * | new golden: a plate on a vesselOrder property that names itself, or on two that name each other, is MAC005 internalLimit ["typeDepth", "32"], where the range start's build stopped with a segmentation fault (P3-3, pinned at P5-1)
- Changed output: tests/golden/vessels/order-cycle.ozen --entry lunch --kitchen home | check.emit-definitions | new golden: a plate on a vesselOrder property that names itself, or on two that name each other, is MAC005 internalLimit ["typeDepth", "32"], where the range start's build stopped with a segmentation fault (P3-3, pinned at P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/vessels/order-cycle.ozen --entry lunch --kitchen home | check.emit-all | new golden: a plate on a vesselOrder property that names itself, or on two that name each other, is MAC005 internalLimit ["typeDepth", "32"], where the range start's build stopped with a segmentation fault (P3-3, pinned at P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/vessels/order-cycle.ozen --entry lunch --kitchen home | check.mask-bindings | new golden: a plate on a vesselOrder property that names itself, or on two that name each other, is MAC005 internalLimit ["typeDepth", "32"], where the range start's build stopped with a segmentation fault (P3-3, pinned at P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/vessels/order-cycle.ozen --entry lunch --kitchen home | check.mask-bindings-types | new golden: a plate on a vesselOrder property that names itself, or on two that name each other, is MAC005 internalLimit ["typeDepth", "32"], where the range start's build stopped with a segmentation fault (P3-3, pinned at P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/vessels/order-cycle.ozen --entry lunch --kitchen home | check.mask-golden-json | new golden: a plate on a vesselOrder property that names itself, or on two that name each other, is MAC005 internalLimit ["typeDepth", "32"], where the range start's build stopped with a segmentation fault (P3-3, pinned at P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)
- Changed output: tests/golden/vessels/order-cycle.ozen --entry lunch --kitchen home | render | new golden: a plate on a vesselOrder property that names itself, or on two that name each other, is MAC005 internalLimit ["typeDepth", "32"], where the range start's build stopped with a segmentation fault (P3-3, pinned at P5-1); the definitions also list TYP044 kindCycle, SAF009 dinersUnread and TYP045 wholeCount (P1-4, P1-3, P3-1)

---

## 10. Risks

- **R1. The earlier plans move the code first**: plans B1, B2, C and D change the files and the names this plan names
  (§3); P0-1 takes the map again, and the tasks name functions by D's files at the range start.
- **R2. D20 changes most outputs**: about 735 inputs call a heating step, and their IR, steps and records print the new
  state. One `except` line per path names the one text that changes; a run that differs otherwise fails that line and
  needs an exact line with its reason, so a second change cannot hide in the first. P4-2 is the last code task, so the
  earlier phases' comparisons are read without it.
- **R3. Plan F edits the same files**: F runs after E and changes the estimates' requests (`state.c`) and the data
  check's boundary (`estimate_check.c`); this plan changes `estimate_check.c` only where it reads a quantity's
  dimension (D7) and changes no request. F's P0 reads this plan's end.
- **R4. A unit diagnostic reported twice or lost** (D6), **or a project now refused by `bundle`**: moving the build to the load can report a unit's error in
  both the load and the check, or in neither for a path that skips the load's checks; S6 compares `check`'s output of
  the unit goldens with the range start, and S7 the debug commands.
- **R5. A new limit refuses a program that ran**: a menu for 10,000 people or a kitchen of 100 boards is now `MAC005`;
  the values keep the range start's effective bounds (D15), and `G-OJ-SAME` shows any input that crossed one.
- **R6. A table that replaces an array changes an allocation's order** (D14, D18): `--fail-alloc-at N` fails another
  allocation; `G-CORE-OOM` wants no failure at any point, and `tests/golden/diag/out-of-memory.ozen` fails before the
  check; the fuzz job runs the new tables.
- **R7. The bounds lint is large** (D18): 128 arrays at writing; P3-3 changes them file by file, each commit with
  `G-OJ-SAME` at 0 for that file's arrays, and the lint's row is added only when it is green.
- **R8. The people's harness finds disagreements the owner did not expect** (D9): each is an input where two counts of
  one entry differed at the range start; §9 names them, and one whose new value is not the plates' old one is reported
  to the owner before the task ends.
- **R9. A run goes on past `MAC005`**: `ozni_limit_hit` reports a row and does not stop the run (§3), so what follows reads
  the count as unknown (D9, D15); a diagnostic that would follow from a wrong count (a `KIT003` for one person) is a
  sign the unknown was not honoured, and the `-over` goldens pin the outputs after the limit.
